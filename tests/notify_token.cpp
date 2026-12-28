// g++ -std=c++11 -Itests/token_mock tests/notify_token.cpp -o /tmp/token && /tmp/token
#include "../src/net/notify_token.h"
#include <cassert>
int main(){
    Notify::Token first;
    first.load();
    assert(!first.enabled()&&!first.matches("",0));
    std::string old=first.generate();
    assert(old.size()==64);
    Notify::Token reboot;
    reboot.load();
    assert(reboot.matches(old.data(),64)&&!reboot.matches(old.data(),63));
    std::string fresh=reboot.generate();
    assert(!reboot.matches(old.data(),64)&&reboot.matches(fresh.data(),64));
    assert(reboot.revoke()&&!reboot.matches(fresh.data(),64));
    first.load();
    assert(!first.enabled());
}
