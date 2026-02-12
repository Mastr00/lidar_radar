# ESP32 LiDAR 8x8 Radar

This project uses an **ESP32-S3** microcontroller and a **VL53L5CX Time-of-Flight (ToF)** 8x8 multizone ranging sensor to create a real-time 3D radar/lidar system. The data is visualized via a web interface hosted directly on the ESP32.

## Features
- **Real-time Visualization**: Displays an 8x8 grid of distance measurements.
- **WebSocket Communication**: Fast data transfer between ESP32 and the web client.
- **SPIFFS Filesystem**: Hosts the HTML, CSS, and JS files for the web interface.
- **Auto-Discovery**: Scans the I2C bus to detect the sensor.

## Hardware Requirements
- **ESP32-S3 DevKitC-1** (or compatible ESP32 board with PSRAM/OPI support if using the provided config)
- **SparkFun VL53L5CX** (Qwiic) or compatible breakout board
- Connecting wires

### Wiring
| VL53L5CX Pin | ESP32 Pin |
|--------------|-----------|
| VIN          | 3.3V      |
| GND          | GND       |
| SDA          | GPIO 8    |
| SCL          | GPIO 9    |

*Note: The I2C pins (8 and 9) are configured in the code. Ensure your board supports these or modify `Wire.begin(8, 9)` in `src/main.cpp`.*

## Software Requirements
- **PlatformIO** (VS Code Code extension recommended)
- **Framework**: Arduino
- **Libraries** (automatically installed via `platformio.ini`):
  - `ESPAsyncWebServer`
  - `AsyncTCP`
  - `SparkFun VL53L5CX Arduino Library`

## Setup & Installation

1.  **Clone the repository**:
    ```bash
    git clone <your-repo-url>
    ```

2.  **Configure WiFi**:
    - Open `src/main.cpp`.
    - Locate the lines:
      ```cpp
      const char* ssid = "YOUR_WIFI_SSID";
      const char* password = "YOUR_WIFI_PASSWORD";
      ```
    - Replace `YOUR_WIFI_SSID` and `YOUR_WIFI_PASSWORD` with your actual WiFi credentials.

3.  **Upload Filesystem Image**:
    - This project uses SPIFFS to store the web interface (`data/` folder).
    - In PlatformIO, run the task: **Platform > Upload Filesystem Image**.

4.  **Upload Firmware**:
    - Connect your ESP32 via USB.
    - Run the task: **General > Upload**.

5.  **Monitor**:
    - Open the Serial Monitor (115200 baud).
    - Reset the board.
    - Note the IP address printed in the console (e.g., `192.168.1.50`).

## Usage
1.  Ensure the ESP32 and your computer/phone are on the **same WiFi network**.
2.  Open a web browser and navigate to the IP address displayed in the Serial Monitor (e.g., `http://192.168.1.50`).
3.  You should see the visual representation of the LiDAR data.

## Troubleshooting
- **Sensor not detected**: Check wiring and I2C pull-up resistors. Ensure Vin is 3.3V.
- **WiFi connection fails**: Verify SSID and Password. Ensure 2.4GHz network (ESP32 usually doesn't support 5GHz).
- **Web page not loading**: Did you upload the Filesystem Image? (Step 3 in Setup).

## License
MIT
