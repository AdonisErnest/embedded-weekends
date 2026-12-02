#!/usr/bin/env python3
"""Log CSV lines from the Uno. Usage: python logger.py /dev/ttyACM0 data/run1.csv"""
import sys
import time
import serial

port, out_path = sys.argv[1], sys.argv[2]

with serial.Serial(port, 115200, timeout=2) as ser, open(out_path, "w") as f:
    time.sleep(2)                # opening the port resets the Uno; let it boot
    ser.reset_input_buffer()
    f.write("pc_time,ms,adc,r_ohm,t_therm_c,t_dht_c,rh_pct\n")
    print("Logging. Press Ctrl+C to stop.")
    try:
        while True:
            line = ser.readline().decode("ascii", errors="ignore").strip()
            if not line or line.startswith("ms") or line.count(",") != 5:
                continue         # skip blanks, the header, and partial lines
            f.write(f"{time.time():.3f},{line}\n")
            f.flush()
            print(line)
    except KeyboardInterrupt:
        print("\nStopped.")
