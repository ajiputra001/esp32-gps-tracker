#include "StorageManager.h"

StorageManager::StorageManager() : isMounted(false), offlineRecordCount(0) {
    storageMutex = xSemaphoreCreateMutex();
}

StorageManager::~StorageManager() {
    if (storageMutex != nullptr) {
        vSemaphoreDelete(storageMutex);
    }
}

bool StorageManager::begin() {
    if (!LittleFS.begin(true)) { // true = auto format if corrupted/unformatted
        Serial.println("[StorageManager] ERROR: LittleFS Mount Failed!");
        isMounted = false;
        return false;
    }
    isMounted = true;
    Serial.println("[StorageManager] LittleFS Mounted Successfully.");
    
    // Create initial buffer file if not exists
    if (!LittleFS.exists(BUFFER_FILE_PATH)) {
        File file = LittleFS.open(BUFFER_FILE_PATH, "w");
        if (file) {
            file.println("");
            file.close();
        }
    }
    updateCount();
    return true;
}

void StorageManager::updateCount() {
    if (!isMounted) return;

    if (xSemaphoreTake(storageMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        if (!LittleFS.exists(BUFFER_FILE_PATH)) {
            offlineRecordCount = 0;
            xSemaphoreGive(storageMutex);
            return;
        }

        File file = LittleFS.open(BUFFER_FILE_PATH, "r");
        if (!file) {
            offlineRecordCount = 0;
            xSemaphoreGive(storageMutex);
            return;
        }

        size_t count = 0;
        while (file.available()) {
            file.readStringUntil('\n');
            count++;
        }
        file.close();
        offlineRecordCount = count;
        xSemaphoreGive(storageMutex);
    }
}

bool StorageManager::saveOfflineRecord(const String& jsonTelemetry) {
    if (!isMounted) return false;

    bool success = false;
    if (xSemaphoreTake(storageMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        if (offlineRecordCount >= MAX_OFFLINE_RECORDS) {
            Serial.println("[StorageManager] WARNING: Max offline buffer limit reached!");
            xSemaphoreGive(storageMutex);
            return false;
        }

        File file = LittleFS.open(BUFFER_FILE_PATH, "a");
        if (file) {
            file.println(jsonTelemetry);
            file.close();
            offlineRecordCount++;
            success = true;
            Serial.printf("[StorageManager] Saved offline record. Total buffered: %d\n", offlineRecordCount);
        }
        xSemaphoreGive(storageMutex);
    }
    return success;
}

bool StorageManager::popOfflineRecord(String& outJsonTelemetry) {
    if (!isMounted || offlineRecordCount == 0) return false;

    bool success = false;
    if (xSemaphoreTake(storageMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        File file = LittleFS.open(BUFFER_FILE_PATH, "r");
        if (!file || !file.available()) {
            if (file) file.close();
            xSemaphoreGive(storageMutex);
            return false;
        }

        // Read first line
        outJsonTelemetry = file.readStringUntil('\n');
        outJsonTelemetry.trim();

        // Write remaining lines to temp file
        File tempFile = LittleFS.open("/temp_queue.json", "w");
        while (file.available()) {
            String line = file.readStringUntil('\n');
            if (tempFile) tempFile.println(line);
        }
        file.close();
        if (tempFile) tempFile.close();

        // Replace buffer file with temp file
        LittleFS.remove(BUFFER_FILE_PATH);
        LittleFS.rename("/temp_queue.json", BUFFER_FILE_PATH);

        if (offlineRecordCount > 0) offlineRecordCount--;
        success = true;
        xSemaphoreGive(storageMutex);
    }
    return success;
}

size_t StorageManager::getOfflineCount() {
    return offlineRecordCount;
}

void StorageManager::clearBuffer() {
    if (xSemaphoreTake(storageMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        if (LittleFS.exists(BUFFER_FILE_PATH)) {
            LittleFS.remove(BUFFER_FILE_PATH);
        }
        offlineRecordCount = 0;
        xSemaphoreGive(storageMutex);
    }
}

bool StorageManager::isStorageHealthy() {
    return isMounted;
}
