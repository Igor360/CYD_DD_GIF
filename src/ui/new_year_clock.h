#pragma once
#include <time.h>
namespace NewYearClock {
constexpr int face=5,lightFace=18,villageFace=19;
constexpr bool matches(int id){return id==face||id==lightFace||id==villageFace;}
void draw(const tm &local,bool banner,unsigned long now,bool light=false,bool village=false);
}
