#pragma once
namespace TapGuide {
constexpr bool hit(int x,int y){return x>=230 && x<280 && y>=5 && y<55;}
void drawButton();
void open();
bool touch(int x,int y);
}
