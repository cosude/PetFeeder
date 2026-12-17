#include "auto_dispenser.h"
#include "config.h"
#include <ESP32Servo.h>
#include "network_manager.h"

constexpr unsigned long PIR_DELAY_MS = 3500;

Servo feederServo;

unsigned long motionStartTime = 0;
unsigned long lastMotionTime = 0;
unsigned long servoOpenStartTime = 0;
unsigned long lastFeedTime = 0;

bool isCatPresent = false;
bool isServoOpen = false;
bool hasFedOnce = false;

void setupDispenser() {
    pinMode(PIR_PIN, INPUT);
    ESP32PWM::allocateTimer(2);
    feederServo.setPeriodHertz(50);
    feederServo.attach(SERVO_PIN, 500, 2400); 
    
    // start with close gate
    feederServo.write(0);
    Serial.println("Dispenser initialized. Gate closed.");
}

void updateDispenserLoop() {
    unsigned long now = millis();

    // if gate opens, force closing if open duration exceeds config
    if (isServoOpen) {
        if (now - servoOpenStartTime >= feederConfig.servoOpenSec * 1000) {
            feederServo.write(0); // close gate
            isServoOpen = false; // set gate closed
            isCatPresent = false; // set cat gone
            lastFeedTime = now; // set lastfed current
            hasFedOnce = true; // set hasfed 
            publishDeviceStatus(false, false); // update servo status - closed
            Serial.println("Servo closed. Entering cooldown.");
        }
        return;
    }

    // feeding cooldown, skip if has not fed
    if (hasFedOnce && (now - lastFeedTime < feederConfig.cooldownSec * 1000)) {
        return;
    }

    int pirState = digitalRead(PIR_PIN);
    // if motion detected
    if (pirState == HIGH) {
        lastMotionTime = now;
        // if cat comes, set timer and set the cat already come
        if (!isCatPresent) {
            motionStartTime = now; // set motion timer
            isCatPresent = true; // set cat already come
            publishDeviceStatus(true, false); // update pir status - true
            Serial.println("Motion detected. Starting timer...");
        } 
        // if cat is already there before (and is making motion) and if motion duration exceeds config, dispense food
        else if (now - motionStartTime >= feederConfig.pirTimeSec * 1000) {
            Serial.println("Threshold reached! Opening servo...");
            feederServo.write(20); // open gate
            isServoOpen = true; // set gate opened
            servoOpenStartTime = now; // start open timer
            publishDeviceStatus(true, true); // update servo and pir status - both open
        }
    } 
    // if cat is already there before but no longer making motion (accounting for PIR short delay), stop the motion duration and set cat gone.
    else if (isCatPresent && (now - lastMotionTime >= PIR_DELAY_MS)) {
        isCatPresent = false; // set cat gone
        publishDeviceStatus(false, false); // update pir status - false
        Serial.println("Motion stopped. Timer reset.");
    }
}