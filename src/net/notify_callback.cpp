#include "notification.h"
#include "../ui/display_output.h"
#include <WiFi.h>
#include <HTTPClient.h>
namespace Notify {
static void statusLine(const char *label,uint16_t color){
    tft.fillRect(0,179,320,61,0x0843);
    tft.setTextColor(color,0x0843);
    tft.drawString(label,160,208,4);
    presentDisplay();
}
void deliver(const Callback &cb,Action action){
    if((action!=Action::Confirm && action!=Action::Decline) || !cb.enabled())return;
    statusLine("Sending...",0x77df);
    bool sent=false;
    if(WiFi.status()==WL_CONNECTED){
        WiFiClient socket;
        HTTPClient http;
        http.setConnectTimeout(1800);
        http.setTimeout(2500);
        http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
        String url=String("http://")+cb.host+":"+String(cb.port)+cb.path;
        if(http.begin(socket,url)){
            char payload[180];
            snprintf(payload,sizeof payload,
                R"({"id":"%s","receipt":"%s","action":"%s"})",
                cb.id,cb.receipt,action==Action::Confirm?"confirm":"decline");
            http.addHeader("Content-Type","application/json");
            int code=http.POST(String(payload));
            sent=code>=200 && code<300;
            http.end();
        }
    }
    statusLine(sent?"Response sent":"Delivery unconfirmed",sent?0x5756:0xfbac);
    delay(900);
}
}
