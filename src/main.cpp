/*** Last Changed: 2026-06-29 - 16:14 ***/
#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <string>
#include <ArduinoJson.h>
#include "PiggyBoardClass.h"
#include "secrets.h"
#include <esp_log.h>

#if NUM_MAX31855_BOARDS >= 1
#include <Adafruit_MAX31855.h>
#endif

const char* PROG_VERSION = "v0.2.0";
static const char* LOG_TAG = "main";

// ======================== App State ========================
enum class AppMode
{
  Normal,
  Menu
};
static AppMode appMode = AppMode::Normal;

// ======================= Sensor Config =======================
static const char* SENSOR_FIELD_NAMES[5] = {"freeAir", "rearTop", "rearBottom", "frontTop",
                                            "frontBottom"};
static const char* SENSOR_DISPLAY_NAMES[5] = {"Free Air", "Rear Top", "Rear Bottom", "Front Top",
                                              "Front Bottom"};
static const char* SENSOR_SHORT_NAMES[5] = {"FreeA", "RearT", "RearB", "FrntT", "FrntB"};

static bool sensorChecked[5] = {false, false, false, false, false};
static double sensorTemperature[5] = {TEMPERATURE_INVALID_VALUE, TEMPERATURE_INVALID_VALUE,
                                      TEMPERATURE_INVALID_VALUE, TEMPERATURE_INVALID_VALUE,
                                      TEMPERATURE_INVALID_VALUE};

#if NUM_MAX31855_BOARDS == 0
static const int MAX_CHECKED = 2;
#else
static const int MAX_CHECKED = NUM_MAX31855_BOARDS;
#endif

// Dummy temperature oscillators (one per slot)
static double dummyTemp[5] = {22.0, 25.0, 26.0, 24.0, 23.0};
static int8_t dummyDiff[5] = {1, 2, -1, 3, -2};

// ======================== Menu State ========================
static int menuSelectedIndex = 0;

// ====================== Measurement State ====================
static bool measuringActive = false;
static uint32_t measurementNumber = 0;
static uint32_t lastMeasurementMs = 0;
static uint32_t lastDisplayUpdateMs = 0;

// ===================== WiFi + MQTT State =====================
static WiFiClient wifiClient;
static PubSubClient mqttClient(wifiClient);
static bool mqttConnected = false;
static std::string mqttMessage = "MQTT: --";
static bool mainScreenActive = false;

// ======================== MAX31855 Sensors ===================
#if NUM_MAX31855_BOARDS >= 1
static Adafruit_MAX31855 thermocouple1(MAX31855_CLK_PIN, MAX31855_CS_FRONT_PIN, MAX31855_DO_PIN);
#endif
#if NUM_MAX31855_BOARDS >= 2
static Adafruit_MAX31855 thermocouple2(MAX31855_CLK_PIN, MAX31855_CS_REAR_PIN, MAX31855_DO_PIN);
#endif

// ===================== Forward Declarations ==================
static void readTemperatures();
static void updateDisplayTemps();
static void updateMainScreenTemps();
static void drawMenuScreen();
static void drawMenuRow(int index);
static void enterMenu();
static void exitMenu();
static void toggleChecked(int index);
static void updateMqttStatus(bool ok, const std::string& message);
static void maintainConnections();
static void checkMeasurementTimer();

// ===================== Utility Functions =====================
static int countChecked()
{
  int count = 0;
  for (int i = 0; i < 5; i++)
  {
    if (sensorChecked[i])
      count++;
  }
  return count;

} //-- countChecked()

static void initLogging()
{
  esp_log_level_set("*", ESP_LOG_VERBOSE);
  esp_log_level_set("wifi", ESP_LOG_WARN);
  esp_log_level_set("esp-tls", ESP_LOG_WARN);
} //-- initLogging()

static void printStartupInfo()
{
  ESP_LOGI(LOG_TAG, "\n*** OONI HIGH TEMP LOGGER ***\nVER=%s\n", PROG_VERSION);

} //--printStartupInfo()

// ===================== Display Functions ====================
static void showBootScreen()
{
  piggyBack.clearScreen();
  piggyBack.drawRect(0, 0, 160, 16, PBC_BLUE, PBC_BLUE);
  piggyBack.drawText(2, 4, std::string("Ooni Logger"), 1, PBC_WHITE, PBC_BLUE);
}

static void addBootLogLine(int lineIndex, const std::string& line)
{
  int y = 20 + (lineIndex * 10);
  piggyBack.drawLine(y, line, PBC_WHITE, PBC_BLACK);

} //-- addBootLogLine()

static void showMainScreen()
{
  piggyBack.clearScreen();
  mainScreenActive = true;

  piggyBack.drawRect(0, 0, 160, 16, PBC_BLUE, PBC_BLUE);
  piggyBack.drawText(2, 4, std::string("Ooni Stone"), 1, PBC_WHITE, PBC_BLUE);
  piggyBack.drawText(158, 4, std::string(PROG_VERSION), 1, PBC_WHITE, PBC_BLUE, TextAlign::Right);

  piggyBack.drawRect(2, 18, 76, 35, PBC_BLUE, PBC_WHITE);
  piggyBack.drawText(4, 20, std::string("FRONT"), 1, PBC_YELLOW, PBC_BLUE);
  piggyBack.drawText(5, 30, std::string("--- C"), 2, PBC_WHITE, PBC_BLUE);

  piggyBack.drawRect(82, 18, 76, 35, PBC_BLUE, PBC_WHITE);
  piggyBack.drawText(84, 20, std::string("REAR"), 1, PBC_YELLOW, PBC_BLUE);
  piggyBack.drawText(85, 30, std::string("--- C"), 2, PBC_WHITE, PBC_BLUE);

  piggyBack.drawLine(96, mqttMessage, mqttConnected ? PBC_GREEN : PBC_RED, PBC_BLACK);

} //-- showMainScreen()

static void updateDisplayTemps()
{
  uint32_t nowMs = millis();

  if (nowMs - lastDisplayUpdateMs < 3000)
  {
    return;
  }

  lastDisplayUpdateMs = nowMs;

  readTemperatures();

  if (mainScreenActive && appMode == AppMode::Normal)
  {
    updateMainScreenTemps();
  }
} //-- updateDisplayTemps()

static void updateMainScreenTemps()
{
  char tempStr[20];
  double frontTemp = TEMPERATURE_INVALID_VALUE;
  double rearTemp = TEMPERATURE_INVALID_VALUE;
  std::string frontLabel = "---";
  std::string rearLabel = "---";

  // Find first two checked sensors
  int count = 0;
  for (int i = 0; i < 5; i++)
  {
    if (!sensorChecked[i])
      continue;

    if (count == 0)
    {
      frontLabel = SENSOR_SHORT_NAMES[i];
      frontTemp = sensorTemperature[i];
      count++;
    }
    else if (count == 1)
    {
      rearLabel = SENSOR_SHORT_NAMES[i];
      rearTemp = sensorTemperature[i];
      break;
    }
  }

  // Update FRONT box label and temp
  piggyBack.drawText(4, 20, frontLabel, 1, PBC_YELLOW, PBC_BLUE);
  if (frontTemp > TEMPERATURE_INVALID_VALUE + 1)
  {
    snprintf(tempStr, sizeof(tempStr), "%3.0f C", frontTemp);
  }
  else
  {
    snprintf(tempStr, sizeof(tempStr), "--- C");
  }
  piggyBack.drawText(5, 30, std::string(tempStr), 2, PBC_WHITE, PBC_BLUE);

  // Update REAR box label and temp
  piggyBack.drawText(84, 20, rearLabel, 1, PBC_YELLOW, PBC_BLUE);
  if (rearTemp > TEMPERATURE_INVALID_VALUE + 1)
  {
    snprintf(tempStr, sizeof(tempStr), "%3.0f C", rearTemp);
  }
  else
  {
    snprintf(tempStr, sizeof(tempStr), "--- C");
  }
  piggyBack.drawText(85, 30, std::string(tempStr), 2, PBC_WHITE, PBC_BLUE);

} //-- updateMainScreenTemps()

static void updateMqttStatus(bool ok, const std::string& message)
{
  mqttConnected = ok;
  mqttMessage = message;

  if (mainScreenActive && appMode == AppMode::Normal)
  {
    piggyBack.drawLine(96, mqttMessage, ok ? PBC_GREEN : PBC_RED, PBC_BLACK);
  }
} //-- updateMqttStatus)

static void updateDisplayStatus()
{
  char statusStr[32];
  std::string baseMsg = mqttConnected ? std::string("MQTT: OK") : std::string("MQTT: --");

  if (measuringActive)
  {
    snprintf(statusStr, sizeof(statusStr), "%s METING: %lu", baseMsg.c_str(), measurementNumber);
  }
  else
  {
    snprintf(statusStr, sizeof(statusStr), "%s METING: STOPPED", baseMsg.c_str());
  }

  updateMqttStatus(mqttConnected, std::string(statusStr));

} //-- updateDisplayStatus()

// ====================== Menu Functions ======================
static void drawMenuRow(int index)
{
  if (index < 0 || index >= 5)
    return;

  bool selected = (index == menuSelectedIndex);
  int y = 17 + (index * 11);
  std::string leftMarker = selected ? ">" : " ";
  std::string rightMarker = selected ? "<" : " ";
  std::string checkbox = sensorChecked[index] ? "[+]" : "[-]";

  piggyBack.drawText(0, y, leftMarker, 1, PBC_BLACK, PBC_WHITE);
  piggyBack.drawText(8, y, SENSOR_DISPLAY_NAMES[index], 1, PBC_BLACK, PBC_WHITE);
  piggyBack.drawText(154, y, checkbox, 1, PBC_BLACK, PBC_WHITE, TextAlign::Right);
  piggyBack.drawText(159, y, rightMarker, 1, PBC_BLACK, PBC_WHITE, TextAlign::Right);

} //-- drawMenuRow()

static void drawMenuScreen()
{
  piggyBack.clearScreen();
  piggyBack.drawRect(0, 0, 160, 16, PBC_BLUE, PBC_BLUE);
  piggyBack.drawText(80, 4, std::string("Instellingen"), 1, PBC_WHITE, PBC_BLUE, TextAlign::Center);

  for (int i = 0; i < 5; i++)
  {
    drawMenuRow(i);
  }

  piggyBack.drawLine(85, std::string("BTN=toggle  Long=exit"), PBC_BLACK, PBC_WHITE);

} //-- drawMenuScreen()

static void enterMenu()
{
  appMode = AppMode::Menu;
  menuSelectedIndex = 0;
  drawMenuScreen();

} //-- enterMenu()

static void exitMenu()
{
  appMode = AppMode::Normal;
  showMainScreen();
  updateMainScreenTemps();
  updateMqttStatus(mqttConnected,
                   mqttConnected ? std::string("MQTT: OK") : std::string("MQTT: --"));

} //-- exitMenu()

static void toggleChecked(int index)
{
  if (index < 0 || index >= 5)
    return;

  if (!sensorChecked[index] && countChecked() >= MAX_CHECKED)
  {
    // Find last checked (highest index) that's not this one, and uncheck it
    for (int i = 4; i >= 0; i--)
    {
      if (i != index && sensorChecked[i])
      {
        sensorChecked[i] = false;
        drawMenuRow(i);
        break;
      }
    }
  }

  sensorChecked[index] = !sensorChecked[index];
  drawMenuRow(index);

} //-- toggleChecked(

// ===================== Temperature Reading ====================
static void readTemperatures()
{
  static uint8_t dummyDiff = 8;
  static uint8_t dummyTemp1 = 30;
  static uint8_t dummyTemp2 = 26;
  static bool firstDummy = false;

#if NUM_MAX31855_BOARDS == 0
  // Dummy: simulate each checked slot independently
  for (int i = 0; i < 5; i++)
  {
    if (!sensorChecked[i])
      continue;

    if (!firstDummy)
    {
      dummyTemp1 += dummyDiff * 1.7;
      if (dummyTemp1 > 450)
        dummyDiff = -3;
      if (dummyTemp1 < 18)
        dummyDiff = 8;

      sensorTemperature[i] = dummyTemp1;
      firstDummy = true;
    }
    else
    {
      dummyTemp2 += dummyDiff * 1;

      sensorTemperature[i] = dummyTemp2;
      firstDummy = false;
    }
  }
#else
  // Real: 1st checked → board1, 2nd checked → board2
  int slot = 0;
  for (int i = 0; i < 5; i++)
  {
    if (!sensorChecked[i])
      continue;

#if NUM_MAX31855_BOARDS >= 1
    if (slot == 0)
    {
      sensorTemperature[i] = thermocouple1.readCelsius();
    }
#endif
#if NUM_MAX31855_BOARDS >= 2
    if (slot == 1)
    {
      sensorTemperature[i] = thermocouple2.readCelsius();
    }
#endif
    slot++;
  }
#endif
} //-- readTemperatures()

// ==================== WiFi + MQTT Functions ===================
static void mqttMessageReceived(char* topic, byte* payload, unsigned int length)
{
  ESP_LOGD(LOG_TAG, "MQTT message received on topic: %s", topic);
} //-- mqttMessageReceived()

static void maintainConnections()
{
  // WiFi
  if (WiFi.status() != WL_CONNECTED)
  {
    static uint32_t lastWiFiAttempt = 0;
    uint32_t nowMs = millis();

    if (nowMs - lastWiFiAttempt > WIFI_CONNECT_TIMEOUT_MS)
    {
      lastWiFiAttempt = nowMs;
      ESP_LOGD(LOG_TAG, "WiFi disconnected, attempting reconnect...");
      WiFi.reconnect();
    }
    static bool wasConnected = false;
    if (wasConnected)
    {
      wasConnected = false;
      updateDisplayStatus();
    }
    mqttClient.disconnect();
    return;
  }

  // MQTT
  if (!mqttClient.connected())
  {
    static uint32_t lastMqttAttempt = 0;
    uint32_t nowMs = millis();

    if (nowMs - lastMqttAttempt > MQTT_CONNECT_RETRY_DELAY_MS)
    {
      lastMqttAttempt = nowMs;
      ESP_LOGD(LOG_TAG, "MQTT disconnected, attempting reconnect...");

      if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD))
      {
        ESP_LOGI(LOG_TAG, "MQTT connected");
        mqttConnected = true;
        mqttClient.subscribe(MQTT_TOPIC_STATUS);
        updateDisplayStatus();
      }
      else
      {
        ESP_LOGD(LOG_TAG, "MQTT connect failed, rc=%d", mqttClient.state());
        mqttConnected = false;
        updateDisplayStatus();
      }
    }
  }
  else
  {
    static bool wasConnected = false;
    if (!wasConnected)
    {
      wasConnected = true;
      mqttConnected = true;
      updateDisplayStatus();
    }
  }
} //-- maintainConnections()

// ==================== Measurement Functions ===================
static void checkMeasurementTimer()
{
  if (!measuringActive)
    return;

  uint32_t nowMs = millis();

  if (nowMs - lastMeasurementMs < MQTT_PUBLISH_INTERVAL_MS)
    return;

  lastMeasurementMs = nowMs;

  readTemperatures();

  // Build JSON message
  JsonDocument doc;
  doc["meting"] = measurementNumber;

  for (int i = 0; i < 5; i++)
  {
    if (sensorChecked[i])
    {
      doc[SENSOR_FIELD_NAMES[i]] = serialized(String(sensorTemperature[i], 1));
    }
  }

  std::string jsonStr;
  serializeJson(doc, jsonStr);

  if (mqttClient.connected())
  {
    mqttClient.publish(std::string(std::string(MQTT_TOPIC_BASE) + "/telemetry").c_str(),
                       jsonStr.c_str());
    ESP_LOGI(LOG_TAG, "Measurement %lu published: %s", measurementNumber, jsonStr.c_str());
  }
  else
  {
    ESP_LOGD(LOG_TAG, "Measurement %lu not published (MQTT not connected): %s", measurementNumber,
             jsonStr.c_str());
  }

  measurementNumber++;
  updateDisplayStatus();
} //-- checkMeasurementTimer()

// ===================== Button Handlers =====================
static void handleEncoderButton()
{
  ButtonEvent event = piggyBack.getEncoderButtonEvent();

  if (event == ButtonEvent::LongPush)
  {
    if (appMode == AppMode::Normal)
    {
      enterMenu();
    }
    else
    {
      exitMenu();
    }
  }
  else if (event == ButtonEvent::ShortPush)
  {
    if (appMode == AppMode::Menu)
    {
      toggleChecked(menuSelectedIndex);
    }
  }
} //-- handleEncoderButton()

static void handleKey0Button()
{
  ButtonEvent event = piggyBack.getKey0ButtonEvent();

  if (event == ButtonEvent::MidPush)
  {
    measuringActive = true;
    measurementNumber = 0;
    lastMeasurementMs = millis();
    updateDisplayStatus();
    ESP_LOGI(LOG_TAG, "Measurements started");
  }
  else if (event == ButtonEvent::LongPush)
  {
    measuringActive = false;
    measurementNumber = 0;
    updateDisplayStatus();
    ESP_LOGI(LOG_TAG, "Measurements stopped");
  }
} //-- handleKey0Button()

static void handleEncoder()
{
  int delta = piggyBack.getEncoderDelta();

  if (delta != 0 && appMode == AppMode::Menu)
  {
    int oldIndex = menuSelectedIndex;
    menuSelectedIndex = (menuSelectedIndex + delta + 5) % 5;

    if (oldIndex != menuSelectedIndex)
    {
      // Redraw old and new rows
      drawMenuRow(oldIndex);
      drawMenuRow(menuSelectedIndex);
    }
  }
} //-- handleEncoder()

// ========================= Arduino Setup =========================
void setup()
{
  Serial.begin(115200);
  while (!Serial)
  {
    delay(10);
  }

  Serial.printf("\nAnd then it begins!\n\n");
  printStartupInfo();

  piggyBack.begin();
  showBootScreen();

  // Apply default checked sensors from build flags
  addBootLogLine(0, std::string("Applying defaults..."));
  for (int i = 0; i < 5; i++)
  {
#ifdef MAX31855_DUMMY1
    if (strcmp(SENSOR_FIELD_NAMES[i], MAX31855_DUMMY1) == 0)
      sensorChecked[i] = true;
#endif
#ifdef MAX31855_DUMMY2
    if (strcmp(SENSOR_FIELD_NAMES[i], MAX31855_DUMMY2) == 0)
      sensorChecked[i] = true;
#endif
  }

  delay(500);

#if NUM_MAX31855_BOARDS >= 1
  addBootLogLine(1, std::string("MAX31855 init..."));
  if (thermocouple1.begin())
  {
    addBootLogLine(2, std::string("MAX31855 OK"));
  }
  else
  {
    addBootLogLine(2, std::string("MAX31855 FAIL"));
  }
  delay(500);
#else
  addBootLogLine(1, std::string("Using dummy temps"));
  delay(500);
  addBootLogLine(2, std::string("Display ready!"));
  delay(500);
#endif

  // WiFi setup
  addBootLogLine(3, std::string("WiFi connecting..."));
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  uint32_t wifiStartTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifiStartTime < WIFI_CONNECT_TIMEOUT_MS)
  {
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    addBootLogLine(4, std::string("WiFi OK"));
  }
  else
  {
    addBootLogLine(4, std::string("WiFi timeout"));
  }
  delay(500);

  // MQTT setup
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttMessageReceived);

  delay(1000);
  showMainScreen();
  updateMqttStatus(false, std::string("MQTT: --"));
} //-- setup()

// ========================= Arduino Loop =========================
void loop()
{
  piggyBack.update();
  handleEncoder();
  handleEncoderButton();
  handleKey0Button();

  if (appMode == AppMode::Normal)
  {
    updateDisplayTemps();
  }

  maintainConnections();
  checkMeasurementTimer();
  mqttClient.loop();

  delay(10);
}
