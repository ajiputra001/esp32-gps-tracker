#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "config.h"
#include "GPSManager.h"
#include "StorageManager.h"

class NetworkManager {
private:
    WiFiClient espClient;
    PubSubClient mqttClient;
    WebServer localServer;
    StorageManager* storageRef;
    
    bool isWifiConnected;
    bool isMqttConnected;
    unsigned long lastMqttRetry;

    void setupRoutes();
    bool connectWiFi();
    bool connectMQTT();

public:
    NetworkManager(StorageManager* storage);
    ~NetworkManager();

    void begin();
    void process();
    bool publishTelemetry(const GPSData& gpsData, float batteryVoltage, uint8_t batteryPercent);
    void flushOfflineQueue();
    bool isConnected() const { return isWifiConnected && isMqttConnected; }
};

#endif // NETWORK_MANAGER_H
