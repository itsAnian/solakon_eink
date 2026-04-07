#!/usr/bin/env python3
import logging
from pymodbus.server import StartTcpServer
from pymodbus.datastore import ModbusSequentialDataBlock, ModbusServerContext

# Dynamic fix for pymodbus API changes (Version >= 3.10 vs older versions)
try:
    from pymodbus.datastore import ModbusDeviceContext
    ContextClass = ModbusDeviceContext
except ImportError:
    from pymodbus.datastore import ModbusSlaveContext
    ContextClass = ModbusSlaveContext

logging.basicConfig()
log = logging.getLogger()
log.setLevel(logging.INFO)

# Define memory areas. We fill the Input Registers (ir) with the number '42'.
store = ContextClass(
    di=ModbusSequentialDataBlock(0, [0]*100),   # Discrete Inputs
    co=ModbusSequentialDataBlock(0, [0]*100),   # Coils
    hr=ModbusSequentialDataBlock(0, [0]*100),   # Holding Registers
    ir=ModbusSequentialDataBlock(0, [42]*100)   # Input Registers
)

# Handle API changes for 'devices' vs 'slaves'
try:
    context = ModbusServerContext(devices=store, single=True)
except TypeError:
    context = ModbusServerContext(slaves=store, single=True)

print("=========================================================")
print(" 🚀 Modbus TCP Server running on localhost:5020")
print("=========================================================")
print("Open a SECOND terminal and test it with:")
print("mbpoll -m tcp -p 5020 -a 1 -t 3 -0 -r 0 -c 15 127.0.0.1")
print("=========================================================")

# Start the server on port 5020 (no root privileges required)
StartTcpServer(context=context, address=("0.0.0.0", 5020))
