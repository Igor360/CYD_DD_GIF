#pragma once
#include <time.h>
namespace ChristmasClock {
constexpr int face=6;
void draw(const tm &local,bool banner,unsigned long now);
}
