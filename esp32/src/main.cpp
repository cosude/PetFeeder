#include <Arduino.h>

#include "buzzer.h"
#include "led.h"
#include "mqtt.h"

void setup() {
  Serial.begin(115200);
  setupLed();
  setupBuzzer();
  setupMqtt();
}

void loop() {
  serviceMqtt();
  serviceBuzzer();
  delay(10);
}
