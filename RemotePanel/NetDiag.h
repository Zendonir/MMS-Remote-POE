#pragma once
#include <Arduino.h>
#include <atomic>
#include <lwip/sockets.h>
#include <unistd.h>
#include <esp_system.h>
#include "EthernetConfig.h"
#include "NetDiagProtocol.h"
// Discovery is independent of the command socket. Only one peer is pinned while
// its heartbeat is fresh. This is discovery, not cryptographic authentication.
namespace netdiag {
class Service {
 int fd=-1;Heartbeat beat;bool attempted=false,probeSent=false,reported=false;
 uint32_t bindAt=0,probeAt=0,own=0,mask=0,peer=0;
 std::atomic<uint32_t> publishedPeer{0};
 void send(uint32_t dest,uint8_t type,uint32_t nonce){
  uint8_t b[SIZE];encode(b,type,nonce,type==REPLY?local:Stats{});
  sockaddr_in sa{};sa.sin_family=AF_INET;sa.sin_port=htons(PORT);sa.sin_addr.s_addr=dest;
  sendto(fd,b,sizeof b,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&sa),sizeof sa);
 }
 void report(uint32_t now){bool ok=beat.live(now);if(ok!=reported){reported=ok;Serial.println(ok?"NETDIAG: Gegenstelle OK":"NETDIAG: Gegenstelle fehlt");}}
 void clear(){if(fd>=0){close(fd);fd=-1;}attempted=false;probeSent=false;beat.reset();peer=0;publishedPeer.store(0);own=mask=0;remote=Stats{};}
 bool bindSocket(){
  fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(fd<0)return false;
  int yes=1;
  if(setsockopt(fd,SOL_SOCKET,SO_BROADCAST,&yes,sizeof yes)<0){close(fd);fd=-1;return false;}
  sockaddr_in sa{};sa.sin_family=AF_INET;sa.sin_port=htons(PORT);sa.sin_addr.s_addr=0;
  if(bind(fd,reinterpret_cast<sockaddr*>(&sa),sizeof sa)<0){close(fd);fd=-1;return false;}return true;
 }
 public:
 Stats local,remote;
 uint32_t age(uint32_t now) const {return beat.seen?uint32_t(now-beat.lastGood):UINT32_MAX;}
 bool live(uint32_t now)const{return fd>=0&&peer&&beat.live(now);}
 IPAddress peerIP()const{return IPAddress(publishedPeer.load());}
 void poll(bool ready,bool gateway,uint32_t now){
  const uint32_t ip=ready?uint32_t(ETH.localIP()):0, netmask=ready?uint32_t(ETH.subnetMask()):0;
  if(!ready||!ip||!netmask){clear();report(now);return;}
  if(ip!=own||netmask!=mask){clear();own=ip;mask=netmask;}
  if(peer&&!beat.live(now)){peer=0;publishedPeer.store(0);beat.reset();probeSent=false;remote=Stats{};}
  if(fd<0){if(attempted&&!proto::elapsed(now,bindAt,PERIOD))return;attempted=true;bindAt=now;if(!bindSocket())return;probeSent=false;Serial.println("NETDIAG: UDP discovery 42112 bereit");}
  for(uint8_t i=0;i<4;i++){
   sockaddr_in from{};socklen_t fromLen=sizeof from;uint8_t b[SIZE+1];
   int got=recvfrom(fd,b,sizeof b,MSG_DONTWAIT,reinterpret_cast<sockaddr*>(&from),&fromLen);if(got<0)break;
   uint32_t source=from.sin_addr.s_addr,nonce=0;Stats received;
   if(from.sin_family!=AF_INET||ntohs(from.sin_port)!=PORT||!netpolicy::peerOnLan(own,mask,source)||(peer&&peer!=source))continue;
   if(got!=SIZE||!decode(b,SIZE,gateway?REQUEST:REPLY,nonce,&received))continue;
   if(gateway){peer=source;beat.received(now);publishedPeer.store(peer);send(peer,REPLY,nonce);}
   else if(beat.accept(nonce,now)){peer=source;publishedPeer.store(peer);remote=received;}
  }
  if(!gateway&&(!probeSent||proto::elapsed(now,probeAt,PERIOD))){probeSent=true;probeAt=now;uint32_t nonce=esp_random();if(!nonce)nonce=1;beat.sent(nonce);send(peer?peer:(own|~mask),REQUEST,nonce);}
  report(now);
 }
};
}
