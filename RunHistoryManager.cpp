// RunHistoryManager.cpp
#include "RunHistoryManager.h"
#include <EEPROM.h>
#include <Arduino.h>

// Define a "magic number" to check if the EEPROM has been initialized by our code
#define EEPROM_MAGIC_NUMBER 0xDEADBEEF
#define EEPROM_START_ADDRESS 0

void RunHistoryManager::setup() {
  // Allocate 512 bytes for EEPROM storage. Adjust if more is needed.
  EEPROM.begin(512);

  uint32_t magicNumber;
  EEPROM.get(EEPROM_START_ADDRESS, magicNumber);

  if (magicNumber == EEPROM_MAGIC_NUMBER) {
    // EEPROM is valid, load the data
    Serial.println("Loading run history from EEPROM.");
    EEPROM.get(EEPROM_START_ADDRESS + sizeof(uint32_t), a_runCount);
    EEPROM.get(EEPROM_START_ADDRESS + sizeof(uint32_t) + sizeof(int), a_nextRunIndex);

    // Bounds check the loaded values
    if (a_runCount < 0 || a_runCount > MAX_RUNS_TO_STORE) a_runCount = 0;
    if (a_nextRunIndex < 0 || a_nextRunIndex >= MAX_RUNS_TO_STORE) a_nextRunIndex = 0;

    int dataAddress = EEPROM_START_ADDRESS + sizeof(uint32_t) + (2 * sizeof(int));
    for (int i = 0; i < a_runCount; i++) {
      EEPROM.get(dataAddress + (i * sizeof(RunData)), a_runHistory[i]);
    }
    Serial.printf("Loaded %d historical runs.\n", a_runCount);

  } else {
    // EEPROM is not formatted or is new, so initialize it
    Serial.println("EEPROM not formatted. Initializing run history.");
    formatEEPROM();
  }
}

void RunHistoryManager::saveRun(const RunData& runData) {
  a_runHistory[a_nextRunIndex] = runData;
  
  int dataAddress = EEPROM_START_ADDRESS + sizeof(uint32_t) + (2 * sizeof(int)) + (a_nextRunIndex * sizeof(RunData));
  EEPROM.put(dataAddress, runData);
  
  a_nextRunIndex = (a_nextRunIndex + 1) % MAX_RUNS_TO_STORE;
  
  if (a_runCount < MAX_RUNS_TO_STORE) {
    a_runCount++;
  }
  
  EEPROM.put(EEPROM_START_ADDRESS + sizeof(uint32_t), a_runCount);
  EEPROM.put(EEPROM_START_ADDRESS + sizeof(uint32_t) + sizeof(int), a_nextRunIndex);

  if (EEPROM.commit()) {
    Serial.println("Run data saved to EEPROM successfully.");
  } else {
    Serial.println("ERROR: Failed to save run data to EEPROM.");
  }
  
  printHistory();
}

int RunHistoryManager::getRunCount() {
  return a_runCount;
}

RunData RunHistoryManager::getRun(int index) {
  if (index >= 0 && index < a_runCount) {
    return a_runHistory[index];
  }
  // Return an empty/default struct if the index is invalid
  return RunData{0, 0.0, 0.0, false};
}

void RunHistoryManager::printHistory() {
  Serial.println("\n--- Stored Run History ---");
  Serial.printf("Total Runs Saved: %d\n", a_runCount);
  if (a_runCount == 0) {
    Serial.println("No history available.");
  } else {
    for (int i = 0; i < a_runCount; i++) {
      RunData run = getRun(i);
      Serial.printf("Run %d: Duration=%ds, StartT=%.1fC, TargetT=%.1fC, Success=%s\n",
                    i + 1,
                    run.runDurationSeconds,
                    run.startTemp,
                    run.targetTemp,
                    run.completedSuccessfully ? "Yes" : "No");
    }
  }
  Serial.println("--------------------------\n");
}

void RunHistoryManager::clearHistory() {
    Serial.println("Clearing all run history from EEPROM.");
    formatEEPROM();
}

void RunHistoryManager::formatEEPROM() {
    a_runCount = 0;
    a_nextRunIndex = 0;
    EEPROM.put(EEPROM_START_ADDRESS, EEPROM_MAGIC_NUMBER);
    EEPROM.put(EEPROM_START_ADDRESS + sizeof(uint32_t), a_runCount);
    EEPROM.put(EEPROM_START_ADDRESS + sizeof(uint32_t) + sizeof(int), a_nextRunIndex);
    EEPROM.commit();
}