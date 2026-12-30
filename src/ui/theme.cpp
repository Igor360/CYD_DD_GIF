#include "theme.h"
#include "../data/app_state.h"
extern ScreenState currentState;
extern bool menuLight;
static bool onFace(){return currentState==CLOCK||currentState==DATE_CLOCK||currentState==SIMPLE_CLOCK;}
#include "../util/constants.h"

// ---------------------------------------------------------------------------
// Externs – defined in main.cpp
// ---------------------------------------------------------------------------
extern int      themeMode;
extern bool     isWhiteTheme;
extern uint16_t blueDark;
extern uint16_t blueLight;
extern uint16_t yellowDark;
extern uint16_t yellowLight;

// ---------------------------------------------------------------------------

uint16_t getBgColor() {
    if(!onFace())return menuLight?TFT_WHITE:TFT_BLACK;
    if ( themeMode == THEME_DARK ) {
        return isWhiteTheme ? TFT_WHITE : TFT_BLACK;
    }
    if ( themeMode == THEME_WHITE ) {
        return isWhiteTheme ? TFT_WHITE : TFT_BLACK;
    }
    if ( themeMode == THEME_BLUE ) {
        return blueDark;    // BLUE - dark background
    }
    if ( themeMode == THEME_YELLOW ) {
        return yellowDark;
    }
    return TFT_BLACK;
}

uint16_t getTextColor() {
    if(!onFace())return menuLight?TFT_BLACK:TFT_WHITE;
    if ( themeMode == THEME_DARK ) {
        return isWhiteTheme ? TFT_BLACK : TFT_WHITE;
    }
    if ( themeMode == THEME_WHITE ) {
        return isWhiteTheme ? TFT_BLACK : TFT_WHITE;
    }
    if ( themeMode == THEME_BLUE ) {
        return blueLight;    // BLUE - light text
    }
    if ( themeMode == THEME_YELLOW ) {
        return TFT_BLACK;     // Contrast against the yellow dashboard gradient
    }
    return TFT_WHITE;
}

uint16_t getSecHandColor() {
    if ( themeMode == THEME_BLUE ) {
        return yellowLight;    // Second hand in blue theme = yellow
    }
    if ( themeMode == THEME_YELLOW ) {
        return blueLight;    // Second hand in yellow theme = blue
    }
    return isWhiteTheme ? TFT_RED : TFT_YELLOW;
}
