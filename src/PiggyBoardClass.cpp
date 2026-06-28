#include "PiggyBoardClass.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <string>
#include <esp_log.h>

static const char* LOG_TAG = "PiggyBack";

#ifndef PROG_VERSION
#define PROG_VERSION "v0.1.4"
#endif

#ifndef PIN_TFT_CS
#define PIN_TFT_CS 5
#endif

#ifndef PIN_TFT_DC
#define PIN_TFT_DC 15
#endif

#ifndef PIN_TFT_RST
#define PIN_TFT_RST 4
#endif

#ifndef PIN_TFT_BLK
#define PIN_TFT_BLK 2
#endif

#ifndef PIN_TFT_SCLK
#define PIN_TFT_SCLK 18
#endif

#ifndef PIN_TFT_MOSI
#define PIN_TFT_MOSI 23
#endif

#ifndef TFT_WIDTH
#define TFT_WIDTH 320
#endif

#ifndef TFT_HEIGHT
#define TFT_HEIGHT 240
#endif

#ifndef TFT_ROTATION
#define TFT_ROTATION 3
#endif

#ifndef TFT_SPI_FREQUENCY
#define TFT_SPI_FREQUENCY 10000000
#endif

#ifndef DISPLAY_COLOR_INVERTED
#define DISPLAY_COLOR_INVERTED 1
#endif

#ifndef TFT_SPI_HOST
#if defined(CONFIG_IDF_TARGET_ESP32S3)
#define TFT_SPI_HOST FSPI
#else
#define TFT_SPI_HOST VSPI
#endif
#endif

#ifndef PIN_ENC_A
#define PIN_ENC_A 36
#endif

#ifndef PIN_ENC_B
#define PIN_ENC_B 39
#endif

#ifndef PIN_ENC_BTN
#define PIN_ENC_BTN 35
#endif

#ifndef PIN_KEY0
#define PIN_KEY0 0
#endif

static SPIClass tftSpi(TFT_SPI_HOST);
static Adafruit_ST7789 tft(&tftSpi, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

const int SAFE_MAX_X = 160;
const int SAFE_MAX_Y = 128;

const uint32_t SHORT_PUSH_MAX_MS = 40;
const uint32_t MID_PUSH_MIN_MS = 40;
const uint32_t MID_PUSH_MAX_MS = 450;
const uint32_t LONG_PUSH_MIN_MS = 900;
const uint32_t DOUBLE_PUSH_WINDOW_MS = 400;

PiggyBackClass piggyBack;

//— Converts normal RGB565 colors to the color encoding of this piggyback display
uint16_t PiggyBackClass::visualColor(uint16_t color) const
{
#if DISPLAY_COLOR_INVERTED
  return static_cast<uint16_t>(color ^ 0xFFFFU);
#else
  return color;
#endif

}   // visualColor()

//— Clips text to max character count for monospaced display
std::string PiggyBackClass::clipText(const std::string &text, int maxChars) const
{
  if (maxChars <= 0)
  {
    return "";
  }

  int len = static_cast<int>(text.length());
  if (len <= maxChars)
  {
    return text;
  }

  if (maxChars <= 2)
  {
    return text.substr(0, maxChars);
  }

  return text.substr(0, maxChars - 1);

}   // clipText()

//— Initializes the PiggyBack board with display and input
void PiggyBackClass::begin()
{
  pinMode(PIN_TFT_BLK, OUTPUT);
  digitalWrite(PIN_TFT_BLK, HIGH);

  pinMode(PIN_TFT_RST, OUTPUT);
  digitalWrite(PIN_TFT_RST, LOW);
  delay(50);
  digitalWrite(PIN_TFT_RST, HIGH);
  delay(50);

  pinMode(PIN_TFT_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);

  tftSpi.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);

#if TFT_SPI_FREQUENCY > 0
  tft.setSPISpeed(TFT_SPI_FREQUENCY);
#endif

  tft.init(TFT_HEIGHT, TFT_WIDTH);
  tft.setRotation(TFT_ROTATION);
  tft.setTextWrap(false);
  tft.setFont(nullptr);

  tft.setAddrWindow(0, 0, SAFE_MAX_X - 1, SAFE_MAX_Y - 1);
  tft.fillScreen(ST77XX_BLACK);
  delay(5);
  tft.fillRect(0, 0, SAFE_MAX_X, SAFE_MAX_Y, ST77XX_BLACK);
  delay(5);
  tft.fillRect(0, 0, SAFE_MAX_X, SAFE_MAX_Y, ST77XX_BLACK);

  pinMode(PIN_ENC_A, INPUT);
  pinMode(PIN_ENC_B, INPUT);
  pinMode(PIN_ENC_BTN, INPUT_PULLUP);
  pinMode(PIN_KEY0, INPUT_PULLUP);

  lastEncoderA = digitalRead(PIN_ENC_A);
  lastEncoderB = digitalRead(PIN_ENC_B);

  Serial.printf("PiggyBack begin OK\n");
  Serial.printf("TFT_SPI_HOST=%d\n", (int)TFT_SPI_HOST);
  Serial.printf("tft.width()=%d\n", tft.width());
  Serial.printf("tft.height()=%d\n", tft.height());

}   // begin()

//— Updates input states and processes encoder/buttons
void PiggyBackClass::update()
{
  int8_t encoderA = digitalRead(PIN_ENC_A);
  int8_t encoderB = digitalRead(PIN_ENC_B);

  if (encoderA != lastEncoderA)
  {
    if (encoderA == LOW)
    {
      int direction = (encoderB == HIGH) ? 1 : -1;
      if (encoderSwapped)
      {
        direction *= -1;
      }
      encoderDelta += direction;
      lastEncoderChangeMs = millis();
    }
    lastEncoderA = encoderA;
    lastEncoderB = encoderB;
  }

  getEncoderButtonEvent();
  getKey0ButtonEvent();

}   // update()

//— Clears the entire display
void PiggyBackClass::clearScreen()
{
  tft.setAddrWindow(0, 0, SAFE_MAX_X - 1, SAFE_MAX_Y - 1);
  tft.fillScreen(ST77XX_BLACK);
  delay(5);
  tft.fillRect(0, 0, SAFE_MAX_X, SAFE_MAX_Y, ST77XX_BLACK);

}   // clearScreen()

//— Draws a filled rectangle with border
void PiggyBackClass::drawRect(int x, int y, int w, int h, uint16_t fillColor, uint16_t borderColor)
{
  if (x < 0 || y < 0 || x >= SAFE_MAX_X || y >= SAFE_MAX_Y)
  {
    return;
  }

  int actualW = (x + w > SAFE_MAX_X) ? (SAFE_MAX_X - x) : w;
  int actualH = (y + h > SAFE_MAX_Y) ? (SAFE_MAX_Y - y) : h;

  if (actualW <= 0 || actualH <= 0)
  {
    return;
  }

  tft.fillRect(x, y, actualW, actualH, visualColor(fillColor));
  tft.drawRect(x, y, actualW, actualH, visualColor(borderColor));

}   // drawRect()

//— Calculates X position based on text alignment
int PiggyBackClass::calculateTextX(int x, const std::string &text, uint8_t textSize, TextAlign align) const
{
  int charWidth = 6 * textSize;
  int textPixelWidth = text.length() * charWidth;

  if (align == TextAlign::Left)
  {
    return x;
  }
  else if (align == TextAlign::Right)
  {
    return x - textPixelWidth;
  }
  else if (align == TextAlign::Center)
  {
    return x - (textPixelWidth / 2);
  }

  return x;

}   // calculateTextX()

//— Draws text at specified position with alignment
void PiggyBackClass::drawText(int x, int y, const std::string &text, uint8_t textSize, uint16_t textColor, uint16_t bgColor, TextAlign align)
{
  if (x < 0 || y < 0 || x >= SAFE_MAX_X || y >= SAFE_MAX_Y)
  {
    return;
  }

  int actualX = calculateTextX(x, text, textSize, align);

  if (actualX < 0)
  {
    actualX = 0;
  }

  tft.setTextColor(visualColor(textColor), visualColor(bgColor));
  tft.setTextSize(textSize);
  tft.setCursor(actualX, y);
  tft.printf("%s", clipText(text, 16).c_str());

}   // drawText()

//— Draws a single line with padding and clipping
void PiggyBackClass::drawLine(int y, const std::string &text, uint16_t textColor, uint16_t bgColor)
{
  if (y < 0 || y >= SAFE_MAX_Y)
  {
    return;
  }

  const int lineHeight = 10;

  if (y + lineHeight <= SAFE_MAX_Y)
  {
    tft.fillRect(0, y, SAFE_MAX_X, lineHeight, visualColor(bgColor));
    tft.setTextColor(visualColor(textColor), visualColor(bgColor));
    tft.setTextSize(1);
    tft.setCursor(2, y + 1);
    tft.printf("%s", clipText(text, 16).c_str());
  }

}   // drawLine()

//— Swaps encoder direction (A-B becomes B-A)
void PiggyBackClass::switchDirection()
{
  encoderSwapped = !encoderSwapped;

}   // switchDirection()

//— Gets current encoder direction state
bool PiggyBackClass::getEncoderDirection()
{
  return encoderSwapped;

}   // getEncoderDirection()

//— Gets encoder delta since last call
int PiggyBackClass::getEncoderDelta()
{
  int delta = encoderDelta;
  encoderDelta = 0;
  return delta;

}   // getEncoderDelta()

//— Checks if encoder was active recently
bool PiggyBackClass::isEncoderActive()
{
  uint32_t nowMs = millis();
  return (nowMs - lastEncoderChangeMs) < 100;

}   // isEncoderActive()

//— Detects button events with debouncing and timing detection
ButtonEvent PiggyBackClass::detectButtonEvent(uint32_t &pressStartMs, uint32_t &lastReleaseMs, bool &wasPressed, int &pushCount, int pin)
{
  uint32_t nowMs = millis();
  bool isPressed = (digitalRead(pin) == LOW);

  if (isPressed && !wasPressed)
  {
    pressStartMs = nowMs;
    wasPressed = true;
    Serial.printf("[BUTTON] Pressed: pin=%d\n", pin);
    return ButtonEvent::None;
  }

  if (!isPressed && wasPressed)
  {
    wasPressed = false;
    uint32_t pressDuration = nowMs - pressStartMs;
    Serial.printf("[BUTTON] Released: pin=%d, duration=%lu ms\n", pin, pressDuration);

    bool isDoublePush = (nowMs - lastReleaseMs) < DOUBLE_PUSH_WINDOW_MS;
    lastReleaseMs = nowMs;

    if (isDoublePush)
    {
      pushCount++;
      if (pushCount >= 2)
      {
        pushCount = 0;
        return ButtonEvent::DoublePush;
      }
      return ButtonEvent::None;
    }

    pushCount = 0;

    if (pressDuration < SHORT_PUSH_MAX_MS)
    {
      Serial.printf("[BUTTON] ShortPush detected (pin=%d)\n", pin);
      return ButtonEvent::ShortPush;
    }
    else if (pressDuration < MID_PUSH_MAX_MS)
    {
      Serial.printf("[BUTTON] MidPush detected (pin=%d)\n", pin);
      return ButtonEvent::MidPush;
    }
    else if (pressDuration >= LONG_PUSH_MIN_MS)
    {
      Serial.printf("[BUTTON] LongPush detected (pin=%d)\n", pin);
      return ButtonEvent::LongPush;
    }
  }

  return ButtonEvent::None;

}   // detectButtonEvent()

//— Gets encoder button event
ButtonEvent PiggyBackClass::getEncoderButtonEvent()
{
  ButtonEvent event = detectButtonEvent(encBtnPressStartMs, encBtnLastReleaseMs, encBtnWasPressed, encBtnPushCount, PIN_ENC_BTN);

  if (event != ButtonEvent::None)
  {
    switch (event)
    {
      case ButtonEvent::ShortPush:
        Serial.printf("[EVENT] ENC_BTN: ShortPush\n");
        break;
      case ButtonEvent::MidPush:
        Serial.printf("[EVENT] ENC_BTN: MidPush\n");
        break;
      case ButtonEvent::LongPush:
        Serial.printf("[EVENT] ENC_BTN: LongPush\n");
        break;
      case ButtonEvent::DoublePush:
        Serial.printf("[EVENT] ENC_BTN: DoublePush\n");
        break;
      default:
        break;
    }
  }

  return event;

}   // getEncoderButtonEvent()

//— Gets KEY0 button event
ButtonEvent PiggyBackClass::getKey0ButtonEvent()
{
  ButtonEvent event = detectButtonEvent(key0PressStartMs, key0LastReleaseMs, key0WasPressed, key0PushCount, PIN_KEY0);

  if (event != ButtonEvent::None)
  {
    switch (event)
    {
      case ButtonEvent::ShortPush:
        Serial.printf("[EVENT] KEY0: ShortPush\n");
        break;
      case ButtonEvent::MidPush:
        Serial.printf("[EVENT] KEY0: MidPush\n");
        break;
      case ButtonEvent::LongPush:
        Serial.printf("[EVENT] KEY0: LongPush\n");
        break;
      case ButtonEvent::DoublePush:
        Serial.printf("[EVENT] KEY0: DoublePush\n");
        break;
      default:
        break;
    }
  }

  return event;

}   // getKey0ButtonEvent()

//— Gets current button state (true = pressed)
bool PiggyBackClass::getButtonState(int pin)
{
  return (digitalRead(pin) == LOW);

}   // getButtonState()

//— Initializes SD card (stub for future implementation)
void PiggyBackClass::initSD()
{
  Serial.printf("SD Card initialization stub - not yet implemented\n");
  sdReady = false;

}   // initSD()

//— Checks if SD card is ready
bool PiggyBackClass::isSDReady()
{
  return sdReady;

}   // isSDReady()

//— Gets SD card status string
std::string PiggyBackClass::getSDStatus()
{
  return sdReady ? "SD: Ready" : "SD: Not ready";

}   // getSDStatus()
