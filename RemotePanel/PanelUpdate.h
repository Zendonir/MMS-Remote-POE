#pragma once
#include <Update.h>
#include <esp_ota_ops.h>
#include "UpdateBundle.h"
#include "ImageCheck.h"
#include "OtaReply.h"
#include "UploadLedger.h"
#include "UploadParsing.h"
#include "FirmwarePage.h"
// Only one uploader owns Update at any time (TCP in control loop or HTTP task).
static NetworkServer panelFw(FW_PORT);
static bool panelFwStarted=false;
static std::atomic<uint8_t> otaProgress{0};
uint32_t panelOtaCapacity(){const esp_partition_t* p=esp_ota_get_next_update_partition(nullptr);return p?p->size:0;}
static bool readFull(NetworkClient& c,uint8_t* p,size_t n,uint32_t timeout=20000){uint32_t t=millis();while(n){int a=c.available();if(a>0){int k=c.read(p,min(n,size_t(a)));if(k>0){p+=k;n-=k;t=millis();}}else if(!c.connected())return false;if(uint32_t(millis()-t)>timeout)return false;delay(1);}return true;}
static bool answer(NetworkClient& c,uint8_t b){return c.write(&b,1)==1;}
static bool claimPanelUpdate(){if(fwAck.load())return false;bool expected=false;return fwRequest.compare_exchange_strong(expected,true);}
// Caller must own fwRequest; all display and control work stays on main loop.
static void releasePanelUpdate(){otaProgress.store(0);fwRequest.store(false);}
static void panelUpdatePoll(){
 if(!ethReady()){if(panelFwStarted){panelFw.end();panelFwStarted=false;}return;}
 if(!panelFwStarted){panelFw.begin();panelFwStarted=true;}
 NetworkClient c=panelFw.accept();if(!c)return;
 // No button, test, manual-operation, or display-state gates. Only peer/auth and file checks.
 if(!diagnostics.live(millis())||c.localIP()!=ETH.localIP()||c.remoteIP()!=diagnostics.peerIP()){answer(c,ota::AUTH);c.stop();return;}
 uint8_t key[sizeof FW_KEY-1],hdr[FW_HEADER];Bundle b{};
 if(!readFull(c,key,sizeof key,1000)||memcmp(key,FW_KEY,sizeof key)){answer(c,ota::AUTH);c.stop();return;}
 if(!readFull(c,hdr,sizeof hdr,1000)||!bundleDecode(hdr,b)||b.role!=FW_PANEL){answer(c,ota::HEADER);c.stop();return;}
 if(b.size>panelOtaCapacity()){answer(c,ota::NO_SPACE);c.stop();return;}
 if(!claimPanelUpdate()){answer(c,ota::BUSY);c.stop();return;}
 drop();screenActive=false;delay(550);otaScreen(0);fwAck.store(true);
 uint8_t result=ota::OK;bool begun=Update.begin(b.size,U_FLASH);
 if(!begun)result=ota::BEGIN;
 if(result==ota::OK&&!answer(c,ota::OK))result=ota::TRANSFER;
 uint8_t chunk[1024];uint32_t at=0,crc=0xffffffffUL;
 while(result==ota::OK&&at<b.size){size_t n=min(size_t(b.size-at),sizeof chunk);if(!readFull(c,chunk,n)){result=ota::TRANSFER;break;}if(!at&&!imageMatches(chunk,n)){result=ota::CHIP;break;}for(size_t i=0;i<n;++i)crc=bcrc32byte(crc,chunk[i]);if(Update.write(chunk,n)!=n){result=ota::TRANSFER;break;}at+=n;otaScreen(unsigned(uint64_t(at)*100/b.size));}
 if(result==ota::OK&&(at!=b.size||(crc^0xffffffffUL)!=b.crc))result=ota::CRC;
 uint8_t commit=0;if(result==ota::OK&&(!readFull(c,&commit,1)||commit!=0xc7))result=ota::COMMIT;
 if(result==ota::OK&&!Update.end(false))result=ota::COMMIT;
 if(result!=ota::OK&&begun)Update.abort();
 answer(c,result);delay(80);c.stop();if(result==ota::OK){ESP.restart();return;}
 Serial.println(String("Panel OTA: ")+ota::message(result));releasePanelUpdate();fwAck.store(false);lastDraw=0;
}
// Direct local HTTP fallback: same chunk protocol as gateway, no gateway proxy needed.
static Bundle panelBundle{};
static UploadLedger panelLedger;
static uint32_t panelUploadId=0,panelUploadAt=0;
static bool panelHttpActive=false;
static void panelAbort(){if(panelHttpActive){Update.abort();panelHttpActive=false;panelUploadId=0;releasePanelUpdate();}}
static void panelFail(int code,const char* why){String reason=why;panelAbort();Serial.println("Panel HTTP OTA: "+reason);web.send(code,"text/plain",reason);}
static bool panelSession(){if(!tokenOK())return false;uint32_t id=0;if(!panelHttpActive||!parseNumber(web.arg("id"),id)||!id||id!=panelUploadId){web.send(409,"text/plain","Keine passende Upload-Sitzung");return false;}return true;}
static void panelHttpStart(){
 if(!tokenOK())return;if(panelHttpActive||fwRequest.load()){web.send(409,"text/plain","Anderer Upload aktiv");return;}
 uint8_t header[FW_HEADER];size_t n=0;uint32_t size=0;Bundle b{};
 if(!unhex(web.arg("header"),header,sizeof header,n)||n!=sizeof header||!bundleDecode(header,b)||b.role!=FW_PANEL||!parseNumber(web.arg("size"),size)||size!=b.size+FW_HEADER){web.send(400,"text/plain","Ungueltiger Panel-PUP-Kopf / Dateilaenge");return;}
 if(b.size>panelOtaCapacity()){web.send(400,"text/plain",ota::message(ota::NO_SPACE));return;}
 if(!claimPanelUpdate()){web.send(409,"text/plain",ota::message(ota::BUSY));return;}
 uint32_t t=millis();while(!fwAck.load()){if(uint32_t(millis()-t)>2500){releasePanelUpdate();web.send(503,"text/plain","Steuerpause nicht bestaetigt");return;}vTaskDelay(1);}
 if(!Update.begin(b.size,U_FLASH)){String reason=String("OTA-Start Fehler ")+String(Update.getError());Update.abort();releasePanelUpdate();web.send(500,"text/plain",reason);return;}
 panelBundle=b;panelLedger.reset();panelHttpActive=true;panelUploadId=esp_random();if(!panelUploadId)panelUploadId=1;panelUploadAt=millis();web.send(200,"text/plain",String(panelUploadId));
}
static void panelHttpChunk(){if(!panelSession())return;static uint8_t bytes[4096];uint32_t offset=0;size_t n=0;if(!parseNumber(web.arg("offset"),offset)||!unhex(web.arg("data"),bytes,sizeof bytes,n)||!panelLedger.accepts(offset,n,panelBundle.size)){panelFail(400,"Block / Offset ungueltig");return;}if(!fwRequest.load()||!fwAck.load()){panelFail(503,"Steuerpause verloren");return;}if(!offset&&!imageMatches(bytes,n)){panelFail(400,ota::message(ota::CHIP));return;}if(Update.write(bytes,n)!=n){panelFail(500,ota::message(ota::TRANSFER));return;}panelLedger.append(bytes,n);panelUploadAt=millis();otaProgress.store(uint8_t(uint64_t(panelLedger.count)*100/panelBundle.size));web.send(200,"text/plain",String(panelLedger.count));}
static void panelHttpFinish(){if(!panelSession())return;if(!fwRequest.load()||!fwAck.load()){panelFail(503,"Steuerpause verloren");return;}if(!panelLedger.complete(panelBundle.size,panelBundle.crc)){panelFail(400,"Datei unvollstaendig / CRC32 falsch");return;}if(!Update.end(false)){panelFail(500,ota::message(ota::COMMIT));return;}panelHttpActive=false;panelUploadId=0;web.send(200,"text/plain","Panel-OTA verifiziert; Panel startet neu.");delay(800);ESP.restart();}
static void panelHttpAbort(){if(!tokenOK())return;if(fwRequest.load()&&!panelHttpActive){web.send(409,"text/plain","TCP-Upload aktiv; am Gateway abbrechen");return;}panelAbort();web.send(200,"text/plain","Upload abgebrochen; Panel verbindet sich neu.");}
static void panelHttpTick(){if(panelHttpActive&&uint32_t(millis()-panelUploadAt)>15000){panelAbort();Serial.println("Panel HTTP OTA: Timeout, abgebrochen");}}
void registerPanelUpdater(){web.on("/firmware",HTTP_GET,[]{if(webAuth())renderFirmwarePage(web,csrf,true);});web.on("/fw/start",HTTP_POST,panelHttpStart);web.on("/fw/chunk",HTTP_POST,panelHttpChunk);web.on("/fw/finish",HTTP_POST,panelHttpFinish);web.on("/fw/abort",HTTP_POST,panelHttpAbort);}
