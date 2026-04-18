#pragma once
#include <ESP8266WiFi.h>
#include "config.h"

inline bool wifiSetup() {
    WiFi.mode(WIFI_STA);

    // Scan before connecting to check signal strength
    // Serial.println("Scanning networks...");
    // int found = WiFi.scanNetworks();
    //
    // if (found == 0) {
    //     Serial.println("No networks found!");
    // } else {
    //     for (int i = 0; i < found; i++) {
    //         bool isTarget = WiFi.SSID(i) == WIFI_SSID;
    //         Serial.printf("  %s%-32s | Ch: %2d | RSSI: %4d dBm | Auth: %d%s\n",
    //             isTarget ? ">>> " : "    ",
    //             WiFi.SSID(i).c_str(),
    //             WiFi.channel(i),
    //             WiFi.RSSI(i),
    //             WiFi.encryptionType(i),
    //             isTarget ? " <<<" : ""
    //         );
    //     }
    // }
    //
    // // Interpret signal strength of our target network
    // int targetRSSI = -999;
    // for (int i = 0; i < found; i++) {
    //     if (WiFi.SSID(i) == WIFI_SSID) {
    //         targetRSSI = WiFi.RSSI(i);
    //         break;
    //     }
    // }
    //
    // if (targetRSSI == -999) {
    //     Serial.printf("Target network '%s' not found in scan!\n", WIFI_SSID);
    // } else {
    //     const char* quality;
    //     if      (targetRSSI >= -50) quality = "Excellent";
    //     else if (targetRSSI >= -60) quality = "Good";
    //     else if (targetRSSI >= -70) quality = "Fair";
    //     else if (targetRSSI >= -80) quality = "Weak";
    //     else                        quality = "Very weak - connection may be unstable";
    //
    //     Serial.printf("Target '%s': %d dBm — %s\n", WIFI_SSID, targetRSSI, quality);
    // }
    //
    // WiFi.scanDelete();

    // Connect
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting");
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        Serial.print('.');
        attempts++;
    }
    Serial.println();

    if (WiFi.status() != WL_CONNECTED) return false;

    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    return true;
}
