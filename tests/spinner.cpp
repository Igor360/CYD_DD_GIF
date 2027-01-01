#include "../src/ui/spinner.h"
#include <cassert>
struct Surface {
    int dots=0, counts[3]={};
    void fillCircle(int x,int y,int radius,int color){
        assert(x>=150 && x<=170 && y>=94 && y<=114 && radius==2);
        if(dots==0)first=color;
        ++dots;
        ++counts[color];
    }
    int first=-1;
};
int main(){
    for(unsigned f=0;f<24;f++){
        Surface s;
        Spinner::draw(s,160,104,f,0,1,2);
        assert(s.dots==12 && s.counts[0]==6 && s.counts[1]==3 && s.counts[2]==3);
        assert(s.first==(f%12<3?2:f%12<6?1:0));
    }
}
