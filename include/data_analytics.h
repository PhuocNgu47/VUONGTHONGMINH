#ifndef DATA_ANALYTICS_H
#define DATA_ANALYTICS_H

#include <Arduino.h>
#include <EEPROM.h>
#include <HTTPClient.h>
#include "config.h"

// ============================================================================
// DATA ANALYTICS CLASS - Stores historical data and provides plant care insights
// ============================================================================

// Data structure for daily records
struct DailyRecord {
    uint32_t date;           // Unix timestamp (days since epoch)
    int soilMoisture;        // Average soil moisture %
    int wateringCount;       // Number of watering sessions
    int doorOpenCount;       // Number of door openings
    float avgTemperature;    // Average temperature (if DHT11 available)
    float avgHumidity;       // Average humidity (if DHT11 available)
    uint8_t plantHealth;     // Plant health score (0-100)
    uint8_t recommendations; // Bit flags for recommendations
};

// Plant care recommendations
enum PlantRecommendation {
    RECOMMEND_WATER_MORE = 0x01,      // Water more frequently
    RECOMMEND_WATER_LESS = 0x02,      // Water less frequently
    RECOMMEND_CHECK_DRAINAGE = 0x04,  // Check drainage
    RECOMMEND_FERTILIZE = 0x08,       // Add fertilizer
    RECOMMEND_PRUNE = 0x10,           // Prune plants
    RECOMMEND_REPOT = 0x20,           // Repot plants
    RECOMMEND_SUNLIGHT = 0x40,        // Adjust sunlight
    RECOMMEND_TEMPERATURE = 0x80      // Adjust temperature
};

// Plant types and their optimal conditions
enum PlantType {
    PLANT_SUCCULENT,      // Cactus, Aloe
    PLANT_HERBS,          // Basil, Mint, Parsley
    PLANT_VEGETABLES,     // Tomatoes, Lettuce
    PLANT_FLOWERS,        // Roses, Marigolds
    PLANT_TREES,          // Fruit trees
    PLANT_UNKNOWN         // Default
};

class DataAnalytics {
private:
    static const int MAX_RECORDS = 365;  // Store 1 year of data
    static const int EEPROM_START = 0;
    
    DailyRecord records[MAX_RECORDS];
    int recordCount;
    int currentIndex;
    PlantType plantType;
    String googleSheetsUrl;
    String doorAccessUrl;
    
    // EEPROM management
    void saveToEEPROM();
    void loadFromEEPROM();
    void clearEEPROM();
    
    // Data analysis functions
    float calculateMoistureTrend(int days);
    float calculateWateringFrequency(int days);
    int calculatePlantHealthScore();
    uint8_t generateRecommendations();
    
    // Plant care algorithms
    bool isOverwatering();
    bool isUnderwatering();
    bool needsFertilizer();
    bool needsPruning();
    bool needsRepotting();
    
public:
    DataAnalytics();
    ~DataAnalytics();
    
    // Initialization
    bool initialize();
    void setPlantType(PlantType type);
    PlantType getPlantType();
    
    // Data recording
    void recordDailyData(int soilMoisture, int wateringCount, int doorOpenCount);
    void recordWeatherData(float temperature, float humidity);
    void updatePlantHealth(int healthScore);
    
    // Data retrieval
    DailyRecord getRecord(int index);
    DailyRecord getLatestRecord();
    int getRecordCount();
    
    // Analytics
    float getMoistureTrend(int days = 7);
    float getWateringFrequency(int days = 7);
    int getPlantHealthScore();
    uint8_t getRecommendations();
    
    // Plant care insights
    String getPlantCareAdvice();
    String getOptimalConditions();
    String getGrowthPrediction();
    
    // Data management
    void exportData(String& csvData);
    void importData(const String& csvData);
    void clearAllData();
    void exportToExcel(String& excelData);
    void printDataTable();
    void sendToGoogleSheets();
    void sendToGoogleSheetsWithRFID(const String& rfidEvents);
    void setupGoogleSheets(const String& scriptUrl);
    void setupDoorAccessSheets(const String& scriptUrl);
    void sendDoorAccessEvent(const String& timestamp, const String& userName, const String& userRole, const String& action, const String& cardUID, const String& status, const String& note);
    
    // Statistics and analytics
    float getAverageMoisture();
    int getTotalWateringCount();
    int getTotalDoorOpenCount();
    float getAverageTemperature();
    float getAverageHumidity();
    int getAveragePlantHealth();
    String getWeeklySummary();
    String getMonthlySummary();
    
    // System status
    void printAnalyticsStatus();
    void printRecommendations();
};

// ============================================================================
// DATA ANALYTICS IMPLEMENTATION
// ============================================================================

DataAnalytics::DataAnalytics() 
    : recordCount(0), currentIndex(0), plantType(PLANT_UNKNOWN), googleSheetsUrl("") {
    
    // Initialize EEPROM
    EEPROM.begin(512);
    
    // Clear all records
    memset(records, 0, sizeof(records));
}

DataAnalytics::~DataAnalytics() {
    EEPROM.end();
}

bool DataAnalytics::initialize() {
    Serial.println("📊 Initializing Data Analytics...");
    
    // Load existing data from EEPROM
    loadFromEEPROM();
    
    Serial.print("📈 Loaded ");
    Serial.print(recordCount);
    Serial.println(" historical records");
    
    // Set default plant type if none set
    if (plantType == PLANT_UNKNOWN) {
        plantType = PLANT_HERBS;  // Default to herbs
        Serial.println("🌱 Default plant type set to: Herbs");
    }
    
    
    Serial.println("✅ Data Analytics initialized successfully");
    return true;
}

void DataAnalytics::setPlantType(PlantType type) {
    plantType = type;
    Serial.print("🌱 Plant type set to: ");
    switch (type) {
        case PLANT_SUCCULENT: Serial.println("Succulent"); break;
        case PLANT_HERBS: Serial.println("Herbs"); break;
        case PLANT_VEGETABLES: Serial.println("Vegetables"); break;
        case PLANT_FLOWERS: Serial.println("Flowers"); break;
        case PLANT_TREES: Serial.println("Trees"); break;
        default: Serial.println("Unknown"); break;
    }
}

PlantType DataAnalytics::getPlantType() {
    return plantType;
}

void DataAnalytics::recordDailyData(int soilMoisture, int wateringCount, int doorOpenCount) {
    // Get current date (use real time for demo)
    uint32_t currentDate = 18; // Fixed date for demo (18/09/2025)
    
    // Check if we already have a record for today
    bool foundToday = false;
    for (int i = 0; i < recordCount; i++) {
        if (records[i].date == currentDate) {
            // Update existing record
            records[i].soilMoisture = soilMoisture;
            records[i].wateringCount = wateringCount;
            records[i].doorOpenCount = doorOpenCount;
            foundToday = true;
            break;
        }
    }
    
    if (!foundToday) {
        // Create new record
        if (recordCount < MAX_RECORDS) {
            records[recordCount].date = currentDate;
            records[recordCount].soilMoisture = soilMoisture;
            records[recordCount].wateringCount = wateringCount;
            records[recordCount].doorOpenCount = doorOpenCount;
            records[recordCount].avgTemperature = 0.0;
            records[recordCount].avgHumidity = 0.0;
            records[recordCount].plantHealth = 0;
            records[recordCount].recommendations = 0;
            recordCount++;
        } else {
            // Overwrite oldest record
            records[currentIndex].date = currentDate;
            records[currentIndex].soilMoisture = soilMoisture;
            records[currentIndex].wateringCount = wateringCount;
            records[currentIndex].doorOpenCount = doorOpenCount;
            records[currentIndex].avgTemperature = 0.0;
            records[currentIndex].avgHumidity = 0.0;
            records[currentIndex].plantHealth = 0;
            records[currentIndex].recommendations = 0;
            currentIndex = (currentIndex + 1) % MAX_RECORDS;
        }
    }
    
    // Generate recommendations
    uint8_t recs = generateRecommendations();
    if (foundToday) {
        for (int i = 0; i < recordCount; i++) {
            if (records[i].date == currentDate) {
                records[i].recommendations = recs;
                break;
            }
        }
    } else {
        if (recordCount < MAX_RECORDS) {
            records[recordCount - 1].recommendations = recs;
        } else {
            records[currentIndex].recommendations = recs;
        }
    }
    
    // Save to EEPROM
    saveToEEPROM();
    
    Serial.print("📊 Recorded daily data: Moisture=");
    Serial.print(soilMoisture);
    Serial.print("%, Watering=");
    Serial.print(wateringCount);
    Serial.print(", Door=");
    Serial.print(doorOpenCount);
    Serial.println(" times");
}

void DataAnalytics::recordWeatherData(float temperature, float humidity) {
    uint32_t currentDate = 18; // Fixed date for demo (18/09/2025)
    
    // Find today's record and update weather data
    for (int i = 0; i < recordCount; i++) {
        if (records[i].date == currentDate) {
            records[i].avgTemperature = temperature;
            records[i].avgHumidity = humidity;
            break;
        }
    }
    
    saveToEEPROM();
}

void DataAnalytics::updatePlantHealth(int healthScore) {
    uint32_t currentDate = 18; // Fixed date for demo (18/09/2025)
    
    // Find today's record and update health score
    for (int i = 0; i < recordCount; i++) {
        if (records[i].date == currentDate) {
            records[i].plantHealth = constrain(healthScore, 0, 100);
            break;
        }
    }
    
    saveToEEPROM();
}

float DataAnalytics::getMoistureTrend(int days) {
    if (recordCount < 2) return 0.0;
    
    int startIndex = max(0, recordCount - days);
    float sum = 0.0;
    int count = 0;
    
    for (int i = startIndex; i < recordCount; i++) {
        sum += records[i].soilMoisture;
        count++;
    }
    
    if (count == 0) return 0.0;
    
    float avg = sum / count;
    
    // Calculate trend (positive = increasing moisture, negative = decreasing)
    if (count >= 2) {
        float recent = records[recordCount - 1].soilMoisture;
        float older = records[startIndex].soilMoisture;
        return recent - older;
    }
    
    return 0.0;
}

float DataAnalytics::getWateringFrequency(int days) {
    if (recordCount < 2) return 0.0;
    
    int startIndex = max(0, recordCount - days);
    int totalWatering = 0;
    int count = 0;
    
    for (int i = startIndex; i < recordCount; i++) {
        totalWatering += records[i].wateringCount;
        count++;
    }
    
    if (count == 0) return 0.0;
    
    return (float)totalWatering / count;
}

int DataAnalytics::getPlantHealthScore() {
    if (recordCount == 0) return 50; // Default neutral score
    
    int sum = 0;
    int count = 0;
    
    for (int i = 0; i < recordCount; i++) {
        if (records[i].plantHealth > 0) {
            sum += records[i].plantHealth;
            count++;
        }
    }
    
    if (count == 0) return 50;
    
    return sum / count;
}

uint8_t DataAnalytics::generateRecommendations() {
    uint8_t recommendations = 0;
    
    // Analyze recent data
    float moistureTrend = getMoistureTrend(7);
    float wateringFreq = getWateringFrequency(7);
    int healthScore = getPlantHealthScore();
    
    // Moisture-based recommendations
    if (moistureTrend < -10) {
        recommendations |= RECOMMEND_WATER_MORE;
    } else if (moistureTrend > 10) {
        recommendations |= RECOMMEND_WATER_LESS;
    }
    
    // Watering frequency recommendations
    if (wateringFreq > 3.0) {
        recommendations |= RECOMMEND_WATER_LESS;
    } else if (wateringFreq < 0.5) {
        recommendations |= RECOMMEND_WATER_MORE;
    }
    
    // Health-based recommendations
    if (healthScore < 30) {
        recommendations |= RECOMMEND_FERTILIZE;
        recommendations |= RECOMMEND_CHECK_DRAINAGE;
    }
    
    // Plant type specific recommendations
    switch (plantType) {
        case PLANT_SUCCULENT:
            if (wateringFreq > 1.0) {
                recommendations |= RECOMMEND_WATER_LESS;
            }
            break;
        case PLANT_HERBS:
            if (moistureTrend < -5) {
                recommendations |= RECOMMEND_WATER_MORE;
            }
            break;
        case PLANT_VEGETABLES:
            if (healthScore < 50) {
                recommendations |= RECOMMEND_FERTILIZE;
            }
            break;
        case PLANT_FLOWERS:
            if (healthScore < 40) {
                recommendations |= RECOMMEND_PRUNE;
            }
            break;
        case PLANT_TREES:
            if (healthScore < 60) {
                recommendations |= RECOMMEND_REPOT;
            }
            break;
    }
    
    return recommendations;
}

String DataAnalytics::getPlantCareAdvice() {
    uint8_t recs = getRecommendations();
    String advice = "";
    
    if (recs & RECOMMEND_WATER_MORE) {
        advice += "💧 Tăng tần suất tưới nước\n";
    }
    if (recs & RECOMMEND_WATER_LESS) {
        advice += "🚫 Giảm tần suất tưới nước\n";
    }
    if (recs & RECOMMEND_CHECK_DRAINAGE) {
        advice += "🔍 Kiểm tra hệ thống thoát nước\n";
    }
    if (recs & RECOMMEND_FERTILIZE) {
        advice += "🌱 Bón phân cho cây\n";
    }
    if (recs & RECOMMEND_PRUNE) {
        advice += "✂️ Cắt tỉa cây\n";
    }
    if (recs & RECOMMEND_REPOT) {
        advice += "🪴 Thay chậu cho cây\n";
    }
    if (recs & RECOMMEND_SUNLIGHT) {
        advice += "☀️ Điều chỉnh ánh sáng\n";
    }
    if (recs & RECOMMEND_TEMPERATURE) {
        advice += "🌡️ Điều chỉnh nhiệt độ\n";
    }
    
    if (advice == "") {
        advice = "✅ Cây đang phát triển tốt!";
    }
    
    return advice;
}

String DataAnalytics::getOptimalConditions() {
    String conditions = "";
    
    switch (plantType) {
        case PLANT_SUCCULENT:
            conditions = "🌵 Succulent: Độ ẩm 20-30%, Tưới 1-2 lần/tuần";
            break;
        case PLANT_HERBS:
            conditions = "🌿 Herbs: Độ ẩm 40-60%, Tưới 2-3 lần/tuần";
            break;
        case PLANT_VEGETABLES:
            conditions = "🥬 Vegetables: Độ ẩm 50-70%, Tưới 3-4 lần/tuần";
            break;
        case PLANT_FLOWERS:
            conditions = "🌸 Flowers: Độ ẩm 40-60%, Tưới 2-3 lần/tuần";
            break;
        case PLANT_TREES:
            conditions = "🌳 Trees: Độ ẩm 30-50%, Tưới 1-2 lần/tuần";
            break;
        default:
            conditions = "❓ Unknown plant type";
            break;
    }
    
    return conditions;
}

String DataAnalytics::getGrowthPrediction() {
    float moistureTrend = getMoistureTrend(7);
    int healthScore = getPlantHealthScore();
    
    String prediction = "";
    
    if (healthScore > 80) {
        prediction = "🚀 Cây đang phát triển rất tốt!";
    } else if (healthScore > 60) {
        prediction = "📈 Cây đang phát triển tốt";
    } else if (healthScore > 40) {
        prediction = "⚠️ Cây cần chăm sóc thêm";
    } else {
        prediction = "🚨 Cây cần chăm sóc khẩn cấp!";
    }
    
    if (moistureTrend > 5) {
        prediction += " Độ ẩm đang tăng.";
    } else if (moistureTrend < -5) {
        prediction += " Độ ẩm đang giảm.";
    }
    
    return prediction;
}

void DataAnalytics::printAnalyticsStatus() {
    Serial.println("=== DATA ANALYTICS STATUS ===");
    Serial.print("Records stored: ");
    Serial.println(recordCount);
    Serial.print("Plant type: ");
    switch (plantType) {
        case PLANT_SUCCULENT: Serial.println("Succulent"); break;
        case PLANT_HERBS: Serial.println("Herbs"); break;
        case PLANT_VEGETABLES: Serial.println("Vegetables"); break;
        case PLANT_FLOWERS: Serial.println("Flowers"); break;
        case PLANT_TREES: Serial.println("Trees"); break;
        default: Serial.println("Unknown"); break;
    }
    Serial.print("Moisture trend (7 days): ");
    Serial.print(getMoistureTrend(7));
    Serial.println("%");
    Serial.print("Watering frequency (7 days): ");
    Serial.print(getWateringFrequency(7));
    Serial.println(" times/day");
    Serial.print("Plant health score: ");
    Serial.println(getPlantHealthScore());
    Serial.println("=============================");
}

void DataAnalytics::printRecommendations() {
    Serial.println("=== PLANT CARE RECOMMENDATIONS ===");
    Serial.println(getPlantCareAdvice());
    Serial.println("===================================");
}

void DataAnalytics::saveToEEPROM() {
    // Save record count
    EEPROM.put(EEPROM_START, recordCount);
    EEPROM.put(EEPROM_START + sizeof(int), currentIndex);
    EEPROM.put(EEPROM_START + 2 * sizeof(int), plantType);
    
    // Save records
    int offset = EEPROM_START + 3 * sizeof(int);
    for (int i = 0; i < recordCount; i++) {
        EEPROM.put(offset + i * sizeof(DailyRecord), records[i]);
    }
    
    EEPROM.commit();
}

void DataAnalytics::loadFromEEPROM() {
    // Load record count
    EEPROM.get(EEPROM_START, recordCount);
    EEPROM.get(EEPROM_START + sizeof(int), currentIndex);
    EEPROM.get(EEPROM_START + 2 * sizeof(int), plantType);
    
    // Validate data
    if (recordCount < 0 || recordCount > MAX_RECORDS) {
        recordCount = 0;
        currentIndex = 0;
        plantType = PLANT_UNKNOWN;
        return;
    }
    
    // Load records
    int offset = EEPROM_START + 3 * sizeof(int);
    for (int i = 0; i < recordCount; i++) {
        EEPROM.get(offset + i * sizeof(DailyRecord), records[i]);
    }
}

void DataAnalytics::clearAllData() {
    recordCount = 0;
    currentIndex = 0;
    memset(records, 0, sizeof(records));
    clearEEPROM();
    Serial.println("🗑️ All analytics data cleared");
}

void DataAnalytics::clearEEPROM() {
    for (int i = 0; i < 512; i++) {
        EEPROM.write(i, 0);
    }
    EEPROM.commit();
}

uint8_t DataAnalytics::getRecommendations() {
    return generateRecommendations();
}

void DataAnalytics::exportToExcel(String& excelData) {
    excelData = "";
    
    // CSV Header
    excelData += "Date,Soil Moisture (%),Watering Count,Door Open Count,Temperature (°C),Humidity (%),Plant Health Score,Recommendations\n";
    
    // Data rows
    for (int i = 0; i < recordCount; i++) {
        // Date (convert from days since epoch to readable format)
        uint32_t daysSinceEpoch = records[i].date;
        uint32_t year = 1970 + (daysSinceEpoch / 365);
        uint32_t dayOfYear = daysSinceEpoch % 365;
        uint32_t month = 1 + (dayOfYear / 30);
        uint32_t day = 1 + (dayOfYear % 30);
        
        excelData += String(year) + "-" + String(month) + "-" + String(day) + ",";
        
        // Data fields
        excelData += String(records[i].soilMoisture) + ",";
        excelData += String(records[i].wateringCount) + ",";
        excelData += String(records[i].doorOpenCount) + ",";
        excelData += String(records[i].avgTemperature, 1) + ",";
        excelData += String(records[i].avgHumidity, 1) + ",";
        excelData += String(records[i].plantHealth) + ",";
        
        // Recommendations as text
        String recText = "";
        if (records[i].recommendations & RECOMMEND_WATER_MORE) recText += "Water More;";
        if (records[i].recommendations & RECOMMEND_WATER_LESS) recText += "Water Less;";
        if (records[i].recommendations & RECOMMEND_CHECK_DRAINAGE) recText += "Check Drainage;";
        if (records[i].recommendations & RECOMMEND_FERTILIZE) recText += "Fertilize;";
        if (records[i].recommendations & RECOMMEND_PRUNE) recText += "Prune;";
        if (records[i].recommendations & RECOMMEND_REPOT) recText += "Repot;";
        if (records[i].recommendations & RECOMMEND_SUNLIGHT) recText += "Adjust Sunlight;";
        if (records[i].recommendations & RECOMMEND_TEMPERATURE) recText += "Adjust Temperature;";
        
        if (recText == "") recText = "No Recommendations";
        excelData += "\"" + recText + "\"\n";
    }
    
    Serial.println("📊 Excel data exported successfully!");
    Serial.print("📈 Total records: ");
    Serial.println(recordCount);
}

void DataAnalytics::printDataTable() {
    Serial.println("=== DATA TABLE ===");
    Serial.println("Date\t\tMoisture\tWatering\tDoor\tHealth\tRecommendations");
    Serial.println("------------------------------------------------------------");
    
    for (int i = 0; i < recordCount; i++) {
        // Date
        uint32_t daysSinceEpoch = records[i].date;
        uint32_t year = 1970 + (daysSinceEpoch / 365);
        uint32_t dayOfYear = daysSinceEpoch % 365;
        uint32_t month = 1 + (dayOfYear / 30);
        uint32_t day = 1 + (dayOfYear % 30);
        
        String dateStr = String(year) + "-" + String(month) + "-" + String(day);
        Serial.print(dateStr);
        Serial.print("\t");
        
        // Data
        Serial.print(records[i].soilMoisture);
        Serial.print("%\t\t");
        Serial.print(records[i].wateringCount);
        Serial.print("\t\t");
        Serial.print(records[i].doorOpenCount);
        Serial.print("\t\t");
        Serial.print(records[i].plantHealth);
        Serial.print("\t\t");
        
        // Recommendations
        String recText = "";
        if (records[i].recommendations & RECOMMEND_WATER_MORE) recText += "W+ ";
        if (records[i].recommendations & RECOMMEND_WATER_LESS) recText += "W- ";
        if (records[i].recommendations & RECOMMEND_CHECK_DRAINAGE) recText += "D ";
        if (records[i].recommendations & RECOMMEND_FERTILIZE) recText += "F ";
        if (records[i].recommendations & RECOMMEND_PRUNE) recText += "P ";
        if (records[i].recommendations & RECOMMEND_REPOT) recText += "R ";
        if (records[i].recommendations & RECOMMEND_SUNLIGHT) recText += "S ";
        if (records[i].recommendations & RECOMMEND_TEMPERATURE) recText += "T ";
        
        if (recText == "") recText = "OK";
        Serial.println(recText);
    }
    
    Serial.println("------------------------------------------------------------");
    Serial.print("Total records: ");
    Serial.println(recordCount);
    Serial.println("==================");
}

// ============================================================================
// STATISTICS AND ANALYTICS FUNCTIONS
// ============================================================================

float DataAnalytics::getAverageMoisture() {
    if (recordCount == 0) return 0.0;
    
    float total = 0.0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].soilMoisture;
    }
    return total / recordCount;
}

int DataAnalytics::getTotalWateringCount() {
    int total = 0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].wateringCount;
    }
    return total;
}

int DataAnalytics::getTotalDoorOpenCount() {
    int total = 0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].doorOpenCount;
    }
    return total;
}

float DataAnalytics::getAverageTemperature() {
    if (recordCount == 0) return 0.0;
    
    float total = 0.0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].avgTemperature;
    }
    return total / recordCount;
}

float DataAnalytics::getAverageHumidity() {
    if (recordCount == 0) return 0.0;
    
    float total = 0.0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].avgHumidity;
    }
    return total / recordCount;
}

int DataAnalytics::getAveragePlantHealth() {
    if (recordCount == 0) return 0;
    
    int total = 0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].plantHealth;
    }
    return total / recordCount;
}

String DataAnalytics::getWeeklySummary() {
    String summary = "📊 BÁO CÁO TUẦN:\n";
    summary += "🌱 Độ ẩm trung bình: " + String(getAverageMoisture(), 1) + "%\n";
    summary += "💧 Tổng số lần tưới: " + String(getTotalWateringCount()) + "\n";
    summary += "🚪 Tổng số lần mở cửa: " + String(getTotalDoorOpenCount()) + "\n";
    summary += "🌡️ Nhiệt độ trung bình: " + String(getAverageTemperature(), 1) + "°C\n";
    summary += "💨 Độ ẩm không khí TB: " + String(getAverageHumidity(), 1) + "%\n";
    summary += "❤️ Điểm sức khỏe TB: " + String(getAveragePlantHealth()) + "/100\n";
    return summary;
}

String DataAnalytics::getMonthlySummary() {
    String summary = "📈 BÁO CÁO THÁNG:\n";
    summary += "📅 Số ngày ghi nhận: " + String(recordCount) + " ngày\n";
    summary += "🌱 Độ ẩm trung bình: " + String(getAverageMoisture(), 1) + "%\n";
    summary += "💧 Tổng số lần tưới: " + String(getTotalWateringCount()) + " lần\n";
    summary += "🚪 Tổng số lần mở cửa: " + String(getTotalDoorOpenCount()) + " lần\n";
    summary += "🌡️ Nhiệt độ trung bình: " + String(getAverageTemperature(), 1) + "°C\n";
    summary += "💨 Độ ẩm không khí TB: " + String(getAverageHumidity(), 1) + "%\n";
    summary += "❤️ Điểm sức khỏe TB: " + String(getAveragePlantHealth()) + "/100\n";
    
    // Thêm khuyến nghị dựa trên dữ liệu
    if (getAverageMoisture() < 30) {
        summary += "⚠️ CẢNH BÁO: Độ ẩm đất quá thấp! Cần tưới nhiều hơn.\n";
    } else if (getAverageMoisture() > 80) {
        summary += "⚠️ CẢNH BÁO: Độ ẩm đất quá cao! Có thể gây úng rễ.\n";
    } else {
        summary += "✅ Độ ẩm đất ở mức tốt.\n";
    }
    
    if (getAveragePlantHealth() < 50) {
        summary += "⚠️ CẢNH BÁO: Sức khỏe cây kém! Cần chăm sóc thêm.\n";
    } else if (getAveragePlantHealth() > 80) {
        summary += "✅ Cây phát triển rất tốt!\n";
    } else {
        summary += "✅ Cây phát triển bình thường.\n";
    }
    
    return summary;
}

void DataAnalytics::setupGoogleSheets(const String& scriptUrl) {
    googleSheetsUrl = scriptUrl;
    Serial.println("📊 Google Sheets URL configured!");
    Serial.print("🔗 URL: ");
    Serial.println(googleSheetsUrl);
}

void DataAnalytics::setupDoorAccessSheets(const String& scriptUrl) {
    doorAccessUrl = scriptUrl;
    Serial.println("📊 Door Access Google Sheets URL configured!");
    Serial.print("🔗 URL: ");
    Serial.println(doorAccessUrl);
}

void DataAnalytics::sendDoorAccessEvent(const String& timestamp, const String& userName, const String& userRole, const String& action, const String& cardUID, const String& status, const String& note) {
    if (doorAccessUrl == "") {
        Serial.println("❌ Door Access Google Sheets URL not configured!");
        return;
    }
    
    Serial.println("📤 Sending door access event to Google Sheets...");
    
    // Create HTTP client
    HTTPClient http;
    http.begin(doorAccessUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Prepare data for Door Access sheet
    String postData = "";
    postData += "timestamp=" + timestamp + "&";
    postData += "userName=" + userName + "&";
    postData += "userRole=" + userRole + "&";
    postData += "action=" + action + "&";
    postData += "cardUID=" + cardUID + "&";
    postData += "status=" + status + "&";
    postData += "note=" + note;
    
    // Send POST request
    int httpResponseCode = http.POST(postData);
    
    if (httpResponseCode > 0) {
        String response = http.getString();
        Serial.println("✅ Door access event sent successfully. Response: " + response);
    } else {
        Serial.println("❌ Error sending door access event. Error code: " + String(httpResponseCode));
    }
    
    http.end();
}

void DataAnalytics::sendToGoogleSheets() {
    if (googleSheetsUrl == "") {
        Serial.println("❌ Google Sheets URL not configured!");
        Serial.println("💡 Use setupGoogleSheets() to configure URL first");
        return;
    }
    
    Serial.println("📊 Sending data to Google Sheets...");
    
    // Create HTTP client
    HTTPClient http;
    http.begin(googleSheetsUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Send each record
    int successCount = 0;
    for (int i = 0; i < recordCount; i++) {
        // Prepare data with Vietnamese labels and proper units
        String postData = "";
        
        // Format date with real-time
        struct tm timeinfo;
        if (getLocalTime(&timeinfo)) {
            String dateStr = String(timeinfo.tm_mday) + "/" + String(timeinfo.tm_mon + 1) + "/" + String(timeinfo.tm_year + 1900);
            postData += "ngay=" + dateStr + "&";
        } else {
            // Fallback to record date if time not available
            String dateStr = String(records[i].date) + "/01/2025";
            postData += "ngay=" + dateStr + "&";
        }
        
        postData += "do_am_dat=" + String(records[i].soilMoisture) + "&";
        postData += "so_lan_tuoi=" + String(records[i].wateringCount) + "&";
        postData += "so_lan_mo_cua=" + String(records[i].doorOpenCount) + "&";
        postData += "nhiet_do=" + String(records[i].avgTemperature, 1) + "&";
        postData += "do_am_khong_khi=" + String(records[i].avgHumidity, 1) + "&";
        postData += "diem_suc_khoe_cay=" + String(records[i].plantHealth) + "&";
        
        // Format recommendations properly
        String recommendations = "";
        if (records[i].recommendations == 0) {
            recommendations = "No Recommendations";
        } else {
            recommendations = "Good Growth";
        }
        postData += "khuyen_nghi=" + recommendations;
        
        // Send POST request
        int httpResponseCode = http.POST(postData);
        
        if (httpResponseCode > 0) {
            String response = http.getString();
            Serial.print("✅ Record ");
            Serial.print(i + 1);
            Serial.print(" sent successfully. Response: ");
            Serial.println(response);
            successCount++;
        } else {
            Serial.print("❌ Error sending record ");
            Serial.print(i + 1);
            Serial.print(". Error code: ");
            Serial.println(httpResponseCode);
        }
        
        // Small delay between requests
        delay(100);
    }
    
    http.end();
    
    Serial.println("📊 Google Sheets upload completed!");
    Serial.print("✅ Successfully sent: ");
    Serial.print(successCount);
    Serial.print("/");
    Serial.println(recordCount);
    
    if (successCount == recordCount) {
        Serial.println("🎉 All data uploaded to Google Sheets successfully!");
    } else {
        Serial.println("⚠️ Some data failed to upload. Check your connection.");
    }
}

void DataAnalytics::sendToGoogleSheetsWithRFID(const String& rfidEvents) {
    if (googleSheetsUrl == "") {
        Serial.println("❌ Google Sheets URL not configured!");
        Serial.println("💡 Use setupGoogleSheets() to configure URL first");
        return;
    }
    
    Serial.println("📊 Sending data to Google Sheets with RFID events...");
    
    // Create HTTP client
    HTTPClient http;
    http.begin(googleSheetsUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    
    // Send each record with RFID events
    int successCount = 0;
    for (int i = 0; i < recordCount; i++) {
        // Prepare data with Vietnamese labels and proper units
        String postData = "";
        
        // Format date properly for Vietnamese format
        String dateStr = String(records[i].date) + "/09/2025";
        postData += "ngay=" + dateStr + "&";
        
        postData += "do_am_dat=" + String(records[i].soilMoisture) + "&";
        postData += "so_lan_tuoi=" + String(records[i].wateringCount) + "&";
        postData += "so_lan_mo_cua=" + String(records[i].doorOpenCount) + "&";
        postData += "nhiet_do=" + String(records[i].avgTemperature, 1) + "&";
        postData += "do_am_khong_khi=" + String(records[i].avgHumidity, 1) + "&";
        postData += "diem_suc_khoe_cay=" + String(records[i].plantHealth) + "&";
        
        // Format recommendations properly
        String recommendations = "";
        if (records[i].recommendations == 0) {
            recommendations = "No Recommendations";
        } else {
            recommendations = "Good Growth";
        }
        postData += "khuyen_nghi=" + recommendations + "&";
        postData += "su_kien_rfid=" + rfidEvents;
        
        // Send POST request
        int httpResponseCode = http.POST(postData);
        
        if (httpResponseCode > 0) {
            String response = http.getString();
            Serial.print("✅ Record ");
            Serial.print(i + 1);
            Serial.print(" sent successfully. Response: ");
            Serial.println(response);
            successCount++;
        } else {
            Serial.print("❌ Error sending record ");
            Serial.print(i + 1);
            Serial.print(". Error code: ");
            Serial.println(httpResponseCode);
        }
        
        // Small delay between requests
        delay(100);
    }
    
    http.end();
    
    Serial.println("📊 Google Sheets upload completed!");
    Serial.print("✅ Successfully sent: ");
    Serial.print(successCount);
    Serial.print("/");
    Serial.println(recordCount);
    
    if (successCount == recordCount) {
        Serial.println("🎉 All data uploaded to Google Sheets successfully!");
    } else {
        Serial.println("⚠️ Some data failed to upload. Check your connection.");
    }
}

#endif // DATA_ANALYTICS_H
