/*** Last Changed: 2026-06-29 - 14:09 ***/
#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include <string>
#include "PiggyBoardClass.h"
#include <esp_log.h>

const char* PROG_VERSION = "v0.1.9";

static const char* LOG_TAG = "main";

//-- Initialize ESP-IDF logging to Serial
static void initLogging()
{
  esp_log_level_set("*", ESP_LOG_VERBOSE);
  esp_log_level_set("wifi", ESP_LOG_WARN);
  esp_log_level_set("esp-tls", ESP_LOG_WARN);
}

static double frontTemperature = 23.4;
static double rearTemperature = 24.1;
static bool mqttConnected = false;
static std::string mqttMessage = "MQTT: --";
static uint32_t lastUpdateMs = 0;
static bool mainScreenActive = false;

//-- Print current firmware and pin configuration
static void printStartupInfo()
{
  ESP_LOGI(LOG_TAG, "\n*** OONI HIGH TEMP LOGGER ***\nVER=%s\n", PROG_VERSION);

} // printStartupInfo()

//-- Draws the boot screen with initialization steps
static void showBootScreen()
{
  piggyBack.clearScreen();
  piggyBack.drawRect(0, 0, 160, 16, ST77XX_BLUE, ST77XX_BLUE);
  piggyBack.drawText(2, 4, std::string("Ooni Logger"), 1, ST77XX_WHITE, ST77XX_BLUE);

} // showBootScreen()

//-- Adds a log line during boot
static void addBootLogLine(int lineIndex, const std::string& line)
{
  int y = 20 + (lineIndex * 10);
  piggyBack.drawLine(y, line, ST77XX_WHITE, ST77XX_BLACK);

} // addBootLogLine()

//-- Draws the main temperature screen
static void showMainScreen()
{
  piggyBack.clearScreen();
  mainScreenActive = true;

  piggyBack.drawRect(0, 0, 160, 16, ST77XX_BLUE, ST77XX_BLUE);
  piggyBack.drawText(2, 4, std::string("Ooni Stone"), 1, ST77XX_WHITE, ST77XX_BLUE);
  piggyBack.drawText(158, 4, std::string(PROG_VERSION), 1, ST77XX_WHITE, ST77XX_BLUE,
                     TextAlign::Right);

  piggyBack.drawRect(2, 18, 76, 35, ST77XX_BLUE, ST77XX_WHITE);
  piggyBack.drawText(4, 20, std::string("FRONT"), 1, ST77XX_YELLOW, ST77XX_BLUE);
  piggyBack.drawText(5, 30, std::string("--- C"), 2, ST77XX_WHITE, ST77XX_BLUE);

  piggyBack.drawRect(82, 18, 76, 35, ST77XX_BLUE, ST77XX_WHITE);
  piggyBack.drawText(84, 20, std::string("REAR"), 1, ST77XX_YELLOW, ST77XX_BLUE);
  piggyBack.drawText(85, 30, std::string("--- C"), 2, ST77XX_WHITE, ST77XX_BLUE);

  piggyBack.drawLine(96, mqttMessage, mqttConnected ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);

} // showMainScreen()

//-- Updates temperature display
static void updateDummyTemperatures()
{
  static int8_t diffTemp = 3;

  uint32_t nowMs = millis();

  if (nowMs - lastUpdateMs < 3000)
  {
    return;
  }

  lastUpdateMs = nowMs;

  rearTemperature += (int)(diffTemp * 2.5);
  if (rearTemperature > 410)
    diffTemp = -3;
  frontTemperature += diffTemp;

  if (mainScreenActive)
  {
    char tempStr[20];

    snprintf(tempStr, sizeof(tempStr), "%3.0f C", frontTemperature);
    piggyBack.drawText(5, 30, std::string(tempStr), 2, ST77XX_WHITE, ST77XX_BLUE);

    snprintf(tempStr, sizeof(tempStr), "%3.0f C", rearTemperature);
    piggyBack.drawText(85, 30, std::string(tempStr), 2, ST77XX_WHITE, ST77XX_BLUE);
  }

} // updateDummyTemperatures()

//-- Updates MQTT status display
static void updateMqttStatus(bool ok, const std::string& message)
{
  mqttConnected = ok;
  mqttMessage = message;

  if (mainScreenActive)
  {
    piggyBack.drawLine(96, mqttMessage, ok ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);
  }

} // updateMqttStatus()

//-- Handles encoder button events
static void handleEncoderButton()
{
  ButtonEvent event = piggyBack.getEncoderButtonEvent();

  if (event == ButtonEvent::ShortPush)
  {
    ESP_LOGI(LOG_TAG, "ENC: Short Push");
  }
  else if (event == ButtonEvent::MidPush)
  {
    ESP_LOGI(LOG_TAG, "ENC: Mid Push");
  }
  else if (event == ButtonEvent::LongPush)
  {
    ESP_LOGI(LOG_TAG, "ENC: Long Push");
  }
  else if (event == ButtonEvent::DoublePush)
  {
    ESP_LOGI(LOG_TAG, "ENC: Double Push");
  }

} // handleEncoderButton()

//-- Handles KEY0 button events
static void handleKey0Button()
{
  ButtonEvent event = piggyBack.getKey0ButtonEvent();

  if (event == ButtonEvent::ShortPush)
  {
    ESP_LOGI(LOG_TAG, "KEY0: Short Push");
  }
  else if (event == ButtonEvent::MidPush)
  {
    ESP_LOGI(LOG_TAG, "KEY0: Mid Push");
  }
  else if (event == ButtonEvent::LongPush)
  {
    ESP_LOGI(LOG_TAG, "KEY0: Long Push");
  }
  else if (event == ButtonEvent::DoublePush)
  {
    ESP_LOGI(LOG_TAG, "KEY0: Double Push");
  }

} // handleKey0Button()

//-- Handles encoder rotation
static void handleEncoder()
{
  int delta = piggyBack.getEncoderDelta();

  if (delta != 0)
  {
    ESP_LOGI(LOG_TAG, "Encoder delta: %d", delta);
  }

} // handleEncoder()

//-- Arduino setup entry point
void setup()
{
  Serial.begin(115200);
  while (!Serial)
  {
    delay(10);
  }

  // initLogging();

  Serial.printf("\nAnd then it begins!\n\n");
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

} // setup()

//-- Arduino loop entry point
void loop()
{
  piggyBack.update();
  updateDummyTemperatures();
  handleEncoder();
  handleEncoderButton();
  handleKey0Button();
  delay(10);

} // loop()
