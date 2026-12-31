#pragma once
#include <stdint.h>
#define TFT_BLACK 0
#define TFT_WHITE 65535
#define TFT_RED 63488
struct TFT_eSPI{
 void init(){} void setRotation(int){} void resetViewport(){}
 int width(){return 320;} int height(){return 240;}
 uint8_t color16to8(uint16_t c){return ((c&0xe000)>>8)|((c&0x700)>>6)|((c&24)>>3);}
 uint16_t color8to16(uint8_t c){return ((c>>5)*31/7<<11)|(((c>>2)&7)*9<<5)|((c&3)*31/3);}
 void fillScreen(int){} void setTextColor(int){} void drawString(const char*,int,int,int){}
 void startWrite(){} void endWrite(){} void setAddrWindow(int,int,int,int){}
 void pushColors(uint16_t*,int,bool){} int alphaBlend(int,int,int c){return c;}
};
struct TFT_eSprite{
 TFT_eSprite(TFT_eSPI*){} void setColorDepth(int){}
 uint8_t *createSprite(int,int){static uint8_t pixels[320*240];return pixels;}
 void fillRoundRect(int,int,int,int,int,int){}
 void drawRoundRect(int,int,int,int,int,int){}
};
