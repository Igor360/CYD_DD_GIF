// g++ -std=c++11 -Itests/panel_mock -Itests/watch_mock tests/panel_colors.cpp -o /tmp/paneltest
#include "../src/ui/panel_colors.cpp"
TFT_eSPI panel;
TFT_eSprite tft;
int Preferences::value=0,Preferences::writes=0;
bool Preferences::available=true,invertColors=false;
void clearCanvas(uint16_t c){assert(c==TFT_BLACK);}
int main(){
    using namespace PanelColors;
    for(int r:{1,3})for(int p=0;p<4;p++){
        panel.rotation=r;
        invertColors=false;
        load(p);apply();
        int mode=(r==1?0x60:0xa0)|(p%2?8:0);
        assert(panel.mode==mode && panel.inverted==(p>=2));
        open();assert(!touch(155,210));assert(touch(40,210));
        assert(panel.mode==mode && panel.inverted==(p>=2));
        invertColors=true;apply();
        assert(panel.mode==mode && panel.inverted==(p>=2));
        open();assert(panel.inverted==(p>=2));
        assert(!touch(155,210));assert(touch(264,210));
        assert(Preferences::value==(p+1)%4);
    }
    for(int id=0;id<profileCount;id++){
        load(id);open();
        assert(activeTone()==id/4);
        assert(balance(0,id/4)==0);
        for(int i=0;i<9;i++)assert(!touch(160,80));
        assert(!touch(290,160));
        assert(activeTone()==(id/4+1)%toneCount);
        assert(!touch(25,160));
        assert(touch(265,210) && Preferences::value==id);
        open();assert(!touch(290,160));assert(touch(40,210));
        assert(activeTone()==id/4);
        for(int j=0;j<id/4;j++)assert(balance(65535,j)!=balance(65535,id/4));
    }
    assert(valid(36)==defaultProfile && valid(-1)==defaultProfile);
    Preferences::available=false;
    open();assert(!touch(265,205));
    assert(touch(40,205));
}
