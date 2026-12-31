#pragma once
#include <TFT_eSPI.h>
extern TFT_eSPI panel;
extern TFT_eSprite tft;
void beginDisplay(bool flipped);
void presentDisplay();
constexpr int faceNoticeHeight=56;
void presentBelowFaceNotice();
void panelTest(bool throughCanvas);
void stream332(const uint8_t *src, int count);
void clearCanvas(uint16_t color);

void beginTouchRipple(int x,int y);
void updateTouchRipple(bool cancel);

bool canvasIsNegative();


void useNewYearPalette(bool light);

uint16_t menuPanelColor(uint16_t key);

bool graphiteMenu();
