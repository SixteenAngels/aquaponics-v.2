/**
 * @file pinmap.h
 * @brief GPIO pin mapping for aquaponics system
 */

#ifndef PINMAP_H
#define PINMAP_H

#include "driver/gpio.h"

// Sensor pins
#define DS18B20_PIN          GPIO_NUM_4    // OneWire bus for DS18B20
#define PH_SENSOR_PIN         GPIO_NUM_34   // ADC1_CH6 - pH analog input
#define TDS_SENSOR_PIN        GPIO_NUM_35   // ADC1_CH7 - TDS analog input
#define TURBIDITY_SENSOR_PIN  GPIO_NUM_32   // ADC1_CH4 - Turbidity analog input
#define DO_SENSOR_PIN         GPIO_NUM_33   // ADC1_CH5 - Dissolved Oxygen analog input
#define EC_SENSOR_PIN         GPIO_NUM_36   // ADC1_CH0 - EC analog input (VP)
#define ULTRASONIC_TRIG_PIN   GPIO_NUM_18   // Ultrasonic trigger
#define ULTRASONIC_ECHO_PIN   GPIO_NUM_19   // Ultrasonic echo
#define BME280_SDA_PIN        GPIO_NUM_21   // I2C SDA
#define BME280_SCL_PIN        GPIO_NUM_22   // I2C SCL

// Actuator pins
#define RELAY_PUMP_PIN        GPIO_NUM_2    // Water pump relay
#define RELAY_AIR_PIN         GPIO_NUM_15   // Air pump relay
#define RELAY_LIGHT_PIN       GPIO_NUM_16   // Grow light relay
#define RELAY_HEATER_PIN      GPIO_NUM_17   // Heater relay
#define BUZZER_PIN            GPIO_NUM_5    // Buzzer GPIO

// LED indicator
#define LED_STATUS_PIN        GPIO_NUM_25   // Status LED

// ADC channel mapping
#define PH_ADC_CHANNEL        ADC1_CHANNEL_6
#define TDS_ADC_CHANNEL       ADC1_CHANNEL_7
#define TURBIDITY_ADC_CHANNEL ADC1_CHANNEL_4
#define DO_ADC_CHANNEL        ADC1_CHANNEL_5
#define EC_ADC_CHANNEL        ADC1_CHANNEL_0

// I2C configuration
#define I2C_MASTER_SCL_IO     BME280_SCL_PIN
#define I2C_MASTER_SDA_IO     BME280_SDA_PIN
#define I2C_MASTER_NUM        I2C_NUM_0
#define I2C_MASTER_FREQ_HZ    100000

#endif // PINMAP_H

