#include "spinner.h"
#include "graphics_style.h"
#include "outline.h"
#include "ui_palette.h"
#include "face_navigation.h"
#include "settings_layout.h"
#include "tap_guide.h"
#include "../hal/touch_input.h"
#include "../net/clock_web.h"
#include "touch_handler.h"
#include "wifi_layout.h"
#include "screens.h"
#include "theme.h"
#include "icons.h"

#include <WiFi.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <XPT2046_Touchscreen.h>

#include "../util/constants.h"
#include "../data/app_state.h"
#include "../data/city_data.h"
#include "../data/nameday.h"
#include "../net/ota.h"

// ---------------------------------------------------------------------------
// Externs - defined in main.cpp
// ---------------------------------------------------------------------------
#include "../ui/display_output.h"
extern bool     menuLight;
extern int      menuMode;
extern uint16_t blueLight;
extern uint16_t blueDark;
extern uint16_t yellowLight;
extern uint16_t yellowDark;

// Layout
extern int countryOffset;
extern int cityOffset;

// WiFi
extern const int MAX_NETWORKS;
extern String    wifiSSIDs[];
extern int       wifiCount;
extern int       wifiOffset;
extern String    ssid;
extern String    password;
extern String    selectedSSID;
extern String    passwordBuffer;
extern bool      keyboardNumbers;
extern bool      keyboardShift;
extern bool      showPassword;

// Location / region
extern String    selectedCountry;
extern String    selectedCity;
extern String    selectedTimezone;
extern String    posixTZ;
extern String    lookupCountry;
extern String    lookupCity;
extern String    lookupTimezone;
extern int       lookupGmtOffset;
extern int       lookupDstOffset;
extern float     lat;
extern float     lon;
extern String    cityName;
extern String    countryName;
extern bool      regionAutoMode;
extern bool      manualDstActive;
extern RecentCity recentCities[];
extern int       recentCount;
extern String    customCityInput;
extern String    customCountryInput;
extern String    weatherCity;

// Weather units
extern bool weatherUnitF;
extern bool weatherUnitMph;
extern bool weatherUnitInHg;

// OTA / firmware
extern const char *FIRMWARE_VERSION;
extern String      availableVersion;
extern String      downloadURL;
extern bool        updateAvailable;
extern int         otaInstallMode;
extern bool        isUpdating;
extern int         updateProgress;
extern String      updateStatus;
extern unsigned long lastVersionCheck;

// Graphics / autodim
extern int  brightness;
extern bool autoDimEnabled;
extern int  autoDimStart;
extern int  autoDimEnd;
extern int  autoDimLevel;

// Touch calibration

extern int touchXMin;
extern int touchXMax;
extern int touchYMin;
extern int touchYMax;
extern int touchXMinF;
extern int touchXMaxF;
extern int touchYMinF;
extern int touchYMaxF;
extern bool invertColors;
extern bool displayFlipped;

// State / prefs
extern ScreenState currentState;
extern Preferences prefs;

// Clock / digital clock state
extern bool isDigitalClock;
extern long gmtOffset_sec;
extern int  lastSec;

// Coordinate edit buffers
extern String coordLatBuffer;
extern String coordLonBuffer;
extern bool   coordEditingLon;

// Forward declarations for functions that remain in main.cpp
void   applyLocation();
bool   lookupCountryGeonames( String countryName );
bool   lookupCityGeonames( String cityName, String countryHint );
String obfuscatePassword( const String &plain );
String syncRegion();

// ---------------------------------------------------------------------------

// ================= LOADING SCREEN =================
// Network operations block the loop. Paint once before starting the work,
// without adding a delay, a background display task or a second screen buffer.
template<class Surface>
static void notice(Surface &surface,const String &message,int y,bool installed,bool direct){
    auto resolve=[direct](uint16_t key){return direct?menuPanelColor(key):key;};
    const uint16_t card=resolve(Outline::raised),mark=resolve(Outline::focus);
    surface.setFreeFont(nullptr);
    surface.setTextSize(1);
    surface.setTextDatum(MC_DATUM);
    const bool graphite=menuMode==THEME_DARK;
    surface.fillRoundRect(20,y-21,280,42,graphite?12:5,card);
    if(graphite)surface.drawRoundRect(20,y-21,280,42,12,resolve(Outline::line));
    if(installed){
        surface.drawLine(34,y,39,y+5,mark);
        surface.drawLine(39,y+5,49,y-6,mark);
    }else{
        Spinner::draw(surface,41,y,0,resolve(Outline::line),resolve(SettingsUI::muted),mark);
    }
    surface.setTextColor(resolve(Outline::text),card);
    surface.drawString(message,172,y,surface.textWidth(message,2)>228?1:2);
}

void drawLoadingScreen(const char *message){
    clearCanvas(Outline::base);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    Outline::box(48,78,224,84,12,Outline::card);
    Spinner::draw(tft,160,104,0,Outline::line,SettingsUI::muted,Outline::focus);
    tft.setTextColor(Outline::text,Outline::card);
    tft.drawString(message,160,139,tft.textWidth(message,2)>206?1:2);
    presentDisplay();
}

void showBusy(const char *message){
    notice(panel,message,120,false,true);
}

void drawSyncOverlay( const String &msg, bool okButton ) {
    // Overlay box — drawn on top of the Regional screen, no fillScreen
    const int bx = 50, by = 80, bw = 220, bh = 90;
    tft.fillRoundRect( bx, by, bw, bh, 5, SettingsUI::panelColor() );
    tft.fillCircle(bx+14,by+bh/2,3,okButton?0xfd46:SettingsUI::accent());
    tft.setTextDatum( MC_DATUM );
    if ( okButton ) {
        // Error state — message near top, OK button below
        tft.setTextColor( SettingsUI::ink() );
        tft.drawString( msg, 160, 112, 2 );
        tft.fillRoundRect( 110, 134, 100, 24, 4, Outline::raised );
        tft.setTextColor(SettingsUI::ink(),Outline::raised);
        tft.drawString( "OK", 160, 146, 2 );
    }
    else {
        // In-progress or success — centred single line
        tft.setTextColor( SettingsUI::ink() );
        tft.drawString( msg, 160, 126, 2 );
    }
    presentDisplay();
}

static void statusCard(String title,String detail,bool error=false){
    using namespace SettingsUI;
    clearCanvas(base());
    tft.setTextSize(1);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    Outline::box(10,60,300,120,14,panelColor());
    const uint16_t c=error?0xf984:accent();
    tft.fillRoundRect(138,75,44,4,2,c);
    while(tft.textWidth(detail,2)>274 && detail.length())detail.remove(detail.length()-1);
    Outline::heading(title,160,109,c,panelColor(),2);
    tft.setTextColor(ink(),panelColor());
    tft.drawString(detail,160,148,2);
    presentDisplay();
}

void showWifiConnectingScreen(String ssid){
    statusCard("Connecting",ssid);
}

void showWifiResultScreen(bool success){
    statusCard(success?"Wi-Fi connected":"Wi-Fi failed",
               success?"Connection successful":"Check network and password",!success);
    delay(UI_SPLASH_DELAY_MS);
}

void scanWifiNetworks() {
    drawLoadingScreen("Scanning Wi-Fi");
    WiFi.mode( WIFI_STA );
    if ( WiFi.status() != WL_CONNECTED ) {
        WiFi.disconnect( false );
    }

    int n = WiFi.scanNetworks(true);
    const unsigned long started=millis();
    unsigned frame=0;
    while(n==WIFI_SCAN_RUNNING){
        delay(15);
        n=WiFi.scanComplete();
        const unsigned long elapsed=millis()-started;
        if(elapsed>=20000UL)break;
        if(elapsed/80!=frame){
            frame=elapsed/80;
            Spinner::draw(panel,160,104,frame,menuPanelColor(Outline::line),
                          menuPanelColor(SettingsUI::muted),menuPanelColor(Outline::focus));
        }
    }
    wifiCount = 0;

    if ( n > 0 ) {
        for ( int i = 0; i < n && wifiCount < MAX_NETWORKS; i++ ) {
            String entry = WiFi.SSID( i );
            if ( entry.length() > 0 ) {
                wifiSSIDs[ wifiCount++ ] = entry;
            }
        }
    }
    log_d( "[WIFI] Scan complete. Found %d networks", wifiCount );
    WiFi.scanDelete();
}

// ---------------------------------------------------------------------------
// Touch calibration
// Draw a 2-point calibration procedure and save results to NVS.
// Reads raw ADC values from XPT2046 (bypassing the current mapping) and
// computes new TOUCH_X_MIN/MAX / TOUCH_Y_MIN/MAX via linear extrapolation.
// ---------------------------------------------------------------------------
static void drawCalTarget( int cx, int cy, uint16_t color ) {
    tft.drawFastHLine( cx - 12, cy,      24, color );
    tft.drawFastVLine( cx,      cy - 12, 24, color );
    tft.drawCircle( cx, cy, 5, color );
}

static TS_Point waitCalTouch() {
    // Drain any held touch first
    while ( TouchInput::rawPoint().z ) {
        delay( 10 );
    }
    // Wait for a new touch with sufficient pressure
    TS_Point p;
    do {
        while ( !TouchInput::rawPoint().z ) {
            delay( 10 );
        }
        delay( 40 );   // brief settle
        p = TouchInput::rawPoint();
    } while ( p.z < 200 );
    while ( TouchInput::rawPoint().z ) {
        delay( 10 );    // wait for release
    }
    return p;
}

void runTouchCalibration() {
    const uint16_t BG = Outline::base;
    const uint16_t FG = TFT_WHITE;
    const int T1X = 20,  T1Y = 20;    // target 1 screen position
    const int T2X = 300, T2Y = 220;   // target 2 screen position

    // --- Step 1 ---
    clearCanvas( BG );
    tft.setTextColor( FG, BG );
    tft.setTextDatum( MC_DATUM );
    tft.drawString( "Touch Calibration", 160, 80, 2 );
    tft.drawString( "Tap the cross", 160, 110, 2 );
    drawCalTarget( T1X, T1Y, Outline::focus );
    presentDisplay();
    delay( 300 );

    TS_Point p1 = waitCalTouch();
    log_d( "[CAL] Point 1 raw: x=%d y=%d", p1.x, p1.y );

    // --- Step 2 ---
    clearCanvas( BG );
    tft.setTextColor( FG, BG );
    tft.setTextDatum( MC_DATUM );
    tft.drawString( "Touch Calibration", 160, 80, 2 );
    tft.drawString( "Tap the cross", 160, 110, 2 );
    drawCalTarget( T2X, T2Y, Outline::focus );
    presentDisplay();
    delay( 300 );

    TS_Point p2 = waitCalTouch();
    log_d( "[CAL] Point 2 raw: x=%d y=%d", p2.x, p2.y );

    // --- Compute new mapping ---
    // Linear extrapolation so that:
    //   map(rawAtT1, xMin, xMax, 0, 320) == T1X
    //   map(rawAtT2, xMin, xMax, 0, 320) == T2X
    float scaleX = ( float )( p2.x - p1.x ) / ( float )( T2X - T1X );
    float scaleY = ( float )( p2.y - p1.y ) / ( float )( T2Y - T1Y );

    int newXMin = ( int )( p1.x - T1X * scaleX );
    int newXMax = ( int )( p1.x + ( 320 - T1X ) * scaleX );
    int newYMin = ( int )( p1.y - T1Y * scaleY );
    int newYMax = ( int )( p1.y + ( 240 - T1Y ) * scaleY );

    log_d( "[CAL] New mapping: X %d-%d  Y %d-%d", newXMin, newXMax, newYMin, newYMax );

    // --- Apply immediately ---
    touchXMin = newXMin;
    touchXMax = newXMax;
    touchYMin = newYMin;
    touchYMax = newYMax;

    // --- Persist to NVS in orientation-specific keyset ---
    prefs.begin( "sys", false );
    if ( displayFlipped ) {
        prefs.putInt( "calXMinF", newXMin );
        prefs.putInt( "calXMaxF", newXMax );
        prefs.putInt( "calYMinF", newYMin );
        prefs.putInt( "calYMaxF", newYMax );
    }
    else {
        prefs.putInt( "calXMin",  newXMin );
        prefs.putInt( "calXMax",  newXMax );
        prefs.putInt( "calYMin",  newYMin );
        prefs.putInt( "calYMax",  newYMax );
    }
    prefs.end();

    statusCard("Calibration saved","Returning to settings...");
    delay( 1500 );
}

void drawCoordInputScreen() {
    uint16_t bg = SettingsUI::base();
    uint16_t txt = SettingsUI::ink();
    clearCanvas( bg );

    tft.setTextDatum( MC_DATUM );
    tft.setTextColor( txt, bg );
    tft.drawString( "MANUAL COORDINATES", 160, 18, 2 );

    uint16_t latBorderCol = !coordEditingLon ? SettingsUI::accent() : TFT_DARKGREY;
    uint16_t lonBorderCol =  coordEditingLon ? SettingsUI::accent() : TFT_DARKGREY;
    tft.setTextDatum( ML_DATUM );
    tft.setTextColor( !coordEditingLon ? SettingsUI::accent() : txt, bg );
    tft.drawString( "Lat:", 5, 42, 2 );
    tft.drawRect( 40, 33, 120, 18, latBorderCol );
    tft.setTextColor( !coordEditingLon ? SettingsUI::accent() : txt, bg );
    tft.drawString( coordLatBuffer, 44, 43, 1 );

    tft.setTextColor( coordEditingLon ? SettingsUI::accent() : txt, bg );
    tft.drawString( "Lon:", 175, 42, 2 );
    tft.drawRect( 210, 33, 105, 18, lonBorderCol );
    tft.setTextColor( coordEditingLon ? SettingsUI::accent() : txt, bg );
    tft.drawString( coordLonBuffer, 214, 43, 1 );

    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextDatum( MC_DATUM );
    const char *rows[] = {"1234567890", "!@#$%^&*(/", ")-_+=.,?"};
    for ( int r = 0; r < 3; r++ ) {
        int len = strlen( rows[ r ] );
        for ( int i = 0; i < len; i++ ) {
            int btnX = i * 29 + 2;
            int btnY = 65 + r * 30;
            tft.drawRoundRect( btnX, btnY, 26, 26, 4, Outline::line );
            tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE );
            tft.drawString( String( rows[ r ][ i ] ), btnX + 13, btnY + 15 );
        }
    }

    tft.setFreeFont( NULL );
    tft.setTextDatum( MC_DATUM );
    int bw = 75;
    int by = 165;
    int bh = 35;

    tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE );
    tft.drawRoundRect( 5, by, bw - 5, bh, 4, Outline::line );
    tft.drawString( "DEL", 5 + ( bw - 5 ) / 2, by + 18 );

    tft.setTextColor( SettingsUI::accent() );
    tft.drawRoundRect( bw + 5, by, bw - 5, bh, 4, SettingsUI::ink() );
    tft.drawString( !coordEditingLon ? "LON >" : "< LAT", bw + 5 + ( bw - 5 ) / 2, by + 18 );

    tft.setTextColor(SettingsUI::ink());
    tft.drawRoundRect(2 * bw + 5, by, bw - 5, bh, 4, SettingsUI::ink());
    tft.drawString( "SAVE", 2 * bw + 5 + ( bw - 5 ) / 2, by + 18 );

    tft.setTextColor( SettingsUI::ink() );
    tft.drawRoundRect( 3 * bw + 5, by, bw - 5, bh, 4, SettingsUI::ink() );
    tft.drawString( "BACK", 3 * bw + 5 + ( bw - 5 ) / 2, by + 18 );

    tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE );
}

static void lookupCard(bool city){
    using namespace SettingsUI;
    clearCanvas(base());
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink(),base());
    tft.drawString(city?"City found":"Country found",160,29,4);
    Outline::box(10,56,300,130,14,panelColor());
    tft.setTextColor(accent(),panelColor());
    tft.drawString("Confirmed",160,80,2);
    String name=city?lookupCity:lookupCountry;
    while(name.length() && tft.textWidth(name,2)>274)name.remove(name.length()-1);
    tft.setTextColor(ink(),panelColor());
    tft.drawString(name,160,116,tft.textWidth(name,4)>274?2:4);
    if(city)tft.drawString(lookupTimezone,160,156,2);
    Outline::box(40,205,105,30,9,panelColor());
    tft.setTextColor(ink(),panelColor());
    tft.drawString(city?"Save":"Next",92,220,2);
    Outline::box(155,205,105,30,9,panelColor());
    tft.setTextColor(ink(),panelColor());
    tft.drawString("Back",207,220,2);
}
void drawCountryLookupConfirm(){lookupCard(false);}
void drawCityLookupConfirm(){lookupCard(true);}

void drawCustomCountryInput() {
    clearCanvas( SettingsUI::base() );
    tft.setTextColor( SettingsUI::ink() );
    tft.setTextDatum( MC_DATUM );
    tft.setFreeFont( &FreeSansBold12pt7b );
    tft.drawString( "Enter Country Name", 160, 20 );

    tft.drawRoundRect( 10, 40, 300, 30, 4, Outline::line );
    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextDatum( ML_DATUM );
    tft.drawString( customCountryInput, 20, 55 );

    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextDatum( MC_DATUM );

    const char *rows[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    if ( keyboardNumbers ) {
        rows[ 0 ] = "1234567890";
        rows[ 1 ] = "!@#$%^&*(/";
        rows[ 2 ] = ")-_+=.,?";
    }

    for ( int r = 0; r < 3; r++ ) {
        int len = strlen( rows[ r ] );
        for ( int i = 0; i < len; i++ ) {
            int btnX = i * 29 + 2;
            int btnY = 80 + r * 30;
            tft.drawRoundRect( btnX, btnY, 26, 26, 4, Outline::line );
            char ch = rows[ r ][ i ];
            if ( keyboardShift && !keyboardNumbers ) {
                ch = toupper( ch );
            }
            tft.drawString( String( ch ), btnX + 13, btnY + 15 );
        }
    }

    tft.drawRoundRect( 2, 170, 316, 25, 4, Outline::line );
    tft.setTextDatum( MC_DATUM );
    tft.drawString( "Space", 160, 183 );

    int bw = 64;
    int by = 198;
    int bh = 35;
    tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE );

    tft.drawRoundRect( 0 * bw + 2, by, bw - 4, bh, 4, Outline::line );
    tft.drawString( "Shift", 0 * bw + bw / 2, by + 18 );

    tft.drawRoundRect( 1 * bw + 2, by, bw - 4, bh, 4, Outline::line );
    tft.drawString( "123", 1 * bw + bw / 2, by + 18 );

    tft.drawRoundRect( 2 * bw + 2, by, bw - 4, bh, 4, Outline::line );
    tft.drawString( "Del", 2 * bw + bw / 2, by + 18 );

    tft.setTextColor(SettingsUI::ink());
    tft.drawRoundRect(3 * bw + 2, by, bw - 4, bh, 4, SettingsUI::ink());
    tft.drawString( "SRCH", 3 * bw + bw / 2, by + 18 );

    tft.setTextColor( SettingsUI::ink() );
    tft.drawRoundRect( 4 * bw + 2, by, bw - 4, bh, 4, SettingsUI::ink() );
    tft.drawString( "BACK", 4 * bw + bw / 2, by + 18 );

    tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE );
}

// ---------------------------------------------------------------------------

namespace SettingsUI {
using namespace SettingsLayout;
static void text(String s,int x,int y,uint16_t fg,uint16_t bg,int font=2,int limit=0){
    if(limit && tft.textWidth(s,font)>limit){
        while(s.length() && tft.textWidth(s+"...",font)>limit)s.remove(s.length()-1);
        s+="...";
    }
    tft.setTextColor(fg,bg);
    tft.drawString(s,x,y,font);
}
static void button(Box b,String title,bool selected=false){
    uint16_t bg=selected?(light()?0xdefb:accent()):panelColor();
    Outline::box(b.x,b.y,b.w,b.h,8,bg,selected);
    text(title,b.x+b.w/2,b.y+b.h/2,selected&&!light()?onAccent():ink(),bg,2,b.w-6);
}
static void header(const char *title){
    clearCanvas(base());
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    button(back,"< Back");
    Outline::heading(title,160,22,ink(),base(),2);
    tft.drawFastHLine(6,40,308,Outline::line);
}
static void row(int y,const char *name,String value){
    Outline::box(6,y,308,40,8,panelColor());
    Outline::heading(name,57,y+20,ink(),panelColor());
    text(value,206,y+20,accent(),panelColor(),2,202);
}
static void symbol(int id,int x,int y,uint16_t c){
    if(id==0){
        for(int r=6;r<=14;r+=4)for(int a=-r*3/4;a<=r*3/4;a++)
            tft.drawFastVLine(x+a,y+7-int(sqrtf(r*r-a*a)),2,c);
        tft.fillCircle(x,y+7,2,c);
    }else if(id==1){
        tft.fillCircle(x+4,y-5,6,c);
        tft.fillCircle(x-3,y+2,7,ink());
        tft.fillRoundRect(x-12,y+1,24,8,4,ink());
    }else if(id==2){
        tft.drawCircle(x,y,11,c);
        tft.drawFastHLine(x-10,y,21,c);
        tft.drawRoundRect(x-5,y-10,11,21,5,c);
    }else if(id==3){
        tft.drawRoundRect(x-12,y-9,25,16,3,c);
        tft.drawFastVLine(x,y+7,4,c);
        tft.drawFastHLine(x-6,y+10,13,c);
    }else if(id==4){
        tft.drawRoundRect(x-8,y-8,17,17,3,c);
        tft.fillRect(x-3,y-3,7,7,c);
        for(int j=-5;j<=5;j+=5){
            tft.drawFastVLine(x+j,y-12,4,c);tft.drawFastVLine(x+j,y+9,4,c);
            tft.drawFastHLine(x-12,y+j,4,c);tft.drawFastHLine(x+9,y+j,4,c);
        }
    }else{
        tft.drawCircle(x,y,9,c);tft.drawFastHLine(x-13,y,27,c);tft.drawFastVLine(x,y-13,27,c);
    }
}
}
int SettingsLayout::menuPage=0;
void drawSettingsScreen(){
    using namespace SettingsUI;
    header("");
    Outline::heading("Settings",160,13,ink(),base(),2);
    button(previousPage,"<");
    button(nextPage,">");
    text(String(menuPage+1)+" / "+String(menuPages),160,29,accent(),base(),1);
    button(help,"Guide");
    const char *names[]={"Watch Faces","World Time","Alarm","Timer","Stopwatch",
                         "Wi-Fi","Weather","Forecast","Calendar","Regional","Graphics","Firmware","Calibrate","Notes"};
    const char *hint[]={"Choose your clock","Saved cities","Daily alarms","Countdown and presets",
        "Time and splits","Network setup","Location and units","Hourly and daily","Dates and events",
        "City and time zone","Colors and brightness","Version and updates","Touch alignment","To-dos and saved notes"};
    for(int row=0;row<menuRows;row++){
        int i=items[menuPage][row];
        if(i<0)break;
        auto b=menuRow(row);
        int x=27,y=b.y+b.h/2;
        const uint16_t surface=panelColor();
        const uint16_t secondary=light()?0x528a:SettingsUI::muted;
        const uint16_t glyph=graphiteMenu()?ink():accent();
        Outline::box(b.x,b.y,b.w,b.h,10,surface);
        if(i==0){
            tft.drawRoundRect(x-8,y-8,17,17,4,glyph);
            tft.drawFastVLine(x,y-4,5,glyph);
            tft.drawFastHLine(x,y,5,glyph);
            tft.fillRect(x-4,y-11,9,2,glyph);
            tft.fillRect(x-4,y+10,9,2,glyph);
        }else if(i==1)symbol(2,x,y,glyph);
        else if(i<5)TimeTools::icon(i-2,x,y,glyph);
        else if(i==7){
            tft.fillCircle(x-3,y-4,6,ink());
            tft.fillCircle(x+4,y-2,5,ink());
            tft.fillRoundRect(x-12,y-3,24,7,3,ink());
            for(int dx=-6;dx<=6;dx+=6){
                tft.drawLine(x+dx+1,y+6,x+dx-1,y+10,glyph);
                tft.drawLine(x+dx+2,y+6,x+dx,y+10,glyph);
            }
        }else if(i==8){
            tft.drawRoundRect(x-11,y-9,23,20,4,glyph);
            tft.drawFastHLine(x-10,y-4,21,glyph);
            for(int dx=-6;dx<=6;dx+=12)tft.fillRect(x+dx-1,y-11,3,5,glyph);
            for(int j=0;j<6;j++)tft.fillRect(x-7+j%3*6,y-1+j/3*5,3,3,j==4?glyph:ink());
        }else if(i==notesId){
            tft.drawRoundRect(x-10,y-11,21,23,4,glyph);
            for(int dy=-5;dy<=5;dy+=5){
                tft.fillRect(x-6,y+dy,2,2,glyph);
                tft.drawFastHLine(x-1,y+dy,8,glyph);
            }
        }else if(i==9){
            tft.drawCircle(x,y-3,7,glyph);tft.fillCircle(x,y-3,2,glyph);
            tft.drawLine(x-6,y+1,x,y+10,glyph);tft.drawLine(x+6,y+1,x,y+10,glyph);
        }else symbol(i<7?i-5:i-7,x,y,glyph);
        tft.setTextDatum(ML_DATUM);
        Outline::heading(names[i],56,y-9,ink(),surface,2);
        text(hint[i],56,y+10,secondary,surface,2);
        tft.setTextDatum(MC_DATUM);
        tft.drawLine(288,y-5,293,y,secondary);
        tft.drawLine(293,y,288,y+5,secondary);
    }
}
// Paint above both GIF regions. The next full sprite transfer restores the clock.
void showFaceInstalled(const char *name){
    panel.fillRect(0,0,320,faceNoticeHeight,menuPanelColor(Outline::base));
    notice(panel,String(name)+" installed",faceNoticeHeight/2,true,true);
}

void drawWatchFaces(int page,int selected,bool failed){
    using namespace SettingsUI;
    namespace F=FaceNavigation;
    header(failed?"Save failed":"Watch Faces");
    button(help,String(page+1)+"/"+String(F::pages)+"  >");
    for(int i=0;i<F::perPage;i++){
        int n=page*F::perPage+i;
        if(n>=F::count)break;
        const auto &face=F::faces[n];
        button(faceTile(i),face.name,selected==face.id);
    }
}
void drawWeatherScreen(){
    using namespace SettingsUI;
    header("Weather");
    symbol(1,272,21,accent());
    text(cityName.length()?cityName:String("Set city in Regional"),160,52,accent(),base(),2,300);
    const char *labels[]={"Temperature","Wind","Pressure"};
    const char *units[]={"C","F","km/h","mph","hPa","inHg"};
    bool selected[]={weatherUnitF,weatherUnitMph,weatherUnitInHg};
    for(int i=0;i<3;i++){
        text(labels[i],56+104*i,76,ink(),base());
        for(int j=0;j<2;j++)button(unit(i*2+j),units[i*2+j],selected[i]==j);
    }
    Outline::box(6,128,214,33,8,panelColor());
    text(String(lat,4)+", "+String(lon,4),113,144,ink(),panelColor(),2,202);
    button(coords,"Edit");
    Outline::box(6,167,308,68,10,panelColor());
    if(WiFi.status()==WL_CONNECTED){
        text(String("http://")+WiFi.localIP().toString(),160,181,ink(),panelColor());
        text(String("Web code   ")+clockWebCode(),160,202,accent(),panelColor());
    }else text("Web controls offline",160,192,ink(),panelColor());
    text("Weather refresh every 30 min",160,223,ink(),panelColor(),2);
}
void drawRegionalDstButton(){
    SettingsUI::button(SettingsLayout::dst,manualDstActive?"DST on":"DST off",manualDstActive);
}
void drawRegionalScreen(){
    using namespace SettingsUI;
    header("Regional");
    button(mode(0),"Automatic",regionAutoMode);
    button(mode(1),"Manual",!regionAutoMode);
    row(93,"City",cityName.length()?cityName:String("Not set"));
    char tz[22];
    long offset=labs(gmtOffset_sec);
    snprintf(tz,sizeof tz,"UTC%c%02ld:%02ld",gmtOffset_sec<0?'-':'+',offset/3600,offset/60%60);
    if(regionAutoMode)row(145,"Time zone",tz);
    else{
        text(tz,55,165,ink(),base());
        button(zone(0),"+");button(zone(1),"-");drawRegionalDstButton();
    }
    button(action,regionAutoMode?"Sync location":"Choose location");
}
void clearSyncOverlay(){drawRegionalScreen();}
static void locationList(bool cities){
    using namespace SettingsUI;
    const CityPage page=cityPage(selectedCountry);
    int total=cities?page.count:COUNTRIES_COUNT;
    if(cities && (cityOffset<0 || cityOffset>=total))cityOffset=0;
    int first=cities?cityOffset:countryOffset;
    clearCanvas(base());tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    String title=cities?(page.regions?"Region":"City"):"Country";
    if(cities)title+=String("  /  ")+(selectedCountry=="Ukraine"&&!page.regions?String(uaRegions[uaRegion].name):selectedCountry);
    text(title,129,26,ink(),base(),2,240);
    text(String(first+1)+"/"+String(total),286,24,accent(),base());
    for(int i=0;i<5&&first+i<total;i++){
        String s=cities?page.label(first+i):String(countries[first+i].name);
        button({6,57+30*i,246,27},s);
    }
    button({6,207,246,29},"Custom lookup");
    if(first)button({260,46,55,49},"Up");
    button({260,111,55,49},"Back");
    if(first+5<total)button({260,181,55,49},"Down");
}
void drawCountrySelection(){locationList(false);}
void drawCitySelection(){locationList(true);}
void drawLocationConfirm(){
    using namespace SettingsUI;
    header("Location");
    row(50,"City",selectedCity);
    row(97,"Country",selectedCountry);
    row(144,"Time zone",selectedTimezone);
    button(action,"Save location");
}

void drawCustomCityInput() {
    clearCanvas( SettingsUI::base() );
    tft.setTextColor( SettingsUI::ink() );
    tft.setTextDatum( MC_DATUM );
    tft.setFreeFont( &FreeSansBold12pt7b );
    tft.drawString( "Enter City Name", 160, 20 );

    // Input field - same design as WiFi keyboard
    tft.drawRoundRect( 10, 40, 300, 30, 4, Outline::line );
    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextDatum( ML_DATUM );
    tft.drawString( customCityInput, 20, 55 );

    // Keyboard - same design as WiFi
    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextDatum( MC_DATUM );

    const char *rows[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    if ( keyboardNumbers ) {
        rows[ 0 ] = "1234567890";
        rows[ 1 ] = "!@#$%^&*(/";
        rows[ 2 ] = ")-_+=.,?";
    }

    for ( int r = 0; r < 3; r++ ) {
        int len = strlen( rows[ r ] );
        for ( int i = 0; i < len; i++ ) {
            int btnX = i * 29 + 2;
            int btnY = 80 + r * 30;
            // Smaller squares, theme-appropriate colours (matching WiFi keyboard)
            tft.drawRoundRect( btnX, btnY, 26, 26, 4, Outline::line );
            char ch = rows[ r ][ i ];
            if ( keyboardShift && !keyboardNumbers ) {
                ch = toupper( ch );
            }
            tft.drawString( String( ch ), btnX + 13, btnY + 15 );
        }
    }

    // Space bar
    tft.drawRoundRect( 2, 170, 316, 25, 4, Outline::line );
    tft.setTextDatum( MC_DATUM );
    tft.drawString( "Space", 160, 183 );

    // Function buttons
    int bw = 64;
    int by = 198;
    int bh = 35;
    tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE );

    // 1. Shift/CAP
    tft.drawRoundRect( 0 * bw + 2, by, bw - 4, bh, 4, Outline::line );
    tft.drawString( "Shift", 0 * bw + bw / 2, by + 18 );

    // 2. 123
    tft.drawRoundRect( 1 * bw + 2, by, bw - 4, bh, 4, Outline::line );
    tft.drawString( "123", 1 * bw + bw / 2, by + 18 );

    // 3. Del
    tft.drawRoundRect( 2 * bw + 2, by, bw - 4, bh, 4, Outline::line );
    tft.drawString( "Del", 2 * bw + bw / 2, by + 18 );

    // 4. City lookup
    tft.setTextColor(SettingsUI::ink());
    tft.drawRoundRect(3 * bw + 2, by, bw - 4, bh, 4, SettingsUI::ink());
    tft.drawString( "SRCH", 3 * bw + bw / 2, by + 18 );

    // 5. BACK (Red/orange - city-specific)
    tft.setTextColor( SettingsUI::ink() );
    tft.drawRoundRect( 4 * bw + 2, by, bw - 4, bh, 4, SettingsUI::ink() );
    tft.drawString( "BACK", 4 * bw + bw / 2, by + 18 );

    tft.setTextColor( menuLight ? TFT_BLACK : TFT_WHITE ); // Reset colour
}

extern const char *VERSION_CHECK_URL;
void drawFirmwareScreen(){
    using namespace SettingsUI;
    header("Firmware");
    row(47,"Installed",FIRMWARE_VERSION);
    row(91,"Available",updateAvailable?availableVersion:String(*VERSION_CHECK_URL?"No update":"OTA disabled"));
    text("Install mode",160,138,ink(),base());
    button(installMode(0),"Automatic",otaInstallMode==0);
    button(installMode(1),"Manual",otaInstallMode==1);
    button(action,updateAvailable?"Install update":*VERSION_CHECK_URL?"Check now":"OTA disabled");
}
void drawMenuColors(){
    using namespace SettingsUI;
    header("Colors");
    button(help,"Panel");
    const int selected=GraphicsStyle::choice(menuMode,invertColors);
    const uint16_t sample[]={SettingsUI::teal,0xffff,0xfe60,0x867f,0x459f,0x46f5,0xb49f,0xfa92,0xfb49,0xb7e6,0x07df,0xde5f,0xfa08,0x1f26,0x441f,0xffff};
    static_assert(sizeof(sample)/sizeof(sample[0])==GraphicsStyle::Count,"Missing color preview");
    for(int i=0;i<GraphicsStyle::Count;i++){
        auto b=swatch(i);
        button(b,GraphicsStyle::names[i],i==selected);
        if(i==selected)tft.drawRoundRect(b.x,b.y,b.w,b.h,8,ink());
        else tft.fillRoundRect(b.x+24,b.y+35,26,4,2,sample[i]);
    }
}
void drawGraphicsScreen(){
    using namespace SettingsUI;
    header("Graphics");
    button(help,"Colors");

    const int selected=GraphicsStyle::choice(menuMode,invertColors);
    for(int i=0;i<GraphicsStyle::quickCount;i++){
        auto b=theme(i);
        button(b,GraphicsStyle::names[i],i==selected);
        if(i==selected)tft.fillRoundRect(b.x+24,b.y+b.h-4,26,3,1,SettingsUI::darkLabel()?TFT_BLACK:ink());
    }
    text("Brightness",49,118,ink(),base());
    int width=brightness*160/255;
    tft.fillRoundRect(100,115,160,6,3,panelColor());
    if(width)tft.fillRect(100,116,width,4,accent());
    tft.fillCircle(100+width,118,7,accent());
    text(String(brightness*100/255)+"%",291,118,ink(),base());
    button(toggle(0),isDigitalClock?"Digital":"Analog");
    button(toggle(1),displayFlipped?"Flipped":"Normal");
    button(toggle(2),autoDimEnabled?"Dim on":"Dim off",autoDimEnabled);
    if(autoDimEnabled){
        String labels[]={String("Start  ")+String(autoDimStart)+"h",String("End  ")+String(autoDimEnd)+"h",String("Level  ")+String(autoDimLevel)+"%"};
        for(int i=0;i<3;i++){
            text(labels[i],56+104*i,174,accent(),base());
            button(adjust(i,1),"-");
            button(adjust(i,0),"+");
        }
    }else text("Tap Dim off to set a night schedule",160,195,ink(),base());
}

namespace WifiUI {
static uint16_t surface() { return SettingsUI::light() ? 0xFFFF : Outline::raised; }
static uint16_t ink() { return SettingsUI::light() ? TFT_BLACK : TFT_WHITE; }
static uint16_t primary(){return SettingsUI::accent();}
static void tile(Box b,const String &label,bool active=false) {
    uint16_t bg=active?primary():surface();
    Outline::box(b.x,b.y,b.w,b.h,5,bg,active);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(active?(SettingsUI::darkLabel()?TFT_BLACK:TFT_WHITE):ink(),bg);
    tft.drawString(label,b.x+b.w/2,b.y+b.h/2,2);
}
static String shorten(String s,int width) {
    if(tft.textWidth(s,2)<=width) return s;
    while(s.length() && tft.textWidth(s+"...",2)>width) s.remove(s.length()-1);
    return s+"...";
}
static void header(const String &title,const String &detail) {
    clearCanvas(SettingsUI::base());
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(SettingsUI::ink(),SettingsUI::base());
    Outline::heading(title,9,17,SettingsUI::ink(),SettingsUI::base());
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(SettingsUI::light() ? TFT_DARKGREY : TFT_WHITE,SettingsUI::base());
    tft.drawString(shorten(detail,165),311,17,2);
}
}

void drawInitialSetup() {
    using namespace WifiUI;
    header("Wi-Fi networks",String(wifiCount)+" found");
    for(int r=0;r<6;r++) {
        int i=wifiOffset+r;
        if(r!=5 && i>=wifiCount) continue;
        Box b=network(r);
        bool other=r==5;
        uint16_t bg=surface();
        Outline::box(b.x,b.y,b.w,b.h,5,bg);
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(ink(),bg);
        tft.drawString(other?String("+  Other network"):shorten(wifiSSIDs[i],208),16,b.y+14,2);
        if(!other) tft.drawString(">",235,b.y+14,2);
    }
    if(!wifiCount) {
        tft.setTextColor(SettingsUI::ink(),SettingsUI::base());
        tft.drawString("No networks found",16,55,2);
    }
    if(ssid.length()) tile(nav(0),"Back");
    if(wifiOffset>0) tile(nav(1),"Up");
    if(wifiOffset+5<wifiCount) tile(nav(2),"Down");
    tft.setTextDatum(MC_DATUM);
}

void updateKeyboardText() {
    using namespace WifiUI;
    bool pass=currentState==KEYBOARD;
    int width=pass?236:308;
    tft.setFreeFont(nullptr);
    Outline::box(6,36,width,32,6,surface());
    String text;
    if(pass && !showPassword) {
        for(unsigned i=0;i<passwordBuffer.length();i++) text+='*';
    } else text=passwordBuffer;
    while(text.length() && tft.textWidth(text,2)>width-26) text.remove(0,1);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ink(),surface());
    tft.drawString(text,15,52,2);
    tft.fillRect(17+tft.textWidth(text,2),44,2,16,ink());
    if(pass) tile(visibility(),showPassword?"Hide":"Show",showPassword);
    tft.setTextDatum(MC_DATUM);
}

void drawKeyboardScreen() {
    using namespace WifiUI;
    bool pass=currentState==KEYBOARD;
    header(pass?"Wi-Fi password":"Network name",pass?selectedSSID:String("SSID"));
    updateKeyboardText();
    for(int r=0;r<3;r++) {
        const char *chars=row(keyboardNumbers,r);
        for(int i=0;chars[i];i++) {
            char c=chars[i];
            if(keyboardShift && !keyboardNumbers) c=toupper(c);
            tile(key(keyboardNumbers,r,i),String(c));
        }
    }
    tile(space(),"Space");
    tile(action(0),"Shift",keyboardShift && !keyboardNumbers);
    tile(action(1),keyboardNumbers?"ABC":"123");
    tile(action(2),"Del");
    tile(action(3),"Back");
    tile(action(4),pass?"Join":"Next");
    tft.setTextColor(SettingsUI::ink());
}

void handleKeyboardTouch( int x, int y ) {
    if (currentState==KEYBOARD || currentState==SSID_INPUT) {
        handleTouch(x,y);
        return;
    }
    log_d( "[KEYBOARD] Touch detected at X=%d, Y=%d", x, y );
    // ========== DETECT LETTERS AND DIGITS IN KEYBOARD ROWS ==========
    for ( int r = 0; r < 3; r++ ) {
        const char *row;
        if ( keyboardNumbers ) {
            if ( r == 0 ) {
                row = "1234567890";
            }
            else if ( r == 1 ) {
                row = "!@#$%^&*(/";
            }
            else {
                row = ")-_+=.,?";
            }
        }
        else {
            if ( r == 0 ) {
                row = "qwertyuiop";
            }
            else if ( r == 1 ) {
                row = "asdfghjkl";
            }
            else {
                row = "zxcvbnm";
            }
        }

        int len = strlen( row );
        for ( int i = 0; i < len; i++ ) {
            int btnX = i * 29 + 2;
            int btnY = 80 + r * 30;

            // Touch area adjusted to 26x26 (matches WiFi keyboard design)
            if ( x >= btnX && x <= btnX + 26 && y >= btnY && y <= btnY + 26 ) {
                char ch = row[ i ];
                if ( keyboardShift && !keyboardNumbers ) {
                    ch = toupper( ch );
                }

                if ( currentState == KEYBOARD ) {
                    passwordBuffer += ch;
                    log_d( "[KEYBOARD] Added to passwordBuffer: %c", ch );
                    updateKeyboardText();
                }
                else if ( currentState == CUSTOMCITYINPUT ) {
                    customCityInput += ch;
                    log_d( "[KEYBOARD] Added to customCityInput: %c", ch );
                    drawCustomCityInput(); // Full redraw to keep visual consistent
                }
                else if ( currentState == CUSTOMCOUNTRYINPUT ) {
                    customCountryInput += ch;
                    log_d( "[KEYBOARD] Added to customCountryInput: %c", ch );
                    drawCustomCountryInput(); // Full redraw to keep visual consistent
                }

                return;
            }
        }
    }

    // ========== DETECT SPACE BAR ==========
    if ( x >= 2 && x <= 318 && y >= 170 && y <= 195 ) {
        log_d( "[KEYBOARD] Space pressed" );
        if ( currentState == KEYBOARD ) {
            passwordBuffer += " ";
            updateKeyboardText();
        }
        else if ( currentState == CUSTOMCITYINPUT ) {
            customCityInput += " ";
            drawCustomCityInput();
        }
        else if ( currentState == CUSTOMCOUNTRYINPUT ) {
            customCountryInput += " ";
            drawCustomCountryInput();
        }

        return;
    }

    // ========== DETECT FUNCTION BUTTONS ==========
    int bw = 64;
    int by = 198;
    int bh = 35;

    // ===== BUTTON 1: SHIFT (CAP) =====
    if ( x >= 0 && x <= bw && y >= by && y <= by + bh ) {
        log_d( "[KEYBOARD] SHIFT pressed" );
        keyboardShift = !keyboardShift;

        if ( currentState == KEYBOARD ) {
            drawKeyboardScreen();
        }
        else if ( currentState == CUSTOMCITYINPUT ) {
            drawCustomCityInput();
        }
        else if ( currentState == CUSTOMCOUNTRYINPUT ) {
            drawCustomCountryInput();
        }

        return;
    }

    // ===== BUTTON 2: NUMBERS (123) =====
    if ( x >= bw && x <= 2 * bw && y >= by && y <= by + bh ) {
        log_d( "[KEYBOARD] NUMBERS toggle pressed" );
        keyboardNumbers = !keyboardNumbers;

        if ( currentState == KEYBOARD ) {
            drawKeyboardScreen();
        }
        else if ( currentState == CUSTOMCITYINPUT ) {
            drawCustomCityInput();
        }
        else if ( currentState == CUSTOMCOUNTRYINPUT ) {
            drawCustomCountryInput();
        }

        return;
    }

    // ===== BUTTON 3: DELETE (DEL) =====
    if ( x >= 2 * bw && x <= 3 * bw && y >= by && y <= by + bh ) {
        log_d( "[KEYBOARD] DEL pressed" );
        if ( currentState == KEYBOARD ) {
            if ( passwordBuffer.length() > 0 ) {
                passwordBuffer.remove( passwordBuffer.length() - 1 );
                updateKeyboardText();
            }
        }
        else if ( currentState == CUSTOMCITYINPUT ) {
            if ( customCityInput.length() > 0 ) {
                customCityInput.remove( customCityInput.length() - 1 );
                drawCustomCityInput();
            }
        }
        else if ( currentState == CUSTOMCOUNTRYINPUT ) {
            if ( customCountryInput.length() > 0 ) {
                customCountryInput.remove( customCountryInput.length() - 1 );
                drawCustomCountryInput();
            }
        }

        return;
    }

    // ===== BUTTON 4: LOOKUP / SEARCH / OK (WiFi) =====
    if ( x >= 3 * bw && x <= 4 * bw && y >= by && y <= by + bh ) {
        // 1) WiFi - BACK button (in WiFi keyboard design: 3*bw = Back(Red), 4*bw = OK(Green))
        // In drawCustomCityInput: 3*bw = Lookup(Green), 4*bw = Back(Orange)

        // Must distinguish by currentState which button is at which position

        if ( currentState == KEYBOARD ) {
            // For WiFi, position 3*bw is the BACK button
            log_d( "[KEYBOARD] WIFI BACK pressed" );
            passwordBuffer = ""; // CLEAR TEXT ON EXIT
            keyboardShift = false;
            keyboardNumbers = false;
            currentState = WIFICONFIG;
            drawInitialSetup();

        }
        else if ( currentState == CUSTOMCITYINPUT ) {
            // For City Input, position 3*bw is the LOOKUP button (Green)
            log_d( "[KEYBOARD] LOOKUP pressed for city" );
            if ( customCityInput.length() > 0 ) {
                log_d( "[KEYBOARD] Looking up city: %s", customCityInput.c_str() );
                showBusy("Finding city");
                lookupCityGeonames( customCityInput, selectedCountry );
                currentState = CITYLOOKUPCONFIRM;
                drawCityLookupConfirm();
            }
            else {
                log_d( "[KEYBOARD] City input empty, cannot lookup" );
                delay( UI_SPLASH_DELAY_MS );
                drawCustomCityInput();
            }
        }
        else if ( currentState == CUSTOMCOUNTRYINPUT ) {
            // For Country Input, position 3*bw is the SEARCH button (Green)
            log_d( "[KEYBOARD] SEARCH pressed for country" );
            if ( customCountryInput.length() > 0 ) {
                log_d( "[KEYBOARD] Looking up country: %s", customCountryInput.c_str() );
                showBusy("Finding country");
                lookupCountryGeonames( customCountryInput );
                currentState = COUNTRYLOOKUPCONFIRM;
                drawCountryLookupConfirm();
            }
            else {
                log_d( "[KEYBOARD] Country input empty, cannot lookup" );
                delay( UI_SPLASH_DELAY_MS );
                drawCustomCountryInput();
            }
        }

        return;
    }

    // ===== BUTTON 5: BACK (Custom) / OK (WiFi) =====
    if ( x >= 4 * bw && x <= 5 * bw && y >= by && y <= by + bh ) {

        if ( currentState == KEYBOARD ) {
            // For WiFi, position 4*bw is the OK button (Green)
            log_d( "[KEYBOARD] WIFI OK pressed" );
            prefs.begin( "sys", false );
            prefs.putString( "ssid", selectedSSID );
            prefs.putString( "pass", obfuscatePassword( passwordBuffer ) );
            prefs.end();

            ssid = selectedSSID;
            password = passwordBuffer;

            showWifiConnectingScreen( ssid );
            WiFi.mode( WIFI_STA );
            WiFi.scanDelete();
            WiFi.disconnect();
            delay( 100 );
            WiFi.begin( ssid.c_str(), password.c_str() );

            unsigned long startWait = millis();
            while ( WiFi.status() != WL_CONNECTED && millis() - startWait < WIFI_CONNECT_TIMEOUT ) {
                delay( 500 );
            }

            if ( WiFi.status() == WL_CONNECTED ) {
                showWifiResultScreen( true );
                if ( regionAutoMode ) {
                    syncRegion();
                }
                currentState = CLOCK;
                lastSec = -1;
            }
            else {
                showWifiResultScreen( false );
                currentState = WIFICONFIG;
                drawInitialSetup();
            }

        }
        else if ( currentState == CUSTOMCITYINPUT ) {
            // For City Input, position 4*bw is the BACK button
            log_d( "[KEYBOARD] Returning from custom city input" );
            customCityInput = ""; // CLEAR TEXT ON EXIT
            keyboardShift = false;
            keyboardNumbers = false;
            currentState = CITYSELECT;
            cityOffset = 0;
            drawCitySelection();

        }
        else if ( currentState == CUSTOMCOUNTRYINPUT ) {
            // For Country Input, position 4*bw is the BACK button
            log_d( "[KEYBOARD] Returning from custom country input" );
            customCountryInput = ""; // CLEAR TEXT ON EXIT
            keyboardShift = false;
            keyboardNumbers = false;
            currentState = COUNTRYSELECT;
            countryOffset = 0;
            drawCountrySelection();
        }

        return;
    }

    // ===== SHOW/HIDE PASSWORD (WIFI ONLY) =====
    if ( currentState == KEYBOARD && x >= 250 && x <= 320 && y >= 140 && y <= 165 ) {
        log_d( "[KEYBOARD] SHOW/HIDE password toggled" );
        showPassword = !showPassword;
        drawKeyboardScreen();

        return;
    }
}

