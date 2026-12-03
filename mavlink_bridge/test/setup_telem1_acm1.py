#!/usr/bin/env python3
import time
from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyACM1', baud=115200)
print("Waiting for heartbeat...")
master.wait_heartbeat()
print("Connected!")

params = {
    "SERIAL1_PROTOCOL": 2,
    "SERIAL1_BAUD": 115,
    "MAV1_EXTRA1": 10,
    "MAV1_EXTRA2": 10,
    "MAV1_EXTRA3": 5,
    "MAV1_POSITION": 5,
    "MAV_GCS_SYSID": 255,
    # If you plan to move SIK to TELEM2, also set:
    "SERIAL2_PROTOCOL": 1,      # or 2
    "SERIAL2_BAUD": 57600,      # match your SIK baud (adjust if needed)
}

for name, val in params.items():
    print(f"Setting {name} = {val}...")
    master.mav.param_set_send(
        master.target_system,
        master.target_component,
        name.encode('utf-8'),
        float(val),
        mavutil.mavlink.MAV_PARAM_TYPE_REAL32
    )
    time.sleep(0.3)

print("\nVerifying...")
for name in params:
    master.mav.param_request_read_send(
        master.target_system,
        master.target_component,
        name.encode('utf-8'),
        -1
    )
    time.sleep(0.2)
    msg = master.recv_match(type='PARAM_VALUE', blocking=True, timeout=2)
    if msg:
        print(f"{msg.param_id} = {msg.param_value}")
    else:
        print(f"Failed to read {name}")

print("\nSaving and rebooting...")
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_PREFLIGHT_STORAGE,
    0,
    0, 0,0,0,0,0,0
)
time.sleep(1)
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_PREFLIGHT_REBOOT_SHUTDOWN,
    0,
    1, 0,0,0,0,0,0
)
print("Reboot sent. Wait ~10s.")
master.close()
