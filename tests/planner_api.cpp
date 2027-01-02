#include "../src/net/planner_api.h"
#include "../src/ui/agenda_face.h"
#include <cassert>
namespace Notes {
Item records[capacity]{};
bool read(int i,Item &item){item=records[i];return true;}
bool write(int i,const Item &item){records[i]=item;return true;}
}
namespace Agenda {
Event entries[capacity]{};
bool load(){return true;}
bool save(int i,const Event &item){entries[i]=item;return true;}
}
int request(const char *json,bool event=false){
    JsonDocument doc;
    assert(!deserializeJson(doc,json));
    auto obj=doc.as<JsonObjectConst>();
    static unsigned version=0;
    int slot;
    return event?PlannerApi::mutate<Agenda::Event,12>(obj,++version,slot):
                 PlannerApi::mutate<Notes::Item,10>(obj,++version,slot);
}
int main(){
    assert(request(R"({"op":"create","text":"Кава"})")==201);
    assert(request(R"({"op":"update","slot":0,"version":"1","done":true})")==200);
    assert(Notes::records[0].done && !strcmp(Notes::records[0].text,"Кава"));
    assert(request(R"({"op":"delete","slot":0,"version":"1"})")==409);
    assert(request(R"({"op":"delete","slot":0,"version":"2"})")==200);
    assert(request(R"({"op":"create","date":"2027-02-29","title":"Test"})",true)==400);
    assert(request(R"({"op":"create","date":"2028-02-29","title":"Test","time":"18:01"})",true)==201);
    assert(request(R"({"op":"update","slot":0,"version":"6","showOnClock":false})",true)==200);
    assert(Agenda::entries[0].calendarOnly && !strcmp(Agenda::entries[0].time,"18:01"));
    assert(request(R"({"op":"delete","slot":0,"version":"7"})",true)==200);
    assert(request(R"({"op":"create","text":" "})")==400);
    for(int i=0;i<10;i++)assert(request(R"({"op":"create","text":"X"})")==201);
    assert(request(R"({"op":"create","text":"X"})")==507);
    using namespace AgendaFace;
    assert(target(299,20)==Settings && target(277,20)==Calendar && target(282,40)==Clock);
    assert(target(20,30)==NotesList && target(200,20)==Calendar && target(150,56)==Clock);
    assert(target(10,100)==Previous && target(300,100)==Next && target(150,99)==Event);
    assert(target(160,200)==Weather && cycle(0,-1,3)==2 && cycle(2,1,3)==0);
}
