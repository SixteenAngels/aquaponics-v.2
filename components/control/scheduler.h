/**
 * @file scheduler.h
 * @brief Scheduler header
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "esp_err.h"
#include "control.h"
#include <stdbool.h>

/**
 * @brief Initialize scheduler
 * @return ESP_OK on success
 */
esp_err_t scheduler_init(void);

/**
 * @brief Update scheduler (call periodically)
 * @param sensors Current sensor data
 * @return ESP_OK on success
 */
esp_err_t scheduler_update(sensor_data_t *sensors);

/**
 * @brief Enable/disable scheduler
 * @param enable true to enable, false to disable
 */
void scheduler_enable(bool enable);

/**
 * @brief Check if scheduler is enabled
 * @return true if enabled
 */
bool scheduler_is_enabled(void);

#endif // SCHEDULER_H

