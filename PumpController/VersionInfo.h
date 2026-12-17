#pragma once
#include "Protocol.h"
namespace fwversion {
constexpr uint8_t MAJOR=0,MINOR=12,PATCH=0;
constexpr char TEXT[]="0.12.0";
constexpr char QUERY[]="PUP7VERS";
inline void encode(uint8_t* b){for(uint8_t i=0;i<proto::SIZE;i++)b[i]=0;b[0]='P';b[1]='B';b[2]='V';b[3]=1;b[4]=MAJOR;b[5]=MINOR;b[6]=PATCH;proto::wr16(b+18,proto::crc(b,18));}
// +1 means zero represents no verified reply; old AVR status frames cannot match PBV.
inline uint32_t decode(const uint8_t* b){if(b[0]!='P'||b[1]!='B'||b[2]!='V'||b[3]!=1||proto::rd16(b+18)!=proto::crc(b,18))return 0;for(uint8_t i=7;i<18;i++)if(b[i])return 0;return ((uint32_t(b[4])<<16)|(uint32_t(b[5])<<8)|b[6])+1;}
}
