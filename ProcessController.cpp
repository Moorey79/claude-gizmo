// ProcessController.cpp
#include "ProcessController.h"
#include <Arduino.h>

void ProcessController::doSetup(TemperatureController* tempCtrl, RunHistoryManager* historyMgr, ConfigManager* configMgr) {
  tempController = tempCtrl;
  historyManager = historyMgr; 
  configManager = configMgr;
  
  currentState = IDLE;
  heaterHasReachedTarget = false;
  bobsLastHeaterDecision = false;
  bobsLastPumpDecision = false;
  pumpHasBeenOnOnce = false;
  hasHeatedPastStopTemp = false;
  processStartTime = 0;
  processStartTemp = 0.0;
}

void ProcessController::startProcess() {
  if (currentState == IDLE || currentState == COMPLETE) {
    configManager->saveToEEPROM();

    currentState = HEATING;
    heaterHasReachedTarget = false;
    bobsLastHeaterDecision = false;
    bobsLastPumpDecision = false;
    pumpHasBeenOnOnce = false;
    hasHeatedPastStopTemp = false;
    
    processStartTime = millis();
    processStartTemp = tempController->getCurrentTemp();

    Serial.println("Bob is starting the process. State: HEATING");
    Serial.printf("Start Temp: %.2f C\n", processStartTemp);
  }
}

void ProcessController::stopProcess() {
  if (isRunning()) {
    recordRun(false);
  }
  currentState = IDLE;
  tempController->setHeaterOn(false);
  tempController->setPumpOn(false);
  bobsLastHeaterDecision = false;
  bobsLastPumpDecision = false;
  Serial.println("Bob has stopped the process. State: IDLE");
}

bool ProcessController::isRunning() {
  return (currentState != IDLE && currentState != COMPLETE);
}

ProcessState ProcessController::getState() {
  return currentState;
}

void ProcessController::doLoop() {
  if (!isRunning()) {
    return;
  }

  SystemConfig config = configManager->getConfig();
  float currentTemp = tempController->getCurrentTemp();
  if (!tempController->isValidReading()) {
    return;
  }

  updateHeaterControl(currentTemp);
  updatePumpControl(currentTemp);

  if (!hasHeatedPastStopTemp && currentTemp > config.pumpStopTemp) {
      hasHeatedPastStopTemp = true;
      Serial.println("Bob notes temp has risen past the stop threshold, arming auto-complete.");
  }
  
  if (pumpHasBeenOnOnce && hasHeatedPastStopTemp && (currentState == HEATING || currentState == PUMPING) && (currentTemp <= config.pumpStopTemp)) {
    recordRun(true);
    tempController->setHeaterOn(false);
    tempController->setPumpOn(false);
    currentState = COMPLETE;
    Serial.println("Bob says the process is complete. State: COMPLETE");
  }
}

void ProcessController::recordRun(bool completedSuccessfully) {
  unsigned long duration = (millis() - processStartTime) / 1000;
  SystemConfig config = configManager->getConfig();
  
  RunData data;
  data.runDurationSeconds = duration;
  data.startTemp = processStartTemp;
  data.targetTemp = config.heaterStopTemp;
  data.completedSuccessfully = completedSuccessfully;

  historyManager->saveRun(data);
}

void ProcessController::updateHeaterControl(float currentTemp) {
  SystemConfig config = configManager->getConfig();
  bool bobWantsHeaterOn = false;

  if (!heaterHasReachedTarget && currentTemp >= config.heaterStopTemp) {
    heaterHasReachedTarget = true;
    targetReachedTime = millis();
    Serial.printf("Bob sees temperature has reached the target of %.1f C.\n", config.heaterStopTemp);
  }
  
  if (!heaterHasReachedTarget) {
    bobWantsHeaterOn = true;
  } else {
    bobWantsHeaterOn = (millis() - targetReachedTime < config.heaterLatchDelay);
  }
  
  if (bobWantsHeaterOn != bobsLastHeaterDecision) {
    tempController->setHeaterOn(bobWantsHeaterOn);
    bobsLastHeaterDecision = bobWantsHeaterOn;
    if (heaterHasReachedTarget && !bobWantsHeaterOn) {
        Serial.println("Bob says heater latch delay is over, turning heater OFF.");
    } else {
        Serial.printf("Bob changed his mind - heater %s.\n", bobWantsHeaterOn ? "ON" : "OFF");
    }
  }
}

void ProcessController::updatePumpControl(float currentTemp) {
  SystemConfig config = configManager->getConfig();
  bool bobWantsPumpOn = false;

  // Bob's primary pump logic based on hysteresis
  if (tempController->getPumpState()) {
    // If pump is on, it should stay on until temp drops to stop point
    bobWantsPumpOn = (currentTemp > config.pumpStopTemp);
  } else {
    // If pump is off, it should stay off until temp rises to start point
    bobWantsPumpOn = (currentTemp >= config.pumpStartTemp);
  }

  // --- Bob's REFINED Safety Override ---
  // If the pump has already been on once during this run, THEN it must
  // stay on as long as the heater is also on.
  if (pumpHasBeenOnOnce && tempController->getHeaterState()) {
    bobWantsPumpOn = true;
  }
  
  // Bob only acts if his opinion changes
  if (bobWantsPumpOn != bobsLastPumpDecision) {
    // Track if the pump has been turned on for the first time
    if (bobWantsPumpOn && !pumpHasBeenOnOnce) {
        pumpHasBeenOnOnce = true;
        Serial.println("Bob notes the pump has been on for the first time this run.");
    }

    tempController->setPumpOn(bobWantsPumpOn);
    bobsLastPumpDecision = bobWantsPumpOn;
    
    if (pumpHasBeenOnOnce && tempController->getHeaterState()) {
        Serial.println("Bob is keeping the pump ON for heater safety.");
    } else {
        Serial.printf("Bob changed his mind - pump %s (temp is %.1f C).\n", bobWantsPumpOn ? "ON" : "OFF", currentTemp);
    }
  }
}