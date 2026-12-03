#!/usr/bin/env python3
import time
from pymavlink import mavutil

port = '/dev/ttyACM1'
bauds = [115200, 57600, 38400, 9600]

for baud in bauds:
    print(f"Trying {port} at {baud}...")
    try:
        master = mavutil.mavlink_connection(port, baud=baud, timeout=1)
        start = time.time()
        while time.time() - start < 3:
            msg = master.recv_match(type='HEARTBEAT', blocking=True, timeout=0.5)
            if msg:
                print(f"✅ Found Pixhawk on {port} at {baud} baud!")
                master.close()
                exit(0)
    except Exception as e:
        print(f"  Error: {e}")
print("❌ Could not find Pixhawk.")
