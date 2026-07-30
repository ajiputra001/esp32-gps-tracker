#include "PowerManager.h"

PowerManager::PowerManager() : currentVoltage(4.2f), batteryPercentage(100), lastLedBlink(0), ledState(false) {
}

PowerManager::~PowerManager() {
}

void PowerManager::begin() {
    pinMode(STATUS_LED_PIN, OUTPUT);
    digitalWrite(STATUS_LED_PIN, LOW);

    pinMode(BATTERY_ADC_PIN, INPUT);
    analogReadResolution(12); // 0-4095

    // Initialize ESP32 Task Watchdog Timer (30-second timeout)
    esp_task_wdt_init(30, true);
    esp_task_wdt_add(NULL); // Add current thread to WDT

    updateBatteryTelemetry();
    Serial.printf("[PowerManager] Initial Battery Voltage: %.2fV (%d%%)\n", currentVoltage, batteryPercentage);
}

void PowerManager::updateBatteryTelemetry() {
    uint32_t adcSum = 0;
    const int samples = 16;

    for (int i = 0; i < samples; i++) {
        adcSum += analogRead(BATTERY_ADC_PIN);
        delayMicroseconds(100);
    }
    float rawAdc = (float)adcSum / (float)samples;

    // Calculate voltage using divider formula: Vout = Vin * R2 / (R1 + R2) => Vin = Vout * (R1 + R2) / R2
    float vOut = (rawAdc / ADC_RESOLUTION) * ADC_REF_VOLTAGE;
    currentVoltage = vOut * ((R1_DIVIDER + R2_DIVIDER) / R2_DIVIDER);

    // Map 3.3V - 4.2V LiPo battery curve to 0-100%
    if (currentVoltage >= 4.2f) {
        batteryPercentage = 100;
    } else if (currentVoltage <= 3.3f) {
        batteryPercentage = 0;
    } else {
        batteryPercentage = (uint8_t)(((currentVoltage - 3.3f) / (4.2f - 3.3f)) * 100.0f);
    }
}

void PowerManager::blinkStatusLed(uint32_t intervalMs) {
    if (millis() - lastLedBlink >= intervalMs) {
        lastLedBlink = millis();
        ledState = !ledState;
        digitalWrite(STATUS_LED_PIN, ledState ? HIGH : LOW);
    }
}

void PowerManager::setLed(bool state) {
    digitalWrite(STATUS_LED_PIN, state ? HIGH : LOW);
}

void PowerManager::enterDeepSleep(uint64_t sleepTimeSeconds) {
    Serial.printf("[PowerManager] Entering Deep Sleep for %llu seconds...\n", sleepTimeSeconds);
    setLed(false);
    
    // Enable Wakeup on Motion GPIO pin if available
    esp_sleep_enable_ext0_wakeup((gpio_num_t)MOTION_SENSOR_PIN, HIGH);
    
    // Enable Timer Wakeup
    esp_sleep_enable_timer_wakeup(sleepTimeSeconds * 1000000ULL);
    
    esp_deep_sleep_start();
}

void PowerManager::feedWatchdog() {
    esp_task_wdt_reset();
}
