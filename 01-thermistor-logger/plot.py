#!/usr/bin/env python3
"""Plot thermistor vs DHT11. Usage: python plot.py data/room.csv"""
import csv
import math
import sys
import matplotlib
matplotlib.use("Agg")          # no display: render straight to a file
import matplotlib.pyplot as plt

path = sys.argv[1]
t_min, therm, dht = [], [], []
with open(path) as f:
    for row in csv.DictReader(f):
        try:
            th, dh = float(row["t_therm_c"]), float(row["t_dht_c"])
        except ValueError:
            continue
        if math.isnan(th) or math.isnan(dh):
            continue             # DHT11 read failed on this line
        t_min.append(int(row["ms"]) / 60000)
        therm.append(th)
        dht.append(dh)

diff = [a - b for a, b in zip(therm, dht)]
mean = sum(diff) / len(diff)
mae = sum(abs(d) for d in diff) / len(diff)
print(f"{len(diff)} samples | mean offset {mean:+.2f} C | "
      f"mean |diff| {mae:.2f} C | max |diff| {max(map(abs, diff)):.2f} C")

fig, (ax1, ax2) = plt.subplots(2, 1, sharex=True, figsize=(9, 6))
ax1.plot(t_min, therm, label="Thermistor (Steinhart-Hart)")
ax1.plot(t_min, dht, label="DHT11", drawstyle="steps-post")
ax1.set_ylabel("Temperature (°C)")
ax1.legend()
ax1.grid(alpha=0.3)
ax2.plot(t_min, diff)
ax2.axhline(0, color="gray", lw=0.8)
ax2.set_ylabel("Thermistor − DHT11 (°C)")
ax2.set_xlabel("Time (min)")
ax2.grid(alpha=0.3)
fig.tight_layout()
out = path.rsplit(".", 1)[0] + ".png"
fig.savefig(out, dpi=150)
print("Saved", out)
