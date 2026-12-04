#include "buzzer.h"

#include <Arduino.h>

namespace {
constexpr uint8_t BUZZER_PIN = 25;
constexpr unsigned long BPM = 76;
constexpr unsigned long NOTE_PLAY_PERCENT = 88;
constexpr float PITCH_SHIFT = 1.000f;

constexpr uint16_t REST = 0;
constexpr uint16_t D4 = 294;
constexpr uint16_t F4 = 349;
constexpr uint16_t G4 = 392;
constexpr uint16_t A4 = 440;
constexpr uint16_t C5 = 523;
constexpr uint16_t D5 = 587;
constexpr uint16_t F5 = 698;
constexpr uint16_t G5 = 784;

struct Note {
  uint16_t frequency;
  uint8_t sixteenths;
};

constexpr Note MELODY[] = {
    // Câu 1
    {F5, 2}, {G5, 2}, {F5, 3}, {D5, 1}, {F5, 2}, {D5, 2},
    {C5, 1}, {A4, 1}, {C5, 2}, {C5, 6}, {REST, 2},
    // Câu 2
    {D5, 2}, {C5, 2}, {G4, 1}, {G4, 1}, {A4, 2}, {A4, 6}, {REST, 2},
    // Câu 3
    {F4, 2}, {G4, 2}, {A4, 2}, {C5, 2}, {A4, 12}, {REST, 4},
    // Câu 4
    {F5, 2}, {G5, 2}, {F5, 3}, {D5, 1}, {C5, 2}, {D5, 2},
    {A4, 1}, {G4, 1}, {C5, 2}, {C5, 6}, {REST, 2},
    // Câu 5
    {D5, 2}, {C5, 2}, {G4, 1}, {G4, 1}, {A4, 2}, {A4, 6}, {REST, 2},
    // Câu 6
    {D4, 2}, {F4, 2}, {G4, 2}, {A4, 2}, {F4, 12}, {REST, 4},
};
constexpr size_t NOTE_COUNT = sizeof(MELODY) / sizeof(MELODY[0]);

bool buzzerReady = false;
bool buzzerOn = false;
size_t noteIndex = 0;
unsigned long noteStartedAt = 0;
uint16_t currentFrequency = REST;

unsigned long noteDurationMs(const Note& note) {
  return 60000UL * note.sixteenths / (4 * BPM);
}

void writeFrequency(uint16_t frequency) {
  if (frequency == currentFrequency) return;
  ledcWriteTone(BUZZER_PIN, frequency);
  currentFrequency = frequency;
}
}

void setupBuzzer() {
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  buzzerReady = ledcAttach(BUZZER_PIN, 1000, 10);
  if (!buzzerReady) Serial.println("Buzzer: khong khoi tao duoc PWM");
}

void setBuzzer(bool on) {
  if (!buzzerReady || on == buzzerOn) return;

  buzzerOn = on;
  if (!on) {
    writeFrequency(REST);
    return;
  }

  noteIndex = 0;
  noteStartedAt = millis();
  serviceBuzzer();
}

bool isBuzzerOn() {
  return buzzerOn;
}

void serviceBuzzer() {
  if (!buzzerOn) return;

  unsigned long elapsed = millis() - noteStartedAt;
  unsigned long duration = noteDurationMs(MELODY[noteIndex]);
  while (elapsed >= duration) {
    noteStartedAt += duration;
    elapsed -= duration;
    noteIndex = (noteIndex + 1) % NOTE_COUNT;
    duration = noteDurationMs(MELODY[noteIndex]);
  }

  const unsigned long toneDuration = duration * NOTE_PLAY_PERCENT / 100;
  const auto frequency = static_cast<uint16_t>(MELODY[noteIndex].frequency * PITCH_SHIFT);
  writeFrequency(elapsed < toneDuration ? frequency : REST);
}
