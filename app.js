/**
 * ESP32 Telematics GPS Tracker - Web Telematics Dashboard
 * Developed by Ajiputra-tech (Smart Telematics Engine)
 * Realtime Smooth Movement Engine (Lerp & Bearing Rotation) & Multi-Vehicle Fleet Management
 */

// ==========================================
// CONFIGURATION & GLOBAL STATE
// ==========================================
const MAP_INITIAL_CENTER = [-6.208800, 106.845600]; // Jakarta Default Center
const MAP_INITIAL_ZOOM = 16;

let map = null;
let currentTileLayer = null;
let activeDeviceMarker = null;
let routePolyline = null;
let routeCoordinates = [];

// Device & Fleet State Database
const fleetDevices = {
    "AJIPUTRA_TRACKER_01": {
        id: "AJIPUTRA_TRACKER_01",
        name: "Device Live: ESP32 Hardware",
        type: "motorcycle", // motorcycle, car, truck
        lat: -6.208800,
        lng: 106.845600,
        heading: 0,
        speed: 0.0,
        satellites: 0,
        hdop: 0.0,
        batteryVolt: 4.18,
        batteryPercent: 100,
        alt: 0,
        distanceTraveled: 0,
        maxSpeed: 0,
        history: []
    },
    "ESP32_TRACKER_02": {
        id: "ESP32_TRACKER_02",
        name: "Mobil Innova Zenix (Demo)",
        type: "car",
        lat: -6.212000,
        lng: 106.850000,
        heading: 120,
        speed: 0.0,
        satellites: 10,
        hdop: 1.1,
        batteryVolt: 3.95,
        batteryPercent: 82,
        alt: 22,
        distanceTraveled: 0,
        maxSpeed: 0,
        history: []
    },
    "ESP32_TRACKER_03": {
        id: "ESP32_TRACKER_03",
        name: "Truk Expedisi (Demo)",
        type: "truck",
        lat: -6.205000,
        lng: 106.840000,
        heading: 270,
        speed: 0.0,
        satellites: 14,
        hdop: 0.8,
        batteryVolt: 3.85,
        batteryPercent: 74,
        alt: 10,
        distanceTraveled: 0,
        maxSpeed: 0,
        history: []
    }
};

let activeDeviceId = "AJIPUTRA_TRACKER_01";
let isCameraLocked = true;
let isTrailVisible = true;
let isSimulating = false;
let simIntervalTimer = null;
let simStepIndex = 0;

// Simulation Preset Waypoints (City Drive Circuit)
const simWaypoints = [
    { lat: -6.208800, lng: 106.845600, speed: 25.0, heading: 45 },
    { lat: -6.207800, lng: 106.846600, speed: 38.5, heading: 45 },
    { lat: -6.206500, lng: 106.848000, speed: 45.0, heading: 55 },
    { lat: -6.205000, lng: 106.850000, speed: 52.0, heading: 90 },
    { lat: -6.205000, lng: 106.852500, speed: 60.0, heading: 90 },
    { lat: -6.206000, lng: 106.854500, speed: 42.0, heading: 135 },
    { lat: -6.208000, lng: 106.856000, speed: 35.0, heading: 160 },
    { lat: -6.210500, lng: 106.856000, speed: 40.0, heading: 180 },
    { lat: -6.213000, lng: 106.854000, speed: 48.0, heading: 220 },
    { lat: -6.214500, lng: 106.851000, speed: 30.0, heading: 270 },
    { lat: -6.214500, lng: 106.848000, speed: 15.0, heading: 270 },
    { lat: -6.212500, lng: 106.846000, speed: 28.0, heading: 315 },
    { lat: -6.208800, lng: 106.845600, speed: 0.0,  heading: 360 }
];

// Map Tile Layer Sources
const tileLayers = {
    dark: L.tileLayer('https://{s}.basemaps.cartocdn.com/dark_all/{z}/{x}/{y}{r}.png', {
        maxZoom: 19,
        attribution: '&copy; CartoDB &copy; OpenStreetMap'
    }),
    osm: L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
        maxZoom: 19,
        attribution: '&copy; OpenStreetMap contributors'
    }),
    satellite: L.tileLayer('https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/{z}/{y}/{x}', {
        maxZoom: 19,
        attribution: 'Tiles &copy; Esri'
    })
};

// ==========================================
// INITIALIZATION
// ==========================================
document.addEventListener('DOMContentLoaded', () => {
    initMap();
    initUIEventListeners();
    updateTelemetryUI(fleetDevices[activeDeviceId]);
    initLiveMqttConnection();

    // Ask browser geolocation for initial map centering near user
    if (navigator.geolocation) {
        navigator.geolocation.getCurrentPosition(
            (pos) => {
                const userLat = pos.coords.latitude;
                const userLng = pos.coords.longitude;
                console.log(`[Browser Geo] User position: ${userLat}, ${userLng}`);
                fleetDevices["AJIPUTRA_TRACKER_01"].lat = userLat;
                fleetDevices["AJIPUTRA_TRACKER_01"].lng = userLng;
                if (map) {
                    map.setView([userLat, userLng], 16);
                    createVehicleMarker(fleetDevices[activeDeviceId]);
                }
            },
            (err) => console.log("[Browser Geo] Geolocation info:", err.message),
            { timeout: 5000 }
        );
    }
});

// ==========================================
// REALTIME MQTT WEBSOCKETS LISTENER
// ==========================================
let mqttClient = null;

function initLiveMqttConnection() {
    console.log("[MQTT] Connecting to WSS MQTT Broker (broker.emqx.io)...");
    const statusText = document.getElementById('sysStatusText');
    const statusBadge = document.getElementById('sysStatusBadge');

    try {
        mqttClient = mqtt.connect('wss://broker.emqx.io:8084/mqtt', {
            clientId: 'ajiputra_dashboard_' + Math.random().toString(16).substring(2, 8),
            keepalive: 60,
            reconnectPeriod: 3000
        });

        mqttClient.on('connect', () => {
            console.log("[MQTT] Dashboard Connected to EMQX Cloud Broker!");
            if (statusText) statusText.innerText = "LIVE MQTT ONLINE";
            if (statusBadge) {
                statusBadge.classList.remove('offline');
                statusBadge.classList.add('online');
            }
            
            mqttClient.subscribe('telematics/esp32/tracker/data', (err) => {
                if (!err) {
                    console.log("[MQTT] Subscribed to topic: telematics/esp32/tracker/data");
                }
            });
        });

        mqttClient.on('message', (topic, message) => {
            try {
                const telemetry = JSON.parse(message.toString());
                console.log("[MQTT Live Telemetry Data]:", telemetry);
                handleLiveTelemetry(telemetry);
            } catch (e) {
                console.error("[MQTT] Telemetry JSON parse error:", e);
            }
        });

        mqttClient.on('error', (err) => {
            console.error("[MQTT Connection Error]:", err);
        });
    } catch (err) {
        console.error("[MQTT Init Failed]:", err);
    }
}

function handleLiveTelemetry(telemetry) {
    const devId = telemetry.device_id || "AJIPUTRA_TRACKER_01";
    
    if (!fleetDevices[devId]) {
        fleetDevices[devId] = {
            id: devId,
            name: "AJIPUTRA Live Hardware",
            type: telemetry.vehicle_type || "motorcycle",
            lat: 0, lng: 0, heading: 0, speed: 0,
            satellites: 0, hdop: 0, batteryVolt: 4.0, batteryPercent: 100,
            alt: 0, distanceTraveled: 0, maxSpeed: 0, history: []
        };
    }

    const device = fleetDevices[devId];
    
    // Extract location fields (filtered or raw)
    const loc = telemetry.location || {};
    const targetLat = loc.filtered_lat || loc.lat || device.lat;
    const targetLng = loc.filtered_lng || loc.lng || device.lng;
    const targetHeading = loc.heading || 0;
    const targetSpeed = loc.speed_kmh || 0;

    // Update telemetry properties
    device.lat = targetLat;
    device.lng = targetLng;
    device.heading = targetHeading;
    device.speed = targetSpeed;
    device.satellites = loc.satellites || 0;
    device.hdop = loc.hdop || 0;
    device.alt = loc.alt || 0;

    if (telemetry.battery) {
        device.batteryVolt = telemetry.battery.voltage || 4.2;
        device.batteryPercent = telemetry.battery.percentage || 100;
    }

    // Trigger smooth movement animation & pan camera if active device
    if (devId === activeDeviceId && loc.valid) {
        smoothMoveMarker(targetLat, targetLng, targetHeading, targetSpeed, 1400);
        updateTelemetryUI(device);
    }
}

function initMap() {
    // Create Leaflet Map Instance
    map = L.map('map', {
        center: MAP_INITIAL_CENTER,
        zoom: MAP_INITIAL_ZOOM,
        zoomControl: false
    });

    // Set Default Dark Tile Layer
    currentTileLayer = tileLayers.dark;
    currentTileLayer.addTo(map);

    // Reposition Zoom Controls to bottom right
    L.control.zoom({ position: 'bottomright' }).addTo(map);

    // Initialize Route Polyline Trail
    routePolyline = L.polyline([], {
        color: '#00f2fe',
        weight: 4,
        opacity: 0.85,
        lineCap: 'round',
        lineJoin: 'round'
    }).addTo(map);

    // Create Initial Vehicle Marker
    createVehicleMarker(fleetDevices[activeDeviceId]);
}

// ==========================================
// VEHICLE MARKER CREATION & ICON MANAGEMENT
// ==========================================
function getVehicleIconHtml(type) {
    let iconClass = "fa-motorcycle";
    if (type === "car") iconClass = "fa-car";
    if (type === "truck") iconClass = "fa-truck-monster";

    return `
        <div class="vehicle-marker-wrapper" id="markerWrapper">
            <div class="vehicle-bearing-arrow"></div>
            <div class="vehicle-marker-icon ${type}">
                <i class="fa-solid ${iconClass}"></i>
            </div>
        </div>
    `;
}

function createVehicleMarker(device) {
    const customIcon = L.divIcon({
        className: 'custom-div-icon',
        html: getVehicleIconHtml(device.type),
        iconSize: [48, 48],
        iconAnchor: [24, 24]
    });

    if (activeDeviceMarker) {
        map.removeLayer(activeDeviceMarker);
    }

    activeDeviceMarker = L.marker([device.lat, device.lng], { icon: customIcon }).addTo(map);
    applyMarkerRotation(device.heading);
}

function applyMarkerRotation(headingDeg) {
    const wrapper = document.getElementById('markerWrapper');
    if (wrapper) {
        wrapper.style.transform = `rotate(${headingDeg}deg)`;
    }
}

// ==========================================
// REALTIME SMOOTH MOVEMENT ENGINE (LERP)
// ==========================================

/**
 * Interpolates coordinate position and heading rotation smoothly over animation frame
 */
function smoothMoveMarker(targetLat, targetLng, targetHeading, targetSpeed, durationMs = 1500) {
    if (!activeDeviceMarker) return;

    const startPos = activeDeviceMarker.getLatLng();
    const startLat = startPos.lat;
    const startLng = startPos.lng;

    const device = fleetDevices[activeDeviceId];
    const startHeading = device.heading;
    
    // Normalize shortest angle rotation delta (-180 to +180)
    let headingDelta = (targetHeading - startHeading) % 360;
    if (headingDelta > 180) headingDelta -= 360;
    if (headingDelta < -180) headingDelta += 360;

    const startTime = performance.now();

    function animateFrame(currentTime) {
        const elapsed = currentTime - startTime;
        const progress = Math.min(elapsed / durationMs, 1.0);
        
        // Easing function (Ease-Out Quad)
        const easeProgress = 1 - (1 - progress) * (1 - progress);

        // Interpolate Lat & Lng
        const currentLat = startLat + (targetLat - startLat) * easeProgress;
        const currentLng = startLng + (targetLng - startLng) * easeProgress;
        activeDeviceMarker.setLatLng([currentLat, currentLng]);

        // Interpolate Heading
        const currentHeading = (startHeading + headingDelta * easeProgress + 360) % 360;
        applyMarkerRotation(currentHeading);

        // Pan Map Camera if lock enabled
        if (isCameraLocked) {
            map.panTo([currentLat, currentLng], { animate: false });
        }

        if (progress < 1.0) {
            requestAnimationFrame(animateFrame);
        } else {
            // Animation Finished -> Lock final state
            device.lat = targetLat;
            device.lng = targetLng;
            device.heading = targetHeading;
            device.speed = targetSpeed;
            
            // Add point to route polyline
            if (isTrailVisible) {
                routeCoordinates.push([targetLat, targetLng]);
                routePolyline.setLatLngs(routeCoordinates);
            }
        }
    }

    requestAnimationFrame(animateFrame);
}

// ==========================================
// TELEMETRY & UI UPDATE FUNCTIONS
// ==========================================
function updateTelemetryUI(device) {
    document.getElementById('activeDeviceTag').innerText = device.id;
    document.getElementById('speedDisplay').innerText = device.speed.toFixed(1);
    document.getElementById('speedBarFill').style.width = `${Math.min((device.speed / 120) * 100, 100)}%`;
    
    document.getElementById('headingDisplay').innerText = `${Math.round(device.heading)}° (${getCardinalDirection(device.heading)})`;
    document.getElementById('altitudeDisplay').innerText = `${device.alt} m`;
    
    document.getElementById('satellitesDisplay').innerText = device.satellites;
    document.getElementById('hdopDisplay').innerText = `HDOP: ${device.hdop}`;
    
    document.getElementById('batteryPercentDisplay').innerText = `${device.batteryPercent}%`;
    document.getElementById('batteryVoltDisplay').innerText = `${device.batteryVolt.toFixed(2)} V`;
    
    document.getElementById('latDisplay').innerText = device.lat.toFixed(6);
    document.getElementById('lngDisplay').innerText = device.lng.toFixed(6);
    
    const now = new Date();
    document.getElementById('timestampDisplay').innerText = now.toLocaleTimeString();

    document.getElementById('tripDistanceDisplay').innerText = `${device.distanceTraveled.toFixed(2)} km`;
    document.getElementById('tripMaxSpeedDisplay').innerText = `${device.maxSpeed.toFixed(1)} km/h`;
}

function getCardinalDirection(angle) {
    const directions = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW'];
    return directions[Math.round(angle / 45) % 8];
}

// ==========================================
// SIMULATOR BENCH ENGINE
// ==========================================
function startSimulation() {
    if (isSimulating) return;

    isSimulating = true;
    simStepIndex = 0;
    const btnSim = document.getElementById('btnSimToggle');
    btnSim.classList.add('active');
    btnSim.innerHTML = `<i class="fa-solid fa-pause"></i> Hentikan Simulasi`;

    simIntervalTimer = setInterval(() => {
        if (simStepIndex >= simWaypoints.length) {
            simStepIndex = 0; // Loop simulation
        }

        const point = simWaypoints[simStepIndex];
        const device = fleetDevices[activeDeviceId];

        // Update Max Speed & Distance
        if (point.speed > device.maxSpeed) device.maxSpeed = point.speed;
        device.distanceTraveled += (point.speed / 3600) * 2; // Approximate distance added in 2 seconds

        // Trigger Smooth Realtime Animation
        smoothMoveMarker(point.lat, point.lng, point.heading, point.speed, 1800);
        
        // Update Device Telemetry Data
        device.lat = point.lat;
        device.lng = point.lng;
        device.heading = point.heading;
        device.speed = point.speed;

        updateTelemetryUI(device);

        simStepIndex++;
    }, 2200);
}

function stopSimulation() {
    isSimulating = false;
    if (simIntervalTimer) clearInterval(simIntervalTimer);
    const btnSim = document.getElementById('btnSimToggle');
    btnSim.classList.remove('active');
    btnSim.innerHTML = `<i class="fa-solid fa-play"></i> Mulai Simulasi Melaju`;
}

function resetSimulationRoute() {
    stopSimulation();
    routeCoordinates = [];
    if (routePolyline) routePolyline.setLatLngs([]);
    
    const device = fleetDevices[activeDeviceId];
    device.distanceTraveled = 0;
    device.maxSpeed = 0;
    device.lat = MAP_INITIAL_CENTER[0];
    device.lng = MAP_INITIAL_CENTER[1];
    
    createVehicleMarker(device);
    map.setView(MAP_INITIAL_CENTER, MAP_INITIAL_ZOOM);
    updateTelemetryUI(device);
}

// ==========================================
// UI EVENT LISTENERS
// ==========================================
function initUIEventListeners() {
    // Multi Device Selector Change
    document.getElementById('deviceSelect').addEventListener('change', (e) => {
        activeDeviceId = e.target.value;
        const device = fleetDevices[activeDeviceId];
        
        // Sync vehicle type picker button
        document.querySelectorAll('.type-btn').forEach(btn => {
            btn.classList.toggle('active', btn.dataset.type === device.type);
        });

        createVehicleMarker(device);
        map.panTo([device.lat, device.lng]);
        updateTelemetryUI(device);
    });

    // Vehicle Type Picker (Motor, Mobil, Truk)
    document.querySelectorAll('.type-btn').forEach(btn => {
        btn.addEventListener('click', (e) => {
            const selectedType = e.currentTarget.dataset.type;
            document.querySelectorAll('.type-btn').forEach(b => b.classList.remove('active'));
            e.currentTarget.classList.add('active');

            const device = fleetDevices[activeDeviceId];
            device.type = selectedType;
            createVehicleMarker(device);
        });
    });

    // Map Layer Switcher Dropdown
    const btnTile = document.getElementById('btnTileLayer');
    const layerDropdown = document.getElementById('layerDropdown');
    
    btnTile.addEventListener('click', () => {
        layerDropdown.classList.toggle('show');
    });

    layerDropdown.querySelectorAll('button').forEach(btn => {
        btn.addEventListener('click', (e) => {
            const tileKey = e.target.dataset.tile;
            if (tileLayers[tileKey]) {
                map.removeLayer(currentTileLayer);
                currentTileLayer = tileLayers[tileKey];
                currentTileLayer.addTo(map);

                layerDropdown.querySelectorAll('button').forEach(b => b.classList.remove('active'));
                e.target.classList.add('active');
                layerDropdown.classList.remove('show');
            }
        });
    });

    // Camera Lock Toggle
    const btnFollow = document.getElementById('btnFollowVehicle');
    btnFollow.addEventListener('click', () => {
        isCameraLocked = !isCameraLocked;
        btnFollow.classList.toggle('active', isCameraLocked);
        if (isCameraLocked) {
            const device = fleetDevices[activeDeviceId];
            map.panTo([device.lat, device.lng]);
        }
    });

    // Route Trail Toggle
    const btnTrail = document.getElementById('btnToggleTrail');
    btnTrail.addEventListener('click', () => {
        isTrailVisible = !isTrailVisible;
        btnTrail.classList.toggle('active', isTrailVisible);
        if (!isTrailVisible) {
            routePolyline.setLatLngs([]);
        } else {
            routePolyline.setLatLngs(routeCoordinates);
        }
    });

    // Simulator Toggle Button
    document.getElementById('btnSimToggle').addEventListener('click', () => {
        if (isSimulating) {
            stopSimulation();
        } else {
            startSimulation();
        }
    });

    // Simulator Reset Button
    document.getElementById('btnSimReset').addEventListener('click', resetSimulationRoute);
}
