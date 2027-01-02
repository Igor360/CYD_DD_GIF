#pragma once
namespace NoteList {
constexpr int top=39, rowHeight=32, rows=5, height=rows*rowHeight;
constexpr int textX=44, boxSize=26;
constexpr int rowAt(int y){
    return y>=top && y<top+height ? (y-top)/rowHeight : -1;
}
}
void openCalendar();
void openNotes();
bool refreshCalendar();
bool calendarBack(int x,int y);
bool notesVisible();
void scrollNotes(int steps);
#include <time.h>
namespace EventBanner {
constexpr int left=156,width=164,height=24;
constexpr int top(bool digital){return digital?32:160;}
enum class View { Dashboard, Animation, Date };
struct Box {
    int x,y,w;
    constexpr bool contains(int a,int b) const {
        return a>=x && a<x+w && b>=y && b<y+height;
    }
    constexpr int columns() const {return (w-20)/12;}
};
constexpr Box layout(View v,bool digital){
    return v==View::Animation?Box{1,18,152}:
           v==View::Date?Box{6,212,308}:Box{left,top(digital),width};
}
constexpr bool hit(int x,int y,bool digital){
    return layout(View::Dashboard,digital).contains(x,y);
}
}
bool hideEventBanner(int x,int y);
bool hasClockEvent(const struct tm &ti);
bool updateEventBanner(const struct tm &ti,bool redraw,EventBanner::View view=EventBanner::View::Dashboard);
