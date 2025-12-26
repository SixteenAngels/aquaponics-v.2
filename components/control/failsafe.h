/**
 * @file failsafe.h
 * @brief Failsafe system header
 */

#ifndef FAILSAFE_H
#define FAILSAFE_H

#include "esp_err.h"
#include "control.h"
#include <stdbool.h>

/**
 * @brief Initialize failsafe system
 * @return ESP_OK on success
 */
esp_err_t failsafe_init(void);

/**
 * @brief Check failsafe conditions
 * @param sensors Current sensor data
 * @return ESP_OK if safe, error code if failsafe triggered
 */
esp_err_t failsafe_check(sensor_data_t *sensors);

/**
 * @brief Activate failsafe mode
 */
void failsafe_activate(void);

/**
 * @brief Deactivate failsafe mode
 */
void failsafe_deactivate(void);

/**
 * @brief Check if failsafe is active
 * @return true if failsafe is active
 */
bool failsafe_is_active(void);

/**
 * @brief Update sensor timestamp (call after successful sensor read)
 */
void failsafe_update_sensor_timestamp(void);

#endif // FAILSAFE_H

