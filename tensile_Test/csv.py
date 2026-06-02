import serial
import serial.tools.list_ports
import csv
import os
import sys
from datetime import datetime
import threading

BAUD = 115200
SAVE_PATH = os.path.expanduser("~/Desktop")  

def find_port():
    ports = serial.tools.list_ports.comports()
    for p in ports:
        if "usbmodem" in p.device or "usbserial" in p.device:
            return p.device
    return None

# -------- Main --------
def main():
    port = find_port()
    if not port:
        print("not find PICO")
        sys.exit(1)

    print(f"find PICO {port}")
    ser = serial.Serial(port, BAUD, timeout=1)

    recording = False
    writer = None
    f = None
    filename = None
    count = 0

    print("\n[a] start")
    print("[b] stop and save CSV")
    print("[q] out\n")

    def keyboard_input():
        nonlocal recording, writer, f, filename, count
        while True:
            key = input().strip().lower()

            if key == 'a':
                if recording:
                    print("still record")
                else:
                    filename = os.path.join(
                        SAVE_PATH,
                        f"tensile_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
                    )
                    f = open(filename, 'w', newline='')
                    writer = csv.writer(f)
                    writer.writerow(["t_us", "S0", "S1", "S2"])
                    count = 0
                    recording = True
                    print(f"⏺  start → {filename}")

            elif key == 'b':
                if not recording:
                    print("not record yet")
                else:
                    recording = False
                    f.flush()
                    f.close()
                    print(f"stop — save {count} samples → {filename}")

            elif key == 'q':
                if recording:
                    f.flush()
                    f.close()
                    print(f"save {count} samples → {filename}")
                print("out of this record")
                os._exit(0)

    t = threading.Thread(target=keyboard_input, daemon=True)
    t.start()

    while True:
        try:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            if not line or ',' not in line:
                continue
            if recording and writer:
                writer.writerow(line.split(','))
                count += 1
                if count % 1000 == 0:
                    print(f"  {count} samples...")
        except Exception as e:
            print(f"Error: {e}")
            break

if __name__ == "__main__":
    main()