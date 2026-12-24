#include <assert.h>
#include <vector>
#include "../firmware/PauseDetector.h"
using namespace bb;
// Returns the sample count played before stopping, in 512-byte blocks.
static size_t play(const std::vector<int16_t> &pcm) {
  PauseDetector d; d.reset();
  for (size_t at=0;at<pcm.size();at+=256) {
    const size_t n=pcm.size()-at<256?pcm.size()-at:256;
    if (d.feed(reinterpret_cast<const uint8_t*>(&pcm[at]),n*2)) return at+n;
  }
  return pcm.size();
}
int main() {
  std::vector<int16_t> letter(3000,0);              // leading silence is ignored
  letter.insert(letter.end(),12000,900);            // name
  letter.insert(letter.end(),2000,0);               // short gap inside the name
  letter.insert(letter.end(),1000,-900);
  const size_t nameEnd=letter.size();
  letter.insert(letter.end(),9600,0);
  const size_t answer=letter.size();
  letter.insert(letter.end(),16000,900);
  const size_t stopped=play(letter);
  assert(stopped>=nameEnd+PauseDetector::pauseSamples && stopped<answer);
  assert(play(std::vector<int16_t>(20000,900))==20000);
  assert(play(std::vector<int16_t>(20000,0))==20000);
}
