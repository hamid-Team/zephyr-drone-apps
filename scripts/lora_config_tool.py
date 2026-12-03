#!/usr/bin/env python3
# lora_config_tool.py – Configure DX‑LR02 LoRa modules via AT commands

import serial
import serial.tools.list_ports
import time
import sys

# ===== Configuration to apply =====
DESIRED_CONFIG = {
    "ADDRESS": "2",            # use a different address for each module (e.g., 1 for drone, 2 for PC)
    "NETWORKID": "5",
    "BAND": "915000000",
    "PARAMETER": "12,7,1,4",
    "UART": "9600,8,1,0,0"
}

# ===== Serial port helpers =====

def list_ports():
    """Return a list of available serial ports."""
    ports = serial.tools.list_ports.comports()
    return [port.device for port in ports]

def send_at(ser, cmd, timeout=0.5):
    """Send an AT command and return the response (if any)."""
    ser.write((cmd + "\r\n").encode('utf-8'))
    time.sleep(timeout)
    if ser.in_waiting:
        return ser.read(ser.in_waiting).decode('utf-8', errors='ignore').strip()
    return ""

def enter_command_mode(ser, baud=9600):
    """
    Attempt to enter command mode using the +++ escape sequence.
    Returns True if successful (module responds to AT).
    """
    # Flush any pending input
    ser.reset_input_buffer()
    time.sleep(0.1)

    # Send +++ with guard times (1 second silence before and after)
    print("⏳ Attempting to enter command mode...")
    time.sleep(1)          # guard time before
    ser.write(b"+++")
    time.sleep(1)          # guard time after

    # Send AT to test
    resp = send_at(ser, "AT", 0.5)
    if resp and ("OK" in resp or "+OK" in resp):
        print("✅ Command mode entered.")
        return True
    else:
        print("❌ Failed to enter command mode (no response to AT).")
        return False

def configure_module(ser):
    """Send the desired configuration commands."""
    print("⚙️ Applying configuration...")
    cmds = [
        f"AT+ADDRESS={DESIRED_CONFIG['ADDRESS']}",
        f"AT+NETWORKID={DESIRED_CONFIG['NETWORKID']}",
        f"AT+BAND={DESIRED_CONFIG['BAND']}",
        f"AT+PARAMETER={DESIRED_CONFIG['PARAMETER']}",
        f"AT+UART={DESIRED_CONFIG['UART']}"
    ]
    for cmd in cmds:
        resp = send_at(ser, cmd)
        if resp:
            print(f"📟 {cmd} → {resp}")
        else:
            print(f"⚠️ No response to {cmd}")

def main():
    print("🔍 Available serial ports:")
    ports = list_ports()
    for i, p in enumerate(ports):
        print(f"  {i+1}. {p}")

    if not ports:
        print("❌ No serial ports found. Check connection.")
        return

    # Let user choose a port
    try:
        choice = int(input("Select port number: ")) - 1
        port = ports[choice]
    except:
        print("Invalid selection.")
        return

    # Try baud rates (DX‑LR02 usually 9600, but sometimes 115200)
    baud_rates = [9600, 115200, 57600, 38400, 19200]
    for baud in baud_rates:
        try:
            ser = serial.Serial(port, baud, timeout=1)
            print(f"\n🔌 Connected to {port} at {baud} baud.")
            if enter_command_mode(ser, baud):
                configure_module(ser)
                print("✅ Configuration complete. The module should now have the desired settings.")
                ser.close()
                return
            ser.close()
        except Exception as e:
            print(f"⚠️ Could not open {port} at {baud}: {e}")

    print("❌ Could not configure the module. It may be locked in transparent mode.")

if __name__ == "__main__":
    main()
