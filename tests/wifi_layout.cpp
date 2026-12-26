#include "../src/ui/wifi_layout.h"
#include <cassert>
using namespace WifiUI;
void check(Box b) {
    assert(b.x>=0 && b.x+b.w<=320 && b.y>=0 && b.y+b.h<=240);
}
int main(){
    assert(keyAt(false,30,80)=='q' && keyAt(false,32,80)=='w');
    assert(keyAt(false,4,102)=='q' && keyAt(false,30,166)==' ');
    for(int mode=0;mode<2;mode++){
        for(int r=0;r<3;r++)for(int i=0;row(mode,r)[i];i++){
            Box b=key(mode,r,i);check(b);
            for(int y=b.y;y<b.y+b.h;y++)for(int x=b.x;x<b.x+b.w;x++)
                assert(keyAt(mode,x,y)==row(mode,r)[i]);
        }
        for(int y=0;y<240;y++)for(int x=0;x<320;x++){
            int hits=visibility().hit(x,y)+(keyAt(mode,x,y)!=0);
            for(int i=0;i<5;i++){check(action(i));hits+=action(i).hit(x,y);}
            assert(hits<=1);
            hits=0;
            for(int i=0;i<6;i++){check(network(i));hits+=network(i).hit(x,y);}
            for(int i=0;i<3;i++){check(nav(i));hits+=nav(i).hit(x,y);}
            assert(hits<=1);
        }
    }
}
