#include "NetworkManager.h"

NetworkManager::NetworkManager(StorageManager* storage)
    : mqttClient(espClient), localServer(80), storageRef(storage),
      isWifiConnected(false), isMqttConnected(false), lastMqttRetry(0) {
}

NetworkManager::~NetworkManager() {
}

void NetworkManager::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("[NetworkManager] Connecting to WiFi: %s\n", WIFI_SSID);

    mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
    setupRoutes();
    localServer.begin();
}

void NetworkManager::setupRoutes() {
    localServer.on("/api/status", HTTP_GET, [this]() {
        StaticJsonDocument<256> doc;
        doc["device_id"] = DEVICE_ID;
        doc["wifi_connected"] = isWifiConnected;
        doc["mqtt_connected"] = isMqttConnected;
        doc["rssi"] = WiFi.RSSI();
        doc["offline_buffered"] = storageRef ? storageRef->getOfflineCount() : 0;

        String response;
        serializeJson(doc, response);
        localServer.send(200, "application/json", response);
    });

    localServer.onNotFound([this]() {
        localServer.send(404, "text/plain", "Endpoint Not Found");
    });
}

bool NetworkManager::connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) {
        isWifiConnected = true;
        return true;
    }

    isWifiConnected = false;
    return false;
}

bool NetworkManager::connectMQTT() {
    if (mqttClient.connected()) {
        isMqttConnected = true;
        return true;
    }

    if (millis() - lastMqttRetry > 5000) {
        lastMqttRetry = millis();
        Serial.println("[NetworkManager] Attempting MQTT connection...");
        String clientId = String(DEVICE_ID) + "_" + String(random(0xffff), HEX);
        
        if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS, MQTT_TOPIC_STATUS, 1, true, "{\"status\":\"offline\"}")) {
            Serial.println("[NetworkManager] MQTT Connected!");
            mqttClient.publish(MQTT_TOPIC_STATUS, "{\"status\":\"online\"}", true);
            isMqttConnected = true;
            return true;
        } else {
            Serial.printf("[NetworkManager] MQTT Connect failed, rc=%d\n", mqttClient.state());
            isMqttConnected = false;
        }
    }
    return false;
}

void NetworkManager::process() {
    connectWiFi();

    if (isWifiConnected) {
        connectMQTT();
        if (mqttClient.connected()) {
            mqttClient.loop();
            flushOfflineQueue();
        }
    }

    localServer.handleClient();
}

bool NetworkManager::publishTelemetry(const GPSData& gpsData, float batteryVoltage, uint8_t batteryPercent) {
    StaticJsonDocument<512> doc;
    doc["device_id"] = DEVICE_ID;
    doc["vehicle_type"] = VEHICLE_TYPE; // "motorcycle", "car", "truck"
    doc["timestamp"] = gpsData.timestampIso;
    
    JsonObject loc = doc.createNestedObject("location");
    loc["lat"] = gpsData.latitude;
    loc["lng"] = gpsData.longitude;
    loc["filtered_lat"] = gpsData.filteredLat;
    loc["filtered_lng"] = gpsData.filteredLng;
    loc["alt"] = gpsData.altitude;
    loc["speed_kmh"] = gpsData.speedKmh;
    loc["heading"] = gpsData.courseDeg;
    loc["hdop"] = gpsData.hdop;
    loc["satellites"] = gpsData.satellites;
    loc["valid"] = gpsData.isValid;

    JsonObject batt = doc.createNestedObject("battery");
    batt["voltage"] = batteryVoltage;
    batt["percentage"] = batteryPercent;

    String jsonPayload;
    serializeJson(doc, jsonPayload);

    if (isConnected()) {
        bool success = mqttClient.publish(MQTT_TOPIC_TELEMETRY, jsonPayload.c_str());
        if (success) {
            Serial.println("[NetworkManager] Published live telemetry to MQTT.");
            return true;
        }
    }

    // Backup to Flash Storage if network/publish fails
    if (storageRef && gpsData.isValid) {
        Serial.println("[NetworkManager] Network offline/busy. Saving telemetry to LittleFS Buffer.");
        storageRef->saveOfflineRecord(jsonPayload);
    }
    return false;
}

void NetworkManager::flushOfflineQueue() {
    if (!storageRef || !isConnected()) return;

    size_t count = storageRef->getOfflineCount();
    if (count == 0) return;

    Serial.printf("[NetworkManager] Syncing %d offline records to server...\n", count);
    String record;
    int synced = 0;

    while (synced < 10 && storageRef->popOfflineRecord(record)) {
        if (mqttClient.publish(MQTT_TOPIC_TELEMETRY, record.c_str())) {
            synced++;
        } else {
            // Put record back if publish failed
            storageRef->saveOfflineRecord(record);
            break;
        }
    }
    if (synced > 0) {
        Serial.printf("[NetworkManager] Successfully synced %d records. Remaining: %d\n", synced, storageRef->getOfflineCount());
    }
}
