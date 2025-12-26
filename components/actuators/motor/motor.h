/**
 * @file motor.h
 * @brief Motor (water pump) control driver
 */

#ifndef MOTOR_H
#define MOTOR_H

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize motor control
 * @return ESP_OK on success
 */
esp_err_t motor_init(void);

/**
 * @brief Start motor (water pump)
 * @param duration_ms Run duration in milliseconds (0 = continuous)
 * @return ESP_OK on success
 */
esp_err_t motor_start(uint32_t duration_ms);

/**
 * @brief Stop motor
 * @return ESP_OK on success
 */
esp_err_t motor_stop(void);

/**
 * @brief Get motor state
 * @param is_running Pointer to store running state
 * @return ESP_OK on success
 */
esp_err_t motor_get_state(bool *is_running);

/**
 * @brief Check if motor can run (safety check)
 * @return true if motor can run, false otherwise
 */
bool motor_can_run(void);

#endif // MOTOR_H

