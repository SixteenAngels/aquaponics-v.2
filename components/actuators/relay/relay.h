/**
 * @file relay.h
 * @brief Relay control driver
 */

#ifndef RELAY_H
#define RELAY_H

#include "esp_err.h"
#include "driver/gpio.h"
#include <stdbool.h>

typedef enum {
    RELAY_PUMP = 0,
    RELAY_AIR,
    RELAY_LIGHT,
    RELAY_HEATER,
    RELAY_MAX
} relay_id_t;

/**
 * @brief Initialize relay module
 * @return ESP_OK on success
 */
esp_err_t relay_init(void);

/**
 * @brief Set relay state
 * @param relay_id Relay identifier
 * @param state true = ON, false = OFF
 * @return ESP_OK on success
 */
esp_err_t relay_set(relay_id_t relay_id, bool state);

/**
 * @brief Get relay state
 * @param relay_id Relay identifier
 * @param state Pointer to store state
 * @return ESP_OK on success
 */
esp_err_t relay_get(relay_id_t relay_id, bool *state);

/**
 * @brief Toggle relay state
 * @param relay_id Relay identifier
 * @return ESP_OK on success
 */
esp_err_t relay_toggle(relay_id_t relay_id);

/**
 * @brief Turn all relays OFF (safety function)
 * @return ESP_OK on success
 */
esp_err_t relay_all_off(void);

#endif // RELAY_H

