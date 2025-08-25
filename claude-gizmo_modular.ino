// gizmo_main.ino - Integrated GIZMO Application

#include "WiFiManager.h"
#include "TemperatureController.h"
#include "ProcessController.h"
#include "SafetyController.h"
#include "RunHistoryManager.h"
#include "ConfigManager.h"
#include <ESPAsyncWebServer.h>
#include "SPIFFS.h"

// --- Create module instances ---
WiFiManager wifiMgr;
TemperatureController tempSensor;
ProcessController processCtrl;
SafetyController safetyCtrl;
RunHistoryManager historyMgr;
ConfigManager configMgr;
AsyncWebServer server(80);

void setup() {
  Serial.begin(115200);
  Serial.println("\nGIZMO - Full System Integration Starting...");

  if(!SPIFFS.begin(true)){
    Serial.println("FATAL ERROR: An Error has occurred while mounting SPIFFS");
    return;
  }
  Serial.println("SPIFFS mounted successfully.");

  // --- Initialize Modules ---
  wifiMgr.init();
  historyMgr.setup(); 
  configMgr.setup();
  tempSensor.doSetup();
  processCtrl.doSetup(&tempSensor, &historyMgr, &configMgr);
  safetyCtrl.doSetup(&tempSensor, &configMgr);

  // --- Setup Web Server Routes ---
  if (wifiMgr.isConnected()) {
    Serial.println("WiFi Connected. Setting up Application Server.");
    
    wifiMgr.setupRoutes(&server);
    
    // --- Test Page Handler (using the reliable manual method) ---
    server.on("/test", HTTP_GET, [](AsyncWebServerRequest *request){
      File file = SPIFFS.open("/test.html", "r");
      if (!file) { request->send(404, "text/plain", "test.html Not Found"); return; }
      String html = file.readString();
      file.close();
      
      // Manually replace placeholders
      String processStateStr; String stateClass;
      if (safetyCtrl.isEmergencyShutoff()) {
        processStateStr = "EMERGENCY SHUTOFF"; stateClass = "emergency";
      } else {
          stateClass = "on";
          switch(processCtrl.getState()){
              case HEATING: processStateStr = "HEATING"; break;
              case PUMPING: processStateStr = "PUMPING"; break;
              case COMPLETE: processStateStr = "COMPLETE"; break;
              default: processStateStr = "IDLE"; stateClass = "off"; break;
          }
      }
      html.replace("%PROCESS_STATE%", processStateStr);
      html.replace("%STATE_CLASS%", stateClass);
      html.replace("%HEATER_STATE%", tempSensor.getHeaterState() ? "ON" : "OFF");
      html.replace("%HEATER_STATE_CLASS%", tempSensor.getHeaterState() ? "on" : "off");
      html.replace("%PUMP_STATE%", tempSensor.getPumpState() ? "ON" : "OFF");
      html.replace("%PUMP_STATE_CLASS%", tempSensor.getPumpState() ? "on" : "off");
      html.replace("%REAL_TEMP%", String(tempSensor.getRawTemp(), 2));
      html.replace("%OVERRIDE_TEMP%", String(tempSensor.getCurrentTemp(), 2));
      html.replace("%OVERRIDE_ACTIVE%", tempSensor.isTempOverridden() ? "<span class='on'>ACTIVE</span>" : "<span class='off'>INACTIVE</span>");
      html.replace("%SAFETY_STATE%", safetyCtrl.isEmergencyShutoff() ? "EMERGENCY" : "Normal");
      html.replace("%SAFETY_STATE_CLASS%", safetyCtrl.isEmergencyShutoff() ? "emergency" : "on");

      // Add navigation link
      html.replace("</body>", "<div style='margin-top:20px;'><a href='/config'>Go to Configuration Page</a></div></body>");
      
      request->send(200, "text/html", html);
    });

    // --- NEW Configuration Page Handlers ---
    server.on("/config", HTTP_GET, [](AsyncWebServerRequest *request){
        File file = SPIFFS.open("/config.html", "r");
        if (!file) { request->send(404, "text/plain", "config.html Not Found"); return; }
        String html = file.readString();
        file.close();

        // Pre-fill the form with current values
        SystemConfig currentConfig = configMgr.getConfig();
        html.replace("%HEATER_STOP%", String(currentConfig.heaterStopTemp));
        html.replace("%PUMP_START%", String(currentConfig.pumpStartTemp));
        html.replace("%PUMP_STOP%", String(currentConfig.pumpStopTemp));
        html.replace("%LATCH_DELAY%", String(currentConfig.heaterLatchDelay));
        html.replace("%SAFETY_MAX%", String(currentConfig.maxSafetyTemp));
        html.replace("%UNSAVED_CHANGES%", configMgr.hasUnsavedChanges() ? "YES" : "NO");

        // Show a status message if settings were just saved
        if (request->hasParam("saved")) {
            html.replace("%STATUS_MESSAGE%", "Settings Updated in Working Memory!");
        } else {
            html.replace("%STATUS_MESSAGE%", "");
        }

        request->send(200, "text/html", html);
    });

    server.on("/saveconfig", HTTP_GET, [](AsyncWebServerRequest *request){
      SystemConfig newConfig = configMgr.getConfig(); // Start with current settings
      if(request->hasParam("heaterStop")) newConfig.heaterStopTemp = request->getParam("heaterStop")->value().toFloat();
      if(request->hasParam("pumpStart")) newConfig.pumpStartTemp = request->getParam("pumpStart")->value().toFloat();
      if(request->hasParam("pumpStop")) newConfig.pumpStopTemp = request->getParam("pumpStop")->value().toFloat();
      if(request->hasParam("latchDelay")) newConfig.heaterLatchDelay = request->getParam("latchDelay")->value().toInt();
      if(request->hasParam("safetyMax")) newConfig.maxSafetyTemp = request->getParam("safetyMax")->value().toFloat();
      
      configMgr.setConfig(newConfig); // Update the working configuration
      request->redirect("/config?saved=true");
    });
    
    // --- Control and Redirect Handlers ---
    server.on("/settemp", HTTP_GET, [](AsyncWebServerRequest *request){ if(request->hasParam("temp")) { float temp = request->getParam("temp")->value().toFloat(); tempSensor.setTempOverride(temp); } request->redirect("/test"); });
    server.on("/cleartemp", HTTP_GET, [](AsyncWebServerRequest *request){ tempSensor.clearTempOverride(); request->redirect("/test"); });
    server.on("/start", HTTP_GET, [](AsyncWebServerRequest *request){ if (!safetyCtrl.isEmergencyShutoff()) processCtrl.startProcess(); request->redirect("/test"); });
    server.on("/stop", HTTP_GET, [](AsyncWebServerRequest *request){ processCtrl.stopProcess(); request->redirect("/test"); });
    server.on("/reset", HTTP_GET, [](AsyncWebServerRequest *request){ safetyCtrl.resetSafetyStates(); request->redirect("/test"); });
    
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){ request->redirect("/test"); });
    server.on("/app", HTTP_GET, [](AsyncWebServerRequest *request){ request->redirect("/test"); });

  } else {
    // Configuration Mode
    wifiMgr.setupRoutes(&server);
  }

  server.begin();
  Serial.println("Web server started.");
}

void loop() {
  // --- Core Logic ---
  tempSensor.doLoop();
  if (safetyCtrl.isEmergencyShutoff()) {
    safetyCtrl.doLoop();
  } else {
    processCtrl.doLoop();
    safetyCtrl.doLoop();
  }

  // --- Serial Command Handler (RESTORED) ---
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd == "ls") {
      Serial.println("\n--- Listing files on SPIFFS ---");
      File root = SPIFFS.open("/");
      File file = root.openNextFile();
      int fileCount = 0;
      while(file){
          Serial.print("  FILE: ");
          Serial.print(file.name());
          Serial.print("\tSIZE: ");
          Serial.println(file.size());
          file = root.openNextFile();
          fileCount++;
      }
      if (fileCount == 0) {
        Serial.println("  No files found.");
      }
      Serial.println("-----------------------------\n");
    }
    // Add other serial commands back here if needed in the future
  }
}