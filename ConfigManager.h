// ConfigManager.h
#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <stdint.h>

// This structure holds all user-configurable settings in one place.
struct SystemConfig {
  float heaterStopTemp;
  float pumpStartTemp;
  float pumpStopTemp;
  float maxSafetyTemp;
  unsigned long heaterLatchDelay;

  // This allows us to easily check if the settings have changed.
  bool operator!=(const SystemConfig& other) const;
};


class ConfigManager {
public:
  void setup();
  void loadDefaults();
  
  SystemConfig getConfig();
  void setConfig(const SystemConfig& newConfig);

  bool hasUnsavedChanges();
  void saveToEEPROM();

private:
  void validateConfig(SystemConfig& config);
  
  SystemConfig a_workingConfig; // Live settings used by the system [cite: 19, 539]
  SystemConfig a_savedConfig;   // Settings last loaded from or saved to EEPROM [cite: 19, 539]
};

#endif