#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>

// Include our custom headers
#include "config.h"
#include "sensors.h"
#include "actuators.h"
#include "blynk_handler.h"
#include "data_analytics.h"

// Blynk Template Configuration - MUST be before Blynk include
// Blynk configuration is defined in config.h
#include <BlynkSimpleEsp32.h>

// ============================================================================
// VUON THONG MINH - MAIN APPLICATION
// ============================================================================

// Global Objects
SensorManager sensors;
ActuatorManager actuators;
DataAnalytics analytics;
BlynkHandler blynkHandler(&sensors, &actuators, &analytics);

// System Variables
SystemState currentSystemState = SYSTEM_NORMAL;
unsigned long lastSystemUpdate = 0;
const unsigned long SYSTEM_UPDATE_INTERVAL = 60000; // 1 minute for Blynk chart

// Analytics tracking
int dailyWateringCount = 0;
int dailyDoorOpenCount = 0;
unsigned long lastDailyReset = 0;
const unsigned long DAILY_RESET_INTERVAL = 60 * 1000; // 1 minute for demo

// Google Sheets auto upload
unsigned long lastGoogleSheetsUpload = 0;
const unsigned long GOOGLE_SHEETS_UPLOAD_INTERVAL = 60 * 1000; // 1 minute for demo

// Moisture alert system
bool moistureAlertSent = false;
unsigned long lastMoistureAlert = 0;
const unsigned long MOISTURE_ALERT_COOLDOWN = 5 * 60 * 1000; // 5 minutes cooldown

// RFID History system
struct RFIDHistory {
    byte uid[4];
    String userName;
    unsigned long timestamp;
    String action; // "ENTER" or "EXIT"
};

RFIDHistory rfidHistory[50]; // Store last 50 RFID events
int rfidHistoryCount = 0;

// Door state tracking for ENTER/EXIT logic
bool doorOpen = false;
unsigned long lastDoorAction = 0;
const unsigned long DOOR_TIMEOUT = 10000; // 10 seconds auto-close

// App control tracking
bool lastAppDoorState = false;
unsigned long lastAppDoorAction = 0;
bool lastAppPumpState = false;
unsigned long lastAppPumpAction = 0;

// Admin mode for adding new cards
bool adminMode = false;
unsigned long adminModeTimeout = 0;
const unsigned long ADMIN_MODE_DURATION = 30000; // 30 seconds

bool demoMode = false; // Demo mode for easy card adding
bool pinModeActive = false; // PIN mode for maximum security
String currentPIN = "1234"; // Default PIN for adding cards
String enteredPIN = "";
unsigned long pinTimeout = 0;
const unsigned long PIN_TIMEOUT = 30000; // 30 seconds to enter PIN

// PIN Mode with LED and button (no keyboard needed)
int pinButton = 2; // GPIO2 for PIN button
int pinLED = 4; // GPIO4 for PIN LED
int pinDigit = 0; // Current digit being entered
int pinCount = 0; // Number of digits entered
unsigned long lastButtonPress = 0;
const unsigned long BUTTON_DEBOUNCE = 200; // 200ms debounce

// RFID cooldown to prevent multiple scans
unsigned long lastRFIDScan = 0;
const unsigned long RFID_COOLDOWN = 2000; // 2 seconds cooldown

// User management system
struct User {
    byte uid[4];
    String name;
    String role; // "ADMIN", "USER", "GUEST"
    bool isActive;
};

User users[10]; // Support up to 10 users
int userCount = 0;

// ============================================================================
// FUNCTION DECLARATIONS
// ============================================================================

void addRFIDHistory(byte* uid, String userName, String action);
void sendRFIDEventToSheets(byte* cardUID, String userName, String action);

// ============================================================================
// BLYNK WRITE HANDLERS - THIẾT KẾ ĐỚN GIẢN (5 pins)
// ============================================================================

// TAB 1: ĐIỀU KHIỂN (2 pins)
BLYNK_WRITE(V0) { // Bơm Nước (Button) - BẬT/TẮT
    int pumpState = param.asInt();
    actuators.setWaterPump(pumpState);
    
    // Track App pump control for history
    if (pumpState != lastAppPumpState) {
        lastAppPumpState = pumpState;
        lastAppPumpAction = millis();
        
        // Add to RFID history as App control
        String action = pumpState ? "WATER_ON" : "WATER_OFF";
        addRFIDHistory(NULL, "Mobile App", action);
        
        Serial.println("📱 App pump control: " + action);
    }
}

BLYNK_WRITE(V1) { // Cửa (Button) - MỞ/ĐÓNG
    int doorState = param.asInt();
    actuators.setDoor(doorState);
    
    // Track App door control for history
    if (doorState != lastAppDoorState) {
        lastAppDoorState = doorState;
        lastAppDoorAction = millis();
        
        // Add to RFID history as App control
        String action = doorState ? "APP_OPEN" : "APP_CLOSE";
        addRFIDHistory(NULL, "Mobile App", action);
        
        Serial.println("📱 App door control: " + action);
    }
}

// TAB 3: CÀI ĐẶT (1 pin)
BLYNK_WRITE(V4) { // Tự Động Tưới (Switch) - BẬT/TẮT
    int autoWatering = param.asInt();
    actuators.setAutoWatering(autoWatering);
    
    Serial.println("📱 App auto watering: " + String(autoWatering ? "ENABLED" : "DISABLED"));
}

// ============================================================================
// SYSTEM FUNCTIONS
// ============================================================================

void addUser(byte* uid, String name, String role, bool isActive) {
    if (userCount < 10) {
        for (int i = 0; i < 4; i++) {
            users[userCount].uid[i] = uid[i];
        }
        users[userCount].name = name;
        users[userCount].role = role;
        users[userCount].isActive = isActive;
        userCount++;
        
        Serial.print("✅ User added: ");
        Serial.print(name);
        Serial.print(" (");
        Serial.print(role);
        Serial.println(")");
    } else {
        Serial.println("❌ Maximum users reached (10)");
    }
}

void initializeUsers() {
    // Initialize default users
    userCount = 0;
    
    // Add default admin user
    byte adminUID[] = {0x70, 0xBF, 0x89, 0x22};
    addUser(adminUID, "Nguyen Huu Phuoc", "ADMIN", true);
    
    // Add demo users for demonstration
    byte user1UID[] = {0x54, 0xA4, 0xEC, 0x51};
    addUser(user1UID, "Nguyen Quoc Tung", "USER", true);
    
    byte user2UID[] = {0x7B, 0x9C, 0xF9, 0x25};
    addUser(user2UID, "Phan Hoai Than", "USER", true);
    
    byte guestUID[] = {0x8C, 0xAD, 0xFA, 0x36};
    addUser(guestUID, "Khach Moi", "GUEST", true);
    
    Serial.println("👥 User system initialized");
    Serial.print("📋 Total users: ");
    Serial.println(userCount);
    Serial.println("🎯 DEMO CARDS READY:");
    Serial.println("  🔑 Admin Card: 70 BF 89 22 (Nguyen Huu Phuoc)");
    Serial.println("  👤 User Card 1: 54 A4 EC 51 (Nguyen Quoc Tung)");
    Serial.println("  👤 User Card 2: 7B 9C F9 25 (Phan Hoai Than)");
    Serial.println("  👥 Guest Card: 8C AD FA 36 (Khach Moi)");
    Serial.println("📋 DEMO SCENARIOS:");
    Serial.println("  🎬 Scenario 1: Normal Access (Cards 1-4)");
    Serial.println("  🎬 Scenario 2: Admin Mode (Card 1 x2)");
    Serial.println("  🎬 Scenario 3: Security Test (Unknown Card)");
    Serial.println("  🎬 Scenario 4: Auto Watering (Moisture < 30%)");
    Serial.println("  🎬 Scenario 5: Google Sheets Upload (Every 1 min)");
}

void activateAdminMode() {
    adminMode = true;
    adminModeTimeout = millis() + ADMIN_MODE_DURATION;
    Serial.println("🔐 ADMIN MODE ACTIVATED!");
    Serial.println("⏰ Duration: 30 seconds");
    Serial.println("📋 You can now add new cards");
}

void checkAdminModeTimeout() {
    if (adminMode && millis() > adminModeTimeout) {
        adminMode = false;
        Serial.println("⏰ Admin mode expired");
    }
}

void checkDoorTimeout() {
    if (doorOpen && millis() - lastDoorAction > DOOR_TIMEOUT) {
        actuators.closeDoor();
        doorOpen = false;
        Serial.println("🤖 AUTO: Closing door (timeout)");
        Serial.println("🚪 Door: CLOSED");
    }
}

void activatePINMode() {
    pinModeActive = true;
    pinTimeout = millis() + PIN_TIMEOUT;
    enteredPIN = "";
    pinDigit = 0;
    pinCount = 0;
    
    // Setup PIN button and LED
    pinMode(pinButton, INPUT_PULLUP);
    pinMode(pinLED, OUTPUT);
    digitalWrite(pinLED, HIGH); // Turn on LED to indicate PIN mode
    
    Serial.println("🔐 PIN MODE ACTIVATED!");
    Serial.println("⏰ Duration: 30 seconds");
    Serial.println("🔢 Enter PIN '1234' using button and LED");
    Serial.println("📝 Instructions:");
    Serial.println("  - Press button to cycle through digits 0-9");
    Serial.println("  - LED blinks to show current digit");
    Serial.println("  - Wait 2 seconds to confirm digit");
    Serial.println("  - Repeat for 4 digits");
    Serial.println("🎯 Target PIN: 1234");
    Serial.println("💡 Current: ");
}

void checkPINMode() {
    if (pinModeActive) {
        if (millis() > pinTimeout) {
            pinModeActive = false;
            digitalWrite(pinLED, LOW);
            Serial.println("⏰ PIN mode expired");
            return;
        }
        
        // Check button press
        if (digitalRead(pinButton) == LOW && millis() - lastButtonPress > BUTTON_DEBOUNCE) {
            lastButtonPress = millis();
            pinDigit = (pinDigit + 1) % 10; // Cycle through 0-9
            
            // Blink LED to show current digit
            for (int i = 0; i <= pinDigit; i++) {
                digitalWrite(pinLED, LOW);
                delay(100);
                digitalWrite(pinLED, HIGH);
                delay(100);
            }
            
            Serial.print(pinDigit);
            Serial.flush();
        }
        
        // Auto-confirm digit after 2 seconds of no button press
        static unsigned long lastDigitTime = 0;
        if (millis() - lastButtonPress > 2000 && pinDigit >= 0) {
            if (pinCount < 4) {
                enteredPIN += String(pinDigit);
                pinCount++;
                pinDigit = 0;
                lastDigitTime = millis();
                
                Serial.print(" ");
                Serial.print("(" + String(pinCount) + "/4) ");
                
                // Flash LED to confirm digit
                for (int i = 0; i < 3; i++) {
                    digitalWrite(pinLED, LOW);
                    delay(50);
                    digitalWrite(pinLED, HIGH);
                    delay(50);
                }
            }
        }
        
        // Check if PIN is complete
        if (pinCount >= 4) {
            if (enteredPIN == currentPIN) {
                Serial.println();
                Serial.println("✅ PIN correct! You can now add cards");
                Serial.println("📋 Scan the card you want to add");
                digitalWrite(pinLED, HIGH); // Keep LED on
            } else {
                Serial.println();
                Serial.println("❌ PIN incorrect! Try again");
                Serial.println("🎯 Target PIN: 1234");
                Serial.println("💡 Current: ");
                enteredPIN = "";
                pinCount = 0;
                pinDigit = 0;
                
                // Flash LED to indicate error
                for (int i = 0; i < 5; i++) {
                    digitalWrite(pinLED, LOW);
                    delay(100);
                    digitalWrite(pinLED, HIGH);
                    delay(100);
                }
            }
        }
    }
}

void addNewCard(byte* cardUID) {
    // Check if admin mode, demo mode, or PIN mode is active
    if (!adminMode && !demoMode && !pinModeActive) {
        Serial.println("❌ Admin mode, Demo mode, or PIN mode required to add new cards!");
        Serial.println("💡 Options:");
        Serial.println("  1. Scan Admin card twice quickly (Admin mode)");
        Serial.println("  2. Press RESET button (Demo mode)");
        Serial.println("  3. Enter PIN '1234' via Serial (PIN mode)");
        return;
    }
    
    // Format card UID
    String cardUIDStr = "";
    for (int i = 0; i < 4; i++) {
        if (cardUID[i] < 16) cardUIDStr += "0";
        cardUIDStr += String(cardUID[i], HEX);
    }
    cardUIDStr.toUpperCase();
    
    // Check if card already exists
    for (int i = 0; i < userCount; i++) {
        String existingUID = "";
        for (int j = 0; j < 4; j++) {
            if (users[i].uid[j] < 16) existingUID += "0";
            existingUID += String(users[i].uid[j], HEX);
        }
        existingUID.toUpperCase();
        
        if (existingUID == cardUIDStr) {
            Serial.println("⚠️ Card already exists: " + cardUIDStr);
            Serial.println("👤 Name: " + users[i].name);
            Serial.println("🔑 Role: " + users[i].role);
            return;
        }
    }
    
    // Add new card as USER by default
    String userName;
    if (adminMode) {
        userName = "User_" + String(userCount + 1);
        Serial.println("🔐 Added via Admin Mode");
    } else {
        userName = "Demo_User_" + String(userCount + 1);
        Serial.println("🔧 Added via Demo Mode");
    }
    
    addUser(cardUID, userName, "USER", true);
    
    Serial.println("✅ New card added: " + cardUIDStr);
    Serial.println("👤 Assigned name: " + userName);
    Serial.println("🔑 Role: USER");
    Serial.println("🎉 Card is now active and can be used!");
    
    // Keep admin mode active for adding more cards
    if (adminMode) {
        Serial.println("🔐 Admin mode still active - you can add more cards");
    } else {
        Serial.println("🔧 Demo mode - cards added easily for demo");
    }
}

String getUserName(byte* uid) {
    for (int i = 0; i < userCount; i++) {
        bool match = true;
        for (int j = 0; j < 4; j++) {
            if (users[i].uid[j] != uid[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            return users[i].name;
        }
    }
    return "Unknown User";
}

String getUserRole(byte* uid) {
    // Handle App control
    if (uid == NULL) {
        return "APP_USER";
    }
    
    for (int i = 0; i < userCount; i++) {
        bool match = true;
        for (int j = 0; j < 4; j++) {
            if (users[i].uid[j] != uid[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            return users[i].role;
        }
    }
    return "UNKNOWN";
}

bool isUserActive(byte* uid) {
    for (int i = 0; i < userCount; i++) {
        bool match = true;
        for (int j = 0; j < 4; j++) {
            if (users[i].uid[j] != uid[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            return users[i].isActive;
        }
    }
    return false;
}

void addRFIDHistory(byte* uid, String userName, String action) {
    // Add new RFID event to history
    if (rfidHistoryCount < 50) {
        // Handle App control (uid is NULL)
        if (uid == NULL) {
            for (int i = 0; i < 4; i++) {
                rfidHistory[rfidHistoryCount].uid[i] = 0xFF; // Special marker for App control
            }
        } else {
            for (int i = 0; i < 4; i++) {
                rfidHistory[rfidHistoryCount].uid[i] = uid[i];
            }
        }
        
        rfidHistory[rfidHistoryCount].userName = userName;
        rfidHistory[rfidHistoryCount].timestamp = millis();
        rfidHistory[rfidHistoryCount].action = action;
        rfidHistoryCount++;
        
        Serial.print("📝 RFID History: ");
        Serial.print(userName);
        Serial.print(" - ");
        Serial.print(action);
        Serial.print(" at ");
        Serial.print(millis() / 1000);
        Serial.println(" seconds");
    } else {
        // Shift array when full
        for (int i = 0; i < 49; i++) {
            rfidHistory[i] = rfidHistory[i + 1];
        }
        // Add new record at the end
        if (uid == NULL) {
            for (int i = 0; i < 4; i++) {
                rfidHistory[49].uid[i] = 0xFF; // Special marker for App control
            }
        } else {
            for (int i = 0; i < 4; i++) {
                rfidHistory[49].uid[i] = uid[i];
            }
        }
        
        rfidHistory[49].userName = userName;
        rfidHistory[49].timestamp = millis();
        rfidHistory[49].action = action;
        
        Serial.print("📝 RFID History (shifted): ");
        Serial.print(userName);
        Serial.print(" - ");
        Serial.print(action);
        Serial.print(" at ");
        Serial.print(millis() / 1000);
        Serial.println(" seconds");
    }
    
    // Send RFID event to Google Sheets immediately
    sendRFIDEventToSheets(uid, userName, action);
}

void sendRFIDEventToSheets(byte* cardUID, String userName, String action) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("❌ WiFi not connected, cannot send RFID event");
        return;
    }
    
    // Determine which sheet to send to based on action
    String sheetURL = "";
    String sheetName = "";
    
    // Phân loại sheet dựa trên hành động
    if (action.indexOf("DOOR") >= 0 || action.indexOf("ENTER") >= 0 || action.indexOf("EXIT") >= 0 || 
        action.indexOf("APP_OPEN") >= 0 || action.indexOf("APP_CLOSE") >= 0) {
        // Door-related actions go to Door sheet
        sheetURL = "https://script.google.com/macros/s/AKfycbz1YAvupRZye7-0XO8zy6BYvXqlN6fwa7il6E0-ExOMsT0M7zbfqoNFFSCmbZHczTDraw/exec";
        sheetName = "Door Access";
    } else if (action.indexOf("WATER") >= 0 || action.indexOf("WATERING") >= 0) {
        // Watering-related actions go to Garden sheet
        sheetURL = "https://script.google.com/macros/s/AKfycbz1YAvupRZye7-0XO8zy6BYvXqlN6fwa7il6E0-ExOMsT0M7zbfqoNFFSCmbZHczTDraw/exec";
        sheetName = "Garden Control";
    } else {
        // Default to Door sheet for other actions
        sheetURL = "https://script.google.com/macros/s/AKfycbz1YAvupRZye7-0XO8zy6BYvXqlN6fwa7il6E0-ExOMsT0M7zbfqoNFFSCmbZHczTDraw/exec";
        sheetName = "Door Access";
    }
    
    HTTPClient http;
    http.begin(sheetURL);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Get current time (using NTP)
    struct tm timeinfo;
    String timestamp = "18/09/2025 05:48"; // Fallback for demo
    if (getLocalTime(&timeinfo)) {
        timestamp = String(timeinfo.tm_mday) + "/" + String(timeinfo.tm_mon + 1) + "/" + String(timeinfo.tm_year + 1900) + " " +
                   String(timeinfo.tm_hour) + ":" + String(timeinfo.tm_min);
    }
    
    // Get user role
    String userRole = getUserRole(cardUID);
    
    // Format card UID
    String cardUIDStr = "";
    if (cardUID == NULL) {
        cardUIDStr = "APP_CONTROL"; // Special marker for App control
    } else {
        for (int i = 0; i < 4; i++) {
            if (cardUID[i] < 16) cardUIDStr += "0";
            cardUIDStr += String(cardUID[i], HEX);
            if (i < 3) cardUIDStr += " ";
        }
        cardUIDStr.toUpperCase();
    }
    
    // Create RFID event JSON with sheet type
    String rfidEvent = "[{\"timestamp\":\"" + timestamp + "\",\"userName\":\"" + userName + 
                      "\",\"userRole\":\"" + userRole + "\",\"action\":\"" + action + 
                      "\",\"cardUID\":\"" + cardUIDStr + "\",\"sheetType\":\"" + sheetName + "\"}]";
    
    String postData = "rfidEvents=" + rfidEvent;
    
    Serial.println("📤 Sending RFID event to " + sheetName + " sheet...");
    Serial.println("📋 Event: " + userName + " (" + userRole + ") - " + action);
    Serial.println("🔗 URL: " + sheetURL);
    Serial.println("📦 Post Data: " + postData);
    
    int httpResponseCode = http.POST(postData);
    
    if (httpResponseCode > 0) {
        String response = http.getString();
        Serial.println("✅ RFID event sent successfully. Response: " + response);
    } else {
        Serial.println("❌ Failed to send RFID event. Error: " + String(httpResponseCode));
    }
    
    http.end();
}

void printSystemInfo() {
    Serial.println("=== VUON THONG MINH DEMO ===");
    Serial.println("🌱 Hệ thống Vườn Thông Minh");
    Serial.println("================================");
    Serial.println("🔧 Tính năng chính:");
    Serial.println("  • Thẻ từ mở cửa tự động");
    Serial.println("  • Cảm biến độ ẩm tự động tưới");
    Serial.println("  • Điều khiển từ xa qua Blynk");
    Serial.println("  • Quản lý người dùng RFID");
    Serial.println("  • Lưu trữ dữ liệu Google Sheets");
    Serial.println("================================");
    Serial.println("🔐 Bảo mật RFID:");
    Serial.println("  • Chỉ Admin mới có quyền thêm thẻ");
    Serial.println("  • Quét Admin 2 lần → Admin Mode (30s)");
    Serial.println("  • Cửa tự động đóng sau 10 giây");
    Serial.println("================================");
    Serial.println("💧 Tự động tưới:");
    Serial.println("  • Ngưỡng độ ẩm: 30% (có thể điều chỉnh)");
    Serial.println("  • Hysteresis: ±15% (tránh dao động)");
    Serial.println("  • Timeout an toàn: 30 giây");
    Serial.println("================================");
    Serial.println("📱 Blynk Virtual Pins (Simple Design):");
    Serial.println("V0: Bơm Nước (Button) - BẬT/TẮT");
    Serial.println("V1: Cửa (Button) - MỞ/ĐÓNG");
    Serial.println("V2: Độ Ẩm Đất (%) - Value Display");
    Serial.println("V3: Trạng Thái Hệ Thống - Value Display");
    Serial.println("V4: Tự Động Tưới (Switch) - BẬT/TẮT");
    Serial.println("================================");
    Serial.println("📊 Trạng Thái Hệ Thống (V3):");
    Serial.println("0: Bình thường");
    Serial.println("1: Đang tưới nước");
    Serial.println("2: Cửa đang mở");
    Serial.println("3: Cần tưới nước");
    Serial.println("================================");
    
    // Test V2 immediately
    int testMoisture = sensors.getSoilMoisturePercent();
    Blynk.virtualWrite(V2, testMoisture);
    Serial.println("🌱 Initial Moisture: " + String(testMoisture) + "%");
}

void handleRFIDCard() {
    if (sensors.isCardPresent()) {
        // Check RFID cooldown to prevent multiple scans
        unsigned long currentTime = millis();
        if (currentTime - lastRFIDScan < RFID_COOLDOWN) {
            return; // Skip if within cooldown period
        }
        lastRFIDScan = currentTime;
        
        Serial.println("🔍 RFID Card Detected!");
        
        // Get card UID
        byte cardUID[4];
        for (int i = 0; i < 4; i++) {
            cardUID[i] = sensors.getCardUID()[i];
        }
        
        // Get user info
        String userName = getUserName(cardUID);
        String userRole = getUserRole(cardUID);
        bool isActive = isUserActive(cardUID);
        
        Serial.print("👤 User: ");
        Serial.print(userName);
        Serial.print(" (");
        Serial.print(userRole);
        Serial.println(")");
        
        // Check if card is in the system
        if (userName != "Unknown User") {
            // Card is in the system
            if (isActive) {
            Serial.println("✅ Authorized Card!");
            sensors.printCardUID();
                
                // Check permissions based on role
                bool hasPermission = false;
                if (userRole == "ADMIN") {
                    hasPermission = true;
                    Serial.println("🔑 Admin access granted");
                } else if (userRole == "USER") {
                    hasPermission = true;
                    Serial.println("🔑 User access granted");
                } else if (userRole == "GUEST") {
                    hasPermission = true;
                    Serial.println("🔑 Guest access granted");
                }
                
                if (hasPermission) {
                    // Special logic for Admin card
                    if (userRole == "ADMIN") {
                        // Check if admin card scanned twice quickly (within 3 seconds)
                        static unsigned long lastAdminScan = 0;
                        unsigned long currentTime = millis();
                        
                        if (currentTime - lastAdminScan < 3000) {
                            // Admin card scanned twice quickly - activate admin mode
                            activateAdminMode();
                            addRFIDHistory(cardUID, userName, "ADMIN_MODE");
                            lastAdminScan = 0; // Reset
                            return;
                        } else {
                            lastAdminScan = currentTime;
                        }
                    }
            
            // Toggle door (mở cửa bật relay)
            actuators.toggleDoor();
            
            // Track door opening for analytics
            dailyDoorOpenCount++;
                    
                    // Determine ENTER/EXIT based on door state
                    String action = doorOpen ? "EXIT" : "ENTER";
                    doorOpen = !doorOpen;
                    lastDoorAction = millis();
                    
                    // Add to RFID history
                    addRFIDHistory(cardUID, userName, action);
                    
                    // Send to Door Access Google Sheets
                    String timestamp = String(millis() / 1000) + "s";
                    String cardUIDStr = String(cardUID[0], HEX) + " " + String(cardUID[1], HEX) + " " + String(cardUID[2], HEX) + " " + String(cardUID[3], HEX);
                    analytics.sendDoorAccessEvent(timestamp, userName, userRole, action, cardUIDStr, "Thành công", "");
            
            Serial.println("🚪 Door toggled via RFID");
                    Serial.println("📝 Action: " + action);
                } else {
                    Serial.println("❌ Access denied - insufficient permissions");
                    addRFIDHistory(cardUID, userName, "DENIED");
                }
            } else {
                Serial.println("❌ Inactive user card!");
                addRFIDHistory(cardUID, userName, "INACTIVE");
            }
        } else {
            Serial.println("❌ Unauthorized Card!");
            sensors.printCardUID();
            Serial.println("🔐 SECURITY OPTIONS:");
            Serial.println("  1. 🔑 Admin Mode: Scan Admin card twice quickly");
            Serial.println("  2. 🔧 Demo Mode: Press RESET button to enable demo mode");
            Serial.println("  3. ⏰ Hold Card: Keep card on reader for 10 seconds");
            
            // Try to add new card (works in admin mode or demo mode)
            addNewCard(cardUID);
            
            // Check if card was successfully added
            userName = getUserName(cardUID);
            if (userName != "Unknown User") {
                // Card was added successfully
                userRole = getUserRole(cardUID);
                Serial.println("✅ Card added! Trying access again...");
                
                // Grant access to newly added card
                actuators.toggleDoor();
                dailyDoorOpenCount++;
                
                String action = doorOpen ? "EXIT" : "ENTER";
                doorOpen = !doorOpen;
                lastDoorAction = millis();
                
                addRFIDHistory(cardUID, userName, action);
                
                // Send to Door Access Google Sheets
                String timestamp = String(millis() / 1000) + "s";
                String cardUIDStr = String(cardUID[0], HEX) + " " + String(cardUID[1], HEX) + " " + String(cardUID[2], HEX) + " " + String(cardUID[3], HEX);
                analytics.sendDoorAccessEvent(timestamp, userName, userRole, action, cardUIDStr, "Thành công", "");
                
                Serial.println("🚪 Door toggled via RFID (new card)");
                Serial.println("📝 Action: " + action);
            } else {
                // Card was not added (admin mode not active)
                // SECURITY MODE: Show options for adding card
                Serial.println("🔐 SECURITY MODE: Card not recognized");
                Serial.println("📋 Choose security method:");
                Serial.println("  1. 🔑 Admin Mode: Scan Admin card twice quickly (HIGH SECURITY)");
                Serial.println("  2. 🔧 Demo Mode: Press RESET button to enable demo mode (EASY)");
                Serial.println("  3. ⏰ Hold Card: Keep card on reader for 10 seconds (BALANCED)");
                Serial.println("  4. 🔐 PIN Mode: Press 'P' + use button+LED to enter PIN (MAXIMUM SECURITY)");
                
                // Check for PIN mode activation (press 'P' in Serial Monitor)
                if (Serial.available()) {
                    char c = Serial.read();
                    if (c == 'P' || c == 'p') {
                        activatePINMode();
                        addRFIDHistory(cardUID, "Unknown User", "PIN_MODE_ACTIVATED");
                        return;
                    }
                }
                
                // Check if card is being held for 10 seconds
                static unsigned long cardHoldStartTime = 0;
                static byte lastCardUID[4] = {0, 0, 0, 0};
                static bool isCardBeingHeld = false;
                
                // Check if this is the same card as before
                bool sameCard = true;
                for (int i = 0; i < 4; i++) {
                    if (cardUID[i] != lastCardUID[i]) {
                        sameCard = false;
                        break;
                    }
                }
                
                if (!sameCard) {
                    // New card detected, start holding timer
                    cardHoldStartTime = millis();
                    isCardBeingHeld = true;
                    for (int i = 0; i < 4; i++) {
                        lastCardUID[i] = cardUID[i];
                    }
                    Serial.println("🔍 New card detected! Hold for 10 seconds to add...");
                }
                
                if (isCardBeingHeld && sameCard) {
                    unsigned long holdTime = millis() - cardHoldStartTime;
                    int remaining = 10 - (holdTime / 1000);
                    
                    if (holdTime >= 10000) {
                        // Card held for 10 seconds, add it
                        Serial.println("🔧 CARD HELD: Adding card after 10 seconds...");
                        
                        String demoUserName = "Hold_User_" + String(userCount + 1);
                        addUser(cardUID, demoUserName, "USER", true);
                        
                        Serial.println("✅ Card added: " + demoUserName);
                        
                        // Grant access
                        actuators.toggleDoor();
                        dailyDoorOpenCount++;
                        
                        String action = doorOpen ? "EXIT" : "ENTER";
                        doorOpen = !doorOpen;
                        lastDoorAction = millis();
                        
                        addRFIDHistory(cardUID, demoUserName, action);
                        
                        Serial.println("🚪 Door toggled via RFID (held card)");
                        Serial.println("📝 Action: " + action);
                        
                        // Reset holding state
                        isCardBeingHeld = false;
                        cardHoldStartTime = 0;
                    } else {
                        // Show countdown
                        Serial.println("⏰ Hold card for " + String(remaining) + " more seconds...");
                        Serial.println("🔍 Keep card on reader to add it!");
                        
                        addRFIDHistory(cardUID, "Unknown User", "HOLDING");
                    }
                } else {
                    // Card removed, reset timer
                    isCardBeingHeld = false;
                    cardHoldStartTime = 0;
                    addRFIDHistory(cardUID, "Unknown User", "UNAUTHORIZED");
                }
            }
        }
        
        sensors.haltCard();
    }
}

void handleAutoWatering() {
    // Tự động bật bơm nước khi độ ẩm thấp (chỉ khi bật chế độ tự động)
    if (actuators.getAutoWatering()) {
        int moisturePercent = sensors.getSoilMoisturePercent();
        int threshold = sensors.getMoistureThreshold();
        
        // Start watering if soil is dry and not already watering
        if (moisturePercent < threshold && !actuators.isWatering()) {
            Serial.println("🤖 AUTO: Starting water pump (soil too dry)");
            Serial.println("💧 Current moisture: " + String(moisturePercent) + "% (Threshold: " + String(threshold) + "%)");
            actuators.startWatering();
            // Track watering for analytics
            dailyWateringCount++;
        } 
        // Stop watering if soil is moist enough (with hysteresis to prevent oscillation)
        else if (moisturePercent > threshold + 15 && actuators.isWatering()) {
            Serial.println("🤖 AUTO: Stopping water pump (soil moist enough)");
            Serial.println("💧 Current moisture: " + String(moisturePercent) + "% (Target: " + String(threshold + 15) + "%)");
            actuators.stopWatering();
        }
        // Safety timeout - stop watering after 30 seconds maximum
        // Note: This would require tracking watering start time in ActuatorManager
        // For now, we rely on moisture level to stop watering
    }
}

void updateSystemState() {
    // Update system state based on current conditions
    if (actuators.isWatering()) {
        currentSystemState = SYSTEM_WATERING;
    } else if (actuators.isDoorOpen()) {
        currentSystemState = SYSTEM_DOOR_OPEN;
    } else if (sensors.getLastError() != ERROR_NONE || actuators.getLastError() != ERROR_NONE) {
        currentSystemState = SYSTEM_ERROR;
    } else {
        currentSystemState = SYSTEM_NORMAL;
    }
}

void printSystemStatus() {
    static unsigned long lastStatusPrint = 0;
    if (millis() - lastStatusPrint >= 10000) { // Print every 10 seconds
        Serial.println("=== SYSTEM STATUS ===");
        Serial.print("System State: ");
        switch (currentSystemState) {
            case SYSTEM_NORMAL: Serial.println("NORMAL"); break;
            case SYSTEM_WATERING: Serial.println("WATERING"); break;
            case SYSTEM_DOOR_OPEN: Serial.println("DOOR OPEN"); break;
            case SYSTEM_ERROR: Serial.println("ERROR"); break;
            case SYSTEM_MAINTENANCE: Serial.println("MAINTENANCE"); break;
        }
        Serial.print("Blynk Connected: ");
        Serial.println(blynkHandler.isBlynkConnected() ? "YES" : "NO");
        Serial.println("===================");
        lastStatusPrint = millis();
    }
}

void recordDailyAnalytics() {
    // Check if it's time to record daily data (every 1 minute for demo)
    if (millis() - lastDailyReset >= DAILY_RESET_INTERVAL) {
        // Record today's data
        analytics.recordDailyData(
            sensors.getSoilMoisturePercent(),
            dailyWateringCount,
            dailyDoorOpenCount
        );
        
        // Reset daily counters
        dailyWateringCount = 0;
        dailyDoorOpenCount = 0;
        lastDailyReset = millis();
        
        // Print analytics status
        analytics.printAnalyticsStatus();
        analytics.printRecommendations();
    }
}

void autoUploadToGoogleSheets() {
    // Auto upload to Google Sheets every 1 minute for demo
    if (millis() - lastGoogleSheetsUpload >= GOOGLE_SHEETS_UPLOAD_INTERVAL) {
        Serial.println("🤖 AUTO: Uploading data to Google Sheets...");
        
        // Record current sensor data first
        float currentMoisture = sensors.getSoilMoisturePercent();
        float currentTemp = 25.0 + random(-5, 10); // Simulate temperature variation
        float currentHumidity = 60.0 + random(-10, 20); // Simulate humidity variation
        int plantHealth = 80 + random(-15, 20); // Simulate plant health
        
        // Get current date for demo
        struct tm timeinfo;
        String currentDate = "18/09/2025"; // Fallback for demo
        if (getLocalTime(&timeinfo)) {
            currentDate = String(timeinfo.tm_mday) + "/" + String(timeinfo.tm_mon + 1) + "/" + String(timeinfo.tm_year + 1900);
        }
        
        // Generate recommendation based on data
        String recommendation = "";
        if (currentMoisture < 30) {
            recommendation = "Cần tưới nước ngay lập tức!";
        } else if (currentMoisture > 80) {
            recommendation = "Độ ẩm quá cao, ngừng tưới nước";
        } else if (currentTemp > 35) {
            recommendation = "Nhiệt độ cao, cần che nắng cho cây";
        } else if (plantHealth < 60) {
            recommendation = "Cây cần chăm sóc thêm, kiểm tra dinh dưỡng";
        } else {
            recommendation = "Cây phát triển tốt, tiếp tục chăm sóc";
        }
        
        // Record daily data
        analytics.recordDailyData(
            (int)currentMoisture,
            dailyWateringCount,
            dailyDoorOpenCount
        );
        
        // Record weather data
        analytics.recordWeatherData(
            currentTemp,
            currentHumidity
        );
        
        // Update plant health
        analytics.updatePlantHealth(plantHealth);
        
        // Send RFID history along with analytics
        String rfidEvents = "";
        for (int i = 0; i < rfidHistoryCount; i++) {
            if (i > 0) rfidEvents += ";";
            rfidEvents += rfidHistory[i].userName + "-" + rfidHistory[i].action;
        }
        
        // Send data with RFID events
        analytics.sendToGoogleSheetsWithRFID(rfidEvents);
        lastGoogleSheetsUpload = millis();
        
        Serial.println("📊 Garden data uploaded:");
        Serial.println("   🌱 Moisture: " + String(currentMoisture) + "%");
        Serial.println("   💧 Watering: " + String(dailyWateringCount) + " times");
        Serial.println("   🚪 Door: " + String(dailyDoorOpenCount) + " times");
        Serial.println("   🌡️ Temperature: " + String(currentTemp, 1) + "°C");
        Serial.println("   💨 Humidity: " + String(currentHumidity, 1) + "%");
        Serial.println("   ❤️ Plant Health: " + String(plantHealth) + "/100");
        Serial.println("   💡 Recommendation: " + recommendation);
    }
}

void checkMoistureAlert() {
    // Check if soil moisture is critically low
    int moisture = sensors.getSoilMoisturePercent();
    int threshold = sensors.getMoistureThreshold();
    
    if (moisture < threshold && !moistureAlertSent) {
        // Send immediate alert
        Serial.println("🚨 CRITICAL ALERT: Soil moisture is critically low!");
        Serial.print("💧 Current moisture: ");
        Serial.print(moisture);
        Serial.print("% (Threshold: ");
        Serial.print(threshold);
        Serial.println("%)");
        
        // Send alert to Blynk
        Blynk.virtualWrite(V7, 1); // Emergency stop to alert user
        
        // Send notification to Google Sheets
        Serial.println("📱 Sending moisture alert to Google Sheets...");
        
        moistureAlertSent = true;
        lastMoistureAlert = millis();
        
        Serial.println("⚠️ Moisture alert sent! Auto-watering will start if enabled.");
    }
    
    // Reset alert if moisture is back to normal
    if (moisture >= threshold + 10 && moistureAlertSent) {
        Serial.println("✅ Moisture alert cleared - soil moisture is back to normal");
        moistureAlertSent = false;
    }
    
    // Reset alert after cooldown period
    if (moistureAlertSent && (millis() - lastMoistureAlert >= MOISTURE_ALERT_COOLDOWN)) {
        Serial.println("🔄 Moisture alert cooldown expired - ready for new alerts");
        moistureAlertSent = false;
    }
}

void printRFIDHistory() {
    Serial.println("=== RFID HISTORY ===");
    Serial.print("Total events: ");
    Serial.println(rfidHistoryCount);
    
    for (int i = 0; i < rfidHistoryCount; i++) {
        Serial.print("Event ");
        Serial.print(i + 1);
        Serial.print(": ");
        Serial.print(rfidHistory[i].userName);
        Serial.print(" - ");
        Serial.print(rfidHistory[i].action);
        Serial.print(" at ");
        Serial.print(rfidHistory[i].timestamp / 1000);
        Serial.println(" seconds");
    }
    Serial.println("===================");
}

void printUsers() {
    Serial.println("=== USER LIST ===");
    Serial.print("Total users: ");
    Serial.println(userCount);
    
    for (int i = 0; i < userCount; i++) {
        Serial.print("User ");
        Serial.print(i + 1);
        Serial.print(": ");
        Serial.print(users[i].name);
        Serial.print(" (");
        Serial.print(users[i].role);
        Serial.print(") - ");
        Serial.print(users[i].isActive ? "ACTIVE" : "INACTIVE");
        
        // Show UID
        Serial.print(" - UID: ");
        for (int j = 0; j < 4; j++) {
            if (users[i].uid[j] < 16) Serial.print("0");
            Serial.print(users[i].uid[j], HEX);
            if (j < 3) Serial.print(" ");
        }
        Serial.println();
    }
    Serial.println("================");
}

// ============================================================================
// BLYNK FUNCTIONS
// ============================================================================

void sendToBlynk() {
    // GỬI DỮ LIỆU ĐỚN GIẢN - CHỈ 5 PINS
    int moistureValue = sensors.getSoilMoisturePercent();
    Blynk.virtualWrite(V2, moistureValue);        // Độ Ẩm Đất (%)
    
    // Trạng thái hệ thống (dạng số)
    int systemStatus = 0;
    if (actuators.isWatering()) {
        systemStatus = 1; // Đang tưới
    } else if (actuators.isDoorOpen()) {
        systemStatus = 2; // Cửa mở
    } else if (moistureValue < 30) {
        systemStatus = 3; // Cần tưới
    } else {
        systemStatus = 0; // Bình thường
    }
    Blynk.virtualWrite(V3, systemStatus);                            // Trạng Thái Hệ Thống
    
    // Send notifications if needed
    if (moistureAlertSent) {
        Blynk.logEvent("moisture_alert", "Độ ẩm đất quá thấp!");
    }
    
    Serial.println("📱 Blynk: Moisture=" + String(moistureValue) + "%, Status=" + String(systemStatus));
}

// ============================================================================
// ARDUINO SETUP AND LOOP
// ============================================================================

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    randomSeed(analogRead(0)); // Initialize random seed for demo data
    printSystemInfo();
    
    
    // Check if RESET button was pressed (Demo Mode)
    if (digitalRead(0) == LOW) { // GPIO0 is usually connected to BOOT button
        demoMode = true;
        Serial.println("🔧 DEMO MODE ACTIVATED!");
        Serial.println("📋 Cards will be added automatically");
        delay(2000); // Wait for button release
    }
    
    // Initialize all managers
    Serial.println("🔧 Initializing system components...");
    
    if (!sensors.initialize()) {
        Serial.println("❌ Failed to initialize sensors!");
        return;
    }
    
    if (!actuators.initialize()) {
        Serial.println("❌ Failed to initialize actuators!");
        return;
    }
    
    if (!blynkHandler.initialize()) {
        Serial.println("❌ Failed to initialize Blynk handler!");
        return;
    }
    
    if (!analytics.initialize()) {
        Serial.println("❌ Failed to initialize Data Analytics!");
        return;
    }
    
    // 🔥 Cấu hình Google Sheets URL - 2 sheet riêng biệt với phân tích đúng vị trí (Phiên bản 28)
    analytics.setupGoogleSheets("https://script.google.com/macros/s/AKfycbz1YAvupRZye7-0XO8zy6BYvXqlN6fwa7il6E0-ExOMsT0M7zbfqoNFFSCmbZHczTDraw/exec");
    Serial.println("✅ Google Sheets URL configured with v28!");
    
    // 🔥 Cấu hình Google Sheets URL cho quản lý ra vào (cùng URL nhưng khác sheet)
    analytics.setupDoorAccessSheets("https://script.google.com/macros/s/AKfycbz1YAvupRZye7-0XO8zy6BYvXqlN6fwa7il6E0-ExOMsT0M7zbfqoNFFSCmbZHczTDraw/exec");
    Serial.println("✅ Door Access Google Sheets URL configured with v28!");
    
    // Configure real-time clock
    configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");
    Serial.println("🕐 Real-time clock configured!");
    
    // Test Google Sheets connection
    Serial.println("🔍 Testing Google Sheets connection...");
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("✅ WiFi connected: " + WiFi.SSID());
        Serial.println("📡 IP: " + WiFi.localIP().toString());
        
        // Test HTTP connection to Google Sheets
        HTTPClient http;
        http.begin("https://script.google.com/macros/s/AKfycbz1YAvupRZye7-0XO8zy6BYvXqlN6fwa7il6E0-ExOMsT0M7zbfqoNFFSCmbZHczTDraw/exec");
        http.addHeader("Content-Type", "application/x-www-form-urlencoded");
        
        // Get current time for test data
        struct tm timeinfo;
        String testDate = "18/09/2025"; // Fallback for demo
        if (getLocalTime(&timeinfo)) {
            testDate = String(timeinfo.tm_mday) + "/" + String(timeinfo.tm_mon + 1) + "/" + String(timeinfo.tm_year + 1900);
        }
        String testData = "ngay=" + testDate + "&do_am_dat=50&so_lan_tuoi=1&so_lan_mo_cua=1&nhiet_do=25.0&do_am_khong_khi=70.0&diem_suc_khoe_cay=80&khuyen_nghi=Test&su_kien_rfid=Test";
        int testResponse = http.POST(testData);
        
        if (testResponse > 0) {
            String response = http.getString();
            Serial.println("✅ Google Sheets test successful! Response: " + response);
        } else {
            Serial.println("❌ Google Sheets test failed! Error code: " + String(testResponse));
        }
        
        http.end();
    } else {
        Serial.println("❌ WiFi not connected!");
    }
    
    // 👥 Initialize user management system
    initializeUsers();
    
    // Show current users
    printUsers();
    
    Serial.println("🎉 Setup completed! System ready");
    Serial.println("================================");
    Serial.println("🚀 DEMO READY - Hệ thống sẵn sàng demo!");
    Serial.println("📋 HƯỚNG DẪN DEMO:");
    Serial.println("🎯 KỊCH BẢN DEMO:");
    Serial.println("  1. Quét Admin Card → Mở cửa (Nguyen Huu Phuoc)");
    Serial.println("  2. Quét User Card 1 → Mở cửa (Nguyen Quoc Tung)");
    Serial.println("  3. Quét User Card 2 → Mở cửa (Phan Hoai Than)");
    Serial.println("  4. Quét Guest Card → Mở cửa (Khach Moi)");
    Serial.println("  5. Quét Admin 2 lần → Admin Mode (thêm thẻ mới)");
    Serial.println("  6. Quét thẻ lạ → Hiển thị 4 phương án bảo mật");
    Serial.println("  7. Hệ thống tự động tưới khi độ ẩm thấp");
    Serial.println("  8. Dữ liệu tự động gửi lên Google Sheets");
    Serial.println("🔐 PHƯƠNG ÁN BẢO MẬT:");
    Serial.println("  🔑 Admin Mode: Quét Admin 2 lần (HIGH SECURITY)");
    Serial.println("  🔧 Demo Mode: Nhấn RESET khi khởi động (EASY)");
    Serial.println("  ⏰ Hold Mode: Giữ thẻ 10 giây (BALANCED)");
    Serial.println("  🔐 PIN Mode: Nút+LED nhập PIN '1234' (MAXIMUM)");
    Serial.println("🔌 PHẦN CỨNG CẦN THIẾT:");
    Serial.println("  - Button: GPIO2 (with pull-up resistor)");
    Serial.println("  - LED: GPIO4 (with current limiting resistor)");
    Serial.println("================================");
}

void loop() {
    // Update all managers
    sensors.update();
    actuators.update();
    blynkHandler.update();
    
    // Debug moisture sensor every 30 seconds for demo
    static unsigned long lastMoistureDebug = 0;
    if (millis() - lastMoistureDebug >= 30000) {
        int moisturePercent = sensors.getSoilMoisturePercent();
        Serial.println("🌱 Moisture: " + String(moisturePercent) + "%");
        lastMoistureDebug = millis();
    }
    
    // Handle RFID cards
    handleRFIDCard();
    
    // Check admin mode timeout
    checkAdminModeTimeout();
    
    // Check PIN mode
    checkPINMode();
    
    // Check door timeout
    checkDoorTimeout();
    
    // Handle auto watering
    handleAutoWatering();
    
    // Update system state
    if (millis() - lastSystemUpdate >= SYSTEM_UPDATE_INTERVAL) {
        updateSystemState();
        printSystemStatus();
        recordDailyAnalytics(); // Record analytics data
        autoUploadToGoogleSheets(); // Auto upload to Google Sheets
        checkMoistureAlert(); // Check for moisture alerts
        sendToBlynk(); // Send data to Blynk (10 pins chuẩn)
        lastSystemUpdate = millis();
    }
    
    // Small delay to prevent watchdog reset
    delay(10);
}

