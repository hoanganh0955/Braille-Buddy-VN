#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <ESP_I2S.h>
#include <string.h>
#include "BrailleConfig.h"
#include "StorageManager.h"
#include "PauseDetector.h"

// Playback level in percent. Development builds set 50, the level range that was
// heat-checked with the current amplifier and speaker.
#ifndef BB_AUDIO_VOLUME_PERCENT
#define BB_AUDIO_VOLUME_PERCENT 100
#endif
static_assert(BB_AUDIO_VOLUME_PERCENT>=1 && BB_AUDIO_VOLUME_PERCENT<=100,"volume must be 1..100");

namespace bb {
enum class AudioPriority : uint8_t { Background=0, Prompt=1, Critical=2 };
enum class AudioStatus : uint8_t {
  Complete, Missing, InvalidWav, ReadError, Interrupted, NotReady
};
struct AudioEvent { uint16_t token; AudioStatus status; };

// Each tick writes at most 512 PCM bytes (16 ms at 16 kHz mono). SD.open and
// I2S.write may still block briefly; hardware latency must be measured.
class AudioManager {
 public:
  bool begin() {
    ownStorage_.begin(millis());
    return begin(ownStorage_);
  }
  bool begin(StorageManager &storage) {
    storage_=&storage;
    i2s_.setPins(pins::speaker_bclk,pins::speaker_ws,pins::speaker_data);
    i2sReady_=i2s_.begin(I2S_MODE_STD,16000,I2S_DATA_BIT_WIDTH_16BIT,
                         I2S_SLOT_MODE_MONO,I2S_STD_SLOT_BOTH);
    return ready();
  }
  bool ready() const { return storage_ && storage_->mounted() && i2sReady_; }
  bool busy() const { return playing_ || queued_>0; }
  // Diagnostic shutdown; callers must not use tick() until begin() succeeds again.
  void end() {
    file_.close(); memory_=nullptr; playing_=false; remaining_=0; queued_=0;
    if (i2sReady_) i2s_.end();
    i2sReady_=false;
    if (storage_==&ownStorage_) ownStorage_.end();
    storage_=nullptr;
    eventHead_=eventTail_=0;
  }
  uint8_t queueDepth() const { return queued_; }

  // Diagnostic only: short, low-amplitude tone; call when the queue is idle.
  bool testTone() {
    if (!i2sReady_ || busy()) return false;
    int16_t samples[128];
    for (uint8_t block=0;block<20;++block) {
      for (uint8_t i=0;i<128;++i) {
        const uint32_t phase=(uint32_t(block)*128+i)%40;
        samples[i]=phase<20 ? 1200 : -1200;
      }
      if (i2s_.write(reinterpret_cast<uint8_t*>(samples),sizeof(samples))!=sizeof(samples)) return false;
    }
    return true;
  }

  uint16_t enqueue(const char *path,AudioPriority priority=AudioPriority::Prompt,
                   bool firstPhraseOnly=false) {
    if (!path || strncmp(path,"/audio/",7)!=0 || strstr(path,"..") ||
        strlen(path)>=sizeof(jobs_[0].path)) return 0;
    if (queued_>=queueCapacity) {
      if (priority<=jobs_[queued_-1].priority) return 0;
      report(jobs_[queued_-1].token,AudioStatus::Interrupted);
      --queued_;
    }
    Job next{}; next.priority=priority; next.firstPhraseOnly=firstPhraseOnly;
    strcpy(next.path,path);
    return insert(next);
  }
  // Plays 16 kHz mono PCM16 owned by the caller, who must call dropMemory()
  // before freeing it. Works without the SD card.
  uint16_t enqueueMemory(const uint8_t *pcm,uint32_t bytes) {
    if (!pcm || !bytes || (bytes&1U) || queued_>=queueCapacity) return 0;
    memoryCompleted_=false;
    Job next{}; next.memory=pcm; next.memoryBytes=bytes;
    return insert(next);
  }
  void dropMemory() {
    if (playing_ && memory_) stopActive(AudioStatus::Interrupted);
    uint8_t kept=0;
    for (uint8_t i=0;i<queued_;++i) {
      if (jobs_[i].memory) report(jobs_[i].token,AudioStatus::Interrupted);
      else jobs_[kept++]=jobs_[i];
    }
    queued_=kept; memoryCompleted_=false;
  }
  // True once after a memory job was played to its end.
  bool takeMemoryCompleted() {
    const bool value=memoryCompleted_; memoryCompleted_=false; return value;
  }
  void interrupt(bool clearQueue=true) {
    if (playing_) stopActive(AudioStatus::Interrupted);
    if (clearQueue) {
      for (uint8_t i=0;i<queued_;++i) report(jobs_[i].token,AudioStatus::Interrupted);
      queued_=0;
    }
  }
  bool popEvent(AudioEvent &out) {
    if (eventTail_==eventHead_) return false;
    out=events_[eventTail_]; eventTail_=(eventTail_+1)%eventCapacity;
    return true;
  }
  void tick() {
    if (!playing_) {
      if (!queued_) return;
      const Job job=jobs_[0];
      for (uint8_t i=1;i<queued_;++i) jobs_[i-1]=jobs_[i];
      --queued_;
      if (job.memory?!i2sReady_:!ready()) { report(job.token,AudioStatus::NotReady); return; }
      uint32_t offset=0,size=job.memoryBytes;
      if (!job.memory) {
        file_=storage_->openAudio(job.path);
        if (!file_) {
          if (SD.cardType()==CARD_NONE) storage_->noteIoFailure();
          report(job.token,AudioStatus::Missing); return;
        }
        if (!parseWav(file_,offset,size) || !file_.seek(offset)) {
          file_.close(); report(job.token,AudioStatus::InvalidWav); return;
        }
      }
      if (!i2s_.configureTX(16000,I2S_DATA_BIT_WIDTH_16BIT,
                            I2S_SLOT_MODE_MONO,I2S_STD_SLOT_BOTH)) {
        file_.close(); report(job.token,AudioStatus::InvalidWav); return;
      }
      memory_=job.memory; remaining_=size; activeToken_=job.token;
      activePriority_=job.priority; playing_=true;
      firstPhraseOnly_=job.firstPhraseOnly; pause_.reset();
    }
    if (remaining_==0) { stopActive(AudioStatus::Complete); return; }
    const size_t wanted=remaining_<sizeof(buffer_) ? remaining_ : sizeof(buffer_);
    size_t got=wanted;
    if (memory_) { memcpy(buffer_,memory_,wanted); memory_+=wanted; }
    else got=file_.read(buffer_,wanted);
    if (got!=wanted) {
      storage_->noteIoFailure(); stopActive(AudioStatus::ReadError); return;
    }
    const bool phraseEnded=firstPhraseOnly_ && pause_.feed(buffer_,got);
    if (BB_AUDIO_VOLUME_PERCENT<100) {
      for (size_t i=0;i+1<got;i+=2) {
        int16_t sample;
        memcpy(&sample,buffer_+i,sizeof(sample));
        sample=int16_t(int32_t(sample)*BB_AUDIO_VOLUME_PERCENT/100);
        memcpy(buffer_+i,&sample,sizeof(sample));
      }
    }
    if (i2s_.write(buffer_,got)!=got) { stopActive(AudioStatus::ReadError); return; }
    remaining_=phraseEnded?0:remaining_-got;
    if (remaining_==0) stopActive(AudioStatus::Complete);
  }
 private:
  struct Job {
    char path[96]{}; uint16_t token=0; AudioPriority priority=AudioPriority::Prompt;
    bool firstPhraseOnly=false; const uint8_t *memory=nullptr; uint32_t memoryBytes=0;
  };
  uint16_t insert(Job &next) {
    uint16_t token=++nextToken_;
    if (token==0) token=++nextToken_;
    next.token=token;
    const AudioPriority priority=next.priority;
    if (playing_ && priority>activePriority_) stopActive(AudioStatus::Interrupted);
    uint8_t position=queued_;
    while (position>0 && jobs_[position-1].priority<priority) {
      jobs_[position]=jobs_[position-1]; --position;
    }
    jobs_[position]=next; ++queued_;
    return token;
  }
  static constexpr uint8_t queueCapacity=6,eventCapacity=12;
  static uint16_t le16(const uint8_t *b) { return uint16_t(b[0])|(uint16_t(b[1])<<8); }
  static uint32_t le32(const uint8_t *b) {
    return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);
  }
  static bool parseWav(File &file,uint32_t &offset,uint32_t &dataSize) {
    uint8_t riff[12];
    if (file.read(riff,12)!=12 || memcmp(riff,"RIFF",4) || memcmp(riff+8,"WAVE",4)) return false;
    const uint32_t length=file.size();
    if (length<44 || le32(riff+4)>length-8) return false;
    const uint32_t riffEnd=le32(riff+4)+8;
    bool formatSeen=false;
    for (uint8_t chunk=0;chunk<24 && file.position()+8<=riffEnd;++chunk) {
      uint8_t header[8];
      if (file.read(header,8)!=8) return false;
      const uint32_t start=file.position(),size=le32(header+4);
      if (size>riffEnd-start) return false;
      if (!memcmp(header,"fmt ",4)) {
        uint8_t fmt[16];
        if (size<16 || file.read(fmt,16)!=16) return false;
        if (le16(fmt)!=1 || le16(fmt+2)!=1 || le32(fmt+4)!=16000 ||
            le32(fmt+8)!=32000 || le16(fmt+12)!=2 || le16(fmt+14)!=16) return false;
        formatSeen=true;
      } else if (!memcmp(header,"data",4)) {
        if (!formatSeen || size==0 || (size&1U) || size>960000UL) return false;
        offset=start; dataSize=size; return true;
      }
      const uint32_t next=start+size+(size&1U);
      if (next>riffEnd || !file.seek(next)) return false;
    }
    return false;
  }
  void report(uint16_t token,AudioStatus status) {
    const uint8_t next=(eventHead_+1)%eventCapacity;
    if (next!=eventTail_) { events_[eventHead_]={token,status}; eventHead_=next; }
  }
  void stopActive(AudioStatus status) {
    if (memory_ && status==AudioStatus::Complete) memoryCompleted_=true;
    memory_=nullptr;
    file_.close(); playing_=false; remaining_=0;
    if (status==AudioStatus::Interrupted) {
      // Drop queued TX DMA data at a security/mode boundary. A normal
      // completion leaves I2S running so the final PCM silence drains.
      i2s_.end();
      i2s_.setPins(pins::speaker_bclk,pins::speaker_ws,pins::speaker_data);
      i2sReady_=i2s_.begin(I2S_MODE_STD,16000,I2S_DATA_BIT_WIDTH_16BIT,
                           I2S_SLOT_MODE_MONO,I2S_STD_SLOT_BOTH);
    }
    report(activeToken_,status); activeToken_=0;
  }
  I2SClass i2s_;
  StorageManager ownStorage_;
  StorageManager *storage_=nullptr;
  File file_;
  Job jobs_[queueCapacity]{};
  AudioEvent events_[eventCapacity]{};
  uint8_t buffer_[512]{};
  uint8_t queued_=0,eventHead_=0,eventTail_=0;
  uint16_t nextToken_=0,activeToken_=0;
  uint32_t remaining_=0;
  AudioPriority activePriority_=AudioPriority::Background;
  PauseDetector pause_;
  const uint8_t *memory_=nullptr;
  bool i2sReady_=false,playing_=false,firstPhraseOnly_=false,memoryCompleted_=false;
};
}
