#include <AnimatedGIF.h>
#include <vector>
#include <fstream>
#include <cassert>
#include <iostream>
int lines=0;
void line(GIFDRAW*d){++lines;assert(d->iWidth>0&&d->iHeight>0);}
int main(int argc,char**argv){
 for(int i=1;i<argc;i++){
  std::ifstream f(argv[i],std::ios::binary);
  std::vector<uint8_t> v{std::istreambuf_iterator<char>(f),{}};
  AnimatedGIF a{};a.begin();assert(a.open(v.data(),v.size(),line));
  int n=0,r,ms;
  do{lines=0;r=a.playFrame(false,&ms);assert(r>=0&&lines>0);n++;}while(r>0&&n<500);
  a.close();std::cout<<argv[i]<<" "<<n<<std::endl;
  assert(n>1&&n<500);
 }
}
