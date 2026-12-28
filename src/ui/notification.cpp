#include "../net/notification.h"
#include "display_output.h"
#include "note_font.h"
#include "note_layout.h"
namespace Notify {
Queue queue;
void draw(const Message &item){
    constexpr uint16_t bg=0x0843,accent=0x77df;
    clearCanvas(bg);
    static NoteLayout::Cell cells[120];
    auto printText=[](const char *s,int top,uint16_t color){
        int n=NoteLayout::layout(s,cells);
        const bool compact=n>0 && cells[n-1].y>(top==7?0:6);
        for(int i=0;i<n;i++){
            int x=10+(compact?(i%25)*12:cells[i].x);
            int y=top+(compact?i/25:cells[i].y)*23;
            const auto rows=noteFont[NoteLayout::glyph(cells[i].cp)];
            for(int r=0;r<22;r++)for(int b=0;b<12;b++)
                if(rows[r]&(1<<b))tft.drawPixel(x+b,y+r,color);
        }
    };
    printText(item.title,7,accent);
    tft.drawFastHLine(10,34,300,0x324b);
    printText(item.message,40,TFT_WHITE);
    tft.setTextSize(1);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(accent,bg);
    tft.drawString("Tap to dismiss",160,224,2);
    presentDisplay();
}
}
