#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
#include <cstdio>
#define CONFIG_IDF_TARGET_ESP32 1
#define CONFIG_IDF_TARGET_ESP32P4 0
class IPAddress {
 uint32_t a=0;
 public:
 explicit IPAddress(uint32_t x=0):a(x){}
 IPAddress(uint8_t x,uint8_t y,uint8_t z,uint8_t w):a(uint32_t(x)|(uint32_t(y)<<8)|(uint32_t(z)<<16)|(uint32_t(w)<<24)){}
 explicit operator uint32_t()const{return a;}
 bool operator==(IPAddress o)const{return a==o.a;}
 bool operator!=(IPAddress o)const{return a!=o.a;}
 std::string toString()const{char s[20];std::snprintf(s,sizeof s,"%u.%u.%u.%u",unsigned(a&255),unsigned((a>>8)&255),unsigned((a>>16)&255),unsigned(a>>24));return s;}
};
struct SerialMock {template<class... T> void printf(const char*,T...){} void println(const char*){}};
static SerialMock Serial;
