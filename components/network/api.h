/**
 * @file api.h
 * @brief API header
 */

#ifndef API_H
#define API_H

#ifdef __has_include
    #if __has_include("esp_err.h")
        #include "esp_err.h"
    #else
        // Forward declaration for linter compatibility
        typedef int esp_err_t;
        #define ESP_OK 0
        #define ESP_FAIL -1
    #endif
#else
    #include "esp_err.h"
#endif

esp_err_t api_init(void);

#endif // API_H

