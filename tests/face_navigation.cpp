#include <initializer_list>
#include "../src/ui/face_navigation.h"
#include <cassert>
int main(){
    int face=0;
    for(int expected : {11,12,1,2,3,4,5,6,7,8,13,9,10,-1}){
        face=FaceNavigation::next(face,160,30);
        assert(face==expected);
    }
    face=0;
    for(int expected : {4,13,9,10,-1}){
        face=FaceNavigation::next(face,275,35);
        assert(face==expected);
    }
    for(int i=0;i<=13;++i)assert(FaceNavigation::next(i,160,180)==-1);
}
