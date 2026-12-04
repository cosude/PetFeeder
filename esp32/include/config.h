#pragma once

// --- Network & MQTT ---
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASS ""
#define MQTT_SERVER "broker.hivemq.com"
#define MQTT_PORT 1883

#define MQTT_TOPIC_TELEMETRY "hcmus/petfeeder_2026/telemetry"
#define MQTT_TOPIC_STATUS "hcmus/petfeeder_2026/status"
#define MQTT_TOPIC_CONFIG_SET   "hcmus/petfeeder_2026/config/set"
#define MQTT_TOPIC_CONFIG_STATE "hcmus/petfeeder_2026/config/state"

// --- Hardware Pins ---
#define TRIG_PIN 5
#define ECHO_PIN 18
#define PIR_PIN 19
#define SERVO_PIN 21

// --- Container Calibration (in cm) ---
#define CONTAINER_EMPTY_CM 25  // Distance from sensor to bottom of empty container
#define CONTAINER_FULL_CM 3    // Distance from sensor to food when 100% full
#define MAX_SENSOR_DIST_CM 100 // Max ping distance for NewPing

// --- Default Timing Settings (in seconds) ---
#define DEFAULT_PIR_TIME_S    5
#define DEFAULT_SERVO_OPEN_S  10
#define DEFAULT_COOLDOWN_S    15   // Keep short for testing; change to 3h from UI
#define TELEMETRY_INTERVAL_MS 5000

// Shared runtime configuration (defined in NetworkManager.cpp)
struct FeederConfig {
    unsigned long pirTimeSec;
    unsigned long servoOpenSec;
    unsigned long cooldownSec;
};

extern FeederConfig feederConfig;