#!/usr/bin/env python3
import serial
import time
import sys

port = '/dev/ttyUSB0'
baud = 9600  # change as needed

ser = serial.Serial(port, baud, timeout=2)
time.sleep(1)

# Read initial junk
junk = ser.read_all()
if junk:
    print(f"Initial junk: {junk.hex()}")

# Send +++ with guard times
print("Sending +++...")
time.sleep(1)
ser.write(b'+++')
time.sleep(1)

# Send AT
ser.write(b'AT\r\n')
time.sleep(1)

# Read response with hex dump
response = ser.read_all()
if response:
    print(f"Response (hex): {response.hex()}")
    print(f"Response (text): {response.decode(errors='ignore')}")
else:
    print("No response received")

ser.close()
