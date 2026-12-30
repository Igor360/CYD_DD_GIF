#include "../src/ui/new_year_palette.h"
#include "../src/ui/panel_colors.h"
#include <cassert>
int main(){
    bool used[256]={};
    for(const auto &c:NewYearPalette::colors){
        int slot=((c.key&0xe000)>>8)|((c.key&0x0700)>>6)|((c.key&0x18)>>3);
        assert(!used[slot]);
        used[slot]=true;
        assert(PanelColors::balance(c.day,0)==c.day);
        assert(PanelColors::balance(c.night,0)==c.night);
    }
    assert(PanelColors::addressMode(1,false)==0x68);
    assert(!PanelColors::inverted(1,false));
    assert(NewYearPalette::sky.day==0xffff);
    assert(NewYearPalette::tree.night==0x04d1);
    assert(NewYearPalette::tree.day==0x03cb);
}
