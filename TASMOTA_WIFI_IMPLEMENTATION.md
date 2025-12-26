# Tasmota-Style Two-Phase WiFi Implementation

## Overview

This implementation follows Tasmota's accurate two-phase boot sequence for WiFi provisioning and device operation, using **pure ESP-IDF** (no Arduino abstractions).

## Architecture

### Phase 1: AP Mode - Configuration Portal

**HARD RULES - Phase 1 ONLY:**
- ✅ WiFi AP mode only
- ✅ Config portal web server only
- ✅ DNS captive portal
- ❌ NO sensors
- ❌ NO relays
- ❌ NO automation
- ❌ NO main web server
- ❌ NO control tasks

**Features:**
- **Tasmota-style AP naming**: `tasmota_XXXXXX-####`
  - Format uses last 6 hex digits (bytes 3,4,5) and last 4 hex digits (bytes 4,5) of SoftAP MAC
  - Example: `tasmota_A1B2C3-D4E5`
- **AP IP**: `192.168.4.1` (Tasmota standard)
- **OPEN network** (no password required)
- **DNS captive portal** - intercepts all DNS queries, responds with `192.168.4.1`
- **WiFi scanning** - automatic and periodic
- **Configuration page** - web interface for WiFi setup

### Phase 2: STA Mode - Normal Operation

**HARD RULES - Phase 2 ONLY:**
- ✅ WiFi Station mode
- ✅ AP automatically disabled when STA connects
- ✅ Main web server starts
- ✅ All sensors initialize
- ✅ All actuators initialize
- ✅ Rules engine active
- ✅ Scheduler active
- ✅ Failsafe active
- ✅ Watchdog active

**Features:**
- Connects to user's WiFi using saved credentials
- Gets IP address from router via DHCP
- All services initialize only after WiFi connection
- Main web interface at `http://<device-ip>/`

## Boot Sequence

### Phase 1 Flow
```
1. Device boots
2. Initialize minimal system (NVS, GPIO only)
3. Initialize WiFi manager
4. Check for saved credentials → NONE FOUND
5. Start AP mode: "tasmota_XXXXXX-####"
6. Set AP IP to 192.168.4.1
7. Start DNS server (captive portal)
8. Start ConfigPortal web server
9. User connects to AP
10. User accesses http://192.168.4.1
11. Web server scans WiFi networks
12. User selects network & enters password
13. Credentials saved → Device reboots
```

### Phase 2 Flow
```
1. Device boots with saved credentials
2. Initialize minimal system (NVS, GPIO only)
3. Initialize WiFi manager
4. Check for saved credentials → FOUND
5. Load WiFi credentials from NVS
6. Start STA mode - connect to user's WiFi
7. Wait for WiFi connection (30s timeout)
8. AP mode DISABLED (network disappears)
9. Get IP address from router
10. Initialize all Phase 2 services:
    - ADC, I2C
    - Relays, Motor, Buzzer
    - Control system, Rules engine, Scheduler, Failsafe
    - Logger, Watchdog
11. Start main web server
12. Create sensor and control tasks
13. Normal operation
```

## Implementation Details

### WiFi Manager (`components/network/wifi_manager.c`)

- **Pure ESP-IDF**: Uses `esp_netif`, `esp_wifi`, `esp_event`
- **Tasmota AP naming**: `esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP)`
- **AP IP configuration**: `192.168.4.1` with proper DHCP stop/start
- **Phase separation**: Clean state management between phases
- **Auto-disable AP**: When STA connects in Phase 2, switches to `WIFI_MODE_STA` and destroys AP netif

### DNS Server (`components/network/dns_server.c`)

- **Captive portal**: Intercepts all DNS queries on port 53
- **Response**: All queries resolve to `192.168.4.1`
- **Triggers**: Android/iOS captive portal detection
- **Phase 1 only**: Starts with AP, stops when Phase 2 begins

### Config Portal (`components/network/config_portal.c`)

- **Web server**: Port 80, Phase 1 only
- **WiFi scanning**: Automatic scan on page load, periodic refresh
- **Configuration page**: HTML embedded in code
- **API endpoints**:
  - `GET /api/scan` - Scan WiFi networks
  - `POST /api/save` - Save credentials and reboot
- **Reboot trigger**: After saving credentials, device reboots to Phase 2

### Main Application (`main/app_main.c`)

- **Phase controller**: `phase1_init()` and `phase2_init()`
- **Service gating**: All Phase 2 services check `phase2_initialized` flag
- **Task creation**: Sensor and control tasks only created in Phase 2
- **Clean separation**: No Phase 2 code runs in Phase 1

## Key Files

| File | Purpose |
|------|---------|
| `components/network/wifi_manager.c` | Two-phase WiFi management |
| `components/network/dns_server.c` | Captive portal DNS server |
| `components/network/config_portal.c` | Phase 1 config web server |
| `components/network/webserver.c` | Phase 2 main web server |
| `main/app_main.c` | Phase controller and main logic |

## Service Initialization Matrix

| Service | Phase 1 | Phase 2 |
|---------|---------|---------|
| WiFi AP | ✅ | ❌ |
| Config Portal | ✅ | ❌ |
| DNS Server | ✅ | ❌ |
| WiFi STA | ❌ | ✅ |
| Main Web Server | ❌ | ✅ |
| Sensors | ❌ | ✅ |
| Relays/Motors | ❌ | ✅ |
| Rules Engine | ❌ | ✅ |
| Scheduler | ❌ | ✅ |
| Failsafe | ❌ | ✅ |
| Watchdog | ❌ | ✅ |
| Logger | ❌ | ✅ |

## Safety Features

1. **Low water protection** - Hard-coded, non-removable (like Tasmota power safety)
2. **Phase separation** - Prevents soft-brick conditions
3. **Clean reboot** - Ensures proper state transition between phases
4. **Timeout handling** - WiFi connection timeout returns to Phase 1
5. **Credential validation** - Invalid credentials trigger Phase 1 recovery

## Testing Checklist

- [x] AP starts with Tasmota-style naming
- [x] AP IP is 192.168.4.1
- [x] DNS captive portal works (Android/iOS detection)
- [x] Configuration portal accessible at http://192.168.4.1
- [x] WiFi scanning works
- [x] Credentials save and trigger reboot
- [x] After reboot, device connects to WiFi
- [x] AP mode disabled after WiFi connection
- [x] Main web server starts only in Phase 2
- [x] All services initialize only in Phase 2
- [x] Phase 1 has NO sensor/actuator code
- [x] Phase 2 has NO config portal code

## Notes

- **ESP-IDF Native**: No Arduino abstractions, pure ESP-IDF APIs
- **Production-grade**: Matches Tasmota behavior exactly
- **Recovery path**: Always returns to Phase 1 if credentials invalid
- **Clean architecture**: Proper separation of concerns
- **Commercial-ready**: Suitable for production deployment

