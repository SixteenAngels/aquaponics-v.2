/**
 * @file config.h
 * @brief System configuration parameters
 */

#ifndef CONFIG_H
#define CONFIG_H

// Sensor reading intervals (ms)
#define SENSOR_READ_INTERVAL_MS       2000   // 2 seconds
#define WATER_LEVEL_READ_INTERVAL_MS  1000   // 1 second (more frequent for control)

// Sensor thresholds
#define PH_MIN                        6.0f
#define PH_MAX                        7.5f
#define TDS_MIN                       400.0f
#define TDS_MAX                       1200.0f
#define TURBIDITY_MIN                 0.0f   // NTU (Nephelometric Turbidity Units)
#define TURBIDITY_MAX                 50.0f  // NTU (typical for clear water)
#define DO_MIN                        5.0f   // mg/L (minimum for fish health)
#define DO_MAX                        12.0f  // mg/L (saturation at typical conditions)
#define EC_MIN                        400.0f // µS/cm
#define EC_MAX                        2000.0f // µS/cm (typical for aquaponics)
#define WATER_TEMP_MIN                20.0f  // Celsius
#define WATER_TEMP_MAX                28.0f  // Celsius
#define AIR_TEMP_MIN                  18.0f  // Celsius
#define AIR_TEMP_MAX                  30.0f  // Celsius
#define AIR_HUMIDITY_MIN              40.0f  // %
#define AIR_HUMIDITY_MAX              70.0f  // %

// Water level thresholds (cm)
#define WATER_LEVEL_MIN               10.0f  // Minimum safe water level
#define WATER_LEVEL_MAX               50.0f  // Maximum water level
#define WATER_LEVEL_LOW_ALERT         15.0f  // Low water alert threshold

// Control parameters
#define PUMP_RUN_TIME_MS              30000  // 30 seconds pump run time
#define PUMP_IDLE_TIME_MS             300000 // 5 minutes idle time
#define LIGHT_ON_HOUR                 6      // 6 AM
#define LIGHT_OFF_HOUR                22     // 10 PM

// Sensor timeout (ms)
#define SENSOR_TIMEOUT_MS             5000   // 5 seconds timeout

// WiFi configuration
#define WIFI_SSID_MAX_LEN             32
#define WIFI_PASSWORD_MAX_LEN         64
#define WIFI_AP_SSID                  "Aquaponics-AP"
#define WIFI_AP_PASSWORD              "aquaponics123"
#define WIFI_AP_CHANNEL               1
#define WIFI_MAX_STA_CONN             4

// Web server
#define WEB_SERVER_PORT               80
#define WEBSOCKET_PORT                81

// Task priorities (higher = more important)
#define TASK_PRIORITY_WATCHDOG        10
#define TASK_PRIORITY_CONTROL         8
#define TASK_PRIORITY_SENSOR          6
#define TASK_PRIORITY_RELAY           5
#define TASK_PRIORITY_WEB             4
#define TASK_PRIORITY_LOGGER          3

// Task stack sizes
#define TASK_STACK_SIZE_SMALL         2048
#define TASK_STACK_SIZE_MEDIUM        4096
#define TASK_STACK_SIZE_LARGE         8192

// Watchdog timeout (seconds)
#define WATCHDOG_TIMEOUT_S            30

// NVS namespace
#define NVS_NAMESPACE                 "aquaponics"

#endif // CONFIG_H

