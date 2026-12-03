#!/usr/bin/env python3
"""
Send MANUAL_CONTROL messages to Pixhawk over SIK radio.
Optionally arm the Pixhawk first.
"""

import time
from pymavlink import mavutil

# SIK radio connection (ground radio)
PORT = '/dev/ttyUSB0'
BAUD = 115200

print(f"Connecting to {PORT} at {BAUD} baud...")
master = mavutil.mavlink_connection(PORT, baud=BAUD)

# Wait for heartbeat
try:
    master.wait_heartbeat(timeout=10)
    print("✅ Connected.")
except Exception as e:
    print(f"❌ Failed to connect: {e}")
    exit(1)

# ---- Optional: arm the Pixhawk ----
print("Sending arm command...")
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,          # confirmation
    1,          # param1 = 1 (arm)
    0, 0, 0, 0, 0, 0
)
time.sleep(2)

# Check arm status
msg = master.recv_match(type='HEARTBEAT', blocking=True, timeout=2)
if msg:
    armed = (msg.base_mode & mavutil.mavlink.MAV_MODE_FLAG_SAFETY_ARMED) != 0
    print(f"Armed: {armed}")
else:
    print("Could not read arm status.")

# ---- Send MANUAL_CONTROL ----
# Values: roll, pitch, throttle (0..1000), yaw, buttons
roll = 0
pitch = 0
throttle = 200   # 20% of 1000
yaw = 0
buttons = 0

print(f"Sending MANUAL_CONTROL: roll={roll}, pitch={pitch}, throttle={throttle}, yaw={yaw}")
master.mav.manual_control_send(
    master.target_system,
    roll,
    pitch,
    throttle,
    yaw,
    buttons
)

# Optionally, hold the command for a few seconds
time.sleep(30)

# Disarm (optional)
#print("Disarming...")
#master.mav.command_long_send(
#    master.target_system,
#    master.target_component,
#    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
#    0,
#    0, 0,0,0,0,0,0
#)

print("Done.")
master.close()
