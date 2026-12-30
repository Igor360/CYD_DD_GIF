#pragma once
#include <stdint.h>
namespace UkraineFlag {
template<class Canvas>
void draw(Canvas &canvas,int x,int y,int width,int half,bool negative){
    const uint16_t blue=0x001f, yellow=0xffe0;
    canvas.fillRect(x,y,width,half,negative?yellow:blue);
    canvas.fillRect(x,y+half,width,half,negative?blue:yellow);
}
}
