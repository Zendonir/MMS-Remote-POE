#pragma once
#include <stdint.h>
namespace netpolicy {
constexpr uint32_t DHCP_WAIT_MS=10000;
constexpr uint32_t RETRY_MS=1000;
inline bool due(uint32_t now,uint32_t since,uint32_t delay){return uint32_t(now-since)>=delay;}
// Raw IPv4 values use network byte order (same as Arduino IPAddress conversion).
inline bool peerOnLan(uint32_t ip,uint32_t mask,uint32_t candidate){
 return ip&&mask&&candidate&&candidate!=ip&&candidate!=(ip&mask)&&candidate!=(ip|~mask)&&((ip&mask)==(candidate&mask));
}
inline bool overlaps(uint32_t a,uint32_t am,uint32_t b,uint32_t bm){return am&&bm&&((a&(am&bm))==(b&(am&bm)));}
}
