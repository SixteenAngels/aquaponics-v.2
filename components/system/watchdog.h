/**
 * @file watchdog.h
 * @brief Watchdog header
 */

#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "esp_err.h"

esp_err_t watchdog_init(void);
esp_err_t watchdog_feed(void);

#endif // WATCHDOG_H

