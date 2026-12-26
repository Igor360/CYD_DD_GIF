#include "note_font.h"
#include "note_layout.h"
#include "../data/notes.h"
#include "calendar_screen.h"
#include "calendar_math.h"
#include "display_output.h"
#include "theme.h"
#include <time.h>

namespace {
using MonthGrid::Month;
Month view{2000,1}, today{2000,1};
int todayDay=0;
unsigned long checked=0;
bool followToday=true;
enum Mode { Monthly, Annual, List, Reader };
Mode mode=Monthly;
struct VisibleNote { int slot; uint32_t version; };
            // Palette shared with previewBits(). Index zero is transparent.
            static const uint16_t colors[]={0,0x1906,0xffff,0xf986,0xfc84,0xfee4,
                0x3e2c,0x044d,0x36df,0x231d,0x9a1b,0xfb14,0x8225,0xfe32,0x94d5,0x52ce};
VisibleNote openRow{};
int page=0,pages=1;
VisibleNote visible[Notes::capacity];
constexpr int pageRows=6;
int rowCount=0,offset=0,total=0;
bool flagPattern(const Notes::Icon &icon){
    // Match the two solid bands in stored Ukrainian flag previews.
    for(int j=16;j<112;j++)
        if(icon.packed[j]!=(j<64?0x99:0x55))return false;
    return true;
}
void drawFlag(int x,int y,int width,int half,bool swap){
    tft.fillRect(x,y,width,half,swap?0xF800:0x001F);
    tft.fillRect(x,y+half,width,half,swap?0x07FF:0xFFE0);
}
const char *noteError=nullptr;
const char *const months[]={"January","February","March","April","May","June",
                            "July","August","September","October","November","December"};
const char *const days[]={"Mo","Tu","We","Th","Fr","Sa","Su"};

bool readDate(){
    checked=millis();
    time_t now=time(nullptr);
    struct tm local{};
    if(!localtime_r(&now,&local) || local.tm_year<100)return false;
    Month next{local.tm_year+1900,local.tm_mon+1};
    if(today.same(next) && todayDay==local.tm_mday)return false;
    today=next;
    todayDay=local.tm_mday;
    if(followToday)view=today;
    return true;
}

void drawCalendar(){
    const uint16_t bg=getBgColor(),fg=getTextColor();
    const bool light=bg==TFT_WHITE || fg==TFT_BLACK;
    const uint16_t accent=light?0x032A:0x4F39, muted=light?0x8430:0x632E;
    const uint16_t weekend=light?0x9806:0xFC92;
    clearCanvas(bg);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(fg,bg);
    char title[32];
    snprintf(title,sizeof(title),"%s %d",months[view.month-1],view.year);
    if(mode==Annual)snprintf(title,sizeof(title),"%d",view.year);
    if(mode==Reader){
        Notes::changed=false;
        Notes::Item item{};
        if(!Notes::read(openRow.slot,item)||item.version!=openRow.version){
            mode=List;noteError="List changed. Reopen note.";drawCalendar();return;
        }
        static NoteLayout::Cell cells[120];
        int count=NoteLayout::layout(item.text,cells);
        pages=count?1+cells[count-1].y/7:1;
        tft.drawString(item.done?"Completed":"To-do",160,16,2);
        tft.drawFastHLine(8,31,304,muted);
        for(int i=0;i<count;i++){
            auto &c=cells[i];
            if(c.y/7!=page)continue;
            int x=10+c.x,y=37+23*(c.y%7);
            if(c.cp==0x110000)drawFlag(x,y+5,16,6,Notes::swapFlag());
            else if(c.icon>=0 && c.icon<item.count){
                const auto &icon=item.icons[c.icon];
                for(int j=0;j<256;j++){
                    int index=(icon.packed[j/2]>>(j%2?0:4))&15;
                    if(index)tft.drawPixel(x+j%16,y+3+j/16,colors[index]);
                }
            }else{
                auto rows=noteFont[NoteLayout::glyph(c.cp)];
                for(int r=0;r<22;r++)for(int b=0;b<12;b++)
                    if(rows[r]&(1<<b))tft.drawPixel(x+b,y+r,fg);
            }
            if(item.done)tft.drawFastHLine(x,y+11,c.icon>=0?18:12,fg);
        }
        tft.drawRoundRect(6,204,100,32,7,accent);
        tft.drawString("Back",56,220,2);
        if(pages>1)tft.drawString(page?"Previous":"Next",160,220,2);
        tft.drawRoundRect(214,204,100,32,7,accent);
        tft.drawString(item.done?"Undo":"Done",264,220,2);
        return;
    }
    if(mode==List) {
        Notes::changed=false;
        total=rowCount=0;
        bool failed=false;
        const bool swap=Notes::swapFlag();
        if(noteError)tft.drawString(noteError,160,19,2);
        else {
            tft.drawString("To-dos & notes",160,19,4);
            drawFlag(277,9,32,10,swap);
        }
        Notes::Item item{};
        for(int i=0;i<Notes::capacity;i++){
            if(!Notes::read(i,item)){failed=true;break;}
            if(item.version)visible[total++]={i,item.version};
        }
        if(offset>total-pageRows)offset=total>pageRows?total-pageRows:0;
        int y=44;
        for(int i=offset;i<total && rowCount<pageRows;i++){
            if(!Notes::read(visible[i].slot,item)){failed=true;break;}
            ++rowCount;
            tft.drawRoundRect(10,y,16,16,4,accent);
            if(item.done){
                tft.drawLine(13,y+8,17,y+12,accent);
                tft.drawLine(17,y+12,23,y+4,accent);
            }
            int inkWidth=0;
            for(int bitIndex=0;bitIndex<4096;bitIndex++){
                if(!(item.pixels[bitIndex/8]&(128>>(bitIndex%8))))continue;
                int col=bitIndex%256;
                tft.drawPixel(36+col,y+bitIndex/256,item.done?muted:fg);
                if(col>=inkWidth)inkWidth=col+1;
            }
            for(int k=0;k<item.count;k++){
                const auto &icon=item.icons[k];
                if(icon.x>240)continue;
                if(flagPattern(icon)){
                    drawFlag(36+icon.x,y+2,16,6,swap);
                    if(icon.x+16>inkWidth)inkWidth=icon.x+16;
                    continue;
                }
                for(int j=0;j<256;j++){
                    int index=(icon.packed[j/2]>>(j%2?0:4))&15;
                    if(index)tft.drawPixel(36+icon.x+j%16,y+j/16,colors[index]);
                }
                if(icon.x+16>inkWidth)inkWidth=icon.x+16;
            }
            if(item.done && inkWidth)tft.drawFastHLine(35,y+8,inkWidth+2,fg);
            tft.drawFastHLine(10,y+20,300,muted);
            y+=26;
        }
        if(failed || y==44)tft.drawString(failed?"Notes unavailable":"Add notes in the web UI",160,110,2);
        if(total>pageRows){
            tft.fillRect(308,39,4,156,muted);
            tft.fillRect(308,39+156*offset/total,4,156*pageRows/total,accent);
        }
        char range[24];
        snprintf(range,sizeof range,"%d-%d/%d",total?offset+1:0,offset+rowCount,total);
        const char *buttons[]={"Back","Up",range,"Down"};
        for(int i=0;i<4;i++){
            bool off=(i==1 && !offset)||(i==3 && offset+rowCount>=total);
            if(i!=2)tft.drawRoundRect(4+79*i,203,74,33,7,off?muted:accent);
            tft.setTextColor(off?muted:fg,bg);
            tft.drawString(buttons[i],41+79*i,219,2);
        }
        return;
    }
    tft.drawString(title,160,19,4);
    for(int side=-1;side<=1;side+=2){
        int x=160+side*133;
        tft.drawRoundRect(x-21,3,43,32,7,muted);
        for(int k=0;k<2;k++){
            tft.drawLine(x-side*3+k,13,x+side*3+k,19,accent);
            tft.drawLine(x+side*3+k,19,x-side*3+k,25,accent);
        }
    }
    if(mode==Annual){
        for(int i=0;i<12;i++){
            Month m{view.year,i+1};
            int x=4+i%4*78,y=39+i/4*54;
            char label[4]={months[i][0],months[i][1],months[i][2],0};
            tft.drawRoundRect(x,y,75,51,6,m.same(today)?accent:muted);
            tft.setTextColor(m.same(today)?accent:fg,bg);
            tft.drawString(label,x+37,y+10,2);
            int start=m.firstColumn();
            for(int n=1;n<=m.length();n++){
                int cell=start+n-1,c=cell%7;
                bool mark=m.same(today)&&n==todayDay;
                tft.fillRect(x+12+c*8,y+20+cell/7*5,mark?6:3,mark?4:2,
                             mark?accent:(c>=5?weekend:fg));
            }
        }
    }else{
    const int first=view.firstColumn(), count=view.length();
    const int prev=view.adjacent(-1).length();
    for(int c=0;c<7;c++){
        const int x=28+c*44;
        tft.setTextColor(c>=5?weekend:accent,bg);
        tft.drawString(days[c],x,48,2);
        for(int r=0;r<6;r++){
            const int y=71+r*23;
            const int n=r*7+c-first+1;
            const bool here=n>0 && n<=count;
            const bool mark=here && view.same(today) && n==todayDay;
            const int value=n<1?prev+n:(n>count?n-count:n);
            if(mark)tft.fillRoundRect(x-17,y-10,35,21,6,accent);
            tft.setTextColor(mark?(light?TFT_WHITE:TFT_BLACK):(!here?muted:(c>=5?weekend:fg)),mark?accent:bg);
            tft.drawString(String(value),x,y,2);
        }
    }
    tft.drawFastHLine(7,58,306,muted);
    }
    const char *labels[]={"Back",mode==Annual?"Month":"Year","Notes","Today"};
    for(int i=0;i<4;i++){
        int x=4+78*i;
        if(i==3)tft.fillRoundRect(x,203,74,33,7,accent);
        else tft.drawRoundRect(x,203,74,33,7,muted);
        tft.setTextColor(i==3?(light?TFT_WHITE:TFT_BLACK):fg,i==3?accent:bg);
        tft.drawString(labels[i],x+37,219,2);
    }
    tft.setTextColor(fg,bg);
}
}
void openCalendar(){
    mode=Monthly;
    followToday=true;
    readDate();
    view=today;
    drawCalendar();
}
bool refreshCalendar(){
    if((mode==List || mode==Reader) && Notes::changed){drawCalendar();return true;}
    if(millis()-checked<1000 || !readDate())return false;
    drawCalendar();
    return true;
}
bool notesVisible(){return mode==List;}
void scrollNotes(int steps){
    if(mode!=List)return;
    offset+=steps;
    if(offset<0)offset=0;
    noteError=nullptr;
    drawCalendar();
}
bool calendarBack(int x,int y){
    if(mode==Reader){
        if(y<200)return false;
        if(x<107)mode=List;
        else if(x<213){if(pages>1)page=page?0:1;}
        else{
            Notes::Item item{};
            if(Notes::read(openRow.slot,item)&&item.version==openRow.version){
                item.done=!item.done;
                if(++item.version==0)item.version=1;
                if(Notes::write(openRow.slot,item))openRow.version=item.version;
                else {mode=List;noteError="Save failed";}
            }else {mode=List;noteError="List changed";}
        }
        drawCalendar();return false;
    }
    if(mode==List){
        noteError=nullptr;
        if(y>=200){
            if(x<80){mode=Monthly;drawCalendar();}
            else if(x<160)scrollNotes(-1);
            else if(x>=238)scrollNotes(1);
        }else if(y<39 && x>=265){
            if(!Notes::toggleFlag())noteError="Color setting not saved";
            drawCalendar();
        }
        else if(y>=39 && y<39+26*rowCount){
            const VisibleNote row=visible[offset+(y-39)/26];
            if(x>=36){openRow=row;mode=Reader;page=0;drawCalendar();return false;}
            Notes::Item item{};
            if(!Notes::read(row.slot,item))noteError="Cannot read note";
            else if(item.version!=row.version)noteError="List changed. Tap again.";
            else{
                item.done=!item.done;
                if(++item.version==0)item.version=1;
                if(!Notes::write(row.slot,item))noteError="Could not save. Tap to retry.";
            }
            drawCalendar();
        }
        return false;
    }
    if(y>=200){
        if(x<80)return true;
        if(x<160)mode=mode==Annual?Monthly:Annual;
        else if(x<238){mode=List;offset=0;noteError=nullptr;}
        else {openCalendar();return false;}
    }else if(y<39 && (x<55 || x>=265)){
        int step=x<55?-1:1;
        Month next=mode==Annual?Month{view.year+step,view.month}:view.adjacent(step);
        if(next.year<1 || next.year>9999)return false;
        view=next;
        followToday=view.same(today);
    }else if(mode==Annual && y>=39){
        view.month=(y-39)/54*4+x/80+1;
        followToday=view.same(today);
        mode=Monthly;
    }else return false;
    drawCalendar();
    return false;
}
