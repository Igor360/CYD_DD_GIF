#pragma once
#include <time.h>
namespace NewYearClock {
constexpr int face=5;
void draw(const tm &local,bool banner,unsigned long now);
}
