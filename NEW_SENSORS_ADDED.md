# New Sensors Added to Aquaponics System

## Overview

Three new water quality sensors have been added to the aquaponics monitoring system:
1. **Turbidity Sensor** - Measures water cloudiness/suspended particles
2. **Dissolved Oxygen (DO) Sensor** - Monitors oxygen levels for aquatic life
3. **Electrical Conductivity (EC) Sensor** - Measures water salinity/ion concentration

## Sensor Details

### 1. Turbidity Sensor
- **Type**: Analog (ADC)
- **Pin**: GPIO 32 (ADC1_CH4)
- **Units**: NTU (Nephelometric Turbidity Units)
- **Range**: 0-4000 NTU (typical for aquaponics: 0-50 NTU)
- **Purpose**: Detects cloudiness or suspended particles in water
- **Component**: `components/sensors/turbidity/`

### 2. Dissolved Oxygen (DO) Sensor
- **Type**: Analog (ADC)
- **Pin**: GPIO 33 (ADC1_CH5)
- **Units**: mg/L (milligrams per liter) and % saturation
- **Range**: 0-20 mg/L typical
- **Purpose**: Monitors oxygen levels critical for fish health
- **Temperature Compensation**: Yes (uses water temperature)
- **Component**: `components/sensors/dissolved_oxygen/`

### 3. Electrical Conductivity (EC) Sensor
- **Type**: Analog (ADC)
- **Pin**: GPIO 36 (ADC1_CH0, VP)
- **Units**: µS/cm (microsiemens per centimeter)
- **Range**: 0-20000 µS/cm (typical for aquaponics: 400-2000 µS/cm)
- **Purpose**: Measures water salinity or ion concentration
- **Temperature Compensation**: Yes (uses water temperature)
- **TDS Equivalent**: Automatically calculated (TDS ≈ EC × 0.64)
- **Component**: `components/sensors/ec_sensor/`

## Pin Configuration

Updated in `main/pinmap.h`:
```c
#define TURBIDITY_SENSOR_PIN  GPIO_NUM_32   // ADC1_CH4
#define DO_SENSOR_PIN         GPIO_NUM_33   // ADC1_CH5
#define EC_SENSOR_PIN         GPIO_NUM_36   // ADC1_CH0 (VP)
```

## Configuration Thresholds

Updated in `main/config.h`:
```c
#define TURBIDITY_MIN         0.0f   // NTU
#define TURBIDITY_MAX         50.0f  // NTU (typical for clear water)
#define DO_MIN                5.0f   // mg/L (minimum for fish health)
#define DO_MAX                12.0f  // mg/L (saturation at typical conditions)
#define EC_MIN                400.0f // µS/cm
#define EC_MAX                2000.0f // µS/cm (typical for aquaponics)
```

## Data Structure Updates

Updated `components/control/control.h`:
```c
typedef struct {
    float water_temp;      // Water temperature (Celsius)
    float ph;              // pH value
    float tds;             // TDS (ppm)
    float turbidity;       // Turbidity (NTU) - NEW
    float do_mg_l;         // Dissolved Oxygen (mg/L) - NEW
    float do_percent;      // Dissolved Oxygen (% saturation) - NEW
    float ec;              // Electrical Conductivity (µS/cm) - NEW
    float water_level;     // Water level (cm)
    float air_temp;        // Air temperature (Celsius)
    float air_humidity;    // Air humidity (%)
    bool sensors_valid;    // True if all sensors are valid
    uint32_t timestamp;    // Timestamp of reading
} sensor_data_t;
```

## Control Rules

Updated `components/control/rules_engine.c` with new rules:

1. **Turbidity Rule**: Warns if turbidity exceeds maximum threshold (indicates water quality issues)
2. **Dissolved Oxygen Rule**: 
   - **CRITICAL**: Logs error if DO < minimum (critical for fish health)
   - Ensures air pump should be running when DO is low
3. **EC Rule**: Warns if EC is out of range (indicates salinity/nutrient issues)

## Integration Points

### 1. Sensor Initialization
- All sensors initialized in `sensor_task()` in `main/app_main.c`
- ADC channels configured in `system_init_adc()` in `main/system_init.c`

### 2. Sensor Reading
- All sensors read in the main sensor loop in `sensor_task()`
- Readings stored in `sensor_data` structure
- Temperature compensation applied for DO and EC sensors

### 3. Web Interface
- New sensor cards added to `ui/web_files/index.html`
- JavaScript updated in `ui/web_files/app.js` to display new values
- Real-time updates every 2 seconds

### 4. API
- Web server API updated in `components/network/webserver.c`
- JSON response includes all new sensor values
- Buffer size increased to 1024 bytes to accommodate new data

### 5. Logging
- Logger updated in `components/storage/logger.c`
- All new sensor values included in log output

## Sensor Calibration

All sensors support calibration:
- **Turbidity**: `turbidity_sensor_calibrate(known_ntu, adc_value)`
- **DO**: `do_sensor_calibrate(known_do_mg_l, adc_value, temperature)`
- **EC**: `ec_sensor_calibrate(known_ec, adc_value, temperature)`

## Files Modified/Created

### New Files
- `components/sensors/turbidity/turbidity.h`
- `components/sensors/turbidity/turbidity.c`
- `components/sensors/turbidity/CMakeLists.txt`
- `components/sensors/dissolved_oxygen/do_sensor.h`
- `components/sensors/dissolved_oxygen/do_sensor.c`
- `components/sensors/dissolved_oxygen/CMakeLists.txt`
- `components/sensors/ec_sensor/ec_sensor.h`
- `components/sensors/ec_sensor/ec_sensor.c`
- `components/sensors/ec_sensor/CMakeLists.txt`

### Modified Files
- `main/pinmap.h` - Added pin definitions
- `main/config.h` - Added thresholds
- `main/system_init.c` - Added ADC channel configuration
- `main/app_main.c` - Added sensor initialization and reading
- `components/control/control.h` - Updated data structure
- `components/control/rules_engine.c` - Added new rules
- `components/network/webserver.c` - Updated API response
- `components/storage/logger.c` - Updated log format
- `ui/web_files/index.html` - Added sensor display cards
- `ui/web_files/app.js` - Added sensor value updates

## Testing Checklist

- [ ] Verify turbidity sensor reads correctly
- [ ] Verify DO sensor reads correctly with temperature compensation
- [ ] Verify EC sensor reads correctly with temperature compensation
- [ ] Check web interface displays all new sensors
- [ ] Verify API returns all new sensor values
- [ ] Test control rules trigger correctly
- [ ] Calibrate sensors with known reference values
- [ ] Verify logging includes all new sensor data

## Notes

- All sensors use ADC1 with 12-bit resolution and 11dB attenuation
- Temperature compensation is critical for accurate DO and EC readings
- DO sensor requires water temperature for accurate readings
- EC sensor automatically calculates TDS equivalent
- All sensors support multi-sample averaging for noise reduction
- Sensor readings are validated and clamped to reasonable ranges

