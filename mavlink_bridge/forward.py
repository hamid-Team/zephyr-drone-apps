import serial
import socket
import time

ser = serial.Serial('/dev/ttyUSB0', 115200, timeout=0.1)
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

print("Forwarding /dev/ttyUSB0 -> UDP 127.0.0.1:14550")
while True:
    data = ser.read(1024)
    if data:
        sock.sendto(data, ('127.0.0.1', 14550))
        print(f"Sent {len(data)} bytes, first byte: 0x{data[0]:02x}")
