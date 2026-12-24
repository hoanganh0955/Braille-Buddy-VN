#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace bb {
constexpr uint8_t maxLetters=29;
constexpr uint8_t maxCellsPerLetter=4;
struct Letter {
  const char *utf8;
  uint8_t lesson;
  uint8_t cells[maxCellsPerLetter];
  uint8_t cellCount;
  const char *audioPath;
  bool verified;
};

// Multi-cell sequences can represent accented letters and tone modifiers once
// a reviewed Vietnamese Braille standard is available. No mapping is inferred.
inline int16_t decodeCells(const Letter *letters,uint8_t count,
                           const uint8_t *cells,uint8_t length) {
  if (!cells || length==0 || length>maxCellsPerLetter) return -1;
  for (uint8_t i=0;i<count;++i) {
    const Letter &item=letters[i];
    if (item.verified && item.cellCount==length &&
        memcmp(item.cells,cells,length)==0) return i;
  }
  return -1;
}

struct Progress {
  uint32_t magic=0x42564E32UL;
  uint32_t learnedBits=0;
  uint8_t next=0;
  uint8_t version=1;
  uint16_t reserved=0;
  uint32_t checksum=0;
};
inline uint32_t progressChecksum(const Progress &p) {
  uint32_t hash=2166136261UL;
  auto add=[&hash](uint8_t b) { hash=(hash^b)*16777619UL; };
  for (uint8_t shift=0;shift<32;shift+=8) add(uint8_t(p.magic>>shift));
  for (uint8_t shift=0;shift<32;shift+=8) add(uint8_t(p.learnedBits>>shift));
  add(p.next); add(p.version);
  return hash;
}
inline bool validProgress(const Progress &p,uint8_t count) {
  if (count==0 || count>maxLetters || p.magic!=0x42564E32UL ||
      p.version!=1 || p.next>count || p.checksum!=progressChecksum(p)) return false;
  return (p.learnedBits >> count)==0;
}
enum class LoadResult : uint8_t { Missing, Loaded, Corrupt };
class ProgressStore {
 public:
  virtual ~ProgressStore() = default;
  virtual LoadResult load(Progress &out)=0;
  virtual bool save(const Progress &value)=0;
};

enum class StudyResult : uint8_t {
  NoContent, NeedAudio, Wrong, Correct, LessonComplete, AllComplete, StorageError
};
class LessonManager {
 public:
  bool begin(const Letter *letters,uint8_t count,ProgressStore &store) {
    letters_=letters; count_=count; store_=&store;
    if (!letters || count==0 || count>maxLetters) return false;
    Progress loaded{};
    const LoadResult result=store.load(loaded);
    if (result==LoadResult::Corrupt) return false;
    if (result==LoadResult::Loaded) {
      if (!validProgress(loaded,count)) return false;
      progress_=loaded;
    } else progress_.checksum=progressChecksum(progress_);
    current_=progress_.next<count ? progress_.next : 0;
    selectedLesson_=letters_[current_].lesson;
    ready_=true; return true;
  }
  bool ready() const { return ready_; }
  const Progress &progress() const { return progress_; }
  uint8_t currentIndex() const { return current_; }
  uint8_t selectedLesson() const { return selectedLesson_; }
  uint8_t lessonCount() const { return count_ ? letters_[count_-1].lesson : 0; }
  bool learned(uint8_t index) const {
    return index<count_ && (progress_.learnedBits & (uint32_t(1)<<index));
  }
  uint8_t learnedCount() const {
    uint8_t result=0;
    for (uint8_t i=0;i<count_;++i) if (learned(i)) ++result;
    return result;
  }
  bool selectLesson(uint8_t lesson) {
    if (!ready_ || lesson==0) return false;
    for (uint8_t i=0;i<count_;++i) if (letters_[i].lesson==lesson) {
      current_=i; selectedLesson_=lesson; promptReady_=false; return true;
    }
    return false;
  }
  bool resume() {
    if (!ready_ || progress_.next>=count_) return false;
    current_=progress_.next; selectedLesson_=letters_[current_].lesson;
    promptReady_=false; return true;
  }
  const Letter *current() const {
    return ready_ && current_<count_ ? &letters_[current_] : nullptr;
  }
  void promptPlayed(bool success) { promptReady_=success; }
  StudyResult answer(const uint8_t *cells,uint8_t length) {
    if (!ready_ || !current() || !current()->verified || !current()->cellCount)
      return StudyResult::NoContent;
    if (!promptReady_) return StudyResult::NeedAudio;
    if (!cells || length!=current()->cellCount ||
        memcmp(cells,current()->cells,length)!=0) return StudyResult::Wrong;
    Progress next=progress_;
    next.learnedBits |= uint32_t(1)<<current_;
    if (current_>=next.next) next.next=current_+1;
    next.checksum=progressChecksum(next);
    if (!store_->save(next)) return StudyResult::StorageError;
    progress_=next;
    const uint8_t answeredLesson=selectedLesson_;
    ++current_;
    promptReady_=false;
    if (current_>=count_) return StudyResult::AllComplete;
    if (letters_[current_].lesson!=answeredLesson) return StudyResult::LessonComplete;
    return StudyResult::Correct;
  }
 private:
  const Letter *letters_=nullptr;
  ProgressStore *store_=nullptr;
  Progress progress_{};
  uint8_t count_=0,current_=0,selectedLesson_=0;
  bool ready_=false,promptReady_=false;
};

enum class PracticeResult : uint8_t { NoContent, NeedAudio, Wrong, Hint, Replay, Correct };
struct PracticeStats { uint32_t correct=0,wrong=0; };
class PracticeManager {
 public:
  explicit PracticeManager(const Letter *letters,uint8_t count,LessonManager &lessons)
      :letters_(letters),count_(count),lessons_(lessons) {}
  bool choose(uint32_t randomValue) {
    uint8_t eligible[maxLetters]{}; uint8_t size=0;
    for (uint8_t i=0;i<count_;++i)
      if (lessons_.learned(i) && letters_[i].verified && letters_[i].cellCount)
        eligible[size++]=i;
    if (!size) return false;
    uint8_t ordinal=randomValue%size;
    if (size>1 && eligible[ordinal]==current_) ordinal=(ordinal+1)%size;
    current_=eligible[ordinal]; attempts_=0; promptReady_=false;
    return true;
  }
  const Letter *current() const {
    return current_<count_ ? &letters_[current_] : nullptr;
  }
  uint8_t attempts() const { return attempts_; }
  PracticeStats stats() const { return stats_; }
  void promptPlayed(bool success) { promptReady_=success; }
  PracticeResult answer(const uint8_t *cells,uint8_t length) {
    const Letter *item=current();
    if (!item) return PracticeResult::NoContent;
    if (!promptReady_) return PracticeResult::NeedAudio;
    if (cells && length==item->cellCount &&
        memcmp(cells,item->cells,length)==0) {
      ++stats_.correct; promptReady_=false; return PracticeResult::Correct;
    }
    ++stats_.wrong;
    if (attempts_<3) ++attempts_;
    if (attempts_==2) return PracticeResult::Hint;
    if (attempts_==3) return PracticeResult::Replay;
    return PracticeResult::Wrong;
  }
 private:
  const Letter *letters_;
  uint8_t count_;
  LessonManager &lessons_;
  uint8_t current_=255,attempts_=0;
  bool promptReady_=false;
  PracticeStats stats_{};
};
}
