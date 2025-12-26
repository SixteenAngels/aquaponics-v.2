idf_component_register(
    SRCS "turbidity.c"
    INCLUDE_DIRS "."
    REQUIRES driver esp_adc_cal freertos
)

