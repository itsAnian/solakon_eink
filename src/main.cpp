#include <Arduino.h>
#include "config.h"
#include "wifi_setup.h"
#include "modbus_client.h"
#include "widget.h"
#include "display_setup.h"

// Forward declarations
void updateDisplay(float generated, float soc, float houseIn, float gridIn);

void setup() {
    Serial.begin(115200);
    Serial.println("\n\nBooting...");

    displayInit();
    displayClear();

    Serial.println("Connecting to WiFi...");
    if (!wifiSetup()) {
        Serial.println("WiFi failed! Halting.");
        while (true) delay(1000);
    }
    Serial.println("WiFi connected.");
}

void loop() {
    ModbusData data;

    if (readModbusData(data)) {
        Serial.printf("Generated: %.2f kWh | SOC: %.0f%% | House: %.2f kWh | Grid: %.2f kWh\n",
                      data.generatedKwh, data.socPercent, data.houseKwh, data.gridKwh);
        updateDisplay(data.generatedKwh, data.socPercent, data.houseKwh, data.gridKwh);
    } else {
        Serial.println("Modbus read failed.");
    }

    // Poll every 30 seconds
    delay(30000);
}

void updateDisplay(float generated, float soc, float houseIn, float gridIn) {
    GxEPD2_BW<GxEPD2_213_B74, GxEPD2_213_B74::HEIGHT>& disp = getDisplay();

    disp.setRotation(1); // landscape
    disp.fillScreen(GxEPD_WHITE);

    int cellW = disp.width()  / 2;
    int cellH = disp.height() / 2;

    Widget widgets[2][2] = {
        {
            Widget(generated, "kWh", "Generierter\nStrom",    0,     0,     cellW, cellH),
            Widget(soc,       "%",   "Ladezustand\nSpeicher", cellW, 0,     cellW, cellH),
        },
        {
            Widget(houseIn,   "kWh", "Ins Haus\neingespeist", 0,     cellH, cellW, cellH),
            Widget(gridIn,    "kWh", "Ins Netz\neingespeist", cellW, cellH, cellW, cellH),
        },
    };

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            widgets[i][j].draw(disp);
        }
    }

    disp.display(false); // full refresh
}
