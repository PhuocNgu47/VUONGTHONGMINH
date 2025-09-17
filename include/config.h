#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// VUON THONG MINH - CONFIGURATION FILE
// ============================================================================

// WiFi Configuration
#define WIFI_SSID "PhuocNguyen1670"
#define WIFI_PASSWORD "02042004"

// Blynk Configuration
#define BLYNK_TEMPLATE_ID "TMPL6k3JSFsyq"
#define BLYNK_TEMPLATE_NAME "vuonThongMinh"
#define BLYNK_AUTH_TOKEN "daiZkDMIR3eXgmmrh_HXol8efreF2bPH"

// Pin Definitions
#define SS_PIN 5
#define RST_PIN 0
#define SOIL_MOISTURE_PIN 36
#define WATER_PUMP_PIN 2
#define DOOR_PIN 4
#define LED_STATUS_PIN 15
// DHT11 removed - sensor was broken
// #define DHT_PIN 21
// #define DHT_TYPE DHT11

// Sensor Configuration
#define DRY_VALUE 4095      // ESP32 ADC max (dry soil)
#define WET_VALUE 1200      // Calibrated wet value
#define MOISTURE_THRESHOLD_DEFAULT 30  // Auto water when below 30%

// Timing Configuration
#define SENSOR_READ_INTERVAL 2000      // 2 seconds
#define WATERING_DURATION 5000         // 5 seconds watering duration
#define DOOR_OPEN_DURATION 3000        // 3 seconds door open duration

// System Configuration
#define SERIAL_BAUD_RATE 115200
#define UPLOAD_SPEED 460800
#define MONITOR_SPEED 115200

// Authorized RFID Cards (Add more cards here)
#define MAX_AUTHORIZED_CARDS 5
#define CARD_UID_SIZE 4

// Blynk Virtual Pins - THIẾT KẾ ĐỚN GIẢN (5 pins)
// TAB 1: ĐIỀU KHIỂN (2 pins)
#define V0_WATER_PUMP_CONTROL 0        // Bơm Nước (Button) - BẬT/TẮT
#define V1_DOOR_CONTROL 1              // Cửa (Button) - MỞ/ĐÓNG

// TAB 2: HIỂN THỊ (2 pins)
#define V2_SOIL_MOISTURE 2             // Độ Ẩm Đất (%) - Value Display
#define V3_SYSTEM_STATUS 3             // Trạng Thái Hệ Thống - Value Display

// TAB 3: CÀI ĐẶT (1 pin)
#define V4_AUTO_WATERING 4             // Tự Động Tưới (Switch) - BẬT/TẮT

// System States
enum SystemState {
    SYSTEM_NORMAL,
    SYSTEM_WATERING,
    SYSTEM_DOOR_OPEN,
    SYSTEM_ERROR,
    SYSTEM_MAINTENANCE
};

// Error Codes
enum ErrorCode {
    ERROR_NONE = 0,
    ERROR_WIFI_CONNECTION = 1,
    ERROR_BLYNK_CONNECTION = 2,
    ERROR_SENSOR_READ = 3,
    ERROR_RFID_COMMUNICATION = 4,
    ERROR_RELAY_FAILURE = 5
};

#endif // CONFIG_H
