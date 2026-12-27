#include "christmas_clock.h"
#include "display_output.h"
#include <stdlib.h>
extern bool is12hFormat;
namespace ChristmasClock {
namespace {
constexpr uint16_t night=0x08e5, gold=0xfe86, cream=0xffda, red=0xf986;
void box(int x,int y,int w,int h,uint16_t c){
    for(int i=0;i<h;i++)tft.drawFastHLine(x,y+i,w,c);
}
void star(int x,int y,int r,uint16_t c){
    for(int i=-r;i<=r;i++){
        int a=(r-abs(i))/(1+abs(i));
        tft.drawFastHLine(x-a,y+i,2*a+1,c);
    }
}
void gift(int x,int base,int w,int h,uint16_t c,uint16_t ribbon){
    int mid=x+w/2;
    box(x,base-h,w,h,c);
    box(x-1,base-h,w+2,4,c);
    box(mid-2,base-h,4,h,ribbon);
    box(x,base-h+6,w,2,ribbon);
    for(int j=0;j<4;j++){
        box(mid-2-j,base-h-j-1,2,1,ribbon);
        box(mid+j,base-h-j-1,2,1,ribbon);
    }
    box(mid-6,base-h-2,12,2,ribbon);
}
}
void draw(const tm &local,bool banner,unsigned long now){
    clearCanvas(night);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(1);
    int base=banner?202:226;
    int cy=base/2;
    unsigned long frame=now/100;
    for(int i=0;i<120;i++){
        int x=2+(i*97+i*i*5)%316;
        int y=2+(i*43+frame*(1+i%3))%(base-5);
        if(x>122 && y>cy-87 && y<cy+85)continue;
        star(x,y,i%9==0?1:0,i%4?0x5b95:cream);
    }
    for(int x=0;x<320;x++){
        int drift=(x/27)%2?x%27:27-x%27;
        tft.drawFastVLine(x,base-drift/4,8+drift/4,0xb73e);
    }
    int top=base-174;
    box(57,base-42,14,42,0x92e3);
    for(int y=0;y<149;y++){
        int w=y*32/149;
        tft.drawFastHLine(64-w,top+y,2*w+1,0x0225);
    }
    for(int layer=0;layer<4;layer++){
        int start=top+layer*29, height=43+layer*7;
        int radius=23+layer*12;
        for(int y=0;y<height;y++){
            int w=radius*y/height;
            tft.drawFastHLine(64-w,start+y,2*w+1,y<12&&layer?0x0225:0x0489);
        }
        for(int x=-radius+3;x<=radius-3;x++){
            int y=start+height-3-abs(x)%7/3;
            tft.drawFastHLine(64+x,y,1,0x96f6);
        }
        for(int x=-radius+10;x<=radius-10;x++){
            int y=start+height-10-x*x/(radius*3);
            tft.drawFastHLine(64+x,y,1,0xc543);
            if((x+layer*3)%14)continue;
            int k=(x+70+layer*7)/14;
            constexpr uint16_t bulbs[]={red,gold,0x57ff,0xfafa};
            box(62+x,y-2,5,5,bulbs[k%4]);
            if((frame/3+k+layer)%5==0)star(64+x,y,4,cream);
        }
    }
    star(64,top,11,gold);
    star(64,top,3+frame/4%3,cream);
    gift(13,base,29,21,red,gold);
    gift(44,base,23,32,0x1172,cream);
    gift(72,base,35,24,gold,red);
    char s[32];
    auto label=[&](const char *str,int y,int size,uint16_t color){
        tft.setTextSize(size);
        tft.setTextColor(color,night);
        tft.drawString(str,221,y,1);
        tft.setTextSize(1);
    };
    label("MERRY",cy-70,2,cream);
    label("CHRISTMAS",cy-48,3,gold);
    strftime(s,sizeof s,is12hFormat?"%I:%M":"%H:%M",&local);
    tft.setTextColor(cream,night);
    tft.drawString(s,221,cy,6);
    strftime(s,sizeof s,is12hFormat?"%a %d %b %p":"%a %d %b",&local);
    label(s,cy+40,2,cream);
    for(int i=0;i<60;i++)
        box(132+i*3,cy+63,2,4,i<=local.tm_sec?gold:0x42a8);
}
}
