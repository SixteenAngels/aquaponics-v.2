/**
 * @file rules_engine.h
 * @brief Rules engine header
 */

#ifndef RULES_ENGINE_H
#define RULES_ENGINE_H

#include "esp_err.h"
#include "control.h"

/**
 * @brief Evaluate control rules based on sensor data
 * @param sensors Sensor data structure
 * @return ESP_OK on success
 */
esp_err_t rules_engine_evaluate(sensor_data_t *sensors);

#endif // RULES_ENGINE_H

