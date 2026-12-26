#pragma once
#include "display_output.h"
#include <math.h>
namespace ForecastArt {
inline const char *description(int c){
    switch(c){
        case 0:return "Clear sky"; case 1:return "Mostly clear";
        case 2:return "Partly cloudy";case 3:return "Overcast";
        case 45:return "Fog";case 48:return "Rime fog";
        case 51:return "Light drizzle";case 53:return "Drizzle";case 55:return "Dense drizzle";
        case 56:case 57:return "Freezing drizzle";
        case 61:return "Light rain";case 63:return "Moderate rain";case 65:return "Heavy rain";
        case 66:case 67:return "Freezing rain";
        case 71:return "Light snow";case 73:return "Moderate snow";case 75:return "Heavy snow";
        case 77:return "Snow grains";case 80:return "Light showers";case 81:return "Showers";
        case 82:return "Violent showers";case 85:case 86:return "Snow showers";
        case 95:return "Thunderstorm";case 96:case 99:return "Storm with hail";
        default:return "No condition data";
    }
}
inline const char *brief(int c){
    if(c==0)return "Clear";
    if(c==1)return "Fair";
    if(c==2||c==3)return "Cloudy";
    if(c==45||c==48)return "Fog";
    if(c==56||c==57||c==66||c==67)return "Freezing";
    if(c>=51&&c<=55)return "Drizzle";
    if(c>=61&&c<=65)return "Rain";
    if((c>=71&&c<=77)||c==85||c==86)return "Snow";
    if(c>=80&&c<=82)return "Showers";
    if(c>=95&&c<=99)return "Storm";
    return "--";
}
// Twenty-unit icon grid, shared by the week rows and enlarged hourly scene.
inline void icon(int c,bool night,int x,int y,int s,uint16_t bg,bool light){
    const uint16_t sun=light?0xec40:0xff20,cloud=light?0x7431:0xce9e;
    const uint16_t water=light?0x031a:0x4e1f,snow=light?0x0211:0xffff;
    auto dot=[&](int a,int b,int r,uint16_t color){tft.fillCircle(x+a*s,y+b*s,r*s,color);};
    auto line=[&](int a,int b,int u,int v,uint16_t color){
        for(int i=0;i<s;i++)tft.drawLine(x+a*s+i,y+b*s,x+u*s+i,y+v*s,color);
    };
    if(c<0||c>99){tft.drawFastHLine(x+5*s,y+10*s,10*s,cloud);return;}
    if(c<=2){
        int a=c?7:10,b=c?7:10,r=c?4:6;
        if(night){
            dot(a,b,r,snow);dot(a+2,b-2,r-1,bg);dot(15,4,1,sun);
        }else{
            for(int k=0;k<8;k++){
                float angle=k*0.78539816f;
                int dx=lroundf((r+2)*cosf(angle)),dy=lroundf((r+2)*sinf(angle));
                dot(a+dx,b+dy,1,sun);
            }
            dot(a,b,r-1,sun);
        }
        if(!c)return;
    }
    int base=c<4?15:11;
    dot(5,base-3,3,cloud);dot(10,base-5,5,cloud);dot(15,base-3,3,cloud);
    tft.fillRect(x+5*s,y+(base-3)*s,10*s,3*s+1,cloud);
    if(c<4)return;
    if(c<=48){
        tft.fillRect(x+2*s,y+13*s,14*s,s,cloud);
        tft.fillRect(x+5*s,y+16*s,13*s,s,cloud);
    }else if(c>=95){
        line(11,11,8,15,sun);line(8,15,11,15,sun);line(11,15,8,19,sun);
        if(c>95){dot(4,15,1,snow);dot(16,16,1,snow);}
    }else for(int a=5;a<=15;a+=5){
        if((c>=71&&c<=77)||c==85||c==86){
            int b=a==10?17:15;
            line(a-1,b,a+1,b,snow);line(a,b-1,a,b+1,snow);
        }else if(c<60)dot(a,15,1,water);
        else line(a+1,13,a-1,17,water);
    }
}
}
