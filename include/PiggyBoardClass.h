/*** Last Changed: 2026-06-29 - 16:14 ***/
#pragma once

#include <Arduino.h>
#include <string>

// PiggyBack color constants
#define PBC_WHITE ST77XX_WHITE
#define PBC_BLACK ST77XX_BLACK
#define PBC_RED ST77XX_RED
#define PBC_GREEN ST77XX_GREEN
#define PBC_BLUE ST77XX_BLUE
#define PBC_YELLOW ST77XX_YELLOW
#define PBC_CYAN ST77XX_CYAN
#define PBC_MAGENTA ST77XX_MAGENTA

//-- Button timing thresholds (in milliseconds)
#ifndef BUTTON_DEBOUNCE_MS
#define BUTTON_DEBOUNCE_MS 50
#endif

#ifndef BUTTON_SHORT_PUSH_MAX_MS
#define BUTTON_SHORT_PUSH_MAX_MS 150
#endif

#ifndef BUTTON_MID_PUSH_MAX_MS
#define BUTTON_MID_PUSH_MAX_MS 600
#endif

#ifndef BUTTON_DOUBLE_PUSH_WINDOW_MS
#define BUTTON_DOUBLE_PUSH_WINDOW_MS 500
#endif

//-- Derived thresholds (MID starts where SHORT ends, LONG starts where MID ends)
#define BUTTON_MID_PUSH_MIN_MS BUTTON_SHORT_PUSH_MAX_MS
#define BUTTON_LONG_PUSH_MIN_MS BUTTON_MID_PUSH_MAX_MS

enum class TextAlign
{
  Left,
  Right,
  Center
};

enum class ButtonEvent
{
  None,
  ShortPush,
  MidPush,
  LongPush,
  DoublePush
};

class PiggyBackClass
{
public:
  void begin();
  void update();

  void clearScreen();
  void drawRect(int x, int y, int w, int h, uint16_t fillColor, uint16_t borderColor);
  void drawText(int x, int y, const std::string& text, uint8_t textSize, uint16_t textColor,
                uint16_t bgColor, TextAlign align = TextAlign::Left);
  void drawLine(int y, const std::string& text, uint16_t textColor, uint16_t bgColor);

  void switchDirection();
  bool getEncoderDirection();
  int getEncoderDelta();
  bool isEncoderActive();

  ButtonEvent getEncoderButtonEvent();
  ButtonEvent getKey0ButtonEvent();
  bool getButtonState(int pin);

  void initSD();
  bool isSDReady();
  std::string getSDStatus();

private:
  std::string clipText(const std::string& text, int maxChars) const;
  uint16_t visualColor(uint16_t color) const;
  int calculateTextX(int x, const std::string& text, uint8_t textSize, TextAlign align) const;

  int8_t lastEncoderA = HIGH;
  int8_t lastEncoderB = HIGH;
  int encoderDelta = 0;
  bool encoderSwapped = false;
  uint32_t lastEncoderChangeMs = 0;

  uint32_t encBtnPressStartMs = 0;
  uint32_t encBtnLastReleaseMs = 0;
  bool encBtnWasPressed = false;
  int encBtnPushCount = 0;

  uint32_t key0PressStartMs = 0;
  uint32_t key0LastReleaseMs = 0;
  bool key0WasPressed = false;
  int key0PushCount = 0;

  ButtonEvent cachedEncBtnEvent = ButtonEvent::None;
  ButtonEvent cachedKey0Event = ButtonEvent::None;

  bool sdReady = false;

  ButtonEvent detectButtonEvent(uint32_t& pressStartMs, uint32_t& lastReleaseMs, bool& wasPressed,
                                int& pushCount, int pin);
};

extern PiggyBackClass piggyBack;
