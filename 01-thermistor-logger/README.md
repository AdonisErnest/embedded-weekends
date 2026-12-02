# 01 – Thermistor logger with Python on Linux

An Arduino Uno reads a 10 kΩ NTC thermistor, converts it to °C with the Steinhart-Hart
equation, and streams CSV over UART together with a DHT11 reference. A Python logger on
Ubuntu Linux records the stream with pyserial, and a matplotlib script plots and compares
the two sensors.

## Wiring

| From | To |
| --- | --- |
| 5V | Thermistor → A0 |
| A0 | 10 kΩ resistor → GND |
| DHT11 S / + / − | Pin 2 / 5V / GND |

The thermistor sits on the 5V side of the divider, so
R_therm = 10 kΩ × (1023 / ADC − 1). At room temperature A0 reads about 460.

## Build and run (Ubuntu)

    arduino-cli lib install "DHT sensor library" "Adafruit Unified Sensor"
    arduino-cli compile --fqbn arduino:avr:uno thermistor_logger
    arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:uno thermistor_logger
    python logger.py /dev/ttyACM0 data/room.csv     # Ctrl+C to stop
    python plot.py data/room.csv                    # prints a summary, saves a PNG

The firmware averages 16 ADC samples per reading and uses millis() for a
non-blocking 2 s sample period (the DHT11 needs at least 1 s between reads).

## Results

### Room run: 25.6 minutes, 769 samples

| Metric | Thermistor − DHT11 |
| --- | --- |
| Mean offset | −0.11 °C |
| Mean absolute difference | 0.12 °C |
| Max absolute difference | 0.44 °C |

![Room run](data/room.png)

The DHT11's datasheet only claims about ±2 °C accuracy, so this shows the two sensors
**agree** closely, not that either is accurate to 0.1 °C.

**The thermistor moves in steps of about 0.09 °C.** That's the 10-bit ADC's resolution:
near room temperature one count (462 vs 463) changes the computed resistance by about
48 Ω, which is roughly 0.09 °C on this thermistor's curve. Most of the jitter in the
blue line is single-count flips, not real temperature changes.

### Step response (pinch test): 4.5 minutes, 136 samples

Baseline for 2 minutes, pinch the thermistor bead for about 1 minute, then release.

![Pinch test](data/pinch.png)

- **Baseline:** thermistor 22.3 °C vs DHT11 22.1–22.2 °C (within about 0.2 °C).
- **Heating:** 22.4 → 28.9 °C in one reading (about 2 s) and 30.5 °C within about 4 s,
  peaking near 31.6 °C.
- **Cooling:** back about 63% of the way to baseline in roughly 12 s after release, and
  at baseline about 1 minute later.
- **DHT11:** barely moved (22.1 → 22.3 °C), since only the thermistor was touched.

Heating is much faster than cooling because skin contact conducts heat straight into the
bead, while after release it can only lose heat to still air.

## What I learned / would change

- On a breadboard turned lengthwise, each numbered row (a–e) is one connected strip; my
  first layout put both legs of a part in the same row, which shorted it out. An ADC
  reading of exactly 0 meant the thermistor wasn't connected and the 10 kΩ was pulling
  A0 to GND.
- The Steinhart-Hart coefficients are generic 10 kΩ NTC values. Next step: calibrate my
  own A, B and C from three known temperatures (ice water, room, warm water).
- A 12-bit ADC (like the STM32's) would cut the step size to about 0.02 °C for the Baja
  version.
