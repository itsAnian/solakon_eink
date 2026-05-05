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

struct Point {
    int x, y;
};

struct Size {
    int w, h;
};

class Widget {
public:
    Widget(
        float value,
        const char* unit,
        const uint8_t* font_unit,
        Point offset_value_unit,
        const char* text,
        const uint8_t* font_text,
        Point offset_text,
        uint16_t color,
        Point point = { 0, 0 },
        Size size = { 0, 0 })
        : _value(value)
        , _unit(unit)
        , _font_unit(font_unit)
        , _offset_value_unit(offset_value_unit)
        , _text(text)
        , _font_text(font_text)
        , _offset_text(offset_text)
        , _color(color)
        , _point(point)
        , _size(size)
    {
    }

    void setPoint(Point p) { _point = p; }
    void setSize(Size s) { _size = s; }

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
    const char* _text;
    const uint8_t* _font_unit;
    Point _offset_value_unit;
    const uint8_t* _font_text;
    Point _offset_text;
    uint16_t _color;
    Point _point;
    Size _size;

    void drawBorder(GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp) const
    {
        if (_color == GxEPD_BLACK) {
            disp.fillRect(_point.x, _point.y, _size.w, _size.h, GxEPD_WHITE);
            disp.drawRect(_point.x, _point.y, _size.w, _size.h, GxEPD_BLACK);
        } else {
            disp.fillRect(_point.x, _point.y, _size.w, _size.h, GxEPD_BLACK);
            disp.drawRect(_point.x, _point.y, _size.w, _size.h, GxEPD_WHITE);
        }
    }

    void drawValueUnit() const
    {
        if (_color == GxEPD_BLACK) {
            u8g2.setForegroundColor(GxEPD_BLACK);
            u8g2.setBackgroundColor(GxEPD_WHITE);
        } else {
            u8g2.setForegroundColor(GxEPD_WHITE);
            u8g2.setBackgroundColor(GxEPD_BLACK);
        }

        u8g2.setFont(_font_unit);

        char buf[24];
        dtostrf(_value, 4, 1, buf);
        strncat(buf, " ", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, _unit, sizeof(buf) - strlen(buf) - 1);

        u8g2.setCursor(_point.x + _offset_value_unit.x, _point.y + _offset_value_unit.y);
        u8g2.print(buf);
    }

    void drawLabel() const
    {
        u8g2.setFont(_font_text);

        int cursorY = _point.y + _offset_text.y;
        const char* p = _text;
        char line[32];
        int li = 0;

        while (*p) {
            if ((*p == '\\' && *(p + 1) == 'n') || *p == '\n') {
                line[li] = '\0';
                u8g2.setCursor(_point.x + _offset_text.x, cursorY);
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
            u8g2.setCursor(_point.x + _offset_text.x, cursorY);
            u8g2.print(line);
        }
    }
};
