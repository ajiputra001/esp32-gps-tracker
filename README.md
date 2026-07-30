# 📡 Ajiputra-tech | ESP32 + NEO-6M Smart GPS Tracker & Web Telematics Dashboard

Proyek sistem pelacak GPS pintar berbasis **ESP32 DevKit V1** dan modul GPS **NEO-6M** dikembangkan oleh **Ajiputra-tech**. Sistem ini dilengkapi dengan **FreeRTOS Dual-Core Multitasking**, **Filter Kalman 2D** untuk menghilangkan GPS drift/jitter saat berhenti, **Storage Buffer Offline Fail-Safe (LittleFS)**, **Hardware Watchdog (TWDT)**, dan **Web Telematics Dashboard** interaktif dengan animasi pergerakan mulus (*smooth movement & bearing rotation*) serta dukungan armada multi-kendaraan (Motor 🏍️, Mobil 🚗, Truk 🚚).

---

## 🛠️ 1. Skematik Wiring & Pinout Hardware

| Komponen | Pin ESP32 DevKit V1 | Pin Modul NEO-6M / Sensor | Catatan / Spesifikasi |
| :--- | :--- | :--- | :--- |
| **GPS NEO-6M** | **GPIO 16 (RX2)** | TX | Serial Hardware UART2 |
| **GPS NEO-6M** | **GPIO 17 (TX2)** | RX | Serial Hardware UART2 |
| **GPS NEO-6M** | **VCC 3.3V / 5V** | VCC | Catu daya 3.3V - 5V |
| **GPS NEO-6M** | **GND** | GND | Ground Bersama |
| **Indikator LED** | **GPIO 2** | Anoda (+) LED | Built-in Status LED (Pulsing Network Status) |
| **Sensor Baterai**| **GPIO 34 (ADC1_6)**| Output Pembagi Tegangan | R1 = 100kΩ, R2 = 27kΩ (0 - 15V Max) |
| **Sensor Getar** | **GPIO 33 (EXT0)** | Output SW-420 Motion | Wakeup interrupt dari mode Deep Sleep |

---

## ⚡ 2. Fitur Unggulan Firmware ESP32

1. **FreeRTOS Dual-Core Multitasking**:
   - **Core 1 (Task GPS)**: Polling NMEA high-speed 100Hz tanpa `delay()`.
   - **Core 0 (Task Telemetri & Network)**: Pengiriman MQTT JSON & Manajemen Konektivitas.
   - **Core 0 (Task Power & Watchdog)**: Monitoring voltase baterai dan Hardware TWDT feed.
2. **Dynamic Adaptive Reporting**:
   - **Melaju (> 2.5 km/jam)**: Upload data setiap 3 detik.
   - **Belok / Perubahan Arah (> 12°)**: Upload instan (*heading trigger*).
   - **Parkir / Diam**: Upload hemat daya setiap 60 detik.
3. **2D Kalman Filter Signal Smoothing**: Mencegah lonjakan koordinat (*GPS drift*) saat kendaraan berhenti di bawah gedung atau pepohonan rindang.
4. **Offline FIFO Flash Queue (LittleFS)**: Menyimpan hingga **5.000 titik lokasi** di memori internal ESP32 jika sinyal seluler/WiFi terputus, dan otomatis men-sync data saat online kembali.

---

## 🖥️ 3. Fitur Web Telematics Dashboard

- **Pergerakan Realtime Mulus (Google Maps Style)**: Menggunakan interpolasi *lerp easing* koordinat & rotasi azimuth kendaraan (360° heading) secara smooth.
- **Multi-Vehicle Support**: Ikon visual terpisah untuk 🏍️ **Motor**, 🚗 **Mobil**, dan 🚚 **Truk**.
- **Live Simulator Engine**: Built-in test bench di dashboard untuk mensimulasikan pergerakan melaju kendaraan secara realtime langsung di browser tanpa perlu menyambungkan hardware fisik.
- **Multi-Layer Map**: Dukungan layer peta CartoDB Dark, OpenStreetMap, dan Satellite Imagery via Leaflet.js.
- **Kartu Telemetri Lengkap**: Gauge kecepatan, kompas heading, voltase & persentase baterai, jumlah satelit & HDOP precision, total jarak tempuh (km), dan koordinat presisi.

---

## 🚀 4. Cara Penggunaan & Upload

### A. Upload Firmware ESP32 (PlatformIO)
1. Buka folder proyek ini di **VS Code + Extension PlatformIO**.
2. Hubungkan ESP32 DevKit V1 via kabel data USB Micro/Type-C.
3. Edit file `include/config.h` untuk menyesuaikan SSID WiFi & Broker MQTT Anda.
4. Klik tombol **Build & Upload** di PlatformIO (`Ctrl+Alt+U`).

### B. Membuka Web Telematics Dashboard
1. Buka file `web/index.html` menggunakan browser modern (Chrome / Edge / Firefox).
2. Anda dapat langsung mengklik tombol **"Mulai Simulasi Melaju"** untuk menguji pergerakan realtime, rotasi ikon kendaraan, dan gauge telemetri secara langsung.

---

## 📜 Struktur Proyek Complete

```
ESP32+Neo 6/
├── platformio.ini               # Konfigurasi PlatformIO
├── include/
│   ├── config.h                 # Pinout, interval, & konstanta
│   ├── GPSManager.h             # TinyGPS++ & Filter Kalman 2D
│   ├── StorageManager.h         # Storage LittleFS Offline Buffer
│   ├── NetworkManager.h         # WiFi AP/STA, MQTT Client, Web Server
│   └── PowerManager.h           # Baterai ADC, Watchdog TWDT & Sleep
├── src/
│   ├── main.cpp                 # Entry point FreeRTOS setup & tasks
│   ├── GPSManager.cpp           # Implementasi GPS & Filtering
│   ├── StorageManager.cpp       # Implementasi Flash queue
│   ├── NetworkManager.cpp       # Implementasi Network Sync
│   └── PowerManager.cpp         # Implementasi Power & Watchdog
├── web/
│   ├── index.html               # UI Dashboard Pelacak GPS
│   ├── styles.css               # Styling Glassmorphism Dark Theme
│   └── app.js                   # Engine Smooth Movement & Simulator
└── README.md                    # Dokumentasi Wiring & Fitur
```
