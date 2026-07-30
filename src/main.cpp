#include <Arduino.h>
#include "config.h"
#include "GPSManager.h"
#include "StorageManager.h"
#include "NetworkManager.h"
#include "PowerManager.h"

// Global Instance Objects
GPSManager gpsManager;
StorageManager storageManager;
NetworkManager networkManager(&storageManager);
PowerManager powerManager;

// Task Handles
TaskHandle_t taskGpsHandle = NULL;
TaskHandle_t taskNetHandle = NULL;
TaskHandle_t taskPwrHandle = NULL;

// FreeRTOS Task Declarations
void TaskGPS(void *pvParameters);
void TaskNetwork(void *pvParameters);
void TaskPowerWatchdog(void *pvParameters);

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=============================================");
    Serial.println("  AJIPUTRA-TECH | ESP32 SMART GPS TRACKER ");
    Serial.println("=============================================");

    // 1. Initialize Storage (LittleFS)
    if (!storageManager.begin()) {
        Serial.println("[MAIN] Storage initialization warning. Flash offline buffer disabled.");
    }

    // 2. Initialize Hardware GPS UART2
    if (!gpsManager.begin(GPS_RX_PIN, GPS_TX_PIN, GPS_BAUD_RATE)) {
        Serial.println("[MAIN] ERROR: GPS Serial initialization failed!");
    }

    // 3. Initialize Power & Watchdog
    powerManager.begin();

    // 4. Initialize Network (WiFi / MQTT / Web Server)
    networkManager.begin();

    // 5. Create FreeRTOS Multitasking Tasks
    xTaskCreatePinnedToCore(
        TaskGPS,
        "TaskGPS",
        4096,
        NULL,
        2, // High Priority
        &taskGpsHandle,
        1  // Core 1
    );

    xTaskCreatePinnedToCore(
        TaskNetwork,
        "TaskNetwork",
        8192,
        NULL,
        1, // Normal Priority
        &taskNetHandle,
        0  // Core 0
    );

    xTaskCreatePinnedToCore(
        TaskPowerWatchdog,
        "TaskPowerWatchdog",
        3072,
        NULL,
        1, // Normal Priority
        &taskPwrHandle,
        0  // Core 0
    );

    Serial.println("[MAIN] All FreeRTOS tasks launched successfully.");
}

void loop() {
    // Empty loop because FreeRTOS tasks manage execution
    vTaskDelay(pdMS_TO_TICKS(1000));
}

// ==========================================
// FREERTOS TASK IMPLEMENTATIONS
// ==========================================

void TaskGPS(void *pvParameters) {
    (void) pvParameters;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        gpsManager.process();
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10)); // 100 Hz GPS Serial polling
    }
}

void TaskNetwork(void *pvParameters) {
    (void) pvParameters;
    unsigned long lastReportTime = 0;
    GPSData lastSentGpsData;
    memset(&lastSentGpsData, 0, sizeof(GPSData));

    for (;;) {
        networkManager.process();

        GPSData currentGps = gpsManager.getLatestData();
        unsigned long now = millis();

        // Adaptive Dynamic Reporting Logic
        uint32_t currentInterval = (currentGps.speedKmh > SPEED_STATIONARY_KMH) 
                                    ? INTERVAL_MOVING_MS 
                                    : INTERVAL_STATIONARY_MS;

        bool forceHeadingTrigger = gpsManager.isMovementSignificant(currentGps);
        bool isTimeTrigger = (now - lastReportTime >= currentInterval);

        if (currentGps.isValid && (isTimeTrigger || forceHeadingTrigger)) {
            lastReportTime = now;
            lastSentGpsData = currentGps;

            networkManager.publishTelemetry(
                currentGps, 
                powerManager.getVoltage(), 
                powerManager.getBatteryPercent()
            );
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void TaskPowerWatchdog(void *pvParameters) {
    (void) pvParameters;
    unsigned long lastBatteryCheck = 0;

    for (;;) {
        powerManager.feedWatchdog();

        // Blink LED based on network state
        if (networkManager.isConnected()) {
            powerManager.blinkStatusLed(1000); // 1 Hz blink = Connected & Online
        } else {
            powerManager.blinkStatusLed(200);  // 5 Hz fast blink = Searching Signal
        }

        // Update battery reading every 10 seconds
        if (millis() - lastBatteryCheck > 10000) {
            lastBatteryCheck = millis();
            powerManager.updateBatteryTelemetry();
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
