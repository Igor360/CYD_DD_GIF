#include "panel_colors.h"
#include "display_output.h"
#include <Preferences.h>

namespace PanelColors {
namespace {
int saved=defaultProfile,trial=defaultProfile,page=0,tone=0;
void configure(int id,bool negative){
    tone=id/4;
    // Match TFT_eSPI ST7789 landscape rotations 1 and 3.
    panel.startWrite();
    panel.writecommand(TFT_MADCTL);
    panel.writedata(addressMode(id,panel.getRotation()==3));
    panel.endWrite();
    panel.invertDisplay(inverted(id,negative));
}
void draw(bool failed=false){
    configure(trial,false);
    clearCanvas(TFT_BLACK);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE,TFT_BLACK);
    tft.drawString("Panel colors",160,20,4);
    struct Sample { const char *name; uint16_t color; };
    static constexpr Sample chart[][4]={
        {{"Red",0xf800},{"Green",0x07e0},{"Blue",0x001f},{"Yellow",0xffe0}},
        {{"White",0xffff},{"Silver",0xc618},{"Gray",0x8410},{"Slate",0x4208}},
        {{"Cyan",0x07ff},{"Magenta",0xf81f},{"Orange",0xfc00},{"Lime",0x87e0}},
        {{"Wine",0x8008},{"Coral",0xfb49},{"Rose",0xfa92},{"Pink",0xfdbb}},
        {{"Navy",0x0010},{"Ocean",0x039f},{"Sky",0x867f},{"Ice",0xbfff}},
        {{"Forest",0x0322},{"Jade",0x0569},{"Mint",0x87f4},{"Teal",0x0410}},
        {{"Plum",0x800f},{"Purple",0x801f},{"Violet",0xb49f},{"Lilac",0xde5f}},
        {{"Brown",0x8200},{"Amber",0xfde0},{"Gold",0xfee0},{"Cream",0xfffb}},
        {{"Olive",0x8400},{"Peach",0xfe54},{"Sand",0xeeb2},{"Aqua",0x3fdd}}
    };
    static_assert(sizeof(chart)/sizeof(chart[0])==9,"Sample pages");
    if(failed)tft.drawString("Save failed. Try again",160,45,2);
    else tft.drawString(String(page+1)+" / 9   Tap swatches for more",160,45,2);
    for(int i=0;i<4;i++){
        tft.fillRoundRect(5+79*i,58,73,31,6,chart[page][i].color);
        tft.drawString(chart[page][i].name,41+79*i,100,2);
    }
    const char *modes[]={"RGB / Off","BGR / Off","RGB / On","BGR / On"};
    const char *tones[]={"Neutral","Warm","Cool","Red","Green","Blue","Amber","Cyan","Violet"};
    tft.drawString(String(trial+1)+" / 36    "+modes[trial%4],160,124,2);
    tft.drawRoundRect(5,141,310,38,8,TFT_WHITE);
    tft.drawString("<",26,160,2);
    tft.drawString(tones[trial/4],160,160,2);
    tft.drawString(">",294,160,2);
    const char *actions[]={"Cancel","Next","Save"};
    for(int i=0;i<3;i++){
        tft.drawRoundRect(5+105*i,188,100,44,8,TFT_WHITE);
        tft.drawString(actions[i],55+105*i,210,2);
    }
}
}
int activeTone(){return tone;}
void load(int id){saved=valid(id);}
void apply(){configure(saved,false);}
void open(){page=0;trial=saved;draw();}
bool touch(int x,int y){
    if(x<0 || x>=320 || y<0 || y>=240)return false;
    if(y>=54 && y<111){page=(page+1)%9;draw();return false;}
    if(y>=139 && y<182){
        trial=(trial+(x<160?profileCount-4:4))%profileCount;
        draw();return false;
    }
    if(y<184)return false;
    if(x>=106 && x<213){trial=trial/4*4+(trial+1)%4;draw();return false;}
    if(x>=213){
        Preferences p;
        bool ok=p.begin("sys",false);
        if(ok){ok=p.putInt("lcdProfile",trial)==sizeof(int32_t);p.end();}
        if(!ok){draw(true);return false;}
        saved=trial;
    }
    apply();
    return true;
}
}
