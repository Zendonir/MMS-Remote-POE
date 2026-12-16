#pragma once
#include <Arduino.h>
#include <Network.h>
#include <ETH.h>
#include <atomic>
#include "BoardProfile.h"
#include "NetPolicy.h"
// Only the control loop configures Ethernet. Web task observes published state.
namespace ethcfg {
static uint8_t hostId=0;
static bool initialized=false,wasLink=false,dhcpActive=false,fallback=false,hasLease=false;
static uint32_t since=0,retryAt=0,lastIp=0,lastMask=0;
static std::atomic<uint32_t> ip{0};
// 0=down, 1=waiting for DHCP, 2=DHCP, 3=fallback, 4=AP subnet conflict, 5=config error
static std::atomic<uint8_t> mode{0};
inline bool requestDhcp(){const IPAddress zero(0,0,0,0);return ETH.config(zero,zero,zero,zero,zero);}
}
inline bool startEthernet(uint8_t host){Network.begin();
#if CONFIG_IDF_TARGET_ESP32P4
 #if !defined(ETH_PHY_MDC) || !defined(ETH_PHY_MDIO) || !defined(ETH_PHY_POWER)
 #error Select Waveshare ESP32-P4-POE-ETH board profile in ESP32 board package
 #endif
 static_assert(SDA==7 && SCL==8,"Select Waveshare ESP32-P4-POE-ETH, not generic P4");
 static_assert(ETH_PHY_MDC==31 && ETH_PHY_MDIO==52 && ETH_PHY_POWER==51,"Wrong P4 Ethernet board profile");
 if(!ETH.begin())return false;
#else
 if(!ETH.begin(ETH_PHY_LAN8720,1,23,18,16,ETH_CLOCK_GPIO0_IN))return false;
#endif
 ethcfg::hostId=host;ethcfg::initialized=true;
 ETH.setHostname(host==10?"pumpgateway":"pumppanel");
 return true;
}
// Returns true when the usable Ethernet IP/subnet changes (including link loss).
// Do not change IP while a valid DHCP lease exists; fallback remains until link cycle/reboot.
inline bool pollEthernet(uint32_t now){using namespace ethcfg;
 uint32_t cur=0,mask=0;uint8_t state=0;
 if(!initialized||!ETH.linkUp()){
  wasLink=false;dhcpActive=false;fallback=false;hasLease=false;
 }else{
  if(!wasLink){wasLink=true;since=now;retryAt=now-netpolicy::RETRY_MS;dhcpActive=false;fallback=false;hasLease=false;}
  if(!dhcpActive&&!fallback&&netpolicy::due(now,retryAt,netpolicy::RETRY_MS)){
   retryAt=now;dhcpActive=requestDhcp();since=now;
  }
  if(dhcpActive&&!fallback){
   if(ETH.hasIP()&&uint32_t(ETH.localIP())!=0){hasLease=true;}
   else if(hasLease){hasLease=false;since=now;}
   const bool apConflict=hasLease&&netpolicy::overlaps(uint32_t(ETH.localIP()),uint32_t(ETH.subnetMask()),uint32_t(IPAddress(192,168,4,0)),uint32_t(IPAddress(255,255,255,0)));
   if(apConflict||(!hasLease&&netpolicy::due(now,since,netpolicy::DHCP_WAIT_MS))){
    if(apConflict)Serial.println("ETH: DHCP kollidiert mit AP-Subnetz; Fallback");
    const IPAddress zero(0,0,0,0);
    fallback=ETH.config(IPAddress(192,168,77,hostId),zero,IPAddress(255,255,255,0),zero,zero);
    if(!fallback){dhcpActive=false;retryAt=now;}
   }
  }
  if(fallback){state=3;if(ETH.localIP()==IPAddress(192,168,77,hostId)){cur=uint32_t(ETH.localIP());mask=uint32_t(ETH.subnetMask());}}
  else if(dhcpActive){state=hasLease?2:1;if(hasLease&&ETH.hasIP()){cur=uint32_t(ETH.localIP());mask=uint32_t(ETH.subnetMask());}}
  else state=5;
  // Reject overlapping addresses even if the driver unexpectedly reports one.
  if(cur&&netpolicy::overlaps(cur,mask,uint32_t(IPAddress(192,168,4,0)),uint32_t(IPAddress(255,255,255,0)))){cur=mask=0;state=4;}
  if(!mask)cur=0;
 }
 bool changed=cur!=lastIp||mask!=lastMask;
 if(changed){lastIp=cur;lastMask=mask;Serial.printf("ETH: %s (%u)\n",IPAddress(cur).toString().c_str(),unsigned(state));}
 ip.store(cur);mode.store(state);return changed;
}
inline bool ethReady(){const uint32_t current=ethcfg::ip.load();return current&&ETH.linkUp()&&uint32_t(ETH.localIP())==current;}
inline const char* ethMode(){switch(ethcfg::mode.load()){case 1:return "DHCP wartet";case 2:return "DHCP";case 3:return "Fallback";case 4:return "AP-Subnetzkonflikt";case 5:return "Konfigurationsfehler";default:return "Link fehlt";}}
