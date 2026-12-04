#include "network_manager.h"
#include "config.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

FeederConfig feederConfig = {
    DEFAULT_PIR_TIME_S,
    DEFAULT_SERVO_OPEN_S,
    DEFAULT_COOLDOWN_S
};

WiFiClient espClient;
PubSubClient mqttClient(espClient);
unsigned long lastReconnectAttempt = 0;

void publishCurrentConfig() {
    if (!mqttClient.connected()) return;

    StaticJsonDocument<192> doc;
    doc["pir_s"] = feederConfig.pirTimeSec;
    doc["servo_s"] = feederConfig.servoOpenSec;
    doc["cooldown_s"] = feederConfig.cooldownSec;

    char buffer[192];
    serializeJson(doc, buffer);

    mqttClient.publish(MQTT_TOPIC_CONFIG_STATE, buffer, true); // retained = true
    Serial.printf("Active config published: %s\n", buffer);
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    if (String(topic) != MQTT_TOPIC_CONFIG_SET) return;

    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
        Serial.printf("Config JSON error: %s\n", err.c_str());
        return;
    }

    if (doc.containsKey("pir_s") && doc["pir_s"].as<long>() > 0) {
        feederConfig.pirTimeSec = doc["pir_s"].as<unsigned long>();
    }
    if (doc.containsKey("servo_s") && doc["servo_s"].as<long>() > 0) {
        feederConfig.servoOpenSec = doc["servo_s"].as<unsigned long>();
    }
    if (doc.containsKey("cooldown_s") && doc["cooldown_s"].as<long>() > 0) {
        feederConfig.cooldownSec = doc["cooldown_s"].as<unsigned long>();
    }

    Serial.printf("Updated config -> PIR: %lus, Servo: %lus, Cooldown: %lus\n",
                  feederConfig.pirTimeSec, feederConfig.servoOpenSec, feederConfig.cooldownSec);

    // Report confirmed state back to Node-RED
    publishCurrentConfig();
}

void setupNetwork() {
    Serial.printf("Connecting to WiFi: %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected.");

    mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
}

void keepNetworkAlive() {
    if (!mqttClient.connected()) {
        // Non-blocking reconnect attempt every 5 seconds
        if (millis() - lastReconnectAttempt > 5000) {
            lastReconnectAttempt = millis();
            String clientId = "ESP32-PetFeeder-" + String(random(0, 1000), HEX);
            if (mqttClient.connect(clientId.c_str())) {
                Serial.println("MQTT connected.");
                mqttClient.subscribe(MQTT_TOPIC_CONFIG_SET);
                publishDeviceStatus(false, false);
                publishCurrentConfig();
            } else {
                Serial.printf("MQTT connect failed, rc=%d\n", mqttClient.state());
            }
        }
    } else {
        mqttClient.loop();
    }
}

void publishFoodLevel(int percentage) {
    if (!mqttClient.connected()) return;

    StaticJsonDocument<128> doc;
    doc["food_percentage"] = percentage;

    char buffer[128];
    serializeJson(doc, buffer);

    mqttClient.publish(MQTT_TOPIC_TELEMETRY, buffer);
    Serial.printf("Published: %s\n", buffer);
}

void publishDeviceStatus(bool pirDetected, bool servoOpen) {
    if (!mqttClient.connected()) return;

    StaticJsonDocument<128> doc;
    doc["pir"] = pirDetected;
    doc["servo"] = servoOpen;

    char buffer[128];
    serializeJson(doc, buffer);

    mqttClient.publish(MQTT_TOPIC_STATUS, buffer, true); // retained = true
    Serial.printf("Status published: %s\n", buffer);
}