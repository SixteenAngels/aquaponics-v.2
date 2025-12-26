/**
 * @file webserver.h
 * @brief Web server header
 */

#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "esp_err.h"

/**
 * @brief Start web server
 * @return ESP_OK on success
 */
esp_err_t webserver_start(void);

#endif // WEBSERVER_H

