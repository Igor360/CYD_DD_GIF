#include "../src/net/notification.h"
#include <cassert>
#include <string>
int main(){
    Notify::Queue q;
    using R=Notify::Result;
    auto add=[&](std::string s){return q.push(s.c_str(),s.size());};
    assert(add("{}")==R::Invalid);
    assert(add(R"({"message":" "})")==R::Invalid);
    assert(add(R"({"message":"hi","duration":301})")==R::Invalid);
    assert(add(std::string(1025,'x'))==R::TooLarge);
    assert(add("{\"message\":\""+std::string(121,'x')+"\"}")==R::Invalid);
    assert(add(R"({"title":"Київ","message":"Привіт","duration":1})")==R::Accepted);
    for(int i=0;i<3;i++)assert(add(R"({"message":"ok"})")==R::Accepted);
    assert(add(R"({"message":"full"})")==R::Full);
    assert(!strcmp(q.advance(UINT32_MAX-99,false)->title,"Київ"));
    assert(!q.advance(899,false));
    assert(q.advance(900,false)->durationMs==10000);
    assert(q.advance(901,true)&&q.advance(902,true));
    assert(!q.advance(903,true)&&!q.pending()&&!q.active());
}
