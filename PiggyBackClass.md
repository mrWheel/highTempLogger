# PiggyBackClass API Documentation

Central hardware control class for display, input (encoder + buttons), and storage (SD card preparation).

**[← Back to README.md](README.md)**

## Overview

`PiggyBackClass` is a singleton (`extern PiggyBackClass piggyBack`) that:
- **Display** (ST7789 TFT) via Adafruit GFX
- **Encoder** (A + B signals) measures and accumulates rotation deltas
- **Buttons** (ENC_BTN, KEY0) detects with debounce and event typing
- **Color inversion** handles automatically (display-specific encoding)

All methods are blocking (no interrupts).

---

## Initialization

### `begin()`

Initializes hardware: display SPI, pins, encoder state.

**Call in `setup()`:**
```cpp
piggyBack.begin();
```

**Does:**
- Sets TFT cs/dc/rst/blk pins as output
- Initializes SPI to TFT
- Configures display (init, rotation, text wrapping off)
- Initializes encoder pins (INPUT)
- Initializes button pins (INPUT_PULLUP)
- Reads initial encoder state

---

## Display Functions

### `clearScreen()`

Fills the entire usable area (160×128) with black.

```cpp
piggyBack.clearScreen();
```

### `drawRect(x, y, w, h, fillColor, borderColor)`

Draws filled rectangle with border.

| Parameter | Type | Description |
|-----------|------|-------------|
| `x, y` | int | Top-left corner |
| `w, h` | int | Width × height |
| `fillColor` | uint16_t | Fill color (ST77XX_* or PBC_*) |
| `borderColor` | uint16_t | Border color |

**Example:**
```cpp
// Blue rectangle with white border
piggyBack.drawRect(2, 18, 76, 35, PBC_BLUE, PBC_WHITE);
```

**Clipping:** Automatically clipped to safe area (0–160, 0–128).

### `drawText(x, y, text, textSize, textColor, bgColor, align = TextAlign::Left)`

Draws text at given position.

| Parameter | Type | Description |
|-----------|------|-------------|
| `x, y` | int | Text origin (left, with alignment) |
| `text` | std::string | Text (max 25 characters) |
| `textSize` | uint8_t | Size: 1=6px, 2=12px, etc. (integer only) |
| `textColor` | uint16_t | Text color |
| `bgColor` | uint16_t | Background color |
| `align` | TextAlign | Left/Right/Center (default: Left) |

**Examples:**

```cpp
// Left-aligned, white on blue
piggyBack.drawText(4, 20, std::string("FRONT"), 1, PBC_WHITE, PBC_BLUE);

// Right-aligned (x=158), white on blue
piggyBack.drawText(158, 4, std::string("v0.2.0"), 1, PBC_WHITE, PBC_BLUE, TextAlign::Right);

// Centered (x=80), white on black
piggyBack.drawText(80, 50, std::string("CENTER"), 1, PBC_WHITE, PBC_BLACK, TextAlign::Center);
```

**Clipping:** Text can be max 25 characters; longer text is truncated.

### `drawLine(y, text, textColor, bgColor)`

Draws a full horizontal line (10px height) with text on the left.

| Parameter | Type | Description |
|-----------|------|-------------|
| `y` | int | Y position (0–128) |
| `text` | std::string | Text (max 25 characters) |
| `textColor` | uint16_t | Text color |
| `bgColor` | uint16_t | Background color |

**Example:**
```cpp
// White text on black line, at y=96
piggyBack.drawLine(96, std::string("MQTT: OK"), PBC_WHITE, PBC_BLACK);

// Green text for success
piggyBack.drawLine(20, std::string("WiFi connected"), PBC_GREEN, PBC_BLACK);
```

**Usage:** Ideal for boot logs, status lines.

---

## Colors

Predefined color constants in `PiggyBoardClass.h`:

```cpp
#define PBC_WHITE    ST77XX_WHITE
#define PBC_BLACK    ST77XX_BLACK
#define PBC_RED      ST77XX_RED
#define PBC_GREEN    ST77XX_GREEN
#define PBC_BLUE     ST77XX_BLUE
#define PBC_YELLOW   ST77XX_YELLOW
#define PBC_CYAN     ST77XX_CYAN
#define PBC_MAGENTA  ST77XX_MAGENTA
```

**Usage in code:**
```cpp
piggyBack.drawRect(0, 0, 160, 16, PBC_BLUE, PBC_BLUE);
piggyBack.drawText(50, 50, text, 1, PBC_YELLOW, PBC_BLACK);
```

**Note:** Display has color inversion enabled; PiggyBackClass handles this automatically.

---

## Encoder Functions

### `update()`

**Call first in `loop()`!** Processes encoder rotation and button events.

```cpp
void loop() {
  piggyBack.update();  // Always first
  // ... rest of loop
}
```

**Does:**
- Reads encoder A/B pins
- Accumulates rotation deltas
- Caches button events for later `getEncoderButtonEvent()` / `getKey0ButtonEvent()` calls

### `getEncoderDelta()`

Returns encoder rotation since last call, then resets to 0.

| Value | Meaning |
|-------|---------|
| `> 0` | Clockwise (CW) |
| `< 0` | Counter-clockwise (CCW) |
| `0` | No rotation |

**Example:**
```cpp
int delta = piggyBack.getEncoderDelta();
if (delta > 0) {
  menuIndex = (menuIndex + 1) % 5;  // Next menu item
}
if (delta < 0) {
  menuIndex = (menuIndex - 1 + 5) % 5;  // Previous menu item
}
```

### `isEncoderActive()`

Returns `true` if encoder was active in last 100ms.

```cpp
if (piggyBack.isEncoderActive()) {
  Serial.println("User touched encoder recently");
}
```

### `switchDirection()`

Toggle encoder A↔B direction. Useful if mounted upside down.

```cpp
piggyBack.switchDirection();  // Swap direction
```

### `getEncoderDirection()`

Returns current direction state.

```cpp
bool isSwapped = piggyBack.getEncoderDirection();  // true = B-A, false = A-B
```

---

## Button Functions

### `update()` (required first!)

Caches button events. Call **always first** in `loop()` (see Encoder).

### `getEncoderButtonEvent()`

Returns event for ENC_BTN since last call.

| Value | Duration | Timing |
|-------|----------|--------|
| `ButtonEvent::ShortPush` | 50–250 ms | Short tap |
| `ButtonEvent::MidPush` | 250–700 ms | Normal press |
| `ButtonEvent::LongPush` | 700+ ms | Long hold |
| `ButtonEvent::DoublePush` | Two taps < 500ms apart | Double-tap |
| `ButtonEvent::None` | - | No event |

**Example:**
```cpp
ButtonEvent event = piggyBack.getEncoderButtonEvent();

if (event == ButtonEvent::LongPush) {
  // Open menu
  enterMenuMode();
}
else if (event == ButtonEvent::ShortPush) {
  // Toggle selection
  toggleCheckbox();
}
```

**Timing configurable via platformio.ini:**
```ini
-D BUTTON_DEBOUNCE_MS=50
-D BUTTON_SHORT_PUSH_MAX_MS=250
-D BUTTON_MID_PUSH_MAX_MS=700
-D BUTTON_DOUBLE_PUSH_WINDOW_MS=500
```

### `getKey0ButtonEvent()`

Same as `getEncoderButtonEvent()`, but for KEY0 button.

```cpp
ButtonEvent event = piggyBack.getKey0ButtonEvent();

if (event == ButtonEvent::MidPush) {
  // Start measurements
  startMeasuring();
}
else if (event == ButtonEvent::LongPush) {
  // Stop measurements
  stopMeasuring();
}
```

### `getButtonState(pin)`

Returns current button press state (instant read, no debounce).

```cpp
bool isPressed = piggyBack.getButtonState(PIN_ENC_BTN);
if (isPressed) {
  Serial.println("Button is currently down");
}
```

---

## Storage Functions (Preparation)

### `initSD()`

Initialize SD card (stub; not yet implemented).

```cpp
piggyBack.initSD();
```

### `isSDReady()`

Returns `true` if SD is ready.

```cpp
if (piggyBack.isSDReady()) {
  // Write log to SD
}
```

### `getSDStatus()`

Returns status string.

```cpp
std::string status = piggyBack.getSDStatus();  // "SD: Ready" or "SD: Not ready"
```

---

## Complete Example: Menu Navigation

```cpp
#include <Arduino.h>
#include "PiggyBoardClass.h"

enum class AppMode { Normal, Menu };
static AppMode appMode = AppMode::Normal;
static int menuIndex = 0;
static const char* items[3] = {"Item 1", "Item 2", "Item 3"};

void drawMenu() {
  piggyBack.clearScreen();
  piggyBack.drawRect(0, 0, 160, 16, PBC_BLUE, PBC_BLUE);
  piggyBack.drawText(80, 4, std::string("Menu"), 1, PBC_WHITE, PBC_BLUE, TextAlign::Center);

  for (int i = 0; i < 3; i++) {
    int y = 20 + (i * 15);
    bool selected = (i == menuIndex);
    std::string marker = selected ? ">" : " ";
    
    piggyBack.drawText(0, y, marker, 1, PBC_WHITE, PBC_BLACK);
    piggyBack.drawText(10, y, std::string(items[i]), 1, 
                       selected ? PBC_YELLOW : PBC_WHITE, PBC_BLACK);
  }
}

void setup() {
  Serial.begin(115200);
  piggyBack.begin();
  piggyBack.clearScreen();
}

void loop() {
  piggyBack.update();
  
  // Encoder navigation
  int delta = piggyBack.getEncoderDelta();
  if (delta != 0 && appMode == AppMode::Menu) {
    menuIndex = (menuIndex + delta + 3) % 3;
    drawMenu();
  }
  
  // ENC_BTN events
  ButtonEvent encEvent = piggyBack.getEncoderButtonEvent();
  if (encEvent == ButtonEvent::LongPush) {
    if (appMode == AppMode::Normal) {
      appMode = AppMode::Menu;
      menuIndex = 0;
      drawMenu();
    } else {
      appMode = AppMode::Normal;
      piggyBack.clearScreen();
    }
  }
  
  delay(10);
}
```

---

## Hardware Pins (esp32dev defaults)

```cpp
#define PIN_TFT_CS    5
#define PIN_TFT_DC    15
#define PIN_TFT_RST   4
#define PIN_TFT_BLK   2
#define PIN_TFT_SCLK  18
#define PIN_TFT_MOSI  23

#define PIN_ENC_A     36
#define PIN_ENC_B     39
#define PIN_ENC_BTN   35
#define PIN_KEY0      0
```

All configurable in `platformio.ini`.

---

## Troubleshooting

| Problem | Cause | Fix |
|---------|-------|-----|
| Text truncated | Text > 25 chars | Make text shorter or use `drawLine()` |
| Button event missed | `update()` not called first | Put `piggyBack.update()` at top of `loop()` |
| Encoder backwards | Wrong mounting angle | Call `piggyBack.switchDirection()` |
| Display dark | Backlight off | Check PIN_TFT_BLK |
| Colors inverted | DISPLAY_COLOR_INVERTED setting | See platformio.ini |

---

**[← Back to README.md](README.md)**
