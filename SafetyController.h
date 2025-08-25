// SafetyController.h
#ifndef SAFETY_CONTROLLER_H
#define SAFETY_CONTROLLER_H

#include "TemperatureController.h"
#include "ConfigManager.h" // Include the new manager

class SafetyController {
public:
  void doSetup(TemperatureController* tempCtrl, ConfigManager* configMgr);
  void doLoop();
  void resetSafetyStates();

  bool isEmergencyShutoff();
  bool isHeaterSafetyActive();
  bool isPumpSafetyActive();

private:
  TemperatureController* tempController;
  ConfigManager* configManager; // Pointer to the config manager

  // Safety states
  bool emergencyShutoffActive;
  bool heaterSafetyActive;
  bool pumpSafetyActive;
};

#endif