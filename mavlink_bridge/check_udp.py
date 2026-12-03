import socket

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(('0.0.0.0', 14551))  # use a different port to avoid QGC conflict

data, addr = sock.recvfrom(1024)
print(f"Received {len(data)} bytes from {addr}")
print(f"First byte: 0x{data[0]:02x} (should be 0xFD for MAVLink v2)")

if data[0] == 0xFD:
    print("✅ Valid MAVLink v2 packet detected!")
else:
    print("❌ Not a MAVLink packet – data may be corrupted.")
