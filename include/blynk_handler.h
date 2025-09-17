#ifndef BLYNK_HANDLER_H
#define BLYNK_HANDLER_H

#include <Arduino.h>
#include <BlynkSimpleEsp32.h>
#include "config.h"
#include "sensors.h"
#include "actuators.h"
#include "data_analytics.h"

// ============================================================================
// BLYNK HANDLER CLASS - Manages Blynk communication
// ============================================================================

class BlynkHandler {
private:
    SensorManager* sensorManager;
    ActuatorManager* actuatorManager;
    DataAnalytics* analytics;
    
    // Connection status
    bool isConnected;
    unsigned long lastConnectionCheck;
    
public:
    BlynkHandler(SensorManager* sensors, ActuatorManager* actuators, DataAnalytics* analytics);
    ~BlynkHandler();
    
    // Initialization
    bool initialize();
    void connect();
    
    // Connection Management
    bool isBlynkConnected();
    void checkConnection();
    
    // Data Transmission
    void sendSensorData();
    void sendActuatorStates();
    void sendSystemStatus();
    void sendErrorStatus();
    
    // Blynk Write Handlers
    void handleWaterPumpControl(int value);
    void handleDoorControl(int value);
    void handleTestWaterPump(int value);
    void handleTestDoor(int value);
    void handleAutoWateringToggle(int value);
    void handleManualWaterPump(int value);
    void handleManualDoor(int value);
    void handleEmergencyStop(int value);
    void handleSystemReset(int value);
    void handleMoistureThreshold(int value);
    void handleExportExcel(int value);
    void handleGoogleSheets(int value);
    
    // System Operations
    void update();
    void printConnectionStatus();
};

// ============================================================================
// BLYNK HANDLER IMPLEMENTATION
// ============================================================================

BlynkHandler::BlynkHandler(SensorManager* sensors, ActuatorManager* actuators, DataAnalytics* analytics) 
    : sensorManager(sensors),
      actuatorManager(actuators),
      analytics(analytics),
      isConnected(false),
      lastConnectionCheck(0) {
}

BlynkHandler::~BlynkHandler() {
    // Cleanup if needed
}

bool BlynkHandler::initialize() {
    Serial.println("🔧 Initializing Blynk Handler...");
    
    // Connect to WiFi first
    Serial.println("📡 Connecting to WiFi...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    // Wait for WiFi connection
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println();
        Serial.print("✅ WiFi connected! IP: ");
        Serial.println(WiFi.localIP());
        
        // Now connect to Blynk
        Serial.println("📡 Connecting to Blynk...");
        Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);
        
        // Give Blynk time to connect
        delay(2000);
        isConnected = Blynk.connected();
        
        if (isConnected) {
            Serial.println("✅ Blynk Handler initialized successfully");
            Serial.println("🎉 Connected to Blynk!");
        } else {
            Serial.println("⚠️ Blynk connection failed, but WiFi is OK");
            Serial.println("   Will retry connection in loop");
        }
    } else {
        Serial.println();
        Serial.println("❌ WiFi connection failed!");
        Serial.println("   Check SSID and password in config.h");
        isConnected = false;
    }
    
    return isConnected;
}

void BlynkHandler::connect() {
    Blynk.run();
    isConnected = Blynk.connected();
}

bool BlynkHandler::isBlynkConnected() {
    return isConnected;
}

void BlynkHandler::checkConnection() {
    if (millis() - lastConnectionCheck >= 5000) { // Check every 5 seconds
        isConnected = Blynk.connected();
        lastConnectionCheck = millis();
        
        if (!isConnected) {
            Serial.println("⚠️ Blynk connection lost, attempting to reconnect...");
        }
    }
}

void BlynkHandler::sendSensorData() {
    if (!isConnected) return;
    
    // Send soil moisture data
    Blynk.virtualWrite(V9, sensorManager->getSoilMoisturePercent());
    
    // Send moisture threshold
    Blynk.virtualWrite(V9, sensorManager->getMoistureThreshold());
    
    // Send Data Analytics data
    Blynk.virtualWrite(V13, analytics->getMoistureTrend(7));
    Blynk.virtualWrite(V14, analytics->getWateringFrequency(7));
    Blynk.virtualWrite(V15, analytics->getPlantHealthScore());
    Blynk.virtualWrite(V16, analytics->getRecommendations());
}

void BlynkHandler::sendActuatorStates() {
    if (!isConnected) return;
    
    // Send water pump state
    Blynk.virtualWrite(V11, actuatorManager->getWaterPumpState() ? 1 : 0);
    
    // Send door state
    Blynk.virtualWrite(V10, actuatorManager->getDoorState() ? 1 : 0);
    
    // Send auto watering state
    Blynk.virtualWrite(V4, actuatorManager->getAutoWatering() ? 1 : 0);
}

void BlynkHandler::sendSystemStatus() {
    if (!isConnected) return;
    
    // Send system LED state
    Blynk.virtualWrite(V12, actuatorManager->getSystemLEDState() ? 1 : 0);
    
    // Send error status
    ErrorCode error = sensorManager->getLastError();
    if (error != ERROR_NONE) {
        Blynk.virtualWrite(V7, 1); // Emergency stop
    }
}

void BlynkHandler::sendErrorStatus() {
    if (!isConnected) return;
    
    ErrorCode sensorError = sensorManager->getLastError();
    ErrorCode actuatorError = actuatorManager->getLastError();
    
    if (sensorError != ERROR_NONE || actuatorError != ERROR_NONE) {
        Blynk.virtualWrite(V7, 1); // Emergency stop
        Serial.println("🚨 Error status sent to Blynk");
    }
}

void BlynkHandler::handleWaterPumpControl(int value) {
    bool state = value > 0;
    Serial.println("=== BLYNK COMMAND RECEIVED ===");
    Serial.print("V0 (Bơm Nước): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setWaterPump(state);
}

void BlynkHandler::handleDoorControl(int value) {
    bool state = value > 0;
    Serial.println("=== BLYNK COMMAND RECEIVED ===");
    Serial.print("V1 (Cửa): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setDoor(state);
}

void BlynkHandler::handleTestWaterPump(int value) {
    bool state = value > 0;
    Serial.println("=== TEST COMMAND RECEIVED ===");
    Serial.print("V2 (Thử Bơm): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setWaterPump(state);
}

void BlynkHandler::handleTestDoor(int value) {
    bool state = value > 0;
    Serial.println("=== TEST COMMAND RECEIVED ===");
    Serial.print("V3 (Thử Cửa): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setDoor(state);
}

void BlynkHandler::handleAutoWateringToggle(int value) {
    bool state = value > 0;
    Serial.println("=== AUTO COMMAND RECEIVED ===");
    Serial.print("V4 (Tự Động Tưới): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setAutoWatering(state);
}

void BlynkHandler::handleManualWaterPump(int value) {
    bool state = value > 0;
    Serial.println("=== MANUAL COMMAND RECEIVED ===");
    Serial.print("V5 (Bơm Thủ Công): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setWaterPump(state);
}

void BlynkHandler::handleManualDoor(int value) {
    bool state = value > 0;
    Serial.println("=== MANUAL COMMAND RECEIVED ===");
    Serial.print("V6 (Cửa Thủ Công): ");
    Serial.println(state ? "ON" : "OFF");
    Serial.println("=============================");
    actuatorManager->setDoor(state);
}

void BlynkHandler::handleEmergencyStop(int value) {
    bool state = value > 0;
    Serial.println("=== EMERGENCY STOP ===");
    Serial.println("V7 (Dừng Khẩn Cấp)");
    Serial.println("=============================");
    if (state) {
        actuatorManager->emergencyStop();
        Serial.println("🚨 EMERGENCY STOP ACTIVATED!");
    }
}

void BlynkHandler::handleSystemReset(int value) {
    bool state = value > 0;
    Serial.println("=== SYSTEM RESET ===");
    Serial.println("V8 (Reset Hệ Thống)");
    Serial.println("=============================");
    if (state) {
        actuatorManager->systemReset();
        Serial.println("🔄 SYSTEM RESET COMPLETED!");
    }
}

void BlynkHandler::handleMoistureThreshold(int value) {
    int threshold = value;
    Serial.println("=== THRESHOLD UPDATE ===");
    Serial.print("V9 (Ngưỡng Độ Ẩm): ");
    Serial.print(threshold);
    Serial.println("%");
    Serial.println("=============================");
    sensorManager->setMoistureThreshold(threshold);
}

void BlynkHandler::handleExportExcel(int value) {
    if (value == 1) {
        Serial.println("📊 Exporting data to Excel...");
        
        String excelData;
        analytics->exportToExcel(excelData);
        
        // Print Excel data to Serial Monitor
        Serial.println("=== EXCEL DATA ===");
        Serial.println(excelData);
        Serial.println("==================");
        
        // Send confirmation to Blynk
        Blynk.virtualWrite(V17, 0); // Reset button
        
        Serial.println("✅ Excel data exported successfully!");
        Serial.println("📋 Copy the data above and paste into Excel");
    }
}

void BlynkHandler::handleGoogleSheets(int value) {
    if (value == 1) {
        Serial.println("📊 Sending data to Google Sheets...");
        
        // Send data to Google Sheets
        analytics->sendToGoogleSheets();
        
        // Send confirmation to Blynk
        Blynk.virtualWrite(V18, 0); // Reset button
        
        Serial.println("✅ Google Sheets upload completed!");
    }
}

void BlynkHandler::update() {
    // Run Blynk
    Blynk.run();
    
    // Check connection and retry if needed
    checkConnection();
    
    // If not connected, try to reconnect
    if (!isConnected && WiFi.status() == WL_CONNECTED) {
        static unsigned long lastRetry = 0;
        if (millis() - lastRetry >= 10000) { // Retry every 10 seconds
            Serial.println("🔄 Retrying Blynk connection...");
            Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);
            delay(1000);
            isConnected = Blynk.connected();
            lastRetry = millis();
        }
    }
    
    // Send data periodically
    static unsigned long lastDataSend = 0;
    if (millis() - lastDataSend >= 2000) { // Send every 2 seconds
        sendSensorData();
        sendActuatorStates();
        sendSystemStatus();
        lastDataSend = millis();
    }
}

void BlynkHandler::printConnectionStatus() {
    Serial.println("=== BLYNK STATUS ===");
    Serial.print("Connected: ");
    Serial.println(isConnected ? "YES" : "NO");
    Serial.print("WiFi SSID: ");
    Serial.println(WIFI_SSID);
    Serial.println("===================");
}

#endif // BLYNK_HANDLER_H
