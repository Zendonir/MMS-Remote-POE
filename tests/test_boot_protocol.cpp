#include "../Gateway/UpdateBundle.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){const char *s="123456789";uint32_t c=0xffffffffUL;for(int i=0;i<9;++i)c=bcrc32byte(c,(uint8_t)s[i]);assert((c^0xffffffffUL)==0xcbf43926UL);assert(bcrc16((const uint8_t*)s,9)==0x4b37);uint8_t h[FW_HEADER]={'P','U','P','7',FW_PUMP};bw16(h+8,APP_LIMIT);Bundle b;assert(bundleDecode(h,b)&&b.size==APP_LIMIT);for(unsigned i=0;i<256;++i){h[4]=i;assert(bundleDecode(h,b)==(i==FW_PANEL||i==FW_GATEWAY||i==FW_PUMP));}h[4]=FW_PUMP;h[5]=1;assert(!bundleDecode(h,b));h[5]=0;bw16(h+8,APP_LIMIT+16);assert(!bundleDecode(h,b));puts("Boot protocol: CRC reference vectors, all role bytes, bounds and reserved-field checks passed");}
