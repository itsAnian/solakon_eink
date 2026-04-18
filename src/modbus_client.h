#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include "config.h"

struct ModbusData {
    float generatedKwh = 0.0f;
    float socPercent   = 0.0f;
    float houseKwh     = 0.0f;
    float gridKwh      = 0.0f;
};

// Builds a Modbus TCP Read Holding Registers request (function code 0x03).
// Returns number of bytes written into `buf`.
static int buildReadHoldingRegs(uint8_t* buf, uint16_t transactionId,
                                  uint8_t unitId, uint16_t startReg, uint16_t count) {
    buf[0] = (transactionId >> 8) & 0xFF; // Transaction ID high
    buf[1] =  transactionId       & 0xFF; // Transaction ID low
    buf[2] = 0x00;                         // Protocol ID high (always 0)
    buf[3] = 0x00;                         // Protocol ID low  (always 0)
    buf[4] = 0x00;                         // Length high
    buf[5] = 0x06;                         // Length low  (6 bytes follow)
    buf[6] = unitId;                       // Unit identifier
    buf[7] = 0x03;                         // Function code: Read Holding Registers
    buf[8] = (startReg >> 8) & 0xFF;      // Start address high
    buf[9] =  startReg       & 0xFF;      // Start address low
    buf[10] = (count >> 8) & 0xFF;         // Quantity high
    buf[11] =  count       & 0xFF;         // Quantity low
    return 12;
}

// Reads `count` holding registers starting at `startReg` into `regs`.
// Returns true on success.
static bool readHoldingRegisters(WiFiClient& client, uint16_t startReg,
                                   uint16_t count, uint16_t* regs) {
    uint8_t request[12];
    static uint16_t txId = 0;
    int len = buildReadHoldingRegs(request, ++txId, MODBUS_UNIT_ID, startReg, count);

    if (client.write(request, len) != (size_t)len) {
        Serial.println("Modbus: write failed");
        return false;
    }

    // Wait for response (max 2 s)
    unsigned long t = millis();
    while (client.available() < 9 && millis() - t < 2000) delay(10);

    if (client.available() < 9) {
        Serial.println("Modbus: response timeout");
        return false;
    }

    uint8_t resp[256];
    int received = client.read(resp, sizeof(resp));

    // Minimal validation
    if (received < 9 || resp[7] != 0x03) {
        Serial.printf("Modbus: unexpected response (fc=0x%02X)\n", resp[7]);
        return false;
    }

    uint8_t byteCount = resp[8];
    if (received < 9 + byteCount || byteCount < count * 2) {
        Serial.println("Modbus: short data");
        return false;
    }

    for (uint16_t i = 0; i < count; i++) {
        regs[i] = ((uint16_t)resp[9 + i * 2] << 8) | resp[10 + i * 2];
    }
    return true;
}

// Top-level function called from main.
// Adjust register addresses and scaling to match your inverter/meter.
inline bool readModbusData(ModbusData& out) {
    WiFiClient client;

    if (!client.connect(MODBUS_SERVER_IP, MODBUS_SERVER_PORT)) {
        Serial.println("Modbus: connection failed");
        return false;
    }

    const uint16_t START_REG = 0x0000;
    const uint16_t REG_COUNT = 5;
    uint16_t regs[REG_COUNT] = {0};

    bool ok = readHoldingRegisters(client, START_REG, REG_COUNT, regs);
    client.stop();

    if (!ok) return false;

    // ── Adapt these scaling factors to your device's register map ────────────
    // Example: value = raw register / 10.0  (0.1 kWh resolution)
    out.generatedKwh = regs[0] / 10.0f;
    out.socPercent   = regs[1] / 10.0f;
    out.houseKwh     = regs[2] / 10.0f;
    out.gridKwh      = regs[3] / 10.0f;
    // regs[4] spare / future use

    return true;
}
