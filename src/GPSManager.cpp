#include "GPSManager.h"

GPSManager::GPSManager() 
    : gpsSerial(nullptr), 
      isKalmanInitialized(false), 
      lastHeading(0.0f),
      kalmanLat(KALMAN_Q_PROCESS, KALMAN_R_MEASURE),
      kalmanLng(KALMAN_Q_PROCESS, KALMAN_R_MEASURE) {
    
    memset(&currentData, 0, sizeof(GPSData));
    currentData.isValid = false;
    gpsMutex = xSemaphoreCreateMutex();
}

GPSManager::~GPSManager() {
    if (gpsMutex != nullptr) {
        vSemaphoreDelete(gpsMutex);
    }
}

bool GPSManager::begin(uint8_t rxPin, uint8_t txPin, uint32_t baud) {
    gpsSerial = &Serial2;
    gpsSerial->begin(baud, SERIAL_8N1, rxPin, txPin);
    return (gpsSerial != nullptr);
}

void GPSManager::process() {
    if (!gpsSerial) return;

    while (gpsSerial->available() > 0) {
        char c = gpsSerial->read();
        gps.encode(c);
    }

    if (xSemaphoreTake(gpsMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        if (gps.location.isValid() && gps.location.age() < 2000) {
            currentData.latitude = gps.location.lat();
            currentData.longitude = gps.location.lng();
            currentData.hdop = (float)gps.hdop.hdop();
            currentData.satellites = gps.satellites.value();

            // Initialize or apply Kalman Filter
            if (!isKalmanInitialized || currentData.hdop > MAX_ALLOWED_HDOP) {
                kalmanLat.reset((float)currentData.latitude);
                kalmanLng.reset((float)currentData.longitude);
                currentData.filteredLat = currentData.latitude;
                currentData.filteredLng = currentData.longitude;
                isKalmanInitialized = true;
            } else {
                currentData.filteredLat = (double)kalmanLat.update((float)currentData.latitude);
                currentData.filteredLng = (double)kalmanLng.update((float)currentData.longitude);
            }

            currentData.altitude = gps.altitude.isValid() ? gps.altitude.meters() : 0.0;
            currentData.speedKmh = gps.speed.isValid() ? (float)gps.speed.kmph() : 0.0f;
            currentData.courseDeg = gps.course.isValid() ? (float)gps.course.deg() : 0.0f;
            currentData.isValid = true;
            currentData.fixAge = gps.location.age();

            // Format ISO8601 Timestamp String
            if (gps.date.isValid() && gps.time.isValid()) {
                snprintf(currentData.timestampIso, sizeof(currentData.timestampIso),
                    "%04d-%02d-%02dT%02d:%02d:%02d.000Z",
                    gps.date.year(), gps.date.month(), gps.date.day(),
                    gps.time.hour(), gps.time.minute(), gps.time.second());
            } else {
                snprintf(currentData.timestampIso, sizeof(currentData.timestampIso), "1970-01-01T00:00:00.000Z");
            }
        } else {
            currentData.isValid = false;
        }
        xSemaphoreGive(gpsMutex);
    }
}

GPSData GPSManager::getLatestData() {
    GPSData temp;
    if (xSemaphoreTake(gpsMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        temp = currentData;
        xSemaphoreGive(gpsMutex);
    } else {
        temp.isValid = false;
    }
    return temp;
}

bool GPSManager::isMovementSignificant(const GPSData& newPoint, float minDistMeters, float minHeadingDeg) {
    if (!newPoint.isValid) return false;
    
    // Check speed
    if (newPoint.speedKmh > SPEED_STATIONARY_KMH) {
        float headingDelta = fabs(newPoint.courseDeg - lastHeading);
        if (headingDelta > 180.0f) headingDelta = 360.0f - headingDelta;

        if (headingDelta >= minHeadingDeg) {
            lastHeading = newPoint.courseDeg;
            return true;
        }
        return true;
    }
    return false;
}

float GPSManager::calculateDistanceMeters(double lat1, double lon1, double lat2, double lon2) {
    // Haversine formula
    const float R = 6371000.0f; // Earth radius in meters
    float dLat = (lat2 - lat1) * DEG_TO_RAD;
    float dLon = (lon2 - lon1) * DEG_TO_RAD;
    float a = sin(dLat / 2) * sin(dLat / 2) +
              cos(lat1 * DEG_TO_RAD) * cos(lat2 * DEG_TO_RAD) *
              sin(dLon / 2) * sin(dLon / 2);
    float c = 2 * atan2(sqrt(a), sqrt(1 - a));
    return R * c;
}
