#include "../src/net/notification.h"
#include <cassert>
using namespace Notify;
int main(){
 Queue q;
 const char *plain=R"({"message":"A","duration":10})";
 const char *request=R"({"message":"B","id":"1","callback_port":8080,"callback_path":"/ok"})";
 assert(q.push(plain,strlen(plain))==Result::Accepted);
 assert(q.advance(0,false));
 assert(q.push(request,strlen(request),"192.168.1.1","123456789abcdef0123456789abcdef0")==Result::Accepted);
 assert(q.advance(1000,false)&&q.size()==2);
 assert(!q.advance(2000,false,Action::Previous));
 assert(q.advance(3000,false,Action::Next)->callback.enabled());
 assert(q.position()==2 && q.size()==2);
 assert(!q.advance(4000,false,Action::Next));
 assert(q.advance(5000,false,Action::Previous)->durationMs==7000);
 assert(!q.advance(11999,false));
 assert(q.advance(12000,false)->durationMs==58000);
 assert(q.position()==1&&q.size()==1);
 assert(!q.advance(13000,true)&&!q.active());
 for(int i=0;i<4;i++)assert(q.push(plain,strlen(plain))==Result::Accepted);
 q.advance(1,false);q.advance(2,false,Action::Next);q.advance(3,true);
 assert(q.position()==2&&q.size()==3);
 assert(button(27,20,true,3)==Action::Previous);
 assert(button(270,20,false,3)==Action::Next);
 assert(button(60,206,false,2)==Action::Dismiss);
 assert(button(90,90,false,2)==Action::None);
 assert(button(90,90,false,1)==Action::Dismiss);
 assert(button(250,206,true,2)==Action::Confirm);
}
