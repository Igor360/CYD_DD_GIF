#pragma once
void openWeek(int day=-1);
bool touchWeek(int x,int y);

// A clock without weather may never have populated the weekly forecast.
constexpr bool forecastNeedsFetch(bool currentReady,bool weekReady,unsigned long last,
                                  unsigned long now,unsigned long interval){
    return !currentReady || !weekReady || !last || now-last>=interval;
}
