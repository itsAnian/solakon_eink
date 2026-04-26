#include "Arduino.h"
#include "config.h"
#include "display_setup.h"
#include "modbus_client.h"
#include "widget.h"
#include "wifi_setup.h"
extern "C" {
  #include "user_interface.h"
}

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
        while (true)
            delay(1000);
    }
    Serial.println("WiFi connected.");
}

void loop()
{
    if (readModbusData(data)) {
        // Serial.printf("Generated: %.2f kWh | Battery: %.0f%% | House: %.2f kWh | SOC: %.1f%% \n", data.generatedKwh, data.batteryPercent, data.houseKwh, data.socKwh);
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

    disp.setRotation(1); // landscape
    disp.fillScreen(GxEPD_WHITE);

    int cellW = disp.width() / 2;
    int cellH = disp.height() / 2;
    Serial.println("Display dimensions: " + String(disp.width()) + "x" + String(disp.height()));

    Widget widgets[2][2] = {
        {
            Widget(used, "kWh", "Verbrauchter\nStrom", 0, 0, cellW, cellH),
            Widget(battery, "%", "Ladezustand\nSpeicher", cellW, 0, cellW, cellH),
        },
        {
            Widget(distributed, "kWh", "In Stromnetz\nabgegeben", 0, cellH, cellW, cellH),
            Widget(pulled, "kWh", "Aus Stromnetz\ngezogen", cellW, cellH, cellW, cellH),
        },
    };

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            widgets[i][j].draw(disp);
        }
    }

    if (refreshCount % 10 == 0) {
        Serial.println("Display: Full Refresh (Ghosting-Schutz)");
        disp.display(false); // false = Full Refresh (mit Flackern)
    } else {
        Serial.println("Display: Partial Refresh");
        disp.display(true);  // true = Partial Refresh (lautlos, nur Änderungen)
    }

    refreshCount++;
    disp.hibernate();
}
