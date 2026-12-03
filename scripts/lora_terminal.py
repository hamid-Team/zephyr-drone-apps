#!/usr/bin/env python3
# lora_terminal.py – Interactive serial terminal for DX‑LR02

import serial
import sys
import time
import threading

def main():
    if len(sys.argv) < 2:
        print("Usage: python lora_terminal.py <port> [baudrate]")
        print("Example: python lora_terminal.py /dev/ttyUSB0 9600")
        return

    port = sys.argv[1]
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 9600

    try:
        ser = serial.Serial(port, baud, timeout=0.1)
        print(f"✅ Connected to {port} at {baud} baud.")
    except Exception as e:
        print(f"❌ Could not open {port}: {e}")
        return

    print("\n📡 Terminal ready. Type commands and press Enter.")
    print("   Special: type '+++' (no Enter) and wait 1s to enter command mode.")
    print("   Type 'exit' to quit.\n")

    # Thread to read from serial and print responses
    def reader():
        while True:
            if ser.in_waiting:
                data = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
                sys.stdout.write(data)
                sys.stdout.flush()
            time.sleep(0.01)

    thread = threading.Thread(target=reader, daemon=True)
    thread.start()

    try:
        while True:
            cmd = input()
            if cmd.lower() == 'exit':
                break
            if cmd == '+++':
                # Send +++ with guard times
                time.sleep(1)
                ser.write(b'+++')
                time.sleep(1)
                continue
            ser.write((cmd + '\r\n').encode('utf-8'))
    except KeyboardInterrupt:
        pass
    finally:
        ser.close()
        print("\nDisconnected.")

if __name__ == "__main__":
    main()
