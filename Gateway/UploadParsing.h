#pragma once
#include <Arduino.h>
static bool parseNumber(const String& s,uint32_t& v){if(!s.length()||s.length()>10)return false;uint64_t x=0;for(unsigned i=0;i<s.length();i++){if(s[i]<'0'||s[i]>'9')return false;x=x*10+s[i]-'0';if(x>UINT32_MAX)return false;}v=x;return true;}
static int nibble(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static bool unhex(const String& s,uint8_t* out,size_t cap,size_t& len){if(s.length()%2||s.length()/2>cap)return false;len=s.length()/2;for(size_t i=0;i<len;i++){int a=nibble(s[2*i]),b=nibble(s[2*i+1]);if(a<0||b<0)return false;out[i]=uint8_t(a*16+b);}return true;}
