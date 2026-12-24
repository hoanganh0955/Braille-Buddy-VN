#include <assert.h>
#include <string.h>
#include "../firmware/VietnameseCatalog.h"
using namespace bb;
int main() {
  int allowed=0;
  for (const Letter &letter: vietnameseLetters) if (letter.verified) ++allowed;
#if defined(BB_ALLOW_SOURCE_VERIFIED_CONTENT)
  assert(allowed==29);
#else
  assert(allowed==0);
#endif
  assert(strcmp(vietnameseLetters[1].utf8,"ă")==0);
  assert(vietnameseLetters[1].cells[0]==28);
  assert(vietnameseLetters[6].cells[0]==46);
}
