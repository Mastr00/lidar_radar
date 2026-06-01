<h1 align="center">ESP32 LiDAR 8×8 Radar</h1>

<p align="center">
  Real-time 3D radar built on an ESP32-S3 and a VL53L5CX Time-of-Flight sensor, streamed over WebSockets to a browser-based visualizer hosted directly on-device.
</p>

<p align="center">
  <img alt="Platform" src="https://img.shields.io/badge/platform-ESP32--S3-blue">
  <img alt="Framework" src="https://img.shields.io/badge/framework-Arduino-00979D">
  <img alt="Build System" src="https://img.shields.io/badge/build-PlatformIO-FF7F00">
  <img alt="Language" src="https://img.shields.io/badge/language-C%2B%2B%20%7C%20JS-yellow">
  <img alt="License" src="https://img.shields.io/badge/license-MIT-green">
</p>

## Overview

This project turns an [ESP32-S3](https://www.espressif.com/en/products/socs/esp32-s3) and a [SparkFun VL53L5CX](https://www.sparkfun.com/products/18642) multi-zone Time-of-Flight sensor into a self-contained radar appliance. The microcontroller polls the 8×8 ranging matrix at 15 Hz, encodes each frame as a compact JSON array, and pushes it to connected browsers over a WebSocket served by [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer). The web UI — vanilla HTML/CSS/JS rendered to two HTML5 canvases — paints both a polar 2D sweep and a 3D point cloud, with audio feedback for nearby targets. The full firmware, web assets, and WebSocket transport ship on a single device with no external infrastructure.

## Features

- 8×8 (64-zone) ranging at 15 Hz with continuous mode and 400 kHz I²C
- WebSocket streaming with a pre-allocated JSON buffer to avoid heap churn in the hot loop
- Dual-view client: 2D polar radar plus 3D point cloud rendered on `<canvas>`
- Throttled audio feedback (Web Audio API) keyed to closest target distance
- On-device static asset hosting via SPIFFS — no build step, no external CDN
- Boot-time I²C scanner with diagnostic output for hardware troubleshooting
- Per-zone validity filtering using `target_status`, `signal_per_spad`, and a 50–4000 mm range gate

## Tech Stack

| Layer            | Technology                                                                                          |
| ---------------- | --------------------------------------------------------------------------------------------------- |
| MCU              | [Espressif ESP32-S3-DevKitC-1](https://www.espressif.com/en/products/devkits/esp32-s3-devkitc-1)    |
| Sensor           | [SparkFun VL53L5CX (Qwiic)](https://www.sparkfun.com/products/18642)                                |
| Firmware framework | [Arduino-ESP32](https://github.com/espressif/arduino-esp32)                                       |
| Build system     | [PlatformIO](https://platformio.org/) (`platform = espressif32`)                                    |
| HTTP / WS server | [ESPAsyncWebServer](https://github.com/ESP32Async/ESPAsyncWebServer) + [AsyncTCP](https://github.com/ESP32Async/AsyncTCP) |
| Sensor driver    | [SparkFun VL53L5CX Arduino Library `^1.0.2`](https://github.com/sparkfun/SparkFun_VL53L5CX_Arduino_Library) |
| On-device FS     | [SPIFFS](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/storage/spiffs.html) (16 MB flash, QIO/OPI) |
| Client           | Vanilla HTML5 + Canvas 2D + [Web Audio API](https://developer.mozilla.org/docs/Web/API/Web_Audio_API) |

## Architecture

```
radar/
├── platformio.ini          # Board, framework, lib_deps, build flags (PSRAM/OPI, 16 MB flash)
├── src/
│   └── main.cpp            # Firmware: I²C scan, sensor init, WiFi, WebServer, WebSocket loop
├── data/                   # SPIFFS image — uploaded separately from firmware
│   ├── index.html          # Two-canvas layout
│   ├── style.css           # Dark radar theme
│   └── app.js              # WebSocket client, 2D polar render, 3D point cloud, audio cues
├── include/                # Project-local headers (empty placeholder)
├── lib/                    # Project-local libraries (empty placeholder)
└── test/                   # PlatformIO Unit Testing tree (empty placeholder)
```

Request flow:

```
 ┌──────────────┐  I²C 400kHz   ┌──────────────┐  WebSocket /ws   ┌──────────────┐
 │  VL53L5CX    │ ────────────▶ │  ESP32-S3    │ ───────────────▶ │   Browser    │
 │ 8×8 ToF zones│   64 zones    │ Async server │   JSON [d0..d63] │ Canvas 2D/3D │
 └──────────────┘   @ 15 Hz     │  + SPIFFS    │                  │   + audio    │
                                └──────┬───────┘                  └──────────────┘
                                       │ HTTP GET /
                                       ▼ index.html, style.css, app.js
```

## Getting Started

### Prerequisites

| Tool                                                                                            | Minimum version | Notes                                       |
| ----------------------------------------------------------------------------------------------- | --------------- | ------------------------------------------- |
| [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html)           | 6.1             | Standalone CLI or the VS Code extension     |
| [Python](https://www.python.org/)                                                               | 3.9             | Required by PlatformIO Core                 |
| ESP32-S3 USB driver                                                                             | latest          | CP210x / CH343 depending on the dev board   |

### Hardware wiring

| VL53L5CX | ESP32-S3 |
| -------- | -------- |
| VIN      | 3.3 V    |
| GND      | GND      |
| SDA      | GPIO 8   |
| SCL      | GPIO 9   |

### Configuration

WiFi credentials are compiled into the firmware. Edit `src/main.cpp` before flashing:

| Variable   | Scope              | Description                                       |
| ---------- | ------------------ | ------------------------------------------------- |
| `ssid`     | `src/main.cpp:10`  | 2.4 GHz SSID the ESP32 will join                  |
| `password` | `src/main.cpp:11`  | WPA2 passphrase for the SSID above                |

> Do not commit real credentials. The repository ships with placeholder values (`YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`) and the file is intended to be edited locally.

### Install and flash

```bash
git clone https://github.com/Mastr00/lidar_radar.git
cd lidar_radar

# 1. Build and upload the firmware
pio run --target upload

# 2. Upload the SPIFFS image (index.html, style.css, app.js)
pio run --target uploadfs

# 3. Open the serial monitor to read the assigned IP
pio device monitor
```

Once the device prints `=== Système Prêt ===` and an IP address, open `http://<device-ip>/` from any host on the same network.

## Available Commands

| Command                            | Purpose                                                          |
| ---------------------------------- | ---------------------------------------------------------------- |
| `pio run`                          | Compile the firmware                                             |
| `pio run --target upload`          | Flash the firmware over USB                                      |
| `pio run --target uploadfs`        | Build and flash the SPIFFS image from `data/`                    |
| `pio run --target clean`           | Remove build artifacts                                           |
| `pio device monitor`               | Open serial monitor at 115200 baud                               |
| `pio device list`                  | Enumerate connected serial ports                                 |
| `pio test`                         | Run PlatformIO unit tests (none defined yet)                     |

## Testing

The `test/` directory is wired for [PlatformIO Unit Testing](https://docs.platformio.org/en/latest/advanced/unit-testing/index.html) but currently empty. Run the harness against the device with:

```bash
pio test -e esp32-s3-devkitc-1
```

## Deployment

This is firmware, not a hosted application — "deployment" means flashing a physical board.

1. Connect the ESP32-S3-DevKitC-1 over USB. Confirm enumeration with `pio device list`.
2. Edit `ssid` and `password` in `src/main.cpp` for the target WiFi network.
3. Run `pio run --target upload` to flash the firmware binary.
4. Run `pio run --target uploadfs` to flash the SPIFFS image — the firmware will fail to serve the UI without it.
5. Open `pio device monitor` and capture the assigned IP address from the boot log (e.g. `192.168.1.50`).
6. Browse to `http://<device-ip>/` from a client on the same 2.4 GHz network.

For fleet deployment, build the firmware once with `pio run`, then use `esptool.py` to push the resulting binaries from `.pio/build/esp32-s3-devkitc-1/firmware.bin` and `spiffs.bin` to each board.

## Security

This device is designed for trusted LAN deployment. The relevant posture is:

- **Credentials are compiled in** (`src/main.cpp:10-11`). Anyone with read access to the binary can recover the WiFi passphrase via `strings`. Treat the firmware image as a secret.
- **No transport encryption.** The HTTP server and WebSocket run on plain `ws://` / `http://`. Do not expose the device to the public internet or route it through a port-forward.
- **No authentication.** The `/ws` endpoint and `/` static assets are open to any host that can reach the device on the LAN.
- **No rate limiting.** `ws.cleanupClients()` is called every loop iteration but there is no cap on concurrent clients or message size.
- **Input handling.** The WebSocket handler is a no-op (`ws.onEvent([](){})`) — the device only emits frames and never parses inbound messages, which removes a class of injection vectors.

For any deployment outside a controlled network, terminate TLS upstream, place the device behind a reverse proxy with authentication, and rotate the WiFi credentials before distribution.

## License

Released under the [MIT License](LICENSE).

## Contact

Maintainer: **Mehdi Mamdouh** — [github.com/Mastr00](https://github.com/Mastr00)
Issues and feature requests: [github.com/Mastr00/lidar_radar/issues](https://github.com/Mastr00/lidar_radar/issues)
