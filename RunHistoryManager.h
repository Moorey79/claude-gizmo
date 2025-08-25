// RunHistoryManager.h
#ifndef RUN_HISTORY_MANAGER_H
#define RUN_HISTORY_MANAGER_H

#include <stdint.h>

// The maximum number of runs we will store in EEPROM
const int MAX_RUNS_TO_STORE = 10;

// A structure to hold all the data for a single completed run
struct RunData {
  uint32_t runDurationSeconds;
  float startTemp;
  float targetTemp;
  bool completedSuccessfully; // true if it finished, false if stopped early
};

class RunHistoryManager {
public:
  void setup();
  void saveRun(const RunData& runData);
  int getRunCount();
  RunData getRun(int index);
  void printHistory(); // A helper to display all saved runs
  void clearHistory(); // A helper to erase all data

private:
  int a_runCount;
  int a_nextRunIndex;
  RunData a_runHistory[MAX_RUNS_TO_STORE];
  
  void formatEEPROM();
};

#endif