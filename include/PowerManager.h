#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config.h"

class PowerManager {
private:
    float currentVoltage;
    uint8_t batteryPercentage;
    unsigned long lastLedBlink;
    bool ledState;

public:
    PowerManager();
    ~PowerManager();

    void begin();
    void updateBatteryTelemetry();
    float getVoltage() const { return currentVoltage; }
    uint8_t getBatteryPercent() const { return batteryPercentage; }

    void blinkStatusLed(uint32_t intervalMs);
    void setLed(bool state);
    void enterDeepSleep(uint64_t sleepTimeSeconds = 300);
    void feedWatchdog();
};

#endif // POWER_MANAGER_H
