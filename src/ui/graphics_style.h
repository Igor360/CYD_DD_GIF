#pragma once
#include "../util/constants.h"

namespace GraphicsStyle {
enum Choice { Dark, Light, Yellow, Invert, Ocean, Mint, Violet, Rose, Coral, Lime, Aqua, Lilac, Red, Green, Blue, White, Count };
constexpr const char *names[]={"Dark","Light","Yellow","Invert","Ocean","Mint","Violet","Rose","Coral","Lime","Aqua","Lilac","Red","Green","Blue","White"};
static_assert(sizeof(names)/sizeof(names[0])==Count,"Missing style label");
constexpr int quickCount=8;
constexpr int mode(int style){
    return style==Light?THEME_WHITE:style>=Yellow && style<Count?style+1:THEME_DARK;
}
constexpr Choice choice(int saved,bool inverted){
    return inverted?Invert:saved==THEME_WHITE?Light:saved>=3 && saved<=Count?static_cast<Choice>(saved-1):Dark;
}
}
