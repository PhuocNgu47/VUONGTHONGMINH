#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include <MFRC522.h>
// DHT11 removed - sensor was broken
// #include <DHT.h>
#include "config.h"

// ============================================================================
// SENSORS CLASS - Manages all sensor operations
// ============================================================================

class SensorManager {
private:
    // RFID
    MFRC522 rfid;
    MFRC522::MIFARE_Key key;
    byte authorizedUIDs[MAX_AUTHORIZED_CARDS][CARD_UID_SIZE];
    int authorizedCardCount;
    
    // Soil Moisture
    int soilMoistureValue;
    int soilMoisturePercent;
    int moistureThreshold;
    
    // DHT11 removed - sensor was broken
    // DHT dht;
    // float temperature;
    // float humidity;
    // bool dhtInitialized;
    
    // Timing
    unsigned long lastSensorRead;
    // unsigned long lastDHTRead;
    
    // Error handling
    ErrorCode lastError;
    
public:
    SensorManager();
    ~SensorManager();
    
    // Initialization
    bool initialize();
    bool initializeRFID();
    void initializeSoilMoisture();
    
    // RFID Operations
    bool isCardPresent();
    bool isAuthorizedCard();
    void addAuthorizedCard(byte* uid);
    void removeAuthorizedCard(byte* uid);
    void printCardUID();
    byte* getCardUID();
    void haltCard();
    
    // Soil Moisture Operations
    void readSoilMoisture();
    int getSoilMoistureValue();
    int getSoilMoisturePercent();
    void setMoistureThreshold(int threshold);
    int getMoistureThreshold();
    bool isSoilDry();
    
    // DHT11 removed - sensor was broken
    // void initializeDHT();
    // void readDHT();
    // float getTemperature();
    // float getHumidity();
    // bool isDHTInitialized();
    
    // System Operations
    void update();
    ErrorCode getLastError();
    void clearError();
    
    // Utility Functions
    void printHex(byte *buffer, byte bufferSize);
    void printDec(byte *buffer, byte bufferSize);
    void printSystemStatus();
};

// ============================================================================
// SENSOR MANAGER IMPLEMENTATION
// ============================================================================

SensorManager::SensorManager() 
    : rfid(SS_PIN, RST_PIN), 
      soilMoistureValue(0), 
      soilMoisturePercent(0),
      moistureThreshold(MOISTURE_THRESHOLD_DEFAULT),
      lastSensorRead(0),
      lastError(ERROR_NONE),
      authorizedCardCount(0) {
    
    // Initialize MIFARE key
    for (byte i = 0; i < 6; i++) {
        key.keyByte[i] = 0xFF;
    }
    
    // Add default authorized card
    byte defaultUID[] = {0x70, 0xBF, 0x89, 0x22};
    addAuthorizedCard(defaultUID);
}

SensorManager::~SensorManager() {
    // Cleanup if needed
}

bool SensorManager::initialize() {
    Serial.println("🔧 Initializing Sensor Manager...");
    
    // Initialize RFID
    if (!initializeRFID()) {
        lastError = ERROR_RFID_COMMUNICATION;
        return false;
    }
    
    // Initialize Soil Moisture
    initializeSoilMoisture();
    
    // Initialize DHT11 (optional - skip if sensor is broken)
    // initializeDHT();
    
    Serial.println("✅ Sensor Manager initialized successfully");
    return true;
}

bool SensorManager::initializeRFID() {
    Serial.println("📡 Initializing RFID...");
    
    SPI.begin();
    rfid.PCD_Init();
    
    // Skip self-test for now (có thể gây lỗi)
    // if (!rfid.PCD_PerformSelfTest()) {
    //     Serial.println("❌ RFID self-test failed");
    //     return false;
    // }
    
    Serial.println("✅ RFID initialized");
    Serial.print("📋 Authorized cards: ");
    Serial.println(authorizedCardCount);
    
    for (int i = 0; i < authorizedCardCount; i++) {
        Serial.print("Card ");
        Serial.print(i + 1);
        Serial.print(": ");
        printHex(authorizedUIDs[i], CARD_UID_SIZE);
        Serial.println();
    }
    
    return true;
}

void SensorManager::initializeSoilMoisture() {
    Serial.println("💧 Initializing Soil Moisture Sensor...");
    pinMode(SOIL_MOISTURE_PIN, INPUT);
    Serial.println("✅ Soil Moisture Sensor initialized");
}

// DHT11 removed - sensor was broken

bool SensorManager::isCardPresent() {
    return rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial();
}

bool SensorManager::isAuthorizedCard() {
    if (rfid.uid.size != CARD_UID_SIZE) return false;
    
    for (int i = 0; i < authorizedCardCount; i++) {
        bool match = true;
        for (byte j = 0; j < CARD_UID_SIZE; j++) {
            if (rfid.uid.uidByte[j] != authorizedUIDs[i][j]) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

void SensorManager::addAuthorizedCard(byte* uid) {
    if (authorizedCardCount < MAX_AUTHORIZED_CARDS) {
        for (byte i = 0; i < CARD_UID_SIZE; i++) {
            authorizedUIDs[authorizedCardCount][i] = uid[i];
        }
        authorizedCardCount++;
        Serial.print("✅ Added authorized card: ");
        printHex(uid, CARD_UID_SIZE);
        Serial.println();
    } else {
        Serial.println("❌ Maximum authorized cards reached");
    }
}

void SensorManager::removeAuthorizedCard(byte* uid) {
    for (int i = 0; i < authorizedCardCount; i++) {
        bool match = true;
        for (byte j = 0; j < CARD_UID_SIZE; j++) {
            if (authorizedUIDs[i][j] != uid[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            // Shift remaining cards
            for (int k = i; k < authorizedCardCount - 1; k++) {
                for (byte j = 0; j < CARD_UID_SIZE; j++) {
                    authorizedUIDs[k][j] = authorizedUIDs[k + 1][j];
                }
            }
            authorizedCardCount--;
            Serial.print("✅ Removed authorized card: ");
            printHex(uid, CARD_UID_SIZE);
            Serial.println();
            return;
        }
    }
    Serial.println("❌ Card not found in authorized list");
}

void SensorManager::printCardUID() {
    Serial.print("UID: ");
    printHex(rfid.uid.uidByte, rfid.uid.size);
    Serial.println();
}

byte* SensorManager::getCardUID() {
    return rfid.uid.uidByte;
}

void SensorManager::haltCard() {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}

void SensorManager::readSoilMoisture() {
    soilMoistureValue = analogRead(SOIL_MOISTURE_PIN);
    soilMoisturePercent = map(soilMoistureValue, DRY_VALUE, WET_VALUE, 0, 100);
    soilMoisturePercent = constrain(soilMoisturePercent, 0, 100);
    
    Serial.print("💧 Soil Moisture: ");
    Serial.print(soilMoistureValue);
    Serial.print(" raw | ");
    Serial.print(soilMoisturePercent);
    Serial.println("%");
    
    if (isSoilDry()) {
        Serial.println("⚠️ Soil is dry! Need watering.");
    }
}

int SensorManager::getSoilMoistureValue() {
    return soilMoistureValue;
}

int SensorManager::getSoilMoisturePercent() {
    return soilMoisturePercent;
}

void SensorManager::setMoistureThreshold(int threshold) {
    moistureThreshold = constrain(threshold, 10, 80);
    Serial.print("🔧 Moisture threshold set to: ");
    Serial.print(moistureThreshold);
    Serial.println("%");
}

int SensorManager::getMoistureThreshold() {
    return moistureThreshold;
}

bool SensorManager::isSoilDry() {
    return soilMoisturePercent < moistureThreshold;
}

// DHT11 removed - sensor was broken

void SensorManager::update() {
    // Read sensors periodically
    if (millis() - lastSensorRead >= SENSOR_READ_INTERVAL) {
        readSoilMoisture();
        lastSensorRead = millis();
    }
}

ErrorCode SensorManager::getLastError() {
    return lastError;
}

void SensorManager::clearError() {
    lastError = ERROR_NONE;
}

void SensorManager::printHex(byte *buffer, byte bufferSize) {
    for (byte i = 0; i < bufferSize; i++) {
        Serial.print(buffer[i] < 0x10 ? " 0" : " ");
        Serial.print(buffer[i], HEX);
    }
}

void SensorManager::printDec(byte *buffer, byte bufferSize) {
    for (byte i = 0; i < bufferSize; i++) {
        Serial.print(buffer[i] < 0x10 ? " 0" : " ");
        Serial.print(buffer[i], DEC);
    }
}

void SensorManager::printSystemStatus() {
    Serial.println("=== SENSOR STATUS ===");
    Serial.print("Soil Moisture: ");
    Serial.print(soilMoisturePercent);
    Serial.println("%");
    Serial.print("Threshold: ");
    Serial.print(moistureThreshold);
    Serial.println("%");
    Serial.print("Authorized Cards: ");
    Serial.println(authorizedCardCount);
    Serial.print("Last Error: ");
    Serial.println(lastError);
    Serial.println("====================");
}

#endif // SENSORS_H
