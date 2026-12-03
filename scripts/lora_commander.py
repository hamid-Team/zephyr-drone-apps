# lora_commander.py – send commands to drone via LoRa
# Usage: python lora_commander.py <port> [baudrate]
# Example: python lora_commander.py COM3 9600

import serial
import sys
import time

def main():
    if len(sys.argv) < 2:
        print("Usage: python lora_commander.py <port> [baudrate]")
        print("Example: python lora_commander.py COM3 9600")
        return

    port = sys.argv[1]
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 9600

    try:
        ser = serial.Serial(port, baud, timeout=1)
        print(f"✅ Connected to {port} at {baud} baud.")
        print("📡 Commands: ARM, DISARM, THROTTLE=<0-100>, SET_TARGET=<roll>,<pitch>,<yaw>, STATUS, SENSORS, RESTART")
        print("💡 Type 'exit' to quit.\n")
    except Exception as e:
        print(f"❌ Could not open {port}: {e}")
        return

    # Send a test ping to verify connection
    ser.write(b"PING\r\n")
    time.sleep(0.5)
    if ser.in_waiting:
        resp = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
        print(f"📨 Response: {resp}")

    while True:
        cmd = input("> ").strip()
        if cmd.lower() == "exit":
            break
        if not cmd:
            continue

        # Add newline and send
        ser.write((cmd + "\r\n").encode('utf-8'))
        time.sleep(0.3)

        # Read any immediate response
        if ser.in_waiting:
            resp = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            if resp:
                print(f"📨 {resp}")

    ser.close()
    print("🔌 Disconnected.")

if __name__ == "__main__":
    main()
