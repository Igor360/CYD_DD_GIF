#pragma once
namespace SettingsLayout {
struct Box {
    int x,y,w,h;
    constexpr bool hit(int a,int b) const {return a>=x&&a<x+w&&b>=y&&b<y+h;}
};
constexpr Box back{6,5,68,34},help{246,5,68,34};
constexpr Box grid(int i){return {5+105*(i%3),42+49*(i/3),100,46};}
constexpr Box faces=grid(0),world=grid(1);
constexpr Box forecast=grid(7);
// Keep the six configuration action IDs stable around the forecast shortcut.
constexpr Box tile(int i){return grid(i<2?i+5:i+6);}
constexpr Box tool(int i){return grid(i+2);}
constexpr Box faceTile(int i){return {6+157*(i%2),46+48*(i/2),151,43};}
constexpr Box unit(int i){return {6+(i/2)*104+(i%2)*51,89,48,33};}
constexpr Box coords{226,128,87,33};
constexpr Box mode(int i){return {6+i*157,48,151,36};}
constexpr Box zone(int i){return {110+48*i,146,43,38};}
constexpr Box dst{206,146,107,38},action{6,194,308,40};
constexpr Box installMode(int i){return {6+157*i,147,151,37};}
constexpr Box theme(int i){return {6+62*i,45,59,32};}
constexpr Box slider{92,83,177,30};
constexpr Box toggle(int i){return {6+104*i,118,100,34};}
constexpr Box adjust(int row,int minus){return {6+104*row+(minus?0:53),195,47,39};}
}
