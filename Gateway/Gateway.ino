#include <Arduino.h>
#include <Wire.h>
#include <atomic>
#include "EthernetConfig.h"
#include "Protocol.h"
#include "VersionInfo.h"
#include "NetDiag.h"
netdiag::Service diagnostics;
NetworkServer server(proto::PORT);NetworkClient client;
uint8_t rx[proto::SIZE];size_t used=0;uint32_t lastRx=0;bool running=false,connected=false,haveSeq=false,waiting=false;
uint32_t session=0,requestAt=0;uint16_t seq=0;
uint32_t lastPump=0;bool seenPump=false;
proto::Frame lastStatus{};
std::atomic<uint32_t> pumpVersion{0};uint32_t versionAt=0;bool versionQueried=false;
std::atomic<bool> updatePause{false},pauseAck{false};
void drop(){pumpVersion.store(0);versionQueried=false;seenPump=false;client.stop();connected=false;used=0;haveSeq=false;waiting=false;}
bool sendI2C(const uint8_t* b){Wire.beginTransmission(proto::ADDR);Wire.write(b,proto::SIZE);uint8_t e=Wire.endTransmission();diagnostics.local.lastWriteCode=e;if(e){++diagnostics.local.errors;return false;}++diagnostics.local.writes;return true;}
bool readI2C(uint8_t*b){size_t n=Wire.requestFrom(uint8_t(proto::ADDR),size_t(proto::SIZE),true);diagnostics.local.lastReadBytes=uint8_t(n);if(n!=proto::SIZE){while(Wire.available())Wire.read();return false;}for(uint8_t i=0;i<proto::SIZE;i++)b[i]=Wire.read();return true;}
// Optional version query follows a completed control exchange, never during an update.
// A legacy AVR simply returns its old status frame; report unknown instead of guessing.
void queryPumpVersion(uint32_t now){if(versionQueried&&!proto::elapsed(now,versionAt,5000))return;versionAt=now;versionQueried=true;Wire.beginTransmission(proto::ADDR);Wire.write((const uint8_t*)fwversion::QUERY,8);if(Wire.endTransmission()!=0){pumpVersion.store(0);return;}uint8_t b[proto::SIZE];pumpVersion.store(readI2C(b)?fwversion::decode(b):0);}
#include "PumpBootUpdate.h"
#include "CentralWeb.h"
void setup(){Serial.begin(115200);Serial.printf("Gateway %s\n",fwversion::TEXT);Serial.printf("I2C SDA=%u SCL=%u 100kHz\n",unsigned(PIN_SDA),unsigned(PIN_SCL));if(!Wire.begin(PIN_SDA,PIN_SCL,100000))Serial.println("I2C init failed");Wire.setTimeOut(20);if(!startEthernet(10))Serial.println("ETH setup failed");startCentral();Serial.println(BOARD_PROFILE);}
void loop(){uint32_t now=millis();if(pollEthernet(now)){drop();if(running){server.end();running=false;}}diagnostics.poll(ethReady(),true,now);publishGateway(now);if(updatePause.load()){if(!pauseAck.load()){drop();if(running){server.end();running=false;}pauseAck.store(true);}delay(2);return;}pauseAck.store(false);if(!ethReady()){if(connected)drop();if(running){server.end();running=false;}delay(2);return;}if(!running){server.begin();running=true;}
 if(!connected){NetworkClient c=server.accept();if(c){if(!diagnostics.live(now)||c.remoteIP()!=diagnostics.peerIP()||c.localIP()!=ETH.localIP()){c.stop();return;}client=c;client.setNoDelay(true);connected=true;lastRx=now;}else{delay(1);return;}}
 if(!diagnostics.live(now)||client.remoteIP()!=diagnostics.peerIP()||!client.connected()||proto::elapsed(now,lastRx,proto::TIMEOUT)){drop();return;}
 if(waiting){uint8_t b[proto::SIZE];proto::Frame s;if(readI2C(b)&&proto::decode(b,s)&&s.type==proto::STATUS&&s.session==session&&s.seq==seq){++diagnostics.local.replies;seenPump=(s.flags&proto::LINK);lastPump=now;lastStatus=s;if(client.write(b,sizeof b)!=sizeof b){drop();return;}waiting=false;if(seenPump)queryPumpVersion(now);}else if(proto::elapsed(now,requestAt,100)){++diagnostics.local.timeouts;drop();return;}delay(2);return;}
 while(client.available()&&used<proto::SIZE){int v=client.read();if(v<0)break;rx[used++]=uint8_t(v);}
 if(used==proto::SIZE){proto::Frame f;if(!proto::decode(rx,f)||!proto::validCmd(f)||(haveSeq&&(f.session!=session||!proto::newer(f.seq,seq)))){++diagnostics.local.invalid;drop();return;}
  if(!sendI2C(rx)){drop();return;}session=f.session;seq=f.seq;haveSeq=true;lastRx=now;requestAt=now;waiting=true;used=0;}
 delay(1);}
