# lora_listener.py – listen for incoming LoRa data
import serial
import sys
import time

def main():
    if len(sys.argv) < 2:
        print("Usage: python lora_listener.py <port> [baudrate]")
        return
    port = sys.argv[1]
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 9600

    try:
        ser = serial.Serial(port, baud, timeout=0.5)
        print(f"✅ Listening on {port} at {baud} baud.")
    except Exception as e:
        print(f"❌ Could not open {port}: {e}")
        return

    print("📡 Waiting for data... (press Ctrl+C to stop)\n")
    try:
        while True:
            if ser.in_waiting:
                data = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
                print(data, end='')
            time.sleep(0.01)
    except KeyboardInterrupt:
        print("\nStopped.")
    ser.close()

if __name__ == "__main__":
    main()
