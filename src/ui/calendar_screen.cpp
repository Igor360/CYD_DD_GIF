#include "ukraine_flag.h"
#include "outline.h"
#include "../data/events.h"
#include "note_font.h"
#include "note_layout.h"
#include "../data/notes.h"
#include "calendar_screen.h"
#include "calendar_math.h"
#include "display_output.h"
#include "theme.h"
#include "ui_palette.h"
#include <time.h>

namespace {
using MonthGrid::Month;
Month view{2000,1}, today{2000,1};
int todayDay=0;
unsigned long checked=0;
bool followToday=true;
enum Mode { Monthly, Annual, List, Reader, EventDay };
Mode mode=Monthly;
NoteLayout::Cell cells[120];
struct VisibleNote { int slot; uint32_t version; };
            // Palette shared with previewBits(). Index zero is transparent.
            static const uint16_t colors[]={0,0x1906,0xffff,0xf986,0xfc84,0xfee4,
                0x3e2c,0x044d,0x36df,0x231d,0x9a1b,0xfb14,0x8225,0xfe32,0x94d5,0x52ce};
VisibleNote openRow{};
int page=0,pages=1;
VisibleNote visible[Notes::capacity];
constexpr int pageRows=NoteList::rows;
int rowCount=0,offset=0,total=0;
bool flagPattern(const Notes::Icon &icon){
    // Match the two solid bands in stored Ukrainian flag previews.
    for(int j=16;j<112;j++)
        if(icon.packed[j]!=(j<64?0x99:0x55))return false;
    return true;
}
void drawFlag(int x,int y,int width,int half){
    // The panel driver already handles RGB/BGR. Only undo a menu negative.
    UkraineFlag::draw(tft,x,y,width,half,canvasIsNegative());
}
const char *noteError=nullptr;
const char *const months[]={"January","February","March","April","May","June",
                            "July","August","September","October","November","December"};
const char *const days[]={"Mo","Tu","We","Th","Fr","Sa","Su"};

char agendaDate[12]{},hiddenDate[12]{},bannerDate[12]{};
int agendaIndex=0;
int displayedSlot=-1;
uint32_t displayedVersion=0;
bool saveFailed=false;
constexpr int eventButtonY=164;
bool showAction(const Agenda::Event &e){
    return e.calendarOnly || !strcmp(agendaDate,hiddenDate);
}
bool bannerShown=false;
unsigned long bannerStart=0;
void eventGlyph(uint32_t cp,int x,int y,uint16_t color){
    if(cp==0x110000){drawFlag(x,y+6,10,4);return;}
    const auto rows=noteFont[NoteLayout::glyph(cp)];
    for(int r=0;r<22;r++)for(int b=0;b<12;b++)
        if(rows[r]&(1<<b))tft.drawPixel(x+b,y+r,color);
}
void monthDate(char *out,int day){
    snprintf(out,12,"%04d-%02d-%02d",view.year,view.month,day);
}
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
    Agenda::changed=false;
    const uint16_t bg=SettingsUI::base(),fg=SettingsUI::ink(),card=SettingsUI::panelColor();
    const bool light=SettingsUI::light();
    const uint16_t accent=SettingsUI::accent(), muted=light?0x636d:0x9412;
    const uint16_t weekend=light?0x9806:0xfdb2;
    clearCanvas(bg);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(fg,bg);
    if(mode==EventDay){
        int slots[Agenda::capacity];
        int count=Agenda::indices(agendaDate,slots);
        if(agendaIndex>=count)agendaIndex=0;
        displayedSlot=count?slots[agendaIndex]:-1;
        displayedVersion=count?Agenda::entries[displayedSlot].version:0;
        tft.drawString(agendaDate,160,17,4);
        tft.drawFastHLine(8,36,304,muted);
        if(count){
            const auto &e=Agenda::entries[slots[agendaIndex]];
            char meta[48];
            snprintf(meta,sizeof meta,"%s     %d / %d",*e.time?e.time:"All day",agendaIndex+1,count);
            tft.setTextColor(accent,bg);
            tft.drawString(saveFailed?"Save failed. Tap to retry.":meta,160,50,2);
            int n=NoteLayout::layout(e.title,cells);
            // Fall back to character wrapping when word breaks would cover the button.
            const bool tight=n && cells[n-1].y>=4;
            for(int i=0;i<n;i++){
                int x=tight?(i%25)*12:cells[i].x;
                int line=tight?i/25:cells[i].y;
                eventGlyph(cells[i].cp,10+x,64+22*line,fg);
            }
            const bool show=showAction(e);
            if(show)Outline::box(6,eventButtonY,308,34,7,accent);
            else tft.drawRoundRect(6,eventButtonY,308,34,7,accent);
            tft.setTextColor(show?(light?TFT_WHITE:TFT_BLACK):accent,show?accent:bg);
            tft.drawString(show?"Show on clock":"Hide from clock",160,181,2);
        }else tft.drawString("No events",160,106,2);
        const char *labels[]={"Back","Previous","Next"};
        for(int i=0;i<3;i++){
            tft.setTextColor(i && count<2?muted:fg,card);
            Outline::box(5+105*i,203,100,33,8,card);
            tft.drawString(labels[i],55+105*i,219,2);
        }
        return;
    }
    char title[32];
    snprintf(title,sizeof(title),"%s %d",months[view.month-1],view.year);
    if(mode==Annual)snprintf(title,sizeof(title),"%d",view.year);
    if(mode==Reader){
        Notes::changed=false;
        Notes::Item item{};
        if(!Notes::read(openRow.slot,item)||item.version!=openRow.version){
            mode=List;noteError="List changed. Reopen note.";drawCalendar();return;
        }
        int count=NoteLayout::layout(item.text,cells);
        pages=count?1+cells[count-1].y/7:1;
        tft.drawString(item.done?"Completed":"To-do",160,16,2);
        tft.drawFastHLine(8,31,304,muted);
        for(int i=0;i<count;i++){
            auto &c=cells[i];
            if(c.y/7!=page)continue;
            int x=10+c.x,y=37+23*(c.y%7);
            if(c.cp==0x110000)drawFlag(x,y+5,16,6);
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
        Outline::box(6,204,100,32,8,card);
        tft.setTextColor(fg,card);
        tft.drawString("Back",56,220,2);
        if(pages>1)Outline::box(110,204,100,32,8,card);
        if(pages>1)tft.drawString(page?"Previous":"Next",160,220,2);
        Outline::box(214,204,100,32,8,accent);
        tft.setTextColor(bg,accent);
        tft.drawString(item.done?"Undo":"Done",264,220,2);
        return;
    }
    if(mode==List) {
        Notes::changed=false;
        total=rowCount=0;
        bool failed=false;
        if(noteError)tft.drawString(noteError,160,19,2);
        else {
            tft.drawString("To-dos & notes",160,19,4);
            // drawFlag(277,9,32,10);
        }
        Notes::Item item{};
        for(int i=0;i<Notes::capacity;i++){
            if(!Notes::read(i,item)){failed=true;break;}
            if(item.version)visible[total++]={i,item.version};
        }
        if(offset>total-pageRows)offset=total>pageRows?total-pageRows:0;
        constexpr int textX=NoteList::textX;
        for(int i=offset;i<total && rowCount<pageRows;i++){
            if(!Notes::read(visible[i].slot,item)){failed=true;break;}
            const int top=NoteList::top+rowCount*NoteList::rowHeight;
            const int y=top+7;
            Outline::box(5,top,299,30,7,card);
            ++rowCount;
            const int boxY=top+2;
            tft.fillRoundRect(9,boxY,NoteList::boxSize,NoteList::boxSize,6,item.done&&!light?Outline::success:accent);
            if(item.done){
                for(int dy=-1;dy<=1;++dy){
                    tft.drawLine(14,boxY+12+dy,20,boxY+18+dy,bg);
                    tft.drawLine(20,boxY+18+dy,30,boxY+7+dy,bg);
                }
            }else{
                tft.fillRoundRect(11,boxY+2,NoteList::boxSize-4,NoteList::boxSize-4,3,card);
            }
            int inkWidth=0;
            for(int bitIndex=0;bitIndex<4096;bitIndex++){
                if(!(item.pixels[bitIndex/8]&(128>>(bitIndex%8))))continue;
                int col=bitIndex%256;
                tft.drawPixel(textX+col,y+bitIndex/256,item.done?muted:fg);
                if(col>=inkWidth)inkWidth=col+1;
            }
            for(int k=0;k<item.count;k++){
                const auto &icon=item.icons[k];
                if(icon.x>240)continue;
                if(flagPattern(icon)){
                    drawFlag(textX+icon.x,y+2,16,6);
                    if(icon.x+16>inkWidth)inkWidth=icon.x+16;
                    continue;
                }
                for(int j=0;j<256;j++){
                    int index=(icon.packed[j/2]>>(j%2?0:4))&15;
                    if(index)tft.drawPixel(textX+icon.x+j%16,y+j/16,colors[index]);
                }
                if(icon.x+16>inkWidth)inkWidth=icon.x+16;
            }
            if(item.done && inkWidth)tft.drawFastHLine(textX-1,y+8,inkWidth+2,fg);
        }
        if(failed || !rowCount)tft.drawString(failed?"Notes unavailable":"Add notes in the web UI",160,110,2);
        if(total>pageRows){
            tft.fillRect(308,NoteList::top,4,NoteList::height,muted);
            tft.fillRect(308,NoteList::top+NoteList::height*offset/total,4,NoteList::height*pageRows/total,accent);
        }
        char range[24];
        snprintf(range,sizeof range,"%d-%d/%d",total?offset+1:0,offset+rowCount,total);
        const char *buttons[]={"Back","Up",range,"Down"};
        for(int i=0;i<4;i++){
            bool off=(i==1 && !offset)||(i==3 && offset+rowCount>=total);
            Outline::box(4+79*i,203,74,33,8,card);
            tft.setTextColor(off?muted:i==2?accent:fg,card);
            tft.drawString(buttons[i],41+79*i,219,2);
        }
        return;
    }
    tft.drawString(title,160,19,tft.textWidth(title,4)>212?2:4);
    for(int side=-1;side<=1;side+=2){
        int x=160+side*133;
        Outline::box(x-21,3,43,32,8,card);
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
            Outline::box(x,y,75,51,7,card);
            if(m.same(today))tft.drawRoundRect(x,y,75,51,4,accent);
            tft.setTextColor(m.same(today)?accent:fg,card);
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
            if(here)tft.fillRoundRect(x-19,y-10,39,21,6,mark?accent:card);
            tft.setTextColor(mark?(light?TFT_WHITE:TFT_BLACK):(!here?muted:(c>=5?weekend:fg)),mark?accent:here?card:bg);
            tft.drawString(String(value),x,y,2);
            if(here){
                char date[12];monthDate(date,n);
                int slots[Agenda::capacity];
                if(Agenda::indices(date,slots))tft.fillCircle(x+13,y+5,2,mark?bg:accent);
            }
        }
    }
    tft.drawFastHLine(7,58,306,muted);
    }
    const char *labels[]={"Back",mode==Annual?"Month":"Year","Notes","Today"};
    for(int i=0;i<4;i++){
        int x=4+78*i;
        if(i==3)Outline::box(x,203,74,33,7,light?0xdefb:accent,true);
        else Outline::box(x,203,74,33,7,card);
        tft.setTextColor(i==3&&SettingsUI::darkLabel()?TFT_BLACK:fg,i==3?(light?0xdefb:accent):card);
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
    if(Agenda::changed){drawCalendar();return true;}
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
    if(mode==EventDay){
        int slots[Agenda::capacity],count=Agenda::indices(agendaDate,slots);
        saveFailed=false;
        if(y>=200){
            if(x<107)mode=Monthly;
            else if(count)agendaIndex=(agendaIndex+count+(x<213?-1:1))%count;
        }else if(y>=eventButtonY && y<198 && x>=6 && x<314 && agendaIndex<count){
            const int slot=slots[agendaIndex];
            auto event=Agenda::entries[slot];
            // A web edit may have reordered the list since the last redraw.
            if(slot==displayedSlot && event.version==displayedVersion){
                const bool show=showAction(event);
                const uint32_t calendarOnly=show?0u:1u;
                if(event.calendarOnly!=calendarOnly){
                    event.calendarOnly=calendarOnly;
                    if(++event.version==0)event.version=1;
                    saveFailed=!Agenda::save(slot,event);
                }
                if(!saveFailed && show && !strcmp(hiddenDate,agendaDate))hiddenDate[0]=0;
            }
        }
        drawCalendar();return false;
    }
    if(mode==Monthly && y>=60 && y<198 && x>=6 && x<314){
        int n=(y-60)/23*7+(x-6)/44-view.firstColumn()+1;
        if(n>=1&&n<=view.length()){
            monthDate(agendaDate,n);agendaIndex=0;saveFailed=false;mode=EventDay;drawCalendar();
        }
        return false;
    }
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
        }
        else if(NoteList::rowAt(y)>=0 && NoteList::rowAt(y)<rowCount){
            const VisibleNote row=visible[offset+NoteList::rowAt(y)];
            if(x>=NoteList::textX){openRow=row;mode=Reader;page=0;drawCalendar();return false;}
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

extern bool isDigitalClock;
static EventBanner::View bannerView=EventBanner::View::Dashboard;
bool hasClockEvent(const struct tm &ti){
    char date[12]={};
    int slots[Agenda::capacity];
    return strftime(date,sizeof date,"%Y-%m-%d",&ti) && strcmp(date,hiddenDate) && Agenda::indices(date,slots,true)>0;
}
static void clearEventStrip(){
    // Column 155 is outside both the weather tile and the digital banner.
    // Copy its row colors to preserve the background on gradient themes.
    for(int y=EventBanner::top(true);y<EventBanner::top(true)+EventBanner::height;++y)
        tft.drawFastHLine(EventBanner::left,y,EventBanner::width,tft.readPixel(EventBanner::left-1,y));
}
bool hideEventBanner(int x,int y){
    const auto box=EventBanner::layout(bannerView,isDigitalClock);
    if(!bannerShown || !box.contains(x,y))return false;
    if(bannerView!=EventBanner::View::Dashboard)tft.fillRect(box.x,box.y,box.w,EventBanner::height,getBgColor());
    else if(isDigitalClock)clearEventStrip();
    strcpy(hiddenDate,bannerDate);
    bannerShown=false;
    return true;
}
bool updateEventBanner(const struct tm &ti,bool redraw,EventBanner::View screen){
    const auto box=EventBanner::layout(screen,isDigitalClock);
    if(screen!=bannerView){
        bannerView=screen;
        bannerShown=false;
        redraw=true;
        bannerStart=millis();
    }
    static int index=0,previous=-1;
    char date[12]={};
    if(!strftime(date,sizeof date,"%Y-%m-%d",&ti))return false;
    if(strcmp(date,bannerDate)||Agenda::changed){
        if(strcmp(date,bannerDate))hiddenDate[0]=0;
        strcpy(bannerDate,date);
        index=0;previous=-1;bannerStart=millis();
        Agenda::changed=false;
    }
    int slots[Agenda::capacity];
    int count=Agenda::indices(date,slots,true);
    if(!count||!strcmp(hiddenDate,date)){
        if(!bannerShown)return false;
        bannerShown=false;
        if(screen==EventBanner::View::Date)return true; // Already redrawn with full date.
        if(screen==EventBanner::View::Animation){
            tft.fillRect(box.x,box.y,box.w,EventBanner::height,getBgColor());
            return true;
        }
        if(isDigitalClock){clearEventStrip();return true;}
        tft.fillRect(155,160,165,24,getBgColor());
        char text[32];strftime(text,sizeof text,"%B %d, %Y",&ti);
        tft.setTextDatum(MC_DATUM);tft.setFreeFont(nullptr);tft.setTextSize(1);
        tft.setTextColor(getTextColor(),getBgColor());
        tft.drawString(text,230,175,2);
        return true;
    }
    if(index>=count)index=0;
    const auto &e=Agenda::entries[slots[index]];
    char line[90];
    snprintf(line,sizeof line,"%s%s%s",e.time,*e.time?" ":"",e.title);
    int n=NoteLayout::layout(line,cells);
    int last=n>box.columns()?n-box.columns():0;
    unsigned long elapsed=millis()-bannerStart;
    if(elapsed>=5000UL+last*300UL && (count>1||last)){
        index=(index+1)%count;bannerStart=millis();previous=-1;
        return updateEventBanner(ti,true,screen);
    }
    int start=elapsed<2000?0:int((elapsed-2000)/300);
    if(start>last)start=last;
    if(!redraw&&bannerShown&&previous==start)return false;
    previous=start;bannerShown=true;
    tft.fillRoundRect(box.x,box.y,box.w,EventBanner::height,5,0x11ea);

    tft.fillCircle(box.x+7,box.y+12,3,0xff60);
    for(int j=0;j<box.columns()&&start+j<n;j++)
        eventGlyph(cells[start+j].cp,box.x+15+j*12,box.y+1,TFT_WHITE);
    return true;
}
