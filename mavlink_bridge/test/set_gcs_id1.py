#!/usr/bin/env python3
import time
from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyUSB0', baud=115200)
master.wait_heartbeat()
print("Connected.")

# Set GCS ID to 1
master.mav.param_set_send(
    master.target_system,
    master.target_component,
    b'MAV_GCS_SYSID',
    1.0,
    mavutil.mavlink.MAV_PARAM_TYPE_REAL32
)
time.sleep(0.5)

# Set stream rates for TELEM2 (SERIAL2)
params = {
    'MAV2_EXTRA1': 10,
    'MAV2_EXTRA2': 10,
    'MAV2_EXTRA3': 5,
    'MAV2_POSITION': 5,
    'MAV2_RC_CHAN': 5,
}
for name, val in params.items():
    master.mav.param_set_send(
        master.target_system,
        master.target_component,
        name.encode(),
        float(val),
        mavutil.mavlink.MAV_PARAM_TYPE_REAL32
    )
    time.sleep(0.2)

# Reboot
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_PREFLIGHT_REBOOT_SHUTDOWN,
    0,
    1, 0,0,0,0,0,0
)
print("Reboot sent.")
master.close()
