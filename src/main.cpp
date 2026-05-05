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

void updateDisplay(float generated, float soc, float houseIn, float gridIn);
ModbusData data;
static int refreshCount = 0;

void setup()
{
    Serial.begin(115200);
    Serial.println("\n\nBooting...");

    displayInit();
    displayClear();

    Serial.println("Connecting to WiFi...");
    if (!wifiSetup()) {
        Serial.println("WiFi failed! Halting.");
    }
    Serial.println("WiFi connected.");
}

void loop()
{
    if (readModbusData(data)) {
        Serial.printf("Verbraucht: %.2f kWh | Batterie: %.0f%% | Abgegeben: %.2f kWh | Gezogen: %.2f%% \n", data.used, data.battery, data.distributed, data.pulled);
        updateDisplay(data.used, data.battery, data.distributed, data.pulled);
    } else {
        Serial.println("Modbus read failed.");
    }

    Serial.println("Schalte WLAN ab und gehe in den Light Sleep...");

    WiFi.disconnect(true);
    delay(1);
    WiFi.mode(WIFI_OFF);
    WiFi.forceSleepBegin();
    delay(1);

    wifi_set_sleep_type(LIGHT_SLEEP_T);

    delay(1800000);

    Serial.println("\nAufgewacht! Starte WLAN neu...");
    WiFi.forceSleepWake();
    delay(1);
    WiFi.mode(WIFI_STA);

    if (!wifiSetup()) {
        Serial.println("WLAN Reconnect fehlgeschlagen!");
    } else {
        Serial.println("WLAN wieder verbunden. Nächste Runde!");
    }
}

void updateDisplay(float used, float battery, float distributed, float pulled)
{
    GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp = getDisplay();

    disp.setRotation(1);

    int cellW = disp.width() / 2;
    int cellH = disp.height() / 2;
    const uint8_t* font_unit = u8g2_font_helvB14_tf;
    Point offset_value_unit = Point { 5, 20 };
    const uint8_t* font_text = u8g2_font_helvR08_tf;
    Point offset_text = Point { 11, 35 };
    uint16_t color = GxEPD_BLACK;
    Size size = Size { cellW, cellH };
    Serial.println("Display dimensions: " + String(disp.width()) + "x" + String(disp.height()));

    Widget widgets[2][2] = {
        {
            Widget(used, "kWh", font_unit, offset_value_unit, "Verbrauchter\nStrom", font_text, offset_text, color),
            Widget(battery, "%", font_unit, offset_value_unit, "Verbrastand\nSpeicher", font_text, offset_text, color),
        },
        {
            Widget(distributed, "kWh", font_unit, offset_value_unit, "In Stromnetz\nabgegeben", font_text, offset_text, color),
            Widget(pulled, "kWh", font_unit, offset_value_unit, "Aus Stromnetz\ngezogen", font_text, offset_text, color),
        },
    };

    for (int i = 0; i < 2; i++) {
        for (int ii = 0; ii < 2; ii++) {
            widgets[i][ii].setPoint({ cellW * ii, cellH * i });
            widgets[i][ii].setSize(size);
            widgets[i][ii].draw(disp);
        }
    }

    if (refreshCount % 10 == 0) {
        Serial.println("Display: Full Refresh (Ghosting-Schutz)");
        disp.display(false);
    } else {
        Serial.println("Display: Partial Refresh");
        disp.display(true);
    }

    refreshCount++;
    disp.hibernate();
}
