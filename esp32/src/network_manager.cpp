#include "network_manager.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <cstring>

#include "buzzer.h"
#include "config.h"
#include "led.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

FeederConfig feederConfig = {
    DEFAULT_PIR_TIME_S,
    DEFAULT_SERVO_OPEN_S,
    DEFAULT_COOLDOWN_S
};

namespace {
WiFiClient espClient;
PubSubClient mqttClient(espClient);
char mqttClientId[32];

bool wasWifiConnected = false;
unsigned long lastWifiAttempt = 0;
unsigned long lastMqttAttempt = 0;

bool publishOnOff(const char* topic, bool on) {
    return mqttClient.publish(topic, on ? "ON" : "OFF", true);
}

bool publishJson(const char* topic, const JsonDocument& doc, bool retained = false) {
    if (!mqttClient.connected()) return false;

    char buffer[192];
    size_t len = serializeJson(doc, buffer, sizeof(buffer));
    bool ok = mqttClient.publish(topic, reinterpret_cast<const uint8_t*>(buffer), len, retained);
    if (ok) {
        Serial.printf("PUB [%s]: %s\n", topic, buffer);
    }
    return ok;
}

void handleConfigCommand(const byte* payload, unsigned int length) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.printf("Config JSON error: %s\n", err.c_str());
        return;
    }

    if (doc["pir_s"].as<long>() > 0)      feederConfig.pirTimeSec   = doc["pir_s"].as<unsigned long>();
    if (doc["servo_s"].as<long>() > 0)    feederConfig.servoOpenSec = doc["servo_s"].as<unsigned long>();
    if (doc["cooldown_s"].as<long>() > 0) feederConfig.cooldownSec  = doc["cooldown_s"].as<unsigned long>();

    Serial.printf("Config updated -> PIR: %lus, Servo: %lus, Cooldown: %lus\n",
                  feederConfig.pirTimeSec, feederConfig.servoOpenSec, feederConfig.cooldownSec);
    publishCurrentConfig();
}

void handleDeviceCommand(const char* topic, const byte* payload, unsigned int length) {
    const bool turnOn  = (length == 2 && std::memcmp(payload, "ON", 2) == 0);
    const bool turnOff = (length == 3 && std::memcmp(payload, "OFF", 3) == 0);
    if (!turnOn && !turnOff) return;

    if (std::strcmp(topic, TOPIC_LED_SET) == 0) {
        setLed(turnOn);
        publishOnOff(TOPIC_LED_STATE, isLedOn());
        Serial.printf("LED: %s\n", isLedOn() ? "ON" : "OFF");
    } else if (std::strcmp(topic, TOPIC_BUZZER_SET) == 0) {
        setBuzzer(turnOn);
        publishOnOff(TOPIC_BUZZER_STATE, isBuzzerOn());
        Serial.printf("Buzzer: %s\n", isBuzzerOn() ? "ON" : "OFF");
    }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (std::strcmp(topic, TOPIC_CONFIG_SET) == 0) {
        handleConfigCommand(payload, length);
    } else {
        handleDeviceCommand(topic, payload, length);
    }
}

void maintainWifi() {
    if (WiFi.status() == WL_CONNECTED) {
        if (!wasWifiConnected) {
            wasWifiConnected = true;
            Serial.printf("WiFi connected! IP: %s | RSSI: %d dBm\n",
                          WiFi.localIP().toString().c_str(), WiFi.RSSI());
        }
        return;
    }

    if (wasWifiConnected) {
        wasWifiConnected = false;
        Serial.println("WiFi disconnected. Reconnecting...");
    }

    const unsigned long now = millis();
    if (now - lastWifiAttempt >= WIFI_RETRY_MS) {
        lastWifiAttempt = now;
        Serial.printf("Connecting to WiFi: %s...\n", WIFI_SSID);
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}
}  // namespace

void setupNetwork() {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWifiAttempt = millis();
    Serial.printf("Connecting to WiFi: %s...\n", WIFI_SSID);

    snprintf(mqttClientId, sizeof(mqttClientId), "petfeeder-%012llX",
             static_cast<unsigned long long>(ESP.getEfuseMac()));

    mqttClient.setServer(MQTT_HOST, MQTT_PORT);
    mqttClient.setSocketTimeout(2);
    mqttClient.setCallback(mqttCallback);
    lastMqttAttempt = millis() - MQTT_RETRY_MS;
}

void keepNetworkAlive() {
    maintainWifi();
    if (WiFi.status() != WL_CONNECTED) return;

    if (mqttClient.connected()) {
        mqttClient.loop();
        return;
    }

    const unsigned long now = millis();
    if (now - lastMqttAttempt < MQTT_RETRY_MS) return;
    lastMqttAttempt = now;

    if (!mqttClient.connect(mqttClientId, TOPIC_AVAILABILITY, 1, true, "offline")) {
        Serial.printf("MQTT connect failed, rc=%d\n", mqttClient.state());
        return;
    }

    const bool ready =
        mqttClient.subscribe(TOPIC_CONFIG_SET, 1) &&
        mqttClient.subscribe(TOPIC_LED_SET, 1) &&
        mqttClient.subscribe(TOPIC_BUZZER_SET, 1) &&
        publishOnOff(TOPIC_LED_STATE, isLedOn()) &&
        publishOnOff(TOPIC_BUZZER_STATE, isBuzzerOn()) &&
        mqttClient.publish(TOPIC_AVAILABILITY, "online", true);

    if (!ready) {
        espClient.stop();
        return;
    }

    publishDeviceStatus(false, false);
    publishCurrentConfig();
    Serial.printf("MQTT connected to %s:%u\n", MQTT_HOST, MQTT_PORT);
}

void publishCurrentConfig() {
    StaticJsonDocument<192> doc;
    doc["pir_s"]      = feederConfig.pirTimeSec;
    doc["servo_s"]    = feederConfig.servoOpenSec;
    doc["cooldown_s"] = feederConfig.cooldownSec;
    publishJson(TOPIC_CONFIG_STATE, doc, true);
}

void publishFoodLevel(int percentage) {
    StaticJsonDocument<128> doc;
    doc["food_percentage"] = percentage;
    publishJson(TOPIC_TELEMETRY, doc);
}

void publishDeviceStatus(bool pirDetected, bool servoOpen) {
    StaticJsonDocument<128> doc;
    doc["pir"]   = pirDetected;
    doc["servo"] = servoOpen;
    publishJson(TOPIC_STATUS, doc, true);
}