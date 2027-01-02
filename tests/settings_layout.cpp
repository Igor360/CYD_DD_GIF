#include "../src/ui/settings_layout.h"
#include <cassert>
#include <initializer_list>
#include "../src/ui/graphics_style.h"
using namespace SettingsLayout;
void check(std::initializer_list<Box> controls){
    for(auto b:controls){
        assert(b.x>=0 && b.y>=0 && b.x+b.w<=320 && b.y+b.h<=240);
        assert(b.hit(b.x+b.w/2,b.y+b.h/2));
        assert(!b.hit(b.x+b.w,b.y));
    }
    for(int y=0;y<240;y++)for(int x=0;x<320;x++){
        int count=0;
        for(auto b:controls)count+=b.hit(x,y);
        assert(count<=1);
    }
}
int main(){
    for(int i=0;i<GraphicsStyle::Count;i++){
        assert(GraphicsStyle::choice(GraphicsStyle::mode(i),i==GraphicsStyle::Invert)==i);
        if(i<GraphicsStyle::quickCount)assert(theme(i).hit(43+78*(i%4),56+32*(i/4)));
    }
    assert(GraphicsStyle::choice(THEME_BLUE,false)==GraphicsStyle::Dark);
    assert(GraphicsStyle::choice(THEME_YELLOW,true)==GraphicsStyle::Invert);
    check({back,help,swatch(0),swatch(1),swatch(2),swatch(3),swatch(4),swatch(5),swatch(6),swatch(7),swatch(8),swatch(9),swatch(10),swatch(11),swatch(12),swatch(13),swatch(14),swatch(15)});
    check({back,help,faceTile(0),faceTile(1),faceTile(2),faceTile(3),faceTile(4),faceTile(5),faceTile(6),faceTile(7)});
    assert(menuRows==3 && menuPages==5 && items[1][0]==notesId);
    assert(menuItem(4,160,200)==-1);
    int seen[14]={};
    for(int page=0;page<menuPages;page++){
        for(int row=0;row<menuRows;row++){
            int id=items[page][row];
            if(id<0)continue;
            auto b=menuRow(row);
            check({back,help,previousPage,nextPage,b});
            assert(menuItem(page,b.x,b.y)==id && menuItem(page,b.x+b.w-1,b.y+b.h-1)==id);
            ++seen[id];
        }
    }
    for(int n:seen)assert(n==1);
    check({back,unit(0),unit(1),unit(2),unit(3),unit(4),unit(5),coords});
    check({back,mode(0),mode(1),zone(0),zone(1),dst,action});
    check({back,installMode(0),installMode(1),action});
    check({back,help,theme(0),theme(1),theme(2),theme(3),theme(4),theme(5),theme(6),theme(7),slider,toggle(0),toggle(1),toggle(2),
        adjust(0,0),adjust(0,1),adjust(1,0),adjust(1,1),adjust(2,0),adjust(2,1)});
}
