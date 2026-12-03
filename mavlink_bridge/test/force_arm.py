#!/usr/bin/env python3
import time
from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyACM1', baud=115200)
master.wait_heartbeat()
print("Connected.")

# Set mode to STABILIZE
try:
    mode_id = master.mode_mapping()['STABILIZE']
    master.mav.command_long_send(
        master.target_system,
        master.target_component,
        mavutil.mavlink.MAV_CMD_DO_SET_MODE,
        0,
        mavutil.mavlink.MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,
        mode_id,
        0, 0, 0, 0, 0   # param3-param7
    )
    print("Mode set to STABILIZE.")
    time.sleep(2)
except Exception as e:
    print(f"Could not set mode: {e}")

# Disable arming checks
master.mav.param_set_send(
    master.target_system,
    master.target_component,
    b'ARMING_CHECK',
    0.0,
    mavutil.mavlink.MAV_PARAM_TYPE_REAL32
)
time.sleep(0.5)

# Set MAV_GCS_SYSID = 1 (ensure)
master.mav.param_set_send(
    master.target_system,
    master.target_component,
    b'MAV_GCS_SYSID',
    1.0,
    mavutil.mavlink.MAV_PARAM_TYPE_REAL32
)
time.sleep(0.5)

# Save parameters
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_PREFLIGHT_STORAGE,
    0,
    0, 0, 0, 0, 0, 0, 0   # param1-param7
)
time.sleep(1)

# Arm
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,
    1, 0, 0, 0, 0, 0, 0   # param1-param7
)
time.sleep(2)

# Check arm status
msg = master.recv_match(type='HEARTBEAT', blocking=True, timeout=2)
if msg:
    base_mode = msg.base_mode
    armed = (base_mode & mavutil.mavlink.MAV_MODE_FLAG_SAFETY_ARMED) != 0
    print(f"Armed: {armed}")
else:
    print("No heartbeat.")

print("Keeping armed for 30 seconds. Monitor STM32 console.")
time.sleep(30)

# Disarm
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,
    0, 0, 0, 0, 0, 0, 0   # param1-param7
)
print("Done.")
master.close()
