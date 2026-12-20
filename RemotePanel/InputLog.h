#pragma once
#include <stdint.h>
#include <stddef.h>
namespace panel {
// Bounded diagnostic-only ring. Caller serializes reads and writes.
struct InputEvent {uint32_t seq,us;uint8_t source,value;int8_t accum;uint8_t step;};
struct InputLog {
 static constexpr size_t CAPACITY=128;
 InputEvent data[CAPACITY]{};size_t head=0,count=0;uint32_t seq=0;
 void add(uint32_t us,uint8_t source,uint8_t value,int8_t accum=0,bool step=false){
  data[head]={++seq,us,source,value,accum,uint8_t(step)};head=(head+1)%CAPACITY;if(count<CAPACITY)++count;
 }
 size_t copy(InputEvent* out)const{for(size_t i=0;i<count;i++)out[i]=data[(head+CAPACITY-count+i)%CAPACITY];return count;}
};
}
