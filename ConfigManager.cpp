// ConfigManager.cpp
#include "ConfigManager.h"
#include <EEPROM.h>
#include <Arduino.h>

// --- Validation Constants ---
// These define the safe operating ranges for user settings.
#define HEATER_STOP_MIN 70.0f
#define HEATER_STOP_MAX 100.0f
#define PUMP_START_MIN  30.0f
#define PUMP_START_MAX  80.0f
#define PUMP_STOP_MIN   25.0f
#define PUMP_STOP_MAX   60.0f
#define SAFETY_MAX_MIN  90.0f
#define SAFETY_MAX_MAX  120.0f
#define LATCH_DELAY_MIN 5000    // 5 seconds
#define LATCH_DELAY_MAX 60000   // 60 seconds

#define EEPROM_START_ADDRESS 100 // Start after WiFi/History data
#define EEPROM_MAGIC_NUMBER 0x1234ABCD

// Implementation for the inequality operator in the SystemConfig struct
bool SystemConfig::operator!=(const SystemConfig& other) const {
  return heaterStopTemp != other.heaterStopTemp ||
         pumpStartTemp != other.pumpStartTemp ||
         pumpStopTemp != other.pumpStopTemp ||
         maxSafetyTemp != other.maxSafetyTemp ||
         heaterLatchDelay != other.heaterLatchDelay;
}

void ConfigManager::setup() {
  // EEPROM size is already set in RunHistoryManager, so we don't need EEPROM.begin() again.
  uint32_t magicNumber;
  EEPROM.get(EEPROM_START_ADDRESS, magicNumber);

  if (magicNumber == EEPROM_MAGIC_NUMBER) {
    // EEPROM has valid data, so load it.
    EEPROM.get(EEPROM_START_ADDRESS + sizeof(uint32_t), a_savedConfig);
    Serial.println("Configuration loaded from EEPROM.");
  } else {
    // EEPROM is uninitialized. Load defaults and save them.
    Serial.println("No valid configuration in EEPROM. Loading defaults.");
    loadDefaults();
    saveToEEPROM(); // Initial save
  }
  // At startup, the working config is a copy of the saved config.
  a_workingConfig = a_savedConfig;
}

void ConfigManager::loadDefaults() {
  a_workingConfig.heaterStopTemp = 85.0f;
  a_workingConfig.pumpStartTemp = 30.0f;
  a_workingConfig.pumpStopTemp = 25.0f;
  a_workingConfig.maxSafetyTemp = 95.0f;
  a_workingConfig.heaterLatchDelay = 15000;
}

SystemConfig ConfigManager::getConfig() {
  return a_workingConfig;
}

void ConfigManager::setConfig(const SystemConfig& newConfig) {
  a_workingConfig = newConfig;
  validateConfig(a_workingConfig);
}

void ConfigManager::validateConfig(SystemConfig& config) {
  config.heaterStopTemp = constrain(config.heaterStopTemp, HEATER_STOP_MIN, HEATER_STOP_MAX);
  config.pumpStartTemp = constrain(config.pumpStartTemp, PUMP_START_MIN, PUMP_START_MAX);
  config.pumpStopTemp = constrain(config.pumpStopTemp, PUMP_STOP_MIN, PUMP_STOP_MAX);
  config.maxSafetyTemp = constrain(config.maxSafetyTemp, SAFETY_MAX_MIN, SAFETY_MAX_MAX);
  config.heaterLatchDelay = constrain(config.heaterLatchDelay, LATCH_DELAY_MIN, LATCH_DELAY_MAX);
}

bool ConfigManager::hasUnsavedChanges() {
  return a_workingConfig != a_savedConfig;
}

void ConfigManager::saveToEEPROM() {
  if (hasUnsavedChanges()) {
    Serial.println("Unsaved configuration changes detected, writing to EEPROM...");
    EEPROM.put(EEPROM_START_ADDRESS, EEPROM_MAGIC_NUMBER);
    EEPROM.put(EEPROM_START_ADDRESS + sizeof(uint32_t), a_workingConfig);
    if (EEPROM.commit()) {
      a_savedConfig = a_workingConfig; // Update the saved state to match
      Serial.println("Configuration saved successfully.");
    } else {
      Serial.println("ERROR: Failed to save configuration.");
    }
  } else {
    Serial.println("No configuration changes to save.");
  }
}