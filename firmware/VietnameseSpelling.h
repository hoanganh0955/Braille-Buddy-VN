#pragma once
#include <stdint.h>
#include <string.h>

namespace bb {
// Tone cells and their position: Circular 15/2019/TT-BGDDT, PDF pages 4, 7 and 8.
// The tone stands after the initial (also after "qu", and after "gi" unless the
// rhyme itself starts with i) and before the rhyme, so the vowels that follow it
// are exactly the ones it can belong to.
struct Tone { uint8_t cell; const char *audioPath; };
constexpr uint8_t toneCount=5;
constexpr Tone vietnameseTones[toneCount]={
  {48,"/audio/system/tone_huyen.wav"},{20,"/audio/system/tone_sac.wav"},
  {34,"/audio/system/tone_hoi.wav"},{36,"/audio/system/tone_nga.wav"},
  {32,"/audio/system/tone_nang.wav"}};
struct Vowel { const char *plain; bool marked; const char *toned[toneCount]; };
constexpr Vowel vietnameseVowels[12]={
  {"a",false,{"à","á","ả","ã","ạ"}},
  {"ă",true,{"ằ","ắ","ẳ","ẵ","ặ"}},
  {"â",true,{"ầ","ấ","ẩ","ẫ","ậ"}},
  {"e",false,{"è","é","ẻ","ẽ","ẹ"}},
  {"ê",true,{"ề","ế","ể","ễ","ệ"}},
  {"i",false,{"ì","í","ỉ","ĩ","ị"}},
  {"o",false,{"ò","ó","ỏ","õ","ọ"}},
  {"ô",true,{"ồ","ố","ổ","ỗ","ộ"}},
  {"ơ",true,{"ờ","ớ","ở","ỡ","ợ"}},
  {"u",false,{"ù","ú","ủ","ũ","ụ"}},
  {"ư",true,{"ừ","ứ","ử","ữ","ự"}},
  {"y",false,{"ỳ","ý","ỷ","ỹ","ỵ"}}};
inline int8_t vowelIndex(const char *utf8) {
  for (int8_t i=0;i<12;++i) if (!strcmp(vietnameseVowels[i].plain,utf8)) return i;
  return -1;
}
// Which of `count` consecutive vowels carries the tone in ordinary writing:
// the last one with its own mark (ươ -> ơ), else the middle or the first,
// or the second of two when a consonant follows (hoàn but hòa).
inline uint8_t tonePosition(const int8_t *vowels,uint8_t count,bool consonantFollows) {
  for (uint8_t i=count;i>0;--i) if (vietnameseVowels[vowels[i-1]].marked) return i-1;
  if (count>=3) return 1;
  return count==2 && consonantFollows?1:0;
}
}
