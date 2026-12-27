#include "matrix_clock.h"
#include "display_output.h"
#include <ctype.h>

extern bool is12hFormat;
namespace MatrixClock {
namespace {
constexpr uint16_t mint=0xaff6,green=0x07ee,dim=0x02c5;
constexpr char alphabet[]="01010123456789ABCDEF<>/+=:*#$%";
uint32_t mixBits(uint32_t n){
    n^=n>>16;
    n*=0x7feb352dU;
    n^=n>>15;
    return n;
}
void label(const char *s,int x,int y,int scale,uint16_t color){
    tft.setTextSize(scale);
    tft.setTextColor(color,0);
    tft.drawString(s,x,y,1);
}
}
void draw(const tm &local,bool eventVisible,unsigned long now){
    clearCanvas(0);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    const int cy=eventVisible?105:120;
    const int bottom=eventVisible?211:240;
    const unsigned long frame=now/interval;
    constexpr uint16_t fade[]={0xcff9,0x07f1,0x06ed,0x05e9,0x0508,0x0406,0x0304,0x0243,0x0182,0x0101};
    for(int col=0;col<40;++col){
        uint32_t seed=mixBits(col+73);
        int x=4+col*8;
        int period=14+seed%10;
        int length=5+(seed>>8)%6;
        int head=(frame/(1+(seed>>16)%3)+seed%period)%period;
        for(int row=0;row<bottom/10;++row){
            int y=5+10*row;
            if(x>23&&x<297&&y>cy-59&&y<cy+59)continue;
            int age=(head+period-row%period)%period;
            if(age>=length)continue;
            uint32_t symbol=mixBits(seed+row*131+frame/5);
            char glyph[]={alphabet[symbol%(sizeof alphabet-1)],0};
            label(glyph,x,y,1,fade[age*10/length]);
        }
    }
    char digits[12],date[24];
    strftime(digits,sizeof digits,is12hFormat?"%I:%M:%S":"%H:%M:%S",&local);
    strftime(date,sizeof date,"%a %d %b %Y",&local);
    for(char *p=date;*p;++p)*p=toupper((unsigned char)*p);
    label(digits,160,cy-9,5,mint);
    label(date,160,cy+32,2,green);
    if(is12hFormat)label(local.tm_hour<12?"AM":"PM",160,cy-44,1,mint);
    for(int i=0;i<60;++i){
        int x=41+i*4;
        tft.drawFastHLine(x,cy+51,3,i<=local.tm_sec?green:dim);
        tft.drawFastHLine(x,cy+52,3,i<=local.tm_sec?green:dim);
    }
    tft.setTextSize(1);
}
}
