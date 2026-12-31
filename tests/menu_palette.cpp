// g++ -std=c++11 -Itests/display_mock tests/menu_palette.cpp -o /tmp/menu_palette
#include "../src/ui/display_output.cpp"
#include <cassert>
#include <initializer_list>
int menuMode=THEME_DARK;
int tone=0;
int PanelColors::activeTone(){return tone;}
int main(){
 beginDisplay(false);
 assert(menuPanelColor(Outline::base)==0x18e3);
 assert(menuPanelColor(Outline::card)==0x3186);
 assert(menuPanelColor(Outline::raised)==0x4a49);
 assert(menuPanelColor(Outline::line)==0x632c);
 assert(menuPanelColor(Outline::focus)==0xfb02);
 assert(menuPanelColor(SettingsUI::accent())==0xfb02);
 assert(menuPanelColor(Outline::text)==0xf7be);
 assert(menuPanelColor(Outline::text)!=menuPanelColor(Outline::card));
 for(int i=0;i<GraphicsStyle::Count;i++){
    menuMode=GraphicsStyle::mode(i);
    for(tone=0;tone<PanelColors::toneCount;tone++){
        clearCanvas(Outline::base);
        assert(graphiteMenu()==(menuMode==THEME_DARK));
        const auto *table=balanced(canvasColors);
        for(auto k:{Outline::base,Outline::text,Outline::raised,Outline::focus,Outline::card})
            assert(menuPanelColor(k)==table[panel.color16to8(k)]);
        clearCanvas(0);
        assert(!graphiteMenu());
        menuPanelColor(Outline::focus);
        assert(canvasColors==rgb);
    }
 }
}
