#include "Arduino.h"
#include "config.h"
#include "display_setup.h"
#include "modbus_client.h"
#include "widget.h"
#include "wifi_setup.h"
extern "C" {
#include "user_interface.h"
}
#include <U8g2_for_Adafruit_GFX.h>

void updateDisplay(ModbusData data, const char* error);
ModbusData data;
static int refreshCount = 0;

void setup()
{
    Serial.begin(115200);

    displayInit();
    displayClear();
}

void loop()
{
    if (!wifiSetup()) {
        updateDisplay(data, "WLAN fehlgeschlagen\nAusstecken - Einstecken - Warten");
    } else {
        if (readModbusData(data)) {
            updateDisplay(data, "");
        } else {
            updateDisplay(data, "Modbus fehlgeschlagen\nAusstecken - Einstecken - Warten");
        }
    }

    WiFi.disconnect(true);
    delay(1);
    WiFi.mode(WIFI_OFF);
    WiFi.forceSleepBegin();
    delay(1);

    wifi_set_sleep_type(LIGHT_SLEEP_T);

    delay(1800000);

    WiFi.forceSleepWake();
    delay(1);
    WiFi.mode(WIFI_STA);
}

void updateDisplay(ModbusData data, const char* error)
{
    GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp = getDisplay();

    disp.setRotation(1);

    uint16_t color = GxEPD_BLACK;
    if (strcmp(error, "") == 0) {
        int cellW = disp.width() / 2;
        int cellH = disp.height() / 2;
        const uint8_t* font_unit = u8g2_font_helvB14_tf;
        Point offset_value_unit = Point { 5, 20 };
        const uint8_t* font_text = u8g2_font_helvR08_tf;
        Point offset_text = Point { 11, 35 };
        Size size = Size { cellW, cellH };
        Serial.println("Display dimensions: " + String(disp.width()) + "x" + String(disp.height()));

        Widget widgets[2][2] = {
            {
                Widget(data.used, "kWh", font_unit, offset_value_unit, "Verbrauchter\nStrom", font_text, offset_text, color),
                Widget(data.battery, "%", font_unit, offset_value_unit, "Verbrastand\nSpeicher", font_text, offset_text, color),
            },
            {
                Widget(data.distributed, "kWh", font_unit, offset_value_unit, "In Stromnetz\nabgegeben", font_text, offset_text, color),
                Widget(data.pulled, "kWh", font_unit, offset_value_unit, "Aus Stromnetz\ngezogen", font_text, offset_text, color),
            },
        };

        for (int i = 0; i < 2; i++) {
            for (int ii = 0; ii < 2; ii++) {
                widgets[i][ii].setPoint({ cellW * ii, cellH * i });
                widgets[i][ii].setSize(size);
                widgets[i][ii].draw(disp);
            }
        }
    } else {
        Widget(-1, "ERROR:", u8g2_font_courB18_tf, Point { 10, 25 }, error, u8g2_font_t0_13b_tf, Point { 10, 45 }, color, Point { 0, 0 }, Size { disp.width(), disp.height() }).draw(disp);
    }

    if (refreshCount % 10 == 0) {
        disp.display(false);
    } else {
        disp.display(true);
    }

    refreshCount++;
    disp.hibernate();
}
