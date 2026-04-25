#!/usr/bin/env python3
"""
Solakon ONE Modbus Register Scanner
Scans a range of registers and prints non-zero values.
"""

from pymodbus.client import ModbusTcpClient
import time

HOST = "192.168.X.X"  # <-- change this
PORT = 502
SLAVE = 1
DELAY = 0.1  # seconds between requests

# Known registers from the protocol doc (Kept exactly as you had them)
REGISTERS = {
    # === Table 2-1 & 2-2: Inverter Model & Version Information ===
    # 30000: "Model name (STR, 16 regs)",
    # 30016: "SN (STR, 16 regs)",
    # 30032: "MFG ID (STR, 16 regs)",
    # 36001: "Master Version (U16)",
    # 36002: "Slave Version (U16)",
    # 36003: "Manager Version (U16)",
    # 36100: "Meter1 SN (STR, 16 regs)",
    # 36116: "Meter1 MFG ID (STR, 16 regs)",
    # 36132: "Meter1 TYPE (STR, 16 regs)",
    # 36148: "Meter1 Version (STR)",
    # 36200: "Meter2 SN (STR, 16 regs)",
    # 36216: "Meter2 MFG ID (STR, 16 regs)",
    # 36232: "Meter2 TYPE (STR, 16 regs)",
    # 36248: "Meter2 Version (STR)",

    # === Table 2-3: Battery Information (BMS1 & BMS2) ===
    # 37002: "BMS1 Connect State (U16)",
    # 37003: "BMS1 Master version (U16)",
    # 37004: "BMS1 Main Control (U16)",
    # 37005: "BMS1 Main SN (STR, 16 regs)",
    # 37032: "BMS1 amount of slaves (U16)",
    # 37033: "BMS1 Slave 1 version (U16)",
    # 37034: "BMS1 Slave 2 version (U16)",
    # 37097: "BMS1 1-SN (STR, 16 regs)",
    # 37113: "BMS1 2-SN (STR, 16 regs)",
    # 37609: "BMS1 Voltage (V, x10)",
    # 37610: "BMS1 Current (A, x10)",
    # 37611: "BMS1 Ambient Temp (°C, x10)",
    # 37612: "BMS1 SoC (%)",
    # 37617: "BMS1 Max Temp (°C, x10)",
    # 37618: "BMS1 Min Temp (°C, x10)",
    # 37619: "BMS1 Max Cell Voltage (mV)",
    # 37620: "BMS1 Min Cell Voltage (mV)",
    # 37624: "BMS1 SOH (%)",
    # 37626: "BMS1 Fault1 (Bitfield16)",
    # 37627: "BMS1 Fault2 (Bitfield16)",
    # 37628: "BMS1 Fault3 (Bitfield16)",
    # 37629: "BMS1 Fault4 (Bitfield16)",
    # 37630: "BMS1 Fault5 (Bitfield16)",
    # 37631: "BMS1 Fault6 (Bitfield16)",
    # 37632: "BMS1 Remain Energy (Wh, x0.1)",
    # 37633: "BMS1 FCC Capacity (Ah, x10)",
    # 37634: "reserve",
    # 37635: "BMS1 Design Energy (Wh, x0.1)",
    # 37636: "BMS1 Force to Change battery Flag",
    
    # 37700: "BMS2 connect state",
    # 37701: "BMS2 Master version",
    # 37702: "BMS2 Main control",
    # 37703: "BMS2 Main SN (STR, 16 regs)",
    # 37730: "BMS2 amount of slaves",
    # 37731: "BMS2 Slave 1 version",
    # 37732: "BMS2 Slave 2 version",
    # 37795: "BMS2 1-SN (STR, 16 regs)",
    # 37811: "BMS2 2-SN (STR, 16 regs)",
    # 38307: "BMS2 Voltage (V, x10)",
    # 38308: "BMS2 Current (A, x10)",
    # 38309: "BMS2 Ambient Temp (°C, x10)",
    # 38310: "BMS2 SoC (%)",
    # 38315: "BMS2 Max Temp (°C, x10)",
    # 38316: "BMS2 Min Temp (°C, x10)",
    # 38317: "BMS2 Max Cell Voltage (mV)",
    # 38318: "BMS2 Min Cell Voltage (mV)",
    # 38322: "BMS2 SOH (%)",
    # 38324: "BMS2 Fault1",
    # 38325: "BMS2 Fault2",
    # 38326: "BMS2 Fault3",
    # 38327: "BMS2 Fault4",
    # 38328: "BMS2 Fault5",
    # 38329: "BMS2 Fault6",
    # 38330: "BMS2 Remain Energy (Wh, x0.1)",
    # 38331: "BMS2 FCC Capacity (Ah, x10)",
    # 38332: "reserve",
    # 38333: "BMS2 Design Energy (Wh, x0.1)",
    # 38334: "BMS2 Force to Change battery Flag",

    # === Table 2-4: Meter 1 & CT 1 ===
    # 38801: "Meter1/CT1 Connect State",
    38802: "Meter1/CT1 R Phase Voltage (I32)",
    38804: "Meter1/CT1 S Phase Voltage (I32)",
    38806: "Meter1/CT1 T Phase Voltage (I32)",
    38808: "Meter1/CT1 R Phase Current (I32)",
    38810: "Meter1/CT1 S Phase Current (I32)",
    38812: "Meter1/CT1 T Phase Current (I32)",
    38814: "Meter1/CT1 Combined Active Power (I32)",
    38816: "Meter1/CT1 R Phase Active Power (I32)",
    38818: "Meter1/CT1 S Phase Active Power (I32)",
    38820: "Meter1/CT1 T Phase Active Power (I32)",
    38822: "Meter1/CT1 Combined Reactive Power (I32)",
    38824: "Meter1/CT1 R Phase Reactive Power (I32)",
    38826: "Meter1/CT1 S Phase Reactive Power (I32)",
    38828: "Meter1/CT1 T Phase Reactive Power (I32)",
    38830: "Meter1/CT1 Combined Apparent Power (I32)",
    38832: "Meter1/CT1 R Phase Apparent Power (I32)",
    38834: "Meter1/CT1 S Phase Apparent Power (I32)",
    38836: "Meter1/CT1 T Phase Apparent Power (I32)",
    38838: "Meter1/CT1 Combined Power Factor (I32)",
    38840: "Meter1/CT1 R Phase Power Factor (I32)",
    38842: "Meter1/CT1 S Phase Power Factor (I32)",
    38844: "Meter1/CT1 T Phase Power Factor (I32)",
    38846: "Meter1/CT1 Freq (I32)",

    # === Table 2-4: Meter 2 & CT 2 ===
    # 38901: "Meter2/CT2 Connect State",
    38902: "Meter2/CT2 R Phase Voltage (I32)",
    38904: "Meter2/CT2 S Phase Voltage (I32)",
    38906: "Meter2/CT2 T Phase Voltage (I32)",
    38908: "Meter2/CT2 R Phase Current (I32)",
    38910: "Meter2/CT2 S Phase Current (I32)",
    38912: "Meter2/CT2 T Phase Current (I32)",
    38914: "Meter2/CT2 Combined Active Power (I32)",
    38916: "Meter2/CT2 R Phase Active Power (I32)",
    38918: "Meter2/CT2 S Phase Active Power (I32)",
    38920: "Meter2/CT2 T Phase Active Power (I32)",
    38922: "Meter2/CT2 Combined Reactive Power (I32)",
    38924: "Meter2/CT2 R Phase Reactive Power (I32)",
    38926: "Meter2/CT2 S Phase Reactive Power (I32)",
    38928: "Meter2/CT2 T Phase Reactive Power (I32)",
    38930: "Meter2/CT2 Combined Apparent Power (I32)",
    38932: "Meter2/CT2 R Phase Apparent Power (I32)",
    38934: "Meter2/CT2 S Phase Apparent Power (I32)",
    38936: "Meter2/CT2 T Phase Apparent Power (I32)",
    38938: "Meter2/CT2 Combined Power Factor (I32)",
    38940: "Meter2/CT2 R Phase Power Factor (I32)",
    38942: "Meter2/CT2 S Phase Power Factor (I32)",
    38944: "Meter2/CT2 T Phase Power Factor (I32)",
    38946: "Meter2/CT2 Freq (I32)",

    # === Table 2-5: General System & Grid Realtime Data ===
    39000: "Protocol version (U32)",
    # 39002: "Model name (STR, 16 regs)",
    # 39018: "SN (STR, 16 regs)",
    # 39034: "PN (STR, 16 regs)",
    # 39050: "Model ID",
    # 39051: "Number of strings",
    # 39052: "Number of MPPTS",
    39053: "Rated power (Pn, I32)",
    39055: "Maximum active power (Pmax, I32)",
    39057: "Maximum apparent value (Smax, I32)",
    39059: "Maximum reactive power fed into grid (Qmax, I32)",
    39061: "Maximum reactive power absorbed from grid (Qmax, I32)",
    # 39063: "Status 1 (Bitfield16)",
    # 39064: "reserve",
    # 39065: "Status 3 (Bitfield32)",
    # 39067: "Alarm 1 (Bitfield16)",
    # 39068: "Alarm 2 (Bitfield16)",
    # 39069: "Alarm 3 (Bitfield16)",
    
    # PV String & MPPT Data
    # 39070: "PV1 voltage",
    # 39071: "PV1 current",
    # 39072: "PV2 voltage",
    # 39073: "PV2 current",
    # 39074: "PV3 voltage",
    # 39075: "PV3 current",
    # 39076: "PV4 voltage",
    # 39077: "PV4 current",
    39118: "Total PV input power (I32)",
    39279: "PV1 Power (I32)",
    39281: "PV2 Power (I32)",
    39283: "PV3 Power (I32)",
    39285: "PV4 Power (I32)",
    # 39327: "MPPT1 Voltage",
    # 39328: "MPPT1 Current",
    39329: "MPPT1 Power (I32)",
    # 39331: "MPPT2 Voltage",
    # 39332: "MPPT2 Current",
    39333: "MPPT2 Power (I32)",
    # 39335: "MPPT3 Voltage",
    # 39336: "MPPT3 Current",
    39337: "MPPT3 Power (I32)",

    # Grid / Inverter Realtime
    # 39123: "Grid R phase voltage",
    # 39124: "Grid S-phase voltage",
    # 39125: "Grid T-phase voltage",
    39126: "Inverter R phase current (I32)",
    39128: "Inverter S phase current (I32)",
    39130: "Inverter T phase current (I32)",
    39134: "Active power (I32, kW)",
    39136: "Reactive power (I32, kVar)",
    # 39138: "power factor",
    # 39139: "Grid frequency",
    # 39141: "internal temperature",
    39149: "Cumulative power generation (U32, kWh)",
    39151: "Power generation on the day (U32, kWh)",
    
    # EPS / Load / Battery Node Powers
    39162: "[Energy storage module 1] Charge and discharge power (I32, W)",
    39168: "[Meter collection] Active power (I32, W)",
    # 39201: "EPS R Phase Voltage",
    # 39202: "EPS S Phase Voltage",
    # 39203: "EPS T Phase Voltage",
    39204: "EPS R Phase Current (I32)",
    39206: "EPS S Phase Current (I32)",
    39208: "EPS T Phase Current (I32)",
    39210: "EPS R Phase Power (I32)",
    39212: "EPS S Phase Power (I32)",
    39214: "EPS T Phase Power (I32)",
    39216: "EPS Combined Power (I32)",
    # 39218: "EPS Frequency",
    39219: "Load R Phase Power (I32)",
    39221: "Load S Phase Power (I32)",
    39223: "Load T Phase Power (I32)",
    39225: "Load Combined Power (I32)",
    # 39227: "Battery 1 Voltage",
    39228: "Battery 1 Current (I32)",
    39230: "Battery 1 Power (I32)",
    # 39232: "Battery 2 Voltage",
    39233: "Battery 2 Current (I32)",
    39235: "Battery 2 Power (I32)",
    39237: "Battery Combined Power (I32)",
    39248: "INV R Phase Active Power (I32)",
    39250: "INV S Phase Active Power (I32)",
    39252: "INV T Phase Active Power (I32)",
    39256: "INV R Phase Reactive Power (I32)",
    39258: "INV S Phase Reactive Power (I32)",
    39260: "INV T Phase Reactive Power (I32)",
    39264: "INV R Phase Apparent Power (I32)",
    39266: "INV S Phase Apparent Power (I32)",
    39268: "INV T Phase Apparent Power (I32)",
    39270: "INV Combined Apparent Power (I32)",
    # 39272: "INV Frequency R",
    # 39273: "INV Frequency S",
    # 39274: "INV Frequency T",
    39275: "Available Import Power (I32)",
    39277: "Available Export Power (I32)",

    # === Table 2-6: Cumulative Energy Data ===
    39601: "PV total power (U32, kWh)",
    39603: "Total PV power today (U32, kWh)",
    39605: "Total charging capacity (U32, kWh)",
    39607: "Today's total charging capacity (U32, kWh)",
    39609: "Total discharge power (U32, kWh)",
    39611: "Today's total discharge power (U32, kWh)",
    39613: "Total power of feeder network (U32, kWh)",
    39615: "Today's total feeder power (U32, kWh)",
    39617: "Total power taken (U32, kWh)",
    39619: "Today's total electricity consumption (U32, kWh)",
    39621: "Output total power (U32, kWh)",
    39623: "Total power output today (U32, kWh)",
    39625: "Enter total power (U32, kWh)",
    39627: "Enter total power today (U32, kWh)",
    39629: "Total load power (U32, kWh)",
    39631: "Total load power today (U32, kWh)",

    # === Table 2-7: Control Actions (Write Only / Read-Write) ===
    # 45002: "Factory Reset",
    # 45003: "Battery power active",
    # 45005: "Battery power shut-dowm",
    # 45006: "Battery power ON/OFF",
    # 45007: "Battery Connect Enable",

    # === Table 2-8: Remote Control ===
    # 46001: "Remote Control (Bitfield16)",
    # 46002: "Remote Timeout Set (S)",
    46003: "Remote Control Active Power Command (I32, W)",
    # 46005: "Remote Control Reactive Power Command (I32, Var)", # Hier stand zwar I32 drin, ich aktiviere es mit
    46005: "Remote Control Reactive Power Command (I32, Var)",
    # 46007: "Remote Timeout Countdown (S)",
    46018: "Pwr_limit Bat_Up (I32)",
    46020: "Pwr_limit Bat_Dn (I32)",

    # === Table 2-9: Power Limits ===
    46501: "Import Power Limit (I32, W)",
    # 46503: "Threshold SOC * (%)",
    46504: "Export Peak Limit (I32, W)",
    # 46506: "ChrinLowlm port*",
    # 46507: "ChrinLowTimel-StartHour*",
    # 46508: "ChrinLowTimel-StartMinute *",
    # 46509: "ChrinLowTimel-EndHour*",
    # 46510: "ChrinLowTimel-EndMinute *",
    # 46511: "ChrinLowTime2-StartHour*",
    # 46512: "ChrinLowTime2-StartMinute",
    # 46513: "ChrinLowTime2 - EndHour*",
    # 46514: "ChrinLowTime2- EndMinute",

    # === Table 2-10: System Setup / Operation Params ===
    # 46607: "Battery maximum charging current * (I16, A)",
    # 46608: "Battery maximum discharge current * (I16, A)",
    # 46609: "Minimum SoC * (%)",
    # 46610: "Maximum SoC * (%)",
    # 46611: "Minimum SoC OnGrid (%)",
    # 46612: "EPS Frequency Select *",
    # 46613: "EPS Oput*",
    # 46614: "Balance Load *",
    # 46615: "Balance Logic First",
    46616: "Export Power Limit (I32)",
    # 46618: "Import Current Limit (I16)",
    # 46619: "Export Current Limit (I16)",

    # === Table 2-11: Advanced Configuration ===
    39000: "system time (U32)", # Korrigiert (ursprünglich 49000, stand aber im Code als U32 drin)
    49000: "system time (U32)",
    # 49005: "None Power compensation (PF) (I16)",
    # 49006: "None Power compensation (Q/S) (I16)",
    # 49007: "Active power percentage derating (I16, %)",
    # 49077: "Power on",
    # 49078: "Shut down",
    # 49079: "Grid standard code",
    49136: "Grid point power limit (I32)",
    # 49203: "Work mode",
    # 49206: "DRM",
    # 49207: "Meter1/CT1",
    # 49208: "Meter2/CT2",
    # 49209: "BUZZER",
    # 49210: "MPPT Switch",
    # 49211: "Relay1 Switch",
    # 49212: "Relay2 Switch",
    # 49221: "Brightness Level (%)",
    # 49222: "Year",
    # 49223: "Month",
    # 49224: "Day",
    # 49225: "Hour",
    # 49226: "Minute",
    # 49227: "Second",
    # 49228: "System Power State",
    # 49229: "Idle State",
    # 49230: "Idle Loadpower Threshold (W)",
    # 49231: "Clear Idle Count",
    # 49232: "Key Password (STR, 8 regs)",
    # 49240: "Network status",
    # 49241: "Ripple Control Enable",
    # 49242: "Trigger Signal",
    # 49243: "K1 Power Ratio (%)",
    # 49244: "K2 Power Ratio (%)",
    # 49245: "K3 Power Ratio (%)"
}

def read_register(client, address):
    # Lese 2 Register (32 Bit) statt 1
    result = client.read_holding_registers(address, count=2)
    if result.isError():
        return None
    
    # pymodbus gibt eine Liste mit zwei 16-Bit Werten zurück: [High Word, Low Word]
    high_word = result.registers[0]
    low_word = result.registers[1]
    
    # 1. Schritt: Zusammenbauen zum 32-Bit Rohwert (wie im C++ Code)
    val32 = (high_word << 16) | low_word
    
    # 2. Schritt: Vorzeichen prüfen (Signed Int32)
    # Wenn das höchste Bit gesetzt ist (Werte über 2.14 Milliarden), ist die Zahl negativ.
    if val32 >= 0x80000000:
        val32 -= 0x100000000
        
    return val32

def main():
    print(f"Connecting to {HOST}:{PORT} slave={SLAVE}\n")
    client = ModbusTcpClient(HOST, port=PORT, timeout=5)

    if not client.connect():
        print("Connection failed!")
        return

    print(f"Connected.\n")
    print(f"{'Address':<10} {'Raw Value':<12} {'Name'}")
    print("-" * 70)

    results = {}

    # EXPANDED: Iterating through a range instead of just the dictionary
    for addr, name in sorted(REGISTERS.items()):
        val = read_register(client, addr)
        time.sleep(DELAY)

        if val is None:
            print(f"{addr:<10} {'ERROR':<12} {name}")
            continue

        results[addr] = val
        marker = " <-- NON-ZERO" if val != 0 else ""
        print(f"{addr:<10} {val:<12} {name}{marker}")

    client.close()

    print("\n" + "=" * 70)
    print("SUMMARY - Non-zero registers:")
    print("=" * 70)
    for addr, val in sorted(results.items()):
        if val != 0:
            name = REGISTERS.get(addr, "Unknown")
            print(f"  [{addr}] = {val:>8}  ({name})")

if __name__ == "__main__":
    main()
