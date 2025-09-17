#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>
#include "config.h"

// ============================================================================
// ACTUATORS CLASS - Manages all actuator operations
// ============================================================================

class ActuatorManager {
private:
    // Actuator States
    bool waterPumpState;
    bool doorState;
    bool autoWateringEnabled;
    bool systemLEDState;
    
    // Timing
    unsigned long waterPumpStartTime;
    unsigned long doorOpenStartTime;
    
    // Error handling
    ErrorCode lastError;
    
public:
    ActuatorManager();
    ~ActuatorManager();
    
    // Initialization
    bool initialize();
    
    // Water Pump Operations
    void setWaterPump(bool state);
    void toggleWaterPump();
    bool getWaterPumpState();
    void startWatering();
    void stopWatering();
    bool isWatering();
    
    // Door Operations
    void setDoor(bool state);
    void toggleDoor();
    bool getDoorState();
    void openDoor();
    void closeDoor();
    bool isDoorOpen();
    
    // Auto Watering Operations
    void setAutoWatering(bool enabled);
    bool getAutoWatering();
    void toggleAutoWatering();
    
    // System LED Operations
    void setSystemLED(bool state);
    void toggleSystemLED();
    bool getSystemLEDState();
    void updateSystemLED();
    
    // System Operations
    void emergencyStop();
    void systemReset();
    void update();
    ErrorCode getLastError();
    void clearError();
    
    // Utility Functions
    void printSystemStatus();
    void printActuatorStates();
};

// ============================================================================
// ACTUATOR MANAGER IMPLEMENTATION
// ============================================================================

ActuatorManager::ActuatorManager() 
    : waterPumpState(false),
      doorState(false),
      autoWateringEnabled(true),
      systemLEDState(false),
      waterPumpStartTime(0),
      doorOpenStartTime(0),
      lastError(ERROR_NONE) {
}

ActuatorManager::~ActuatorManager() {
    // Cleanup if needed
}

bool ActuatorManager::initialize() {
    Serial.println("🔧 Initializing Actuator Manager...");
    
    // Initialize pins
    pinMode(WATER_PUMP_PIN, OUTPUT);
    pinMode(DOOR_PIN, OUTPUT);
    pinMode(LED_STATUS_PIN, OUTPUT);
    
    // Initialize relays (Active LOW)
    digitalWrite(WATER_PUMP_PIN, HIGH); // OFF
    digitalWrite(DOOR_PIN, HIGH);      // OFF
    digitalWrite(LED_STATUS_PIN, LOW);  // OFF
    
    Serial.println("✅ Actuator Manager initialized successfully");
    return true;
}

void ActuatorManager::setWaterPump(bool state) {
    waterPumpState = state;
    digitalWrite(WATER_PUMP_PIN, state ? LOW : HIGH); // Active LOW
    
    if (state) {
        waterPumpStartTime = millis();
        Serial.println("💧 Water Pump: ON");
    } else {
        Serial.println("💧 Water Pump: OFF");
    }
}

void ActuatorManager::toggleWaterPump() {
    setWaterPump(!waterPumpState);
}

bool ActuatorManager::getWaterPumpState() {
    return waterPumpState;
}

void ActuatorManager::startWatering() {
    setWaterPump(true);
}

void ActuatorManager::stopWatering() {
    setWaterPump(false);
}

bool ActuatorManager::isWatering() {
    return waterPumpState;
}

void ActuatorManager::setDoor(bool state) {
    doorState = state;
    digitalWrite(DOOR_PIN, state ? LOW : HIGH); // Active LOW
    
    if (state) {
        doorOpenStartTime = millis();
        Serial.println("🚪 Door: OPEN");
    } else {
        Serial.println("🚪 Door: CLOSED");
    }
}

void ActuatorManager::toggleDoor() {
    setDoor(!doorState);
}

bool ActuatorManager::getDoorState() {
    return doorState;
}

void ActuatorManager::openDoor() {
    setDoor(true);
}

void ActuatorManager::closeDoor() {
    setDoor(false);
}

bool ActuatorManager::isDoorOpen() {
    return doorState;
}

void ActuatorManager::setAutoWatering(bool enabled) {
    autoWateringEnabled = enabled;
    Serial.print("🤖 Auto Watering: ");
    Serial.println(enabled ? "ENABLED" : "DISABLED");
}

bool ActuatorManager::getAutoWatering() {
    return autoWateringEnabled;
}

void ActuatorManager::toggleAutoWatering() {
    setAutoWatering(!autoWateringEnabled);
}

void ActuatorManager::setSystemLED(bool state) {
    // Chỉ thay đổi và in log khi trạng thái thực sự thay đổi
    if (systemLEDState != state) {
        systemLEDState = state;
        digitalWrite(LED_STATUS_PIN, state ? HIGH : LOW);
        
        Serial.print("💡 System LED: ");
        Serial.println(state ? "ON" : "OFF");
    }
}

void ActuatorManager::toggleSystemLED() {
    setSystemLED(!systemLEDState);
}

bool ActuatorManager::getSystemLEDState() {
    return systemLEDState;
}

void ActuatorManager::updateSystemLED() {
    // LED indicates system status - chỉ bật khi có hoạt động
    bool systemOK = (millis() - waterPumpStartTime < 5000) || 
                     (millis() - doorOpenStartTime < 5000);
    
    // Chỉ thay đổi LED khi cần thiết
    if (systemLEDState != systemOK) {
        setSystemLED(systemOK);
    }
}

void ActuatorManager::emergencyStop() {
    Serial.println("🚨 EMERGENCY STOP ACTIVATED!");
    setWaterPump(false);
    setDoor(false);
    setAutoWatering(false);
    lastError = ERROR_RELAY_FAILURE;
}

void ActuatorManager::systemReset() {
    Serial.println("🔄 SYSTEM RESET COMPLETED!");
    setWaterPump(false);
    setDoor(false);
    setAutoWatering(true);
    clearError();
}

void ActuatorManager::update() {
    // Auto-close door after duration
    if (doorState && (millis() - doorOpenStartTime >= DOOR_OPEN_DURATION)) {
        Serial.println("🤖 AUTO: Closing door (timeout)");
        setDoor(false);
    }
    
    // Auto-stop watering after duration
    if (waterPumpState && (millis() - waterPumpStartTime >= WATERING_DURATION)) {
        Serial.println("🤖 AUTO: Stopping water pump (timeout)");
        setWaterPump(false);
    }
    
    // Update system LED
    updateSystemLED();
}

ErrorCode ActuatorManager::getLastError() {
    return lastError;
}

void ActuatorManager::clearError() {
    lastError = ERROR_NONE;
}

void ActuatorManager::printSystemStatus() {
    Serial.println("=== ACTUATOR STATUS ===");
    Serial.print("Water Pump: ");
    Serial.println(waterPumpState ? "ON" : "OFF");
    Serial.print("Door: ");
    Serial.println(doorState ? "OPEN" : "CLOSED");
    Serial.print("Auto Watering: ");
    Serial.println(autoWateringEnabled ? "ENABLED" : "DISABLED");
    Serial.print("System LED: ");
    Serial.println(systemLEDState ? "ON" : "OFF");
    Serial.print("Last Error: ");
    Serial.println(lastError);
    Serial.println("=======================");
}

void ActuatorManager::printActuatorStates() {
    Serial.println("=== ACTUATOR STATES ===");
    Serial.print("Water Pump State: ");
    Serial.println(waterPumpState ? "ON" : "OFF");
    Serial.print("Door State: ");
    Serial.println(doorState ? "OPEN" : "CLOSED");
    Serial.print("Auto Watering: ");
    Serial.println(autoWateringEnabled ? "ENABLED" : "DISABLED");
    Serial.print("System LED: ");
    Serial.println(systemLEDState ? "ON" : "OFF");
    Serial.println("=======================");
}

#endif // ACTUATORS_H
