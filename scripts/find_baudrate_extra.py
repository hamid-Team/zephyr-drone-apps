#!/usr/bin/env python3
"""
Extended search for DX-LR02 serial settings.
Tries many baud rates, flow control, DTR states, and break.
"""

import serial
import time
import sys
import argparse

BAUDRATES = [
    300, 600, 1200, 2400, 4800, 7200, 9600, 14400, 19200,
    28800, 38400, 56000, 57600, 115200, 128000, 230400, 256000, 460800
]
PARAM_COMBOS = [(8, 'N', 1), (7, 'E', 1), (7, 'O', 1), (8, 'N', 2)]
FLOW_OPTIONS = [(False, False), (True, False), (False, True)]  # (rtscts, dsrdtr)

def test_settings(port, baud, bytesize, parity, stopbits, rtscts, dsrdtr):
    print(f"\n--- {baud} {bytesize}{parity}{stopbits}  rtscts={rtscts} dsrdtr={dsrdtr} ---", flush=True)
    try:
        ser = serial.Serial(port, baud, timeout=1, write_timeout=1,
                            bytesize=bytesize, parity=parity, stopbits=stopbits,
                            rtscts=rtscts, dsrdtr=dsrdtr)
        ser.flushInput()
        ser.flushOutput()

        # Try DTR toggles
        for dtr_val in [True, False]:
            ser.dtr = dtr_val
            time.sleep(0.1)

        # Send a break
        ser.send_break(0.2)
        time.sleep(0.2)

        # Read any initial data
        initial = ser.read(ser.in_waiting)
        if initial:
            print(f"Initial (hex): {initial.hex()}")
            text = initial.decode(errors='ignore')
            if "OK" in text or "ERROR" in text or "AT" in text:
                print(f"*** FOUND READABLE TEXT AT {baud} {bytesize}{parity}{stopbits} ***")
                ser.close()
                return True

        # Send +++ with guard times
        ser.write(b"+++")
        time.sleep(0.5)
        ser.write(b"+++")  # some modules need repeated
        time.sleep(0.5)
        garbage = ser.read(ser.in_waiting)
        if garbage:
            print(f"After +++ (hex): {garbage.hex()}")

        # Send AT with CR+LF and CR
        for cmd in [b"AT\r\n", b"AT\r"]:
            ser.write(cmd)
            time.sleep(0.5)
            resp = ser.read(ser.in_waiting)
            if resp:
                text = resp.decode(errors='ignore')
                if "OK" in text or "ERROR" in text or "AT" in text:
                    print(f"*** FOUND RESPONSE AT {baud} {bytesize}{parity}{stopbits} ***")
                    ser.close()
                    return True
                else:
                    print(f"Response (hex): {resp.hex()}")

        ser.close()
        return False
    except Exception as e:
        print(f"Error: {e}")
        return False

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("-p", "--port", default="/dev/ttyUSB0")
    args = parser.parse_args()

    for baud in BAUDRATES:
        for bytesize, parity, stopbits in PARAM_COMBOS:
            for rtscts, dsrdtr in FLOW_OPTIONS:
                if test_settings(args.port, baud, bytesize, parity, stopbits, rtscts, dsrdtr):
                    print("\n=== WORKING SETTINGS FOUND! ===")
                    sys.exit(0)

    print("\nNo settings worked.")
    print("Manual check:")
    print(" - Power cycle the module.")
    print(" - Verify wiring: TX→RX, RX→TX, GND→GND.")
    print(" - Try a different USB port or adapter.")
    print(" - Use a logic analyzer to see actual data.")
    sys.exit(1)

if __name__ == "__main__":
    main()
