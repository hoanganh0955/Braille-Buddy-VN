#include <Arduino.h>
#include <driver/gpio.h>
#include "../BrailleConfig.h"
#include "../InputManager.h"
#include "../StateMachine.h"
#include "../AuthenticationManager.h"
#include "../PinResetGesture.h"
#include "../DisplayManager.h"
#include "../AudioManager.h"
#include "../OfflineLearning.h"
#include "../VietnameseCatalog.h"
#include "../NvsProgressStore.h"
#include "../OfflineController.h"
#ifdef BB_ENABLE_DIAGNOSTICS
#include "../ResourceMonitor.h"
#endif
#include "../WiFiManager.h"
#include "../HardwareProfile.h"
#include "../StorageManager.h"
#include "../SdLessonCatalog.h"
#include "../MessageComposer.h"
#include "../BackendProfileStore.h"
#include "../LocalProvisioning.h"
#include "../NetworkManager.h"

bb::InputManager input;
bb::StateMachine app;
bb::AuthenticationManager authentication;
bb::DisplayManager display;
bb::AudioManager audio;
bb::StorageManager storage;
bb::SdLessonCatalog catalog;
bb::NvsProgressStore progressStore;
bb::LessonManager lessons;
bb::PracticeManager practice(catalog.letters(),29,lessons);
bb::OfflineController offline(app,lessons,practice,audio,catalog);
bb::MessageComposer message(catalog.letters(),29);
bb::WiFiManager wifi;
bb::BackendProfileStore backendProfile;
bb::LocalProvisioning provisioning;
bb::NetworkManager network;
bb::InboxReader<bb::NetworkManager,bb::AudioManager> inbox(network,audio);
bb::MessageSender<bb::NetworkManager,bb::AudioManager> sender(network,audio);
bb::PinResetGesture pinReset;
uint32_t resetStarted=0;
bool restartPending=false;
bool wasOnline=false;
bool wasIdle=false;
bool systemError=false;    // needs a restart or service
bool storageReady=false;   // recoverable: card or its supply may appear after boot

static bool playLoginPrompt() {
  return audio.enqueue(authentication.configured()?"/audio/system/login.wav":
                       "/audio/system/pin_setup.wav",bb::AudioPriority::Critical);
}

// Access to messages goes first and the PIN last. Wi-Fi (the owner's decision) and
// learning progress are kept; the stored Wi-Fi password is never shown or read out.
static void resetForgottenPin(uint32_t now) {
  const bool erased=backendProfile.forget() && authentication.resetPin();
  input.suppressUntilRelease();
  if (!erased) {
    systemError=true;
    audio.enqueue("/audio/system/storage_error.wav",bb::AudioPriority::Critical);
    return;
  }
  audio.interrupt();
  audio.enqueue("/audio/system/reset_done.wav",bb::AudioPriority::Critical);
  // A restart also drops the draft and the network task's copy of the token.
  restartPending=true; resetStarted=now;
}

static void handlePinReset(uint32_t now,uint16_t pressed) {
  const bool allowed=(app.mode()==bb::Mode::Login || app.mode()==bb::Mode::Locked) &&
                     authentication.canReset();
  const auto event=pinReset.tick(now,pressed,allowed);
  if (event==bb::PinResetGesture::Event::None) return;
  app.noteLocalActivity(now);
  input.suppressUntilRelease();
  if (event==bb::PinResetGesture::Event::Confirmed) { resetForgottenPin(now); return; }
  audio.interrupt();
  audio.enqueue(event==bb::PinResetGesture::Event::Warn?"/audio/system/reset_warning_wifi_kept.wav":
                "/audio/system/reset_cancelled.wav",bb::AudioPriority::Critical);
}

static void handlePinChange(const bb::InputEvent &event,uint32_t now) {
  using Result=bb::AuthenticationManager::Result;
  app.noteLocalActivity(now);
  if (event.key==bb::Key::Practice && event.gesture==bb::Gesture::Long) {
    authentication.cancelChange(); offline.onModeChange(app.mode()); return;
  }
  const char *prompt=nullptr;
  switch (authentication.consumeChange(event,now)) {
    case Result::DigitAccepted: prompt="/audio/system/pin_digit.wav"; break;
    case Result::InvalidDigit: prompt="/audio/feedback/invalid_cell.wav"; break;
    case Result::OldAccepted: prompt="/audio/system/pin_new.wav"; break;
    case Result::SetupRepeat: prompt="/audio/system/pin_repeat.wav"; break;
    case Result::SetupMismatch: prompt="/audio/system/pin_mismatch.wav"; break;
    case Result::Changed: prompt="/audio/system/pin_changed.wav"; break;
    case Result::Wrong: prompt="/audio/system/pin_wrong.wav"; break;
    case Result::Locked:
      provisioning.close(); message.onLock(); app.lock(now);
      prompt="/audio/system/pin_locked.wav"; break;
    case Result::StorageError:
      systemError=true; prompt="/audio/system/storage_error.wav"; break;
    default: return;
  }
  input.suppressUntilRelease(); // drops presses made while the PIN was checked
  app.noteLocalActivity(millis());
  audio.enqueue(prompt,bb::AudioPriority::Critical);
}

static uint16_t sampleButtons() {
  uint16_t bits=0;
  for (uint8_t i=0; i<6; ++i) if (digitalRead(bb::pins::dots[i])==LOW) bits |= 1U<<i;
  if (digitalRead(bb::pins::study)==LOW) bits |= 1U<<6;
  if (digitalRead(bb::pins::practice)==LOW) bits |= 1U<<7;
  if (digitalRead(bb::pins::submit)==LOW) bits |= 1U<<8;
  return bits;
}

void setup() {
#if ARDUINO_USB_CDC_ON_BOOT
  // A host that stops reading must never slow the device: drop output instead.
  // One diagnostics report is about 450 bytes; the default buffer is 256.
  Serial.setTxBufferSize(2048);
  Serial.setTxTimeoutMs(0);
#endif
  Serial.begin(115200); // diagnostics only; no wait for USB host
  for (uint8_t pin: bb::pins::dots) pinMode(pin,INPUT_PULLUP);
  pinMode(bb::pins::study,INPUT_PULLUP);
  pinMode(bb::pins::practice,INPUT_PULLUP);
  pinMode(bb::pins::submit,INPUT_PULLUP);
  pinMode(bb::pins::led,OUTPUT);
  gpio_set_drive_capability(static_cast<gpio_num_t>(bb::pins::led),GPIO_DRIVE_CAP_0);
  digitalWrite(bb::pins::led,HIGH);
  display.begin();
  bb::DisplayView bootView;
  bootView.mode=bb::Mode::Boot;
  display.update(bootView);
  const uint32_t now=millis();
  storageReady=storage.begin(now);
  if (!audio.begin(storage) && storageReady) systemError=true; // I2S itself failed
  if (storageReady) catalog.begin(storage);
  input.begin(now,sampleButtons());
  app.begin(now);
  if (!authentication.begin(now)) systemError=true;
  if (!progressStore.begin() ||
      !lessons.begin(catalog.letters(),29,progressStore)) systemError=true;
  if (!wifi.begin(now)) systemError=true;
  if (!backendProfile.begin()) systemError=true;
  if (!network.begin(backendProfile)) systemError=true;
  if (storageReady && !playLoginPrompt()) systemError=true;
  Serial.println("BrailleBuddy VN v2 boot: local PIN required");
  Serial.print("Hardware profile: "); Serial.println(bb::hardwareProfileName());
  Serial.print("Content profile: "); Serial.println(bb::contentProfileName());
  Serial.print("GPIO Revision "); Serial.print(bb::pins::revision_major);
  Serial.print('.'); Serial.print(bb::pins::revision_minor);
  Serial.println("; INMP441 REMOVED; SPI microSD: ENABLED");
}

void loop() {
  const uint32_t now=millis();
  const uint16_t pressed=sampleButtons();
  if (restartPending) {
    audio.tick();
    const uint32_t elapsed=now-resetStarted;
    if ((!audio.busy() && elapsed>=1500) || elapsed>=10000) ESP.restart();
    delay(1); return;
  }
  const bool mounted=storage.tick(now);
  if (mounted && !storageReady) {
    if (!catalog.ready()) catalog.begin(storage);
    offline.clearError();
    if (app.mode()==bb::Mode::Login) playLoginPrompt();
  }
  storageReady=mounted;
  wifi.tick(now);
  const bb::Mode beforeTick=app.mode();
  app.tick(now,audio.busy());
  network.setUnlocked(app.mode()!=bb::Mode::Login && app.mode()!=bb::Mode::Locked);
  if (app.mode()!=bb::Mode::Message) { inbox.leave(); sender.stopReading(); }
  if (beforeTick!=app.mode()) {
    if (beforeTick==bb::Mode::Settings) { provisioning.close(); authentication.cancelChange(); }
    if (app.mode()==bb::Mode::Locked) input.suppressUntilRelease();
    if (beforeTick==bb::Mode::Message) message.onLeave();
    if (app.mode()==bb::Mode::Locked) message.onLock();
    offline.onModeChange(app.mode());
  }
  handlePinReset(now,pressed);
  if (app.idle() && !wasIdle) { input.suppressUntilRelease(); wasIdle=true; }
  if (wasIdle && pressed) {
    // Consume the complete waking gesture, including its release.
    app.noteLocalActivity(now);
    if (app.mode()==bb::Mode::Login || app.mode()==bb::Mode::Locked) playLoginPrompt();
    else audio.enqueue("/audio/system/idle_wake.wav");
    input.suppressUntilRelease();
    wasIdle=false;
  }
  input.tick(now,pressed,app.allowDouble() &&
             !message.confirmationPending() && !message.picking());
  provisioning.tick(now,app.mode()==bb::Mode::Settings,wifi,backendProfile);
  if (wifi.connected()!=wasOnline) {
    wasOnline=!wasOnline;
    if (!app.idle() && app.mode()!=bb::Mode::Login && app.mode()!=bb::Mode::Locked)
      audio.enqueue(wasOnline?"/audio/system/network_online.wav":"/audio/system/offline.wav",
                    bb::AudioPriority::Background);
  }
  bb::InputEvent event;
  while (input.pop(event)) {
    if (app.mode()==bb::Mode::Login || app.mode()==bb::Mode::Locked) {
      const auto result=authentication.consume(event,now);
      if (result==bb::AuthenticationManager::Result::Unlocked) {
        input.suppressUntilRelease();
        app.localPinAuthenticated(now);
        offline.onModeChange(app.mode());
        audio.enqueue("/audio/system/unlocked.wav",bb::AudioPriority::Critical);
      } else if (result==bb::AuthenticationManager::Result::DigitAccepted) {
        app.noteLocalActivity(now);
        audio.enqueue("/audio/system/pin_digit.wav",bb::AudioPriority::Critical);
      }
      else if (result==bb::AuthenticationManager::Result::InvalidDigit)
        audio.enqueue("/audio/feedback/invalid_cell.wav",bb::AudioPriority::Critical);
      else if (result==bb::AuthenticationManager::Result::SetupRepeat)
        audio.enqueue("/audio/system/pin_repeat.wav",bb::AudioPriority::Critical);
      else if (result==bb::AuthenticationManager::Result::Wrong ||
               result==bb::AuthenticationManager::Result::SetupMismatch)
        audio.enqueue("/audio/system/pin_wrong.wav",bb::AudioPriority::Critical);
      else if (result==bb::AuthenticationManager::Result::Locked)
        audio.enqueue("/audio/system/pin_locked.wav",bb::AudioPriority::Critical);
      else if (result==bb::AuthenticationManager::Result::StorageError)
        systemError=true;
      continue;
    }
    if (app.mode()==bb::Mode::Settings) {
      if (authentication.changing()) { handlePinChange(event,now); continue; }
      if (event.key==bb::Key::Study && event.gesture==bb::Gesture::Long &&
          authentication.beginChange()) {
        app.noteLocalActivity(now); provisioning.close();
        audio.interrupt();
        audio.enqueue("/audio/system/pin_change.wav",bb::AudioPriority::Critical);
        continue;
      }
    }
    if (offline.handle(event,now)) {
      input.cancelPending();
      continue;
    }
    if (app.mode()==bb::Mode::Message && event.gesture!=bb::Gesture::Double) {
      app.noteLocalActivity(now);
      // The draft must stay as it is until the server has answered.
      if (sender.sending() && !(event.key==bb::Key::Practice && event.gesture==bb::Gesture::Long)) {
        audio.testTone(); continue;
      }
      const bb::MessageAction action=message.handle(event);
      if (action==bb::MessageAction::Exit) {
        inbox.leave(); app.exitMessage(now); message.onLeave(); input.cancelPending();
        offline.onModeChange(app.mode());
      } else if (action==bb::MessageAction::InvalidCell)
        audio.enqueue("/audio/feedback/invalid_cell.wav");
      else if (action==bb::MessageAction::ListenInbox) inbox.listen();
      else if (action==bb::MessageAction::NextInbox) inbox.next();
      else if (action==bb::MessageAction::Changed) {
        inbox.leave(); // typing ends listening
        sender.draftChanged();
        // Say what was typed; a fast typist only hears the latest one.
        audio.interrupt();
        audio.enqueue(message.draft().feedback(),bb::AudioPriority::Prompt,true);
      }
      else if (action==bb::MessageAction::PickFirst) { inbox.leave(); sender.browse(0); }
      else if (action==bb::MessageAction::PickNext) sender.browse(1);
      else if (action==bb::MessageAction::PickPrevious) sender.browse(-1);
      else if (action==bb::MessageAction::PickChosen) {
        if (*sender.candidate() && message.setContact(sender.candidate())) {
          message.endPick(); sender.draftChanged(); audio.interrupt(); // another person, another key
          audio.enqueue("/audio/system/contact_chosen.wav");
        } else audio.testTone(); // the name has not been read yet
      }
      else if (action==bb::MessageAction::DraftCleared) {
        sender.draftChanged(); audio.interrupt();
        audio.enqueue("/audio/system/erased.wav");
      }
      else if (action==bb::MessageAction::ReadDraft ||
               action==bb::MessageAction::NeedReview)
        sender.read(message.contact(),message.draft().text(),message.confirmationPending());
      else if (action==bb::MessageAction::SendConfirmed)
        sender.send(message.contact(),message.draft().text());
      else if (action==bb::MessageAction::Cancelled) {
        sender.stopReading(); audio.interrupt();
        audio.enqueue("/audio/system/message_cancelled.wav");
      }
      continue;
    }
    if (app.handle(event,now)) {
      input.cancelPending();
      if (app.mode()==bb::Mode::Settings) provisioning.open(now);
      else provisioning.close();
      if (app.mode()!=bb::Mode::Message) { message.onLeave(); inbox.leave(); }
      offline.onModeChange(app.mode());
    }
  }
  offline.tickAudio();
  inbox.tick();
  // A reply goes to the sender of the message opened last.
  if (inbox.loaded() && strcmp(message.contact(),inbox.contact())!=0)
    message.setContact(inbox.contact());
  switch (sender.tick(app.mode()!=bb::Mode::Login && app.mode()!=bb::Mode::Locked)) {
    case bb::SenderEvent::ReviewPlayed: message.reviewPresented(true); break;
    case bb::SenderEvent::ReviewFailed: message.reviewPresented(false); break;
    case bb::SenderEvent::PickFailed: message.endPick(); break;
    case bb::SenderEvent::Delivered: message.delivered(); break;
    case bb::SenderEvent::None: break;
  }
  digitalWrite(bb::pins::led, app.idle()?LOW:HIGH);
  bb::DisplayView view;
  view.mode=app.mode();
  view.idle=app.idle();
  view.pinEntered=authentication.entered();
  view.pinChange=authentication.changing();
  view.lesson=app.lessonSelecting()?offline.selectedLesson():lessons.selectedLesson();
  view.progress=lessons.learnedCount();
  view.wifi=wifi.connected();
  view.unread=network.unreadCount();
  view.error=systemError || !storageReady || !catalog.ready() || offline.error();
  view.draftLength=message.draft().length();
  view.inbox=inbox.loading()?"LOADING":inbox.loaded()?"OPEN":"--";
  view.delivery=sender.delivery();
  view.messageStep=message.confirmationPending()?"CONFIRM":message.picking()?"CONTACT":"EDIT";
  display.update(view);
#ifdef BB_ENABLE_DIAGNOSTICS
  static uint32_t lastDiagnostics=0,maxLoopMs=0;
  static bb::Mode lastMode=bb::Mode::Boot;
  const uint32_t loopMs=millis()-now;
  if (loopMs>maxLoopMs) maxLoopMs=loopMs;
  if (uint32_t(now-lastDiagnostics)>=10000 || app.mode()!=lastMode) {
    lastDiagnostics=now; lastMode=app.mode();
    bb::reportResources(app.mode(),audio,wifi.connected());
    Serial.print("DIAG uptime_ms="); Serial.print(now);
    Serial.print(" max_loop_ms="); Serial.print(maxLoopMs);
    Serial.print(" oled="); Serial.print(display.ready()?"OK":"MISSING");
    Serial.print(" sd="); Serial.print(storageReady?"OK":"MISSING");
    Serial.print(" catalog="); Serial.print(catalog.ready()?"OK":"NOT_READY");
    Serial.print(" pin_configured="); Serial.print(authentication.configured()?"YES":"NO");
    Serial.print(" net="); Serial.print(network.statusName());
    Serial.print(" unread="); Serial.print(network.unreadCount());
    Serial.print(" error="); Serial.println(view.error?"YES":"NO");
    maxLoopMs=0;
  }
#endif
  delay(1);
}
