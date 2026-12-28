#include "settings_layout.h"
#pragma once
namespace TapGuide {
constexpr bool hit(int x,int y){return SettingsLayout::grid(11).hit(x,y);}
void open();
bool touch(int x,int y);
}
