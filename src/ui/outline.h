#pragma once
#include "display_output.h"
#include "ui_palette.h"

namespace Outline {
// Use separate RGB332 indices for charcoal layers and coral controls.
constexpr uint16_t base=0x2104, card=0x4208, line=0x630c, text=0xffff;
constexpr uint16_t focus=SettingsUI::orange, raised=0x840f, success=0x3d96;
inline void box(int x,int y,int w,int h,int radius,uint16_t fill,bool selected=false){
    int r=radius<7?7:radius;
    if(SettingsUI::warm() && h>=30 && r<13)r=13;
    if(2*r>h)r=h/2;
    if(2*r>w)r=w/2;
    tft.fillRoundRect(x,y,w,h,r,fill);
    if(selected && fill!=focus && fill!=SettingsUI::accent())
        tft.drawRoundRect(x,y,w,h,r,SettingsUI::accent());
}
}
