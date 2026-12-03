#!/usr/bin/env python3
"""
Reset configuration of DX-LR02 module over AT commands.
Connects to /dev/ttyUSB0 and sends factory reset command.
"""

import serial
import time
import sys
import argparse

def send_at_command(ser, cmd, expected_response="OK", timeout=2):
    """Send an AT command and wait for the expected response."""
    ser.write((cmd + "\r\n").encode())
    time.sleep(0.1)
    response = ""
    start = time.time()
    while (time.time() - start) < timeout:
        if ser.in_waiting:
            response += ser.read(ser.in_waiting).decode(errors='ignore')
            if expected_response in response:
                break
        time.sleep(0.05)
    return response

def main():
    parser = argparse.ArgumentParser(description="Reset DX-LR02 configuration")
    parser.add_argument("-p", "--port", default="/dev/ttyUSB0",
                        help="Serial port (default: /dev/ttyUSB0)")
    parser.add_argument("-b", "--baud", type=int, default=None,
                        help="Baud rate (if not specified, try common rates)")
    parser.add_argument("-c", "--command", default="AT&F",
                        help="AT command to reset config (e.g., AT&F, AT+RESET)")
    args = parser.parse_args()

    # List of baud rates to try if none given
    if args.baud:
        baud_rates = [args.baud]
    else:
        baud_rates = [9600, 115200, 57600, 19200, 38400]

    for baud in baud_rates:
        try:
            print(f"Trying baud rate {baud}...")
            ser = serial.Serial(args.port, baud, timeout=1, write_timeout=1)
            ser.flushInput()
            ser.flushOutput()

            # Verify communication with a simple AT command
            resp = send_at_command(ser, "AT", "OK", timeout=2)
            if "OK" in resp:
                print(f"Module responding at {baud} baud.")
                print(f"Sending {args.command}...")
                resp = send_at_command(ser, args.command, "OK", timeout=3)
                print("Response:", resp.strip())

                if "OK" in resp:
                    print("Reset command accepted.")

                    # Save configuration (if needed)
                    if args.command != "AT&W":
                        print("Saving configuration (AT&W)...")
                        resp = send_at_command(ser, "AT&W", "OK", timeout=2)
                        print("Save response:", resp.strip())

                    # Reboot the module to apply changes
                    print("Rebooting module (ATZ)...")
                    resp = send_at_command(ser, "ATZ", "OK", timeout=5)
                    print("Reboot response:", resp.strip())

                    print("Configuration reset complete.")
                    ser.close()
                    sys.exit(0)
                else:
                    print("Reset command failed.")
                    ser.close()
                    continue
            else:
                print("No response to AT at this baud rate.")
                ser.close()
        except serial.SerialException as e:
            print(f"Error opening port at {baud}: {e}")
            continue
        except Exception as e:
            print(f"Error: {e}")
            continue

    print("Failed to communicate with module on any baud rate.")
    sys.exit(1)

if __name__ == "__main__":
    main()
