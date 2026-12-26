#pragma once
#include <string.h>
namespace WifiUI {
struct Box {
    int x,y,w,h;
    bool hit(int a,int b) const { return a>=x && a<x+w && b>=y && b<y+h; }
};
inline Box network(int r) { return {6,39+r*33,248,29}; }
inline Box nav(int i) { return {260,39+i*66,54,62}; }
inline Box visibility() { return {248,36,66,32}; }
inline Box action(int i) { return {3+64*i,199,58,36}; }
inline Box space() { return {5,168,310,27}; }
inline const char *row(bool numbers,int r) {
    static const char *letters[]={"qwertyuiop","asdfghjkl","zxcvbnm"};
    static const char *symbols[]={"1234567890","!@#$%^&*(/",")-_+=.,?"};
    return numbers ? symbols[r] : letters[r];
}
inline Box key(bool numbers,int r,int i) {
    int n=strlen(row(numbers,r));
    return {(320-32*n)/2+2+32*i,74+31*r,28,27};
}
inline char keyAt(bool numbers,int x,int y) {
    if (space().hit(x,y)) return ' ';
    for(int r=0;r<3;r++)
        for(int i=0;row(numbers,r)[i];i++)
            if(key(numbers,r,i).hit(x,y)) return row(numbers,r)[i];
    return 0;
}
}
