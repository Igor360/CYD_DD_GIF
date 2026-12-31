#include "new_year_palette.h"
#include "panel_colors.h"
#include <cstring>
#include "display_output.h"

#include "theme.h"
#include "outline.h"

TFT_eSPI panel;
TFT_eSprite tft(&panel);
static uint8_t *pixels;
static uint16_t rgb[256],neutral[256];
static const uint16_t *canvasColors=rgb;
static uint16_t festive[256];
void useNewYearPalette(bool light){
    memcpy(festive,rgb,sizeof festive);
    for(const auto &c:NewYearPalette::colors)
        festive[panel.color16to8(c.key)]=light?c.day:c.night;
    canvasColors=festive;
}

// Cache both palettes so GIFs and menus can alternate without per-pixel math.
static int paletteRevision=0;
static const uint16_t *balanced(const uint16_t *source){
    const int tone=PanelColors::activeTone();
    if(!tone)return source;
    if(source==festive){
        static uint16_t toned[256];
        for(int i=0;i<256;i++)toned[i]=PanelColors::balance(source[i],tone);
        return toned;
    }
    static uint16_t table[2][256];
    static int lastTone[2]={-1,-1},lastRevision=-1;
    const int slot=source==neutral;
    if(lastTone[slot]!=tone || (slot && lastRevision!=paletteRevision)){
        for(int i=0;i<256;i++)table[slot][i]=PanelColors::balance(source[i],tone);
        lastTone[slot]=tone;
        if(slot)lastRevision=paletteRevision;
    }
    return table[slot];
}
// caller owns the open write transaction and address window
static void streamDisplayPixels(const uint8_t *src,int count,const uint16_t *palette){
    palette=balanced(palette);
    static uint16_t line[320];
    while (count > 0) {
        int n = count > 320 ? 320 : count;
        for(int i=0;i<n;i++){
            uint8_t index=*src++;
            line[i]=palette[index];
        }
        panel.pushColors(line, n, true);
        count -= n;
    }
}

void stream332(const uint8_t *src,int count){streamDisplayPixels(src,count,rgb);}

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
    streamDisplayPixels(pixels+320*top,320*(240-top),canvasColors);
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

// The clock tools use fixed sprite colors. Resolve their palette once per
// theme change. Photos, GIFs and illustrated faces keep their own colors.
static void preparePalette(){
    static int previous=-1;
    if(previous==menuMode)return;
    previous=menuMode;
    ++paletteRevision;
    const bool light=menuMode==THEME_WHITE, yellow=menuMode==THEME_YELLOW;
    memcpy(neutral,rgb,sizeof rgb);
    if(light){
        // Darken pale labels and glyphs on white cards.
        for(int i=0;i<256;i++){
            int c=rgb[i];
            int r=c>>11,g=(c>>5)&63,b=c&31;
            if(r+g+b>40)neutral[i]=((r/3)<<11)|((g/3)<<5)|(b/3);
        }
        neutral[255]=0x1085;
        neutral[panel.color16to8(Outline::success)]=0x036c;
    }
    neutral[panel.color16to8(Outline::base)]=light?0xef7f:yellow?0x1080:0x0841;
    neutral[panel.color16to8(Outline::card)]=light?0xffff:yellow?0x2101:0x10a3;
    neutral[panel.color16to8(Outline::raised)]=light?0xe71d:yellow?0x39c2:0x2125;
    neutral[panel.color16to8(Outline::focus)]=light?0xfd4a:SettingsUI::accent();
    neutral[panel.color16to8(SettingsUI::golden)]=SettingsUI::golden;
    neutral[panel.color16to8(Outline::line)]=0x5aeb;
    // Keep backgrounds and text consistent across the device menus.
    if(menuMode==THEME_DARK){
        // Graphite RGB565 colors, applied only to the menu sprite slots.
        neutral[panel.color16to8(Outline::base)]=0x18e3;
        neutral[panel.color16to8(Outline::card)]=0x3186;
        neutral[panel.color16to8(Outline::raised)]=0x4a49;
        neutral[panel.color16to8(Outline::line)]=0x632c;
        neutral[panel.color16to8(Outline::text)]=0xf7be;
        neutral[panel.color16to8(SettingsUI::muted)]=0xbdd7;
        neutral[panel.color16to8(Outline::focus)]=0xfb02;
        neutral[panel.color16to8(SettingsUI::teal)]=0xfb02;
        neutral[panel.color16to8(Outline::success)]=0xf7be;
    }else if(!light && !yellow){
        neutral[panel.color16to8(Outline::base)]=0x0861;
        neutral[panel.color16to8(Outline::card)]=0x18e3;
        neutral[panel.color16to8(Outline::raised)]=0x2945;
        neutral[panel.color16to8(Outline::line)]=0x4208;
        neutral[panel.color16to8(Outline::text)]=0xef7d;
        neutral[panel.color16to8(SettingsUI::muted)]=0xad55;
        neutral[panel.color16to8(Outline::success)]=0x36b4;
    }
    if(menuMode==GraphicsStyle::mode(GraphicsStyle::Invert))for(auto &c:neutral)c=uint16_t(~c);
}

// Direct overlays must resolve the same sprite slots without changing the
// underlying watch face or replacing the active canvas palette.
uint16_t menuPanelColor(uint16_t key){
    preparePalette();
    return PanelColors::balance(neutral[panel.color16to8(key)],PanelColors::activeTone());
}

bool graphiteMenu(){return canvasColors==neutral && menuMode==THEME_DARK;}

bool canvasIsNegative(){
    return canvasColors==neutral && menuMode==GraphicsStyle::mode(GraphicsStyle::Invert);
}

void clearCanvas(uint16_t color) {
    if(color==Outline::base)preparePalette();
    canvasColors=color==Outline::base?neutral:rgb;
    memset(pixels, panel.color16to8(color), 320u * 240u);
}

// Composite only the small pressed area. The sprite stays available for redraw.
namespace {
struct Ripple { int x,y; unsigned long started; int frame; bool active; };
Ripple ripple{};
}
void beginTouchRipple(int x,int y){
    ripple={x,y,millis(),-1,true};
}
void updateTouchRipple(bool cancel){
    if(!ripple.active)return;
    if(cancel){ripple.active=false;return;}
    unsigned long age=millis()-ripple.started;
    const int frame=age>=144?6:int(age/24);
    if(frame==ripple.frame)return;
    ripple.frame=frame;
    const int radius=5+frame*3;
    int left=ripple.x>20?ripple.x-20:0, right=ripple.x<300?ripple.x+20:319;
    int top=ripple.y>20?ripple.y-20:0, bottom=ripple.y<220?ripple.y+20:239;
    uint16_t row[41];
    panel.startWrite();
    panel.setAddrWindow(left,top,right-left+1,bottom-top+1);
    for(int y=top;y<=bottom;y++){
        for(int x=left;x<=right;x++){
            int dx=x-ripple.x,dy=y-ripple.y;
            uint16_t c=PanelColors::balance(canvasColors[pixels[320*y+x]],PanelColors::activeTone());
            if(frame<6 && dx*dx+dy*dy<=radius*radius){
                int level=frame<4?26:(6-frame)*9;
                c=panel.alphaBlend(level,(c&0x8000)?TFT_BLACK:TFT_WHITE,c);
            }
            row[x-left]=c;
        }
        panel.pushColors(row,right-left+1,true);
    }
    panel.endWrite();
    if(frame==6)ripple.active=false;
}
