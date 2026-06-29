# Ooni High Temp Logger

A temperature logger/datalogger for an Ooni Koda 12 pizza oven. Measures thermocouple temperatures, displays them on a TFT display, and publishes measurements to MQTT.

## Overview

The device measures temperatures via MAX31855 thermocouple amplifiers, displays them in real-time on an ST7789 TFT display, and publishes measurements to an MQTT broker. Users can select desired sensors via a rotary encoder and buttons, and control measurement start/stop.

### Features

- **Sensor Selection**: Menu where users can choose which of 5 sensor positions are active
- **Real-time Display**: Shows the first 2 selected sensor values
- **MQTT Publishing**: JSON messages to `ooni/stone/telemetry` every 10 seconds
- **Measurement Counter**: Displays current measurement number and MQTT connection status
- **Auto-Reconnect**: Automatic WiFi/MQTT reconnection on disconnect
- **Dummy Mode**: NUM_MAX31855_BOARDS=0 provides dummy temperatures for testing without hardware

## Hardware

- **Microcontroller**: ESP32-WROOM (or ESP32-S3-DevKitC-1)
- **Display**: ST7789 TFT LCD (320×240, usable area: 160×128)
- **Input**: Rotary encoder with button (ENC_BTN) + KEY0 pushbutton
- **Sensors**: Up to 2× MAX31855 thermocouple amplifiers + K-type thermocouples
- **Connectivity**: WiFi (Arduino WiFi library), MQTT (PubSubClient)
- **Storage**: SD card reader (preparation; not yet active)

## Pin Assignments

Configurable via `platformio.ini` build_flags. Defaults for esp32dev:

| Function | Pin | GPIO |
|----------|-----|------|
| Display BLK (backlight) | - | 2 |
| Display RST | - | 4 |
| Display CS | - | 5 |
| Display SCLK | - | 18 |
| Display MOSI | - | 23 |
| Display DC | - | 15 |
| Encoder A | - | 36 |
| Encoder B | - | 39 |
| Encoder Button | - | 35 |
| KEY0 Button | - | 0 |
| MAX31855 CLK | - | 18 |
| MAX31855 DO/MISO | - | 19 |
| MAX31855 CS Front | - | 21 |
| MAX31855 CS Rear | - | 22 |

## Controls

### Encoder + ENC_BTN
- **LongPush** (600+ ms): Toggle mode. Normal ↔ Menu
- **ShortPush** (50–250 ms): In Menu: toggle checkbox for current row

### KEY0 Button
- **MidPush** (250–700 ms): Start measurements (count from 0)
- **LongPush** (700+ ms): Stop measurements (reset counter to 0)

### Display Screens

#### Main Screen (Normal mode)
- Blue header with title "Ooni Stone" and version
- Two boxes for FRONT and REAR temperatures with labels
- Status line: `MQTT: [OK|--] METING: [<number>|STOPPED]`

#### Menu Screen (navigate with encoder)
```
> Free Air             [+] <
  Rear Top             [-]
  Rear Bottom          [-]
  Front Top            [-]
  Front Bottom         [-]
  
BTN=toggle  Long=exit
```

Select with encoder (`>` and `<` markers), toggle with ShortPush, max 2 sensors at a time

## Configuration

### Build Flags (platformio.ini)

```ini
; Number of MAX31855 boards: 0 (dummy), 1 (front real), 2 (both real)
-D NUM_MAX31855_BOARDS=0

; Default selected sensors (build flag names)
-D MAX31855_DUMMY1=\"rearTop\"
-D MAX31855_DUMMY2=\"freeAir\"

; MQTT
-D MQTT_CLIENT_ID=\"ooni-high-temp-logger\"
-D MQTT_TOPIC_BASE=\"ooni/stone\"
-D MQTT_PUBLISH_INTERVAL_MS=10000

; WiFi timing
-D WIFI_CONNECT_TIMEOUT_MS=15000
-D MQTT_CONNECT_RETRY_DELAY_MS=5000

; Button timing (milliseconds)
-D BUTTON_DEBOUNCE_MS=50
-D BUTTON_SHORT_PUSH_MAX_MS=250
-D BUTTON_MID_PUSH_MAX_MS=700
```

### Secrets (secrets.h)

```cpp
#define WIFI_SSID "YourSSID"
#define WIFI_PASSWORD "YourPassword"
#define MQTT_HOST "mqtt.example.com"
#define MQTT_USER "username"
#define MQTT_PASSWORD "password"
```

## MQTT Protocol

### Topic: `ooni/stone/telemetry`

**Payload** (JSON):
```json
{
  "meting": 42,
  "freeAir": 350.5,
  "rearTop": 280.3
}
```

- `meting`: Measurement sequence number (0++, resets on stop/start)
- Sensor fields: Only selected sensors (with their field names)
- Values: Floating point, 1 decimal place

## Operation Flow

1. **Boot**: Display shows "Applying defaults", sensor defaults from build_flags are applied
2. **Main Screen**: Shows selected sensors and their current values
3. **Open Menu**: ENC_BTN LongPush → screen displays all 5 sensor options with checkboxes
4. **Select Sensors**: Rotate encoder to navigate, ENC_BTN ShortPush to toggle on/off
5. **Close Menu**: ENC_BTN LongPush → back to Main Screen
6. **Start Measurement**: KEY0 MidPush → status: "METING: 0", publishes JSON every 10s
7. **Stop Measurement**: KEY0 LongPush → status: "METING: STOPPED"

## Build

```bash
# For ESP32-WROOM (default)
pio run -e esp32dev

# For ESP32-S3-DevKitC-1
pio run -e esp32-s3-devkitc-1

# Serial monitor
pio device monitor -e esp32dev
```

## Code Style

- **Braces**: Allman style (opening `{` on new line)
- **Indentation**: 2 spaces
- **Naming**: lowerCamelCase
- **Strings**: `std::string` (not Arduino String)
- **Comments**: `//--` above function, `} // funcName()` at closing brace

## Related Documentation

- **[PiggyBackClass API](PiggyBackClass.md)** — Display, encoder and button handler

## Changelog

### v0.2.0
- Complete menu system for sensor selection
- WiFi + MQTT authentication and publishing
- Measurement timer (MQTT update every 10s)
- Real-time measurement counter in status line
- MAX31855 support (dummy and real boards)
- Button event bug fix (event consumption in update())
- Color constants (PBC_WHITE, PBC_BLACK, etc.)

### v0.1.9
- Dummy temperatures with oscillation
- Boot screen with initialization logs
- Button handlers (stubs)
- Encoder input handling

### v0.1.7
- PiggyBackClass (was PiggyBoardDisplayClass)
- Encoder and button event detection
- Text alignment (Left/Right/Center)
