#include "led.h"

#include <Arduino.h>

namespace {
constexpr uint8_t LED_PIN = 23;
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
