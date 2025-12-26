/**
 * @file buzzer.h
 * @brief Buzzer control driver
 */

#ifndef BUZZER_H
#define BUZZER_H

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize buzzer
 * @return ESP_OK on success
 */
esp_err_t buzzer_init(void);

/**
 * @brief Beep buzzer
 * @param duration_ms Beep duration in milliseconds
 * @param frequency_hz Frequency in Hz (0 = default)
 * @return ESP_OK on success
 */
esp_err_t buzzer_beep(uint32_t duration_ms, uint32_t frequency_hz);

/**
 * @brief Start continuous beep
 * @return ESP_OK on success
 */
esp_err_t buzzer_start(void);

/**
 * @brief Stop buzzer
 * @return ESP_OK on success
 */
esp_err_t buzzer_stop(void);

/**
 * @brief Alert pattern (3 beeps)
 * @return ESP_OK on success
 */
esp_err_t buzzer_alert(void);

#endif // BUZZER_H

