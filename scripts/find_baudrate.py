#!/usr/bin/env python3
"""
Brute‑force search for the correct serial settings of the DX‑LR02 module.
Tries multiple baud rates, parities, stop bits, and reads initial data.
"""

import serial
import time
import sys
import argparse

# List of baud rates to try (add more if needed)
BAUDRATES = [1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800]

# Serial parameter combinations: (bytesize, parity, stopbits)
PARAM_COMBOS = [
    (8, 'N', 1),   # 8N1 (most common)
    (7, 'E', 1),   # 7E1
    (7, 'O', 1),   # 7O1
    (8, 'N', 2),   # 8N2
]

def test_settings(port, baud, bytesize, parity, stopbits):
    """Test a single setting: send +++, AT, and read initial data."""
    print(f"\n--- Testing {baud} baud, {bytesize}{parity}{stopbits} ---", flush=True)
    try:
        ser = serial.Serial(port, baud, timeout=1, write_timeout=1,
                            bytesize=bytesize, parity=parity, stopbits=stopbits,
                            rtscts=False, dsrdtr=False)
        ser.flushInput()
        ser.flushOutput()

        # 1. Read any pending data (e.g., boot message)
        time.sleep(0.5)
        initial = ser.read(ser.in_waiting)
        if initial:
            print(f"Initial data (hex): {initial.hex()}")
            print(f"Initial data (text): {initial.decode(errors='replace')}")

        # 2. Send escape sequence +++ (with pauses)
        ser.write(b"+++")
        time.sleep(0.5)
        garbage = ser.read(ser.in_waiting)
        if garbage:
            print(f"After +++ (hex): {garbage.hex()}")
            print(f"After +++ (text): {garbage.decode(errors='replace')}")

        # 3. Send AT with CR+LF
        ser.write(b"AT\r\n")
        time.sleep(0.5)
        resp = ser.read(ser.in_waiting)
        if resp:
            print(f"AT CR+LF response (hex): {resp.hex()}")
            print(f"AT CR+LF response (text): {resp.decode(errors='replace')}")
            # Look for "OK" or "ERROR" in readable form
            text = resp.decode(errors='ignore')
            if "OK" in text or "ERROR" in text or "AT" in text:
                print(f"*** SUCCESS! Found readable AT response at {baud} baud, {bytesize}{parity}{stopbits} ***")
                ser.close()
                return True

        # 4. Send AT with only CR
        ser.write(b"AT\r")
        time.sleep(0.5)
        resp = ser.read(ser.in_waiting)
        if resp:
            print(f"AT CR only response (hex): {resp.hex()}")
            print(f"AT CR only response (text): {resp.decode(errors='replace')}")
            text = resp.decode(errors='ignore')
            if "OK" in text or "ERROR" in text or "AT" in text:
                print(f"*** SUCCESS! Found readable AT response at {baud} baud, {bytesize}{parity}{stopbits} ***")
                ser.close()
                return True

        ser.close()
        return False
    except Exception as e:
        print(f"Error: {e}")
        return False

def main():
    parser = argparse.ArgumentParser(description="Find correct baud rate for DX-LR02")
    parser.add_argument("-p", "--port", default="/dev/ttyUSB0", help="Serial port")
    args = parser.parse_args()

    for baud in BAUDRATES:
        for bytesize, parity, stopbits in PARAM_COMBOS:
            if test_settings(args.port, baud, bytesize, parity, stopbits):
                print("\n=== Configuration found! ===")
                sys.exit(0)

    print("\nNo working configuration found.")
    print("Suggestions:")
    print(" - Power cycle the module and try again.")
    print(" - Check if the module requires hardware flow control (RTS/CTS).")
    print(" - Try baud rates outside the list (e.g., 230400, 460800).")
    print(" - Use a terminal program (screen/minicom) to manually test each baud rate.")
    sys.exit(1)

if __name__ == "__main__":
    main()
