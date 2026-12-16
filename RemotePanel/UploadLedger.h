#pragma once
#include <stddef.h>
#include <stdint.h>
#include "BootProtocol.h"
// Application payload only; no PUP header in CRC. Verify before final commit.
struct UploadLedger {
 uint32_t count=0,crc=0xffffffffUL;
 void reset(){count=0;crc=0xffffffffUL;}
 bool accepts(uint32_t offset,size_t n,uint32_t total)const{return offset==count&&count<=total&&n>0&&n<=total-count;}
 void append(const uint8_t* p,size_t n){for(size_t i=0;i<n;++i)crc=bcrc32byte(crc,p[i]);count+=uint32_t(n);}
 uint32_t value()const{return crc^0xffffffffUL;}
 bool complete(uint32_t size,uint32_t expected)const{return count==size&&value()==expected;}
};
