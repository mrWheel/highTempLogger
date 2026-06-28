#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include <string>
#include "PiggyBoardClass.h"

const char* PROG_VERSION = "v0.1.8";

static double frontTemperature = 23.4;
static double rearTemperature = 24.1;
static bool mqttConnected = false;
static std::string mqttMessage = "MQTT: --";
static uint32_t lastUpdateMs = 0;
static bool mainScreenActive = false;

//-- Print current firmware and pin configuration
static void printStartupInfo()
{
  Serial.printf("\n*** OONI HIGH TEMP LOGGER ***\nVER=%s\n", PROG_VERSION);

}   // printStartupInfo()

//-- Draws the boot screen with initialization steps
static void showBootScreen()
{
  piggyBack.clearScreen();
  piggyBack.drawRect(0, 0, 160, 16, ST77XX_BLUE, ST77XX_BLUE);
  piggyBack.drawText(2, 4, std::string("Ooni Logger"), 1, ST77XX_WHITE, ST77XX_BLUE);

}   // showBootScreen()

//-- Adds a log line during boot
static void addBootLogLine(int lineIndex, const std::string &line)
{
  int y = 20 + (lineIndex * 10);
  piggyBack.drawLine(y, line, ST77XX_WHITE, ST77XX_BLACK);

}   // addBootLogLine()

//-- Draws the main temperature screen
static void showMainScreen()
{
  piggyBack.clearScreen();
  mainScreenActive = true;

  piggyBack.drawRect(0, 0, 160, 16, ST77XX_BLUE, ST77XX_BLUE);
  piggyBack.drawText(2, 4, std::string("Ooni Stone"), 1, ST77XX_WHITE, ST77XX_BLUE);
  piggyBack.drawText(158, 4, std::string(PROG_VERSION), 1, ST77XX_WHITE, ST77XX_BLUE, TextAlign::Right);

  piggyBack.drawRect(2, 18, 76, 35, ST77XX_BLUE, ST77XX_WHITE);
  piggyBack.drawText(4, 20, std::string("FRONT"), 1, ST77XX_YELLOW, ST77XX_BLUE);
  piggyBack.drawText(4, 28, std::string("---.- C"), 1, ST77XX_WHITE, ST77XX_BLUE);

  piggyBack.drawRect(82, 18, 76, 35, ST77XX_BLUE, ST77XX_WHITE);
  piggyBack.drawText(84, 20, std::string("REAR"), 1, ST77XX_YELLOW, ST77XX_BLUE);
  piggyBack.drawText(84, 28, std::string("---.- C"), 1, ST77XX_WHITE, ST77XX_BLUE);

  piggyBack.drawLine(96, mqttMessage, mqttConnected ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);

}   // showMainScreen()

//-- Updates temperature display
static void updateTemperatures()
{
  uint32_t nowMs = millis();

  if (nowMs - lastUpdateMs < 3000)
  {
    return;
  }

  lastUpdateMs = nowMs;

  frontTemperature += (random(-10, 10) / 10.0);
  rearTemperature += (random(-10, 10) / 10.0);

  if (mainScreenActive)
  {
    char tempStr[20];

    snprintf(tempStr, sizeof(tempStr), "%.1f C", frontTemperature);
    piggyBack.drawText(4, 28, std::string(tempStr), 1, ST77XX_WHITE, ST77XX_BLUE);

    snprintf(tempStr, sizeof(tempStr), "%.1f C", rearTemperature);
    piggyBack.drawText(84, 28, std::string(tempStr), 1, ST77XX_WHITE, ST77XX_BLUE);
  }

}   // updateTemperatures()

//-- Updates MQTT status display
static void updateMqttStatus(bool ok, const std::string &message)
{
  mqttConnected = ok;
  mqttMessage = message;

  if (mainScreenActive)
  {
    piggyBack.drawLine(96, mqttMessage, ok ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);
  }

}   // updateMqttStatus()

//-- Handles encoder button events
static void handleEncoderButton()
{
  ButtonEvent event = piggyBack.getEncoderButtonEvent();

  if (event == ButtonEvent::ShortPush)
  {
    Serial.printf("ENC: Short Push\n");
  }
  else if (event == ButtonEvent::MidPush)
  {
    Serial.printf("ENC: Mid Push\n");
  }
  else if (event == ButtonEvent::LongPush)
  {
    Serial.printf("ENC: Long Push\n");
  }
  else if (event == ButtonEvent::DoublePush)
  {
    Serial.printf("ENC: Double Push\n");
  }

}   // handleEncoderButton()

//-- Handles KEY0 button events
static void handleKey0Button()
{
  ButtonEvent event = piggyBack.getKey0ButtonEvent();

  if (event == ButtonEvent::ShortPush)
  {
    Serial.printf("KEY0: Short Push\n");
  }
  else if (event == ButtonEvent::MidPush)
  {
    Serial.printf("KEY0: Mid Push\n");
  }
  else if (event == ButtonEvent::LongPush)
  {
    Serial.printf("KEY0: Long Push\n");
  }
  else if (event == ButtonEvent::DoublePush)
  {
    Serial.printf("KEY0: Double Push\n");
  }

}   // handleKey0Button()

//-- Handles encoder rotation
static void handleEncoder()
{
  int delta = piggyBack.getEncoderDelta();

  if (delta != 0)
  {
    Serial.printf("Encoder delta: %d\n", delta);
  }

}   // handleEncoder()

//-- Arduino setup entry point
void setup()
{
  Serial.begin(115200);
  delay(500);

  printStartupInfo();
  piggyBack.begin();
  showBootScreen();

  addBootLogLine(0, std::string("Initializing..."));
  delay(500);
  addBootLogLine(1, std::string("MAX31855 front OK"));
  delay(500);
  addBootLogLine(2, std::string("MAX31855 rear OK"));
  delay(500);
  addBootLogLine(3, std::string("Display ready!"));
  delay(1000);

  showMainScreen();
  updateMqttStatus(false, std::string("MQTT: --"));

}   // setup()

//-- Arduino loop entry point
void loop()
{
  piggyBack.update();
  updateTemperatures();
  handleEncoder();
  handleEncoderButton();
  handleKey0Button();
  delay(10);

}   // loop()
