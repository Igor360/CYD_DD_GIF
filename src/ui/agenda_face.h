#pragma once
#include <time.h>
namespace AgendaFace {
constexpr int face=20;
enum Target {NotesList,Calendar,Clock,Previous,Next,Event,Weather,Settings};
inline Target target(int x,int y){
    if(x>=278 && y<40)return Settings;
    if(y<78)return x<76?NotesList:y<29?Calendar:Clock;
    if(y<167)return x<40?Previous:x>=280?Next:Event;
    return Weather;
}
inline int cycle(int i,int step,int n){return n?(i+n+step)%n:0;}
void draw(const tm &local);
bool browse(Target action);
void tap(Target action);
}
