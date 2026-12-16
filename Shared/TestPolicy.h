#pragma once
#include <stdint.h>
#include "Protocol.h"
namespace testpolicy {
constexpr uint32_t FAST_MS=2000,AIR_MS=3000,COOLANT_MS=10000,KEEP_MS=1500, RUN_MS=60000;
inline uint32_t limit(uint8_t action,bool run=false){if(run&&(action==proto::AIR||action==proto::MANUAL))return RUN_MS;return action==proto::FAST?FAST_MS:action==proto::AIR?AIR_MS:COOLANT_MS;}
}
