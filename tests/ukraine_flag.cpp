#include "../src/ui/ukraine_flag.h"
#include <cassert>
#include <initializer_list>
struct Canvas {
    bool negative;
    int width,half,bands;
    void fillRect(int x,int y,int w,int h,uint16_t color){
        assert(x==7 && y==9+bands*half && w==width && h==half);
        if(negative)color=uint16_t(~color);
        assert(color==(bands?0xffe0:0x001f));
        ++bands;
    }
};
int main(){
    for(bool negative:{false,true})for(int w:{10,16,32}){
        Canvas c{negative,w,w==10?4:w==16?6:10,0};
        UkraineFlag::draw(c,7,9,w,c.half,negative);
        assert(c.bands==2);
    }
}
