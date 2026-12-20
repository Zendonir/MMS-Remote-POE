#include "../RemotePanel/InputLog.h"
#include <cassert>
#include <iostream>
int main(){panel::InputLog log;panel::InputEvent out[panel::InputLog::CAPACITY];assert(log.copy(out)==0);log.add(123,1,2,-1,true);assert(log.copy(out)==1&&out[0].seq==1&&out[0].us==123&&out[0].source==1&&out[0].value==2&&out[0].accum==-1&&out[0].step==1);
 for(uint32_t i=2;i<=300;i++)log.add(i,5,uint8_t(i&31));
 assert(log.copy(out)==128);for(unsigned i=0;i<128;i++){assert(out[i].seq==173+i);assert(out[i].us==173+i);}std::cout<<"Input log: ordered events, bounded ring and overflow verified\n";}
