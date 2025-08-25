#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <EEPROM.h>
#include <ArduinoJson.h>

// WiFi Configuration Storage
#define EEPROM_WIFI_ADDRESS 0
struct WiFiConfig {
  char ssid[32];
  char password[64];
  bool valid;
  uint32_t checksum;
};

class WiFiManager {
public:
  void init();
  bool isConnected();
  String getIP();
  String getSSID();
  void setupRoutes(AsyncWebServer* server);
  
private:
  WiFiConfig wifiConfig;
  
  uint32_t calculateWiFiChecksum(const WiFiConfig& cfg);
  void loadWiFiConfig();
  void saveWiFiConfig();
  String scanNetworks();
  bool connectToSavedWiFi();
  void startConfigPortal();
};

#endif