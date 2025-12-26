/**
 * @file wifi.h
 * @brief WiFi management header
 */

#ifndef WIFI_H
#define WIFI_H

#include "esp_err.h"
#include <stdbool.h>

/**
 * @brief Initialize WiFi station mode
 * @param ssid WiFi SSID
 * @param password WiFi password (can be NULL for open network)
 * @return ESP_OK on success
 */
esp_err_t wifi_init_sta(const char *ssid, const char *password);

/**
 * @brief Initialize WiFi access point mode
 * @return ESP_OK on success
 */
esp_err_t wifi_init_ap(void);

/**
 * @brief Check if WiFi is connected
 * @return true if connected
 */
bool wifi_is_connected(void);

#endif // WIFI_H

