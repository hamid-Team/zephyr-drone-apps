import serial
from pymavlink import mavutil

mav = mavutil.mavlink_connection('/dev/ttyUSB0', baud=115200)

while True:
    msg = mav.recv_match(blocking=True)
    if msg:
        print(msg)
