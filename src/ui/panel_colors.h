#pragma once
#include <stdint.h>
namespace PanelColors {
// Bit 0 swaps red and blue. Bit 1 selects ST7789 INVON.
constexpr int defaultProfile=2;
constexpr int toneCount=9, profileCount=4*toneCount;
constexpr int valid(int id){return id>=0 && id<profileCount?id:defaultProfile;}
int activeTone();
// Apply channel gains to RGB565 after the UI has resolved its palette.
inline uint16_t balance(uint16_t color,int tone){
    static constexpr uint8_t gains[toneCount][3]={
        {32,32,32},{32,29,24},{26,30,32},{32,26,26},{26,32,26},
        {25,26,32},{32,28,18},{24,32,32},{32,25,32}
    };
    if(tone<=0 || tone>=toneCount)return color;
    const auto &g=gains[tone];
    int r=((color>>11)*g[0]+16)/32;
    int v=(((color>>5)&63)*g[1]+16)/32;
    int b=((color&31)*g[2]+16)/32;
    return (r<<11)|(v<<5)|b;
}
constexpr bool inverted(int id,bool userInvert){return bool(id&2)!=userInvert;}
constexpr uint8_t addressMode(int id,bool flipped){
    return (flipped?0xa0:0x60) | ((id&1)?0x08:0);
}
void load(int id);
void apply();
void open();
bool touch(int x,int y);
}
