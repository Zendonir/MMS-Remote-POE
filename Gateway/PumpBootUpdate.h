#pragma once
#include "BootProtocol.h"
static String pumpBootError;
static bool bootCmd(uint8_t cmd,uint16_t offset,const uint8_t*data,uint16_t expect,uint32_t wait=20){uint8_t b[BOOT_FRAME]={0xb7,cmd},r[BOOT_RESP];bw16(b+2,offset);if(data)memcpy(b+4,data,16);bw16(b+22,bcrc16(b,22));Wire.beginTransmission(BOOT_ADDR);Wire.write(b,sizeof b);uint8_t e=Wire.endTransmission();if(e){pumpBootError="I2C TX cmd "+String(cmd)+" offset "+String(offset)+" code "+String(e);return false;}delay(wait);size_t n=Wire.requestFrom(uint8_t(BOOT_ADDR),size_t(BOOT_RESP),true);if(n!=BOOT_RESP){while(Wire.available())Wire.read();pumpBootError="I2C RX cmd "+String(cmd)+" offset "+String(offset)+" bytes "+String(n);return false;}for(auto& x:r)x=Wire.read();bool ok=r[0]==0xb7&&r[1]==cmd&&r[2]==BC_OK&&br16(r+6)==bcrc16(r,6)&&(cmd==BC_PING||br16(r+4)==expect)&&(cmd!=BC_COMMIT||r[3]==1);if(!ok)pumpBootError="Boot ACK cmd "+String(cmd)+" offset "+String(offset)+" status "+String(r[2])+" next "+String(br16(r+4));return ok;}
static bool flashPump(const uint8_t* data,uint32_t crc){
 pumpBootError="Steuerpause fehlt";delay(550);if(!pauseAck.load())return false;
 if(!bootCmd(BC_PING,0,nullptr,0)){Wire.beginTransmission(proto::ADDR);Wire.write((const uint8_t*)"PUP7BOOT",8);uint8_t e=Wire.endTransmission();if(e){pumpBootError="App Bootanforderung I2C code "+String(e);return false;}delay(300);if(!bootCmd(BC_PING,0,nullptr,0))return false;}
 uint8_t info[16]={uint8_t(crc),uint8_t(crc>>8),uint8_t(crc>>16),uint8_t(crc>>24)};
 if(!bootCmd(BC_BEGIN,APP_LIMIT,info,0))return false;
 for(uint16_t a=0;a<APP_LIMIT;a+=16){if(!pauseAck.load()){pumpBootError="Steuerpause verloren";return false;}if(!bootCmd(BC_DATA,a,data+a,a+16,20))return false;}
 if(!pauseAck.load()){pumpBootError="Steuerpause verloren";return false;}return bootCmd(BC_COMMIT,APP_LIMIT,nullptr,APP_LIMIT,700);
}
