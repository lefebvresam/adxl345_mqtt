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

## MQTT configuration

1. Copy the template (first time only):

   ```powershell
   copy include\mqtt_config.example.h include\mqtt_config.h
   ```

2. Edit `include/mqtt_config.h`:

   | Setting | Purpose |
   | --- | --- |
   | `WIFI_SSID`, `WIFI_PASSWORD` | Your Wi‑Fi network |
   | `MQTT_BROKER`, `MQTT_PORT` | Broker address (e.g. `192.168.1.10`, port `1883`) |
   | `MQTT_TOPIC` | Topic for each sample (default `home/sensor/adxl345`) |
   | `MQTT_CLIENT_ID` | Unique client name on the broker |
   | `MQTT_USER`, `MQTT_PASS` | Broker login; leave both empty if not needed |

`include/mqtt_config.h` is gitignored so passwords stay local.

Each sample is published as JSON on `MQTT_TOPIC`:

```json
{"raw":{"x":12,"y":-8,"z":256},"g":{"x":0.047,"y":-0.031,"z":0.998}}
```

## Build, Upload, Monitor (cmd + local venv)

Use Command Prompt (`cmd`) from the project root:

```bat
cd /d C:\D\mqtt
py -m venv .venv
.venv\Scripts\activate.bat
python -m pip install -U pip platformio
```

Build:

```bat
python -m platformio run
```

Upload (`COM5` example):

```bat
python -m platformio run -t upload --upload-port COM5
```

For this ZY board you usually must hold `BOOT` during upload:

1. Hold the `BOOT` button.
2. Run the upload command.
3. Keep holding `BOOT` while `Connecting.....` is shown.
4. Release `BOOT` when `Writing at 0x...` appears.

Monitor serial output:

```bat
python -m platformio device monitor -b 115200 --port COM5
```

## Serial output

Every **250 ms** the board prints one line at **115200** baud. Example:

```text
raw x=    12 y=    -8 z=   256 | g x=   0.047 y=  -0.031 z=   0.998
```

**What the sensor measures:** how much the board is accelerated along its **X**, **Y**, and **Z** arrows. That is **not** compass direction or “which way am I facing” — only push/pull along each axis.

| Part | Meaning |
| --- | --- |
| `raw x`, `raw y`, `raw z` | Same thing as numbers from the chip (good for logging or your own math) |
| `g x`, `g y`, `g z` | Same values in **g** (multiples of Earth gravity). **1.0** ≈ as strong as gravity |

Gravity always counts as acceleration too. So even when you hold the board still, you still see about **1 g** — it is not “zero when idle”.

### Examples (rough values)

**Board flat on a table, Z axis pointing up**

```text
g x≈0   g y≈0   g z≈+1.0
```

Gravity pulls along +Z. X and Y are near zero.

**Same board, tilted 45°**

```text
g x≈0   g y≈0.7   g z≈0.7
```

Gravity is split between axes. The numbers changed because the board **tilted**, not because it sped across the table — but the sensor still reports **acceleration**, not a built-in “angle” field.

**You shake the board**

All three `g` values jump around. Now you see **tilt + real movement** mixed together.

**Takeaway:** use `g` to see “how strong along each axis”. When still, that mostly shows **tilt vs gravity**. When moving, do not treat the numbers as pure orientation.

## Raspberry Pi Wi‑Fi Access Point (IoT) docs

If you want a Raspberry Pi to expose an **IoT access point** (SSID) and provide **internet access** to connected devices (NAT/router mode), see:

- `docs/pi-access-point/00-overview-and-assumptions.md`
