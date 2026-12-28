#include <cstring>
#include "display_output.h"

#include "theme.h"

TFT_eSPI panel;
TFT_eSprite tft(&panel);
static uint8_t *pixels;
static uint16_t rgb[256];

// caller owns the open write transaction and address window
void stream332(const uint8_t *src, int count) {
    static uint16_t line[320];
    while (count > 0) {
        int n = count > 320 ? 320 : count;
        for (int i=0; i<n; ++i) line[i]=rgb[*src++];
        panel.pushColors(line, n, true);
        count -= n;
    }
}

void beginDisplay(bool flipped) {
    panel.init();
    panel.setRotation(flipped ? 3 : 1);
    panel.resetViewport();
    for(int i=0;i<256;++i) rgb[i]=panel.color8to16(i);
    tft.setColorDepth(8);
    pixels = static_cast<uint8_t *>(tft.createSprite(320, 240));
    if (!pixels || panel.width() != 320 || panel.height() != 240) {
        Serial.printf("Display init failed: %dx%d, free heap %u\n",
                      panel.width(), panel.height(), ESP.getFreeHeap());
        panel.fillScreen(TFT_BLACK);
        panel.setTextColor(TFT_RED);
        panel.drawString("Display init failed", 8, 40, 2);
        for (;;) delay(1000);
    }
    panel.fillScreen(TFT_BLACK);
}

static void presentFromRow(int top) {
    panel.startWrite();
    panel.setAddrWindow(0, top, 320, 240-top);
    stream332(pixels+320*top, 320*(240-top));
    panel.endWrite();
}

void presentDisplay() { presentFromRow(0); }

// Keep the installed notice on the panel while the clock updates underneath.
void presentBelowFaceNotice() { presentFromRow(faceNoticeHeight); }

void panelTest(bool throughCanvas) {
#if CYD_PANEL_TEST
    if (!throughCanvas) return;
    clearCanvas(TFT_BLACK);
    const uint16_t bars[] = {TFT_RED,TFT_GREEN,TFT_BLUE,TFT_WHITE};
    for (int i=0;i<4;++i) tft.fillRect(4+78*i,4,78,76,bars[i]);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE);
    tft.drawString("320 x 240",160,120,4);
    tft.drawString("RED   GREEN   BLUE   WHITE",160,165,2);
    for (int i=0;i<3;++i) tft.drawRect(i,i,320-2*i,240-2*i,TFT_YELLOW);
    presentDisplay();
    delay(2500);
    clearCanvas(getBgColor());
    presentDisplay();
#endif
}

void clearCanvas(uint16_t color) {
    memset(pixels, panel.color16to8(color), 320u * 240u);
}
