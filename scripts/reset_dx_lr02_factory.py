#!/usr/bin/env python3
"""
Factory reset script for DX‑LR02 LoRa module.
Sends AT commands over serial to restore factory defaults.

Usage:
    python3 reset_dx_lr02_factory.py -p /dev/ttyUSB0 [-b 9600]

If baud rate is not provided, the script will try common values (9600, 115200, 57600, 38400, 19200).
"""

import serial
import time
import sys
import argparse

# Common factory default baud rates to try if not specified
DEFAULT_BAUDRATES = [9600, 115200, 57600, 38400, 19200, 4800]

def send_at_command(ser, cmd, timeout=2):
    """Send an AT command with CR+LF and read response."""
    ser.write((cmd + '\r\n').encode())
    time.sleep(0.2)
    response = ser.read_all().decode(errors='ignore')
    # Wait a bit longer if needed
    start = time.time()
    while time.time() - start < timeout:
        if ser.in_waiting:
            response += ser.read(ser.in_waiting).decode(errors='ignore')
        time.sleep(0.05)
    return response.strip()

def enter_command_mode(ser):
    """Send +++ escape sequence to enter command mode."""
    # Guard time: pause before
    time.sleep(1)
    # Send +++ without newline
    ser.write(b'+++')
    time.sleep(0.1)  # small delay for transmission
    # Guard time: pause after
    time.sleep(1)
    # Read any response
    response = ser.read_all().decode(errors='ignore')
    # The module may respond with "Entry AT" or similar
    if 'Entry AT' in response or '+AT' in response or 'OK' in response:
        print("Entered command mode successfully.")
        return True
    else:
        # Sometimes no response but it may still be in command mode; test with AT
        ser.write(b'AT\r\n')
        time.sleep(0.5)
        test = ser.read_all().decode(errors='ignore')
        if 'OK' in test:
            print("Entered command mode (verified with AT).")
            return True
        else:
            print("Failed to enter command mode. Response:", repr(response))
            return False

def reset_module(ser):
    """Send factory reset and reboot commands."""
    # Send reset command
    reset_cmds = ['AT+CRESTORE', 'AT+RESTORE']
    reset_ok = False
    for cmd in reset_cmds:
        print(f"Trying reset command: {cmd}")
        resp = send_at_command(ser, cmd, timeout=3)
        if 'OK' in resp:
            print(f"Reset command '{cmd}' accepted.")
            reset_ok = True
            break
        else:
            print(f"Command failed: {resp}")
    if not reset_ok:
        print("Could not reset module. Please check your module's AT command set.")
        return False

    # Send save command (optional but recommended)
    print("Saving configuration...")
    resp = send_at_command(ser, 'AT+SAVE', timeout=2)
    if 'OK' in resp:
        print("Save successful.")
    else:
        print("Save command may not be needed; continuing.")

    # Reboot the module
    print("Rebooting module...")
    reboot_cmds = ['AT+IREBOOT', 'AT+RESET']
    reboot_ok = False
    for cmd in reboot_cmds:
        resp = send_at_command(ser, cmd, timeout=3)
        if 'OK' in resp:
            print(f"Reboot command '{cmd}' accepted.")
            reboot_ok = True
            break
        else:
            print(f"Reboot command failed: {resp}")
    if not reboot_ok:
        print("Could not reboot module. Please power cycle manually.")

    return reset_ok and reboot_ok

def verify_reset(port, baud):
    """After reset, verify communication at factory defaults."""
    print(f"\nVerifying reset at {baud} baud...")
    try:
        ser = serial.Serial(port, baud, timeout=2)
        time.sleep(1)
        # Send AT and expect OK
        resp = send_at_command(ser, 'AT', timeout=2)
        if 'OK' in resp:
            print("✓ Module responded to AT. Reset successful!")
            return True
        else:
            print(f"✗ Module did not respond to AT at {baud} baud.")
            return False
    except Exception as e:
        print(f"Verification error: {e}")
        return False

def auto_detect_baudrate(port):
    """Try to find the working baud rate by sending AT and checking response."""
    for baud in DEFAULT_BAUDRATES:
        print(f"Trying baud rate {baud}...")
        try:
            ser = serial.Serial(port, baud, timeout=1)
            time.sleep(1)
            # Send AT with CR+LF
            ser.write(b'AT\r\n')
            time.sleep(0.5)
            response = ser.read_all().decode(errors='ignore')
            if 'OK' in response:
                print(f"✓ Module responds at {baud} baud.")
                ser.close()
                return baud
            ser.close()
        except Exception:
            continue
    return None

def main():
    parser = argparse.ArgumentParser(description="Factory reset DX-LR02 module.")
    parser.add_argument('-p', '--port', required=True, help="Serial port (e.g., /dev/ttyUSB0)")
    parser.add_argument('-b', '--baud', type=int, help="Baud rate (if not provided, auto-detect)")
    args = parser.parse_args()

    # Determine baud rate
    if args.baud:
        baudrates = [args.baud]
    else:
        print("No baud rate specified. Attempting auto-detection...")
        detected = auto_detect_baudrate(args.port)
        if detected:
            baudrates = [detected]
        else:
            print("Could not detect baud rate automatically. Trying common rates...")
            baudrates = DEFAULT_BAUDRATES

    success = False
    for baud in baudrates:
        print(f"\n=== Trying baud rate {baud} ===")
        try:
            ser = serial.Serial(args.port, baud, timeout=1)
            print(f"Opened {args.port} at {baud} baud.")

            # Step 1: Enter command mode
            if not enter_command_mode(ser):
                ser.close()
                continue

            # Step 2: Reset and reboot
            if not reset_module(ser):
                ser.close()
                continue

            ser.close()

            # Step 3: Verify reset
            # After reboot, wait a moment for module to restart
            print("Waiting 3 seconds for module to restart...")
            time.sleep(3)

            # Verification at the same baud rate (should be factory default now)
            if verify_reset(args.port, baud):
                print("\n✅ Factory reset completed successfully!")
                success = True
                break
            else:
                # Try other baud rates for verification (module may have changed)
                print("Verification failed at current baud, trying other rates...")
                for try_baud in DEFAULT_BAUDRATES:
                    if try_baud == baud:
                        continue
                    if verify_reset(args.port, try_baud):
                        print(f"\n✅ Module responds at {try_baud} baud after reset.")
                        print("Factory default baud rate is likely 9600.")
                        success = True
                        break
                if success:
                    break
                else:
                    print("Verification failed. Module may not have reset properly.")

        except serial.SerialException as e:
            print(f"Could not open port: {e}")
        except Exception as e:
            print(f"Unexpected error: {e}")

    if not success:
        print("\n❌ Factory reset failed. Please check:")
        print("  - Wiring (TX→RX, RX→TX, GND→GND)")
        print("  - Voltage level (3.3V/5V)")
        print("  - Antenna attached")
        print("  - Manual reset: try power cycling the module and retry.")
        sys.exit(1)

if __name__ == "__main__":
    main()
