#pragma once
#include <stdint.h>
namespace Loops {
constexpr int count=16;
void render(uint8_t *tile,int stride,int scene,int frame);
}
