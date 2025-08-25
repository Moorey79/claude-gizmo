// SafetyController.cpp
#include "SafetyController.h"
#include <Arduino.h>

void SafetyController::doSetup(TemperatureController* tempCtrl, ConfigManager* configMgr) {
  tempController = tempCtrl;
  configManager = configMgr; // Store the pointer
  resetSafetyStates();
}

void SafetyController::resetSafetyStates() {
  emergencyShutoffActive = false;
  heaterSafetyActive = false;
  pumpSafetyActive = false;
}

void SafetyController::doLoop() {
  if (!tempController->isValidReading()) return;

  float currentTemp = tempController->getCurrentTemp();
  SystemConfig config = configManager->getConfig(); // Get current settings

  // Layer 1: Absolute Maximum Temperature (Emergency Shutoff)
  if (currentTemp >= config.maxSafetyTemp) {
    if (!emergencyShutoffActive) {
      Serial.println("!!! EMERGENCY SHUTOFF: Max safety temperature exceeded!");
      emergencyShutoffActive = true;
    }
  } else if (emergencyShutoffActive && currentTemp < config.maxSafetyTemp - 2.0) {
    // Hysteresis: Temp must drop by 2 degrees to clear this specific state
    // Note: The system remains in lockdown until a manual 'reset' command.
  }

  // If emergency shutoff is active, force heater OFF and pump ON.
  if (emergencyShutoffActive) {
    tempController->setHeaterOn(false);
    tempController->setPumpOn(true);
    return; // No other logic runs in an emergency
  }
}

bool SafetyController::isEmergencyShutoff() {
  return emergencyShutoffActive;
}

bool SafetyController::isHeaterSafetyActive() {
  return heaterSafetyActive; // Placeholder for future, more granular safety
}

bool SafetyController::isPumpSafetyActive() {
  return pumpSafetyActive; // Placeholder for future, more granular safety
}