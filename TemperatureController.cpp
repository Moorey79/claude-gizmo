// TemperatureController.cpp
#include "TemperatureController.h"
#include <Arduino.h>

// Pin definitions
#define PUMP_PIN 25
#define HEATER_PIN 26
#define THERMO_SO_PIN 27
#define THERMO_CS_PIN 14
#define THERMO_SCK_PIN 12

// Filtering
#define NUM_READINGS 5
float readings[NUM_READINGS];
int readIndex = 0;

void TemperatureController::doSetup() {
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(HEATER_PIN, OUTPUT);
  
  digitalWrite(PUMP_PIN, LOW);
  digitalWrite(HEATER_PIN, LOW);

  a_heaterState = false;
  a_pumpState = false;

  thermocouple = new MAX6675(THERMO_SCK_PIN, THERMO_CS_PIN, THERMO_SO_PIN);
  a_validReading = false;
  a_rawTemp = 0.0;
  a_currentTemp = 0.0;
  
  a_isOverrideActive = false;
  a_overrideTemp = 0.0;

  for (int i = 0; i < NUM_READINGS; i++) {
    readings[i] = 0;
  }
}

void TemperatureController::doLoop() {
  static unsigned long lastReadTime = 0;
  if (millis() - lastReadTime > 500) {
    lastReadTime = millis();
    
    // The doLoop is now the ONLY place that reads from the sensor
    a_rawTemp = thermocouple->readCelsius();

    if (isnan(a_rawTemp)) {
      a_validReading = false;
    } else {
      a_validReading = true;
      readings[readIndex] = a_rawTemp;
      readIndex = (readIndex + 1) % NUM_READINGS;
      a_currentTemp = calculateFilteredTemp();
    }
  }
}

float TemperatureController::getCurrentTemp() {
  if (a_isOverrideActive) {
    return a_overrideTemp;
  }
  return a_currentTemp;
}

void TemperatureController::setTempOverride(float temp) {
  a_overrideTemp = temp;
  a_isOverrideActive = true;
}

void TemperatureController::clearTempOverride() {
  a_isOverrideActive = false;
}

bool TemperatureController::isTempOverridden() {
  return a_isOverrideActive;
}

// This function NO LONGER talks to the hardware.
// It just returns the last value read by doLoop().
float TemperatureController::getRawTemp() {
  return a_rawTemp; // *** THIS LINE WAS MISSING ***
}

bool TemperatureController::isValidReading() {
  return a_validReading;
}

void TemperatureController::setHeaterOn(bool on) {
  digitalWrite(HEATER_PIN, on ? HIGH : LOW);
  a_heaterState = on;
}

void TemperatureController::setPumpOn(bool on) {
  digitalWrite(PUMP_PIN, on ? HIGH : LOW);
  a_pumpState = on;
}

bool TemperatureController::getHeaterState() {
  return a_heaterState;
}

bool TemperatureController::getPumpState() {
  return a_pumpState;
}

float TemperatureController::calculateFilteredTemp() {
  float total = 0;
  for (int i = 0; i < NUM_READINGS; i++) {
    total += readings[i];
  }
  return total / NUM_READINGS;
}