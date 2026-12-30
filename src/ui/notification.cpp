#include "outline.h"
#include "../net/notification.h"
#include "display_output.h"
#include "note_font.h"
#include "note_layout.h"
#include <stdio.h>
namespace Notify {
Queue queue;
void draw(const Message &item){
    constexpr uint16_t bg=Outline::base,accent=0xdefb;
    clearCanvas(bg);
    static NoteLayout::Cell cells[120];
    const bool verify=item.callback.enabled();
    auto printText=[](const char *s,int top,uint16_t color){
        int n=NoteLayout::layout(s,cells);
        const bool compact=n>0 && cells[n-1].y>(top<60?0:4);
        for(int i=0;i<n;i++){
            int x=10+(compact?(i%25)*12:cells[i].x);
            int y=top+(compact?i/25:cells[i].y)*22;
            const auto rows=noteFont[NoteLayout::glyph(cells[i].cp)];
            for(int r=0;r<22;r++)for(int b=0;b<12;b++)
                if(rows[r]&(1<<b))tft.drawPixel(x+b,y+r,color);
        }
    };
    constexpr uint16_t mint=Outline::text,slate=Outline::card,coral=Outline::focus,muted=0x738e;
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    const int total=queue.size(),pos=queue.position();
    if(total>1){
        for(int i=0;i<2;i++){
            const int left=i?236:6;
            const bool enabled=i?pos<total:pos>1;
            Outline::box(left,3,78,33,8,slate);
            tft.setTextColor(enabled?accent:muted,slate);
            tft.drawString(i?"Next >":"< Prev",left+39,19,2);
        }
    }
    char heading[40];
    snprintf(heading,sizeof heading,"%s  %d / %d",verify?"REQUEST":"MESSAGE",pos,total);
    tft.setTextColor(verify?mint:accent,bg);
    tft.drawString(heading,160,19,2);
    printText(item.title,39,TFT_WHITE);
    Outline::box(4,62,312,116,10,slate);
    printText(item.message,65,0xdedb);
    if(verify){
        Outline::box(10,181,144,50,10,slate);
        tft.drawRoundRect(10,181,144,50,10,coral);
        tft.setTextColor(coral,slate);
        tft.drawString("Decline",82,206,4);
        Outline::box(166,181,144,50,10,Outline::focus,true);
        tft.setTextColor(SettingsUI::darkLabel()?TFT_BLACK:mint,Outline::focus);
        tft.drawString("Confirm",238,206,4);
    }else{
        Outline::box(10,181,300,50,10,Outline::focus,true);
        tft.setTextColor(SettingsUI::darkLabel()?TFT_BLACK:TFT_WHITE,Outline::focus);
        tft.drawString("Dismiss",160,206,4);
    }
    presentDisplay();
}
}
