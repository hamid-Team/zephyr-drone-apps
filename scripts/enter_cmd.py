import serial, time, sys
ser = serial.Serial(sys.argv[1], 9600, timeout=1)
time.sleep(1)          # guard before
ser.write(b"+++")
time.sleep(1)          # guard after
ser.write(b"AT\r\n")
time.sleep(0.5)
print(ser.read(ser.in_waiting).decode())
ser.close()
