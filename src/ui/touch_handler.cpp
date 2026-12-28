#include "settings_layout.h"
namespace SL=SettingsLayout;
extern const char *VERSION_CHECK_URL;

#include "../hal/touch_input.h"
#include "calendar_screen.h"
#include "wifi_layout.h"
#include <XPT2046_Touchscreen.h>

#include "touch_handler.h"
#include "theme.h"
#include "icons.h"
#include "clock_face.h"
#include "screens.h"
#include "../hal/backlight.h"

#include "../hal/led.h"

#include <WiFi.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <time.h>

#include "../util/constants.h"
#include "../data/app_state.h"
#include "../data/city_data.h"
#include "../data/nameday.h"
#include "../net/ota.h"
#include "../net/weather_api.h"

// ---------------------------------------------------------------------------
// Externs — all defined in main.cpp
// ---------------------------------------------------------------------------
#include "../ui/display_output.h"

extern bool       isWhiteTheme;
extern int        themeMode;
extern uint16_t   blueLight;
extern uint16_t   blueDark;
extern uint16_t   yellowLight;
extern uint16_t   yellowDark;

// Layout
extern int        countryOffset;
extern int        cityOffset;

// WiFi
extern const int  MAX_NETWORKS;
extern String     wifiSSIDs[];
extern int        wifiCount;
extern int        wifiOffset;
extern String     ssid;
extern String     password;
extern String     selectedSSID;
extern String     passwordBuffer;
extern bool       keyboardNumbers;
extern bool       keyboardShift;
extern bool       showPassword;

// Location / region
extern String     selectedCountry;
extern String     selectedCity;
extern String     selectedTimezone;
extern String     posixTZ;
extern String     lookupCountry;
extern String     lookupCity;
extern String     lookupTimezone;
extern int        lookupGmtOffset;
extern int        lookupDstOffset;
extern float      lat;
extern float      lon;
extern String     cityName;
extern String     countryName;
extern bool       regionAutoMode;
extern bool       manualDstActive;
extern RecentCity recentCities[];
extern int        recentCount;
extern String     customCityInput;
extern String     customCountryInput;
extern String     weatherCity;
extern String     timezoneName;

// Weather units
extern bool       weatherUnitF;
extern bool       weatherUnitMph;
extern bool       weatherUnitInHg;

// OTA / firmware
extern const char *FIRMWARE_VERSION;
extern String     availableVersion;
extern String     downloadURL;
extern bool       updateAvailable;
extern int        otaInstallMode;
extern bool       isUpdating;
extern int        updateProgress;
extern String     updateStatus;
extern unsigned long lastVersionCheck;

// Graphics / autodim
extern int        brightness;
extern bool       autoDimEnabled;
extern int        autoDimStart;
extern int        autoDimEnd;
extern int        autoDimLevel;
extern bool       invertColors;
extern bool       displayFlipped;
extern int        touchXMin;
extern int        touchXMax;
extern int        touchYMin;
extern int        touchYMax;
extern int        touchXMinF;
extern int        touchXMaxF;
extern int        touchYMinF;
extern int        touchYMaxF;
extern int        autoDimEditMode;
extern int        autoDimTempStart;
extern int        autoDimTempEnd;
extern int        autoDimTempLevel;

// Clock / time
extern bool       isDigitalClock;
extern bool       is12hFormat;
extern bool       showDigitalSeconds;
extern long       gmtOffset_sec;
extern int        daylightOffset_sec;
extern int        lastSec;
extern int        lastDay;
extern bool       forceClockRedraw;
extern unsigned long lastWeatherUpdate;

// Coordinate edit
extern String     coordLatBuffer;
extern String     coordLonBuffer;
extern bool       coordEditingLon;

// Lookup buffers
extern float      lookupLat;
extern float      lookupLon;

// NTP
extern const char *ntpServer;

// State / prefs
extern ScreenState currentState;
extern Preferences prefs;

// Forward declarations for functions that remain in main.cpp
void   applyLocation();
bool   getTimezoneForCity( String countryName, String city, String &timezone,
                           int &gmt, int &dst );
bool   lookupCountryGeonames( String countryName );
bool   lookupCityGeonames( String cityName, String countryHint );
String obfuscatePassword( const String &plain );
String syncRegion();
// ---------------------------------------------------------------------------
static void confirmManualLocation(){
    showBusy("Saving location");
    // Opening the city picker alone must not disable automatic sync.
    if(regionAutoMode){
        regionAutoMode=false;
        prefs.begin("sys",false);
        prefs.putBool("regionAuto",false);
        prefs.end();
    }
    applyLocation();
}

void handleTouch( int x, int y ) {
    switch ( currentState ) {
        case MONTH_CALENDAR:
            if(calendarBack(x,y)){
                currentState=CLOCK;
                lastSec=-1;
            }
            break;
        case CLOCK: {
            if(x>=155 && y>=160 && y<200){
                currentState=MONTH_CALENDAR;
                openCalendar();
                break;
            }
            // WiFi + update icon bounding box — jump directly to FIRMWARE screen (only when update icon is visible)
            if ( updateAvailable && x >= 295 && x <= 325 && y >= 10 && y <= 30 ) {
                currentState = FIRMWARE_SETTINGS;
                drawFirmwareScreen();

            }
            // Settings button
            else if ( x >= 270 && x <= 320 && y >= 200 && y <= 240 ) {
                currentState = SETTINGS;
                drawSettingsScreen();
            }
            // Touch on HH:MM area — toggle 12/24h format (digital mode only).
            // clockX=230, clockY=85, Font 7 height=48px → bbox y=61..109.
            else if ( isDigitalClock && x >= 160 && x <= 300 && y >= 20 && y < 120 ) {
                is12hFormat = !is12hFormat;
                prefs.begin( "sys", false );
                prefs.putBool( "12hFmt", is12hFormat );
                prefs.end();
                forceClockRedraw = true;
                struct tm ti;
                if ( getLocalTime( &ti ) ) {
                    updateHands( ti.tm_hour, ti.tm_min, ti.tm_sec );
                }

            }
            // Touch on seconds area — toggle seconds visibility (digital mode only).
            // secY≈138, DSEG7 15pt height=29px → bbox y=124..152; use generous hit region.
            else if ( isDigitalClock && x >= 160 && x <= 300 && y >= 120 && y <= 158 ) {
                showDigitalSeconds = !showDigitalSeconds;
                prefs.begin( "sys", false );
                prefs.putBool( "showSecs", showDigitalSeconds );
                prefs.end();
                forceClockRedraw = true;
                struct tm ti;
                if ( getLocalTime( &ti ) ) {
                    updateHands( ti.tm_hour, ti.tm_min, ti.tm_sec );
                }

            }
            break;
        }

        case SETTINGS: {
            if(SL::back.hit(x,y)){currentState=CLOCK;lastSec=-1;break;}
            for(int i=0;i<6;i++){
                if(!SL::tile(i).hit(x,y))continue;
                switch(i){
                    case 0: // WiFi Setup
                        currentState = WIFICONFIG;
                        scanWifiNetworks();
                        wifiOffset = 0;
                        drawInitialSetup();
                        break;

                    case 1: // Weather
                        currentState = WEATHERCONFIG;
                        drawWeatherScreen();
                        break;

                    case 2: // Regional
                        currentState = REGIONALCONFIG;
                        drawRegionalScreen();
                        break;

                    case 3: // Graphics
                        currentState = GRAPHICSCONFIG;
                        drawGraphicsScreen();
                        break;

                    case 4: // Firmware
                        currentState = FIRMWARE_SETTINGS;
                        drawFirmwareScreen();
                        break;

                    case 5: // Calibrate
                        runTouchCalibration();
                        TouchInput::flush();
                        drawSettingsScreen();
                        break;
                }
                break;
            }
            break;
        }

        case WIFICONFIG: {
            using namespace WifiUI;
            if (ssid.length() && nav(0).hit(x,y)) {
                currentState=SETTINGS;
                drawSettingsScreen();
            } else if (wifiOffset>0 && nav(1).hit(x,y)) {
                --wifiOffset;
                drawInitialSetup();
            } else if (wifiOffset+5<wifiCount && nav(2).hit(x,y)) {
                ++wifiOffset;
                drawInitialSetup();
            } else for(int r=0;r<6;r++) {
                if(!network(r).hit(x,y)) continue;
                if(r!=5 && wifiOffset+r>=wifiCount) break;
                selectedSSID=r==5?String(""):wifiSSIDs[wifiOffset+r];
                currentState=r==5?SSID_INPUT:KEYBOARD;
                passwordBuffer="";
                showPassword=keyboardNumbers=keyboardShift=false;
                drawKeyboardScreen();
                break;
            }
            break;
        }
        case SSID_INPUT:
        case KEYBOARD: {
            using namespace WifiUI;
            char c=keyAt(keyboardNumbers,x,y);
            if(c) {
                if(keyboardShift && !keyboardNumbers) c=toupper(c);
                passwordBuffer+=c;
                updateKeyboardText();
            } else if(currentState==KEYBOARD && visibility().hit(x,y)) {
                showPassword=!showPassword;
                drawKeyboardScreen();
            } else if(action(0).hit(x,y)) {
                if(!keyboardNumbers) keyboardShift=!keyboardShift;
                drawKeyboardScreen();
            } else if(action(1).hit(x,y)) {
                keyboardNumbers=!keyboardNumbers;
                drawKeyboardScreen();
            } else if(action(2).hit(x,y)) {
                if(passwordBuffer.length()) passwordBuffer.remove(passwordBuffer.length()-1);
                updateKeyboardText();
            } else if(action(3).hit(x,y)) {
                passwordBuffer="";
                showPassword=false;
                currentState=WIFICONFIG;
                drawInitialSetup();
            } else if(action(4).hit(x,y)) {
                if(currentState==SSID_INPUT) {
                    if(!passwordBuffer.length()) return;
                    selectedSSID=passwordBuffer;
                    passwordBuffer="";
                    showPassword=keyboardNumbers=keyboardShift=false;
                    currentState=KEYBOARD;
                    drawKeyboardScreen();

                    return;
                }
                showPassword=false;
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

                return;
            }

            break;
        }

        case WEATHERCONFIG: {
            bool *flags[]={&weatherUnitF,&weatherUnitMph,&weatherUnitInHg};
            const char *keys[]={"weatherUnitF","weatherUnitMph","weatherUnitInHg"};
            for(int i=0;i<6;i++){
                if(!SL::unit(i).hit(x,y))continue;
                bool selected=i%2;
                if(*flags[i/2]!=selected){
                    *flags[i/2]=selected;
                    prefs.begin("sys",false);
                    prefs.putBool(keys[i/2],selected);
                    prefs.end();
                    drawWeatherScreen();
                }
                break;
            }
            if(SL::coords.hit(x,y)){
                coordLatBuffer = String( lat, 4 );
                coordLonBuffer = String( lon, 4 );
                coordEditingLon = false;
                currentState = COORDSINPUT;
                drawCoordInputScreen();

                break;
            }

            // ===== BACK =====
            if ( SL::back.hit(x,y) ) {
                currentState = SETTINGS;
                drawSettingsScreen();
            }
            break;
        }
        case COORDSINPUT: {
            int by = 165;
            int bh = 35;
            int bw = 75;

            // ===== KEYBOARD - numbers mode =====
            const char *rows[] = {"1234567890", "!@#$%^&*(/", ")-_+=.,?"};
            for ( int r = 0; r < 3; r++ ) {
                int len = strlen( rows[ r ] );
                for ( int i = 0; i < len; i++ ) {
                    int btnX = i * 29 + 2;
                    int btnY = 65 + r * 30;
                    if ( x >= btnX && x <= btnX + 26 && y >= btnY && y <= btnY + 26 ) {
                        char ch = rows[ r ][ i ];
                        if ( !coordEditingLon ) {
                            coordLatBuffer += ch;
                        }
                        else {
                            coordLonBuffer += ch;
                        }
                        drawCoordInputScreen();
                        delay( 100 );
                        return;
                    }
                }
            }

            // ===== DEL =====
            if ( x >= 5 && x <= 5 + bw - 5 && y >= by && y <= by + bh ) {
                if ( !coordEditingLon ) {
                    if ( coordLatBuffer.length() > 0 ) {
                        coordLatBuffer.remove( coordLatBuffer.length() - 1 );
                    }
                }
                else {
                    if ( coordLonBuffer.length() > 0 ) {
                        coordLonBuffer.remove( coordLonBuffer.length() - 1 );
                    }
                }
                drawCoordInputScreen();
                delay( 100 );
                return;
            }

            // ===== LAT/LON TOGGLE =====
            if ( x >= bw + 5 && x <= bw + 5 + bw - 5 && y >= by && y <= by + bh ) {
                coordEditingLon = !coordEditingLon;
                drawCoordInputScreen();

                return;
            }

            // ===== SAVE =====
            if ( x >= 2 * bw + 5 && x <= 2 * bw + 5 + bw - 5 && y >= by && y <= by + bh ) {
                float newLat = coordLatBuffer.toFloat();
                float newLon = coordLonBuffer.toFloat();
                if ( newLat != 0.0 || newLon != 0.0 ) {
                    lat = newLat;
                    lon = newLon;
                    lookupLat = lat;
                    lookupLon = lon;
                    prefs.begin( "sys", false );
                    prefs.putFloat( "lat", lat );
                    prefs.putFloat( "lon", lon );
                    prefs.end();
                    lastWeatherUpdate = 0; // Force weather update with new coordinates
                    log_i( "[COORDS] Manual coordinates saved: %.4f, %.4f", lat, lon );
                }
                currentState = WEATHERCONFIG;
                drawWeatherScreen();

                return;
            }

            // ===== BACK =====
            if ( x >= 3 * bw + 5 && x <= 3 * bw + 5 + bw - 5 && y >= by && y <= by + bh ) {
                currentState = WEATHERCONFIG;
                drawWeatherScreen();

                return;
            }
            break;
        }
        case REGIONALCONFIG: {
            if(SL::mode(0).hit(x,y)||SL::mode(1).hit(x,y)){
                regionAutoMode=SL::mode(0).hit(x,y);
                prefs.begin( "sys", false );
                prefs.putBool( "regionAuto", regionAutoMode );
                prefs.end();
                drawRegionalScreen();
            }
            else if ( !regionAutoMode && SL::zone(0).hit(x,y) ) {
                gmtOffset_sec += 3600;
                if ( gmtOffset_sec > 50400 ) {
                    gmtOffset_sec = 50400;
                }
                daylightOffset_sec = 0;
                int effectiveOffsetP = gmtOffset_sec + ( manualDstActive ? 3600 : 0 );
                int posixOff = -( effectiveOffsetP / 3600 );
                posixTZ = "UTC" + String( posixOff );
                configTime( 0, 0, ntpServer );
                setenv( "TZ", posixTZ.c_str(), 1 );
                tzset();
                prefs.begin( "sys", false );
                prefs.putInt( "gmt", gmtOffset_sec );
                prefs.putInt( "dst", daylightOffset_sec );
                prefs.putBool( "manualDst", manualDstActive );
                prefs.putString( "posixTZ", posixTZ );
                prefs.end();
                drawRegionalScreen();

            }
            else if ( !regionAutoMode && SL::zone(1).hit(x,y) ) {
                gmtOffset_sec -= 3600;
                if ( gmtOffset_sec < -43200 ) {
                    gmtOffset_sec = -43200;
                }
                daylightOffset_sec = 0;
                int effectiveOffsetM = gmtOffset_sec + ( manualDstActive ? 3600 : 0 );
                int posixOff = -( effectiveOffsetM / 3600 );
                posixTZ = "UTC" + String( posixOff );
                configTime( 0, 0, ntpServer );
                setenv( "TZ", posixTZ.c_str(), 1 );
                tzset();
                prefs.begin( "sys", false );
                prefs.putInt( "gmt", gmtOffset_sec );
                prefs.putInt( "dst", daylightOffset_sec );
                prefs.putBool( "manualDst", manualDstActive );
                prefs.putString( "posixTZ", posixTZ );
                prefs.end();
                drawRegionalScreen();

            }
            else if ( !regionAutoMode && SL::dst.hit(x,y) ) {
                manualDstActive = !manualDstActive;
                int effectiveOffsetD = gmtOffset_sec + ( manualDstActive ? 3600 : 0 );
                int posixOff = -( effectiveOffsetD / 3600 );
                posixTZ = "UTC" + String( posixOff );
                configTime( 0, 0, ntpServer );
                setenv( "TZ", posixTZ.c_str(), 1 );
                tzset();
                prefs.begin( "sys", false );
                prefs.putBool( "manualDst", manualDstActive );
                prefs.putString( "posixTZ", posixTZ );
                prefs.end();
                drawRegionalDstButton();

            }
            else if ( SL::action.hit(x,y) ) {
                if ( regionAutoMode ) {
                    showBusy("Syncing location");
                    String syncErr = syncRegion();
                    if ( syncErr.isEmpty() ) {
                        drawSyncOverlay( "Sync complete!", false );
                        delay( 1500 );
                    }
                    else {
                        drawSyncOverlay( syncErr, true );
                        // Wait for OK tap
                        while ( true ) {
                            if ( TouchInput::rawPoint().z>0 ) {
                                TS_Point p = TouchInput::rawPoint();
                                int tx = constrain( map( p.x, touchXMin, touchXMax, 0, 320 ), 0, 319 );
                                int ty = constrain( map( p.y, touchYMin, touchYMax, 0, 240 ), 0, 239 );
                                if ( tx >= 110 && tx <= 210 && ty >= 134 && ty <= 158 ) {
                                    break;
                                }
                            }
                            delay( 50 );
                        }

                    }
                    TouchInput::flush();
                    clearSyncOverlay();
                    // Stay on REGIONALCONFIG — user must explicitly navigate away
                }
                else {
                    currentState = COUNTRYSELECT;
                    countryOffset = 0;
                    drawCountrySelection();
                }
            }
            else if ( SL::back.hit(x,y) ) {
                currentState = SETTINGS;
                drawSettingsScreen();
            }
            break;
        }

        case COUNTRYSELECT: {
            if ( x >= 258 && x <= 320 && y >= 45 && y <= 95 ) {
                if ( countryOffset > 0 ) {
                    countryOffset--;
                }
                drawCountrySelection();
            }
            else if ( x >= 258 && x <= 320 && y >= 180 && y <= 230 ) {
                if ( countryOffset + 5 < COUNTRIES_COUNT ) {
                    countryOffset++;
                }
                drawCountrySelection();
            }
            else if ( x >= 258 && x <= 320 && y >= 110 && y <= 160 ) {
                currentState = REGIONALCONFIG;
                drawRegionalScreen();
            }
            else if ( x < 258 && y >= 206 && y <= 70 + 6 * 30 ) {
                customCountryInput = "";
                currentState = CUSTOMCOUNTRYINPUT;
                keyboardNumbers = false;
                keyboardShift = false;
                drawCustomCountryInput();
            }
            else {
                for ( int i = countryOffset; i < countryOffset + 5 && i < COUNTRIES_COUNT; i++ ) {
                    int idx = i - countryOffset;
                    int yPos = 70 + idx * 30;
                    if ( x < 258 && y >= yPos-14 && y < yPos+16 ) {
                        uaRegion = -1;
                        selectedCountry = String( countries[ i ].name );
                        currentState = CITYSELECT;
                        cityOffset = 0;
                        drawCitySelection();
                        break;
                    }
                }
            }
            break;
        }

        case CITYSELECT: {
            const CityPage page=cityPage(selectedCountry);
            const int cityCount=page.count;
            if ( x >= 258 && x <= 320 && y >= 45 && y <= 95 ) {
                if ( cityOffset > 0 ) {
                    cityOffset = cityOffset>=5 ? cityOffset-5 : 0;
                }
                drawCitySelection();
            }
            else if ( x >= 258 && x <= 320 && y >= 180 && y <= 230 ) {
                if ( cityOffset + 5 < cityCount ) {
                    cityOffset+=5;
                }
                drawCitySelection();
            }
            else if ( x >= 258 && x <= 320 && y >= 110 && y <= 160 ) {
                if(selectedCountry=="Ukraine" && !page.regions) {
                    cityOffset=(uaRegion/5)*5;
                    uaRegion=-1;
                    drawCitySelection();
                    break;
                }
                currentState = COUNTRYSELECT;
                countryOffset = 0;
                drawCountrySelection();
            }
            else if ( x < 258 && y >= 206 && y <= 70 + 6 * 30 ) {
                customCityInput = "";
                currentState = CUSTOMCITYINPUT;
                keyboardNumbers = false;
                keyboardShift = false;
                drawCustomCityInput();
            }
            else {
                for ( int i = cityOffset; i < cityOffset + 5 && i < cityCount; i++ ) {
                    int idx = i - cityOffset;
                    int yPos = 70 + idx * 30;
                    if ( x < 258 && y >= yPos-14 && y < yPos+16 ) {
                        if(page.regions) {
                            uaRegion=i;
                            cityOffset=0;
                            drawCitySelection();
                        } else {
                            const CityEntry &entry=page.entries[i];
                            selectedCity=entry.name;
                            selectedTimezone=entry.timezone;
                            gmtOffset_sec=entry.gmtOffset;
                            daylightOffset_sec=entry.dstOffset;
                            currentState=LOCATIONCONFIRM;
                            drawLocationConfirm();
                        }
                        break;
                    }
                }
            }
            break;
        }

        case LOCATIONCONFIRM: {
            if ( SL::action.hit(x,y) ) {
                confirmManualLocation();
                currentState = CLOCK;
                lastSec = -1;
            }
            else if ( SL::back.hit(x,y) ) {
                currentState = CITYSELECT;
                drawCitySelection();
            }
            break;
        }

        case CUSTOMCITYINPUT: {
            if ( x >= 180 && x <= 250 && y >= 198 && y <= 233 ) {
                if ( customCityInput.length() > 0 ) {
                    showBusy("Finding city");
                    lookupCityGeonames( customCityInput, selectedCountry );
                    currentState = CITYLOOKUPCONFIRM;
                    drawCityLookupConfirm();
                }
                else {
                    drawCustomCityInput();
                }
                return;
            }

            // FIX: Selecting the correct character set by keyboardNumbers
            const char *rows[ 3 ];
            if ( keyboardNumbers ) {
                rows[ 0 ] = "1234567890";
                rows[ 1 ] = "!@#$%^&*(/";
                rows[ 2 ] = ")-_+=.,?";
            }
            else {
                rows[ 0 ] = "qwertyuiop";
                rows[ 1 ] = "asdfghjkl";
                rows[ 2 ] = "zxcvbnm";
            }

            for ( int r = 0; r < 3; r++ ) {
                for ( int i = 0; i < strlen( rows[ r ] ); i++ ) {
                    if ( x >= i * 29 && x <= i * 29 + 29 && y >= 80 + r * 30 && y <= 80 + r * 30 + 30 ) {
                        char ch = rows[ r ][ i ];
                        if ( keyboardShift && !keyboardNumbers ) {
                            ch = toupper( ch );
                        }
                        customCityInput += ch;
                        keyboardShift = false;
                        drawCustomCityInput();
                        return;
                    }
                }
            }
            if ( x >= 0 && x <= 318 && y >= 170 && y <= 195 ) {
                customCityInput += " ";
                drawCustomCityInput();
                return;
            }
            if ( x >= 250 && x <= 320 && y >= 198 && y <= 233 ) {
                customCityInput = "";
                currentState = CITYSELECT;
                cityOffset = 0;
                drawCitySelection();
                return;
            }
            if ( x >= 120 && x <= 180 && y >= 198 && y <= 233 ) {
                if ( customCityInput.length() > 0 ) {
                    customCityInput.remove( customCityInput.length() - 1 );
                    drawCustomCityInput();
                }
                return;
            }
            if ( x >= 60 && x <= 120 && y >= 198 && y <= 233 ) {
                keyboardNumbers = !keyboardNumbers;
                drawCustomCityInput();
                return;
            }
            if ( x >= 0 && x <= 60 && y >= 198 && y <= 233 ) {
                keyboardShift = !keyboardShift;
                drawCustomCityInput();
                return;
            }
            break;
        }

        case CUSTOMCOUNTRYINPUT: {
            if ( x >= 180 && x <= 250 && y >= 198 && y <= 233 ) {
                if ( customCountryInput.length() > 0 ) {
                    showBusy("Finding country");
                    lookupCountryGeonames( customCountryInput );
                    currentState = COUNTRYLOOKUPCONFIRM;
                    drawCountryLookupConfirm();
                }
                else {
                    drawCustomCountryInput();
                }
                return;
            }

            // FIX: Select correct character set based on keyboardNumbers
            const char *rows[ 3 ];
            if ( keyboardNumbers ) {
                rows[ 0 ] = "1234567890";
                rows[ 1 ] = "!@#$%^&*(/";
                rows[ 2 ] = ")-_+=.,?";
            }
            else {
                rows[ 0 ] = "qwertyuiop";
                rows[ 1 ] = "asdfghjkl";
                rows[ 2 ] = "zxcvbnm";
            }

            for ( int r = 0; r < 3; r++ ) {
                for ( int i = 0; i < strlen( rows[ r ] ); i++ ) {
                    if ( x >= i * 29 && x <= i * 29 + 29 && y >= 80 + r * 30 && y <= 80 + r * 30 + 30 ) {
                        char ch = rows[ r ][ i ];
                        if ( keyboardShift && !keyboardNumbers ) {
                            ch = toupper( ch );
                        }
                        customCountryInput += ch;
                        keyboardShift = false;
                        drawCustomCountryInput();
                        return;
                    }
                }
            }
            if ( x >= 0 && x <= 318 && y >= 170 && y <= 195 ) {
                customCountryInput += " ";
                drawCustomCountryInput();
                return;
            }
            if ( x >= 250 && x <= 320 && y >= 198 && y <= 233 ) {
                customCountryInput = "";
                currentState = COUNTRYSELECT;
                countryOffset = 0;
                drawCountrySelection();
                return;
            }
            if ( x >= 120 && x <= 180 && y >= 198 && y <= 233 ) {
                if ( customCountryInput.length() > 0 ) {
                    customCountryInput.remove( customCountryInput.length() - 1 );
                    drawCustomCountryInput();
                }
                return;
            }
            if ( x >= 60 && x <= 120 && y >= 198 && y <= 233 ) {
                keyboardNumbers = !keyboardNumbers;
                drawCustomCountryInput();
                return;
            }
            if ( x >= 0 && x <= 60 && y >= 198 && y <= 233 ) {
                keyboardShift = !keyboardShift;
                drawCustomCountryInput();
                return;
            }
            break;
        }

        case CITYLOOKUPCONFIRM: {
            if ( x >= 40 && x <= 145 && y >= 205 && y <= 235 ) {
                selectedCity = lookupCity;
                selectedTimezone = lookupTimezone;
                gmtOffset_sec = lookupGmtOffset;
                daylightOffset_sec = lookupDstOffset;
                confirmManualLocation();
                // applyLocation() resets lat/lon to 0.0 - restore coordinates from Nominatim lookup
                if ( lookupLat != 0.0 || lookupLon != 0.0 ) {
                    lat = lookupLat;
                    lon = lookupLon;
                    prefs.begin( "sys", false );
                    prefs.putFloat( "lat", lat );
                    prefs.putFloat( "lon", lon );
                    prefs.end();
                    log_d( "[LOOKUP] Restored coordinates: %.4f, %.4f", lat, lon );
                }
                currentState = CLOCK;
                lastSec = -1;
            }
            else if ( x >= 155 && x <= 260 && y >= 205 && y <= 235 ) {
                currentState = CITYSELECT;
                drawCitySelection();
            }
            break;
        }

        case COUNTRYLOOKUPCONFIRM: {
            if ( x >= 40 && x <= 145 && y >= 205 && y <= 235 ) {
                selectedCountry = lookupCountry;
                uaRegion = -1;
                currentState = CITYSELECT;
                cityOffset = 0;
                drawCitySelection();
            }
            else if ( x >= 155 && x <= 260 && y >= 205 && y <= 235 ) {
                currentState = COUNTRYSELECT;
                countryOffset = 0;
                drawCountrySelection();
            }
            break;
        }
        case FIRMWARE_SETTINGS: {
            // Back button (unified position matching other menus)
            if ( SL::back.hit(x,y) ) {
                currentState = SETTINGS;
                drawSettingsScreen();

                break;
            }

            for(int i=0;i<2;i++){
                if ( SL::installMode(i).hit(x,y) ) {
                    otaInstallMode = i;
                    prefs.begin( "sys", false );
                    prefs.putInt( "otaMode", otaInstallMode );
                    prefs.end();
                    log_i( "[OTA] Install mode changed to: %s", i == 0 ? "Auto" : "By user" );
                    drawFirmwareScreen();

                    break;
                }
            }

            // CHECK NOW / INSTALL button
            if ( SL::action.hit(x,y) && (updateAvailable || *VERSION_CHECK_URL) ) {
                if ( updateAvailable ) {
                    // INSTALL - always perform update (Manual mode no longer exists)
                    performOTAUpdate();
                }
                else {
                    // CHECK NOW
                    clearCanvas( TFT_BLACK );
                    tft.setTextColor( TFT_WHITE );
                    tft.setTextDatum( MC_DATUM );
                    tft.drawString( "CHECKING...", 160, 100, 2 );
                    presentDisplay();

                    checkForUpdate();

                    delay( 1000 );
                    drawFirmwareScreen();
                }

                break;
            }
            break;
        }

        case GRAPHICSCONFIG: {
            // ... (Theme code stays the same) ...
            if ( SL::theme(0).hit(x,y) ) {
                themeMode = THEME_DARK;
                isWhiteTheme = false;
                prefs.begin( "sys", false );
                prefs.putInt( "themeMode", themeMode );
                prefs.putBool( "theme", isWhiteTheme );
                prefs.end();
                clearCanvas( getBgColor() );
                drawGraphicsScreen();

                break;
            }
            if ( SL::theme(1).hit(x,y) ) {
                themeMode = THEME_WHITE;
                isWhiteTheme = true;
                prefs.begin( "sys", false );
                prefs.putInt( "themeMode", themeMode );
                prefs.putBool( "theme", isWhiteTheme );
                prefs.end();
                clearCanvas( getBgColor() );
                drawGraphicsScreen();

                break;
            }
            if ( SL::theme(2).hit(x,y) ) {
                themeMode = THEME_BLUE;
                prefs.begin( "sys", false );
                prefs.putInt( "themeMode", themeMode );
                prefs.end();
                fillGradientVertical( 0, 0, 320, 240, blueDark, blueLight );
                drawGraphicsScreen();

                break;
            }
            if ( SL::theme(3).hit(x,y) ) {
                themeMode = THEME_YELLOW;
                prefs.begin( "sys", false );
                prefs.putInt( "themeMode", themeMode );
                prefs.end();
                fillGradientVertical( 0, 0, 320, 240, yellowDark, yellowLight );
                drawGraphicsScreen();

                break;
            }

            // === NEW INVERT BUTTON ===
            if ( SL::theme(4).hit(x,y) ) {
                log_d( "[INVERT] Toggle: %s -> %s", invertColors ? "TRUE" : "FALSE", !invertColors ? "TRUE" : "FALSE" );
                invertColors = !invertColors;

                bool prefOpened = prefs.begin( "sys", false );
                if ( prefOpened ) {
                    size_t written = prefs.putBool( "invertColors", invertColors );
                    delay( 100 ); // Give extra time for the write to complete
                    prefs.end();

                    // VERIFY: Re-open and read back
                    prefs.begin( "sys", true ); // read-only
                    bool readBack = prefs.getBool( "invertColors", false );
                    prefs.end();
                    log_d( "[INVERT] Written: %u bytes, readback: %s, match: %d", ( unsigned )written, readBack ? "TRUE" : "FALSE", readBack == invertColors );
                }

                // Apply the same inversion setting as startup.
                // invertColors=false → panel.invertDisplay(false) = normal display
                // invertColors=true  → panel.invertDisplay(true)  = inverted display
                panel.invertDisplay( invertColors );
                log_d( "[INVERT] Display SW inverted: %s", invertColors ? "TRUE" : "FALSE" );

                drawGraphicsScreen();

                break;
            }

            // === NEW BRIGHTNESS CONTROL (COMPACT) ===
            if ( SL::slider.hit(x,y) ) {
                int newBrightness = map(constrain(x,100,260),100,260,0,255);
                brightness = constrain( newBrightness, BRIGHT_MIN, 255 );
                // Cap autoDimLevel so it never exceeds the new normal brightness
                int brightPct = brightness * 100 / 255;
                if ( autoDimLevel > brightPct ) {
                    autoDimLevel = brightPct;
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimLevel", autoDimLevel );
                    prefs.end();
                }
                // Throttle NVS writes to ≤1 per 500 ms — flash writes can stall the bus
                static unsigned long lastNVSSaveBright = 0;
                if ( millis() - lastNVSSaveBright > 500 ) {
                    prefs.begin( "sys", false );
                    prefs.putInt( "bright", brightness );
                    prefs.end();
                    lastNVSSaveBright = millis();
                }
                backlightSet( brightness );
                drawGraphicsScreen();
                break;
            }

            // === NEW ANALOG / DIGITAL TOGGLE ===
            if ( SL::toggle(0).hit(x,y) ) {
                isDigitalClock = !isDigitalClock;
                prefs.begin( "sys", false );
                prefs.putBool( "digiClock", isDigitalClock );
                prefs.end();
                drawGraphicsScreen();

                break;
            }

            // === ROTATE 180° TOGGLE ===
            if ( SL::toggle(1).hit(x,y) ) {
                displayFlipped = !displayFlipped;
                prefs.begin( "sys", false );
                prefs.putBool( "dispFlip", displayFlipped );
                prefs.end();
                // Load cal set for new orientation (defaults if never calibrated in that orientation)
                prefs.begin( "sys", true );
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
                prefs.end();
                panel.setRotation( displayFlipped ? 3 : 1 );
                clearCanvas( getBgColor() );
                drawGraphicsScreen();

                break;
            }

            // Back button
            if ( SL::back.hit(x,y) ) {
                currentState = SETTINGS;
                drawSettingsScreen();

                break;
            }

            if(SL::toggle(2).hit(x,y)){
                autoDimEnabled=!autoDimEnabled;
                prefs.begin( "sys", false );
                prefs.putBool( "autoDimEnabled", autoDimEnabled );
                prefs.end();
                drawGraphicsScreen();

                break;
            }
            if(autoDimEnabled){
                if ( SL::adjust(0,0).hit(x,y) ) {
                    autoDimStart = ( autoDimStart + 1 ) % 24;
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimStart", autoDimStart );
                    prefs.end();
                    drawGraphicsScreen();

                    break;
                }
                if ( SL::adjust(0,1).hit(x,y) ) {
                    autoDimStart = ( autoDimStart - 1 + 24 ) % 24;
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimStart", autoDimStart );
                    prefs.end();
                    drawGraphicsScreen();

                    break;
                }
                if ( SL::adjust(1,0).hit(x,y) ) {
                    autoDimEnd = ( autoDimEnd + 1 ) % 24;
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimEnd", autoDimEnd );
                    prefs.end();
                    drawGraphicsScreen();

                    break;
                }
                if ( SL::adjust(1,1).hit(x,y) ) {
                    autoDimEnd = ( autoDimEnd - 1 + 24 ) % 24;
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimEnd", autoDimEnd );
                    prefs.end();
                    drawGraphicsScreen();

                    break;
                }
                if ( SL::adjust(2,0).hit(x,y) ) {
                    int brightPct = brightness * 100 / 255;
                    // Snap up to next 5% grid point, then cap at normal brightness
                    int next = ( ( autoDimLevel / 5 ) + 1 ) * 5;
                    autoDimLevel = min( next, brightPct );
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimLevel", autoDimLevel );
                    prefs.end();
                    drawGraphicsScreen();

                    break;
                }
                if ( SL::adjust(2,1).hit(x,y) ) {
                    // Snap down to previous 5% grid point (floor), minimum 0
                    int prev = ( ( autoDimLevel - 1 ) / 5 ) * 5;
                    autoDimLevel = max( prev, 0 );
                    prefs.begin( "sys", false );
                    prefs.putInt( "autoDimLevel", autoDimLevel );
                    prefs.end();
                    drawGraphicsScreen();

                    break;
                }
            }
            break;
        }
    }
}
