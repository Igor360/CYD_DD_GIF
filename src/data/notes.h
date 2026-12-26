#pragma once
#include <stdint.h>
namespace Notes {
constexpr int capacity=10;
struct Icon { uint8_t x, packed[128]; };
struct Item {
    uint32_t version;
    char text[121];
    uint8_t done;
    uint8_t pixels[16*32]; // 256 x 16, MSB first
    uint8_t reserved[2]; // Original record ends at byte 640.
    uint8_t count;
    Icon icons[4];
};
bool read(int slot,Item &item);
bool write(int slot,const Item &item);
bool swapFlag();
bool toggleFlag();
extern bool changed;
}
