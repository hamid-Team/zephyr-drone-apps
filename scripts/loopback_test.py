#!/usr/bin/env python3
import serial
import time

port = '/dev/ttyUSB0'
baud = 9600

ser = serial.Serial(port, baud, timeout=1)
time.sleep(1)

# Send a test string
test = b'Hello\r\n'
ser.write(test)
time.sleep(0.5)

# Read back
response = ser.read_all()
if response == test:
    print("✓ Loopback OK – adapter works")
else:
    print(f"✗ Loopback failed – sent {test}, got {response}")

ser.close()
