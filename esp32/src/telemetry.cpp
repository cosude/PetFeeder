#include "telemetry.h"
#include "config.h"
#include <NewPing.h>

NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_SENSOR_DIST_CM);
unsigned long lastTelemetryTime = 0;

void setupTelemetry() {
    // NewPing initializes pins automatically
    Serial.println("Telemetry (Ultrasonic) initialized.");
}

bool shouldSendTelemetry() {
    if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL_MS) {
        lastTelemetryTime = millis();
        return true;
    }
    return false;
}

int getFoodPercentage() {
    // Take median of 5 pings to filter out ultrasonic noise
    unsigned int uS = sonar.ping_median(5);
    int distanceCm = sonar.convert_cm(uS);

    // If sensor reads 0 (out of range / error), treat as empty or handle gracefully
    if (distanceCm == 0) {
        return 0;
    }
    Serial.print("Distance (cm): ");
    Serial.println(distanceCm);
    // Clamp distance to container bounds
    distanceCm = constrain(distanceCm, CONTAINER_FULL_CM, CONTAINER_EMPTY_CM);
    // Map distance inversely: closer = fuller (100%), farther = emptier (0%)
    int percentage = map(distanceCm, CONTAINER_EMPTY_CM, CONTAINER_FULL_CM, 0, 100);
    return percentage;
}