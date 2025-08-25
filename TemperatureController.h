// TemperatureController.h
#ifndef TEMPERATURE_CONTROLLER_H
#define TEMPERATURE_CONTROLLER_H

#include "max6675.h"

class TemperatureController {
public:
  void doSetup();
  void doLoop();

  float getRawTemp();
  float getCurrentTemp();
  bool isValidReading();

  void setHeaterOn(bool on);
  void setPumpOn(bool on);
  bool getHeaterState();
  bool getPumpState();

  void setTempOverride(float temp);
  void clearTempOverride();
  bool isTempOverridden();

private:
  float calculateFilteredTemp();

  MAX6675* thermocouple;
  
  float a_rawTemp; // New variable to hold the last raw reading
  float a_currentTemp;
  bool a_validReading;

  bool a_heaterState;
  bool a_pumpState;

  bool a_isOverrideActive;
  float a_overrideTemp;
};

#endif