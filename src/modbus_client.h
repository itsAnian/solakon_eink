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
    uint16_t bufPvToday[2] = { 0 };
    uint16_t bufBatDischarge[2] = { 0 };
    uint16_t bufBatCharge[2] = { 0 };
    uint16_t bufDistributed[2] = { 0 };
    uint16_t bufPulled[2] = { 0 };
    uint16_t regBattery = 0;

    uint16_t tid;

    Serial.println("Frage PV Today ab...");
    tid = _mb.readHreg(serverIP, 39603, bufPvToday, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout PV Today");
    }

    Serial.println("Frage Bat Discharge ab...");
    tid = _mb.readHreg(serverIP, 39611, bufBatDischarge, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Bat Discharge");
    }

    Serial.println("Frage Bat Charge ab...");
    tid = _mb.readHreg(serverIP, 39607, bufBatCharge, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Bat Discharge");
    }

    Serial.println("Frage Battery ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 37612, &regBattery, 1, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Battery");
    }

    Serial.println("Frage Distributed ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 39615, bufDistributed, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Distributed");
    }

    Serial.println("Frage Pulled ab (Holding Register)...");
    tid = _mb.readHreg(serverIP, 39619, bufPulled, 2, mbErrorCallback, 1);
    if (!modbusWait(tid)) {
        Serial.println("Timeout Pulled");
    }

    // 3. Korrekte Bit-Verschiebung: High Word (Index 0) << 16 | Low Word (Index 1)
    uint32_t rawPV = ((uint32_t)bufPvToday[0] << 16) | bufPvToday[1];
    uint32_t rawBatDischarged = ((uint32_t)bufBatDischarge[0] << 16) | bufBatDischarge[1];
    uint32_t rawBatCharged = ((uint32_t)bufBatCharge[0] << 16) | bufBatCharge[1];
    uint32_t rawDistributed = ((uint32_t)bufDistributed[0] << 16) | bufDistributed[1];
    uint32_t rawPulled = ((uint32_t)bufPulled[0] << 16) | bufPulled[1];

    Serial.printf("  raw pv: %u\n", rawPV);
    Serial.printf("  raw batDischarge:        %u\n", rawBatDischarged);
    Serial.printf("  raw batCharge:        %u\n", rawBatCharged);
    Serial.printf("  raw distributed: %u\n", rawDistributed);
    Serial.printf("  raw pulled:      %u\n", rawPulled);
    Serial.printf("  raw battery:     %u\n", regBattery);

    uint32_t rawUsed = rawPV + rawBatDischarged - rawBatCharged - rawDistributed;

    // Assemble results — U32 registers: factor 100 -> kWh
    out.used = rawUsed / 100.0f;
    out.distributed = rawDistributed / 100.0f;
    out.pulled = rawPulled / 100.0f;
    out.battery = (float)regBattery;

    return true;
}
