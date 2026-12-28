#include "../src/net/notification.h"
#include <cassert>
#include <string>
int main(){
    using namespace Notify;
    Queue q;
    const char *token="0123456789abcdef0123456789abcdef";
    auto add=[&](std::string path){
        auto s=std::string(R"({"message":"Continue?","id":"task-8","callback_port":8080,"callback_path":")")+path+"\"}";
        return q.push(s.data(),s.size(),"192.168.1.3",token);
    };
    assert(add("//example.com")==Result::Invalid);
    assert(add("/../bad")==Result::Invalid);
    assert(add("http://elsewhere")==Result::Invalid);
    assert(add("/answer")==Result::Accepted);
    auto m=q.advance(100,false);
    assert(m&&m->durationMs==60000&&m->callback.port==8080);
    assert(!strcmp(m->callback.receipt,token)&&!strcmp(m->callback.id,"task-8"));
    assert(q.visible(60099)&&!q.visible(60100));
    assert(!q.advance(60100,false)&&!q.pending());
    assert(button(82,206)==Action::Decline&&button(238,206)==Action::Confirm);
    assert(button(159,202)==Action::None&&button(260,175)==Action::None);
}
