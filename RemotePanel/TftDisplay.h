#pragma once
// P4 only: SPI display, no MISO. BL wired to 3V3 (module must include current limiting).
#include "BoardProfile.h"
#include <SPI.h>
#include <Adafruit_ST7789.h>
// This 240x240 module exposes rows 0..239 in the observed MY orientation.
// Adafruit's generic 240x240 profile otherwise starts at row 80 and mirrors X.
class MmsST7789 : public Adafruit_ST7789 {
public:
 MmsST7789():Adafruit_ST7789(&SPI,TFT_CS,TFT_DC,TFT_RST){}
 void setPanelOrientation(){
  setColRowStart(0,0);
  setRotation(0); // update GFX dimensions and cached address offsets
  uint8_t madctl=ST77XX_MADCTL_MY | ST77XX_MADCTL_RGB; // retain Y, remove X mirror
  sendCommand(ST77XX_MADCTL,&madctl,1);
 }
};
MmsST7789 tft;
GFXcanvas16 lcdFrame(240,240);
static bool tftDirty=true;
static uint32_t previousSignature=0;
static bool signatureValid=false;
constexpr uint16_t LCD_BG=0x0842,LCD_CARD=0x2128,LCD_WHITE=0xFFFF,LCD_MUTED=0x9D34,LCD_CYAN=0x5E7F,LCD_YELLOW=0xFE60,LCD_GREEN=0x47E8,LCD_RED=0xF9A6;
static void lcdText(int x,int w,int y,const char* s,uint8_t size,uint16_t color=LCD_WHITE){
 lcdFrame.setTextWrap(false);lcdFrame.setTextSize(size);lcdFrame.setTextColor(color);
 int len=int(strlen(s))*6*size;lcdFrame.setCursor(x+(w-len)/2,y);lcdFrame.print(s);
}
static void lcdBeginFrame(){lcdFrame.fillScreen(LCD_BG);}
static void lcdFlush(){tft.drawRGBBitmap(0,0,lcdFrame.getBuffer(),240,240);}
static void lcdBadge(int x,const char* label,bool ok){
 lcdFrame.fillRoundRect(x,8,55,26,5,LCD_CARD);
 lcdFrame.fillCircle(x+9,21,4,ok?LCD_GREEN:LCD_RED);
 lcdText(x+15,39,17,label,1);
}
static void lcdMessage(const char* title,const char* line,const char* footer){
 lcdBeginFrame();lcdText(0,240,45,title,2,LCD_CYAN);lcdText(0,240,111,line,2);lcdText(0,240,199,footer,1,LCD_MUTED);lcdFlush();tftDirty=true;
}
static void lcdTest(){
 lcdBeginFrame();const uint16_t colors[]={ST77XX_RED,ST77XX_GREEN,ST77XX_BLUE,ST77XX_WHITE,ST77XX_BLACK,ST77XX_YELLOW};
 for(int i=0;i<6;i++)lcdFrame.fillRect(i*40,0,40,240,colors[i]);
 lcdFrame.fillRect(0,101,240,38,LCD_BG);lcdText(0,240,112,"ST7789 TEST",2);lcdFlush();tftDirty=true;
}
