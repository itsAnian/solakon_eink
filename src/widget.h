#pragma once

#include <GxEPD2_BW.h>
#include <GxEPD2_213_B74.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>

// Mirrors the Rust Widget struct.
// Each widget occupies a rectangular cell on the e-ink display and renders:
//   - a border rectangle
//   - a value + unit line  (bold font, top area)
//   - a descriptive label  (regular font, bottom area)
class Widget {
public:
    Widget(float value, const char* unit, const char* label,
           int x, int y, int w, int h)
        : _value(value), _unit(unit), _label(label),
          _x(x), _y(y), _w(w), _h(h) {}

    void draw(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const {
        drawBorder(disp);
        drawValueUnit(disp);
        drawLabel(disp);
    }

private:
    float       _value;
    const char* _unit;
    const char* _label;
    int         _x, _y, _w, _h;

    void drawBorder(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const {
        // Fill cell white, then stroke a 1-pixel black border
        disp.fillRect(_x, _y, _w, _h, GxEPD_WHITE);
        disp.drawRect(_x, _y, _w, _h, GxEPD_BLACK);
    }

    void drawValueUnit(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const {
        disp.setFont(&FreeMonoBold9pt7b);
        disp.setTextColor(GxEPD_BLACK);
        disp.setTextWrap(false);

        char buf[24];
        // Show one decimal place; avoids float-to-string heap issues
        dtostrf(_value, 4, 1, buf);
        strncat(buf, " ", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, _unit, sizeof(buf) - strlen(buf) - 1);

        // Place in upper portion of the cell with a small margin
        disp.setCursor(_x + 3, _y + 14);
        disp.print(buf);
    }

    void drawLabel(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const {
        disp.setFont(&FreeMono9pt7b);
        disp.setTextColor(GxEPD_BLACK);
        disp.setTextWrap(true);

        // Place in lower portion of the cell
        disp.setCursor(_x + 3, _y + 32);

        // Handle embedded '\n' in label strings
        const char* p = _label;
        while (*p) {
            if (*p == '\\' && *(p + 1) == 'n') {
                disp.println();
                p += 2;
            } else {
                disp.write(*p++);
            }
        }
    }
};
