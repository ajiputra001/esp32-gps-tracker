#ifndef GPS_MANAGER_H
#define GPS_MANAGER_H

#include <Arduino.h>
#include <TinyGPS++.h>
#include "config.h"

struct GPSData {
    double latitude;
    double longitude;
    double filteredLat;
    double filteredLng;
    double altitude;
    float speedKmh;
    float courseDeg;
    uint32_t satellites;
    float hdop;
    bool isValid;
    uint32_t fixAge;
    char timestampIso[30];
};

class KalmanFilter1D {
private:
    float Q; // Process noise covariance
    float R; // Measurement noise covariance
    float P; // Estimation error covariance
    float K; // Kalman gain
    float x; // State estimate

public:
    KalmanFilter1D(float processNoise = 0.00001f, float measureNoise = 0.001f) {
        Q = processNoise;
        R = measureNoise;
        P = 1.0f;
        x = 0.0f;
    }

    void reset(float initialValue) {
        x = initialValue;
        P = 1.0f;
    }

    float update(float measurement) {
        P = P + Q;
        K = P / (P + R);
        x = x + K * (measurement - x);
        P = (1.0f - K) * P;
        return x;
    }

    float getValue() const { return x; }
};

class GPSManager {
private:
    TinyGPSPlus gps;
    HardwareSerial* gpsSerial;
    GPSData currentData;
    KalmanFilter1D kalmanLat;
    KalmanFilter1D kalmanLng;
    bool isKalmanInitialized;
    SemaphoreHandle_t gpsMutex;
    float lastHeading;

public:
    GPSManager();
    ~GPSManager();

    bool begin(uint8_t rxPin = GPS_RX_PIN, uint8_t txPin = GPS_TX_PIN, uint32_t baud = GPS_BAUD_RATE);
    void process();
    GPSData getLatestData();
    bool isMovementSignificant(const GPSData& newPoint, float minDistMeters = 2.0f, float minHeadingDeg = HEADING_CHANGE_TRIGGER_DEG);
    static float calculateDistanceMeters(double lat1, double lon1, double lat2, double lon2);
};

#endif // GPS_MANAGER_H
