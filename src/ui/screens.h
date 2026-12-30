#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

// --- Layout helpers ---

// --- WiFi / startup screens ---
void showWifiConnectingScreen( String ssid );
void showWifiResultScreen( bool success );
void drawLoadingScreen(const char *message="Loading information");
void showBusy(const char *message);  // Next full frame removes this overlay.
void drawSyncOverlay( const String &msg, bool okButton );  // Modal overlay for SYNC feedback
void drawRegionalDstButton();   // Repaint only the DST toggle button (no fillScreen)
void clearSyncOverlay();        // Erase sync overlay and restore the content beneath it
void scanWifiNetworks();

// --- Touch calibration ---
void runTouchCalibration();

// --- Settings screens ---
void drawSettingsScreen();
void showFaceInstalled(const char *name);
void drawWatchFaces(int page,int selected,bool failed=false);
void drawWeatherScreen();
void drawCoordInputScreen();
void drawRegionalScreen();
void drawCountrySelection();
void drawCitySelection();
void drawLocationConfirm();
void drawCountryLookupConfirm();
void drawCityLookupConfirm();
void drawCustomCityInput();
void drawCustomCountryInput();
void drawFirmwareScreen();
void drawMenuColors();
void drawGraphicsScreen();
void drawInitialSetup();

// --- Keyboard ---
void drawKeyboardScreen();
void updateKeyboardText();
void handleKeyboardTouch( int x, int y );
