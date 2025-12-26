/**
 * @file nvs.h
 * @brief NVS storage header
 */

#ifndef NVS_STORAGE_H
#define NVS_STORAGE_H

#include "esp_err.h"
#include <stdint.h>

esp_err_t nvs_set_string(const char *key, const char *value);
esp_err_t nvs_get_string(const char *key, char *value, size_t max_len);
esp_err_t nvs_set_u32(const char *key, uint32_t value);
esp_err_t nvs_get_u32(const char *key, uint32_t *value);

#endif // NVS_STORAGE_H

