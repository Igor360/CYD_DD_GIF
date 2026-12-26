#include "../src/net/gif_check.h"
#include <vector>
#include <cassert>
#include <fstream>
#include <iostream>
int main(int argc,char**argv) {
 for(int i=1;i<argc;i++){
    std::ifstream file(argv[i],std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(file),{}};
    auto n=data.size();
    assert(n>10);
    assert(n<=ClockFile::limit);
    assert(ClockFile::valid(data.data(),n));
    assert(!ClockFile::valid(data.data(),n-1));
    data[7]=255;
    assert(!ClockFile::valid(data.data(),n));
 }
 std::cout<<"Checked "<<argc-1<<" files\n";
}
