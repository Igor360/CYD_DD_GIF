#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include "touch_input.h"
extern XPT2046_Touchscreen ts;
namespace TouchInput {
namespace {
QueueHandle_t events=nullptr, latest=nullptr;
struct Raw { int16_t x,y,z; };
Filter filter;
Event readController(){
    TS_Point p=ts.getPoint();
    if(latest){
        Raw r{p.x,p.y,p.z};
        xQueueOverwrite(latest,&r);
    }
    return filter.sample(p.x,p.y,p.z>0,millis());
}
void sampler(void*){
    for(;;){
        Event e=readController();
        // Reserve space for press/release pairs during slow display updates.
        if(e.kind!=Idle && (e.kind!=Move || uxQueueSpacesAvailable(events)>8))
            xQueueSend(events,&e,0);
        vTaskDelay(pdMS_TO_TICKS(5)?pdMS_TO_TICKS(5):1);
    }
}
}
void begin(){
    // The panel uses HSPI. Only this task accesses the VSPI touch controller.
    events=xQueueCreate(24,sizeof(Event));
    latest=xQueueCreate(1,sizeof(Raw));
    if(events && latest && xTaskCreate(sampler,"cydTouch",3072,nullptr,2,nullptr)==pdPASS)return;
    if(events)vQueueDelete(events);
    if(latest)vQueueDelete(latest);
    events=latest=nullptr; // Low-memory fallback: sample in the UI loop.
}
TS_Point rawPoint(){
    if(!latest)return ts.getPoint();
    Raw r{};
    xQueuePeek(latest,&r,0);
    return TS_Point(r.x,r.y,r.z);
}
void flush(){
    if(events)xQueueReset(events);
}
Event poll(){
    if(!events)return readController();
    Event e{};
    while(xQueueReceive(events,&e,0)==pdTRUE){
        if(uint32_t(millis()-e.at)<=250 || e.kind==Release)return e;
    }
    return {};
}
}
