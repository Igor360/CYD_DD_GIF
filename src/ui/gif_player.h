#pragma once
namespace ClockGif {
constexpr int width=154, top=122, height=118;
}
constexpr int centeredTop=(240-ClockGif::height)/2;
bool startGif(bool centered=false);
bool tickGif(unsigned long now, bool &changed);
void stopGif();
void presentGif();
void nextGif();
void restoreGifChoice();
void saveGifChoice();
#include <stddef.h>
#include <stdint.h>
void setUploadedGif(const uint8_t *bytes,size_t length);
