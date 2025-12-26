/**
 * @file config_portal.h
 * @brief Configuration portal web server (Phase 1 only)
 */

#ifndef CONFIG_PORTAL_H
#define CONFIG_PORTAL_H

#include "esp_err.h"

/**
 * @brief Initialize config portal
 * @return ESP_OK on success
 */
esp_err_t config_portal_init(void);

/**
 * @brief Start config portal web server
 * @return ESP_OK on success
 */
esp_err_t config_portal_start(void);

/**
 * @brief Stop config portal web server
 * @return ESP_OK on success
 */
esp_err_t config_portal_stop(void);

#endif // CONFIG_PORTAL_H

