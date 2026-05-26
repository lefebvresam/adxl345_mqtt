# ZY-ESP32 ADXL345 SPI Demo

This demo reads an ADXL345 accelerometer over SPI using an ESP32 with the Arduino framework.

## Wiring

| ADXL345 pin | ESP32 (ZY board) |
| --- | --- |
| GND | GND |
| VCC | `D13` / GPIO 13 (or `3V3`) |
| CS | `D12` / GPIO 12 |
| INT1 | `D14` / GPIO 14 (optional, unused) |
| INT2 | `D27` / GPIO 27 (optional, unused) |
| SDO (MISO) | `D26` / GPIO 26 |
| SDA (MOSI) | `D25` / GPIO 25 |
| SCL (SCK) | `D33` / GPIO 33 |

If your module pin order or ZY-ESP32 header order is different, edit the `PIN_ADXL_*` constants in `src/main.cpp`.

Powering a sensor from GPIO pins is only suitable for a low-current breakout module. If readings are unstable, connect ADXL345 `VCC` to `3V3` and `GND` to `GND`, then remove or ignore the GPIO power pins in the sketch.

## Build, Upload, Monitor

```powershell
pio run
pio run --target upload
pio device monitor --baud 115200
```

Expected startup output includes:

```text
ADXL345 device ID: 0xE5
Reading ADXL345 acceleration over SPI...
```

After that, the monitor prints raw axis values and approximate acceleration in g.
