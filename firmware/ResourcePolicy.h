#pragma once
#include <stddef.h>
#include <stdint.h>

namespace bb {
constexpr uint32_t maxAudioFileBytes=960128UL;
constexpr uint32_t maxJsonFileBytes=16384UL;
constexpr uint32_t maxManifestBytes=32768UL;
inline bool safeResourcePath(const char *path,bool audioOnly=false) {
  if (!path || path[0]!='/') return false;
  size_t n=0;
  for (const char *p=path;*p;++p) {
    if (++n>95 || *p=='\\' || *p==':' || *p=='%' || *p<' ' || *p>'~') return false;
    if (*p=='.' && (p[1]=='.' || p==path+1 || p[-1]=='/')) return false;
    if (*p=='/' && (p[1]=='/' || p[1]=='\0')) return false;
  }
  if (n<2) return false;
  if (audioOnly) {
    if (n<11) return false;
    const char prefix[]="/audio/";
    for (size_t i=0;i<sizeof(prefix)-1;++i) if (path[i]!=prefix[i]) return false;
    if (path[n-4]!='.' || path[n-3]!='w' ||
        path[n-2]!='a' || path[n-1]!='v') return false;
  }
  return true;
}
}
