#pragma once

#include "config.h"
#include <Arduino.h>
#include <ModbusIP_ESP8266.h>

struct ModbusData {
    float generatedKwh = 0.0f; // 39603+39604
    float houseKwh = 0.0f; // 39615+39616
    float socKwh = 0.0f; // 39631+39632
    float batteryPercent = 0.0f; // 37632 / 37635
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
        // Give the connection time to establish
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
    uint16_t buf39603[2] = { 0 };
    uint16_t buf39615[2] = { 0 };
    uint16_t buf39631[2] = { 0 };
    uint16_t reg37632 = 0;
    uint16_t reg37635 = 0;

    uint16_t tid;

    tid = _mb.readHreg(serverIP, 39603, buf39603, 2);
    if (!modbusWait(tid)) {
        Serial.println("Modbus: timeout @ 39603");
        return false;
    }
    Serial.printf("  39603: [0]=%u [1]=%u\n", buf39603[0], buf39603[1]);

    tid = _mb.readHreg(serverIP, 39615, buf39615, 2);
    if (!modbusWait(tid)) {
        Serial.println("Modbus: timeout @ 39615");
        return false;
    }
    Serial.printf("  39615: [0]=%u [1]=%u\n", buf39615[0], buf39615[1]);

    tid = _mb.readHreg(serverIP, 39631, buf39631, 2);
    if (!modbusWait(tid)) {
        Serial.println("Modbus: timeout @ 39631");
        return false;
    }
    Serial.printf("  39631: [0]=%u [1]=%u\n", buf39631[0], buf39631[1]);

    tid = _mb.readHreg(serverIP, 37632, &reg37632, 1);
    if (!modbusWait(tid)) {
        Serial.println("Modbus: timeout @ 37632");
        return false;
    }
    Serial.printf("  37632: %u\n", reg37632);

    tid = _mb.readHreg(serverIP, 37635, &reg37635, 1);
    if (!modbusWait(tid)) {
        Serial.println("Modbus: timeout @ 37635");
        return false;
    }
    Serial.printf("  37635: %u\n", reg37635);

    out.generatedKwh = ((uint32_t)buf39603[0] << 16 | buf39603[1]) / 100.0f;
    out.houseKwh = ((uint32_t)buf39615[0] << 16 | buf39615[1]) / 100.0f;
    out.socKwh = ((uint32_t)buf39631[0] << 16 | buf39631[1]) / 100.0f;

    float remainWh = reg37632 * 0.1f;
    float designWh = reg37635 * 0.1f;
    out.batteryPercent = (designWh > 0.0f) ? (remainWh / designWh) * 100.0f : 0.0f;

    Serial.printf("Generated: %.2f kWh | House: %.2f kWh | SOC: %.2f kWh | Battery: %.1f%%\n",
        out.generatedKwh, out.houseKwh, out.socKwh, out.batteryPercent);

    return true;
}
