#include <Arduino.h>
#include <Wire.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <util/atomic.h>
#include "PumpLogic.h"
#include "BootProtocol.h"
#include "VersionInfo.h"
#include <avr/eeprom.h>
volatile bool bootRequested=false,versionRequested=false;
// v0.11 bench operation: real outputs enabled. Verify output polarity with loads disconnected BEFORE installing this application.
constexpr bool OUTPUTS_ENABLED=true;
#include "BoardProfile.h"
pump::Control control;
volatile uint8_t rx[proto::SIZE],tx[proto::SIZE];volatile bool pending=false;
uint16_t motorHz=0;
ISR(TIMER1_COMPA_vect){PIND=_BV(PD3);}
void setMotor(uint16_t hz){if(hz==motorHz)return; if(hz>pump::FAST_HZ)hz=pump::FAST_HZ;
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){TCCR1B=0;TIMSK1=0;PORTD&=~_BV(PD3);TCNT1=0;if(hz){ // CTC: ISR toggles STEP; rising-edge rate = F_CPU / (2 * 8 * (OCR1A+1))
  uint32_t ticks=(F_CPU+8UL*hz)/(16UL*hz);if(ticks<2)ticks=2;if(ticks>65536UL)ticks=65536UL;OCR1A=uint16_t(ticks-1);TIFR1=_BV(OCF1A);TIMSK1=_BV(OCIE1A);TCCR1B=_BV(WGM12)|_BV(CS11);}}
 motorHz=hz;}
void onReceive(int n){if(n==8){const char magic[]="PUP7BOOT";bool match=true,version=true;for(uint8_t i=0;i<8;i++){int v=Wire.read();if(v!=magic[i])match=false;if(v!=fwversion::QUERY[i])version=false;}if(match){versionRequested=false;bootRequested=true;}if(version)versionRequested=true;}else if(n==proto::SIZE){versionRequested=false;for(uint8_t i=0;i<proto::SIZE;i++)rx[i]=Wire.read();pending=true;}else{while(Wire.available())Wire.read();}}
void onRequest(){uint8_t b[proto::SIZE];if(versionRequested){versionRequested=false;fwversion::encode(b);Wire.write(b,sizeof b);return;}for(uint8_t i=0;i<proto::SIZE;i++)b[i]=tx[i];Wire.write(b,sizeof b);}
void safePin(uint8_t p,bool level){digitalWrite(p,level);pinMode(p,OUTPUT);}
void setup(){MCUSR=0;wdt_disable();safePin(PIN_EN,HIGH);safePin(PIN_STEP,LOW);safePin(PIN_DIR,LOW);safePin(PIN_AIR,LOW);safePin(PIN_LIQ,LOW);safePin(PIN_LED,LOW);pinMode(PIN_AIR_IN,INPUT_PULLUP);pinMode(PIN_COOLANT,INPUT_PULLUP);pinMode(PIN_COOLANT_2,INPUT_PULLUP);TCCR1A=0;TCCR1B=0;TIMSK1=0;
 Wire.begin(proto::ADDR);Wire.onReceive(onReceive);Wire.onRequest(onRequest);wdt_enable(WDTO_1S);}
struct Input {bool stable=false,last=false,init=false;uint32_t change=0;bool read(uint8_t pin,uint32_t now){bool v=digitalRead(pin)==LOW;if(!init){init=true;stable=last=v;change=now;}if(v!=last){last=v;change=now;}if(!v)stable=false;else if(proto::elapsed(now,change,20))stable=true;return stable;}};
Input coolantIn,coolant2In,airIn;
void loop(){wdt_reset();uint32_t now=millis();uint8_t b[proto::SIZE];bool got=false;
 ATOMIC_BLOCK(ATOMIC_RESTORESTATE){if(pending){for(uint8_t i=0;i<proto::SIZE;i++)b[i]=rx[i];pending=false;got=true;}}
 bool request=false;ATOMIC_BLOCK(ATOMIC_RESTORESTATE){request=bootRequested;bootRequested=false;}
 if(request&&!control.live(now)){setMotor(0);digitalWrite(PIN_EN,HIGH);digitalWrite(PIN_AIR,LOW);digitalWrite(PIN_LIQ,LOW);eeprom_update_byte((uint8_t*)BOOT_EE,0);eeprom_busy_wait();wdt_enable(WDTO_15MS);for(;;){}}
 if(got){proto::Frame f;if(proto::decode(b,f))control.accept(f,now);}
 bool coolant1=coolantIn.read(PIN_COOLANT,now),coolant2=coolant2In.read(PIN_COOLANT_2,now),localAir=airIn.read(PIN_AIR_IN,now);const bool testing=control.flags&proto::WEB_COMMAND;const bool coolant=coolant1||coolant2;auto o=control.stepCnc(now,coolant1||(testing&&digitalRead(PIN_COOLANT)==LOW),coolant2||(testing&&digitalRead(PIN_COOLANT_2)==LOW),localAir||(testing&&digitalRead(PIN_AIR_IN)==LOW));
 if(OUTPUTS_ENABLED){if(!o.hz){setMotor(0);digitalWrite(PIN_EN,HIGH);digitalWrite(PIN_LIQ,LOW);}digitalWrite(PIN_AIR,o.air?HIGH:LOW);if(o.hz){digitalWrite(PIN_LIQ,HIGH);digitalWrite(PIN_EN,LOW);setMotor(o.hz);}digitalWrite(PIN_LED,control.live(now)&&control.duration?HIGH:LOW);}
 uint8_t flags=(control.live(now)?proto::LINK:0)|(control.autoReady?proto::ARMED:0)|(coolant?proto::COOLANT:0)|(OUTPUTS_ENABLED&&o.air?proto::AIR_OUT:0)|(OUTPUTS_ENABLED&&o.liquid?proto::LIQ_OUT:0)|(OUTPUTS_ENABLED?proto::OUTPUTS_ENABLED:0)|(control.manualReady?proto::MANUAL_READY:0)|(control.live(now)&&control.manualReady&&(control.flags&proto::MANUAL)?proto::MANUAL_ACTIVE:0);
 // AUX_LOCAL_FAST retains its wire bit for compatibility: it now reports the D7 coolant input.
 proto::Frame status{proto::STATUS,control.session,control.seq,control.selectedFlow,o.remaining,flags,o.state,uint16_t(o.hz|(coolant2?proto::AUX_LOCAL_FAST:0)|(localAir?proto::AUX_LOCAL_AIR:0)|((control.flags&proto::WEB_COMMAND)?proto::AUX_WEB_COMMAND:0))};proto::encode(status,b);ATOMIC_BLOCK(ATOMIC_RESTORESTATE){for(uint8_t i=0;i<proto::SIZE;i++)tx[i]=b[i];}
}
