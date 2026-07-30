#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include "config.h"

class StorageManager {
private:
    bool isMounted;
    SemaphoreHandle_t storageMutex;
    size_t offlineRecordCount;

    void updateCount();

public:
    StorageManager();
    ~StorageManager();

    bool begin();
    bool saveOfflineRecord(const String& jsonTelemetry);
    bool popOfflineRecord(String& outJsonTelemetry);
    size_t getOfflineCount();
    void clearBuffer();
    bool isStorageHealthy();
};

#endif // STORAGE_MANAGER_H
