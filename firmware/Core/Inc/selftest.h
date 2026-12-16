#ifndef SELFTEST_H
#define SELFTEST_H
#include "stm32f1xx_hal.h"

void SelfTest_Run(
    I2C_HandleTypeDef *i2c,
    ADC_HandleTypeDef *adc,
    UART_HandleTypeDef *uart,
    uint8_t mpu_id,
    HAL_StatusTypeDef mpu_status);

#endif
