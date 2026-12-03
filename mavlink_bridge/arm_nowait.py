from pymavlink import mavutil

master = mavutil.mavlink_connection('/dev/ttyUSB2', baud=115200)

# Send ARM command directly (no heartbeat wait)
print("Sending ARM command...")
master.mav.command_long_send(
    255,           # target system (your board)
    190,           # target component
    mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM,
    0,             # confirmation
    1,             # param1: arm (1)
    0, 0, 0, 0, 0, 0
)

# Wait for ACK
print("Waiting for ACK...")
ack = master.recv_match(type='COMMAND_ACK', blocking=True, timeout=5)
if ack:
    print(f"ACK received: {ack}")
else:
    print("No ACK received")
