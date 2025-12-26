/**
 * @file dns_server.h
 * @brief DNS server for captive portal
 */

#ifndef DNS_SERVER_H
#define DNS_SERVER_H

#include "esp_err.h"

/**
 * @brief Start DNS server for captive portal
 * @return ESP_OK on success
 */
esp_err_t dns_server_start(void);

/**
 * @brief Stop DNS server
 * @return ESP_OK on success
 */
esp_err_t dns_server_stop(void);

#endif // DNS_SERVER_H

