/**
 * @file logger.c
 * @brief Data logging system
 */

#include "logger.h"
#include "control.h"
#include "esp_log.h"
#include <stdio.h>
#include <time.h>

static const char *TAG = "LOGGER";
static bool logging_enabled = true;

esp_err_t logger_init(void)
{
    logging_enabled = true;
    ESP_LOGI(TAG, "Logger initialized");
    return ESP_OK;
}

esp_err_t logger_log_sensor_data(sensor_data_t *data)
{
    if (!logging_enabled || data == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    // Log to ESP_LOG
    ESP_LOGI(TAG, "Sensor data: T=%.2f°C, pH=%.2f, TDS=%.2fppm, Turb=%.2fNTU, DO=%.2fmg/L(%.1f%%), EC=%.2fµS/cm, Level=%.2fcm, Air=%.2f°C/%.2f%%",
             data->water_temp, data->ph, data->tds, data->turbidity,
             data->do_mg_l, data->do_percent, data->ec, data->water_level,
             data->air_temp, data->air_humidity);

    // TODO: Add SPIFFS file logging if needed
    return ESP_OK;
}

void logger_enable(bool enable)
{
    logging_enabled = enable;
}

