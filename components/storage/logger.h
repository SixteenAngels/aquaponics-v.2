/**
 * @file logger.h
 * @brief Logger header
 */

#ifndef LOGGER_H
#define LOGGER_H

#include "esp_err.h"
#include "control.h"
#include <stdbool.h>

esp_err_t logger_init(void);
esp_err_t logger_log_sensor_data(sensor_data_t *data);
void logger_enable(bool enable);

#endif // LOGGER_H

