// g++ -std=c++11 -Itests/display_mock tests/menu_palette.cpp -o /tmp/menu_palette
#include "../src/ui/display_output.cpp"
#include <cassert>
#include <initializer_list>
int menuMode=THEME_DARK;
int tone=0;
int PanelColors::activeTone(){return tone;}
int main(){
 beginDisplay(false);
 assert(menuPanelColor(Outline::base)==0x10e5);
 assert(menuPanelColor(Outline::focus)==SettingsUI::teal);
 assert(menuPanelColor(Outline::text)!=menuPanelColor(Outline::card));
 for(int i=0;i<GraphicsStyle::Count;i++){
    menuMode=GraphicsStyle::mode(i);
    for(tone=0;tone<PanelColors::toneCount;tone++){
        clearCanvas(Outline::base);
        const auto *table=balanced(canvasColors);
        for(auto k:{Outline::base,Outline::text,Outline::raised,Outline::focus,Outline::card})
            assert(menuPanelColor(k)==table[panel.color16to8(k)]);
        clearCanvas(0);
        menuPanelColor(Outline::focus);
        assert(canvasColors==rgb);
    }
 }
}
