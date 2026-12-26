#pragma once
namespace ClockGif {
constexpr int width=154, top=122, height=118;
}
bool startGif();
bool tickGif(unsigned long now, bool &changed);
void stopGif();
void presentGif();
void nextGif();
#include <stddef.h>
#include <stdint.h>
void setUploadedGif(const uint8_t *bytes,size_t length);
