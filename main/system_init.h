/**
 * @file system_init.h
 * @brief System initialization header
 */

#ifndef SYSTEM_INIT_H
#define SYSTEM_INIT_H

#include "esp_err.h"

esp_err_t system_init_all(void);
esp_err_t system_init_gpio(void);
esp_err_t system_init_adc(void);
esp_err_t system_init_i2c(void);
esp_err_t system_init_nvs(void);

#endif // SYSTEM_INIT_H

