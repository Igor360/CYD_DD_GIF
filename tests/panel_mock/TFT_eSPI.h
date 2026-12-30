#pragma once
#include <cassert>
#include <string>
#include <cstdint>
#define TFT_MADCTL 0x36
#define TFT_BLACK 0
#define TFT_WHITE 65535
#define TFT_RED 63488
#define TFT_BLUE 31
#define TFT_YELLOW 65504
#define MC_DATUM 4
inline std::string String(int n){return std::to_string(n);}
struct TFT_eSPI{
    int rotation=1,mode=0;
    bool inverted=false;
    void startWrite(){}
    void endWrite(){}
    void writecommand(int c){assert(c==TFT_MADCTL);}
    void writedata(int m){mode=m;}
    int getRotation(){return rotation;}
    void invertDisplay(bool v){inverted=v;}
};
struct TFT_eSprite{
    void setFreeFont(void*){}
    void setTextDatum(int){}
    void setTextSize(int){}
    void setTextColor(int,int){}
    void drawString(std::string,int,int,int){}
    void fillRoundRect(int,int,int,int,int,int){}
    void drawRoundRect(int,int,int,int,int,int){}
};
