#pragma once

// --- MQTT Base & Topics ---
#define MQTT_BASE_TOPIC      "petfeeder"

#define TOPIC_AVAILABILITY   MQTT_BASE_TOPIC "/availability"
#define TOPIC_TELEMETRY      MQTT_BASE_TOPIC "/telemetry"
#define TOPIC_STATUS         MQTT_BASE_TOPIC "/status"
#define TOPIC_CONFIG_SET     MQTT_BASE_TOPIC "/config/set"
#define TOPIC_CONFIG_STATE   MQTT_BASE_TOPIC "/config/state"
#define TOPIC_LED_SET        MQTT_BASE_TOPIC "/led/set"
#define TOPIC_LED_STATE      MQTT_BASE_TOPIC "/led/state"
#define TOPIC_BUZZER_SET     MQTT_BASE_TOPIC "/buzzer/set"
#define TOPIC_BUZZER_STATE   MQTT_BASE_TOPIC "/buzzer/state"

// --- Hardware Pins ---
#define TRIG_PIN   32
#define ECHO_PIN   35
#define PIR_PIN    27
#define SERVO_PIN  25
#define LED_PIN    26
#define BUZZER_PIN 33

// --- Container Calibration (cm) ---
#define CONTAINER_EMPTY_CM 24
#define CONTAINER_FULL_CM  5
#define MAX_SENSOR_DIST_CM 100

// --- Default Timings ---
#define DEFAULT_PIR_TIME_S    5
#define DEFAULT_SERVO_OPEN_S  1
#define DEFAULT_COOLDOWN_S    10000
#define TELEMETRY_INTERVAL_MS 5000
#define WIFI_RETRY_MS         10000
#define MQTT_RETRY_MS         3000

struct FeederConfig {
    unsigned long pirTimeSec;
    unsigned long servoOpenSec;
    unsigned long cooldownSec;
};

extern FeederConfig feederConfig;