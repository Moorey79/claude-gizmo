#include "WiFiManager.h"

// Initialize WiFi manager
void WiFiManager::init() {
  Serial.println("WiFiManager: Initializing...");
  
  // Initialize EEPROM
  EEPROM.begin(512);
  
  // Load saved configuration
  loadWiFiConfig();
  
  // Try to connect to saved network
  bool connected = connectToSavedWiFi();
  
  if (!connected) {
    // Start configuration portal
    startConfigPortal();
  }
  
  Serial.println("WiFiManager: Ready");
}

// Check if WiFi is connected
bool WiFiManager::isConnected() {
  return (WiFi.status() == WL_CONNECTED);
}

// Get current IP address
String WiFiManager::getIP() {
  if (isConnected()) {
    return WiFi.localIP().toString();
  }
  return "Not connected";
}

// Get current SSID
String WiFiManager::getSSID() {
  if (isConnected()) {
    return WiFi.SSID();
  }
  return "Not connected";
}

// Calculate checksum for WiFi config
uint32_t WiFiManager::calculateWiFiChecksum(const WiFiConfig& cfg) {
  uint32_t sum = 0;
  const uint8_t* data = (const uint8_t*)&cfg;
  for (size_t i = 0; i < sizeof(WiFiConfig) - sizeof(uint32_t); i++) {
    sum += data[i];
  }
  return sum;
}

// Load WiFi configuration from EEPROM
void WiFiManager::loadWiFiConfig() {
  EEPROM.get(EEPROM_WIFI_ADDRESS, wifiConfig);
  uint32_t calculatedChecksum = calculateWiFiChecksum(wifiConfig);
  
  if (wifiConfig.checksum != calculatedChecksum) {
    // Invalid config - clear it
    memset(&wifiConfig, 0, sizeof(wifiConfig));
    wifiConfig.valid = false;
    Serial.println("WiFiManager: No valid configuration found");
  } else {
    Serial.println("WiFiManager: Configuration loaded - " + String(wifiConfig.ssid));
  }
}

// Save WiFi configuration to EEPROM
void WiFiManager::saveWiFiConfig() {
  wifiConfig.checksum = calculateWiFiChecksum(wifiConfig);
  EEPROM.put(EEPROM_WIFI_ADDRESS, wifiConfig);
  EEPROM.commit();
  Serial.println("WiFiManager: Configuration saved");
}

// Scan for available networks and return JSON
String WiFiManager::scanNetworks() {
  Serial.println("WiFiManager: Scanning for networks...");
  int n = WiFi.scanNetworks();
  
  DynamicJsonDocument doc(2048);
  JsonArray networks = doc.createNestedArray("networks");
  
  for (int i = 0; i < n; i++) {
    JsonObject network = networks.createNestedObject();
    network["ssid"] = WiFi.SSID(i);
    network["rssi"] = WiFi.RSSI(i);
    network["security"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "Open" : "Secured";
    network["channel"] = WiFi.channel(i);
  }
  
  String jsonString;
  serializeJson(doc, jsonString);
  WiFi.scanDelete(); // Free memory
  return jsonString;
}

// Try to connect to saved WiFi
bool WiFiManager::connectToSavedWiFi() {
  if (!wifiConfig.valid || strlen(wifiConfig.ssid) == 0) {
    return false;
  }
  
  Serial.println("WiFiManager: Attempting connection to - " + String(wifiConfig.ssid));
  WiFi.begin(wifiConfig.ssid, wifiConfig.password);
  
  // Wait up to 15 seconds for connection
  int timeout = 0;
  while (WiFi.status() != WL_CONNECTED && timeout < 30) {
    delay(500);
    Serial.print(".");
    timeout++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFiManager: Connected! IP - " + WiFi.localIP().toString());
    return true;
  } else {
    Serial.println("\nWiFiManager: Connection failed");
    return false;
  }
}

// Start configuration access point
void WiFiManager::startConfigPortal() {
  Serial.println("WiFiManager: Starting configuration portal...");
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ESP32-WiFi-Setup", "setup123");
  
  Serial.println("WiFiManager: Configuration portal active");
  Serial.println("Network: ESP32-WiFi-Setup");
  Serial.println("Password: setup123");
  Serial.println("Open browser to: 192.168.4.1");
}

// Setup web server routes for WiFi management
void WiFiManager::setupRoutes(AsyncWebServer* server) {
  // Main configuration page
  server->on("/", HTTP_GET, [this](AsyncWebServerRequest *request){
    String html = "<!DOCTYPE html>";
    html += "<html><head><title>ESP32 WiFi Setup</title>";
    html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
    html += "<style>";
    html += "body { font-family: Arial, sans-serif; margin: 20px; background: #f0f0f0; }";
    html += ".container { max-width: 500px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; }";
    html += ".network-list { margin: 20px 0; max-height: 300px; overflow-y: auto; border: 1px solid #ddd; border-radius: 5px; }";
    html += ".network-item { padding: 10px; border-bottom: 1px solid #eee; cursor: pointer; transition: background 0.2s; }";
    html += ".network-item:hover { background: #f5f5f5; }";
    html += ".network-item.selected { background: #007bff; color: white; }";
    html += "input, button { width: 100%; padding: 10px; margin: 10px 0; border: 1px solid #ddd; border-radius: 5px; box-sizing: border-box; }";
    html += "button { background: #007bff; color: white; border: none; cursor: pointer; font-size: 16px; }";
    html += "button:hover { background: #0056b3; }";
    html += "button:disabled { background: #ccc; cursor: not-allowed; }";
    html += ".status { padding: 10px; margin: 10px 0; border-radius: 5px; text-align: center; display: none; }";
    html += ".status.loading { background: #fff3cd; color: #856404; }";
    html += ".status.success { background: #d4edda; color: #155724; }";
    html += ".status.error { background: #f8d7da; color: #721c24; }";
    html += "h1 { color: #333; text-align: center; }";
    html += "</style></head><body>";
    html += "<div class=\"container\">";
    html += "<h1>ESP32 WiFi Setup</h1>";
    html += "<button onclick=\"scanNetworks()\" id=\"scanBtn\">Scan for Networks</button>";
    html += "<div id=\"status\" class=\"status\"></div>";
    html += "<h3>Available Networks:</h3>";
    html += "<div id=\"networkList\" class=\"network-list\">";
    html += "<div style=\"padding: 20px; text-align: center; color: #666;\">Click 'Scan for Networks' to find available WiFi networks</div>";
    html += "</div>";
    html += "<h3>Connection Details:</h3>";
    html += "<input type=\"text\" id=\"ssid\" placeholder=\"Network Name (SSID)\" readonly>";
    html += "<input type=\"password\" id=\"password\" placeholder=\"Password (leave blank for open networks)\">";
    html += "<button onclick=\"connectToWiFi()\" id=\"connectBtn\" disabled>Connect to WiFi</button>";
    html += "</div>";
    
    html += "<script>";
    html += "let selectedNetwork = null;";
    html += "function showStatus(message, type) {";
    html += "  const status = document.getElementById('status');";
    html += "  status.textContent = message;";
    html += "  status.className = 'status ' + type;";
    html += "  status.style.display = 'block';";
    html += "}";
    html += "function hideStatus() {";
    html += "  document.getElementById('status').style.display = 'none';";
    html += "}";
    html += "function scanNetworks() {";
    html += "  const scanBtn = document.getElementById('scanBtn');";
    html += "  scanBtn.disabled = true;";
    html += "  scanBtn.textContent = 'Scanning...';";
    html += "  showStatus('Scanning for WiFi networks...', 'loading');";
    html += "  fetch('/scan')";
    html += "    .then(response => response.json())";
    html += "    .then(data => {";
    html += "      displayNetworks(data.networks);";
    html += "      hideStatus();";
    html += "      scanBtn.disabled = false;";
    html += "      scanBtn.textContent = 'Scan for Networks';";
    html += "    })";
    html += "    .catch(error => {";
    html += "      showStatus('Error scanning networks: ' + error, 'error');";
    html += "      scanBtn.disabled = false;";
    html += "      scanBtn.textContent = 'Scan for Networks';";
    html += "    });";
    html += "}";
    html += "function displayNetworks(networks) {";
    html += "  const networkList = document.getElementById('networkList');";
    html += "  networkList.innerHTML = '';";
    html += "  if (networks.length === 0) {";
    html += "    networkList.innerHTML = '<div style=\"padding: 20px; text-align: center; color: #666;\">No networks found</div>';";
    html += "    return;";
    html += "  }";
    html += "  networks.forEach(network => {";
    html += "    const item = document.createElement('div');";
    html += "    item.className = 'network-item';";
    html += "    const securityIcon = network.security === 'Open' ? '🔓' : '🔒';";
    html += "    item.innerHTML = securityIcon + ' ' + network.ssid + ' (' + network.rssi + ' dBm)';";
    html += "    item.onclick = () => selectNetwork(network, item);";
    html += "    networkList.appendChild(item);";
    html += "  });";
    html += "}";
    html += "function selectNetwork(network, element) {";
    html += "  document.querySelectorAll('.network-item').forEach(item => {";
    html += "    item.classList.remove('selected');";
    html += "  });";
    html += "  element.classList.add('selected');";
    html += "  selectedNetwork = network;";
    html += "  document.getElementById('ssid').value = network.ssid;";
    html += "  document.getElementById('password').value = '';";
    html += "  document.getElementById('connectBtn').disabled = false;";
    html += "  if (network.security !== 'Open') {";
    html += "    document.getElementById('password').focus();";
    html += "  }";
    html += "}";
    html += "function connectToWiFi() {";
    html += "  if (!selectedNetwork) {";
    html += "    showStatus('Please select a network first', 'error');";
    html += "    return;";
    html += "  }";
    html += "  const ssid = document.getElementById('ssid').value;";
    html += "  const password = document.getElementById('password').value;";
    html += "  if (!ssid) {";
    html += "    showStatus('Please enter a network name', 'error');";
    html += "    return;";
    html += "  }";
    html += "  const connectBtn = document.getElementById('connectBtn');";
    html += "  connectBtn.disabled = true;";
    html += "  connectBtn.textContent = 'Connecting...';";
    html += "  showStatus('Connecting to ' + ssid + '...', 'loading');";
    html += "  fetch('/connect', {";
    html += "    method: 'POST',";
    html += "    headers: { 'Content-Type': 'application/x-www-form-urlencoded' },";
    html += "    body: 'ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password)";
    html += "  })";
    html += "  .then(response => response.text())";
    html += "  .then(data => {";
    html += "    if (data.includes('successful')) {";
    html += "      showStatus('Successfully connected to ' + ssid + '!', 'success');";
    html += "      setTimeout(() => { window.location.href = '/app'; }, 3000);";
    html += "    } else {";
    html += "      showStatus('Connection failed: ' + data, 'error');";
    html += "      connectBtn.disabled = false;";
    html += "      connectBtn.textContent = 'Connect to WiFi';";
    html += "    }";
    html += "  })";
    html += "  .catch(error => {";
    html += "    showStatus('Connection error: ' + error, 'error');";
    html += "    connectBtn.disabled = false;";
    html += "    connectBtn.textContent = 'Connect to WiFi';";
    html += "  });";
    html += "}";
    html += "</script></body></html>";
    
    request->send(200, "text/html", html);
  });

  // Network scan endpoint
  server->on("/scan", HTTP_GET, [this](AsyncWebServerRequest *request){
    String networks = scanNetworks();
    request->send(200, "application/json", networks);
  });

  // Connection endpoint
  server->on("/connect", HTTP_POST, [this](AsyncWebServerRequest *request){
    if (request->hasParam("ssid", true)) {
      String ssid = request->getParam("ssid", true)->value();
      String password = request->hasParam("password", true) ? request->getParam("password", true)->value() : "";
      
      Serial.println("WiFiManager: Attempting connection to - " + ssid);
      
      // Save new WiFi config
      memset(&wifiConfig, 0, sizeof(wifiConfig));
      ssid.toCharArray(wifiConfig.ssid, sizeof(wifiConfig.ssid));
      password.toCharArray(wifiConfig.password, sizeof(wifiConfig.password));
      wifiConfig.valid = true;
      saveWiFiConfig();
      
      // Try to connect
      WiFi.begin(wifiConfig.ssid, wifiConfig.password);
      
      // Wait for connection
      int timeout = 0;
      while (WiFi.status() != WL_CONNECTED && timeout < 20) {
        delay(500);
        timeout++;
      }
      
      if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WiFiManager: Connection successful! IP - " + WiFi.localIP().toString());
        request->send(200, "text/plain", "Connection successful! IP: " + WiFi.localIP().toString());
      } else {
        Serial.println("WiFiManager: Connection failed");
        request->send(400, "text/plain", "Connection failed - check password and signal strength");
      }
    } else {
      request->send(400, "text/plain", "Missing SSID parameter");
    }
  });

  // Status endpoint
  server->on("/status", HTTP_GET, [this](AsyncWebServerRequest *request){
    DynamicJsonDocument doc(256);
    doc["connected"] = isConnected();
    if (isConnected()) {
      doc["ssid"] = getSSID();
      doc["ip"] = getIP();
      doc["rssi"] = WiFi.RSSI();
    }
    
    String jsonString;
    serializeJson(doc, jsonString);
    request->send(200, "application/json", jsonString);
  });

  // Application page (when connected)
  server->on("/app", HTTP_GET, [this](AsyncWebServerRequest *request){
    if (!isConnected()) {
      request->redirect("/");
      return;
    }
    
    String html = "<!DOCTYPE html>";
    html += "<html><head><title>ESP32 Application</title>";
    html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
    html += "<style>";
    html += "body { font-family: Arial, sans-serif; margin: 20px; background: #f0f0f0; }";
    html += ".container { max-width: 600px; margin: 0 auto; background: white; padding: 20px; border-radius: 10px; }";
    html += ".wifi-info { background: #e7f3ff; padding: 10px; border-radius: 5px; margin-bottom: 20px; }";
    html += "h1 { color: #333; text-align: center; }";
    html += "</style></head><body>";
    html += "<div class=\"container\">";
    html += "<h1>ESP32 Application</h1>";
    html += "<div class=\"wifi-info\">";
    html += "<strong>WiFi Connected:</strong> " + getSSID() + "<br>";
    html += "<strong>IP Address:</strong> " + getIP() + "<br>";
    html += "<strong>Signal Strength:</strong> " + String(WiFi.RSSI()) + " dBm";
    html += "</div>";
    html += "<p>Your ESP32 is now connected to WiFi and ready for your application!</p>";
    html += "<p><a href=\"/\">← Back to WiFi Setup</a></p>";
    html += "</div></body></html>";
    
    request->send(200, "text/html", html);
  });
}