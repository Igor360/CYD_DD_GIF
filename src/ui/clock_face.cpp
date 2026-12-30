#include "forecast_art.h"
#include "../net/week_data.h"
#include "clock_face.h"
#include <math.h>
#include "theme.h"
#include "icons.h"

#include <TFT_eSPI.h>
#include "DSEG7Bold15pt7b.h"
#include <time.h>

#include "../data/app_state.h"
#include "../data/nameday.h"
#include "../net/holidays.h"
#include "../util/moon.h"
#include "../util/constants.h"
#include "../net/weather_api.h"

// ---------------------------------------------------------------------------
// Externs – defined in main.cpp
// ---------------------------------------------------------------------------
#include "../ui/display_output.h"

// Clock layout
extern const int clockX;
extern const int clockY;
extern const int radius;
extern int       lastHour;
extern int       lastMin;
extern int       lastSec;
extern bool      forceClockRedraw;

// Display/format state
extern bool isDigitalClock;
extern bool is12hFormat;
extern bool showDigitalSeconds;
extern ScreenState currentState;
extern bool isWhiteTheme;
extern int  themeMode;

// City/region
extern String cityName;
extern String selectedCountry;

// Weather data
extern bool  initialWeatherFetched;
extern int   weatherCode;
extern float currentTemp;
extern int   currentHumidity;
extern float currentWindSpeed;
extern int   currentWindDirection;
extern int   currentPressure;
extern bool  weatherUnitF;
extern bool  weatherUnitMph;
extern bool  weatherUnitInHg;
extern String sunriseTime;
extern String sunsetTime;

extern int    moonPhaseVal;

// Bitmap icons (defined in main.cpp)
extern const unsigned char icon_sunrise[];
extern const unsigned char icon_sunset[];

// DEGTORAD
static constexpr float DEGTORAD_CF = ( float )( PI / 180.0 );

// ---------------------------------------------------------------------------
// The clock shares the landscape renderer’s off-screen canvas.
// ---------------------------------------------------------------------------
void drawClockStatic() {
    if ( isDigitalClock ) {
        return;    // Nothing to draw in digital mode
    }

    // Draw minute and hour tick marks
    for ( int i = 0; i < 60; i++ ) {
        float ang = ( i * 6 - 90 ) * DEGTORAD_CF;
        int r1 = ( i % 5 == 0 ) ? ( radius - 10 ) : ( radius - 5 );
        uint16_t color;
        if ( i % 5 == 0 ) {
            color = getTextColor();
        }
        else {
            color = ( themeMode == THEME_YELLOW ) ? 0x0010 : TFT_DARKGREY;
        }
        tft.drawLine( clockX + cos( ang ) * radius, clockY + sin( ang ) * radius, clockX + cos( ang ) * r1, clockY + sin( ang ) * r1, color );
    }

    // Draw numbers 1-12
    tft.setTextColor( getTextColor() );
    tft.setTextDatum( MC_DATUM );
    tft.setFreeFont( &FreeSans9pt7b );

    for ( int h = 1; h <= 12; h++ ) {
        float angle = ( h * 30 - 90 ) * DEGTORAD_CF;
        int x = clockX + cos( angle ) * ( radius - 22 );
        int y = clockY + sin( angle ) * ( radius - 22 );
        tft.drawString( String( h ), x, y );
    }
}

void drawClockFace() {
    clearCanvas( getBgColor() );
    if ( !isDigitalClock ) {
        tft.drawCircle( clockX, clockY, radius + 2, getTextColor() );
        drawClockStatic();
    }
    forceClockRedraw = true;
}

static uint16_t dashboardMuted(){return isWhiteTheme?0x4a69:0xb596;}
static uint16_t dashboardRule(){return isWhiteTheme?0xbdf7:0x4208;}

void drawDateAndWeek(const struct tm *ti){
    const uint16_t bg=getBgColor();
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.fillRect(155,160,165,80,bg);
    char line[32];
    strftime(line,sizeof line,"%d %b %Y",ti);
    tft.setTextColor(getTextColor(),bg);
    tft.drawString(line,clockX,173,2);
    strftime(line,sizeof line,"%a  /  Week %V",ti);
    tft.setTextColor(dashboardMuted(),bg);
    tft.drawString(line,clockX,192,2);
    if(cityName.length()){
        String label=cityName;
        int font=tft.textWidth(label,2)>112?1:2;
        if(tft.textWidth(label,font)>112)label=label.substring(0,15)+"...";
        tft.setTextColor(getTextColor(),bg);
        tft.drawString(label,clockX,218,font);
    }
}

void drawDigitalClock( int h, int m, int s ) {
    uint16_t clockColor = getTextColor();
    uint16_t bgColor = getBgColor();

    if ( themeMode == THEME_BLUE ) {
        clockColor = TFT_WHITE;
    }
    if ( themeMode == THEME_YELLOW ) {
        clockColor = TFT_BLACK;
    }

    int displayH = h;
    bool isPM = false;

    if ( is12hFormat ) {
        if ( displayH >= 12 ) {
            isPM = true;
            if ( displayH > 12 ) {
                displayH -= 12;
            }
        }
        else {
            if ( displayH == 0 ) {
                displayH = 12;
            }
        }
    }

    char timeStr[ 6 ];
    if ( is12hFormat ) {
        sprintf( timeStr, "%d:%02d", displayH, m );   // no leading zero in 12h
    }
    else {
        sprintf( timeStr, "%02d:%02d", displayH, m ); // leading zero in 24h
    }

    // Compute font 7 metrics once — used for layout of all elements below.
    int fh7      = tft.fontHeight( 7 );
    int maxTimeW = tft.textWidth( "12:59", 7 );

    tft.setTextDatum( MC_DATUM );
    tft.setTextColor( clockColor, bgColor );

    // Redraw HH:MM only when the string changes (or a full redraw is forced).
    static char prevTimeStr[ 6 ] = "";
    if ( forceClockRedraw || strcmp( timeStr, prevTimeStr ) != 0 ) {
        tft.fillRect( clockX - maxTimeW / 2, clockY - fh7 / 2, maxTimeW, fh7, bgColor );
        tft.drawString( timeStr, clockX, clockY, 7 );
        strncpy( prevTimeStr, timeStr, sizeof( prevTimeStr ) );
    }

    // Seconds in DSEG7 Bold 15pt (GFX free font) — only when showDigitalSeconds is true.
    // TFT_eSPI renders GFX font glyphs pixel-by-pixel, so setTextColor(fg, bg) fills
    // the background per-glyph — no separate fillRect needed, no blank-frame flicker.
    tft.setFreeFont( &DSEG7Bold15pt7b );
    int secFontH = tft.fontHeight();
    // Centre seconds exactly between the bottom of HH:MM and the top of the date line
    // (date drawn at y=175, font 2, 16px → top of date = 175 - fontHeight(2)/2).
    int bottomHHMM = clockY + fh7 / 2;
    int topDate    = 175 - tft.fontHeight( 2 ) / 2;
    int secY       = ( bottomHHMM + topDate ) / 2;
    if ( showDigitalSeconds ) {
        char secStr[ 3 ];
        sprintf( secStr, "%02d", s );
        if(currentState==CLOCK){
            tft.setTextColor(clockColor,bgColor);
            tft.drawFastHLine(clockX-58,secY,26,dashboardRule());
            tft.drawFastHLine(clockX+32,secY,26,dashboardRule());
        }else tft.setTextColor(getSecHandColor(),bgColor);
        tft.drawString( secStr, clockX, secY );
    }
    else if ( forceClockRedraw ) {
        // Clear the seconds area when hidden (only needed on forced redraws —
        // per-glyph bg fill keeps it clean during normal second ticks).
        int secW = currentState==CLOCK?120:tft.textWidth("00");
        tft.fillRect( clockX - secW / 2, secY - secFontH / 2, secW, secFontH, bgColor );
    }
    tft.setTextFont( 0 );  // clear free font, restore default

    // A 12 px label fits in the margin beside the widest 140 px time.
    static int previousPeriod=-1;
    const int period=is12hFormat?(isPM?1:0):-1;
    if(forceClockRedraw || period!=previousPeriod){
        const int left=clockX+maxTimeW/2;
        const int y=clockY+fh7/2-7;
        tft.fillRect(left,y-6,tft.width()-left,12,bgColor);
        if(is12hFormat){
            tft.setTextColor(clockColor,bgColor);
            tft.drawString(isPM?"PM":"AM",(left+tft.width())/2,y,1);
        }
        previousPeriod=period;
    }

    forceClockRedraw = false;   // consumed — reset so guards fire only on real changes
}

void updateHands( int h, int m, int s ) {
    if ( isDigitalClock ) {
        drawDigitalClock( h, m, s );
        return;
    }


    uint16_t bgColor       = getBgColor();
    uint16_t mainHandColor = getTextColor();
    uint16_t secColor      = currentState==CLOCK?mainHandColor:getSecHandColor();

    // ── Render full clock face into sprite then push in one write (no flicker) ──
    tft.fillRect(clockX-radius-3, clockY-radius-3, 2*(radius+3), 2*(radius+3), bgColor);

    // Outer border circle
    tft.drawCircle( clockX, clockY, radius + 2, mainHandColor );

    // Tick marks
    for ( int i = 0; i < 60; i++ ) {
        float    ang   = ( i * 6 - 90 ) * DEGTORAD_CF;
        int      r1    = ( i % 5 == 0 ) ? ( radius - 10 ) : ( radius - 5 );
        uint16_t tkcol = ( i % 5 == 0 )
                         ? mainHandColor
                         : ( ( themeMode == THEME_YELLOW ) ? ( uint16_t )0x0010 : ( uint16_t )TFT_DARKGREY );
        tft.drawLine(
            clockX + ( int )( cos( ang ) * radius ), clockY + ( int )( sin( ang ) * radius ),
            clockX + ( int )( cos( ang ) * r1     ), clockY + ( int )( sin( ang ) * r1     ),
            tkcol );
    }

    // Hour numerals
    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextDatum( MC_DATUM );
    tft.setTextColor( mainHandColor );
    for ( int n = 1; n <= 12; n++ ) {
        float ang = ( n * 30 - 90 ) * DEGTORAD_CF;
        tft.drawString( String( n ),
                                clockX + ( int )( cos( ang ) * ( radius - 22 ) ),
                                clockY + ( int )( sin( ang ) * ( radius - 22 ) ) );
    }
    tft.setFreeFont( NULL );

    // Hands
    float hA = ( ( h % 12 ) + ( m / 60.0f ) ) * 30.0f - 90.0f;
    float mA = m * 6.0f  - 90.0f;
    float sA = s * 6.0f  - 90.0f;

    tft.drawLine( clockX, clockY,
                          clockX + ( int )( cos( hA * DEGTORAD_CF ) * ( radius - 35 ) ),
                          clockY + ( int )( sin( hA * DEGTORAD_CF ) * ( radius - 35 ) ),
                          mainHandColor );
    tft.drawLine( clockX, clockY,
                          clockX + ( int )( cos( mA * DEGTORAD_CF ) * ( radius - 20 ) ),
                          clockY + ( int )( sin( mA * DEGTORAD_CF ) * ( radius - 20 ) ),
                          mainHandColor );
    tft.drawLine( clockX, clockY,
                          clockX + ( int )( cos( sA * DEGTORAD_CF ) * ( radius - 14 ) ),
                          clockY + ( int )( sin( sA * DEGTORAD_CF ) * ( radius - 14 ) ),
                          secColor );
    tft.fillCircle( clockX, clockY, 3, TFT_LIGHTGREY );


}

void drawWeatherSection() {
    uint16_t bg = getBgColor();
    uint16_t txt = getTextColor();
    const uint16_t txtContrast=txt;
    tft.setTextSize(1);
    tft.fillRect(0,0,155,240,bg);

    if ( !initialWeatherFetched ) {
        tft.setTextColor( txt, bg );
        tft.setTextDatum( MC_DATUM );
        tft.drawString( "Loading...", 75, 120 );
        return;
    }

    // --- 1. Current temperature with icon ---
    const bool light=bg==TFT_WHITE || txt==TFT_BLACK;
    ForecastArt::icon(weatherCode,false,3,12,2,bg,light);
    tft.setTextDatum( TL_DATUM );
    tft.setTextColor( txtContrast, bg );
    tft.setFreeFont( &FreeSansBold18pt7b );

    int dispTemp=ForecastArt::temperature(currentTemp,weatherUnitF);
    String unit = weatherUnitF ? "F" : "C";
    String tempStr = String(dispTemp);
    tft.drawString( tempStr, 45, 15 );

    int tempWidth = tft.textWidth( tempStr );
    drawDegreeCircle( 45 + tempWidth + 5, 20, 3, txtContrast );
    tft.drawString( unit, 45 + tempWidth + 12, 15 );

    tft.setFreeFont( &FreeSans9pt7b );
    tft.setTextColor( txt, bg );
    tft.drawString( ForecastArt::brief(weatherCode), 45, 48 );

    tft.setFreeFont( NULL );
    tft.setTextColor( txt, bg );
    tft.setTextColor(dashboardMuted(),bg);
    tft.setCursor(5,73);
    tft.printf("RH %d%%",currentHumidity);
    tft.setCursor(76,73);
    if(weatherUnitInHg)tft.printf("%.2f inHg",currentPressure*0.02953f);
    else tft.printf("%d hPa",currentPressure);
    tft.setCursor(5,86);
    tft.printf("Wind %.1f %s %s",currentWindSpeed*(weatherUnitMph?0.621371:1.0),
               weatherUnitMph?"mph":"km/h",getWindDir(currentWindDirection).c_str());
    for(int i=0;i<2;i++){
        int x=5+76*i;
        tft.drawBitmap(x,98,i?icon_sunset:icon_sunrise,16,16,dashboardMuted());
        tft.setCursor(x+19,102);
        tft.setTextColor(txt,bg);
        tft.print(i?sunsetTime:sunriseTime);
    }
    tft.drawFastHLine(5,120,145,dashboardRule());

    // --- 2. Forecast ---
    tft.setTextColor( txt, bg );
    tft.setFreeFont( NULL );
    // Use the exact same dated records, icons and rounding as the week list.
    tft.setTextDatum(TL_DATUM);
    if(weekly.ready){
        for(int i=0;i<2;i++){
            const auto &d=weekly.days[i+1];
            int y=124+37*i;
            ForecastArt::icon(d.code,false,6,y+6,1,bg,light);
            tft.setTextColor(txt,bg);
            String day=String(ForecastArt::weekday(d.date))+" "+atoi(d.date+8);
            tft.drawString(day+"  "+ForecastArt::brief(d.code),32,y,2);
            tft.setTextColor(txtContrast,bg);
            String range=String(ForecastArt::temperature(d.low,weatherUnitF))+" / "+
                         ForecastArt::temperature(d.high,weatherUnitF)+" "+unit;
            tft.drawString(range,32,y+16,2);
        }
    }else tft.drawString("Forecast unavailable",5,146,1);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(txt,bg);
    tft.drawFastHLine( 5, 200, 145, dashboardRule() );

    // --- 3. Moon phase ---
    struct tm ti;
    if ( getLocalTime( &ti ) ) {
        int phase = getMoonPhase( ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday );
        moonPhaseVal = phase;

        tft.setTextColor( txt, bg );
        tft.setFreeFont( NULL );
        tft.drawString( "Moon Phase:", 5, 210 );

        tft.drawString(moonName(phase),5,222);
        int mx = 120;
        int my = 222;
        int r = 13;
        drawMoonPhaseIcon( mx, my, r, phase, txt, bg );

        log_d( "[MOON] Phase: %d | Date: %d-%d-%d", phase, ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday );
    }
}

void drawDateClock(const struct tm &ti,bool withEvent) {
    const uint16_t bg=getBgColor(), fg=themeMode==THEME_YELLOW?TFT_BLACK:getTextColor();
    clearCanvas(bg);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(fg,bg);
    char label[40];
    if(isDigitalClock){
        strftime(label,sizeof(label),is12hFormat?"%I:%M":"%H:%M",&ti);
        if(tft.textWidth(label,7)<=155)tft.setTextSize(2);
        tft.drawString(label,160,76,7);
        tft.setTextSize(1);
        if(showDigitalSeconds || is12hFormat){
            const char *format=showDigitalSeconds?(is12hFormat?"%S  %p":"%S"):"%p";
            strftime(label,sizeof(label),format,&ti);
            tft.drawString(label,160,145,4);
        }
    }else{
        auto stroke=[](float step,int from,int to,int width,uint16_t color){
            float a=step*0.104719755f;
            float dx=sinf(a),dy=-cosf(a);
            for(int i=-width;i<=width;i++){
                tft.drawLine(160+dx*from-dy*i,88+dy*from+dx*i,
                             160+dx*to-dy*i,88+dy*to+dx*i,color);
            }
        };
        for(int j=0;j<60;j++)stroke(j,j%5?78:71,81,j%5?0:1,fg);
        stroke((ti.tm_hour%12)*5+ti.tm_min/12.f,0,43,2,fg);
        stroke(ti.tm_min+ti.tm_sec/60.f,0,65,1,fg);
        stroke(ti.tm_sec,-10,68,0,getSecHandColor());
        tft.fillCircle(160,88,4,fg);
    }
    if(withEvent){
        strftime(label,sizeof(label),"%a, %d %b %Y",&ti);
        tft.drawString(label,160,190,4);
        return;
    }
    strftime(label,sizeof(label),"%A",&ti);
    tft.drawString(label,160,191,4);
    strftime(label,sizeof(label),"%d %B %Y",&ti);
    tft.drawString(label,160,220,2);
}
