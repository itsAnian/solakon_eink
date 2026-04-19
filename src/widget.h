#pragma once

#include <GxEPD2_213_B74.h>
#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>

// Good small options to try — swap the font name to experiment:
//
// Value/unit (larger):
//   u8g2_font_logisoso16_tf   — clean, 16px, great readability
//   u8g2_font_logisoso20_tf   — bigger
//   u8g2_font_fub14_tf        — bold, 14px
//   u8g2_font_helvB14_tf      — Helvetica bold 14px
//
// Label (smaller):
//   u8g2_font_profont10_mf    — tiny, very crisp, 10px
//   u8g2_font_tom_thumb_4x6_mf — extremely small, 6px
//   u8g2_font_5x8_mf          — 5x8 monospace
//   u8g2_font_helvR08_tf      — Helvetica regular 8px

static U8G2_FOR_ADAFRUIT_GFX u8g2;
static bool u8g2_initialized = false;

class Widget {
public:
    Widget(float value, const char* unit, const char* label,
        int x, int y, int w, int h)
        : _value(value)
        , _unit(unit)
        , _label(label)
        , _x(x)
        , _y(y)
        , _w(w)
        , _h(h)
    {
    }

    void draw(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const
    {
        if (!u8g2_initialized) {
            u8g2.begin(disp);
            u8g2_initialized = true;
        }
        drawBorder(disp);
        drawValueUnit();
        drawLabel();
    }

private:
    float _value;
    const char* _unit;
    const char* _label;
    int _x, _y, _w, _h;

    void drawBorder(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const
    {
        disp.fillRect(_x, _y, _w, _h, GxEPD_WHITE);
        disp.drawRect(_x, _y, _w, _h, GxEPD_BLACK);
    }

    void drawValueUnit() const
    {
        u8g2.setForegroundColor(GxEPD_BLACK);
        u8g2.setBackgroundColor(GxEPD_WHITE);
        u8g2.setFont(u8g2_font_helvB14_tf); // ← swap this to change value font

        char buf[24];
        dtostrf(_value, 4, 1, buf);
        strncat(buf, " ", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, _unit, sizeof(buf) - strlen(buf) - 1);

        u8g2.setCursor(_x + 3, _y + 20); // y is baseline for u8g2 fonts
        u8g2.print(buf);
    }

    void drawLabel() const
    {
        u8g2.setFont(u8g2_font_helvR08_tf); // ← swap this to change label font

        // Handle \n manually
        int cursorY = _y + 36;
        const char* p = _label;
        char line[32];
        int li = 0;

        while (*p) {
            if ((*p == '\\' && *(p + 1) == 'n') || *p == '\n') {
                line[li] = '\0';
                u8g2.setCursor(_x + 3, cursorY);
                u8g2.print(line);
                cursorY += 12;
                li = 0;
                if (*p == '\\')
                    p++;
            } else {
                if (li < 31)
                    line[li++] = *p;
            }
            p++;
        }
        if (li > 0) {
            line[li] = '\0';
            u8g2.setCursor(_x + 3, cursorY);
            u8g2.print(line);
        }
    }
};
