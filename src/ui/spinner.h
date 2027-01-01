#pragma once
#include <stdint.h>
namespace Spinner {
template<class Surface>
void draw(Surface &out,int x,int y,unsigned frame,uint16_t track,uint16_t trail,uint16_t head){
    static const int8_t dx[]={0,5,9,10,9,5,0,-5,-9,-10,-9,-5};
    static const int8_t dy[]={-10,-9,-5,0,5,9,10,9,5,0,-5,-9};
    for(unsigned i=0;i<12;i++){
        unsigned age=(frame+12-i)%12;
        out.fillCircle(x+dx[i],y+dy[i],2,age<3?head:age<6?trail:track);
    }
}
}
