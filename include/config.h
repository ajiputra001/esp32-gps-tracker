#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// HARDWARE PINOUT CONFIGURATION
// ==========================================
#define GPS_RX_PIN          16      // Connect to Neo-6M TX
#define GPS_TX_PIN          17      // Connect to Neo-6M RX
#define GPS_BAUD_RATE       9600    // Default Neo-6M Baud Rate

#define STATUS_LED_PIN      2       // Built-in ESP32 LED (GPIO2)
#define BATTERY_ADC_PIN     34      // ADC Pin for Voltage Divider (0-3.3V)
#define MOTION_SENSOR_PIN   33      // Optional SW-420 Vibration Sensor / Wakeup

// Battery Voltage Divider Resistors (in Ohms) e.g., 100k & 27k for max ~15V sensing
#define R1_DIVIDER          100000.0f
#define R2_DIVIDER          27000.0f
#define ADC_REF_VOLTAGE     3.3f
#define ADC_RESOLUTION      4095.0f

// ==========================================
// TELEMETRY & ADAPTIVE REPORTING SETTINGS
// ==========================================
#define DEVELOPER_NAME      "Ajiputra-tech"
#define DEVICE_ID           "AJIPUTRA_TRACKER_01"
#define VEHICLE_TYPE        "motorcycle" // "motorcycle", "car", "truck"

// Dynamic Reporting Intervals (in milliseconds)
#define INTERVAL_MOVING_MS  3000    // When moving (> 3 km/h)
#define INTERVAL_STATIONARY_MS 60000 // When parked/stationary
#define HEADING_CHANGE_TRIGGER_DEG 12.0f // Force telemetry send if turn > 12 degrees

// Speed thresholds (in km/h)
#define SPEED_STATIONARY_KMH 2.5f

// ==========================================
// STORAGE & OFFLINE BUFFERING
// ==========================================
#define MAX_OFFLINE_RECORDS 5000
#define BUFFER_FILE_PATH    "/gps_offline.json"

// ==========================================
// KALMAN FILTER PARAMETERS (2D POSITION)
// ==========================================
#define KALMAN_Q_PROCESS    0.00001f // Process Noise Covariance
#define KALMAN_R_MEASURE    0.001f   // Measurement Noise Covariance
#define MAX_ALLOWED_HDOP    4.0f     // Filter out points with bad GPS precision

// ==========================================
// NETWORK & MQTT CONFIGURATION
// ==========================================
#define WIFI_SSID           "Redmi Note 14"
#define WIFI_PASSWORD       "123456789"

#define MQTT_SERVER         "broker.emqx.io" // Public test broker or private server
#define MQTT_PORT           1883
#define MQTT_TOPIC_TELEMETRY "telematics/esp32/tracker/data"
#define MQTT_TOPIC_STATUS    "telematics/esp32/tracker/status"
#define MQTT_USER           ""
#define MQTT_PASS           ""

// Web Portal AP Configuration
#define AP_SSID             "ESP32-GPS-SETUP"
#define AP_PASS             "12345678"

#endif // CONFIG_H
