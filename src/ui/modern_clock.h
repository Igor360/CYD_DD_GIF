#pragma once
#include <time.h>
namespace ModernClock {
constexpr int planner=11, outlook=12;
inline bool active(int face){return face==planner || face==outlook;}
int dayAt(int face,int x,int y,bool banner);
void draw(int face,const tm &local,bool banner);
}
