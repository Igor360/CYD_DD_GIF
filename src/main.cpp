#include "ui/graphics_style.h"
#include "ui/panel_colors.h"
#include "ui/settings_layout.h"
#include "ui/tap_guide.h"
#include "hal/touch_input.h"
#include "data/events.h"
#include "ui/week_screen.h"
#include "ui/moon_screen.h"
#include "ui/weather_clocks.h"
#include "ui/matrix_clock.h"
#include "ui/modern_clock.h"
#include "ui/watch_choice.h"
#include "ui/new_year_clock.h"
#include "ui/christmas_clock.h"
#include "ui/calendar_clock.h"
#include "net/week_data.h"
#include "data/notes.h"
#include "ui/calendar_screen.h"
#include "net/clock_web.h"
#include "net/notification.h"
/*

This is DataDisplayCYD.ino, with some additions.
Ref: https://github.com/lachimalaif/DataDisplay-V1-instalator/tree/main

*/

// startup issue solved (connection successful and no more)
// possibility of hand correction of Timezone in manual mode of regional setup
// posix from api
// right time over all world
// hPa to inHg possibiliity
// manual coordinates setup possibility

// --- System / Arduino libraries ---
#include <Arduino.h>
#include <ArduinoJson.h>
#include <esp_ota_ops.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <Update.h>
#include <WiFi.h>
#include <XPT2046_Touchscreen.h>
#include "time.h"

// --- Application modules ---
#include "app/location.h"
#include "data/app_state.h"
#include "data/city_data.h"
#include "data/nameday.h"
#include "data/recent.h"
#include "hal/backlight.h"
#include "hal/led.h"
#include "net/location.h"
#include "net/ota.h"
#include "net/timezone.h"
#include "net/holidays.h"
#include "net/weather_api.h"
#include "ui/clock_face.h"
#include "ui/icons.h"
#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/touch_handler.h"
#include "util/constants.h"
#include "util/credentials.h"
#include "util/moon.h"
#include "util/string_utils.h"

// ================= TOUCHSCREEN PIN DEFINITIONS =================
#define T_CS 33
#define T_CLK 25
#define T_DIN 32
#define T_DOUT 39

// ================= GLOBAL SETTINGS (Must be FIRST) =================
#include "ui/display_output.h"
#include "ui/gif_player.h"

XPT2046_Touchscreen ts( T_CS );  // Poll directly so a missed IRQ edge cannot suppress a press.
Preferences prefs;
int menuMode=THEME_DARK;
bool menuLight=false;
bool isWhiteTheme = false;  // NOW IT'S HERE, SO EVERYONE CAN SEE IT

// ================= NEW VARIABLES FOR CLOCKS =================
bool isDigitalClock = false; // false = Analog, true = Digital
bool is12hFormat = false;    // false = 24h, true = 12h
bool showDigitalSeconds = true; // true = show seconds on digital clock face
bool invertColors = false;  // Menu inversion preference
bool displayFlipped = false; // true = rotation 3 (180° flipped), false = rotation 1 (normal)

// ================= OTA UPDATE GLOBALS =================
const char *FIRMWARE_VERSION = "3.0.14";  // CURRENT VERSION
const char *VERSION_CHECK_URL = "";
const char *FIRMWARE_URL = "";

String availableVersion = "";   // Available version from GitHub
String downloadURL = "";        // Firmware download URL (from version.json)
bool updateAvailable = false;   // Is there an update available?
int otaInstallMode = 1;         // 0=Auto, 1=By user, 2=Manual
unsigned long lastVersionCheck = 0;
const unsigned long VERSION_CHECK_INTERVAL = 86400000;  // 24 hours (for testing change to 30000 = 30s)

bool isUpdating = false;  // Is the update in progress?
int updateProgress = 0;   // Progress 0-100%
String updateStatus = ""; // Status message

// ================= TEMA NASTAVENI =================
int themeMode = THEME_DARK; // THEME_DARK=0, THEME_WHITE=1, THEME_BLUE=2, THEME_YELLOW=3
// NOTE: For BLACK and WHITE themes, isWhiteTheme specifies: false=BLACK, true=WHITE
// For BLUE and YELLOW themes, isWhiteTheme is ignored (solid colors)

float themeTransition = 0.0f; // Transition progress(0.0 - 1.0)

// Gradient colours
uint16_t blueLight = 0x07FF;    // Light blue
uint16_t blueDark = 0x0010;     // Dark blue
uint16_t yellowLight = 0xFFE0;  // Light yellow
uint16_t yellowDark = 0xCC00;   // Dark yellow

// ================= WEATHER GLOBALS =================
String weatherCity = "Plzen";
float currentTemp = 0.0;
int currentHumidity = 0;
float currentWindSpeed = 0.0;
int currentWindDirection = 0;
int currentPressure = 0;
int weatherCode = 0;
float lat = 0;
float lon = 0;
bool weatherUnitF = false;
bool weatherUnitMph = false;  // false = km/h, true = mph
bool weatherUnitInHg = false; // false = hPa, true = inHg
float lookupLat = 0.0;
float lookupLon = 0.0;
String coordLatBuffer = "";
String coordLonBuffer = "";
bool coordEditingLon = false;
unsigned long lastWeatherUpdate = 0;
bool initialWeatherFetched = false;

int moonPhaseVal = 0;

// ================= SUN AND AUTO DIM (NEW FROM control.txt) =================
String sunriseTime = "--:--";
String sunsetTime = "--:--";

// ================= AUTODIM UI - SETTINGS IN THE MENU =================
int autoDimEditMode = 0;  // 0=none, 1=editing start, 2=editing end, 3=editing level
int autoDimTempStart = 22;
int autoDimTempEnd = 6;
int autoDimTempLevel = 20;
unsigned long lastBrightnessUpdate = 0;  // So that the brightness does not change with each loop

bool autoDimEnabled = false;
int autoDimStart = 22;
int autoDimEnd = 6;
int autoDimLevel = 20;
bool isDimmed = false;

// Sun icons
extern const unsigned char icon_sunrise[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 0xfe, 0x01, 0x80, 0x03, 0xc0, 0x05, 0xa0,
    0x09, 0x90, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
extern const unsigned char icon_sunset[] = {
    0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x09, 0x90, 0x05, 0xa0, 0x03, 0xc0,
    0x01, 0x80, 0x7f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const char *ntpServer = "pool.ntp.org";
long gmtOffset_sec = 3600;
int daylightOffset_sec = 0;

extern const int clockX = 230;
extern const int clockY = 85;
extern const int radius = 67;
int lastHour = -1, lastMin = -1, lastSec = -1, lastDay = -1;
int brightness = 255;
String cityName = "Plzen";
unsigned long lastWifiStatusCheck = 0;
int lastWifiStatus = -1;
bool forceClockRedraw = false;

// ScreenState, RecentCity, MAX_RECENT_CITIES → src/data/app_state.h
ScreenState currentState = CLOCK;

bool regionAutoMode = true;
bool manualDstActive = false;   // user-set DST for raw-offset MANUAL timezone
String selectedCountry = "";
String selectedCity;
String selectedTimezone;
String customCityInput;
String customCountryInput;
String lookupCountry;
String lookupISOCode;
String lookupCity;
String lookupTimezone;
String countryName = "Czech Republic";
String timezoneName = "Europe/Prague";
int lookupGmtOffset = 3600;
int lookupDstOffset = 3600;
String posixTZ = "CET-1CEST,M3.5.0,M10.5.0/3";

RecentCity recentCities[ MAX_RECENT_CITIES ];
int recentCount = 0;

unsigned long lastTouchTime = 0;
int countryOffset = 0;
int cityOffset = 0;

String ssid, password, selectedSSID, passwordBuffer;
extern const int MAX_NETWORKS = 20;
String wifiSSIDs[ MAX_NETWORKS ];
int wifiCount = 0, wifiOffset = 0;
bool keyboardNumbers = false;
bool keyboardShift = false;
bool showPassword = false; // Default: password is hidden (asterisks)

int touchXMin = 200;    // Normal orientation cal — overridden from NVS if saved
int touchXMax = 3900;
int touchYMin = 200;
int touchYMax = 3900;
int touchXMinF = 3900;  // Flipped orientation cal defaults (axes reversed relative to normal)
int touchXMaxF = 200;
int touchYMinF = 3900;
int touchYMaxF = 200;
const int SCREEN_WIDTH  = 320;
const int SCREEN_HEIGHT = 240;
constexpr float DEGTORAD = ( float )( PI / 180.0 ); // Degrees to radians conversion

void setup() {
    // Kill backlight FIRST — before tft.init()
    //   LEDC will take over this pin shortly.
    pinMode( TFT_BL, OUTPUT );
    digitalWrite( TFT_BL, LOW );

    Serial.begin( 115200 );
    delay( 500 );
    initLEDS();

    log_i( "[SETUP] === CYD Starting ===" );
    log_i( "[SETUP] Version: %s", FIRMWARE_VERSION );

    // ===== PREFERENCES INITIALIZATION (Load settings) =====
    // Must load preferences BEFORE initialising TFT so we know the background colour
    // Use isKey() to detect a fresh/erased device without triggering NVS NOT_FOUND log errors.
    // Open read-write (not read-only) so the namespace is created if absent — avoids the
    // nvs_open NOT_FOUND error that fires when the namespace has never been written.
    prefs.begin( "sys", false );  // creates namespace if absent; isKey() still false on fresh device
    // Graphics also works before Wi-Fi has been configured.
    const int savedMode=prefs.isKey("themeMode")?prefs.getInt("themeMode",THEME_DARK):
        (prefs.getBool("theme",false)?THEME_WHITE:THEME_DARK);
    PanelColors::load(prefs.getInt("lcdProfile",PanelColors::defaultProfile));
    invertColors=prefs.getBool("invertColors",false);
    menuMode=GraphicsStyle::mode(GraphicsStyle::choice(savedMode,invertColors));
    menuLight=menuMode==THEME_WHITE;
    bool nvsInitialized = prefs.isKey( "ssid" );
    prefs.end();

    if ( nvsInitialized ) {
        prefs.begin( "sys", false );
        ssid = prefs.getString( "ssid", "" );
        password = deobfuscatePassword( prefs.getString( "pass", "" ) );
        isDigitalClock = prefs.getBool( "digiClock", false );
        is12hFormat = prefs.getBool( "12hFmt", false );
        showDigitalSeconds = prefs.getBool( "showSecs", true );

        displayFlipped = prefs.getBool( "dispFlip", false );

        // Load OTA settings
        otaInstallMode = prefs.getInt( "otaMode", 1 ); // Default: By user
        log_d( "[OTA] Install mode: %d", otaInstallMode );

        // FIX: Load brightness and Auto Dim settings
        {
            int b = prefs.getInt( "bright", 255 );    // Load saved brightness (floor at BRIGHT_MIN)
            brightness = b < BRIGHT_MIN ? BRIGHT_MIN : b;
        }
        autoDimEnabled = prefs.getBool( "autoDimEnabled", false );
        autoDimStart = prefs.getInt( "autoDimStart", 22 );
        autoDimEnd = prefs.getInt( "autoDimEnd", 6 );
        autoDimLevel = prefs.getInt( "autoDimLevel", 20 );

        // Load touch calibration for the active orientation
        if ( displayFlipped ) {
            touchXMin = prefs.getInt( "calXMinF", 3900 );
            touchXMax = prefs.getInt( "calXMaxF",  200 );
            touchYMin = prefs.getInt( "calYMinF", 3900 );
            touchYMax = prefs.getInt( "calYMaxF",  200 );
        }
        else {
            touchXMin = prefs.getInt( "calXMin",  200 );
            touchXMax = prefs.getInt( "calXMax", 3900 );
            touchYMin = prefs.getInt( "calYMin",  200 );
            touchYMax = prefs.getInt( "calYMax", 3900 );
        }

        // FIX: Load temperature unit setting (°C / °F)
        weatherUnitF = prefs.getBool( "weatherUnitF", false );
        weatherUnitMph = prefs.getBool( "weatherUnitMph", false );
        weatherUnitInHg = prefs.getBool( "weatherUnitInHg", false );
        log_d( "[SETUP] Weather unit loaded: %s", weatherUnitF ? "°F" : "°C" );

        prefs.end();
        log_d( "[SETUP] Preferences loaded - Theme: %d, AutoDim: %d, InvertColors: %s", menuMode, autoDimEnabled, invertColors ? "TRUE" : "FALSE" );
    } // end if ( nvsInitialized )

    // ===== TFT LCD INITIALIZATION =====
    beginDisplay(displayFlipped);

    Serial.printf("[PANEL] %s %dx%d rotation=%d\n", USER_SETUP_INFO,
                  panel.width(), panel.height(), panel.getRotation());
    // Use the same inversion preference at boot and in Graphics.
    delay( 50 );
    PanelColors::apply();
    delay( 50 );

    clearCanvas( getBgColor() ); // Fill screen with theme colour while backlight is still off
    backlightInit( brightness );     // Attach LEDC and reveal the screen at user brightness
    panelTest(false);


    log_d( "[SETUP] TFT initialized" );

    // ===== TOUCHSCREEN INITIALIZATION =====
    SPI.begin( T_CLK, T_DOUT, T_DIN );
    ts.begin();
    ts.setRotation(1); // Flip is encoded in the calibration endpoints.
    panelTest(true);

    log_d( "[SETUP] Touchscreen initialized" );

    // ===== UI INITIALIZATION =====
    tft.setTextColor( getTextColor() );
    tft.setTextDatum( MC_DATUM );

    // ===== LOAD SAVED LOCATION =====
    if ( nvsInitialized ) {
        loadSavedLocation();
        loadRecentCities();
    }
    weatherCity = cityName;

    log_i( "[SETUP] Location loaded: %s", cityName.c_str() );

    // ===== NAMEDAY VARIABLES =====
    lastNamedayDay = -1;
    lastNamedayHour = -1;

    // ===== WIFI CONNECTION IF SAVED =====
    if ( ssid != "" ) {
        log_d( "[SETUP] Attempting WiFi connection with saved SSID: %s", ssid.c_str() );
        showWifiConnectingScreen( ssid );

        WiFi.mode( WIFI_STA );
        WiFi.begin( ssid.c_str(), password.c_str() );

        unsigned long start = millis();
        while ( WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT ) {
            delay( 500 );
        }

        if ( WiFi.status() == WL_CONNECTED ) {
            log_i( "[SETUP] WiFi connected successfully" );
            showWifiResultScreen( true );
            drawLoadingScreen();      // Show loading screen while NTP syncs

            if ( regionAutoMode ) {
                log_d( "[SETUP] Auto-sync enabled, syncing region..." );
                syncRegion();
            }

            // FIX: Ensure NTP sync with active WiFi regardless of syncRegion() result.
            // If syncRegion fails, applyLocation() is never called and configTime() never
            // runs with an active network — SNTP daemon waits up to 15 min for retry.
            // This call restarts NTP sync using posixTZ loaded from preferences.
            log_d( "[SETUP] Re-applying NTP config with active WiFi..." );
            configTime( 0, 0, ntpServer );
            setenv( "TZ", posixTZ.c_str(), 1 );
            tzset();

            currentState = CLOCK;
            lastSec = -1;  // Force full redraw in loop()

            handleNamedayUpdate();
            handleHolidayUpdate();
        }
        else {
            log_w( "[SETUP] WiFi connection failed" );
            showWifiResultScreen( false );
            currentState = WIFICONFIG;
            scanWifiNetworks();
            drawInitialSetup(); presentDisplay();
        }
    }
    else {
        log_i( "[SETUP] No saved WiFi, showing setup screen" );
        currentState = WIFICONFIG;
        scanWifiNetworks();
        drawInitialSetup(); presentDisplay();
    }

    log_i( "[SETUP] === Setup complete ===" );
}

// getNamedayForDate() and handleNamedayUpdate() moved to src/data/nameday.cpp
// fetchTodayHoliday() and handleHolidayUpdate() moved to src/net/holidays.cpp


void loop() {
    bool repaint = false;
    // AUTODIM LOGIC
    if ( millis() - lastBrightnessUpdate > BRIGHTNESS_UPDATE_INTERVAL ) {
        applyAutoDim();
        lastBrightnessUpdate = millis();
    }

    // 1. WiFi CONNECTION CHECK
    if ( WiFi.status() != WL_CONNECTED ) {
        if ( currentState != WIFICONFIG && currentState != KEYBOARD && currentState != SSID_INPUT && currentState != CUSTOMCITYINPUT && currentState != CUSTOMCOUNTRYINPUT &&
                currentState != SETTINGS && currentState != WEATHERCONFIG && currentState != REGIONALCONFIG && currentState != GRAPHICSCONFIG && currentState != MENU_COLORS && currentState != PANEL_COLORS &&
                currentState != FIRMWARE_SETTINGS && currentState != COUNTRYSELECT && currentState != CITYSELECT && currentState != LOCATIONCONFIRM &&
                currentState != TOOL_SETUP && currentState != WORLD_SETUP && currentState != WATCH_FACES && currentState != TAP_GUIDE && currentState != MOON_SCREEN && currentState != WEEK_WEATHER && currentState != DATE_CLOCK && currentState != SIMPLE_CLOCK && currentState != MONTH_CALENDAR && currentState != COUNTRYLOOKUPCONFIRM && currentState != CITYLOOKUPCONFIRM ) {
            currentState = CLOCK;
        }

        static unsigned long lastReconnectAttempt = 0;
        if ( millis() - lastReconnectAttempt > WIFI_RECONNECT_INTERVAL ) {
            log_i( "WIFI: Attempting reconnect..." );
            WiFi.reconnect();
            lastReconnectAttempt = millis();
        }
    }

    static bool inputStarted=false;
    if(!inputStarted){TouchInput::begin();inputStarted=true;}
    static int clockFaceIndex=0;
    static bool compactDate=false;
    // Forecast subpages leave clockFaceIndex untouched. Remember which clock owns this visit.
    static bool preferGif=true, runningGif=false;
    static ScreenState forecastOrigin=CLOCK;
    static bool calendarFromSettings=false;
    if(currentState!=MONTH_CALENDAR)calendarFromSettings=false;
    auto enterForecast=[&](int day){
        forecastOrigin=currentState;
        if(runningGif){stopGif();runningGif=false;}
        currentState=WEEK_WEATHER;
        if(weatherCity!=cityName){
            weatherCity=cityName;
            initialWeatherFetched=false;
        }
        if(cityName!="" && WiFi.status()==WL_CONNECTED &&
           forecastNeedsFetch(initialWeatherFetched,weekly.ready,lastWeatherUpdate,
                              millis(),WEATHER_UPDATE_INTERVAL)){
            showBusy("Loading forecast");
            fetchWeatherData();
            if(initialWeatherFetched && weekly.ready)lastWeatherUpdate=millis();
        }
        openWeek(day);
        // Network latency should not consume the user's menu timeout.
        lastTouchTime=millis();
        repaint=true;
    };
    auto exitForecast=[&](){
        currentState=forecastOrigin;
        if(currentState==SETTINGS)drawSettingsScreen();
        lastSec=-1;
        forceClockRedraw=true;
    };
    namespace F=FaceNavigation;
    namespace Layout=SettingsLayout;
    static int homeFace=WatchChoice::load();
    static int facePage=0;
    static WorldTime::Taps clockTaps;
    static bool toolFromClock=false;
    static const char *installedFaceName=nullptr;
    static unsigned long noticeStart=0;
    bool faceJustInstalled=false;
    auto showHome=[&](){
        isWhiteTheme=homeFace==F::lightDashboard;
        themeMode=isWhiteTheme?THEME_WHITE:THEME_DARK;
        currentState=F::isDashboard(homeFace)?CLOCK:homeFace==F::animation?SIMPLE_CLOCK:DATE_CLOCK;
        clockFaceIndex=homeFace>=0?homeFace:0;
        lastSec=-1;
        forceClockRedraw=true;
        clearCanvas(getBgColor());
    };
    static bool restorePending=true;
    if(restorePending && currentState==CLOCK){
        restorePending=false;
        showHome();
    }
    clockWebPoll();
    static bool agendaLoaded=false;
    if(!agendaLoaded)agendaLoaded=Agenda::load();
    if(clockWebTakeClip()) {
        runningGif=false;
        preferGif=true;
    }
    TouchInput::Event touch=TouchInput::poll();
    if(!isUpdating && TimeTools::alert(touch.kind==TouchInput::Press,
            map(touch.x,touchXMin,touchXMax,0,320),map(touch.y,touchYMin,touchYMax,0,240))){
        clockTaps.pending=false;
        installedFaceName=nullptr;
        lastTouchTime=millis();
        if(isDimmed)backlightCancelDim();
        delay(5);
        return;
    }
    // Continue polling web and touch while a notification owns the clock canvas.
    if(Notify::queue.pending() && !isUpdating &&
       (currentState==CLOCK || currentState==SIMPLE_CLOCK || currentState==DATE_CLOCK)){
        clockTaps.pending=false;
        installedFaceName=nullptr;
        lastTouchTime=millis();
        if(isDimmed)backlightCancelDim();
        if(runningGif){stopGif();runningGif=false;}
        bool dismiss=false;
        Notify::Action move=Notify::Action::None;
        static Notify::Action pressed=Notify::Action::None;
        const auto *shown=Notify::queue.visible(millis());
        if(!shown)pressed=Notify::Action::None;
        else if(touch.kind!=TouchInput::Idle){
            int x=map(touch.x,touchXMin,touchXMax,0,SCREEN_WIDTH);
            int y=map(touch.y,touchYMin,touchYMax,0,SCREEN_HEIGHT);
            const auto hit=Notify::button(x,y,shown->callback.enabled(),Notify::queue.size());
            if(touch.kind==TouchInput::Press)pressed=hit;
            if(hit!=pressed)pressed=Notify::Action::None;
            if(touch.kind==TouchInput::Release && pressed!=Notify::Action::None){
                if(pressed==Notify::Action::Next || pressed==Notify::Action::Previous){
                    move=pressed;
                }else if(shown->callback.enabled()){
                    Notify::deliver(shown->callback,pressed);
                    dismiss=true;
                }else dismiss=pressed==Notify::Action::Dismiss;
                pressed=Notify::Action::None;
            }
        }
        if(auto item=Notify::queue.advance(millis(),dismiss,move))Notify::draw(*item);
        if(Notify::queue.active()){delay(4);return;}
        touch.kind=TouchInput::Idle;
        lastSec=-1;
        forceClockRedraw=true;
        clearCanvas(getBgColor());
    }
    bool gifChanged=false;

    auto selectFace=[&](int id){
        if(!WatchChoice::save(id)){
            currentState=WATCH_FACES;
            facePage=F::indexOf(id)/F::perPage;
            drawWatchFaces(facePage,homeFace,true);
            return;
        }
        homeFace=id;
        showHome();
        installedFaceName=F::faces[F::indexOf(id)].name;
        faceJustInstalled=true;
    };
    // Wait for the second press without blocking GIF, clock or web updates.
    if(clockTaps.expired(millis()) && touch.kind!=TouchInput::Press){
        clockTaps.pending=false;
        if(currentState==CLOCK)handleTouch(clockTaps.x,clockTaps.y);
        else if(currentState==DATE_CLOCK || currentState==SIMPLE_CLOCK){
            currentState=SETTINGS;
            drawSettingsScreen();
        }
        repaint=true;
    }
    // 2. TOUCH HANDLING
    // A note tap commits on release. A drag never checks off a task.
    static bool tracking=false,dragged=false;
    static int startX=0,startY=0,anchor=0;
    if(tracking && (currentState!=MONTH_CALENDAR || !notesVisible() || Notes::changed))
        tracking=false;
    if(tracking && touch.kind==TouchInput::Move){
        int y=map(touch.y,touchYMin,touchYMax,0,SCREEN_HEIGHT);
        y=constrain(y,0,SCREEN_HEIGHT-1);
        if(abs(startY-y)>NoteList::rowHeight/2)dragged=true;
        int steps=(anchor-y)/NoteList::rowHeight;
        if(steps){
            scrollNotes(steps);
            anchor-=steps*NoteList::rowHeight;
            repaint=true;
        }
        lastTouchTime=millis();
    }else if(tracking && touch.kind==TouchInput::Release){
        tracking=false;
        if(!dragged){handleTouch(startX,startY);repaint=true;}
        lastTouchTime=millis();
    }else if(touch.kind==TouchInput::Press){
        installedFaceName=nullptr;
        tracking=false;
        lastTouchTime=millis();
        if(isDimmed)backlightCancelDim();
        // Cal values already encode orientation (flipped set has min/max reversed)
        int x = map(touch.x, touchXMin, touchXMax, 0, SCREEN_WIDTH);
        int y = map(touch.y, touchYMin, touchYMax, 0, SCREEN_HEIGHT);
        x = constrain(x, 0, SCREEN_WIDTH - 1);
        y = constrain(y, 0, SCREEN_HEIGHT - 1);
        if(currentState!=CLOCK && currentState!=SIMPLE_CLOCK && currentState!=DATE_CLOCK && !isUpdating)
            beginTouchRipple(x,y);
        const int modernDay=currentState==DATE_CLOCK?ModernClock::dayAt(clockFaceIndex,x,y,compactDate):-1;
        const int menuHit=currentState==SETTINGS?Layout::menuItem(Layout::menuPage,x,y):-1;
        int toolHit=-1;
        for(int i=0;i<3;i++)
            if((menuHit==i+2) ||
               (currentState==CLOCK && TimeTools::shortcut(i).hit(x,y)))toolHit=i;
        const bool timeHit=((currentState==CLOCK || currentState==SIMPLE_CLOCK) &&
                            x>=160 && x<=300 && y>=32 && y<120) ||
                           (currentState==DATE_CLOCK &&
                            (clockFaceIndex==AgendaFace::face ? AgendaFace::target(x,y)==AgendaFace::Clock :
                             TimeTools::isFace(clockFaceIndex) ? ((y<43 || (y<107 && !TimeTools::listOpen(clockFaceIndex-TimeTools::firstFace))) && !Layout::back.hit(x,y)) :
                             clockFaceIndex==WorldTime::face ? y<210 :
                             clockFaceIndex==0 ? y<156 :
                             clockFaceIndex==ChristmasClock::face ? x>=125 && y>=65 && y<156 :
                             clockFaceIndex==MatrixClock::face ? y>=60 && y<135 : y<115));
        if(!timeHit)clockTaps.pending=false;
        repaint=true;
        if((currentState==CLOCK || currentState==SIMPLE_CLOCK || currentState==DATE_CLOCK) && hideEventBanner(x,y)){
            clockTaps.pending=false;
            if(currentState==DATE_CLOCK)lastSec=-1;
            struct tm local{};
            if(currentState==CLOCK && !isDigitalClock && getLocalTime(&local,10)){
                drawDateAndWeek(&local);
                drawSettingsIcon();
            }
        }else if(toolHit>=0){
            toolFromClock=currentState==CLOCK;
            currentState=TOOL_SETUP;
            TimeTools::open(toolHit);
        }else if(currentState==TOOL_SETUP){
            if(TimeTools::touch(-1,x,y,false)){
                if(toolFromClock)showHome();
                else {currentState=SETTINGS;drawSettingsScreen();}
            }
        }else if(menuHit==8 || menuHit==Layout::notesId){
            calendarFromSettings=true;
            currentState=MONTH_CALENDAR;
            if(menuHit==Layout::notesId)openNotes();
            else openCalendar();
        }else if(menuHit==7){
            enterForecast(-1);
        }else if(menuHit==1){
            toolFromClock=false;
            currentState=WORLD_SETUP;
            WorldTime::open();
        }else if(currentState==WORLD_SETUP){
            auto result=WorldTime::touch(x,y);
            if(result==WorldTime::Activate)selectFace(WorldTime::face);
            else if(result!=WorldTime::Stay){
                if(toolFromClock)showHome();
                else {currentState=SETTINGS;drawSettingsScreen();}
            }
        }else if(menuHit==0){
            currentState=WATCH_FACES;
            facePage=F::indexOf(homeFace)/F::perPage;
            drawWatchFaces(facePage,homeFace);
        }else if(currentState==WATCH_FACES){
            if(Layout::back.hit(x,y)){
                currentState=SETTINGS;
                drawSettingsScreen();
            }else if(Layout::help.hit(x,y)){
                facePage=(facePage+1)%F::pages;
                drawWatchFaces(facePage,homeFace);
            }else for(int i=0;i<F::perPage;i++){
                int n=facePage*F::perPage+i;
                if(n>=F::count || !Layout::faceTile(i).hit(x,y))continue;
                selectFace(F::faces[n].id);
                break;
            }
        }else if(currentState==TAP_GUIDE){
            if(TapGuide::touch(x,y)){currentState=SETTINGS;drawSettingsScreen();}
        }else if(currentState==SETTINGS && TapGuide::hit(x,y)){
            currentState=TAP_GUIDE;
            TapGuide::open();
        }else if(currentState==MOON_SCREEN){
            if(y>=200){currentState=CLOCK;lastSec=-1;}
        }else if(currentState==WEEK_WEATHER){
            if(touchWeek(x,y))exitForecast();
        }else if(currentState==CLOCK && x<ClockGif::width && y<66){
            enterForecast(-1);
        }else if(currentState==MONTH_CALENDAR && notesVisible() && NoteList::rowAt(y)>=0){
            repaint=false;
            startX=x;startY=anchor=y;
            tracking=true;
            dragged=false;
        }else if(currentState==MONTH_CALENDAR && calendarFromSettings){
            if(calendarBack(x,y)){
                currentState=SETTINGS;
                drawSettingsScreen();
            }
        }else if(currentState==DATE_CLOCK && clockFaceIndex==AgendaFace::face && !timeHit){
            auto action=AgendaFace::target(x,y);
            if(action==AgendaFace::Settings){
                currentState=SETTINGS;
                drawSettingsScreen();
            }else if(action==AgendaFace::Weather)enterForecast(-1);
            else{
                if(!AgendaFace::browse(action))currentState=MONTH_CALENDAR;
                AgendaFace::tap(action);
                lastSec=-1;
            }
        }else if(currentState==DATE_CLOCK && F::calendarHit(clockFaceIndex,x,y,compactDate)){
            currentState=MONTH_CALENDAR;
            openCalendar();
        }else if(modernDay>=0){
            enterForecast(modernDay);
        }else if(currentState==DATE_CLOCK && clockFaceIndex==MatrixClock::combinedFace &&
                 MatrixClock::combinedDay(x,y)>=0){
            enterForecast(MatrixClock::combinedDay(x,y));
        }else if(currentState==DATE_CLOCK && clockFaceIndex==MatrixClock::forecastFace &&
                 MatrixClock::forecastDay(x,y)>=0){
            enterForecast(MatrixClock::forecastDay(x,y));
        }else if((currentState==CLOCK || currentState==DATE_CLOCK) &&
                 F::cityHit(currentState==CLOCK?F::dashboard:clockFaceIndex,x,y,compactDate)){
            currentState=REGIONALCONFIG;
            drawRegionalScreen();
        }else if(timeHit){
            if(clockTaps.press(x,y,touch.at)){
                toolFromClock=true;
                currentState=WORLD_SETUP;
                WorldTime::open();
            }
        }else if(currentState==DATE_CLOCK && TimeTools::isFace(clockFaceIndex)){
            if(TimeTools::touch(clockFaceIndex-TimeTools::firstFace,x,y,true)){
                currentState=SETTINGS;
                drawSettingsScreen();
            }else lastSec=-1;
        }else if(currentState==DATE_CLOCK || currentState==SIMPLE_CLOCK){
            stopGif();
            runningGif=false;
            if(currentState==SIMPLE_CLOCK && x<ClockGif::width &&
               y>=centeredTop && y<centeredTop+ClockGif::height){
                nextGif();
            }else{
                currentState=SETTINGS;
                drawSettingsScreen();
            }
        } else if(currentState==CLOCK && x<ClockGif::width) {
            if(!preferGif && initialWeatherFetched && y>=200){
                currentState=MOON_SCREEN;
                drawMoonScreen();
            }else if(!preferGif && initialWeatherFetched && weekly.ready && y>=ClockGif::top){
                enterForecast(y<159?1:2);
            }else if(y>=ClockGif::top && preferGif) {
                nextGif();
                runningGif=false;
            } else {
                preferGif=!preferGif;
                if(runningGif) { stopGif(); runningGif=false; }
                drawWeatherSection();
            }
        } else {
            handleTouch(x,y);
        }
    }
    if(currentState!=CLOCK && currentState!=DATE_CLOCK && currentState!=SIMPLE_CLOCK)clockTaps.pending=false;
    // Resolve the timeout before deciding which face to redraw this frame.
    if(currentState!=CLOCK && currentState!=DATE_CLOCK && currentState!=SIMPLE_CLOCK &&
       millis()-lastTouchTime>SETTINGS_INACTIVITY_TIMEOUT){
        if(currentState==PANEL_COLORS)PanelColors::apply();
        if(currentState==WEEK_WEATHER && forecastOrigin!=SETTINGS)exitForecast();
        else {currentState=CLOCK;lastSec=-1;}
    }
    // Existing menus signal Home with CLOCK. Resolve the user's choice before drawing.
    if(currentState==CLOCK && !F::isDashboard(homeFace))showHome();
    const bool dateOnly=currentState==DATE_CLOCK;
    const bool simple=currentState==SIMPLE_CLOCK;
    if(currentState!=CLOCK && !simple && runningGif) { stopGif(); runningGif=false; }

    if(currentState==TOOL_SETUP && TimeTools::refresh())repaint=true;
    if(currentState==WORLD_SETUP && WorldTime::refresh())repaint=true;
    if(currentState==MONTH_CALENDAR && refreshCalendar()) repaint=true;

    if(dateOnly){
        struct tm ti{};

        static unsigned long lastAnimationFrame=0;
        const bool matrixCalendar=clockFaceIndex==CalendarClock::matrixFace;
        const bool combined=clockFaceIndex==MatrixClock::combinedFace;
        const bool matrixForecast=combined || clockFaceIndex==MatrixClock::forecastFace;
        const bool animated=matrixForecast || matrixCalendar || clockFaceIndex==MatrixClock::face || NewYearClock::matches(clockFaceIndex) || clockFaceIndex==ChristmasClock::face;
        const bool weatherCalendar=clockFaceIndex==CalendarClock::weatherFace;
        const bool needsWeather=clockFaceIndex==AgendaFace::face || ModernClock::active(clockFaceIndex) || matrixForecast || weatherCalendar || (clockFaceIndex>0 && clockFaceIndex<MatrixClock::face);
        if(needsWeather && WiFi.status()==WL_CONNECTED && cityName!="" &&
           (!lastWeatherUpdate || millis()-lastWeatherUpdate>WEATHER_UPDATE_INTERVAL)){
            weatherCity=cityName;
            showBusy("Loading weather");
            fetchWeatherData();
            repaint=true;
            lastWeatherUpdate=millis();
            lastSec=-1;
        }
        if(getLocalTime(&ti,10)){
            const bool visible=hasClockEvent(ti);
            const unsigned long now=millis();
            const unsigned toolInterval=TimeTools::isFace(clockFaceIndex)
                ?TimeTools::frameInterval(clockFaceIndex-TimeTools::firstFace):1000;
            if(ti.tm_sec!=lastSec || visible!=compactDate || (toolInterval<1000 && now-lastAnimationFrame>=toolInterval) ||
               (animated && now-lastAnimationFrame>=MatrixClock::interval)){
                compactDate=visible;
                if(animated){
                    if(combined)MatrixClock::drawCombined(ti,visible,now);
                    else if(matrixForecast)MatrixClock::drawForecast(ti,visible,now);
                    else if(matrixCalendar)CalendarClock::drawMatrix(ti,visible,now);
                    else if(clockFaceIndex==ChristmasClock::face)ChristmasClock::draw(ti,visible,now);
                    else if(NewYearClock::matches(clockFaceIndex))NewYearClock::draw(ti,visible,now,clockFaceIndex==NewYearClock::lightFace,clockFaceIndex==NewYearClock::villageFace);
                    else MatrixClock::draw(ti,visible,now);
                    lastAnimationFrame=now;
                }else if(clockFaceIndex==CalendarClock::face || weatherCalendar)CalendarClock::draw(ti,visible,weatherCalendar);
                else if(TimeTools::isFace(clockFaceIndex)){
                    TimeTools::draw(clockFaceIndex-TimeTools::firstFace,true);
                    lastAnimationFrame=now;
                }
                else if(clockFaceIndex==AgendaFace::face)AgendaFace::draw(ti);
                else if(clockFaceIndex==WorldTime::face)WorldTime::draw(visible);
                else if(ModernClock::active(clockFaceIndex))ModernClock::draw(clockFaceIndex,ti,visible);
                else if(clockFaceIndex)drawWeatherClock(clockFaceIndex,ti,visible);
                else drawDateClock(ti,visible);
                lastSec=ti.tm_sec;
                repaint=true;
            }
            if(clockFaceIndex!=AgendaFace::face && updateEventBanner(ti,repaint,EventBanner::View::Date))repaint=true;
        }
    }else if(simple){
        struct tm ti{};
        if(getLocalTime(&ti,10)){
            if(ti.tm_sec!=lastSec){
                if(lastSec<0)clearCanvas(getBgColor());
                if(lastSec<0 || ti.tm_mday!=lastDay){
                    tft.setFreeFont(nullptr);
                    tft.setTextSize(1);
                    tft.setTextDatum(MC_DATUM);
                    tft.setTextColor(getTextColor(),getBgColor());
                    tft.fillRect(155,160,165,80,getBgColor());
                    char label[32];
                    strftime(label,sizeof(label),"%A",&ti);
                    tft.drawString(label,clockX,180,4);
                    strftime(label,sizeof(label),"%d %b %Y",&ti);
                    tft.drawString(label,clockX,209,2);
                    lastDay=ti.tm_mday;
                }
                updateHands(ti.tm_hour,ti.tm_min,ti.tm_sec);
                lastSec=ti.tm_sec;
                repaint=true;
            }
            if(updateEventBanner(ti,repaint,EventBanner::View::Animation))repaint=true;
        }
    }

    // 4. CLOCK AND WEATHER LOGIC
    if ( currentState == CLOCK ) {
        struct tm ti;
        if ( getLocalTime( &ti, 10 ) ) {
            if ( ti.tm_sec != lastSec ) {
                repaint = true;
                if ( lastSec == -1 ) {
                    if(runningGif) { stopGif(); runningGif=false; }
                    // Keep a visible status while the dashboard fetches data.
                    if(lastWeatherUpdate==0)showBusy("Loading information");
                    forceClockRedraw = true;
                    handleNamedayUpdate();
                    handleHolidayUpdate();

                    if ( lastWeatherUpdate == 0 && cityName != "" ) {
                        weatherCity = cityName;
                        if(WiFi.status()==WL_CONNECTED)showBusy("Loading weather");
                        fetchWeatherData();
                        lastWeatherUpdate = millis();
                    }

                    // Now clear and paint the final layout
                    clearCanvas( getBgColor() );
                    drawWeatherSection();
                    drawDateAndWeek( &ti );
                    drawSettingsIcon();
                }

                updateHands( ti.tm_hour, ti.tm_min, ti.tm_sec );
                lastHour = ti.tm_hour;
                lastMin  = ti.tm_min;
                lastSec  = ti.tm_sec;
            }

            // Leave the rest of the day-change handler unchanged.
            if ( ti.tm_mday != lastDay ) {
                lastDay = ti.tm_mday;
                handleNamedayUpdate();
                handleHolidayUpdate();
                drawDateAndWeek( &ti );
                drawSettingsIcon();
            }
            if(updateEventBanner(ti,repaint))repaint=true;
            if(repaint){drawWifiIndicator();TimeTools::shortcuts();}
        }
        if ( millis() - lastWeatherUpdate > WEATHER_UPDATE_INTERVAL ) {
            if ( WiFi.status() == WL_CONNECTED && cityName != "" ) {
                if(runningGif) { stopGif(); runningGif=false; }
                showBusy("Updating weather");
                fetchWeatherData();
                drawWeatherSection();
                repaint=true;
                lastWeatherUpdate = millis();
            }
        }
    }
    // OTA version check (at startup and every X hours)
    if ( !isUpdating && WiFi.status() == WL_CONNECTED ) {
        if ( lastVersionCheck == 0 || ( millis() - lastVersionCheck > VERSION_CHECK_INTERVAL ) ) {
            checkForUpdate();

            // Debug: Display what we loaded
            if ( updateAvailable ) {
                log_i( "[OTA] Update check complete: v%s url=%s", availableVersion.c_str(), downloadURL.c_str() );
            }

            // If an update is available, force icon redraw
            if ( updateAvailable && currentState == CLOCK ) {
                drawWifiIndicator();
                repaint=true;
            }

            // If an update is available and mode is AUTO
            if ( updateAvailable && otaInstallMode == 0 ) {
                log_i( "[OTA] Auto-update mode - starting update..." );
                performOTAUpdate();
            }
        }
    }
    if((simple || (currentState==CLOCK && preferGif)) && lastSec>=0 && !isUpdating) {
        if(!runningGif) runningGif=startGif(simple);
        if(!runningGif || !tickGif(millis(),gifChanged)) {
            stopGif();
            runningGif=false;
            if(simple) nextGif();
            else {preferGif=false;drawWeatherSection();}
            repaint=true;
            Serial.println("Clock GIF unavailable. Tap forecast to retry.");
        }
    }
    // Start the timer after any blocking weather fetch. Keep the sprite clean.
    if(faceJustInstalled){
        showFaceInstalled(installedFaceName);
        noticeStart=millis();
        repaint=true;
    }
    if(installedFaceName && millis()-noticeStart>=1800UL){
        installedFaceName=nullptr;
        repaint=true;
    }
    if(repaint){
        if(installedFaceName)presentBelowFaceNotice();
        else presentDisplay();
    }
    else if(gifChanged) presentGif();
    updateTouchRipple(isUpdating || currentState==CLOCK || currentState==SIMPLE_CLOCK ||
                      currentState==DATE_CLOCK || installedFaceName!=nullptr);
    delay( 4 );
}


//  --- EOF --- //
