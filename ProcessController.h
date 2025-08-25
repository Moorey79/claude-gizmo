// ProcessController.h
#ifndef PROCESS_CONTROLLER_H
#define PROCESS_CONTROLLER_H

#include "TemperatureController.h"
#include "RunHistoryManager.h" 
#include "ConfigManager.h"

enum ProcessState {
  IDLE,
  HEATING,
  PUMPING,
  COMPLETE
};

class ProcessController {
public:
  void doSetup(TemperatureController* tempCtrl, RunHistoryManager* historyMgr, ConfigManager* configMgr);
  void doLoop();
  void startProcess();
  void stopProcess();
  bool isRunning();
  ProcessState getState();

private:
  void updateHeaterControl(float currentTemp);
  void updatePumpControl(float currentTemp);
  void recordRun(bool completedSuccessfully);

  TemperatureController* tempController;
  RunHistoryManager* historyManager; 
  ConfigManager* configManager;

  ProcessState currentState;

  // State tracking for heater latch
  bool heaterHasReachedTarget;
  unsigned long targetReachedTime;

  // Bob's decision tracking
  bool bobsLastHeaterDecision;
  bool bobsLastPumpDecision;
  
  // Auto-stop logic tracking
  bool pumpHasBeenOnOnce;
  bool hasHeatedPastStopTemp; // NEW FLAG

  // Run data tracking
  unsigned long processStartTime;
  float processStartTemp;
};

#endif