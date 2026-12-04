#include <Arduino.h>
#include "auto_dispenser.h"
#include "telemetry.h"
#include "network_manager.h"

void setup() {
    Serial.begin(115200);
    setupDispenser();
    setupTelemetry();
    setupNetwork();
    Serial.println("System Boot Complete.");
}

void loop() {
    keepNetworkAlive();
    updateDispenserLoop();

    if (shouldSendTelemetry()) {
        int foodLevel = getFoodPercentage();
        publishFoodLevel(foodLevel);
    }
}