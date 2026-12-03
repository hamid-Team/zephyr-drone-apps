#!/usr/bin/env python3
import time
from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyACM1', baud=115200)
master.wait_heartbeat()
print("Connected.")

# Read current values
params = ['SERIAL1_PROTOCOL', 'SERIAL1_BAUD', 'MAV1_EXTRA1', 'MAV1_EXTRA2', 'MAV1_EXTRA3', 'MAV1_POSITION', 'MAV_GCS_SYSID']
print("Current parameters:")
for p in params:
    master.mav.param_request_read_send(master.target_system, master.target_component, p.encode(), -1)
    msg = master.recv_match(type='PARAM_VALUE', blocking=True, timeout=2)
    if msg:
        print(f"{msg.param_id} = {msg.param_value}")

# Now set them to the desired values (just in case)
desired = {
    'SERIAL1_PROTOCOL': 1,       # Try MAVLink1
    'SERIAL1_BAUD': 115,
    'MAV1_EXTRA1': 10,
    'MAV1_EXTRA2': 10,
    'MAV1_EXTRA3': 5,
    'MAV1_POSITION': 5,
    'MAV_GCS_SYSID': 255,
}
print("\nSetting parameters...")
for k, v in desired.items():
    master.mav.param_set_send(master.target_system, master.target_component, k.encode(), float(v), mavutil.mavlink.MAV_PARAM_TYPE_REAL32)
    time.sleep(0.2)

# Also try SR1_EXTRA1 (if it exists)
print("Setting SR1_EXTRA1=10 (if it exists)...")
master.mav.param_set_send(master.target_system, master.target_component, b'SR1_EXTRA1', 10.0, mavutil.mavlink.MAV_PARAM_TYPE_REAL32)
time.sleep(0.2)
master.mav.param_set_send(master.target_system, master.target_component, b'SR1_EXTRA2', 10.0, mavutil.mavlink.MAV_PARAM_TYPE_REAL32)
time.sleep(0.2)
master.mav.param_set_send(master.target_system, master.target_component, b'SR1_EXTRA3', 5.0, mavutil.mavlink.MAV_PARAM_TYPE_REAL32)

# Save and reboot
print("Saving and rebooting...")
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
print("Reboot sent. Wait 10s and then reconnect STM32 to TELEM1.")
master.close()
