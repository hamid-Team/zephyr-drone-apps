# lora_commander_fixed.py – with auto-configuration
import serial
import sys
import time

def send_at(ser, cmd, timeout=0.5):
    ser.write((cmd + "\r\n").encode('utf-8'))
    time.sleep(timeout)
    if ser.in_waiting:
        return ser.read(ser.in_waiting).decode('utf-8', errors='ignore').strip()
    return ""

def main():
    if len(sys.argv) < 2:
        print("Usage: python lora_commander_fixed.py <port> [baudrate]")
        return
    port = sys.argv[1]
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 9600

    try:
        ser = serial.Serial(port, baud, timeout=2)
        print(f"✅ Connected to {port} at {baud} baud.")
    except Exception as e:
        print(f"❌ Could not open {port}: {e}")
        return

    # ---- Configure the PC LoRa module ----
    print("⚙️ Configuring PC LoRa module...")
    config_cmds = [
        "AT",
        "AT+ADDRESS=2",          # different from drone (1)
        "AT+NETWORKID=5",
        "AT+BAND=915000000",
        "AT+PARAMETER=12,7,1,4",
        "AT+UART=9600,8,1,0,0"
    ]
    for cmd in config_cmds:
        resp = send_at(ser, cmd)
        if resp:
            print(f"📟 {cmd} → {resp}")
        else:
            print(f"⚠️ No response to {cmd}")

    print("\n📡 Commands: ARM, DISARM, THROTTLE=<0‑100>, SET_TARGET=<roll>,<pitch>,<yaw>, STATUS, SENSORS, RESTART")
    print("💡 Type 'exit' to quit.\n")

    while True:
        cmd = input("> ").strip()
        if cmd.lower() == "exit":
            break
        if not cmd:
            continue

        ser.write((cmd + "\r\n").encode('utf-8'))
        # Wait up to 2 seconds for a response
        response = ""
        start = time.time()
        while time.time() - start < 2.0:
            if ser.in_waiting:
                response += ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            time.sleep(0.05)
        if response:
            print(f"📨 {response}")
        else:
            print("⏳ No response (drone may not be listening)")

    ser.close()
    print("🔌 Disconnected.")

if __name__ == "__main__":
    main()
