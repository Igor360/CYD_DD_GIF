#include "../src/ui/face_navigation.h"
#include "../src/ui/settings_layout.h"
#include <initializer_list>
#include <cassert>
using namespace FaceNavigation;
int main(){
    static_assert(count==22 && pages==3,"Keep all watch faces available");
    for(int id=lightDashboard;id<=18;++id){
        int i=indexOf(id);
        assert(faces[i].id==id && faces[i].name[0]);
        auto b=SettingsLayout::faceTile(i%perPage);
        assert(b.hit(b.x+75,b.y+21));
        assert(validated(id)==id);
    }
    for(int id:{CalendarClock::face,CalendarClock::matrixFace,CalendarClock::weatherFace}){
        assert(calendarHit(id,10,75,true));
        assert(calendarHit(id,300,232,false));
        assert(!calendarHit(id,300,232,true));
        assert(!calendarHit(id,80,20,false));
    }
    assert(calendarHit(CalendarClock::face,260,20,false));
    assert(calendarHit(CalendarClock::weatherFace,80,49,false));
    assert(!calendarHit(CalendarClock::weatherFace,260,49,false));
    assert(calendarHit(ModernClock::planner,254,15,true));
    assert(calendarHit(ModernClock::planner,199,84,true));
    assert(!calendarHit(ModernClock::planner,200,84,true));
    assert(!calendarHit(ModernClock::planner,80,220,true));
    assert(calendarHit(MatrixClock::combinedFace,201,63,false));
    assert(!calendarHit(MatrixClock::combinedFace,202,63,false));
    assert(!calendarHit(ModernClock::outlook,90,112,false));
    assert(validated(100)==dashboard);
    assert(cityHit(lightDashboard,230,211,false));
    assert(cityHit(dashboard,230,211,false));
    assert(!cityHit(dashboard,270,211,false));
    assert(!cityHit(dashboard,230,193,false));
    assert(cityHit(ModernClock::outlook,63,80,true));
    assert(!cityHit(ModernClock::outlook,63,114,true));
    assert(cityHit(MatrixClock::forecastFace,220,13,false));
    assert(!cityHit(MatrixClock::forecastFace,220,51,false));
    assert(!cityHit(animation,230,211,false));
}
