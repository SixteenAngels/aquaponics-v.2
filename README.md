# ESP32 Aquaponics Control System

Production-grade ESP-IDF firmware for an aquaponics monitoring and control system.

## Features

### Sensors (5 modules, 6 measurements)
- **DS18B20** - Water temperature
- **pH Sensor** - Water pH level (analog)
- **TDS/EC Sensor** - Nutrient concentration (analog)
- **Ultrasonic (JSN-SR04T)** - Water level
- **BME280** - Air temperature and humidity

### Actuators
- Water pump (motor) - Relay controlled
- Air pump - Relay controlled
- Grow light - Relay controlled
- Heater - Relay controlled
- Buzzer - GPIO controlled

### Control Features
- **Rules Engine** - Automatic control based on sensor readings
- **Scheduler** - Time-based pump and light control
- **Failsafe System** - Safety shutdown on critical conditions
- **Watchdog** - System monitoring and recovery

### Network
- WiFi AP mode (default) or Station mode
- Web interface for monitoring and control
- REST API for system state and control

## Hardware Requirements

- ESP32 development board
- Sensor modules (see sensor list above)
- Relay modules (4 relays)
- Buzzer
- Status LED (optional)

## Pin Configuration

See `main/pinmap.h` for complete pin mapping:
- DS18B20: GPIO 4
- pH Sensor: ADC1_CH6 (GPIO 34)
- TDS Sensor: ADC1_CH7 (GPIO 35)
- Ultrasonic: GPIO 18 (TRIG), GPIO 19 (ECHO)
- BME280: GPIO 21 (SDA), GPIO 22 (SCL)
- Relays: GPIO 2, 15, 16, 17
- Buzzer: GPIO 5
- Status LED: GPIO 25

## Building

1. Install ESP-IDF (v4.4 or later)
2. Set up ESP-IDF environment:
   ```bash
   . $HOME/esp/esp-idf/export.sh
   ```
3. Configure project:
   ```bash
   idf.py menuconfig
   ```
4. Build:
   ```bash
   idf.py build
   ```
5. Flash:
   ```bash
   idf.py flash monitor
   ```

## Configuration

Edit `main/config.h` to adjust:
- Sensor thresholds
- Control intervals
- WiFi settings
- Task priorities

## Web Interface

After flashing, the ESP32 will create a WiFi access point:
- **SSID**: `Aquaponics-AP`
- **Password**: `aquaponics123`
- **Web Interface**: http://192.168.4.1

The web interface provides:
- Real-time sensor readings
- Actuator control
- System status monitoring

## Safety Features

1. **Low Water Protection**: Pump automatically stops if water level is too low
2. **Sensor Timeout**: System enters failsafe mode if sensors stop responding
3. **Boot Safety**: All relays start in OFF state
4. **Watchdog**: Automatic reset on system freeze

## Project Structure

```
aquaponics-fw/
├── main/              # Main application
├── components/
│   ├── sensors/      # Sensor drivers
│   ├── actuators/    # Actuator control
│   ├── control/      # Control logic
│   ├── network/      # WiFi and web server
│   ├── storage/      # NVS and logging
│   └── system/       # System utilities
└── ui/               # Web interface files
```

## License

This project is provided as-is for educational and commercial use.

