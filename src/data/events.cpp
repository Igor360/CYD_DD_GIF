#include <stddef.h>
#include "events.h"
#include <Preferences.h>
namespace Agenda {
Event entries[capacity]{};
bool changed=false;
static Preferences prefs;
static bool loaded=false;
static const char *keys[]={"e0","e1","e2","e3","e4","e5","e6","e7","e8","e9","ea","eb"};
bool load(){
    if(loaded)return true;
    static bool opened=false;
    if(!opened)opened=prefs.begin("agenda",false);
    if(!opened)return false;
    for(int i=0;i<capacity;i++){
        if(!prefs.isKey(keys[i]))continue;
        Event e{};
        // Old records end before the visibility field. Zero keeps them visible.
        const size_t n=prefs.getBytesLength(keys[i]);
        if(n!=offsetof(Event,calendarOnly) && n!=sizeof e)return false;
        if(prefs.getBytes(keys[i],&e,n)!=n||e.calendarOnly>1||e.date[10]||e.time[5]||e.title[80]||
           !validDate(e.date)||!validTime(e.time))return false;
        entries[i]=e;
    }
    return loaded=true;
}
bool save(int slot,const Event &e){
    if(slot<0||slot>=capacity||!load())return false;
    if(e.version){
        if(!validDate(e.date)||!validTime(e.time)||!*e.title)return false;
        if(prefs.putBytes(keys[slot],&e,sizeof e)!=sizeof e)return false;
    }else if(!prefs.remove(keys[slot]))return false;
    entries[slot]=e;
    changed=true;
    return true;
}
int indices(const char *date,int *slots,bool clockOnly){
    int n=0;
    for(int i=0;i<capacity;i++){
        const auto &e=entries[i];
        if(!e.version||(clockOnly && e.calendarOnly)||strcmp(date,e.date))continue;
        int j=n++;
        while(j && strcmp(entries[slots[j-1]].time,e.time)>0){slots[j]=slots[j-1];--j;}
        slots[j]=i;
    }
    return n;
}
}
