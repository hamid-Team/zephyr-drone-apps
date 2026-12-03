from pymavlink import mavutil

# Connect to the serial port
master = mavutil.mavlink_connection('/dev/ttyUSB0', baud=115200)

print("Waiting for heartbeat...")
master.wait_heartbeat(timeout=5)

if master.target_system == 0:
    print("No heartbeat received!")
    exit(1)

print(f"Connected to system {master.target_system}, component {master.target_component}")

# Send ARM command
print("Sending ARM command...")
master.mav.command_long_send(
    master.target_system,
    master.target_component,
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,  # confirmation
    1,  # param1: arm (1)
    0, 0, 0, 0, 0, 0
)

# Wait for ACK
print("Waiting for ACK...")
ack = master.recv_match(type='COMMAND_ACK', blocking=True, timeout=5)
if ack:
    print(f"ACK received: {ack}")
else:
    print("No ACK received")
