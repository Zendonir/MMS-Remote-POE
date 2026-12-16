#pragma once
#include "BootProtocol.h"
#define FW_PORT 42113
#define FW_HEADER 16
#define FW_PANEL 1
#define FW_GATEWAY 2
#define FW_PUMP 3
#define FW_MAX_ESP 0x300000UL
// Local isolated network only. Change identically on both ESP32s before flashing.
static const char FW_KEY[]="PUP7-9e0db27e9343d881";
struct Bundle {uint8_t role;uint32_t size,crc;};
static inline bool bundleDecode(const uint8_t*p,Bundle& b){if(p[0]!='P'||p[1]!='U'||p[2]!='P'||p[3]!='7'||p[5]||p[6]||p[7])return false;b.role=p[4];b.size=br32(p+8);b.crc=br32(p+12);return b.role==FW_PUMP?b.size==APP_LIMIT:((b.role==FW_PANEL||b.role==FW_GATEWAY)&&b.size>256&&b.size<=FW_MAX_ESP);}
