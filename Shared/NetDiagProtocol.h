#pragma once
#include "Protocol.h"
namespace netdiag {
constexpr uint16_t PORT=42112;
constexpr uint32_t PERIOD=500, TIMEOUT=1800;
constexpr uint8_t SIZE=35, REQUEST=1, REPLY=2;
struct Stats {uint32_t writes,replies,errors,timeouts,invalid;uint8_t lastWriteCode,lastReadBytes,ap; Stats(uint32_t w=0,uint32_t r=0,uint32_t e=0,uint32_t t=0,uint32_t i=0,uint8_t wc=255,uint8_t rb=255,uint8_t apOn=0):writes(w),replies(r),errors(e),timeouts(t),invalid(i),lastWriteCode(wc),lastReadBytes(rb),ap(apOn){} };
inline void encode(uint8_t* b,uint8_t type,uint32_t nonce,const Stats& stats=Stats{}){
 b[0]='P';b[1]='B';b[2]='N';b[3]='D';b[4]=3;b[5]=type;
 proto::wr32(b+6,nonce);proto::wr32(b+10,stats.writes);proto::wr32(b+14,stats.replies);proto::wr32(b+18,stats.errors);proto::wr32(b+22,stats.timeouts);proto::wr32(b+26,stats.invalid);b[30]=stats.lastWriteCode;b[31]=stats.lastReadBytes;b[32]=stats.ap;proto::wr16(b+33,proto::crc(b,33));
}
inline bool decode(const uint8_t* b,size_t n,uint8_t type,uint32_t& nonce,Stats* stats=nullptr){
 if(n!=SIZE||b[0]!='P'||b[1]!='B'||b[2]!='N'||b[3]!='D'||b[4]!=3||b[5]!=type||proto::rd16(b+33)!=proto::crc(b,33))return false;
 nonce=proto::rd32(b+6);if(stats&&nonce)*stats=Stats{proto::rd32(b+10),proto::rd32(b+14),proto::rd32(b+18),proto::rd32(b+22),proto::rd32(b+26),b[30],b[31],b[32]};return nonce!=0;
}
struct Heartbeat {
 bool seen=false;uint32_t pending=0,lastGood=0;
 void reset(){seen=false;pending=0;lastGood=0;}
 void sent(uint32_t nonce){pending=nonce;}
 bool accept(uint32_t nonce,uint32_t now){if(!pending||nonce!=pending)return false;pending=0;received(now);return true;}
 void received(uint32_t now){seen=true;lastGood=now;}
 bool live(uint32_t now)const{return seen&&!proto::elapsed(now,lastGood,TIMEOUT);}
};
}
