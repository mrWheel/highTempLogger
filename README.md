# Ooni High Temp Logger

Een temperatuur logger voor een Ooni Koda 12 pizzaoven met ST7789 TFT display.

## Hardware

- ESP32-WROOM (later ook ESP32-S3)
- ST7789 TFT LCD Display (320x240, bruikbaar: 160x128)
- Rotary encoder met drukknop (ENC_BTN)
- KEY0 pushbutton
- 2x MAX31855 thermocouple amplifiers
- 2x K-type thermocouples
- SD card reader (voorbereiding, niet actief)

## Pinnen

### Display (TFT ST7789)
- BLK (backlight): GPIO 2
- RST (reset): GPIO 4
- CS (chip select): GPIO 5
- SCLK (clock): GPIO 18
- MOSI (data): GPIO 23
- DC (data/command): GPIO 15

### Encoder & Buttons
- ENC_A: GPIO 36
- ENC_B: GPIO 39
- ENC_BTN (encoder button): GPIO 35
- KEY0 (pushbutton): GPIO 0

### MAX31855 (Thermocouple)
- CLK: GPIO 18
- DO/MISO: GPIO 19
- CS_FRONT: GPIO 21
- CS_REAR: GPIO 22

## Code Style

- **Allman Style** braces
- **2 spaces** indentation
- **lowerCamelCase** naming
- Use std::string in stead of (Arduino) Strings
- Comment above each function: `//-- Does xyz`
- Comment below closing brace: `}   // functionName()`

## PiggyBackClass API

De centrale control klasse voor display, input en storage.

### Display functies

```cpp
piggyBack.begin();                           // Initialize hardware
piggyBack.clearScreen();                     // Clear entire display

// Rechthoek tekenen
piggyBack.drawRect(x, y, w, h, fillColor, borderColor);

// Tekst tekenen (default Left-aligned)
piggyBack.drawText(x, y, "Hello", textSize, textColor, bgColor);

// Tekst Right-aligned
piggyBack.drawText(158, 4, "v0.1.7", 1, ST77XX_WHITE, ST77XX_BLUE, TextAlign::Right);

// Tekst Center-aligned
piggyBack.drawText(80, 50, "Center", 1, ST77XX_WHITE, ST77XX_BLACK, TextAlign::Center);

// log-lijn (10px hoogte, automatisch padding)
piggyBack.drawLine(20, "Initializing...", ST77XX_WHITE, ST77XX_BLACK);
```

### Encoder functies

```cpp
// Encoder rotation handling
int delta = piggyBack.getEncoderDelta();     // Get ticks since last call
if (delta > 0) Serial.println("CW");
if (delta < 0) Serial.println("CCW");

// Flip encoder direction
piggyBack.switchDirection();                 // Toggle A-B / B-A

// Get current direction state
bool isSwapped = piggyBack.getEncoderDirection();  // true = B-A, false = A-B

// Check encoder activity
if (piggyBack.isEncoderActive()) {
  Serial.println("Encoder was used recently");
}
```

### Button events

```cpp
// In loop(), call update() altijd eerst
piggyBack.update();

// Encoder button
ButtonEvent event = piggyBack.getEncoderButtonEvent();
if (event == ButtonEvent::ShortPush) {
  Serial.println("ENC: < 40ms");
}
if (event == ButtonEvent::MidPush) {
  Serial.println("ENC: 40-450ms");
}
if (event == ButtonEvent::LongPush) {
  Serial.println("ENC: > 900ms");
}
if (event == ButtonEvent::DoublePush) {
  Serial.println("ENC: double tap");
}

// KEY0 button
ButtonEvent event = piggyBack.getKey0ButtonEvent();
// ... same as above

// Get instant button state
bool isPressed = piggyBack.getButtonState(PIN_ENC_BTN);  // true = pressed
```

### Storage (voorbereiding)

```cpp
piggyBack.initSD();              // Initialize SD card (stub)
bool ready = piggyBack.isSDReady();
String status = piggyBack.getSDStatus();     // "SD: Ready" of "SD: Not ready"
```

### Bijvoorbeeld: volledige loop

```cpp
void loop() {
  piggyBack.update();            // Always first!
  
  // Handle encoder
  int delta = piggyBack.getEncoderDelta();
  if (delta != 0) {
    Serial.print("Encoder: ");
    Serial.println(delta);
  }
  
  // Handle buttons
  ButtonEvent encEvent = piggyBack.getEncoderButtonEvent();
  if (encEvent == ButtonEvent::ShortPush) {
    Serial.println("Encoder button pushed");
  }
  
  ButtonEvent key0Event = piggyBack.getKey0ButtonEvent();
  if (key0Event == ButtonEvent::LongPush) {
    Serial.println("KEY0 long push - toggle direction");
    piggyBack.switchDirection();
  }
  
  delay(10);
}
```

## Build

```bash
platformio run -e esp32dev
platformio run -e esp32-s3-devkitc-1
```

## Changelog

### v0.1.7
- Renamed PiggyBoardDisplayClass → PiggyBackClass
- Added encoder input handling
- Added button event detection (Short/Mid/Long/Double push)
- Added text alignment (Left/Right/Center)
- SD card initialization stubs
- Input update loop integration

### v0.1.6
- Implemented display driver
- Boot screen with log lines
- Main temperature display screen
- MQTT status indicator
- Partial screen refresh optimization
