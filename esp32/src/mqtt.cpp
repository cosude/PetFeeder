#include "mqtt.h"

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <cstring>

#include "buzzer.h"
#include "led.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

namespace {
constexpr char LED_COMMAND_TOPIC[] = "petfeeder/led/set";
constexpr char LED_STATE_TOPIC[] = "petfeeder/led/state";
constexpr char BUZZER_COMMAND_TOPIC[] = "petfeeder/buzzer/set";
constexpr char BUZZER_STATE_TOPIC[] = "petfeeder/buzzer/state";
constexpr char AVAILABILITY_TOPIC[] = "petfeeder/availability";
constexpr unsigned long MQTT_RETRY_MS = 3000;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
char mqttClientId[24];
unsigned long lastMqttAttempt = 0;

bool publishDeviceState(const char* topic, bool on) {
  return mqtt.publish(topic, on ? "ON" : "OFF", true);
}

void handleDeviceCommand(char* topic, byte* payload, unsigned int length) {
  const bool turnOn = length == 2 && std::memcmp(payload, "ON", 2) == 0;
  const bool turnOff = length == 3 && std::memcmp(payload, "OFF", 3) == 0;
  if (!turnOn && !turnOff) return;

  if (std::strcmp(topic, LED_COMMAND_TOPIC) == 0) {
    setLed(turnOn);
    publishDeviceState(LED_STATE_TOPIC, isLedOn());
    Serial.println(isLedOn() ? "LED: ON" : "LED: OFF");
  } else if (std::strcmp(topic, BUZZER_COMMAND_TOPIC) == 0) {
    setBuzzer(turnOn);
    publishDeviceState(BUZZER_STATE_TOPIC, isBuzzerOn());
    Serial.println(isBuzzerOn() ? "Buzzer: ON" : "Buzzer: OFF");
  }
}
}

void setupMqtt() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  snprintf(mqttClientId, sizeof(mqttClientId), "petfeeder-%012llX",
           static_cast<unsigned long long>(ESP.getEfuseMac()));
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setSocketTimeout(2);
  mqtt.setCallback(handleDeviceCommand);
  lastMqttAttempt = millis() - MQTT_RETRY_MS;
}

void serviceMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;

  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }

  const unsigned long now = millis();
  if (now - lastMqttAttempt < MQTT_RETRY_MS) return;
  lastMqttAttempt = now;

  if (!mqtt.connect(mqttClientId, AVAILABILITY_TOPIC, 1, true, "offline")) {
    Serial.printf("MQTT: ket noi that bai (%d)\n", mqtt.state());
    return;
  }

  if (!mqtt.subscribe(LED_COMMAND_TOPIC, 1) ||
      !mqtt.subscribe(BUZZER_COMMAND_TOPIC, 1) ||
      !publishDeviceState(LED_STATE_TOPIC, isLedOn()) ||
      !publishDeviceState(BUZZER_STATE_TOPIC, isBuzzerOn()) ||
      !mqtt.publish(AVAILABILITY_TOPIC, "online", true)) {
    wifiClient.stop();
    return;
  }

  Serial.print("MQTT: da ket noi. IP ESP32: ");
  Serial.println(WiFi.localIP());
}
