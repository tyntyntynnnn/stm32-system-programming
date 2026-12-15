#ifndef MPU6050_H
#define MPU6050_H

#include "stm32f1xx_hal.h"

HAL_StatusTypeDef MPU6050_GetID(
I2C_HandleTypeDef *i2c, uint8_t *id);

HAL_StatusTypeDef MPU6050_Init(
I2C_HandleTypeDef *i2c);

HAL_StatusTypeDef MPU6050_ReadAccel(
I2C_HandleTypeDef *i2c,
int16_t *x, int16_t *y, int16_t *z);

#endif
