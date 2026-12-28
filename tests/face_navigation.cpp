#include "../src/ui/face_navigation.h"
#include "../src/ui/settings_layout.h"
#include <cassert>
using namespace FaceNavigation;
int main(){
    static_assert(count==16 && pages==2,"Keep all watch faces available");
    for(int id=dashboard;id<=13;++id){
        int i=indexOf(id);
        assert(faces[i].id==id && faces[i].name[0]);
        auto b=SettingsLayout::faceTile(i%perPage);
        assert(b.hit(b.x+75,b.y+21));
        assert(validated(id)==id);
    }
    assert(validated(100)==dashboard);
    assert(cityHit(dashboard,230,211,false));
    assert(!cityHit(dashboard,270,211,false));
    assert(!cityHit(dashboard,230,193,false));
    assert(cityHit(ModernClock::outlook,63,80,true));
    assert(!cityHit(ModernClock::outlook,63,114,true));
    assert(cityHit(MatrixClock::forecastFace,220,13,false));
    assert(!cityHit(MatrixClock::forecastFace,220,51,false));
    assert(!cityHit(animation,230,211,false));
}
