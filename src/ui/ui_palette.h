#pragma once
#include <stdint.h>
#include "graphics_style.h"
extern int menuMode;
namespace SettingsUI {
inline bool warm(){return menuMode==THEME_DARK;}
constexpr uint16_t amber=0xfd48, chestnut=0x61c0, berry=0x71aa, wheat=0xff16;
inline bool light(){return menuMode==THEME_WHITE;}
inline uint16_t base(){return light()?0xdedb:menuMode==THEME_BLUE?0x0086:0x2104;}
inline uint16_t panelColor(){return light()?0xffff:menuMode==THEME_BLUE?0x11ce:0x4208;}
inline uint16_t ink(){return light()?0x1085:0xffff;}
constexpr uint16_t orange=0xfc03, golden=0xfe60;
inline uint16_t accent(){
    switch(menuMode){
        case THEME_DARK:return amber;
        case GraphicsStyle::mode(GraphicsStyle::Red):return 0xfa08;
        case GraphicsStyle::mode(GraphicsStyle::Green):return 0x1f26;
        case GraphicsStyle::mode(GraphicsStyle::Blue):return 0x441f;
        case GraphicsStyle::mode(GraphicsStyle::White):return 0xffff;
        case GraphicsStyle::mode(GraphicsStyle::Coral):return 0xfb49;
        case GraphicsStyle::mode(GraphicsStyle::Lime):return 0xb7e6;
        case GraphicsStyle::mode(GraphicsStyle::Aqua):return 0x07df;
        case GraphicsStyle::mode(GraphicsStyle::Lilac):return 0xde5f;
        case GraphicsStyle::mode(GraphicsStyle::Ocean):return 0x459f;
        case GraphicsStyle::mode(GraphicsStyle::Mint):return 0x46f5;
        case GraphicsStyle::mode(GraphicsStyle::Violet):return 0xb49f;
        case GraphicsStyle::mode(GraphicsStyle::Rose):return 0xfa92;
    }
    return menuMode==THEME_YELLOW?golden:light()?0xb260:orange;}
inline bool darkLabel(){
    return menuMode==THEME_YELLOW || menuMode>=GraphicsStyle::mode(GraphicsStyle::Red);
}
inline uint16_t onAccent(){return light()?0xffff:0x0000;}
}
