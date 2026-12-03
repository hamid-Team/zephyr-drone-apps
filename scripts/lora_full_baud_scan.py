import serial
import time
import sys

port = sys.argv[1] if len(sys.argv) > 1 else '/dev/ttyUSB0'
bauds = [1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200, 230400]

for baud in bauds:
    try:
        ser = serial.Serial(port, baud, timeout=0.5)
        print(f"Testing {baud}...")
        # Wait 3 seconds for any data
        time.sleep(3)
        if ser.in_waiting:
            data = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            if data:
                print(f"✅ Data at {baud}: {data[:100]}...")
                break
        ser.close()
    except Exception as e:
        print(f"Error at {baud}: {e}")
