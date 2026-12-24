#include <assert.h>
#include "../firmware/OfflineLearning.h"
using namespace bb;

// Synthetic masks are a test fixture, never Vietnamese Braille mappings.
static const Letter fixture[] = {
  {"a",1,{1,0,0,0},1,"/fixture/a.wav",true},
  {"b",1,{3,0,0,0},1,"/fixture/b.wav",true},
  {"c",2,{9,17,0,0},2,"/fixture/c.wav",true},
  {"d",2,{25,0,0,0},1,"/fixture/d.wav",true},
};
struct MemoryStore : ProgressStore {
  Progress value{};
  bool present=false, failWrite=false;
  LoadResult load(Progress &out) override {
    if (!present) return LoadResult::Missing;
    out=value; return LoadResult::Loaded;
  }
  bool save(const Progress &next) override {
    if (failWrite) return false;
    value=next; present=true; return true;
  }
};

int main() {
  assert(decodeCells(fixture,4,fixture[2].cells,2)==2);
  assert(decodeCells(fixture,4,fixture[2].cells,1)==-1);
  MemoryStore store;
  LessonManager study;
  assert(study.begin(fixture,4,store));
  assert(study.currentIndex()==0 && study.selectedLesson()==1);
  const uint8_t one[]={1},three[]={3},c[]={9,17},d[]={25};
  assert(study.answer(one,1)==StudyResult::NeedAudio);
  study.promptPlayed(true);
  assert(study.answer(three,1)==StudyResult::Wrong);
  assert(study.currentIndex()==0 && !store.present);
  store.failWrite=true;
  assert(study.answer(one,1)==StudyResult::StorageError);
  assert(study.currentIndex()==0 && !store.present);
  store.failWrite=false;
  assert(study.answer(one,1)==StudyResult::Correct);
  assert(study.currentIndex()==1 && study.progress().next==1);
  assert(study.learned(0));
  study.promptPlayed(true);
  assert(study.answer(three,1)==StudyResult::LessonComplete);
  assert(study.currentIndex()==2 && study.progress().next==2);
  // Reboot resumes at the first letter of lesson 2.
  LessonManager reboot;
  assert(reboot.begin(fixture,4,store));
  assert(reboot.currentIndex()==2 && reboot.selectedLesson()==2);
  assert(reboot.answer(c,2)==StudyResult::NeedAudio);
  reboot.promptPlayed(true);
  assert(reboot.answer(c,2)==StudyResult::Correct);
  reboot.promptPlayed(true);
  assert(reboot.answer(d,1)==StudyResult::AllComplete);
  assert(reboot.progress().next==4 && reboot.learnedCount()==4);
  assert(!reboot.resume());
  // Replaying an earlier lesson must not move the saved resume pointer back.
  assert(reboot.selectLesson(1)); reboot.promptPlayed(true);
  assert(reboot.answer(one,1)==StudyResult::Correct);
  assert(reboot.progress().next==4);
  PracticeManager practice(fixture,4,reboot);
  assert(practice.choose(0)); practice.promptPlayed(true);
  const uint8_t wrong[]={63};
  assert(practice.answer(wrong,1)==PracticeResult::Wrong);
  assert(practice.answer(wrong,1)==PracticeResult::Hint);
  assert(practice.answer(wrong,1)==PracticeResult::Replay);
  assert(practice.answer(wrong,1)==PracticeResult::Replay);
  assert(practice.attempts()==3);
  assert(practice.answer(one,1)==PracticeResult::Correct);
  assert(practice.stats().correct==1 && practice.stats().wrong==4);
  // Corrupt progress blocks startup; it is not silently reset.
  store.value.checksum^=1;
  LessonManager corrupt;
  assert(!corrupt.begin(fixture,4,store));
  // Unreviewed production entries cannot earn progress.
  Letter pending={"a",1,{1,0,0,0},1,"/missing.wav",false};
  MemoryStore clean;
  LessonManager unreviewed;
  assert(unreviewed.begin(&pending,1,clean)); unreviewed.promptPlayed(true);
  assert(unreviewed.answer(one,1)==StudyResult::NoContent);
  assert(!clean.present);
}
