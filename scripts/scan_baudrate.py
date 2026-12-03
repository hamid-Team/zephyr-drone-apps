#!/usr/bin/env python3
"""
Scan all common baud rates to find the correct one for DX-LR02.
"""

import serial
import time
import sys

# Comprehensive list – add more if needed
BAUDRATES = [
    1200, 2400, 4800, 9600, 14400, 19200, 28800, 38400,
    56000, 57600, 115200, 128000, 230400, 256000, 460800
]

def test_baudrate(port, baud):
    """Test a single baud rate for communication."""
    print(f"Testing {baud:>8} baud...", end=" ", flush=True)
    try:
        ser = serial.Serial(port, baud, timeout=1, write_timeout=1)
        time.sleep(1)

        # Read and discard any pending garbage
        junk = ser.read_all()
        if junk:
            print(f"(junk {len(junk)}B)", end=" ")

        # Send +++ with guard times
        time.sleep(1)
        ser.write(b'+++')
        time.sleep(1)

        # Send AT and check response
        ser.write(b'AT\r\n')
        time.sleep(0.5)
        response = ser.read_all().decode(errors='ignore')

        if 'OK' in response or 'Entry AT' in response:
            print(f"✓ SUCCESS! Module responds at {baud} baud.")
            print(f"Response: {response[:200]}")
            ser.close()
            return baud
        else:
            # Show a snippet of raw response for debugging
            if response:
                snippet = response[:50].encode('unicode_escape')
                print(f"Response: {snippet}")
            else:
                print("No response")
            ser.close()
            return None

    except Exception as e:
        print(f"Error: {e}")
        return None

def main():
    port = '/dev/ttyUSB0'
    print(f"Scanning {port} for DX-LR02 module...")
    print("Make sure the module is powered and the antenna is attached.")
    print("If you have M0/M1 pins, try different combinations (e.g., M0=GND, M1=VCC).\n")

    found = None
    for baud in BAUDRATES:
        result = test_baudrate(port, baud)
        if result:
            found = result
            break

    if found:
        print(f"\n✅ Found working baud rate: {found}")
        print(f"Now run the reset script with: python3 reset_dx_lr02_factory.py -p {port} -b {found}")
    else:
        print("\n❌ Could not find the correct baud rate.")
        print("\nTry the following:")
        print("1. Check wiring: TX↔RX, RX↔TX, GND↔GND")
        print("2. Ensure the antenna is attached")
        print("3. Power‑cycle the module and try again")
        print("4. Try different M0/M1 pin settings:")
        print("   - M0=GND, M1=VCC  (common config mode)")
        print("   - M0=GND, M1=GND")
        print("   - M0=VCC, M1=GND")
        print("   - M0=VCC, M1=VCC")
        print("5. Use the official Windows tool (UartAssist.exe) via Wine")

if __name__ == "__main__":
    main()
