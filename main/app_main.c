/**
 * @file app_main.c
 * @brief Main application entry point - Tasmota-style two-phase boot
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_system.h"

#include "system_init.h"
#include "pinmap.h"
#include "config.h"

// Network (Phase 1 & 2)
#include "wifi_manager.h"
#include "dns_server.h"
#include "config_portal.h"
#include "webserver.h"

// Sensors (Phase 2 only)
#include "ds18b20.h"
#include "ph.h"
#include "tds.h"
#include "turbidity.h"
#include "do_sensor.h"
#include "ec_sensor.h"
#include "ultrasonic.h"
#include "bme280.h"

// Actuators (Phase 2 only)
#include "relay.h"
#include "motor.h"
#include "buzzer.h"

// Control (Phase 2 only)
#include "control.h"
#include "rules_engine.h"
#include "scheduler.h"
#include "failsafe.h"

// Storage (Phase 2 only)
#include "logger.h"

// System (Phase 2 only)
#include "watchdog.h"

static const char *TAG = "APP_MAIN";

// Global sensor data (Phase 2 only)
static sensor_data_t sensor_data = {0};

// Phase 2 initialization flag
static bool phase2_initialized = false;

// ============================================================================
// PHASE 1: AP MODE - CONFIGURATION PORTAL ONLY
// ============================================================================

static void phase1_init(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "PHASE 1: AP MODE - CONFIGURATION PORTAL");
    ESP_LOGI(TAG, "========================================");

    // Initialize minimal system (GPIO, NVS only)
    ESP_ERROR_CHECK(system_init_nvs());
    ESP_ERROR_CHECK(system_init_gpio());

    // Initialize WiFi manager
    ESP_ERROR_CHECK(wifi_manager_init());

    // Check for saved credentials
    if (wifi_manager_has_credentials()) {
        ESP_LOGI(TAG, "Saved credentials found - will proceed to Phase 2");
        return;
    }

    // No credentials - start Phase 1 (AP mode)
    ESP_LOGI(TAG, "No saved credentials - starting Phase 1 (AP mode)");

    // Start WiFi AP
    ESP_ERROR_CHECK(wifi_manager_start_phase1());

    // Start DNS server for captive portal
    ESP_ERROR_CHECK(dns_server_start());

    // Start config portal web server
    ESP_ERROR_CHECK(config_portal_init());
    ESP_ERROR_CHECK(config_portal_start());

    // Get AP SSID for logging
    char ap_ssid[32];
    wifi_manager_get_ap_ssid(ap_ssid, sizeof(ap_ssid));
    ESP_LOGI(TAG, "Phase 1 ready:");
    ESP_LOGI(TAG, "  - AP SSID: %s", ap_ssid);
    ESP_LOGI(TAG, "  - AP IP: 192.168.4.1");
    ESP_LOGI(TAG, "  - Config portal: http://192.168.4.1");
    ESP_LOGI(TAG, "  - Connect to AP and configure WiFi");
}

// ============================================================================
// PHASE 2: STA MODE - NORMAL OPERATION
// ============================================================================

static void phase2_init(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "PHASE 2: STA MODE - NORMAL OPERATION");
    ESP_LOGI(TAG, "========================================");

    // Load WiFi credentials
    char ssid[64] = {0};
    char password[64] = {0};
    
    if (wifi_manager_load_credentials(ssid, password) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to load WiFi credentials - rebooting to Phase 1");
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
        return;
    }

    ESP_LOGI(TAG, "Connecting to WiFi: %s", ssid);

    // Start Phase 2 (STA mode)
    ESP_ERROR_CHECK(wifi_manager_start_phase2(ssid, password));

    // Wait for WiFi connection (with timeout)
    int timeout = 30; // 30 seconds
    while (!wifi_manager_is_connected() && timeout > 0) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        timeout--;
        ESP_LOGI(TAG, "Waiting for WiFi connection... (%d)", timeout);
    }

    if (!wifi_manager_is_connected()) {
        ESP_LOGE(TAG, "WiFi connection timeout - rebooting to Phase 1");
        wifi_manager_clear_credentials();
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
        return;
    }

    // Get IP address
    char ip_str[16];
    wifi_manager_get_ip(ip_str, sizeof(ip_str));
    ESP_LOGI(TAG, "WiFi connected! IP: %s", ip_str);

    // Now initialize all Phase 2 services
    ESP_LOGI(TAG, "Initializing Phase 2 services...");

    // Initialize system components
    ESP_ERROR_CHECK(system_init_adc());
    ESP_ERROR_CHECK(system_init_i2c());

    // Initialize actuators
    ESP_ERROR_CHECK(relay_init());
    ESP_ERROR_CHECK(motor_init());
    ESP_ERROR_CHECK(buzzer_init());

    // Initialize control system
    ESP_ERROR_CHECK(control_init());
    ESP_ERROR_CHECK(scheduler_init());
    ESP_ERROR_CHECK(failsafe_init());

    // Initialize storage
    ESP_ERROR_CHECK(logger_init());

    // Initialize watchdog
    ESP_ERROR_CHECK(watchdog_init());

    // Start main web server (Phase 2 only)
    ESP_ERROR_CHECK(webserver_start());

    ESP_LOGI(TAG, "Phase 2 initialized - all services active");
    ESP_LOGI(TAG, "Main web interface: http://%s", ip_str);

    phase2_initialized = true;
}

// ============================================================================
// PHASE 2 TASKS (Only run in Phase 2)
// ============================================================================

// Task: Sensor reading (Phase 2 only)
static void sensor_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Sensor task started");

    // Initialize sensors
    ds18b20_init(DS18B20_PIN);
    ph_sensor_init(PH_ADC_CHANNEL);
    tds_sensor_init(TDS_ADC_CHANNEL);
    turbidity_sensor_init(TURBIDITY_ADC_CHANNEL);
    do_sensor_init(DO_ADC_CHANNEL);
    ec_sensor_init(EC_ADC_CHANNEL);
    ultrasonic_init(ULTRASONIC_TRIG_PIN, ULTRASONIC_ECHO_PIN, 400.0f);
    ultrasonic_set_sensor_height(50.0f);
    bme280_init(I2C_MASTER_NUM, 0x76); // Try 0x77 if 0x76 doesn't work

    while (1) {
        // Only run if Phase 2 is initialized
        if (!phase2_initialized) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        bool all_valid = true;

        // Read DS18B20 (water temperature)
        if (ds18b20_read_temperature(&sensor_data.water_temp) != ESP_OK) {
            all_valid = false;
            ESP_LOGW(TAG, "DS18B20 read failed");
        }

        // Read pH sensor
        if (ph_sensor_read(&sensor_data.ph) != ESP_OK) {
            all_valid = false;
            ESP_LOGW(TAG, "pH sensor read failed");
        }

        // Read TDS sensor
        if (tds_sensor_read(&sensor_data.tds, sensor_data.water_temp) != ESP_OK) {
            all_valid = false;
            ESP_LOGW(TAG, "TDS sensor read failed");
        }

        // Read turbidity sensor
        if (turbidity_sensor_read(&sensor_data.turbidity) != ESP_OK) {
            all_valid = false;
            ESP_LOGW(TAG, "Turbidity sensor read failed");
        }

        // Read dissolved oxygen sensor
        if (do_sensor_read(&sensor_data.do_mg_l, sensor_data.water_temp) != ESP_OK) {
            all_valid = false;
            ESP_LOGW(TAG, "DO sensor read failed");
        } else {
            // Get DO percentage from sensor reading
            do_reading_t do_reading;
            if (do_sensor_get_reading(&do_reading) == ESP_OK) {
                sensor_data.do_percent = do_reading.do_percent;
            }
        }

        // Read EC sensor
        if (ec_sensor_read(&sensor_data.ec, sensor_data.water_temp) != ESP_OK) {
            all_valid = false;
            ESP_LOGW(TAG, "EC sensor read failed");
        }

        // Read ultrasonic (water level)
        float distance;
        if (ultrasonic_read_distance(&distance) == ESP_OK) {
            float sensor_height = 50.0f;
            ultrasonic_calculate_water_level(sensor_height, distance, &sensor_data.water_level);
        } else {
            all_valid = false;
            ESP_LOGW(TAG, "Ultrasonic sensor read failed");
        }

        // Read BME280 (air temperature and humidity)
        bme280_reading_t env_reading;
        if (bme280_read(&env_reading) == ESP_OK) {
            sensor_data.air_temp = env_reading.temperature;
            sensor_data.air_humidity = env_reading.humidity;
        } else {
            all_valid = false;
            ESP_LOGW(TAG, "BME280 read failed");
        }

        sensor_data.sensors_valid = all_valid;
        sensor_data.timestamp = esp_timer_get_time() / 1000;

        // Update control system
        control_update_sensors(&sensor_data);
        failsafe_update_sensor_timestamp();

        // Log sensor data
        logger_log_sensor_data(&sensor_data);

        // Feed watchdog
        watchdog_feed();

        vTaskDelay(pdMS_TO_TICKS(SENSOR_READ_INTERVAL_MS));
    }
}

// Task: Control system (Phase 2 only)
static void control_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Control task started");

    while (1) {
        // Only run if Phase 2 is initialized
        if (!phase2_initialized) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        // Get latest sensor data
        sensor_data_t *data = &sensor_data;

        // Check failsafe conditions
        failsafe_check(data);

        // Only run control if failsafe is not active
        if (!failsafe_is_active()) {
            // Evaluate rules
            rules_engine_evaluate(data);

            // Update scheduler
            scheduler_update(data);
        }

        watchdog_feed();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// ============================================================================
// MAIN APPLICATION
// ============================================================================

void app_main(void)
{
    ESP_LOGI(TAG, "=== Aquaponics System Starting ===");
    ESP_LOGI(TAG, "ESP-IDF Version: %s", esp_get_idf_version());

    // Phase 1: Initialize and check for credentials
    phase1_init();

    // Check if we should proceed to Phase 2
    if (wifi_manager_has_credentials()) {
        // Phase 2: Normal operation
        phase2_init();

        // Create Phase 2 tasks
        xTaskCreatePinnedToCore(
            sensor_task,
            "sensor_task",
            TASK_STACK_SIZE_LARGE,
            NULL,
            TASK_PRIORITY_SENSOR,
            NULL,
            1  // Core 1
        );

        xTaskCreatePinnedToCore(
            control_task,
            "control_task",
            TASK_STACK_SIZE_MEDIUM,
            NULL,
            TASK_PRIORITY_CONTROL,
            NULL,
            0  // Core 0
        );

        ESP_LOGI(TAG, "=== System Running (Phase 2) ===");
    } else {
        ESP_LOGI(TAG, "=== System Running (Phase 1 - Config Portal) ===");
        ESP_LOGI(TAG, "Waiting for WiFi configuration...");
    }

    // Status LED blink (both phases)
    gpio_set_direction(LED_STATUS_PIN, GPIO_MODE_OUTPUT);
    while (1) {
        gpio_set_level(LED_STATUS_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(phase2_initialized ? 500 : 200)); // Faster blink in Phase 1
        gpio_set_level(LED_STATUS_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(phase2_initialized ? 500 : 200));
        
        if (phase2_initialized) {
            watchdog_feed();
        }
    }
}
