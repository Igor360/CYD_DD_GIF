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
    const auto green = [](uint16_t c){ return (c >> 5) & 63; };
    for (auto c : NewYearPalette::colors) {
        if (c.key == NewYearPalette::tree.key || c.key == NewYearPalette::bough.key) {
            assert(green(c.day) > 4 * (c.day & 31));
            assert(green(c.night) > 4 * (c.night & 31));
        }
    }
    assert(green(NewYearPalette::bough.day) > green(NewYearPalette::tree.day));
    assert(green(NewYearPalette::bough.night) > green(NewYearPalette::tree.night));
}
