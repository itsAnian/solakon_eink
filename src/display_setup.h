#pragma once

#include <GxEPD2_BW.h>
#include <GxEPD2_213_B74.h> // 2.13" 250x122 V2 – matches your original epd2in13_v2
#include <SPI.h>
#include "config.h"

// Singleton display instance
static GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>
    _display(GxEPD2_213_B74(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

inline void displayInit() {
    _display.init(115200);
    _display.setRotation(1); // landscape (250 wide, 122 tall)
}

inline void displayClear() {
    _display.clearScreen();
}

inline GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& getDisplay() {
    return _display;
}
