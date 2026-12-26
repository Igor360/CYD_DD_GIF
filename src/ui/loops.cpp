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
 void snow(int f){
  for(int i=0;i<44;i++){
   int x=(i*67+19+i*i*3)%154+int(4*sin(i+f*.19634954));
   int y=(i*i*13+i*29+f*(i%2?4:8))%128-5;
   star(x,y,i%7==0?2:0,i%3?white:151);
  }
  for(int x=0;x<154;x++){
   int y=96+int(4*sin(x*.061));
   rect(x,y,1,118-y,151);
   rect(x,104+int(3*cos(x*.07)),1,17,white);
  }
 }
 void pine(int x,int y,int h){
  for(int j=0;j<h;j++){
   int a=j*2/5-(j%(h/3))/8;
   rect(x-a,y+j,2*a+1,1,10);
  }
 }
 void holiday(int scene,int f,float t){
  if(scene<=3)snow(f);
  if(scene==1){ // Twinkle tree
   rect(73,83,9,21,132);
   for(int k=2;k>=0;k--){
    int base=15+k*18;
    for(int j=0;j<32+k*4;j++){
     int a=1+j*(19+k*9)/(32+k*4);
     rect(77-a,base+j,2*a+1,1,j<29+k*4?17:12);
    }
    int span=14+7*k;
    for(int x=-span;x<=span;x++)rect(77+x,base+24+k*4-6*x*x/(span*span),1,2,gold);
    for(int j=-2;j<=2;j++){
     int x=77+j*span/2,y=base+26+k*4-j*j*3/2;
     dot(x,y,3,(j+k)%2?red:cyan);
     if((j+2+3*k+f/4)%4==0)star(x,y,4,white);
    }
   }
   for(int j=-8;j<=8;j++){int a=8-abs(j);rect(77-a,14+j,2*a+1,1,gold);}
   star(77,14,8+int(2*sin(t*2)),white);
   for(int k=0;k<3;k++){
    int x=k==0?22:k==1?45:108,y=86+k%2*8;
    C c=k==0?red:k==1?violet:blue;
    rect(x,y,22,17,c);rect(x-2,y,26,4,c);rect(x+9,y,4,17,gold);
    for(int s=-1;s<=1;s+=2){dot(x+11+s*4,y-3,4,gold);dot(x+11+s*4,y-3,2,night);}
   }
  } else if(scene==2){ // Waving snowman
   pine(15,52,45);pine(137,60,39);
   int a=116+int(10*sin(t*2));
   line(88,76,a,44,132,3);line(a,44,a-2,34,132,2);line(a,44,a+8,38,132,2);
   line(53,78,26,63,132,3);line(29,65,29,57,132,2);
   dot(72,81,28,151);dot(69,79,26,white);
   for(int j=0;j<3;j++)dot(71,73+j*11,3,night);
   dot(72,43,21,151);dot(70,42,20,white);
   rect(47,24,49,6,ink);rect(55,7,33,20,ink);rect(55,18,33,6,red);
   for(int x=0;x<2;x++)dot(62+x*15,40,f==17?1:3,night);
   for(int i=0;i<15;i++)rect(70+i,44+i/4,1,7-i/2,orange);
   for(int j=-2;j<=2;j++)dot(69+j*4,55-j*j,1,ink);
   rect(51,59,42,8,red);
   for(int j=0;j<30;j++)rect(83+j,61+int(3*sin(t*2+j*.21)),1,8,j%10<3?gold:red);
  } else if(scene==3){ // Santa
   int y=57+int(3*cos(t));
   rect(42,y+32,70,20,red);
   dot(77,y+11,35,white);dot(77,y,29,249);
   for(int j=0;j<31;j++)rect(49+j,y-18-j,57-j/2,1,red);
   for(int j=0;j<19;j++)rect(95+j,y-46+j,14,15,red);
   dot(122,y-23+int(3*sin(t*2)),9,white);
   for(int j=0;j<7;j++)dot(47+j*10,y-19,7,white);
   for(int s=-1;s<=1;s+=2){
    int x=77+s*13;
    rect(x-6,y-10,12,4,white);
    if(s==1&&f>9&&f<15)rect(x-4,y,10,2,ink);else dot(x,y,4,ink);
    dot(77+s*20,y+9,5,237);
    dot(77+s*23,y+24,12,white);
   }
   dot(77,y+22,8,red);
   for(int s=-1;s<=1;s+=2){dot(77+s*9,y+13,10,white);dot(77+s*17,y+16,6,white);}
   dot(77,y+8,7,red);dot(75,y+6,2,white);
   star(24,51,5+int(2*sin(t)),gold);star(135,74,5,gold);
  } else if(scene==4){ // Midnight
   stars(f);dot(77,59,48,132);dot(77,59,46,gold);dot(77,59,43,navy);
   for(int j=0;j<12;j++){
    float a=j*.52359878f;
    dot(77+int(37*sin(a)),59-int(37*cos(a)),j%3?2:3,white);
   }
   float a=-1.57f+1.57f*(f<24?f/24.f:1.f);
   line(76,58,76,37,gold,4);
   line(76,58,76+int(31*sin(a)),58-int(31*cos(a)),cyan,3);
   dot(77,59,5,white);dot(77,59,3,red);
   if(f>=24)for(int j=0;j<20;j++){
    float b=j*.31415927f;
    int r=46+(f-24)*(j%3+2);
    star(77+int(r*sin(b)),59+int(r*cos(b)),2,j%2?pink:gold);
   }
  } else { // Fireworks above the skyline
   stars(f);
   for(int i=0;i<3;i++){
    int k=(f+i*11)%32,x=32+i*44,y=i==1?27:49;
    C c=i==0?pink:i==1?gold:cyan;
    if(k<9){int h=95-(95-y)*k/9;rect(x,h,2,11,c);star(x,h,2,white);continue;}
    float u=(k-9)/23.f;
    for(int j=0;j<22;j++){
     float a=j*6.2831853f/22;
     float r=(j%2?26:39)*u*(2-u);
     int dx=int(r*cos(a)),dy=int(r*sin(a)),g=int(24*u*u);
     if(k>26 && (j+k)%3)continue;
     line(x+dx*4/5,y+dy*4/5+g,x+dx,y+dy+g,c);
     star(x+dx,y+dy+g,k<16?1:0,white);
    }
   }
   for(int i=0;i<16;i++){
    int h=12+(i*17)%19;
    rect(i*10,118-h,10,h,ink);
    for(int y=122-h;y<115;y+=6)rect(i*10+3,y,3,2,(i+y)%4?78:gold);
   }
  }
 }
 void paint(int scene,int f){
  const float t=f*6.2831853f/32;
  int bob=roundf(4*sinf(t));
  rect(0,0,154,118,night);
  if(scene>=1 && scene<=5){holiday(scene,f,t);return;}
  if(scene>5)scene-=5;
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
