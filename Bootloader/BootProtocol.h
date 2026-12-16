#pragma once
#include <stdint.h>
#define BOOT_ADDR 0x29
#define APP_LIMIT 0x7000u
#define BOOT_FRAME 24u
#define BOOT_RESP 8u
#define BOOT_EE 1022u
#define BOOT_VALID 0xA5u
#define BOOT_VALID_INV 0x5Au
#define BC_PING 1u
#define BC_BEGIN 2u
#define BC_DATA 3u
#define BC_COMMIT 4u
#define BC_OK 0u
#define BC_BAD 1u
#define BC_ORDER 2u
#define BC_VERIFY 3u
static inline uint16_t br16(const uint8_t*p){return (uint16_t)p[0]|((uint16_t)p[1]<<8);}
static inline uint32_t br32(const uint8_t*p){return (uint32_t)br16(p)|((uint32_t)br16(p+2)<<16);}
static inline void bw16(uint8_t*p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static inline uint16_t bcrc16(const uint8_t*p,uint16_t n){uint16_t c=0xffff;while(n--){c^=*p++;for(uint8_t i=0;i<8;i++)c=(c&1)?(c>>1)^0xa001:c>>1;}return c;}
static inline uint32_t bcrc32byte(uint32_t c,uint8_t v){c^=v;for(uint8_t i=0;i<8;i++)c=(c&1)?(c>>1)^0xedb88320UL:c>>1;return c;}
