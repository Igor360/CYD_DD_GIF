// g++ -std=c++11 -Itests/watch_mock tests/watch_choice.cpp -o /tmp/watch && /tmp/watch
#include "../src/ui/watch_choice.h"
int Preferences::value=0,Preferences::writes=0;
bool Preferences::available=true;
int main(){
    assert(WatchChoice::load()==FaceNavigation::dashboard);
    for(int id=-3;id<=20;++id){
        assert(WatchChoice::save(id));
        assert(WatchChoice::load()==id);
        int writes=Preferences::writes;
        assert(WatchChoice::save(id)&&Preferences::writes==writes);
    }
    Preferences::value=500;
    assert(WatchChoice::load()==FaceNavigation::dashboard);
    Preferences::available=false;
    assert(!WatchChoice::save(4));
    assert(WatchChoice::load()==FaceNavigation::dashboard);
}
