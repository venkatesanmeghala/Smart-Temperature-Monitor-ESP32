# Smart Temperature Monitoring & Threshold Alert System (ESP32)

An embedded systems mini-project built using **ESP32**, **DHT22 digital temperature sensor**, and an **SSD1306 I2C OLED display**.

## Key Features
- **I2C Protocol Integration:** Interfaces with a 128x64 OLED display (`0x3C`) to show real-time temperature, threshold limit, and alert status.
- **Hysteresis Alert Control:** Activates an audio-visual alarm (Active Buzzer + Red LED) at `>= 35.0°C` and resets only when the temperature drops below `33.5°C`, preventing rapid switching/chattering.
- **External Hardware Interrupts:** Uses a GPIO interrupt with 250ms software debouncing to adjust threshold limits dynamically during runtime.
- **UART Telemetry:** Streams live sensor logs at `115200` baud rate.

## Pin Connections

| Component | ESP32 Pin | Protocol / Interface |
| :--- | :--- | :--- |
| **DHT22 Data** | GPIO 4 | Single-Wire Digital Bus |
| **OLED SDA / SCL** | GPIO 21 / GPIO 22 | I2C (`0x3C`) |
| **Active Buzzer** | GPIO 25 | Digital Output |
| **Red Alert LED** | GPIO 26 | Digital Output |
| **Threshold Button** | GPIO 14 | External Interrupt (`INPUT_PULLUP`) |

## Project Files
- `smart_temp_monitor.ino` — Commented ESP32 firmware source code
- `Smart_Temperature_Monitor_Humanized_Report-v5.docx` — Complete internship project report
