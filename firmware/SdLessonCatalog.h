#pragma once
#include <Arduino.h>
#include <cJSON.h>
#include <string.h>
#include "StorageManager.h"
#include "VietnameseCatalog.h"

namespace bb {
// Fixed RAM catalog. JSON and checksums are read from SPI microSD; no lesson
// JSON or audio file is retained open. Native C++ owns all policy and progress.
class SdLessonCatalog {
 public:
  bool begin(StorageManager &storage) {
    storage_=&storage;
    for (uint8_t i=0;i<29;++i) {
      letters_[i]=vietnameseLetters[i];
      letters_[i].verified=false;
      letters_[i].cellCount=0;
      memset(letters_[i].cells,0,sizeof(letters_[i].cells));
    }
    if (storage.manifestStatus()!=StorageManager::ManifestStatus::Valid) return false;
    cJSON *dataset=storage.readJson("/datasets/braille_vi.json");
    if (!dataset) return false;
    const cJSON *schema=cJSON_GetObjectItemCaseSensitive(dataset,"schema");
    const cJSON *mappings=cJSON_GetObjectItemCaseSensitive(dataset,"mappings");
    bool okay=cJSON_IsNumber(schema) && schema->valueint==1 && cJSON_IsObject(mappings);
    for (uint8_t i=0;i<29 && okay;++i) {
      const cJSON *item=cJSON_GetObjectItemCaseSensitive(mappings,letters_[i].utf8);
      const cJSON *status=cJSON_GetObjectItemCaseSensitive(item,"status");
      const cJSON *cells=cJSON_GetObjectItemCaseSensitive(item,"cells");
      if (!cJSON_IsString(status) || !cJSON_IsArray(cells) ||
          cJSON_GetArraySize(cells)<1 || cJSON_GetArraySize(cells)>maxCellsPerLetter) {
        okay=false; break;
      }
      const bool approved=strcmp(status->valuestring,"INSTRUCTOR_APPROVED")==0 &&
                          storage.contentApproved() && vietnameseLetters[i].verified;
      const bool source=strcmp(status->valuestring,"SOURCE_VERIFIED")==0 &&
                        bbSourceContentEnabled;
      const bool allowed=approved || source;
      if (strcmp(status->valuestring,"INSTRUCTOR_APPROVED")!=0 &&
          strcmp(status->valuestring,"SOURCE_VERIFIED")!=0) { okay=false; break; }
      const uint8_t count=uint8_t(cJSON_GetArraySize(cells));
      for (uint8_t j=0;j<count;++j) {
        const cJSON *mask=cJSON_GetArrayItem(cells,j);
        if (!cJSON_IsNumber(mask) || mask->valueint<1 || mask->valueint>63) {
          okay=false; break;
        }
        letters_[i].cells[j]=uint8_t(mask->valueint);
      }
      if (approved && (count!=vietnameseLetters[i].cellCount ||
                       memcmp(letters_[i].cells,vietnameseLetters[i].cells,count)!=0))
        okay=false; // SD cannot replace a mapping approved in the firmware image.
      letters_[i].cellCount=count;
      letters_[i].verified=allowed;
    }
    cJSON_Delete(dataset);
    if (!okay) {
      for (Letter &letter: letters_) { letter.verified=false; letter.cellCount=0; }
    }
    ready_=okay;
    return okay;
  }
  bool loadLesson(uint8_t number) {
    if (!ready_ || number<1 || number>6) return false;
    char path[32];
    snprintf(path,sizeof(path),"/lessons/lesson%02u.json",number);
    cJSON *lesson=storage_->readJson(path);
    if (!lesson) return false;
    const cJSON *schema=cJSON_GetObjectItemCaseSensitive(lesson,"schema");
    const cJSON *index=cJSON_GetObjectItemCaseSensitive(lesson,"number");
    const cJSON *items=cJSON_GetObjectItemCaseSensitive(lesson,"letters");
    bool okay=cJSON_IsNumber(schema) && schema->valueint==1 &&
              cJSON_IsNumber(index) && index->valueint==number && cJSON_IsArray(items);
    uint8_t offset=0,expected=0;
    for (uint8_t i=0;i<29;++i) if (letters_[i].lesson==number) ++expected;
    if (!okay || cJSON_GetArraySize(items)!=expected) okay=false;
    for (uint8_t i=0;i<29 && okay;++i) if (letters_[i].lesson==number) {
      const cJSON *value=cJSON_GetArrayItem(items,offset++);
      if (!cJSON_IsString(value) || strcmp(value->valuestring,letters_[i].utf8)!=0)
        okay=false;
    }
    cJSON_Delete(lesson);
    return okay;
  }
  const Letter *letters() const { return letters_; }
  bool ready() const { return ready_; }
 private:
  StorageManager *storage_=nullptr;
  Letter letters_[29]{};
  bool ready_=false;
};
}
