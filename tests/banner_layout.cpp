#include "../src/ui/calendar_screen.h"
using namespace EventBanner;
static_assert(top(true)>30 && top(true)+height<=61,"Keep status and time clear");
static_assert(left>=155 && left+width<=320,"Avoid weather and stay on panel");
static_assert(hit(230,44,true) && !hit(230,175,true),"Digital tap target");
static_assert(!hit(230,44,false) && hit(230,175,false),"Analog tap target");
static_assert(!hit(305,20,true) && !hit(230,85,true),"Keep other controls active");
int main(){}
constexpr Box anim=layout(View::Animation,true), dateBox=layout(View::Date,true);
static_assert(anim.y+height<=61 && anim.x+anim.w<=154,"Avoid GIF and clock");
static_assert(anim.contains(75,30)&&!anim.contains(75,100),"Animation tap");
static_assert(dateBox.y>=205 && dateBox.y+height<=240,"Avoid date and edges");
static_assert(dateBox.contains(160,220)&&!dateBox.contains(160,190),"Date tap");
static_assert(anim.columns()==11 && dateBox.columns()==24,"Scrolling widths");
