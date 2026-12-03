#!/usr/bin/env python3
import serial
import time
import sys

rates = [4800, 9600, 14400, 19200, 28800, 38400, 56000, 57600, 115200, 128000, 230400, 256000, 460800]
parities = [serial.PARITY_NONE, serial.PARITY_EVEN, serial.PARITY_ODD]
bytesizes = [8, 7]
stopbits = [1, 2]
flow = [False, True]  # rtscts

def parity_char(p):
    return 'N' if p == serial.PARITY_NONE else 'E' if p == serial.PARITY_EVEN else 'O'

for baud in rates:
    for bytesize in bytesizes:
        for parity in parities:
            for stop in stopbits:
                for rtscts in flow:
                    label = f"{baud} {bytesize}{parity_char(parity)}{stop} rtscts={rtscts}"
                    print(f"\nTrying {label}...", flush=True)
                    try:
                        ser = serial.Serial('/dev/ttyUSB0', baud, bytesize=bytesize,
                                            parity=parity, stopbits=stop,
                                            timeout=0.5, write_timeout=0.5,
                                            rtscts=rtscts, dsrdtr=False)
                        ser.flushInput()
                        ser.flushOutput()
                        # Toggle DTR
                        for dtr in [True, False]:
                            ser.dtr = dtr
                            time.sleep(0.1)
                        # Send a break
                        ser.send_break(0.2)
                        time.sleep(0.2)
                        # Escape sequence
                        time.sleep(1)
                        ser.write(b'+++')
                        time.sleep(1)
                        ser.write(b'AT\r\n')
                        time.sleep(0.5)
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

print("\nNo combination worked. Try with different DTR/RTS or use a logic analyzer.")
