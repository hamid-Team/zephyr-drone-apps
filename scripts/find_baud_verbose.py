#!/usr/bin/env python3
import serial
import time
import sys

rates = [4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800]
parities = [serial.PARITY_NONE, serial.PARITY_EVEN, serial.PARITY_ODD]
bytesizes = [8, 7]
stopbits = [1, 2]

def parity_char(p):
    return 'N' if p == serial.PARITY_NONE else 'E' if p == serial.PARITY_EVEN else 'O'

for baud in rates:
    for bytesize in bytesizes:
        for parity in parities:
            for stop in stopbits:
                label = f"{baud} {bytesize}{parity_char(parity)}{stop}"
                print(f"\nTrying {label}...", flush=True)
                try:
                    ser = serial.Serial('/dev/ttyUSB0', baud, bytesize=bytesize,
                                        parity=parity, stopbits=stop,
                                        timeout=0.5, write_timeout=0.5)
                    ser.flushInput()
                    ser.flushOutput()

                    # Send +++ with guard times
                    time.sleep(1)
                    ser.write(b'+++')
                    time.sleep(1)
                    ser.write(b'AT\r\n')
                    time.sleep(0.5)

                    # Read up to 200 bytes
                    resp = ser.read(200)
                    ser.close()

                    if resp:
                        hexdump = resp.hex()
                        text = resp.decode(errors='ignore')
                        print(f"Response (hex): {hexdump}")
                        print(f"Response (text): {text}")

                        if 'OK' in text or 'ERROR' in text:
                            print(f"\n*** SUCCESS! Found at {label} ***")
                            sys.exit(0)
                    else:
                        print("No response (timeout)")
                except Exception as e:
                    print(f"Error: {e}")
                    try:
                        ser.close()
                    except:
                        pass

print("\nNo combination worked. Try with hardware flow control or different baud rates.")
