#pragma once
#include "config.h"
#include <Arduino.h>
#include <ModbusIP_ESP8266.h>

struct ModbusData {
    float used = 0.0f; // 39631 + 39632 (Total load power today)
    float battery = 0.0f; // 37612         (BMS1 SoC)
    float distributed = 0.0f; // 39615 + 39616 (Today's total feeder power)
    float pulled = 0.0f; // 39619 + 39620 (Today's total electricity consumption)
};

static ModbusIP _mb;
static bool _mbInitialized = false;

static bool modbusWait(uint16_t tid, unsigned long timeoutMs = 3000)
{
    unsigned long t = millis();
    while (_mb.isTransaction(tid)) {
        _mb.task();
        delay(10);
        if (millis() - t > timeoutMs)
            return false;
    }
    return true;
}
// Diese Funktion fängt Modbus-Fehler ab und druckt sie aus
static bool mbErrorCallback(Modbus::ResultCode event, uint16_t transactionId, void* data)
{
    if (event != Modbus::EX_SUCCESS) {
        Serial.printf("--> Modbus Fehler: 0x%02X bei Transaktion %d\n", event, transactionId);
    }
    return true;
}

inline bool readModbusData(ModbusData& out)
{
    if (!_mbInitialized) {
        _mb.client();
        _mbInitialized = true;
    }

    IPAddress serverIP;
    if (!serverIP.fromString(MODBUS_SERVER_IP)) {
        Serial.println("Modbus: invalid IP");
        return false;
    }

    if (!_mb.isConnected(serverIP)) {
        Serial.println("Modbus: connecting...");
        if (!_mb.connect(serverIP, MODBUS_SERVER_PORT)) {
            Serial.println("Modbus: connection failed");
            return false;
        }
        unsigned long t = millis();
        while (!_mb.isConnected(serverIP) && millis() - t < 3000) {
            _mb.task();
            delay(10);
        }
        if (!_mb.isConnected(serverIP)) {
            Serial.println("Modbus: could not establish connection");
            return false;
        }
        Serial.println("Modbus: connected");
    }

    // Buffers — must stay alive until transaction completes
    uint16_t bufUsed[2] = { 0 };
    uint16_t bufDistributed[2] = { 0 };
    uint16_t bufPulled[2] = { 0 };
    uint16_t regBattery = 0;

    uint16_t tid;

    Serial.println("Frage Used ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 39603, bufUsed, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Used");
    }
    delay(500); // 500ms Pause für den WLAN-Stick

    Serial.println("Frage Battery ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 37612, &regBattery, 1, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Battery");
    }
    delay(500);

    Serial.println("Frage Distributed ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 39615, bufDistributed, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Distributed");
    }
    delay(500);

    Serial.println("Frage Pulled ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 39619, bufPulled, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Pulled");
    }
    delay(500);

    // 3. Korrekte Bit-Verschiebung: High Word (Index 0) << 16 | Low Word (Index 1)
    Serial.printf("bufUsed:%u %u\n", bufUsed[0], bufUsed[1]);
    uint32_t rawUsed = ((uint32_t)bufUsed[0] << 16) | bufUsed[1];
    Serial.printf("bufDistributed:%u %u\n", bufDistributed[0], bufDistributed[1]);
    uint32_t rawDistributed = ((uint32_t)bufDistributed[0] << 16) | bufDistributed[1];
    Serial.printf("bufPulled:%u %u\n", bufPulled[0], bufPulled[1]);
    uint32_t rawPulled = ((uint32_t)bufPulled[0] << 16) | bufPulled[1];

    Serial.printf("  raw used:        %u\n", rawUsed);
    Serial.printf("  raw distributed: %u\n", rawDistributed);
    Serial.printf("  raw pulled:      %u\n", rawPulled);
    Serial.printf("  raw battery:     %u\n", regBattery);

    rawUsed = rawUsed - rawDistributed;

    // Assemble results — U32 registers: factor 100 -> kWh
    out.used = rawUsed / 100.0f;
    out.distributed = rawDistributed / 100.0f;
    out.pulled = rawPulled / 100.0f;
    out.battery = (float)regBattery; // factor 1 -> % [cite: 25]

    return true;
}
