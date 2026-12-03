#!/usr/bin/env python3
import time
from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyACM1', baud=115200)
master.wait_heartbeat()
print("Connected.")

# Set ARMING_CHECK = 0
master.mav.param_set_send(
    master.target_system,
    master.target_component,
    b'ARMING_CHECK',
    0.0,
    mavutil.mavlink.MAV_PARAM_TYPE_REAL32
)
time.sleep(0.5)

# Set mode to STABILIZE (custom_mode = 0)
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_DO_SET_MODE,
    0,                      # confirmation
    mavutil.mavlink.MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,  # param1
    0,                      # param2 = custom_mode (0 for Stabilize)
    0, 0, 0, 0, 0           # param3-param7
)
time.sleep(2)

# Arm
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,                      # confirmation
    1,                      # param1 = 1 (arm)
    0, 0, 0, 0, 0           # param2-param7
)
time.sleep(2)

# Check arm status
msg = master.recv_match(type='HEARTBEAT', blocking=True, timeout=2)
if msg:
    armed = (msg.base_mode & mavutil.mavlink.MAV_MODE_FLAG_SAFETY_ARMED) != 0
    print(f"Armed: {armed}")
else:
    print("No heartbeat")

print("Keeping armed for 30 seconds. Monitor STM32 console.")
time.sleep(30)

# Disarm
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,
    0,  # disarm
    0, 0, 0, 0, 0
)
print("Done.")
master.close()
