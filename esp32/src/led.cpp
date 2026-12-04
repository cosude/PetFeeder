#include "led.h"
#include "config.h"
#include <Arduino.h>

namespace {
bool ledOn = false;
}

void setLed(bool on) {
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  ledOn = on;
}

void setupLed() {
  pinMode(LED_PIN, OUTPUT);
  setLed(false);
}

bool isLedOn() {
  return ledOn;
}
