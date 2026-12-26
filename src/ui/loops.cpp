#include "loops.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
namespace Loops {
namespace {
using C=uint8_t;
constexpr C night=1,ink=0,white=255,cyan=31,mint=62,pink=239,red=228,orange=240,gold=252,blue=47,navy=6,violet=107;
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
 void line(int x,int y,int u,int v,C c,int w=1){
  int n=abs(u-x)+abs(v-y)+1;
  for(int j=0;j<=n;j++)rect(x+(u-x)*j/n,y+(v-y)*j/n,w,w,c);
 }
 void star(int x,int y,int r,C c){rect(x-r,y,r*2+1,1,c);rect(x,y-r,1,r*2+1,c);}
 void stars(int f){
  for(int i=1;i<37;i++)star((i*73+i*i*13)%154,(i*i*7+13*i)%101,(i+f)%16==0?2:0,i%3?78:white);
 }
 void paint(int scene,int f){
  const float t=f*6.2831853f/32;
  int bob=roundf(4*sinf(t));
  rect(0,0,154,118,night);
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
  case 1:{ // Rocket
   for(int i=1;i<35;i++)rect((i*47)%154,(i*i+f*(i%3+1)*4)%128-8,1,3+i%6,78);
   int x=76+int(12*sinf(t)),y=17+int(3*cosf(2*t));
   for(int k=0;k<26;k++)rect(x-10+k/3,y+55+k,21-2*(k/3),1,orange);
   dot(x,y+83+int(4*sin(4*t)),4,orange);dot(x,y+69,7,gold);
   for(int k=0;k<22;k++)rect(x-13-k/2,y+34+k,27+k,1,red);
   rect(x-10,y+54,21,7,78);
   for(int k=0;k<54;k++){int a=k<21?2+k*3/5:14;rect(x-a,y+k,2*a+1,1,k<15?red:white);}
   dot(x,y+31,10,navy);dot(x,y+31,7,blue);dot(x-2,y+29,3,cyan);
   rect(x-2,y+44,5,16,red);break;}
  case 2:{ // Neon highway
   dot(77,36,27,pink);
   for(int y=10;y<59;y+=5)rect(44,y,66,1+(y-10)/16,night);
   for(int i=0;i<22;i++){
    int h=6+(i*i*13)%30;
    if(i>=7&&i<=14)h/=3;
    rect(7*i,63-h,7,h,navy);rect(7*i+2,66-h,2,2,cyan);
   }
   rect(0,63,154,55,ink);
   for(int x=-240;x<=240;x+=32)line(77+x/9,63,77+x,117,violet);
   for(int i=0;i<9;i++){float z=(i+f/32.f)/9;rect(0,63+int(55*z*z),154,1,violet);}
   for(int s=-1;s<=1;s+=2)line(77+s*12,63,77+s*58,117,cyan,2);
   int x=77+bob;
   rect(x-21,89,42,14,navy);rect(x-15,83,30,9,blue);rect(x-12,85,24,5,ink);
   rect(x-24,92,48,9,pink);rect(x-22,94,44,5,ink);
   for(int s=-1;s<=1;s+=2){rect(x+s*15-5,95,10,3,red);rect(x+s*17-4,101,8,5,ink);}
   rect(x-4,98,8,3,white);break;}
  case 3:{ // Campfire
   stars(f);dot(122,22,12,white);dot(117,18,11,night);
   for(int x=0;x<156;x+=13){int h=20+x*x%27;for(int k=0;k<h;k++)rect(x-k/4,96-h+k,1+k/2,1,navy);}
   rect(0,96,154,22,ink);
   for(int k=0;k<16;k++){int y=(f*3+k*37)%96;dot(76+int(17*sin(k*7+y*.09)),94-y,1,k%2?orange:gold);}
   for(int i=-2;i<=2;i++){int h=36+int(9*sin(3*t+i))-abs(i)*6;
    for(int k=0;k<h;k++){int a=(h-k)*10/h;rect(77+i*8-a+int(4*sin(k*.2+3*t+i)),87-k,2*a+1,1,red);}}
   dot(77,80,15,orange);dot(78,80+bob,10,gold);
   for(int i=0;i<2;i++){int y=85+i*12;line(51,y,98,182-y,132,8);dot(54,y+4,4,209);}
   break;}
  case 4:{ // Little ghost
   stars(f);int x=76+int(18*sin(t)),y=49+int(6*cos(2*t));
   rect(x-22,102,45,3,navy);dot(x,y,26,white);rect(x-26,y,53,24,white);
   for(int i=-2;i<=2;i++)dot(x+i*10,y+23+int(3*sin(i+3*t)),6,white);
   for(int s=-1;s<=1;s+=2){dot(x+s*27,y+10+s*bob,7,white);dot(x+s*10,y,4,ink);dot(x+s*16,y+7,3,pink);}
   dot(x,y+8,3,ink);star(30,28,5,gold);star(123,72,4,cyan);break;}
  case 5:{ // Coffee
   rect(0,89,154,29,37);rect(32,94,93,4,78);
   dot(107,67,15,white);dot(107,67,9,night);
   dot(76,67,27,white);rect(49,48,55,22,white);
   rect(53,49,47,4,132);
   dot(71,68,6,red);dot(81,68,6,red);
   for(int k=0;k<12;k++)rect(65+k,70+k,23-2*k,1,red);
   for(int j=-1;j<=1;j++)for(int k=0;k<30;k++)rect(76+j*14+int(4*sin(k*.24+t+j)),41-k,2,1,k<15?151:78);
   star(32,51,4+bob/2,gold);star(117,27,4-bob/2,gold);break;}
  case 6:{ // UFO
   stars(f);int x=77+int(23*sin(t)),y=35+int(5*cos(2*t));
   for(int k=0;k<71;k++)rect(x-10-k/3,y+8+k,21+2*(k/3),1,k%12==f%12?20:9);
   rect(0,108,154,10,navy);
   int a=86+int(11*cos(t));rect(x-7,a,14,10,white);rect(x-4,a+2,8,6,pink);
   dot(x,y-2,19,blue);dot(x,y-6,12,mint);
   for(int s=-1;s<=1;s+=2)dot(x+s*5,y-8,3,night);
   rect(x-34,y,69,11,violet);rect(x-27,y+11,55,5,78);
   for(int k=-3;k<=3;k++)dot(x+k*9,y+5,3,(k+4+f/4)%3?cyan:gold);
   break;}
  case 7:{ // Reef
   for(int i=0;i<12;i++)rect(0,i*10,154,10,i<4?7:i<8?6:night);
   for(int i=0;i<18;i++){int y=(i*37+128-f*4)%128;dot((i*41)%154,y,2,cyan);dot((i*41)%154,y,1,6);}
   for(int i=0;i<14;i++){int h=10+(i*23)%29;for(int k=0;k<h;k++)rect(i*12+int(4*sin(t+k*.16)),117-k,4,1,i%2?21:13);}
   int x=79+int(20*cos(t)),y=52+int(8*sin(2*t));
   for(int j=0;j<17;j++)rect(x-36+j,y-15+j/2+bob,1,31-j,orange);
   for(int j=-26;j<=26;j++){int h=int(17*sqrtf(1-j*j/676.f));rect(x+j,y-h,1,h*2+1,abs(j+11)<4||abs(j-5)<3?white:orange);}
   dot(x+16,y-3,5,white);dot(x+17,y-3,3,ink);dot(x-3,y+5,5,red);break;}
  case 8:{ // Vinyl
   rect(20,14,114,90,78);rect(23,17,108,84,37);
   int x=67,y=59;
   dot(x,y,39,ink);for(int r=36;r>16;r-=5){dot(x,y,r,navy);dot(x,y,r-1,ink);}
   for(int j=0;j<3;j++){float a=t+j*2.094f;line(x+18*cos(a),y+18*sin(a),x+34*cos(a),y+34*sin(a),78,2);}
   dot(x,y,15,pink);dot(x+9*cos(t),y+9*sin(t),3,gold);dot(x,y,3,white);
   dot(119,30,8,ink);line(118,30,111,65,white,3);line(111,65,94,77,white,3);rect(91,74,9,9,orange);
   for(int i=0;i<3;i++){int h=7+int(5*sin(t*4+i));rect(114+4*i,95-h,2,h,mint);}break;}
  case 9:{ // Spinning cube
   stars(f);int px[8],py[8];
   for(int i=0;i<8;i++){
    float x=i&1?25:-25,y=i&2?25:-25,z=i&4?25:-25;
    float a=x*cos(t)-z*sin(t),b=z*cos(t)+x*sin(t),q=155/(155+b*.85+y*.52);
    px[i]=77+a*q;py[i]=59+(y*.85-b*.52)*q;
   }
   for(int i=0;i<8;i++)for(int j=1;j<=4;j*=2)if(!(i&j))line(px[i],py[i],px[i+j],py[i+j],j==1?pink:j==2?cyan:violet,2);
   for(int i=0;i<8;i++)dot(px[i],py[i],2,white);break;}
  case 10:{ // Fireflies
   stars(f);dot(76,35,22,gold);dot(76,35,18,253);
   for(int x=0;x<154;x++){int h=79+int(9*sin(x*.07));rect(x,h,1,118-h,navy);int a=96+int(6*cos(x*.06));rect(x,a,1,118-a,ink);}
   for(int i=0;i<16;i++){
    int x=12+(i*29)%130+int(9*cos(t+i)),y=63+(i*19)%43+int(8*sin(2*t+i*3));
    if(sin(t+i)>.1){dot(x,y,4,12);dot(x,y,2,gold);dot(x,y,1,white);}else dot(x,y,1,24);
   }break;}
  }
 }
};
}
void render(uint8_t *tile,int stride,int scene,int frame){
 Art{tile,stride}.paint(scene,frame%32);
}
}
