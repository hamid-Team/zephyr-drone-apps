#!/usr/bin/env python3
import serial
import time
import sys

rates = [4800, 9600, 19200, 38400, 57600, 115200, 230400, 460800]
parities = [serial.PARITY_NONE, serial.PARITY_EVEN, serial.PARITY_ODD]
bytesizes = [8, 7]
stopbits = [1, 2]

for baud in rates:
    for bytesize in bytesizes:
        for parity in parities:
            for stop in stopbits:
                try:
                    ser = serial.Serial('/dev/ttyUSB0', baud, bytesize=bytesize, parity=parity, stopbits=stop, timeout=0.5)
                    ser.flushInput()
                    # Send +++ with guard times
                    time.sleep(1)
                    ser.write(b'+++')
                    time.sleep(1)
                    ser.write(b'AT\r\n')
                    time.sleep(0.5)
                    resp = ser.read(1000)
                    if resp:
                        text = resp.decode(errors='ignore')
                        if 'OK' in text or 'ERROR' in text:
                            print(f'FOUND! Baud={baud}, {bytesize}{parity_char(parity)}{stop}')
                            print(text)
                            sys.exit(0)
                    ser.close()
                except:
                    pass
