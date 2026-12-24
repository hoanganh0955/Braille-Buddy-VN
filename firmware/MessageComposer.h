#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "InputManager.h"
#include "OfflineLearning.h"
#include "VietnameseSpelling.h"

namespace bb {
// The draft keeps what was typed, in Braille order; text() is ordinary writing.
class BrailleDraft {
 public:
  explicit BrailleDraft(const Letter *letters,uint8_t count):letters_(letters),count_(count) {}
  const char *text() const { return text_; }
  uint16_t length() const { return size_; }
  bool empty() const { return !size_; }
  // What to say after a successful change.
  const char *feedback() const { return feedback_; }
  bool appendSpace() {
    return !toneOpen() && append(space,"/audio/system/space.wav");
  }
  bool appendCell(uint8_t mask) {
    if (!mask) return false;
    for (uint8_t i=0;i<count_;++i)
      if (letters_[i].verified && letters_[i].cellCount==1 && letters_[i].cells[0]==mask)
        return (!toneOpen() || vowel(i+1)>=0) && append(i+1,letters_[i].audioPath);
    for (uint8_t i=0;i<toneCount;++i)
      if (vietnameseTones[i].cell==mask) return toneAllowed() && append(firstTone+i,vietnameseTones[i].audioPath);
    return false;
  }
  bool eraseLast() {
    if (!size_) return false;
    --size_; feedback_="/audio/system/erased.wav"; render(); return true;
  }
  // A tone still waits for its vowel.
  bool toneOpen() const { return size_ && symbols_[size_-1]>=firstTone; }
  void clear() { size_=0; memset(symbols_,0,sizeof(symbols_)); memset(text_,0,sizeof(text_)); }
 private:
  static constexpr uint8_t space=0,firstTone=200; // 1..count_ are letters
  bool append(uint8_t symbol,const char *feedback) {
    if (size_>=sizeof(symbols_)) return false;
    symbols_[size_++]=symbol; feedback_=feedback; render(); return true;
  }
  int8_t vowel(uint8_t symbol) const {
    return symbol==space || symbol>=firstTone?-1:vowelIndex(letters_[symbol-1].utf8);
  }
  bool is(uint16_t index,const char *utf8) const {
    return symbols_[index]!=space && symbols_[index]<firstTone &&
           !strcmp(letters_[symbols_[index]-1].utf8,utf8);
  }
  // One tone per word, before the rhyme: no vowel may stand before it except
  // the u of "qu" and the i of "gi".
  bool toneAllowed() const {
    uint16_t start=size_;
    while (start && symbols_[start-1]!=space) --start;
    for (uint16_t i=start;i<size_;++i) {
      if (symbols_[i]>=firstTone) return false;
      if (vowel(symbols_[i])<0) continue;
      const bool initial=i==start+1 && i+1==size_ &&
          ((is(start,"q") && is(i,"u")) || (is(start,"g") && is(i,"i")));
      if (!initial) return false;
    }
    return true;
  }
  void render() {
    size_t used=0; // at most 3 bytes per symbol, so text_ cannot overflow
    int16_t toned=-1; uint8_t tone=0;
    for (uint16_t i=0;i<size_;++i) {
      const uint8_t symbol=symbols_[i];
      if (symbol>=firstTone) {
        int8_t run[4]; uint8_t count=0;
        while (count<4 && i+1+count<size_ && vowel(symbols_[i+1+count])>=0) {
          run[count]=vowel(symbols_[i+1+count]); ++count;
        }
        if (count) {
          const uint16_t next=i+1+count;
          toned=int16_t(i+1+tonePosition(run,count,next<size_ && symbols_[next]!=space));
          tone=symbol-firstTone;
        }
        continue;
      }
      const char *utf8=symbol==space?" ":letters_[symbol-1].utf8;
      if (int16_t(i)==toned) utf8=vietnameseVowels[vowel(symbol)].toned[tone];
      const size_t size=strlen(utf8);
      memcpy(text_+used,utf8,size); used+=size;
    }
    text_[used]=0;
  }
  const Letter *letters_;
  uint8_t count_;
  uint8_t symbols_[300]{};
  uint16_t size_=0;
  char text_[901]{};
  const char *feedback_="";
};

enum class MessageAction : uint8_t {
  None, Changed, InvalidCell, ReadDraft,
  NeedReview, SendConfirmed, Cancelled, Exit, ListenInbox, NextInbox,
  PickFirst, PickNext, PickPrevious, PickChosen, DraftCleared
};
class MessageComposer {
 public:
  explicit MessageComposer(const Letter *letters,uint8_t count):draft_(letters,count) {}
  const BrailleDraft &draft() const { return draft_; }
  bool confirmationPending() const { return stage_==Stage::Confirm; }
  bool setContact(const char *id) {
    // A bad id must not leave the previous person as the recipient.
    contact_[0]=0;
    if (!id || !*id || strlen(id)>=sizeof(contact_)) return false;
    for (const char *p=id;*p;++p)
      if (!( (*p>='a' && *p<='z') || (*p>='A' && *p<='Z') ||
             (*p>='0' && *p<='9') || *p=='-' || *p=='_' || *p=='.')) return false;
    strcpy(contact_,id); return true;
  }
  const char *contact() const { return contact_; }
  bool picking() const { return stage_==Stage::Pick; }
  void endPick() { if (picking()) stage_=Stage::Edit; }
  void onLock() { stage_=Stage::Edit; reviewReady_=false; }
  void onLeave() { onLock(); }
  // Submit sends only after the recipient and the text were read to the end.
  void reviewPresented(bool success) {
    if (stage_!=Stage::Confirm) return;
    reviewReady_=success;
    if (!success) stage_=Stage::Edit;
  }
  void delivered() { onLock(); draft_.clear(); }
  MessageAction handle(InputEvent event) {
    if (event.gesture==Gesture::Double) return MessageAction::None;
    if (stage_==Stage::Confirm) {
      if (event.key==Key::Practice && event.gesture==Gesture::Long) {
        stage_=Stage::Edit; reviewReady_=false; return MessageAction::Cancelled;
      }
      if (event.key==Key::Submit && event.gesture==Gesture::Short && !event.chord && reviewReady_) {
        stage_=Stage::Edit; reviewReady_=false; return MessageAction::SendConfirmed;
      }
      if (event.key==Key::Study && event.gesture==Gesture::Short) return startPick();
      if (event.key==Key::Study && event.gesture==Gesture::Long) {
        delivered(); return MessageAction::DraftCleared;
      }
      return MessageAction::None;
    }
    if (picking()) {
      if (event.gesture==Gesture::Long) {
        if (event.key!=Key::Practice) return MessageAction::None;
        stage_=Stage::Edit; return MessageAction::Cancelled;
      }
      if (event.key==Key::Study) return MessageAction::PickNext;
      if (event.key==Key::Practice) return MessageAction::PickPrevious;
      return event.chord?MessageAction::None:MessageAction::PickChosen;
    }
    if (event.key==Key::Submit && event.gesture==Gesture::Short && event.chord)
      return draft_.appendCell(event.chord)?MessageAction::Changed:MessageAction::InvalidCell;
    // With nothing typed there is no draft to read and no use for a space.
    if (draft_.empty() && event.gesture==Gesture::Short) {
      if (event.key==Key::Study) return MessageAction::ListenInbox;
      if (event.key==Key::Practice) return MessageAction::NextInbox;
    }
    if (event.key==Key::Study && event.gesture==Gesture::Short) return MessageAction::ReadDraft;
    if (event.key==Key::Study && event.gesture==Gesture::Long && draft_.empty()) return startPick();
    if (event.key==Key::Study && event.gesture==Gesture::Long)
      return draft_.eraseLast()?MessageAction::Changed:MessageAction::None;
    if (event.key==Key::Practice && event.gesture==Gesture::Short)
      return draft_.appendSpace()?MessageAction::Changed:MessageAction::None;
    if (event.key==Key::Practice && event.gesture==Gesture::Long) return MessageAction::Exit;
    if (event.key==Key::Submit && event.gesture==Gesture::Long && !event.chord) {
      if (draft_.toneOpen() || !hasText()) return MessageAction::InvalidCell;
      if (!contact_[0]) return startPick(); // the draft is kept
      stage_=Stage::Confirm; reviewReady_=false; return MessageAction::NeedReview;
    }
    return MessageAction::None;
  }
 private:
  enum class Stage : uint8_t { Edit, Confirm, Pick };
  MessageAction startPick() {
    stage_=Stage::Pick; reviewReady_=false; return MessageAction::PickFirst;
  }
  bool hasText() const {
    for (const char *p=draft_.text();*p;++p) if (*p!=' ') return true;
    return false;
  }
  BrailleDraft draft_;
  char contact_[100]{};
  Stage stage_=Stage::Edit;
  bool reviewReady_=false;
};
}
