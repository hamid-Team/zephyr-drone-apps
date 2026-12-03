# lora_config.py – force configure PC LoRa module
import serial
import time
import sys

def send_at(ser, cmd, timeout=0.5):
    ser.write((cmd + "\r\n").encode('utf-8'))
    time.sleep(timeout)
    if ser.in_waiting:
        return ser.read(ser.in_waiting).decode('utf-8', errors='ignore').strip()
    return ""

def main():
    if len(sys.argv) < 2:
        print("Usage: python lora_config.py <port>")
        return
    port = sys.argv[1]
    baud = 9600

    try:
        ser = serial.Serial(port, baud, timeout=1)
        print(f"✅ Connected to {port}")
    except Exception as e:
        print(f"❌ Could not open {port}: {e}")
        return

    # Enter command mode with guard times
    print("🔄 Entering command mode...")
    time.sleep(1)                # guard time before +++
    ser.write(b"+++")
    time.sleep(0.3)              # guard time after +++
    # Now send AT to test
    resp = send_at(ser, "AT", 0.5)
    if resp and ("OK" in resp or "+OK" in resp):
        print("✅ Command mode entered.")
    else:
        print("⚠️ Could not enter command mode. Trying anyway...")

    # Configure
    cmds = [
        "AT+ADDRESS=2",
        "AT+NETWORKID=5",
        "AT+BAND=915000000",
        "AT+PARAMETER=12,7,1,4",
        "AT+UART=9600,8,1,0,0"
    ]
    for cmd in cmds:
        resp = send_at(ser, cmd, 0.5)
        if resp:
            print(f"📟 {cmd} → {resp}")
        else:
            print(f"⚠️ No response to {cmd}")

    ser.close()
    print("✅ Configuration complete. Now run the listener again.")

if __name__ == "__main__":
    main()
