#!/usr/bin/env python3
"""
MAVLink communication over SIK radio (115200 baud).
Based on the successful mavproxy connection.
"""

import time
import sys
import argparse
from pymavlink import mavutil

# Default settings (match mavproxy success)
DEFAULT_BAUD = 115200
DEFAULT_PORT = '/dev/ttyUSB0'
SOURCE_SYSTEM = 255
TARGET_SYSTEM = 1
TARGET_COMPONENT = 1

class MAVLinkSIK:
    def __init__(self, port=DEFAULT_PORT, baud=DEFAULT_BAUD):
        self.port = port
        self.baud = baud
        self.master = None

    def connect(self):
        """Connect to the ground radio and wait for heartbeat."""
        print(f"Connecting to {self.port} at {self.baud} baud...")
        self.master = mavutil.mavlink_connection(self.port, baud=self.baud,
                                                  source_system=SOURCE_SYSTEM,
                                                  target_system=TARGET_SYSTEM,
                                                  target_component=TARGET_COMPONENT)
        try:
            self.master.wait_heartbeat(timeout=10)
            print(f"✅ Connected! Pixhawk system ID: {self.master.target_system}, comp: {self.master.target_component}")
            return True
        except Exception as e:
            print(f"❌ Failed to get heartbeat: {e}")
            return False

    def receive_loop(self, duration=None):
        """Receive and print MAVLink messages."""
        start = time.time()
        while True:
            if duration and (time.time() - start) > duration:
                break
            msg = self.master.recv_match(blocking=True, timeout=0.1)
            if msg:
                print(msg)
            # Optional: print a dot to show activity
            # else:
            #     sys.stdout.write('.')
            #     sys.stdout.flush()

    def close(self):
        if self.master:
            self.master.close()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('-p', '--port', default=DEFAULT_PORT)
    parser.add_argument('-b', '--baud', type=int, default=DEFAULT_BAUD)
    parser.add_argument('--listen', type=float, help='Listen for N seconds')
    args = parser.parse_args()

    radio = MAVLinkSIK(port=args.port, baud=args.baud)
    if not radio.connect():
        sys.exit(1)

    if args.listen is None:
        print("Listening indefinitely (press Ctrl+C to stop)...")
        try:
            radio.receive_loop()
        except KeyboardInterrupt:
            pass
    else:
        radio.receive_loop(args.listen)

    radio.close()

if __name__ == '__main__':
    main()
