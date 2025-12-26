/**
 * @file rules_engine.c
 * @brief Rules engine for automatic control
 */

#include "rules_engine.h"
#include "control.h"
#include "relay.h"
#include "motor.h"
#include "buzzer.h"
#include "config.h"
#include "esp_log.h"
#include "esp_err.h"

static const char *TAG = "RULES_ENGINE";

esp_err_t rules_engine_evaluate(sensor_data_t *sensors)
{
    if (sensors == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Rule 1: Low water level → pump OFF + buzzer + alert
    if (sensors->water_level < WATER_LEVEL_LOW_ALERT) {
        ESP_LOGW(TAG, "LOW WATER ALERT: %.2f cm", sensors->water_level);
        motor_stop();
        buzzer_alert();
        // Keep buzzer on for alert
        buzzer_start();
        return ESP_OK;
    }

    // Stop buzzer if water level is OK
    if (sensors->water_level >= WATER_LEVEL_LOW_ALERT) {
        buzzer_stop();
    }

    // Rule 2: Water level control - pump scheduling
    // This is handled by scheduler, but we check safety here
    if (sensors->water_level < WATER_LEVEL_MIN) {
        // Water too low - ensure pump is OFF
        motor_stop();
    }

    // Rule 3: pH control
    if (sensors->ph < PH_MIN || sensors->ph > PH_MAX) {
        ESP_LOGW(TAG, "pH out of range: %.2f (target: %.1f - %.1f)", 
                 sensors->ph, PH_MIN, PH_MAX);
        // Could trigger alert or adjust water flow
    }

    // Rule 4: TDS control
    if (sensors->tds < TDS_MIN || sensors->tds > TDS_MAX) {
        ESP_LOGW(TAG, "TDS out of range: %.2f ppm (target: %.1f - %.1f)", 
                 sensors->tds, TDS_MIN, TDS_MAX);
    }

    // Rule 4a: Turbidity control
    if (sensors->turbidity > TURBIDITY_MAX) {
        ESP_LOGW(TAG, "Turbidity high: %.2f NTU (target: < %.1f)", 
                 sensors->turbidity, TURBIDITY_MAX);
        // High turbidity indicates water quality issues
    }

    // Rule 4b: Dissolved Oxygen control (critical for fish health)
    if (sensors->do_mg_l < DO_MIN) {
        ESP_LOGE(TAG, "CRITICAL: Low dissolved oxygen: %.2f mg/L (minimum: %.1f)", 
                 sensors->do_mg_l, DO_MIN);
        // Low DO is critical - increase aeration
        // Air pump should be running
    } else if (sensors->do_mg_l > DO_MAX) {
        ESP_LOGI(TAG, "High dissolved oxygen: %.2f mg/L (saturation)", sensors->do_mg_l);
    }

    // Rule 4c: Electrical Conductivity control
    if (sensors->ec < EC_MIN || sensors->ec > EC_MAX) {
        ESP_LOGW(TAG, "EC out of range: %.2f µS/cm (target: %.1f - %.1f)", 
                 sensors->ec, EC_MIN, EC_MAX);
    }

    // Rule 5: Water temperature control
    if (sensors->water_temp < WATER_TEMP_MIN) {
        ESP_LOGI(TAG, "Water temp low: %.2f°C - heater may be needed", sensors->water_temp);
        // Could enable heater if available
    } else if (sensors->water_temp > WATER_TEMP_MAX) {
        ESP_LOGW(TAG, "Water temp high: %.2f°C", sensors->water_temp);
    }

    // Rule 6: Air temperature and humidity
    if (sensors->air_temp < AIR_TEMP_MIN || sensors->air_temp > AIR_TEMP_MAX) {
        ESP_LOGW(TAG, "Air temp out of range: %.2f°C", sensors->air_temp);
    }

    if (sensors->air_humidity < AIR_HUMIDITY_MIN || sensors->air_humidity > AIR_HUMIDITY_MAX) {
        ESP_LOGW(TAG, "Air humidity out of range: %.2f%%", sensors->air_humidity);
    }

    return ESP_OK;
}

