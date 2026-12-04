#include <Arduino.h>
#include "auto_dispenser.h"
#include "telemetry.h"
#include "network_manager.h"
#include "buzzer.h"
#include "led.h"

void setup() {
    Serial.begin(115200);
    setupLed();
    setupBuzzer();
    setupDispenser();
    setupTelemetry();
    setupNetwork();
    Serial.println("System Boot Complete.");
}

void loop() {
    keepNetworkAlive();
    updateDispenserLoop();
    serviceBuzzer();
    if (shouldSendTelemetry()) {
        int foodLevel = getFoodPercentage();
        publishFoodLevel(foodLevel);
    }
    delay(10);
}
