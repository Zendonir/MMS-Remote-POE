#pragma once
#include "Arduino.h"
#define ETH_PHY_LAN8720 0
#define ETH_CLOCK_GPIO0_IN 0
struct EthMock {
 bool link=false,configured=false,fail=false,lease=false; unsigned dhcpCalls=0,staticCalls=0;
 IPAddress ip,mask;
 bool begin(int,int,int,int,int,int){return true;}
 bool setHostname(const char*){return true;}
 bool linkUp()const{return link;}
 bool hasIP()const{return lease;}
 IPAddress localIP()const{return ip;}
 IPAddress subnetMask()const{return mask;}
 bool config(IPAddress a,IPAddress,IPAddress m,IPAddress,IPAddress){if(fail)return false;ip=a;mask=m;lease=false;if(uint32_t(a)){++staticCalls;configured=true;}else{++dhcpCalls;configured=false;}return true;}
 void offer(IPAddress a,IPAddress m=IPAddress(255,255,255,0)){ip=a;mask=m;lease=true;}
};
static EthMock ETH;
