#pragma once
#include <esp_app_format.h>
#include "BootProtocol.h"
inline bool imageMatches(const uint8_t* b,size_t n){
 if(n<24||b[0]!=0xe9)return false;
#if CONFIG_IDF_TARGET_ESP32P4
 return br16(b+12)==ESP_CHIP_ID_ESP32P4;
#else
 return br16(b+12)==ESP_CHIP_ID_ESP32;
#endif
}
