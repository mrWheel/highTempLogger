#pragma once

#include <Arduino.h>

static const char *deviceName = "ooni-thermocouple-logger";
static const char *mqttClientId = "ooni-thermocouple-logger";
static const char *mqttTelemetryTopic = "ooni/stone/telemetry";
static const char *mqttStatusTopic = "ooni/stone/status";

static const uint32_t serialBaudRate = 115200;
static const uint32_t measurementIntervalMs = 3000;
static const uint32_t wifiReconnectIntervalMs = 5000;
static const uint32_t mqttReconnectIntervalMs = 5000;

static const int32_t max31855SckPin = 12;
static const int32_t max31855MisoPin = 13;
static const int32_t max31855TopCsPin = 10;
static const int32_t max31855BottomCsPin = 11;
