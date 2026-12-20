#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#if CONFIG_IDF_TARGET_ESP32P4
#include "TftDisplay.h"
#include <driver/gpio.h>
#include "PcntDiag.h"
#else
#include <Adafruit_SH110X.h>
#endif
#include <esp_system.h>
#include "EthernetConfig.h"
#include "Protocol.h"
#include "VersionInfo.h"
#include "PumpLogic.h"
#include "PanelLogic.h"
#include "NetDiag.h"
#include "DebugGate.h"
#include "EncoderLogic.h"
#include "InputLog.h"
#include <esp_timer.h>
#include "AccessConfig.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

struct Settings {uint16_t fstep=10,sstep=10;bool frev=false,srev=false;uint8_t contrast=207;uint16_t manualMinutes=10;};
Settings cfg;
WebServer web(80);
std::atomic<bool> webActive{false};
bool displayOK=false;
std::atomic<bool> fwRequest{false},fwAck{false};
uint32_t csrf=0;
#if !CONFIG_IDF_TARGET_ESP32P4
Adafruit_SH1106G oled(128,64,&Wire,-1,100000,100000);
#endif
netdiag::Service diagnostics;
NetworkClient client;
bool connected=false,waiting=false,haveStatus=false;
uint32_t session=0,attempt=0,lastSent=0,lastReply=0,lastDraw=0,lastSample=0;
uint16_t seq=0,flow=0,spit=0;
uint8_t rx[proto::SIZE];size_t used=0;proto::Frame status{};
panel::ManualLatch manual;
panel::DebugGate test;
uint32_t sentCount=0,replyCount=0,dropCount=0,connectCount=0;
uint16_t rawFlow=0,rawSpit=0;
bool screenActive=false;uint32_t screenAt=0;
struct Button {bool raw=false,stable=false;uint32_t changed=0;bool read(uint8_t pin,uint32_t now){bool v=digitalRead(pin)==LOW;if(v!=raw){raw=v;changed=now;}if(!v)stable=false;else if(proto::elapsed(now,changed,25))stable=true;return stable;}};
Button fastSw,airSw,manualSw;
#if CONFIG_IDF_TARGET_ESP32P4
Button flowSw,spitSw;
bool flowPressed=false,spitPressed=false,flowFine=false,spitFine=false;
#endif
struct DebugRequest {uint8_t action=0;uint32_t id=0,at=0;uint16_t f=0,s=0;bool run=false;};
DebugRequest arming{};
bool webRun=false;
void drop();
bool pumpLive(uint32_t now){return ethReady()&&haveStatus&&!proto::elapsed(now,lastReply,proto::TIMEOUT)&&(status.flags&proto::LINK);}
bool gatewayLive(uint32_t now){return ethReady()&&(diagnostics.live(now)||pumpLive(now));}
const char* mode(uint8_t s){switch(s){case proto::IDLE:return "BEREIT";case proto::AIR_ONLY:return "AIR ONLY";case proto::PREAIR:return "VORLUFT";case proto::SPIT:return "SPIT";case proto::NORMAL:return "COOLANT";case proto::FAST_PUMP:return "FAST PUMP";default:return "STOERUNG";}}
panel::Capture encF,encS;
panel::InputLog inputLog;
uint8_t loggedKeys=255,loggedPump=255;
uint32_t inputLogBoot=0;
int hwFlow=0,hwSpit=0,hwEdgesF=0,hwEdgesS=0;uint8_t hwReady=0;
#if CONFIG_IDF_TARGET_ESP32P4
PcntDiag pcntF,pcntS,pcntEdgesF,pcntEdgesS;
#endif
portMUX_TYPE encoderMux=portMUX_INITIALIZER_UNLOCKED;
panel::Capture readF,readS; // main-loop snapshots, never modified by ISR
bool encoderInterrupts=false;
std::atomic<uint32_t> desired{UINT32_MAX};
std::atomic<bool> encoderReady{false};
uint32_t changedAt=0;bool valuesDirty=false;
uint8_t readAB(uint8_t a,uint8_t b){return (digitalRead(a)?2:0)|(digitalRead(b)?1:0);}
// Source 1..4: IRQ pin; 5: raw panel switches; 6: reported pump inputs; 7/8: initial or polled AB.
void logEncoder(panel::Capture& e,uint8_t ab,uint8_t perStep,uint8_t src,bool irq){
 bool changed=ab!=e.decoder.prev;uint32_t steps=e.steps;e.sample(ab,perStep);
 if(irq||changed)inputLog.add(uint32_t(esp_timer_get_time()),src,ab,e.decoder.accum,e.steps!=steps);
}
void encoderTask(void*){for(;;){portENTER_CRITICAL(&encoderMux);logEncoder(encF,readAB(FLOW_A,FLOW_B),FLOW_EDGES,7,false);logEncoder(encS,readAB(SPIT_A,SPIT_B),SPIT_EDGES,8,false);portEXIT_CRITICAL(&encoderMux);vTaskDelay(1);}}
void logOtherInputs(uint32_t now){
 uint8_t keys=(digitalRead(FAST_PIN)==LOW?1:0)|(digitalRead(AIR_PIN)==LOW?2:0)|(digitalRead(MANUAL_PIN)==LOW?4:0);
#if CONFIG_IDF_TARGET_ESP32P4
 keys|=(digitalRead(FLOW_SW)==LOW?8:0)|(digitalRead(SPIT_SW)==LOW?16:0);
#endif
 // D6 is not independently reported if D7 is active; retain aggregate + D7 and D5.
 uint8_t pumpInputs=pumpLive(now)?uint8_t(8|((status.flags&proto::COOLANT)?1:0)|((status.aux&proto::AUX_LOCAL_FAST)?2:0)|((status.aux&proto::AUX_LOCAL_AIR)?4:0)):0;
 if(keys!=loggedKeys||pumpInputs!=loggedPump){
  portENTER_CRITICAL(&encoderMux);
  if(keys!=loggedKeys){inputLog.add(uint32_t(esp_timer_get_time()),5,keys);loggedKeys=keys;}
  if(pumpInputs!=loggedPump){inputLog.add(uint32_t(esp_timer_get_time()),6,pumpInputs);loggedPump=pumpInputs;}
  portEXIT_CRITICAL(&encoderMux);
 }
}
#if CONFIG_IDF_TARGET_ESP32P4
// Native non-IRAM GPIO interrupt service: any edge on either channel.
// No I/O, allocation, or NVS operations in the handlers.
void flowEdge(void* channel){portENTER_CRITICAL_ISR(&encoderMux);logEncoder(encF,(gpio_get_level(gpio_num_t(FLOW_A))?2:0)|(gpio_get_level(gpio_num_t(FLOW_B))?1:0),FLOW_EDGES,channel?2:1,true);portEXIT_CRITICAL_ISR(&encoderMux);}
void spitEdge(void* channel){portENTER_CRITICAL_ISR(&encoderMux);logEncoder(encS,(gpio_get_level(gpio_num_t(SPIT_A))?2:0)|(gpio_get_level(gpio_num_t(SPIT_B))?1:0),SPIT_EDGES,channel?4:3,true);portEXIT_CRITICAL_ISR(&encoderMux);}
bool startEncoderInterrupts(){
 // If another service is present, do not assume its IRAM configuration.
 if(gpio_install_isr_service(0)!=ESP_OK)return false;
 const gpio_num_t pins[]={gpio_num_t(FLOW_A),gpio_num_t(FLOW_B),gpio_num_t(SPIT_A),gpio_num_t(SPIT_B)};
 unsigned attached=0;
 for(unsigned i=0;i<4;i++){if(gpio_set_intr_type(pins[i],GPIO_INTR_ANYEDGE)!=ESP_OK||gpio_isr_handler_add(pins[i],i<2?flowEdge:spitEdge,reinterpret_cast<void*>(uintptr_t(i&1)))!=ESP_OK)break;++attached;}
 if(attached==4)return true;
 for(unsigned i=0;i<attached;i++)gpio_isr_handler_remove(pins[i]);
 gpio_uninstall_isr_service();return false;
}
#endif
void startPcntDiag(){
#if CONFIG_IDF_TARGET_ESP32P4
 if(pcntF.init(FLOW_A,FLOW_B,true))hwReady|=1;
 if(pcntS.init(SPIT_A,SPIT_B,true))hwReady|=2;
 if(pcntEdgesF.init(FLOW_A,FLOW_B,false))hwReady|=4;
 if(pcntEdgesS.init(SPIT_A,SPIT_B,false))hwReady|=8;
 // PCNT shares the same input pads; retain input pullups for the GPIO sampler.
 gpio_pullup_en(gpio_num_t(FLOW_A));gpio_pullup_en(gpio_num_t(FLOW_B));gpio_pullup_en(gpio_num_t(SPIT_A));gpio_pullup_en(gpio_num_t(SPIT_B));
#endif
}
void samplePcntDiag(){
#if CONFIG_IDF_TARGET_ESP32P4
 if((hwReady&1)&&!pcntF.read(hwFlow))hwReady&=~1;
 if((hwReady&2)&&!pcntS.read(hwSpit))hwReady&=~2;
 if((hwReady&4)&&!pcntEdgesF.read(hwEdgesF))hwReady&=~4;
 if((hwReady&8)&&!pcntEdgesS.read(hwEdgesS))hwReady&=~8;
#endif
}
bool startEncoders(){
 startPcntDiag();
 inputLogBoot=esp_random();encF.begin(readAB(FLOW_A,FLOW_B));encS.begin(readAB(SPIT_A,SPIT_B));
 inputLog.add(uint32_t(esp_timer_get_time()),7,encF.decoder.prev);inputLog.add(uint32_t(esp_timer_get_time()),8,encS.decoder.prev);
#if CONFIG_IDF_TARGET_ESP32P4
 encoderInterrupts=startEncoderInterrupts();if(encoderInterrupts)return true;
 // Preserve basic operation, but expose degraded sampling in diagnostics.
 encF.begin(readAB(FLOW_A,FLOW_B));encS.begin(readAB(SPIT_A,SPIT_B));
#endif
 return xTaskCreate(encoderTask,"encoders",4096,nullptr,3,nullptr)==pdPASS;
}
void loadSettings(){Preferences n;if(!n.begin("panel08",true))return;cfg.fstep=n.getUShort("fstep",10);cfg.sstep=n.getUShort("sstep",10);cfg.frev=n.getBool("frev",false);cfg.srev=n.getBool("srev",false);cfg.contrast=n.getUChar("contrast",207);cfg.manualMinutes=n.getUShort("manualMin",10);uint32_t vals=n.getUInt("values",0);n.end();flow=uint16_t(vals>>16);spit=uint16_t(vals);if(flow>1000)flow=0;if(spit>1000)spit=0;if(cfg.fstep<1||cfg.fstep>100)cfg.fstep=10;if(cfg.sstep<1||cfg.sstep>100)cfg.sstep=10;if(cfg.manualMinutes>60)cfg.manualMinutes=10;}
bool saveSettings(const Settings& s){Preferences n;if(!n.begin("panel08",false))return false;bool ok=true;ok &= n.putUShort("fstep",s.fstep)==2;ok &= n.putUShort("sstep",s.sstep)==2;ok &= n.putBool("frev",s.frev)==1;ok &= n.putBool("srev",s.srev)==1;ok &= n.putUChar("contrast",s.contrast)==1;ok &= n.putUShort("manualMin",s.manualMinutes)==2;n.end();return ok;}
void setContrast(){
#if !CONFIG_IDF_TARGET_ESP32P4
 if(!displayOK)return;Wire.beginTransmission(0x3C);Wire.write(uint8_t(0x00));Wire.write(uint8_t(0x81));Wire.write(cfg.contrast);Wire.endTransmission();
#endif
}
void sampleNow(){samplePcntDiag();uint16_t oldF=flow,oldS=spit;uint32_t v=desired.exchange(UINT32_MAX);if(v!=UINT32_MAX){flow=uint16_t(v>>16);spit=uint16_t(v);}uint16_t fs=cfg.fstep,ss=cfg.sstep;
#if CONFIG_IDF_TARGET_ESP32P4
 bool fp=flowSw.read(FLOW_SW,millis()),sp=spitSw.read(SPIT_SW,millis());
 if(fp&&!flowPressed)flowFine=!flowFine;
 if(sp&&!spitPressed)spitFine=!spitFine;
 flowPressed=fp;spitPressed=sp;
 if(flowFine)fs=1;if(spitFine)ss=1;
#endif
 int32_t df,ds;portENTER_CRITICAL(&encoderMux);df=encF.drain();ds=encS.drain();readF=encF;readS=encS;portEXIT_CRITICAL(&encoderMux);
 flow=panel::adjustUseful(flow,df,fs,cfg.frev,18);spit=panel::adjustUseful(spit,ds,ss,cfg.srev,126);rawFlow=readAB(FLOW_A,FLOW_B);rawSpit=readAB(SPIT_A,SPIT_B);uint32_t now=millis();if(webActive&&webRun&&test.action&&(v!=UINT32_MAX||oldF!=flow||oldS!=spit)){test.flow=flow;test.spit=spit;}if(oldF!=flow||oldS!=spit){changedAt=now;valuesDirty=true;}if(valuesDirty&&proto::elapsed(now,changedAt,1500)){Preferences n;if(n.begin("panel08",false)){if(n.putUInt("values",(uint32_t(flow)<<16)|spit)==4)valuesDirty=false;n.end();}changedAt=now;}}
#if CONFIG_IDF_TARGET_ESP32P4
void formatTenths(char* buf,size_t n,uint16_t v){snprintf(buf,n,"%u.%u",unsigned(v/10),unsigned(v%10));}
void draw(uint32_t now){
 if(!displayOK||!proto::elapsed(now,lastDraw,150))return;lastDraw=now;
 bool net=ethReady(),gw=gatewayLive(now),live=pumpLive(now);
 if(screenActive){if(tftDirty||!signatureValid||previousSignature!=0xffffffffUL){lcdTest();previousSignature=0xffffffffUL;signatureValid=true;tftDirty=false;}return;}
 uint16_t f=pump::flow10(flow),s=(pump::spitMs(spit)+50)/100;
 char a[12],b[12],footer[40];formatTenths(a,sizeof a,f);formatTenths(b,sizeof b,s);
 const char* text="BEREIT";uint16_t color=LCD_MUTED;
 if(webActive){text=test.action?mode(status.state):"WEB STARTET";color=LCD_CYAN;}
 else if(!net){text="ETHERNET FEHLT";color=LCD_RED;}
 else if(!gw){text="GATEWAY FEHLT";color=LCD_RED;}
 else if(!live){text="PUMPBOARD FEHLT";color=LCD_RED;}
 else if(!(status.flags&proto::OUTPUTS_ENABLED)){snprintf(footer,sizeof footer,"TEST: %s",mode(status.state));text=footer;color=LCD_YELLOW;}
 else if(status.state==proto::SPIT){char rest[12];formatTenths(rest,sizeof rest,(status.v2+99)/100);snprintf(footer,sizeof footer,"SPIT REST %s s",rest);text=footer;color=LCD_YELLOW;}
 else if(status.state==proto::NORMAL){text=(status.flags&proto::MANUAL_ACTIVE)?"KUEHLUNG MANUELL":"KUEHLUNG AKTIV";color=LCD_GREEN;}
 else if(status.state==proto::FAST_PUMP||status.state==proto::AIR_ONLY||status.state==proto::PREAIR){text=mode(status.state);color=LCD_YELLOW;}
 else if(!(status.flags&proto::ARMED))text="COOLANT AUS/EIN";
 else if(!(status.flags&proto::MANUAL_READY)||!manual.ready)text="BEDIENUNG AUS";
 else {text=mode(status.state);color=LCD_GREEN;}
 bool ap=gw&&diagnostics.remote.ap;
 uint32_t sig=2166136261UL;auto mix=[&](uint32_t x){sig=(sig^x)*16777619UL;};
 mix(f);mix(s);mix(flow);mix(spit);mix(net);mix(gw);mix(live);mix(ap);mix(flowFine);mix(spitFine);mix(color);mix(webActive.load());mix(digitalRead(FAST_PIN));mix(digitalRead(AIR_PIN));for(const char* c=text;*c;c++)mix(uint8_t(*c));
 if(!tftDirty&&signatureValid&&sig==previousSignature)return;
 lcdBeginFrame();lcdBadge(3,"ETH",net);lcdBadge(63,"GW",gw);lcdBadge(123,"PMP",live);lcdBadge(183,"AP",ap);
 lcdFrame.fillRoundRect(5,43,112,101,7,LCD_CARD);lcdFrame.fillRoundRect(123,43,112,101,7,LCD_CARD);
 lcdText(5,112,53,flowFine?"FLOW *":"FLOW",2,LCD_CYAN);lcdText(123,112,53,spitFine?"SPIT *":"SPIT",2,LCD_YELLOW);
 lcdText(5,112,85,a,strlen(a)>5?2:3,LCD_CYAN);lcdText(123,112,85,b,strlen(b)>5?2:3,LCD_YELLOW);
 char flabel[24],slabel[24];snprintf(flabel,sizeof flabel,"ml/h | %u.%u%%",unsigned(flow/10),unsigned(flow%10));snprintf(slabel,sizeof slabel,"s | %u.%u%%",unsigned(spit/10),unsigned(spit%10));lcdText(5,112,124,flabel,1,LCD_MUTED);lcdText(123,112,124,slabel,1,LCD_MUTED);
 lcdFrame.fillRoundRect(5,153,230,38,7,LCD_CARD);lcdText(5,230,166,text,strlen(text)>18?1:2,color);
 lcdText(5,112,201,"FAST PUMP",1,digitalRead(FAST_PIN)==LOW?LCD_YELLOW:LCD_MUTED);
 lcdText(123,112,201,"AIR ONLY",1,digitalRead(AIR_PIN)==LOW?LCD_YELLOW:LCD_MUTED);
 lcdText(0,240,226,webActive?"WEBBEDIENUNG":fwversion::TEXT,1,LCD_MUTED);
 lcdFlush();previousSignature=sig;signatureValid=true;tftDirty=false;
}
void otaScreen(unsigned pct){if(!displayOK)return;char b[12];snprintf(b,sizeof b,"%u%%",pct);lcdMessage("FIRMWARE UPDATE",b,"NICHT AUSSCHALTEN / STEUERLINK AUS");}
void otaErrorScreen(){if(displayOK)lcdMessage("UPDATE FEHLER","STEUERLINK AUS","NEUSTART / OTA");}
#else
void centered(int x,int width,int y,const char* s,uint8_t size=1){oled.setTextSize(size);int len=strlen(s)*6*size;oled.setCursor(x+(width-len)/2,y);oled.print(s);oled.setTextSize(1);}
void badge(int x,const char* s,bool ok){oled.setCursor(x,1);oled.print(s);int bx=x+21;oled.drawRect(bx,1,7,7,SH110X_WHITE);if(ok)oled.fillRect(bx+2,3,3,3,SH110X_WHITE);}
void formatTenths(char* buf,size_t n,uint16_t v){snprintf(buf,n,"%u.%u",unsigned(v/10),unsigned(v%10));}
void draw(uint32_t now){
 if(!displayOK||!proto::elapsed(now,lastDraw,150))return;lastDraw=now;
 bool net=ethReady(),gw=gatewayLive(now),live=pumpLive(now);
 oled.clearDisplay();oled.setTextColor(SH110X_WHITE);oled.setTextWrap(false);oled.setTextSize(1);
 badge(0,"ETH",net);badge(32,"GW",gw);badge(64,"PMP",live);badge(96,"AP",gw&&diagnostics.remote.ap);oled.drawFastHLine(0,10,128,SH110X_WHITE);
 if(screenActive){oled.clearDisplay();oled.drawRect(0,0,128,64,SH110X_WHITE);for(int y=0;y<64;y+=8)for(int x=0;x<128;x+=8)if(((x+y)/8)%2)oled.fillRect(x,y,8,8,SH110X_WHITE);oled.display();return;}
 if(webActive){centered(0,128,15,"WEBBEDIENUNG");centered(0,128,29,test.action?mode(status.state):"BEFEHL VORBEREITEN");centered(0,128,41,live?"PUMPBOARD OK":"PUMPBOARD FEHLT");centered(0,128,56,test.action?"BEFEHL LAEUFT":"BEFEHL STARTET");oled.display();return;}
 oled.drawFastVLine(63,14,35,SH110X_WHITE);oled.drawFastHLine(0,51,128,SH110X_WHITE);
 #if CONFIG_IDF_TARGET_ESP32P4
 centered(0,63,14,flowFine?"FLOW *":"FLOW");centered(65,63,14,spitFine?"SPIT *":"SPIT");
#else
 centered(0,63,14,"FLOW");centered(65,63,14,"SPIT");
#endif
 char a[10],b[10],footer[22];formatTenths(a,sizeof a,pump::flow10(flow));
 formatTenths(b,sizeof b,(pump::spitMs(spit)+50)/100);
 centered(0,63,25,a,2);centered(65,63,25,b,2);centered(0,63,43,"ml/h SOLL");centered(65,63,43,"Sekunden");
 const char* text="BEREIT";
 if(!net)text="ETHERNET FEHLT";else if(!gw)text="GATEWAY FEHLT";else if(!live)text="WARTE AUF PUMPBOARD";
 else if(!(status.flags&proto::OUTPUTS_ENABLED)){snprintf(footer,sizeof footer,"TEST: %s",(status.flags&proto::MANUAL_ACTIVE)?"MANUELL":mode(status.state));text=footer;}
 else if(status.state==proto::SPIT){formatTenths(b,sizeof b,(status.v2+99)/100);snprintf(footer,sizeof footer,"SPIT REST %s s",b);text=footer;}
 else if(status.state==proto::FAST_PUMP)text="FAST PUMP";
 else if(status.state==proto::PREAIR)text="VORLUFT";
 else if(status.state==proto::NORMAL)text=(status.flags&proto::MANUAL_ACTIVE)?"KUEHLUNG MANUELL":"KUEHLUNG AKTIV";
 else if(status.state==proto::AIR_ONLY)text="AIR ONLY";
 else if(!(status.flags&proto::ARMED))text="COOLANT AUS/EIN";
 else if(!(status.flags&proto::MANUAL_READY)||!manual.ready)text="BEDIENUNG AUS";
 else text=mode(status.state);
 centered(0,128,56,text);oled.display();
}
void otaScreen(unsigned pct){if(!displayOK)return;oled.clearDisplay();oled.setTextColor(SH110X_WHITE);centered(0,128,0,"FIRMWARE UPDATE");centered(0,128,16,"STEUERLINK AUS");char b[12];snprintf(b,sizeof b,"%u%%",pct);centered(0,128,29,b,2);centered(0,128,55,"NICHT AUSSCHALTEN");oled.display();}
void otaErrorScreen(){if(!displayOK)return;oled.clearDisplay();oled.setTextColor(SH110X_WHITE);centered(0,128,0,"UPDATE FEHLER");centered(0,128,20,"STEUERLINK AUS");centered(0,128,45,"NEUSTART / OTA");oled.display();}

#endif
// HTTP runs in a separate task: slow clients must not block the pump loop.
struct Snapshot {
 uint32_t at, pumpAge, gwAge, sent, replies, drops, connects, heap, sessionId;
 uint32_t edgeF,edgeS,fa,fb,sa,sb,invalidF,invalidS,stepsF,stepsS;int hwF,hwS,hwEF,hwES;uint8_t hwReadyMask;bool encIRQ;uint16_t rawF,rawS,f,s,seqNo; bool eth,gw,pump,tcp,fast,air,key,manualOn,canTest,screen,display,ap;
 uint8_t testAction; uint32_t testId; proto::Frame frame;netdiag::Stats gwStats;
};
portMUX_TYPE stateMux=portMUX_INITIALIZER_UNLOCKED;
Snapshot snap{};DebugRequest pending{};uint32_t keepId=0,keepAt=0;bool stopPending=false,screenPending=false;
void drop(){arming=DebugRequest{};portENTER_CRITICAL(&stateMux);pending=DebugRequest{};keepId=0;keepAt=0;stopPending=false;portEXIT_CRITICAL(&stateMux);if(connected)++dropCount;test.reset();webRun=false;webActive.store(false);client.stop();connected=false;waiting=false;used=0;haveStatus=false;manual.reset();}
Settings webSettings, nextSettings;bool settingsPending=false;
void applyPendingSettings(){Settings n;bool changed=false;portENTER_CRITICAL(&stateMux);if(settingsPending){n=nextSettings;settingsPending=false;changed=true;}portEXIT_CRITICAL(&stateMux);if(changed){cfg=n;setContrast();}}
bool otherReleased();
bool localGuard(uint32_t now){return encoderReady.load()&&pumpLive(now)&&!(status.flags&proto::COOLANT)&&!(status.aux&(proto::AUX_LOCAL_FAST|proto::AUX_LOCAL_AIR))&&digitalRead(MANUAL_PIN)==HIGH&&otherReleased();}
bool otherReleased(){return digitalRead(FAST_PIN)==HIGH&&digitalRead(AIR_PIN)==HIGH;}
void publish(uint32_t now){
 static uint32_t last=0;if(!proto::elapsed(now,last,75))return;last=now;
 Snapshot v{};v.at=now;v.eth=ethReady();v.gw=gatewayLive(now);v.pump=pumpLive(now);v.tcp=connected;v.pumpAge=haveStatus?uint32_t(now-lastReply):UINT32_MAX;v.gwAge=diagnostics.age(now);v.rawF=rawFlow;v.rawS=rawSpit;v.edgeF=readF.edges;v.edgeS=readS.edges;v.fa=readF.a;v.fb=readF.b;v.sa=readS.a;v.sb=readS.b;v.invalidF=readF.invalid;v.invalidS=readS.invalid;v.stepsF=readF.steps;v.stepsS=readS.steps;v.encIRQ=encoderInterrupts;v.hwF=hwFlow;v.hwS=hwSpit;v.hwEF=hwEdgesF;v.hwES=hwEdgesS;v.hwReadyMask=hwReady;v.f=flow;v.s=spit;v.fast=digitalRead(FAST_PIN)==LOW;v.air=digitalRead(AIR_PIN)==LOW;v.key=digitalRead(MANUAL_PIN)==LOW;v.manualOn=manual.active;v.canTest=!webActive&&!(status.aux&proto::AUX_WEB_COMMAND)&&localGuard(now)&&!manual.active&&status.state==proto::IDLE&&!(status.flags&(proto::AIR_OUT|proto::LIQ_OUT|proto::MANUAL_ACTIVE));v.screen=screenActive;v.display=displayOK;v.testAction=test.action;v.testId=test.id;v.frame=status;v.gwStats=diagnostics.remote;v.ap=v.gw&&diagnostics.remote.ap;v.sent=sentCount;v.replies=replyCount;v.drops=dropCount;v.connects=connectCount;v.heap=ESP.getFreeHeap();v.sessionId=session;v.seqNo=seq;
 portENTER_CRITICAL(&stateMux);snap=v;portEXIT_CRITICAL(&stateMux);
}
Snapshot snapshot(){Snapshot v;portENTER_CRITICAL(&stateMux);v=snap;portEXIT_CRITICAL(&stateMux);if(proto::elapsed(millis(),v.at,500)){v.pump=false;v.gw=false;v.canTest=false;v.ap=false;}return v;}
// Browser request enters a private test session automatically; wait for AVR neutral ACK.
void pollDebug(uint32_t now){
 DebugRequest r;bool stop,screen;uint32_t kid,kat;portENTER_CRITICAL(&stateMux);r=pending;pending=DebugRequest{};stop=stopPending;stopPending=false;screen=screenPending;screenPending=false;kid=keepId;kat=keepAt;portEXIT_CRITICAL(&stateMux);
 if(screenActive&&proto::elapsed(now,screenAt,3000))screenActive=false;
 if(screen&&displayOK&&!webActive){screenActive=true;screenAt=now;}
 bool permit=localGuard(now);
 if(stop){screenActive=false;drop();return;}
 if(!permit){arming=DebugRequest{};test.reset();if(webActive){webActive.store(false);manual.reset();}return;}
 if(r.action&&!webActive&&!(status.aux&proto::AUX_WEB_COMMAND)&&!manual.active&&status.state==proto::IDLE&&!(status.flags&(proto::AIR_OUT|proto::LIQ_OUT|proto::MANUAL_ACTIVE))&&!proto::elapsed(now,r.at,1000)){screenActive=false;arming=r;webRun=r.run;webActive.store(true);manual.reset();}
 if(arming.action){if(kid!=arming.id||proto::elapsed(now,kat,testpolicy::KEEP_MS)||proto::elapsed(now,arming.at,2500)){arming=DebugRequest{};webActive.store(false);manual.reset();return;}
  if((status.aux&proto::AUX_WEB_COMMAND)&&(status.flags&proto::MANUAL_READY)&&status.state==proto::IDLE){test.start(now,true,arming.action,arming.id,arming.f,arming.s,arming.run);arming=DebugRequest{};}}
 test.tick(now,permit,kid,kat);
 if(webActive&&!arming.action&&!test.action){webActive.store(false);manual.reset();}
}
uint32_t panelOtaCapacity();
void registerPanelUpdater();
static void panelHttpTick();
#include "DebugWeb.h"
#include "PanelUpdate.h"
// USB-C on Waveshare P4 is the UART0 bridge, not native USB CDC.
static bool wireReady=false,ethernetStarted=false;
static uint32_t displayAttempt=0,ethernetAttempt=0;
static void bootLog(const char* msg){
#if CONFIG_IDF_TARGET_ESP32P4
 Serial0.println(msg);Serial0.flush();
#else
 Serial.println(msg);Serial.flush();
#endif
}
static void initDisplay(){
#if CONFIG_IDF_TARGET_ESP32P4
 displayAttempt=millis();bootLog("[TFT] ST7789 SPI SCK=27 MOSI=32 RST=26 DC=23 CS=22");
 if(!lcdFrame.getBuffer()){bootLog("[TFT] framebuffer allocation failed");return;}
 SPI.begin(TFT_SCK,-1,TFT_MOSI,TFT_CS);
 tft.init(240,240,SPI_MODE0);tft.setSPISpeed(16000000);tft.setPanelOrientation();
 // ST7789 SPI is write-only here: driver init is not proof of a connected display.
 displayOK=true;lcdMessage("MMS PANEL",fwversion::TEXT,"ST7789 / SPI");bootLog("[TFT] 240x240, offset 0/0, MADCTL 0x80; visual check required");
#else
 displayAttempt=millis();bootLog("[I2C] init/scan");
 if(!wireReady){wireReady=Wire.begin(PIN_SDA,PIN_SCL,100000);if(!wireReady){bootLog("[I2C] begin failed");return;}Wire.setTimeOut(20);}
 // Only probe the expected OLED and onboard codec; avoid a long full scan on a stuck bus.
 for(uint8_t addr: {uint8_t(0x18),uint8_t(0x3C),uint8_t(0x3D)}){
  Wire.beginTransmission(addr);uint8_t e=Wire.endTransmission();char msg[64];snprintf(msg,sizeof msg,"[I2C] 0x%02X result=%u",unsigned(addr),unsigned(e));bootLog(msg);
 }
 Wire.beginTransmission(0x3C);if(Wire.endTransmission()!=0){bootLog("[OLED] 0x3C missing; continuing");return;}
 displayOK=oled.begin(0x3C,true);bootLog(displayOK?"[OLED] OK":"[OLED] begin failed");
 if(displayOK){oled.clearDisplay();oled.setTextColor(SH110X_WHITE);oled.setCursor(0,0);oled.print("PANEL ");oled.print(fwversion::TEXT);oled.display();setContrast();}
#endif
}
static void initEthernet(){ethernetAttempt=millis();bootLog("[ETH] begin");ethernetStarted=startEthernet(11);bootLog(ethernetStarted?"[ETH] driver OK":"[ETH] driver failed");}
void setup(){
#if CONFIG_IDF_TARGET_ESP32P4
 Serial0.begin(115200,SERIAL_8N1,38,37);
#else
 Serial.begin(115200);
#endif
 delay(100);bootLog("[BOOT] PumpPanel");bootLog(fwversion::TEXT);bootLog(BOARD_PROFILE);
 char msg[100];snprintf(msg,sizeof msg,"[BOOT] reset=%d chip=%s rev=%u heap=%lu",int(esp_reset_reason()),ESP.getChipModel(),unsigned(ESP.getChipRevision()),(unsigned long)ESP.getFreeHeap());bootLog(msg);
 bootLog("[GPIO] begin");pinMode(FAST_PIN,INPUT_PULLUP);pinMode(AIR_PIN,INPUT_PULLUP);pinMode(MANUAL_PIN,INPUT_PULLUP);
#if CONFIG_IDF_TARGET_ESP32P4
 pinMode(FLOW_A,INPUT_PULLUP);pinMode(FLOW_B,INPUT_PULLUP);pinMode(SPIT_A,INPUT_PULLUP);pinMode(SPIT_B,INPUT_PULLUP);pinMode(FLOW_SW,INPUT_PULLUP);pinMode(SPIT_SW,INPUT_PULLUP);
#else
 pinMode(FLOW_A,INPUT);pinMode(FLOW_B,INPUT);pinMode(SPIT_A,INPUT);pinMode(SPIT_B,INPUT_PULLUP);
#endif
 bootLog("[NVS] begin");webActive.store(false);loadSettings();bootLog("[NVS] done");
 bootLog("[ENC] begin");encoderReady.store(startEncoders());bootLog(encoderReady.load()?(encoderInterrupts?"[ENC] IRQ OK":"[ENC] POLL OK"):"[ENC] capture failed");
 initDisplay();initEthernet();bootLog("[HTTP] begin");startPortal();bootLog("[READY] loop");
}
void loop(){
 static uint32_t lastLog=0;uint32_t t=millis();
 if(!fwRequest.load()&&!connected){
  if(!displayOK&&proto::elapsed(t,displayAttempt,10000))initDisplay();
  if(!ethernetStarted&&proto::elapsed(t,ethernetAttempt,10000))initEthernet();
 }
 if(proto::elapsed(t,lastLog,3000)){lastLog=t;char msg[220];snprintf(msg,sizeof msg,"[RUN] DISPLAY=%u ETH=%s IP=%s GW=%u ENC=%u %s FLOW=%u AB=%u edges=%lu SPIT=%u AB=%u edges=%lu",unsigned(displayOK),ethMode(),ETH.localIP().toString().c_str(),unsigned(gatewayLive(t)),unsigned(encoderReady.load()),encoderInterrupts?"IRQ":"POLL",unsigned(flow),unsigned(rawFlow),(unsigned long)readF.edges,unsigned(spit),unsigned(rawSpit),(unsigned long)readS.edges);bootLog(msg);}
 if(pollEthernet(millis()))drop();
 diagnostics.poll(ethReady(),false,millis());
 if(fwRequest.load()){if(!fwAck.load()){drop();screenActive=false;delay(550);otaScreen(0);fwAck.store(true);}static uint8_t prev=255;uint8_t pct=otaProgress.load();if(pct!=prev){otaScreen(pct);prev=pct;}publish(millis());delay(5);return;}
 fwAck.store(false);panelUpdatePoll();if(fwRequest.load())return;
 uint32_t now=millis();
 bool fast=fastSw.read(FAST_PIN,now),air=airSw.read(AIR_PIN,now),key=manualSw.read(MANUAL_PIN,now);
 applyPendingSettings();
 if(proto::elapsed(now,lastSample,20)){lastSample=now;sampleNow();}
 pollDebug(now);
 now=millis();logOtherInputs(now);publish(now);
 if(!ethReady()||!encoderReady.load()){if(connected)drop();draw(now);delay(5);return;}
 if(!connected){if(proto::elapsed(now,attempt,500)){attempt=now;if(diagnostics.live(now)&&client.connect(diagnostics.peerIP(),proto::PORT,100)){connected=true;++connectCount;test.reset();client.setNoDelay(true);session=esp_random();if(!session)session=1;seq=0;waiting=false;used=0;manual.reset();lastSent=now-proto::PERIOD;lastReply=now;}}draw(now);delay(2);return;}
 if(!diagnostics.live(now)||client.remoteIP()!=diagnostics.peerIP()||!client.connected()||proto::elapsed(now,lastReply,proto::TIMEOUT)){drop();draw(now);return;}
 if(waiting){while(client.available()&&used<proto::SIZE){int v=client.read();if(v<0)break;rx[used++]=uint8_t(v);}if(used==proto::SIZE){proto::Frame s;if(!proto::decode(rx,s)||s.type!=proto::STATUS||s.session!=session||s.seq!=seq){drop();draw(now);return;}status=s;++replyCount;lastReply=now;haveStatus=true;waiting=false;used=0;}}
 bool allReleased=digitalRead(FAST_PIN)==HIGH&&digitalRead(AIR_PIN)==HIGH&&digitalRead(MANUAL_PIN)==HIGH;
 if(!webActive)manual.update(now,encoderReady.load()&&pumpLive(now)&&(status.flags&proto::MANUAL_READY),digitalRead(MANUAL_PIN)==LOW,key,allReleased,uint32_t(cfg.manualMinutes)*60000UL);
 if(!waiting&&proto::elapsed(now,lastSent,proto::PERIOD)){
  // No remote manual command until all three physical controls have been released
  // after a fresh session AND the AVR reports manual-ready.
  uint8_t flags=encoderReady.load()&&manual.ready?((fast?proto::FAST:0)|(air?proto::AIR:0)|(manual.active?proto::MANUAL:0)):0;
  if(webActive){
   // Recheck local permission immediately before sending. Neutral web-command frame establishes safe arbitration on AVR.
   if(!localGuard(now))test.stop();
   flags=proto::WEB_COMMAND|(webRun?proto::WEB_RUN:0)|test.action;
  }
  proto::Frame f{proto::CMD,session,++seq,webActive&&test.action?test.flow:flow,webActive&&test.action?test.spit:spit,flags,0,0};uint8_t b[proto::SIZE];proto::encode(f,b);if(client.write(b,sizeof b)!=sizeof b){drop();draw(now);return;}++sentCount;waiting=true;lastSent=now;
 }
 draw(now);delay(1);
}
