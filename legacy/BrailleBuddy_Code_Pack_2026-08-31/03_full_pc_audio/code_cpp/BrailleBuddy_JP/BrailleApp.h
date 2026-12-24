#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>

#include "AudioPlayer.h"
#include "BrailleConfig.h"
#include "BrailleData.h"

enum class ButtonEvent : uint8_t {
  NONE,
  SHORT_PRESS,
  LONG_PRESS,
};

class DebouncedButton {
 public:
  DebouncedButton(uint8_t pin, uint32_t longPressMs)
      : pin_(pin), longPressMs_(longPressMs) {}

  void begin() {
    pinMode(pin_, INPUT_PULLUP);
    rawState_ = digitalRead(pin_);
    stableState_ = rawState_;
    rawChangedAt_ = millis();
    pressedAt_ = rawChangedAt_;
    longPressReported_ = false;
    // A button held (or a line pulled LOW) while the serial/audio connection
    // is starting must not become an immediate long-press several seconds
    // later. Ignore it until it has been released once.
    suppressUntilRelease_ = (rawState_ == LOW);
  }

  ButtonEvent update() {
    const bool currentRaw = digitalRead(pin_);
    const uint32_t now = millis();

    if (suppressUntilRelease_) {
      rawState_ = currentRaw;
      stableState_ = currentRaw;
      rawChangedAt_ = now;
      if (currentRaw == HIGH) {
        suppressUntilRelease_ = false;
        longPressReported_ = false;
      }
      return ButtonEvent::NONE;
    }

    if (currentRaw != rawState_) {
      rawState_ = currentRaw;
      rawChangedAt_ = now;
    }

    if (stableState_ != rawState_ &&
        (now - rawChangedAt_) >= Timing::DEBOUNCE_MS) {
      stableState_ = rawState_;
      if (stableState_ == LOW) {
        pressedAt_ = now;
        longPressReported_ = false;
      } else if (!longPressReported_) {
        return ButtonEvent::SHORT_PRESS;
      }
    }

    if (stableState_ == LOW && !longPressReported_ &&
        (now - pressedAt_) >= longPressMs_) {
      longPressReported_ = true;
      return ButtonEvent::LONG_PRESS;
    }

    return ButtonEvent::NONE;
  }

  bool isPressed() const {
    return stableState_ == LOW;
  }

  void suppressUntilRelease() {
    suppressUntilRelease_ = true;
  }

  // Re-synchronize the debouncer with the electrical pin level without
  // emitting a press event. This is used after the blocking PC-audio startup
  // handshake so a button transition that happened while update() was not
  // running cannot be replayed later as a ghost Study/Practice press.
  void resync() {
    const uint32_t now = millis();
    rawState_ = digitalRead(pin_);
    stableState_ = rawState_;
    rawChangedAt_ = now;
    pressedAt_ = now;
    longPressReported_ = false;
    suppressUntilRelease_ = (rawState_ == LOW);
  }

 private:
  uint8_t pin_;
  uint32_t longPressMs_;
  bool rawState_ = HIGH;
  bool stableState_ = HIGH;
  bool longPressReported_ = false;
  bool suppressUntilRelease_ = false;
  uint32_t rawChangedAt_ = 0;
  uint32_t pressedAt_ = 0;
};

enum class AppState : uint8_t {
  HOME,
  RETURNING_USER_CHOICE,
  LESSON_SELECT,
  STUDY_WAIT_INPUT,
  LESSON_DECISION,
  PRACTICE_WAIT_INPUT,
};

// Logical mode is tracked separately from the UI state. This makes cross-mode
// behavior deterministic: Study -> Practice always uses switch_practice.wav,
// Practice -> Study always uses switch_study.wav. Intro WAVs are used only
// when a mode is selected from HOME / the returning-user menu.
enum class ActiveMode : uint8_t {
  NONE,
  STUDY,
  PRACTICE,
};

class BrailleApp {
 public:
  BrailleApp()
      : practiceButton_(Pins::PRACTICE, Timing::STUDY_LONG_PRESS_MS),
        studyButton_(Pins::STUDY, Timing::STUDY_LONG_PRESS_MS),
        sendButton_(Pins::SEND, Timing::STUDY_LONG_PRESS_MS) {}

  void begin() {
    Serial.begin(115200);
    serialCommand_.reserve(80);

    for (uint8_t dot = 0; dot < 6; ++dot) {
      pinMode(Pins::BRAILLE[dot], INPUT_PULLUP);
    }
    practiceButton_.begin();
    studyButton_.begin();
    sendButton_.begin();

    preferencesReady_ = preferences_.begin("braille-jp-v1", false);
    bool launchedBefore = false;
    if (preferencesReady_) {
      launchedBefore = preferences_.getBool("launched", false);
      const uint8_t legacyLearnedCount =
          preferences_.getUChar("learned", 0);
      nextStudyIndex_ = preferences_.getUChar("next", 0);

      if (preferences_.getBool("progress_v2", false)) {
        learnedMaskLow_ = preferences_.getUInt("learn_lo", 0);
        learnedMaskHigh_ =
            preferences_.getUInt("learn_hi", 0) & 0x0000FFFFUL;
      } else {
        // Migrate the old continuous-prefix counter without losing progress.
        const uint8_t migratedCount =
            legacyLearnedCount > ITEM_COUNT ? 0 : legacyLearnedCount;
        for (uint8_t index = 0; index < migratedCount; ++index) {
          setLearnedBit(index);
        }
      }

      learnedCount_ = countLearnedItems();
      if (nextStudyIndex_ > ITEM_COUNT) {
        nextStudyIndex_ = highestLearnedNextIndex();
      }
      saveProgress();
    }

    randomSeed(esp_random());
    audio_.begin();
    audio_.waitForPc(AudioConfig::PC_CONNECT_WAIT_MS);
    // A pc_session_start received during boot is simply the boot handshake;
    // begin() itself already creates a clean interaction state. Do not replay
    // it once loop() starts.
    audio_.consumeSessionStartRequest();

    if (launchedBefore) {
      returningChoiceResolved_ = false;
      state_ = AppState::RETURNING_USER_CHOICE;
      audio_.play(AudioPath::WELCOME_BACK);
      printReturningMenu();
    } else {
      returningChoiceResolved_ = true;
      state_ = AppState::HOME;
      const bool introPlayed = audio_.play(AudioPath::POWER_ON);
      // Do not consume the one-time intro while the PC CLI/audio is offline.
      if (preferencesReady_ && introPlayed) {
        preferences_.putBool("launched", true);
      }
      printHomeMenu();
    }

    // begin()/waitForPc()/startup WAV playback are blocking, so physical pin
    // changes are not debounced during that interval. Throw away every
    // physical press accumulated there and require all three buttons to stay
    // released briefly before normal physical input is armed. Serial CLI
    // commands remain available immediately.
    disarmPhysicalButtons();
  }

  void update() {
    updateSerial();

    // pc_session_start can also be consumed by AudioPlayer while a blocking
    // WAV from the previous CLI session is still pending. Handle that latch
    // before any button event so stale LESSON_SELECT/PRACTICE state can never
    // leak into the newly opened CLI.
    if (audio_.consumeSessionStartRequest()) {
      resetInteractionForPcSession();
      return;
    }

    if (!physicalButtonsArmed_) {
      // WELCOME_BACK / POWER_ON can latch Practice while audio is blocking.
      // It belongs to startup, not to the first menu action.
      audio_.consumePracticePress();
      updatePhysicalButtonArming();
      return;
    }

    if (audio_.consumePracticePress()) {
      practiceButton_.suppressUntilRelease();
      handlePracticeButton(ButtonEvent::SHORT_PRESS);
      return;
    }
    if (!audio_.busy()) {
      updateButtons();
      updateLessonDecisionTimeout();
    }
  }

 private:
  static const char* stateName(AppState state) {
    switch (state) {
      case AppState::HOME:
        return "待機中";
      case AppState::RETURNING_USER_CHOICE:
        return "再開方法を選択中";
      case AppState::LESSON_SELECT:
        return "レッスンを選択中";
      case AppState::STUDY_WAIT_INPUT:
        return "学習中";
      case AppState::LESSON_DECISION:
        return "次のレッスンを選択中";
      case AppState::PRACTICE_WAIT_INPUT:
        return "練習中";
    }
    return "不明";
  }

  static const char* modeName(ActiveMode mode) {
    switch (mode) {
      case ActiveMode::NONE:
        return "未選択";
      case ActiveMode::STUDY:
        return "学習";
      case ActiveMode::PRACTICE:
        return "練習";
    }
    return "不明";
  }

  void disarmPhysicalButtons() {
    physicalButtonsArmed_ = false;
    allButtonsReleasedAt_ = 0;
    // Clear a Practice press sampled by AudioPlayer during a startup WAV.
    audio_.consumePracticePress();
    practiceButton_.resync();
    studyButton_.resync();
    sendButton_.resync();
  }

  void updatePhysicalButtonArming() {
    const bool allReleased =
        digitalRead(Pins::PRACTICE) == HIGH &&
        digitalRead(Pins::STUDY) == HIGH &&
        digitalRead(Pins::SEND) == HIGH;

    if (!allReleased) {
      allButtonsReleasedAt_ = 0;
      return;
    }

    const uint32_t now = millis();
    if (allButtonsReleasedAt_ == 0U) {
      allButtonsReleasedAt_ = now;
      return;
    }

    if ((now - allButtonsReleasedAt_) < Timing::INPUT_ARM_RELEASE_MS) {
      return;
    }

    // Capture HIGH as the clean baseline. The next LOW transition will then
    // be a genuinely new physical press.
    practiceButton_.resync();
    studyButton_.resync();
    sendButton_.resync();
    physicalButtonsArmed_ = true;
    Serial.println(F("入力ボタン：準備完了"));
  }


  void resetInteractionForPcSession() {
    // Reset only volatile interaction/UI state. Learned progress, learned
    // masks, nextStudyIndex and the launched flag in Preferences are kept.
    // Closing and reopening the Python CLI therefore starts from a predictable
    // HOME screen without erasing study progress.
    state_ = AppState::HOME;
    selectedLesson_ = 1U;
    currentItemIndex_ = 0U;
    completedLesson_ = 1U;
    wrongAttempts_ = 0U;
    remediationRequired_ = false;
    previousPracticeIndex_ = 0xFFU;
    lessonDecisionStartedAt_ = 0U;
    sendCaptureActive_ = false;
    sendSubmittedWhileHeld_ = false;
    capturedBrailleMask_ = 0U;
    returningChoiceResolved_ = true;

    activeMode_ = ActiveMode::NONE;
    hasStudyResume_ = false;
    studyResumeIndex_ = 0U;

    // A button transition collected while the old CLI/audio was blocking must
    // not become the first action of the new session.
    disarmPhysicalButtons();

    Serial.println(F("PCセッション：新しく開始"));
    Serial.println(F("選択レッスンを1に戻しました（進捗は保持）"));
    printHomeMenu();
  }

  void printHomeMenu() const {
    Serial.println(F("準備完了"));
    Serial.println(F("学習ボタン：学習"));
    Serial.println(F("練習ボタン：練習"));
  }

  void printReturningMenu() const {
    Serial.println(F("おかえりなさい"));
    Serial.println(F("学習ボタン：学習モードを選ぶ"));
    Serial.println(F("練習ボタン：練習モードを選ぶ"));
  }

  uint8_t readBrailleMask() const {
    uint8_t pressedCount[6] = {0, 0, 0, 0, 0, 0};

    for (uint8_t sample = 0; sample < Timing::DOT_SAMPLE_COUNT; ++sample) {
      for (uint8_t dot = 0; dot < 6; ++dot) {
        if (digitalRead(Pins::BRAILLE[dot]) == LOW) {
          ++pressedCount[dot];
        }
      }
      if (sample + 1U < Timing::DOT_SAMPLE_COUNT) {
        delay(Timing::DOT_SAMPLE_INTERVAL_MS);
      }
    }

    const uint8_t majority = (Timing::DOT_SAMPLE_COUNT / 2U) + 1U;
    uint8_t mask = 0;
    for (uint8_t dot = 0; dot < 6; ++dot) {
      if (pressedCount[dot] >= majority) {
        mask |= static_cast<uint8_t>(1U << dot);
      }
    }
    return mask;
  }

  int16_t findItemByMask(uint8_t mask) const {
    for (uint8_t index = 0; index < ITEM_COUNT; ++index) {
      if (ITEMS[index].mask == mask) {
        return index;
      }
    }
    return -1;
  }

  uint8_t lessonStart(uint8_t lesson) const {
    for (uint8_t index = 0; index < ITEM_COUNT; ++index) {
      if (ITEMS[index].lesson == lesson) {
        return index;
      }
    }
    return 0;
  }

  uint8_t lessonEnd(uint8_t lesson) const {
    uint8_t result = lessonStart(lesson);
    for (uint8_t index = result; index < ITEM_COUNT; ++index) {
      if (ITEMS[index].lesson != lesson) {
        break;
      }
      result = index;
    }
    return result;
  }

  void makeLessonTitlePath(uint8_t lesson, char* path, size_t pathSize) const {
    snprintf(path, pathSize, "/audio/lessons/lesson%02u_title.wav", lesson);
  }

  void playSelectedLessonTitle() {
    char path[80];
    makeLessonTitlePath(selectedLesson_, path, sizeof(path));
    audio_.play(path);
    Serial.print(F("レッスン "));
    Serial.println(selectedLesson_);
  }

  void beginInitialStudy() {
    returningChoiceResolved_ = true;
    activeMode_ = ActiveMode::STUDY;
    selectedLesson_ = 1U;
    state_ = AppState::LESSON_SELECT;
    audio_.play(AudioPath::STUDY_INTRO);
    playSelectedLessonTitle();
  }

  void beginInitialPractice() {
    returningChoiceResolved_ = true;
    audio_.play(AudioPath::PRACTICE_INTRO);

    if (learnedCount_ == 0U) {
      audio_.play(AudioPath::NO_LEARNED_ITEMS);
      Serial.println(F("まだ学習した文字がありません。"));
      activeMode_ = ActiveMode::NONE;
      state_ = AppState::HOME;
      return;
    }

    activeMode_ = ActiveMode::PRACTICE;
    presentPracticeQuestion();
  }

  void switchStudyToPractice() {
    // Save the exact Study item so switching back can resume it.
    if (state_ == AppState::STUDY_WAIT_INPUT) {
      studyResumeIndex_ = currentItemIndex_;
      hasStudyResume_ = true;
    } else if (state_ == AppState::LESSON_DECISION) {
      // The lesson is already complete; nextStudyIndex_ is the better resume
      // position than the final item of the completed lesson.
      hasStudyResume_ = false;
    }

    if (learnedCount_ == 0U) {
      // Practice draws only from learned characters. Stay in Study if there is
      // nothing to practise yet; do not play a false switch notification.
      audio_.play(AudioPath::NO_LEARNED_ITEMS);
      Serial.println(F("まだ学習した文字がありません。"));
      return;
    }

    audio_.play(AudioPath::SWITCH_PRACTICE);
    Serial.println(F("モード切替：練習"));
    activeMode_ = ActiveMode::PRACTICE;
    presentPracticeQuestion();
  }

  void switchPracticeToStudy() {
    // This is an actual Practice -> Study transition, so never replay the
    // Study intro. The switch WAV itself is the mode-change notification.
    audio_.play(AudioPath::SWITCH_STUDY);
    Serial.println(F("モード切替：学習"));
    activeMode_ = ActiveMode::STUDY;

    if (hasStudyResume_ && studyResumeIndex_ < ITEM_COUNT) {
      startStudyAt(studyResumeIndex_);
      return;
    }

    if (nextStudyIndex_ < ITEM_COUNT) {
      startStudyAt(nextStudyIndex_);
      return;
    }

    // If all items are learned, switch to the Study lesson picker without
    // playing another intro/switch audio.
    selectedLesson_ = 1U;
    state_ = AppState::LESSON_SELECT;
    playSelectedLessonTitle();
  }

  void selectNextLesson() {
    if (state_ != AppState::LESSON_SELECT) {
      return;
    }
    selectedLesson_ =
        static_cast<uint8_t>((selectedLesson_ % LESSON_COUNT) + 1U);
    playSelectedLessonTitle();
  }

  void selectPreviousLesson() {
    if (state_ != AppState::LESSON_SELECT) {
      return;
    }
    selectedLesson_ = selectedLesson_ <= 1U
                          ? LESSON_COUNT
                          : static_cast<uint8_t>(selectedLesson_ - 1U);
    playSelectedLessonTitle();
  }

  void confirmSelectedLesson() {
    if (state_ != AppState::LESSON_SELECT) {
      return;
    }
    startStudyAt(lessonStart(selectedLesson_));
  }

  void makeLessonStoryPath(uint8_t lesson, char* path, size_t pathSize) const {
    snprintf(path, pathSize, "/audio/lessons/lesson%02u_story.wav", lesson);
  }

  void makeLessonItemPath(uint8_t itemIndex,
                          char* path,
                          size_t pathSize) const {
    const BrailleItem& item = ITEMS[itemIndex];
    snprintf(path,
             pathSize,
             "/audio/lessons/lesson%02u_%s.wav",
             item.lesson,
             item.id);
  }

  void makeCharacterPath(uint8_t itemIndex, char* path, size_t pathSize) const {
    snprintf(path,
             pathSize,
             "/audio/chars/char_%s.wav",
             ITEMS[itemIndex].id);
  }

  void makeHintPath(uint8_t itemIndex, char* path, size_t pathSize) const {
    snprintf(path,
             pathSize,
             "/audio/hints/hint_%s.wav",
             ITEMS[itemIndex].id);
  }

  template <size_t N>
  bool playRandom(const char* const (&paths)[N]) {
    return audio_.play(paths[static_cast<size_t>(random(N))]);
  }

  void playCorrectResponse() {
    if (!playRandom(CORRECT_RESPONSES)) {
      audio_.playCorrectFallback();
    }
  }

  void playWrongResponse(const char* const* paths, size_t pathCount) {
    const char* selected = paths[static_cast<size_t>(random(pathCount))];
    if (!audio_.play(selected)) {
      audio_.playWrongFallback();
    }
  }

  bool isLearned(uint8_t itemIndex) const {
    if (itemIndex >= ITEM_COUNT) {
      return false;
    }
    if (itemIndex < 32U) {
      return (learnedMaskLow_ & (1UL << itemIndex)) != 0U;
    }
    return (learnedMaskHigh_ & (1UL << (itemIndex - 32U))) != 0U;
  }

  void setLearnedBit(uint8_t itemIndex) {
    if (itemIndex >= ITEM_COUNT) {
      return;
    }
    if (itemIndex < 32U) {
      learnedMaskLow_ |= (1UL << itemIndex);
    } else {
      learnedMaskHigh_ |= (1UL << (itemIndex - 32U));
    }
  }

  uint8_t countLearnedItems() const {
    uint8_t count = 0;
    for (uint8_t index = 0; index < ITEM_COUNT; ++index) {
      if (isLearned(index)) {
        ++count;
      }
    }
    return count;
  }

  uint8_t highestLearnedNextIndex() const {
    for (int16_t index = ITEM_COUNT - 1; index >= 0; --index) {
      if (isLearned(static_cast<uint8_t>(index))) {
        return static_cast<uint8_t>(index + 1);
      }
    }
    return 0;
  }

  uint8_t learnedItemByOrdinal(uint8_t ordinal) const {
    for (uint8_t index = 0; index < ITEM_COUNT; ++index) {
      if (!isLearned(index)) {
        continue;
      }
      if (ordinal == 0U) {
        return index;
      }
      --ordinal;
    }
    return 0;
  }

  void saveProgress() {
    if (!preferencesReady_) {
      return;
    }
    preferences_.putBool("progress_v2", true);
    preferences_.putUInt("learn_lo", learnedMaskLow_);
    preferences_.putUInt("learn_hi", learnedMaskHigh_);
    // Keep the legacy counter for status compatibility and safe downgrade.
    preferences_.putUChar("learned", learnedCount_);
    preferences_.putUChar("next", nextStudyIndex_);
  }

  void markLearned(uint8_t itemIndex) {
    setLearnedBit(itemIndex);
    learnedCount_ = countLearnedItems();
    if (itemIndex + 1U > nextStudyIndex_) {
      nextStudyIndex_ = itemIndex + 1U;
    }
    if (nextStudyIndex_ > ITEM_COUNT) {
      nextStudyIndex_ = ITEM_COUNT;
    }
    saveProgress();
  }

  void presentStudyItem(bool announceLessonTitle) {
    const BrailleItem& item = ITEMS[currentItemIndex_];
    char path[80];

    if (announceLessonTitle) {
      makeLessonTitlePath(item.lesson, path, sizeof(path));
      audio_.play(path);
    }

    makeLessonItemPath(currentItemIndex_, path, sizeof(path));
    audio_.play(path);

    // Normal Study/Practice output is intentionally only the Japanese symbol.
    Serial.println(item.kana);
    state_ = AppState::STUDY_WAIT_INPUT;
    activeMode_ = ActiveMode::STUDY;
    studyResumeIndex_ = currentItemIndex_;
    hasStudyResume_ = true;
  }

  void replayCurrentStudyItem() {
    if (state_ != AppState::STUDY_WAIT_INPUT) {
      return;
    }

    char path[80];
    makeLessonItemPath(currentItemIndex_, path, sizeof(path));
    audio_.play(path);
    Serial.println(ITEMS[currentItemIndex_].kana);
  }

  void startStudyAt(uint8_t itemIndex) {
    if (itemIndex >= ITEM_COUNT) {
      state_ = AppState::HOME;
      Serial.println(F("ひらがなの学習が終わりました。"));
      printHomeMenu();
      return;
    }
    currentItemIndex_ = itemIndex;
    returningChoiceResolved_ = true;

    presentStudyItem(currentItemIndex_ == lessonStart(ITEMS[currentItemIndex_].lesson));
  }

  void repeatLesson(uint8_t lesson) {
    returningChoiceResolved_ = true;
    audio_.play(AudioPath::REPEAT_LESSON);
    startStudyAt(lessonStart(lesson));
  }

  void finishLesson(uint8_t lesson) {
    completedLesson_ = lesson;
    char path[80];
    makeLessonStoryPath(lesson, path, sizeof(path));
    audio_.play(path);
    audio_.play(AudioPath::STUDY_NEXT_OR_REPEAT);

    Serial.println(F("学習ボタンを短く押す：次へ"));
    Serial.println(F("学習ボタンを二秒押す：もう一度"));
    state_ = AppState::LESSON_DECISION;
    activeMode_ = ActiveMode::STUDY;
    hasStudyResume_ = false;
    lessonDecisionStartedAt_ = millis();
  }

  void continueAfterLesson() {
    const uint8_t nextIndex = lessonEnd(completedLesson_) + 1U;
    audio_.play(AudioPath::CONTINUE_NEXT);

    if (nextIndex >= ITEM_COUNT) {
      nextStudyIndex_ = ITEM_COUNT;
      saveProgress();
      Serial.println(F("ひらがなの学習が終わりました。"));
      state_ = AppState::HOME;
      printHomeMenu();
      return;
    }

    startStudyAt(nextIndex);
  }

  void handleStudyCorrect() {
    const uint8_t answeredItemIndex = currentItemIndex_;
    const uint8_t lesson = ITEMS[answeredItemIndex].lesson;
    playCorrectResponse();
    Serial.println(F("正解"));
    markLearned(answeredItemIndex);

    const uint8_t nextItemIndex = answeredItemIndex + 1U;
    if (nextItemIndex < ITEM_COUNT &&
        ITEMS[nextItemIndex].lesson == lesson) {
      currentItemIndex_ = nextItemIndex;
      presentStudyItem(false);
      return;
    }

    finishLesson(lesson);
  }

  uint8_t choosePracticeItem() {
    if (learnedCount_ == 0U) {
      return 0U;
    }
    if (learnedCount_ == 1U) {
      return learnedItemByOrdinal(0);
    }

    uint8_t choice = previousPracticeIndex_;
    for (uint8_t attempt = 0;
         attempt < 12U && choice == previousPracticeIndex_;
         ++attempt) {
      const uint8_t ordinal =
          static_cast<uint8_t>(random(learnedCount_));
      choice = learnedItemByOrdinal(ordinal);
    }
    if (choice == previousPracticeIndex_) {
      for (uint8_t offset = 1; offset <= ITEM_COUNT; ++offset) {
        const uint8_t candidate = static_cast<uint8_t>(
            (previousPracticeIndex_ + offset) % ITEM_COUNT);
        if (isLearned(candidate)) {
          choice = candidate;
          break;
        }
      }
    }
    return choice;
  }

  void presentPracticeQuestion() {
    currentItemIndex_ = choosePracticeItem();
    previousPracticeIndex_ = currentItemIndex_;
    wrongAttempts_ = 0;
    remediationRequired_ = false;

    playRandom(QUIZ_INTROS);
    char path[80];
    makeCharacterPath(currentItemIndex_, path, sizeof(path));
    audio_.play(path);

    Serial.println(ITEMS[currentItemIndex_].kana);
    state_ = AppState::PRACTICE_WAIT_INPUT;
  }

  void replayCurrentPracticeQuestion() {
    if (state_ != AppState::PRACTICE_WAIT_INPUT) {
      return;
    }

    // Replay only the current character prompt. Do not choose a new random
    // item and do not reset wrongAttempts_ or remediationRequired_.
    char path[80];
    makeCharacterPath(currentItemIndex_, path, sizeof(path));
    audio_.play(path);
    Serial.println(ITEMS[currentItemIndex_].kana);
  }

  void startPracticeFromHome() {
    beginInitialPractice();
  }

  void handlePracticeWrong() {
    Serial.println(F("もう一度"));

    if (remediationRequired_) {
      // After the third failure, keep requesting the correct answer without
      // creating failure levels 4, 5, ... or replaying the hint.
      playWrongResponse(WRONG_1_RESPONSES, arrayCount(WRONG_1_RESPONSES));
      return;
    }

    if (wrongAttempts_ < 3U) {
      ++wrongAttempts_;
    }

    if (wrongAttempts_ == 1U) {
      playWrongResponse(WRONG_1_RESPONSES, arrayCount(WRONG_1_RESPONSES));
      return;
    }

    if (wrongAttempts_ == 2U) {
      playWrongResponse(WRONG_2_RESPONSES, arrayCount(WRONG_2_RESPONSES));
      char hintPath[80];
      makeHintPath(currentItemIndex_, hintPath, sizeof(hintPath));
      audio_.play(hintPath);
      return;
    }

    // New script: prefer one dedicated wrong_03.wav. Existing installations
    // with the old wrong_03_xx files continue to work as a fallback.
    if (!audio_.play(AudioPath::PRACTICE_WRONG_3)) {
      playWrongResponse(WRONG_3_RESPONSES, arrayCount(WRONG_3_RESPONSES));
    }
    char lessonPath[80];
    makeLessonItemPath(currentItemIndex_, lessonPath, sizeof(lessonPath));
    audio_.play(lessonPath);
    remediationRequired_ = true;
  }

  void handleSubmission(uint8_t mask) {
    if (state_ == AppState::LESSON_SELECT) {
      confirmSelectedLesson();
      return;
    }

    if (state_ != AppState::STUDY_WAIT_INPUT &&
        state_ != AppState::PRACTICE_WAIT_INPUT) {
      return;
    }

    if (findItemByMask(mask) < 0) {
      // In Practice every submitted pattern that is not the answer counts as
      // a wrong attempt, including a pattern not assigned to any kana.
      if (state_ == AppState::PRACTICE_WAIT_INPUT) {
        handlePracticeWrong();
        return;
      }
      audio_.play(AudioPath::UNKNOWN_PATTERN);
      Serial.println(F("登録されていません。"));
      return;
    }

    const bool correct = mask == ITEMS[currentItemIndex_].mask;
    if (state_ == AppState::STUDY_WAIT_INPUT) {
      if (correct) {
        handleStudyCorrect();
      } else {
        Serial.println(F("もう一度"));
        playWrongResponse(WRONG_1_RESPONSES, arrayCount(WRONG_1_RESPONSES));
      }
      return;
    }

    if (!correct) {
      handlePracticeWrong();
      return;
    }

    playCorrectResponse();
    Serial.println(F("正解"));
    presentPracticeQuestion();
  }

  void handleStudyButton(ButtonEvent event) {
    if (event == ButtonEvent::NONE) {
      return;
    }

    if (state_ == AppState::RETURNING_USER_CHOICE) {
      beginInitialStudy();
      return;
    }

    // PRACTICE -> STUDY: always play switch_study.wav, then really return to
    // Study. Do not route through the Study intro path.
    if (state_ == AppState::PRACTICE_WAIT_INPUT) {
      switchPracticeToStudy();
      return;
    }

    if (state_ == AppState::LESSON_DECISION) {
      if (event == ButtonEvent::LONG_PRESS) {
        repeatLesson(completedLesson_);
      } else {
        continueAfterLesson();
      }
      return;
    }

    if (state_ == AppState::STUDY_WAIT_INPUT) {
      if (event == ButtonEvent::LONG_PRESS) {
        repeatLesson(ITEMS[currentItemIndex_].lesson);
      } else {
        replayCurrentStudyItem();
      }
      return;
    }

    if (state_ == AppState::LESSON_SELECT) {
      selectNextLesson();
      return;
    }

    // HOME -> STUDY is the initial selection and uses study_intro.wav.
    beginInitialStudy();
  }

  void handlePracticeButton(ButtonEvent event) {
    if (event == ButtonEvent::NONE) {
      return;
    }

    // During Study lesson selection, Practice intentionally remains the
    // previous-lesson navigation key; Send confirms the chosen lesson.
    if (state_ == AppState::LESSON_SELECT) {
      selectPreviousLesson();
      return;
    }

    if (state_ == AppState::PRACTICE_WAIT_INPUT) {
      replayCurrentPracticeQuestion();
      return;
    }

    // STUDY -> PRACTICE: always play switch_practice.wav, then really enter
    // Practice. Never play practice_intro.wav on a cross-mode transition.
    if (state_ == AppState::STUDY_WAIT_INPUT ||
        state_ == AppState::LESSON_DECISION) {
      switchStudyToPractice();
      return;
    }

    // HOME / returning-user menu -> PRACTICE is an initial selection.
    startPracticeFromHome();
  }

  void handleReplayCommand(ButtonEvent event) {
    if (event == ButtonEvent::NONE) {
      return;
    }

    if (state_ == AppState::STUDY_WAIT_INPUT) {
      replayCurrentStudyItem();
    } else if (state_ == AppState::PRACTICE_WAIT_INPUT) {
      replayCurrentPracticeQuestion();
    }
  }

  void updateButtons() {
    const ButtonEvent practiceEvent = practiceButton_.update();
    const ButtonEvent studyEvent = studyButton_.update();
    const ButtonEvent sendEvent = sendButton_.update();

    // Capture the chord while Send is held. The old code sampled only after
    // Send was released, so releasing the dot buttons at nearly the same time
    // could turn a correct answer into mask 0 and repeat the same character.
    if (sendSubmittedWhileHeld_) {
      if (!sendButton_.isPressed()) {
        sendSubmittedWhileHeld_ = false;
      }
    } else if (sendButton_.isPressed()) {
      if (!sendCaptureActive_) {
        sendCaptureActive_ = true;
        capturedBrailleMask_ = 0;
      }
      const uint8_t sampledMask = readBrailleMask();
      if (sampledMask != 0U) {
        capturedBrailleMask_ = sampledMask;
      }
    }

    if (studyEvent != ButtonEvent::NONE) {
      handleStudyButton(studyEvent);
      return;
    }

    if (practiceEvent != ButtonEvent::NONE) {
      handlePracticeButton(practiceEvent);
      return;
    }

    if (sendEvent != ButtonEvent::NONE) {
      const uint8_t submittedMask =
          sendCaptureActive_ ? capturedBrailleMask_ : readBrailleMask();
      sendCaptureActive_ = false;
      capturedBrailleMask_ = 0;
      if (sendEvent == ButtonEvent::LONG_PRESS) {
        sendSubmittedWhileHeld_ = true;
      }
      handleSubmission(submittedMask);
    }
  }

  void updateLessonDecisionTimeout() {
    if (state_ != AppState::LESSON_DECISION) {
      return;
    }

    // A hold that has already started must be allowed to reach two seconds.
    if (digitalRead(Pins::STUDY) == LOW) {
      return;
    }

    if ((millis() - lessonDecisionStartedAt_) >=
        Timing::LESSON_DECISION_AUTO_CONTINUE_MS) {
      continueAfterLesson();
    }
  }

  void printStatus() const {
    Serial.print(F("状態："));
    Serial.println(stateName(state_));
    Serial.print(F("モード："));
    Serial.println(modeName(activeMode_));
    Serial.print(F("学習済み："));
    Serial.print(learnedCount_);
    Serial.print('/');
    Serial.println(ITEM_COUNT);
    Serial.print(F("次の位置："));
    if (nextStudyIndex_ >= ITEM_COUNT) {
      Serial.println(F("完了"));
    } else {
      Serial.println(nextStudyIndex_ + 1U);
    }
    Serial.print(F("音声："));
    Serial.println(audio_.ready() ? F("PC CLI接続済み") : F("PC CLI未接続"));
    if (state_ == AppState::STUDY_WAIT_INPUT ||
        state_ == AppState::PRACTICE_WAIT_INPUT) {
      Serial.print(F("現在の文字："));
      Serial.println(ITEMS[currentItemIndex_].kana);
    } else if (state_ == AppState::LESSON_SELECT) {
      Serial.print(F("選択中のレッスン："));
      Serial.println(selectedLesson_);
    }
  }

  void printHelp() const {
    Serial.println(F("study：学習ボタンを短く押す"));
    Serial.println(F("hold_study：学習ボタンを二秒押す"));
    Serial.println(F("practice：練習ボタンを押す"));
    Serial.println(F("replay：現在の音声をもう一度再生する"));
    Serial.println(F("submit：現在の点字ボタンを送信する"));
    Serial.println(F("mask 数字：0から63の入力を送信する"));
    Serial.println(F("status：状態を表示する"));
    Serial.println(F("tone_ok：PCで880Hzを再生する"));
    Serial.println(F("tone_fail：PCで330Hzを再生する"));
    Serial.println(F("reset_progress：進み具合を消去する"));
  }

  void resetProgress() {
    learnedCount_ = 0;
    learnedMaskLow_ = 0;
    learnedMaskHigh_ = 0;
    nextStudyIndex_ = 0;
    currentItemIndex_ = 0;
    selectedLesson_ = 1;
    previousPracticeIndex_ = 0xFF;
    wrongAttempts_ = 0;
    remediationRequired_ = false;
    activeMode_ = ActiveMode::NONE;
    hasStudyResume_ = false;
    studyResumeIndex_ = 0U;
    sendCaptureActive_ = false;
    sendSubmittedWhileHeld_ = false;
    capturedBrailleMask_ = 0;
    returningChoiceResolved_ = true;
    state_ = AppState::HOME;
    if (preferencesReady_) {
      preferences_.clear();
    }
    Serial.println(F("進み具合を消去しました。"));
    printHomeMenu();
  }

  void handleSerialCommand(String command) {
    command.trim();
    command.toLowerCase();
    if (command.length() == 0) {
      return;
    }

    if (command == "study") {
      Serial.print(F("[CLI] study | state="));
      Serial.println(stateName(state_));
      handleStudyButton(ButtonEvent::SHORT_PRESS);
    } else if (command == "hold_study") {
      Serial.print(F("[CLI] hold_study | state="));
      Serial.println(stateName(state_));
      handleStudyButton(ButtonEvent::LONG_PRESS);
    } else if (command == "practice") {
      Serial.print(F("[CLI] practice | state="));
      Serial.println(stateName(state_));
      handlePracticeButton(ButtonEvent::SHORT_PRESS);
    } else if (command == "replay") {
      handleReplayCommand(ButtonEvent::SHORT_PRESS);
    } else if (command == "submit") {
      handleSubmission(readBrailleMask());
    } else if (command == "status") {
      printStatus();
    } else if (command == "help") {
      printHelp();
    } else if (command == "tone_ok") {
      audio_.playCorrectFallback();
    } else if (command == "tone_fail") {
      audio_.playWrongFallback();
    } else if (command == "reset_progress") {
      resetProgress();
    } else if (command == "pc_session_start") {
      // This path is used when the firmware is idle. If an old WAV is blocking,
      // AudioPlayer consumes the same command and update() handles its latch.
      audio_.setPcReady(true);
      resetInteractionForPcSession();
    } else if (command == "pc_audio_ready") {
      audio_.setPcReady(true);
      Serial.println(F("PC_AUDIO_READY"));
    } else if (command == "pc_audio_offline") {
      audio_.setPcReady(false);
      Serial.println(F("PC_AUDIO_OFFLINE"));
    } else if (command.startsWith("mask ")) {
      const String valueText = command.substring(5);
      char* endPointer = nullptr;
      const long value = strtol(valueText.c_str(), &endPointer, 10);
      if (endPointer == valueText.c_str() || *endPointer != '\0' ||
          value < 0 || value > 63) {
        Serial.println(F("0から63までの数字を入力してください。"));
      } else {
        handleSubmission(static_cast<uint8_t>(value));
      }
    } else {
      Serial.println(F("コマンドが分かりません。"));
      printHelp();
    }
  }

  void updateSerial() {
    while (Serial.available() > 0) {
      const char input = static_cast<char>(Serial.read());
      if (input == '\r') {
        continue;
      }
      if (input == '\n') {
        handleSerialCommand(serialCommand_);
        serialCommand_ = "";
      } else if (serialCommand_.length() < 80) {
        serialCommand_ += input;
      } else {
        serialCommand_ = "";
        Serial.println(F("コマンドが長すぎます。"));
      }
    }
  }

  AudioPlayer audio_;
  Preferences preferences_;
  DebouncedButton practiceButton_;
  DebouncedButton studyButton_;
  DebouncedButton sendButton_;

  AppState state_ = AppState::HOME;
  uint8_t learnedCount_ = 0;
  uint32_t learnedMaskLow_ = 0;
  uint32_t learnedMaskHigh_ = 0;
  uint8_t nextStudyIndex_ = 0;
  uint8_t currentItemIndex_ = 0;
  uint8_t selectedLesson_ = 1;
  uint8_t previousPracticeIndex_ = 0xFF;
  uint8_t completedLesson_ = 1;
  uint8_t wrongAttempts_ = 0;
  bool remediationRequired_ = false;
  // HOME selections use intro WAVs. Cross-mode presses use switch WAVs.
  ActiveMode activeMode_ = ActiveMode::NONE;
  uint8_t studyResumeIndex_ = 0U;
  bool hasStudyResume_ = false;
  bool preferencesReady_ = false;
  bool returningChoiceResolved_ = false;
  bool physicalButtonsArmed_ = false;
  uint32_t allButtonsReleasedAt_ = 0;
  bool sendCaptureActive_ = false;
  bool sendSubmittedWhileHeld_ = false;
  uint8_t capturedBrailleMask_ = 0;
  uint32_t lessonDecisionStartedAt_ = 0;
  String serialCommand_;
};
