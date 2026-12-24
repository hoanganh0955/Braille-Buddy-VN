#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/MessageComposer.h"
#include "../firmware/VietnameseCatalog.h"
using namespace bb;
static InputEvent key(Key k,Gesture g,uint8_t chord=0) { return {k,g,chord}; }
int main() {
  MessageComposer message(vietnameseLetters,29);
  assert(message.handle(key(Key::Study,Gesture::Short))==MessageAction::ListenInbox);
  assert(message.handle(key(Key::Practice,Gesture::Short))==MessageAction::NextInbox);
  assert(message.draft().length()==0);
  assert(message.handle(key(Key::Submit,Gesture::Short,1))==MessageAction::Changed);
  assert(strcmp(message.draft().text(),"a")==0);
  assert(message.handle(key(Key::Study,Gesture::Short))==MessageAction::ReadDraft);
  assert(message.handle(key(Key::Practice,Gesture::Short))==MessageAction::Changed);
  assert(message.handle(key(Key::Submit,Gesture::Short,28))==MessageAction::Changed);
  assert(strcmp(message.draft().text(),"a ă")==0);
  assert(message.handle(key(Key::Study,Gesture::Long))==MessageAction::Changed);
  assert(strcmp(message.draft().text(),"a ")==0);
  assert(message.handle(key(Key::Submit,Gesture::Double))==MessageAction::None);
  assert(message.handle(key(Key::Submit,Gesture::Short,63))==MessageAction::InvalidCell);
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::PickFirst); // nobody chosen yet
  message.endPick(); assert(strcmp(message.draft().text(),"a ")==0);
  assert(message.setContact("friend-0"));
  assert(!message.setContact("../bad"));
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::PickFirst); // not friend-0
  message.endPick();
  assert(message.setContact("friend-1"));
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::NeedReview);
  assert(message.confirmationPending());
  assert(message.handle(key(Key::Submit,Gesture::Short))==MessageAction::None);
  message.onLock();
  assert(!message.confirmationPending());
  assert(strcmp(message.draft().text(),"a ")==0);
  message.reviewPresented(true); // late, after locking
  assert(message.handle(key(Key::Submit,Gesture::Short))==MessageAction::None);
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::NeedReview);
  message.reviewPresented(false);
  assert(!message.confirmationPending());
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::NeedReview);
  assert(message.handle(key(Key::Practice,Gesture::Long))==MessageAction::Cancelled);
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::NeedReview);
  message.reviewPresented(true);
  assert(message.handle(key(Key::Submit,Gesture::Short))==MessageAction::SendConfirmed);
  assert(strcmp(message.draft().text(),"a ")==0); // no implicit clearing
  message.delivered();
  assert(message.draft().empty() && message.draft().text()[0]==0);
  assert(message.handle(key(Key::Submit,Gesture::Long))==MessageAction::InvalidCell);
  // Words as typed in Braille: initial, tone, rhyme (Circular 15/2019).
  struct { const char *typed,*expected; } words[]={
    {"`oan","o\u00e0n"},{"ch'inh","ch\u00ednh"},{"v`\u01b0ng","v\u1eebng"},{"qu?a","qu\u1ea3"},{"qu'y\u00eat","quy\u1ebft"},
    {"gi?oi","gi\u1ecfi"},{"gi?ang","gi\u1ea3ng"},{"g`in","g\u00ecn"},{"g`i","g\u00ec"},{"g'i\u00eang","gi\u1ebfng"},
    {"ch`ao b.an","ch\u00e0o b\u1ea1n"},{"\u0111.i\u00ean tho.ai",nullptr},{"\u0111.i\u00ean th.oai","\u0111i\u1ec7n tho\u1ea1i"},
    {"ng`oai","ngo\u00e0i"},{"h`oa","h\u00f2a"},{"h`oan","ho\u00e0n"},{"m`ua","m\u00f9a"},{"m'ia","m\u00eda"},{"h`uynh","hu\u1ef3nh"},
    {"ng.\u01b0\u01a1i","ng\u01b0\u1ee3i"},{"m~ua","m\u0169a"},{"s~\u01b0a","s\u1eefa"},{"kh'uyu","khu\u00fdu"},{"`y","\u1ef3"}};
  for (const auto &word:words) {
    BrailleDraft draft(vietnameseLetters,29);
    bool accepted=true;
    for (const char *p=word.typed;*p && accepted;) {
      const char *tone=strchr("`'?~.",*p);
      if (tone) { accepted=draft.appendCell(vietnameseTones[tone-"`'?~."].cell); ++p; continue; }
      if (*p==' ') { accepted=draft.appendSpace(); ++p; continue; }
      const Letter *found=nullptr;
      for (const Letter &letter:vietnameseLetters)
        if (!strncmp(letter.utf8,p,strlen(letter.utf8))) found=&letter;
      assert(found); accepted=draft.appendCell(found->cells[0]); p+=strlen(found->utf8);
    }
    assert(accepted==(word.expected!=nullptr));
    if (word.expected && strcmp(draft.text(),word.expected)) { printf("%s -> %s\n",word.typed,draft.text()); return 1; }
  }
  BrailleDraft draft(vietnameseLetters,29);
  assert(draft.appendCell(48) && draft.toneOpen() && !draft.text()[0]);
  assert(!draft.appendCell(20) && !draft.appendSpace() && !draft.appendCell(3)); // needs a vowel
  assert(draft.appendCell(1) && !strcmp(draft.feedback(),"/audio/letters/a.wav"));
  assert(!strcmp(draft.text(),"\u00e0") && draft.appendCell(21) && !strcmp(draft.text(),"\u00e0o"));
  assert(draft.eraseLast() && draft.eraseLast() && draft.toneOpen() && draft.eraseLast() && !draft.eraseLast());
  draft.clear();
  for (int i=0;i<300;++i) assert(draft.appendCell(33));
  assert(!draft.appendCell(33) && strlen(draft.text())==600);

  // Choosing the recipient.
  MessageComposer pick(vietnameseLetters,29);
  assert(pick.handle(key(Key::Study,Gesture::Long))==MessageAction::PickFirst && pick.picking());
  assert(pick.handle(key(Key::Study,Gesture::Short))==MessageAction::PickNext);
  assert(pick.handle(key(Key::Practice,Gesture::Short))==MessageAction::PickPrevious);
  assert(pick.handle(key(Key::Submit,Gesture::Short,1))==MessageAction::None);
  assert(pick.handle(key(Key::Submit,Gesture::Short))==MessageAction::PickChosen && pick.picking());
  assert(!pick.setContact("") && pick.setContact("lan")); pick.endPick();
  assert(pick.handle(key(Key::Submit,Gesture::Short,48))==MessageAction::Changed);
  assert(pick.handle(key(Key::Submit,Gesture::Long))==MessageAction::InvalidCell); // tone without vowel
  assert(pick.handle(key(Key::Submit,Gesture::Short,1))==MessageAction::Changed);
  assert(pick.handle(key(Key::Submit,Gesture::Long))==MessageAction::NeedReview);
  pick.reviewPresented(true);
  assert(pick.handle(key(Key::Study,Gesture::Short))==MessageAction::PickFirst); // wrong person
  pick.reviewPresented(true);
  assert(pick.handle(key(Key::Submit,Gesture::Short))==MessageAction::PickChosen); // never sends
  assert(pick.handle(key(Key::Practice,Gesture::Long))==MessageAction::Cancelled && !pick.picking());
  assert(!strcmp(pick.draft().text(),"\u00e0"));
  // Deleting everything needs the review step and a long press.
  assert(pick.handle(key(Key::Submit,Gesture::Long))==MessageAction::NeedReview);
  assert(pick.handle(key(Key::Study,Gesture::Long))==MessageAction::DraftCleared);
  assert(pick.draft().empty() && !pick.confirmationPending());
  assert(pick.handle(key(Key::Study,Gesture::Long))==MessageAction::PickFirst);
}
