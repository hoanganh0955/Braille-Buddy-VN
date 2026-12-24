#pragma once
#include <Arduino.h>
#include <esp_system.h>
#include "OfflineLearning.h"
#include "StateMachine.h"
#include "AudioManager.h"
#include "SdLessonCatalog.h"

namespace bb {
class OfflineController {
 public:
  OfflineController(StateMachine &state,LessonManager &lessons,
                    PracticeManager &practice,AudioManager &audio,SdLessonCatalog &catalog)
      :state_(state),lessons_(lessons),practice_(practice),audio_(audio),catalog_(catalog) {}
  uint8_t selectedLesson() const { return selectedLesson_; }
  bool error() const { return error_; }
  void clearError() { error_=false; }
  void onModeChange(Mode mode) {
    audio_.interrupt(); promptToken_=0; clearCells();
    if (mode==Mode::Study) {
      const Letter *item=lessons_.current();
      selectedLesson_=item?item->lesson:1;
      queue("/audio/system/study.wav"); announceLesson();
    } else if (mode==Mode::Practice) {
      queue("/audio/system/practice.wav"); nextPractice();
    } else if (mode==Mode::Message) queue("/audio/system/message.wav");
    else if (mode==Mode::Home) queue("/audio/system/home.wav");
    else if (mode==Mode::Settings) queue("/audio/system/settings.wav");
    // Reached only by the inactivity lock; the five-failure lockout keeps LOGIN.
    else if (mode==Mode::Locked) queue("/audio/system/auto_lock.wav",AudioPriority::Critical);
  }
  void tickAudio() {
    audio_.tick();
    AudioEvent event;
    while (audio_.popEvent(event)) {
      if (event.token==promptToken_) {
        const bool complete=event.status==AudioStatus::Complete;
        if (promptMode_==Mode::Study) lessons_.promptPlayed(complete);
        else if (promptMode_==Mode::Practice) practice_.promptPlayed(complete);
        promptToken_=0;
      }
      if (event.status==AudioStatus::Missing || event.status==AudioStatus::InvalidWav ||
          event.status==AudioStatus::ReadError || event.status==AudioStatus::NotReady)
        error_=true;
    }
  }
  // Returns true if this event belongs to offline learning context.
  bool handle(InputEvent event,uint32_t now) {
    if (state_.lessonSelecting()) {
      state_.noteLocalActivity(now);
      if (event.gesture==Gesture::Short && event.key==Key::Study) {
        selectedLesson_=selectedLesson_>=6?1:selectedLesson_+1;
        audio_.interrupt(); announceLesson();
      } else if (event.gesture==Gesture::Short && event.key==Key::Practice) {
        selectedLesson_=selectedLesson_<=1?6:selectedLesson_-1;
        audio_.interrupt(); announceLesson();
      } else if (event.gesture==Gesture::Short && event.key==Key::Submit) {
        if (!catalog_.loadLesson(selectedLesson_) ||
            !lessons_.selectLesson(selectedLesson_)) error_=true;
        else {
          state_.confirmLessonSelection();
          audio_.interrupt();
          char intro[48];
          snprintf(intro,sizeof(intro),"/audio/lessons/lesson%02u_intro.wav",selectedLesson_);
          queue(intro); presentStudy();
        }
      } else if (event.gesture==Gesture::Long && event.key==Key::Practice) {
        state_.handle(event,now); onModeChange(state_.mode());
      }
      return true;
    }
    if (state_.mode()==Mode::Study) {
      if (event.gesture==Gesture::Short && event.key==Key::Submit) {
        state_.noteLocalActivity(now); answerStudy(event.chord); return true;
      }
      if (event.gesture==Gesture::Short && event.key==Key::Study) {
        state_.noteLocalActivity(now); audio_.interrupt(); presentStudy(); return true;
      }
      if (event.gesture==Gesture::Long && event.key==Key::Study) {
        state_.noteLocalActivity(now); state_.beginLessonSelection();
        audio_.interrupt(); promptToken_=0; clearCells();
        queue("/audio/system/study.wav"); announceLesson(); return true;
      }
    } else if (state_.mode()==Mode::Practice) {
      if (event.gesture==Gesture::Short && event.key==Key::Submit) {
        state_.noteLocalActivity(now); answerPractice(event.chord); return true;
      }
      if (event.gesture==Gesture::Short && event.key==Key::Practice) {
        state_.noteLocalActivity(now); audio_.interrupt(); replayPractice(); return true;
      }
    }
    return false;
  }
 private:
  void queue(const char *path,AudioPriority priority=AudioPriority::Prompt) {
    if (!audio_.enqueue(path,priority)) error_=true;
  }
  void announceLesson() {
    char path[40];
    snprintf(path,sizeof(path),"/audio/lessons/lesson%02u_select.wav",selectedLesson_);
    queue(path);
  }
  void practiceUnavailable() {
    queue(lessons_.learnedCount()?"/audio/system/no_content.wav":
                                  "/audio/system/practice_empty.wav");
  }
  void clearCells() { count_=0; memset(cells_,0,sizeof(cells_)); }
  void presentStudy() {
    clearCells(); lessons_.promptPlayed(false); promptToken_=0;
    const Letter *item=lessons_.current();
    if (!item || !item->verified || !item->cellCount) {
      queue("/audio/system/no_content.wav"); return;
    }
    promptToken_=audio_.enqueue(item->audioPath);
    promptMode_=Mode::Study;
    if (!promptToken_) error_=true;
  }
  void replayPractice() {
    clearCells(); practice_.promptPlayed(false); promptToken_=0;
    const Letter *item=practice_.current();
    if (!item) { practiceUnavailable(); return; }
    // Name only: the rest of the file reads out the dots, i.e. the answer.
    promptToken_=audio_.enqueue(item->audioPath,AudioPriority::Prompt,true);
    promptMode_=Mode::Practice;
    if (!promptToken_) error_=true;
  }
  void nextPractice() {
    if (!practice_.choose(esp_random())) practiceUnavailable();
    else replayPractice();
  }
  void addCell(uint8_t chord) {
    if (count_>=maxCellsPerLetter) clearCells();
    cells_[count_++]=chord;
  }
  void answerStudy(uint8_t chord) {
    const Letter *item=lessons_.current();
    // Never ignore Submit silently: the learner may not see the display.
    if (!item || !item->verified || !item->cellCount) {
      audio_.interrupt(); queue("/audio/system/no_content.wav"); return;
    }
    if (!chord) { queue("/audio/feedback/invalid_cell.wav"); return; }
    addCell(chord);
    if (count_<item->cellCount) return;
    const StudyResult result=lessons_.answer(cells_,count_);
    clearCells();
    if (result==StudyResult::NeedAudio) { // answered early: skip to the letter
      audio_.interrupt(); presentStudy();
    } else if (result==StudyResult::Wrong) queue("/audio/feedback/wrong_01.wav");
    else if (result==StudyResult::Correct) {
      queue("/audio/feedback/correct.wav"); presentStudy();
    } else if (result==StudyResult::LessonComplete) {
      state_.beginLessonSelection();
      const Letter *next=lessons_.current();
      selectedLesson_=next?next->lesson:1;
      queue("/audio/system/lesson_complete.wav"); announceLesson();
    } else if (result==StudyResult::AllComplete) {
      state_.finishStudy(); onModeChange(Mode::Home);
      queue("/audio/system/all_complete.wav");
    } else if (result==StudyResult::StorageError) error_=true;
  }
  void answerPractice(uint8_t chord) {
    const Letter *item=practice_.current();
    if (!item || !item->cellCount) {
      audio_.interrupt(); practiceUnavailable(); return;
    }
    if (!chord) { queue("/audio/feedback/invalid_cell.wav"); return; }
    addCell(chord);
    if (count_<item->cellCount) return;
    const PracticeResult result=practice_.answer(cells_,count_);
    clearCells();
    if (result==PracticeResult::NeedAudio) {
      audio_.interrupt(); replayPractice();
    } else if (result==PracticeResult::Wrong) queue("/audio/feedback/wrong_01.wav");
    else if (result==PracticeResult::Hint) queue("/audio/feedback/hint.wav");
    else if (result==PracticeResult::Replay) {
      queue("/audio/feedback/wrong_03.wav"); queue(item->audioPath);
    } else if (result==PracticeResult::Correct) {
      queue("/audio/feedback/correct.wav"); nextPractice();
    }
  }
  StateMachine &state_;
  LessonManager &lessons_;
  PracticeManager &practice_;
  AudioManager &audio_;
  SdLessonCatalog &catalog_;
  uint8_t selectedLesson_=1,cells_[maxCellsPerLetter]{},count_=0;
  uint16_t promptToken_=0;
  Mode promptMode_=Mode::Boot;
  bool error_=false;
};
}
