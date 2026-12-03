#!/usr/bin/env python3
import time
from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyACM1', baud=115200)
master.wait_heartbeat()
print("Connected.")

# Read ARMING_CHECK
master.mav.param_request_read_send(master.target_system, master.target_component, b'ARMING_CHECK', -1)
msg = master.recv_match(type='PARAM_VALUE', blocking=True, timeout=2)
if msg:
    print(f"ARMING_CHECK = {msg.param_value}")
else:
    print("ARMING_CHECK not found")

# Read mode and arm status
msg = master.recv_match(type='HEARTBEAT', blocking=True, timeout=2)
if msg:
    mode = msg.custom_mode
    base_mode = msg.base_mode
    armed = (base_mode & mavutil.mavlink.MAV_MODE_FLAG_SAFETY_ARMED) != 0
    print(f"Mode: {mode}, Armed: {armed}")
master.close()
