# ESP32 GIZMO - Single Board System Architecture

## Hardware Setup
```
ESP32 DevKit v1 (38 pin)
├── Display: 3.2" TFT Touch (ILI9341)
├── Temperature: MAX6675 Thermocouple 
├── Heater Control: Relay/SSR on GPIO
├── Pump Control: Relay on GPIO
├── Fluid Sensor: Ultrasonic/Flow sensor
├── Stepper Motor: A4988 driver
└── Status LEDs + Buzzer
```

## Dual-Core Task Distribution

### Core 0 (Protocol CPU)
- **WiFi Management** - Connection, reconnection, config portal
- **Web Server** - Real-time dashboard, API endpoints
- **OTA Updates** - Firmware update handling
- **Bluetooth** - Future phone app communication
- **Data Logging** - EEPROM/SPIFFS runtime storage

### Core 1 (Application CPU) 
- **Temperature Control** - PID/hysteresis heater management
- **Pump Control** - Smart pump cycling with hysteresis
- **GUI Management** - TFT display, touch input, screen updates
- **Safety Systems** - Emergency shutoffs, watchdog timers
- **Sensor Monitoring** - Temperature averaging, fluid level detection

## Software Architecture

### Main Classes Structure
```cpp
// Core Control Systems
class TemperatureController {
    // Handles sensor reading, averaging, control logic
};

class HeaterManager {
    // Hysteresis control, safety delays, emergency shutoff
};

class PumpController { 
    // Smart cycling, flow detection, dry-run protection
};

class FluidManager {
    // Level monitoring, stepper control for output routing
};

// User Interface
class DisplayManager {
    // Screen rendering, touch handling, navigation
};

class WebInterface {
    // Real-time dashboard, settings, remote control
};

// System Management  
class WiFiManager {
    // Connection handling, config portal, reconnection
};

class DataLogger {
    // Runtime tracking, EEPROM management, statistics
};

class SafetySystem {
    // Emergency stops, watchdog, fail-safe modes
};
```

### Process Flow
```
1. STARTUP
   ├── Hardware initialization
   ├── WiFi connection attempt
   ├── Config portal if no connection
   ├── Load settings from EEPROM
   └── Initialize safety systems

2. IDLE STATE
   ├── Display startup screen
   ├── Monitor temperature
   ├── Web dashboard active
   └── Wait for user start command

3. RUNNING STATE
   ├── Temperature control active
   ├── Pump management running
   ├── Fluid level monitoring
   ├── Real-time web updates
   ├── Safety monitoring
   └── Progress tracking

4. COMPLETION
   ├── Controlled shutdown
   ├── Data logging to EEPROM
   ├── Statistics update
   └── Return to idle

5. EMERGENCY MODE
   ├── Immediate heater/pump shutoff
   ├── Alarm activation
   ├── Error logging
   └── Safe state maintenance
```

## Pin Assignment Plan
```
// Display (SPI)
#define TFT_CS     5
#define TFT_DC     2
#define TFT_MOSI   23
#define TFT_MISO   19
#define TFT_CLK    18
#define TFT_RST    4

// Touch (Shared SPI)
#define TOUCH_CS   21

// Thermocouple (SPI)
#define THERMO_CS  15
#define THERMO_CLK 14
#define THERMO_DO  12

// Control Outputs
#define HEATER_PIN 25
#define PUMP_PIN   26
#define BUZZER_PIN 27

// Stepper Motor
#define STEP_PIN   32
#define DIR_PIN    33
#define EN_PIN     13

// Fluid Sensor
#define FLUID_TRIG 16
#define FLUID_ECHO 17

// Status LEDs
#define LED_HEAT   22
#define LED_PUMP   0
#define LED_WIFI   35
```

## Key Features

### Temperature Control
- **Trimmed averaging** (remove outliers from sensor readings)
- **Hysteresis control** to prevent rapid cycling
- **Safety delays** for heater latching
- **Emergency temperature limits**

### Smart Pump Management
- **First-run logic** vs subsequent cycles
- **Hysteresis band** to prevent short cycling
- **Dry-run protection** with flow sensor integration
- **Variable speed control** (if using PWM)

### Advanced GUI
- **Multi-screen navigation** with smooth transitions
- **Real-time graphs** of temperature over time
- **Progress indicators** and time estimates
- **Settings management** with immediate feedback
- **Past runs history** with delete capability

### Web Dashboard
- **Real-time SSE updates** (no polling needed)
- **Mobile-responsive design** 
- **Remote start/stop** with safety confirmations
- **Live temperature graphs**
- **Settings backup/restore**

### WiFi Configuration
- **Auto-connect** to saved networks
- **Config portal** when connection fails
- **Multiple network support** with priority
- **Connection status feedback**

### Future Expansion Ready
- **Bluetooth Low Energy** support
- **Multiple fluid outputs** with stepper positioning
- **Recipe management** system
- **Advanced scheduling** features
- **Cloud data logging** integration

## Development Approach

### Phase 1: Core Control System
1. Temperature reading and control
2. Basic heater/pump logic
3. Safety systems implementation
4. EEPROM data management

### Phase 2: User Interface
1. TFT display setup and basic screens
2. Touch input handling
3. Menu navigation system
4. Real-time data display

### Phase 3: Network Features
1. WiFi connection management
2. Basic web server setup
3. Real-time data streaming
4. Remote control API

### Phase 4: Advanced Features
1. Fluid level monitoring
2. Stepper motor control
3. Advanced GUI features
4. OTA update system

### Phase 5: Polish & Extensions
1. Bluetooth connectivity
2. Mobile app interface
3. Advanced data logging
4. Recipe management

This architecture provides a solid foundation that's much cleaner than your current multi-board setup while being ready for all your planned additions!
