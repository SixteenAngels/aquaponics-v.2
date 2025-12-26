/**
 * @file wifi_manager.h
 * @brief Tasmota-style two-phase WiFi manager
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "esp_err.h"
#include <stdbool.h>

typedef enum {
    WIFI_PHASE_1_AP = 0,      // AP mode - configuration portal
    WIFI_PHASE_2_STA = 1      // STA mode - normal operation
} wifi_phase_t;

typedef enum {
    WIFI_STATE_INIT = 0,
    WIFI_STATE_AP_STARTING,
    WIFI_STATE_AP_READY,
    WIFI_STATE_STA_CONNECTING,
    WIFI_STATE_STA_CONNECTED,
    WIFI_STATE_STA_DISCONNECTED,
    WIFI_STATE_ERROR
} wifi_state_t;

/**
 * @brief Initialize WiFi manager
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_init(void);

/**
 * @brief Start Phase 1 (AP mode with config portal)
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_start_phase1(void);

/**
 * @brief Start Phase 2 (STA mode - normal operation)
 * @param ssid WiFi SSID
 * @param password WiFi password (can be NULL)
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_start_phase2(const char *ssid, const char *password);

/**
 * @brief Get current WiFi phase
 * @return Current phase
 */
wifi_phase_t wifi_manager_get_phase(void);

/**
 * @brief Get current WiFi state
 * @return Current state
 */
wifi_state_t wifi_manager_get_state(void);

/**
 * @brief Check if WiFi is connected (Phase 2 only)
 * @return true if connected
 */
bool wifi_manager_is_connected(void);

/**
 * @brief Get current IP address (STA mode)
 * @param ip_str Buffer to store IP string (min 16 bytes)
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_get_ip(char *ip_str, size_t len);

/**
 * @brief Check if credentials are saved
 * @return true if credentials exist
 */
bool wifi_manager_has_credentials(void);

/**
 * @brief Save WiFi credentials
 * @param ssid WiFi SSID
 * @param password WiFi password
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_save_credentials(const char *ssid, const char *password);

/**
 * @brief Load WiFi credentials
 * @param ssid Buffer for SSID (min 33 bytes)
 * @param password Buffer for password (min 65 bytes)
 * @return ESP_OK if credentials found
 */
esp_err_t wifi_manager_load_credentials(char *ssid, char *password);

/**
 * @brief Clear saved credentials
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_clear_credentials(void);

/**
 * @brief Get AP SSID (Tasmota-style)
 * @param ssid Buffer to store SSID (min 32 bytes)
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_get_ap_ssid(char *ssid, size_t len);

#endif // WIFI_MANAGER_H

