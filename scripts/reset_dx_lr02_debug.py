#!/usr/bin/env python3
"""
Enhanced reset script for DX-LR02 with debugging.
Tries escape sequence, various line endings, and shows raw responses.
"""

import serial
import time
import sys
import argparse

def send_at(ser, cmd, timeout=2):
    """Send command with CR+LF and return response."""
    ser.write((cmd + "\r\n").encode())
    time.sleep(0.2)
    resp = b""
    start = time.time()
    while (time.time() - start) < timeout:
        if ser.in_waiting:
            resp += ser.read(ser.in_waiting)
        time.sleep(0.05)
    return resp.decode(errors='replace')

def send_at_cr(ser, cmd, timeout=2):
    """Send command with only CR."""
    ser.write((cmd + "\r").encode())
    time.sleep(0.2)
    resp = b""
    start = time.time()
    while (time.time() - start) < timeout:
        if ser.in_waiting:
            resp += ser.read(ser.in_waiting)
        time.sleep(0.05)
    return resp.decode(errors='replace')

def test_baud_rate(port, baud, use_escape=True):
    """Test a specific baud rate with various strategies."""
    print(f"\n--- Testing {baud} baud ---")
    try:
        ser = serial.Serial(port, baud, timeout=1, write_timeout=1,
                            bytesize=8, parity='N', stopbits=1, rtscts=False)
        ser.flushInput()
        ser.flushOutput()

        if use_escape:
            print("Sending escape sequence +++ ...")
            ser.write(b"+++")
            time.sleep(0.5)
            garbage = ser.read(ser.in_waiting)
            if garbage:
                print(f"Garbage after +++: {garbage}")

        print("Sending 'AT' with CR+LF...")
        resp = send_at(ser, "AT", timeout=2)
        print(f"Raw response: {repr(resp)}")
        if "OK" in resp:
            print("SUCCESS: Module responds with CR+LF.")
            ser.close()
            return True, "CR+LF"

        print("Sending 'AT' with CR only...")
        resp = send_at_cr(ser, "AT", timeout=2)
        print(f"Raw response: {repr(resp)}")
        if "OK" in resp:
            print("SUCCESS: Module responds with CR only.")
            ser.close()
            return True, "CR"

        if resp:
            print(f"Got response but no 'OK': {resp}")

        ser.close()
        return False, None
    except Exception as e:
        print(f"Error: {e}")
        return False, None

def main():
    parser = argparse.ArgumentParser(description="Debug DX-LR02 AT communication")
    parser.add_argument("-p", "--port", default="/dev/ttyUSB0", help="Serial port")
    parser.add_argument("-b", "--baud", type=int, nargs='*',
                        help="List of baud rates to try (default: common ones)")
    parser.add_argument("--no-escape", action="store_true",
                        help="Do not send +++ before AT")
    args = parser.parse_args()

    if args.baud:
        baud_rates = args.baud
    else:
        baud_rates = [4800, 9600, 19200, 38400, 57600, 115200, 230400]

    for baud in baud_rates:
        success, method = test_baud_rate(args.port, baud, use_escape=not args.no_escape)
        if success:
            print(f"\n=== Module found at {baud} baud using {method} ===")
            sys.exit(0)

    print("\nFailed to get a response on any baud rate.")
    print("Check:")
    print(" - Port name (use -p to specify)")
    print(" - Power to the module")
    print(" - That the module is not in deep sleep")
    print(" - If hardware flow control is needed (try RTS/CTS)")
    print(" - If the module uses a different escape sequence")
    sys.exit(1)

if __name__ == "__main__":
    main()
