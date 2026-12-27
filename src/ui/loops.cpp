#include "loops.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
namespace Loops {
namespace {
using C=uint8_t;
constexpr C night=1,ink=0,white=255,cyan=31,red=228,orange=240;
struct Art {
 uint8_t *buf;
 int pitch;
 void rect(int x,int y,int w,int h,C c){
  if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
  if(x+w>154)w=154-x;
  if(w<=0)return;
  for(int j=y;j<y+h && j<118;j++)memset(buf+j*pitch+x,c,w);
 }
 void dot(int x,int y,int r,C c){
  for(int j=-r;j<=r;j++){int a=int(sqrtf(r*r-j*j));rect(x-a,y+j,2*a+1,1,c);}
 }
 void paint(int scene,int f){
  const float t=f*6.2831853f/32;
  int bob=roundf(4*sinf(t));
  switch(scene){
  case 0:{ // Digital rain, 4 x 6 glyphs
   rect(0,0,154,118,ink);
   const unsigned glyph[]={0x699996,0x262227,0xE1248F,0xE1611E,0x99F111,0xF8E11E,0x68E996,0xF12444,0x696996,0x699716,0xF6F422,0x4F4644,0xF91126,0x222448,0x2F2A22,0xA5A5A5};
   for(int x=0;x<19;x++){
    int head=(x*x*37+x*19+f*(x%3+1)*6)%192;
    for(int j=0;j<12;j++){
     int y=(head+192-j*9)%192-7;
     if(y>=118)continue;
     unsigned g=glyph[(x*11+j*3+f/4)%16];
     C color=j==0?white:j<3?62:j<6?28:j<9?16:8;
     for(int k=0;k<24;k++)if(g&(1u<<k))rect(3+x*8+3-k%4,y+5-k/4,1,1,color);
    }
   }break;}
  case 1:{ // Reef
   for(int i=0;i<12;i++)rect(0,i*10,154,10,i<4?7:i<8?6:night);
   for(int i=0;i<18;i++){int y=(i*37+128-f*4)%128;dot((i*41)%154,y,2,cyan);dot((i*41)%154,y,1,6);}
   for(int i=0;i<14;i++){int h=10+(i*23)%29;for(int k=0;k<h;k++)rect(i*12+int(4*sin(t+k*.16)),117-k,4,1,i%2?21:13);}
   int x=79+int(20*cos(t)),y=52+int(8*sin(2*t));
   for(int j=0;j<17;j++)rect(x-36+j,y-15+j/2+bob,1,31-j,orange);
   for(int j=-26;j<=26;j++){int h=int(17*sqrtf(1-j*j/676.f));rect(x+j,y-h,1,h*2+1,abs(j+11)<4||abs(j-5)<3?white:orange);}
   dot(x+16,y-3,5,white);dot(x+17,y-3,3,ink);dot(x-3,y+5,5,red);break;}
  }
 }
};
}
void render(uint8_t *tile,int stride,int scene,int frame){
 Art{tile,stride}.paint(scene,frame%32);
}
}
