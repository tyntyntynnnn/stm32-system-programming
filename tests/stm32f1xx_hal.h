#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#include <stdint.h>

typedef enum {
    HAL_OK = 0,
    HAL_ERROR = 1,
    HAL_BUSY = 2,
    HAL_TIMEOUT = 3
} HAL_StatusTypeDef;

typedef struct {
    int dummy;
} I2C_HandleTypeDef;

HAL_StatusTypeDef HAL_I2C_Master_Transmit(
    I2C_HandleTypeDef *, uint16_t,
    uint8_t *, uint16_t, uint32_t);

HAL_StatusTypeDef HAL_I2C_Master_Receive(
    I2C_HandleTypeDef *, uint16_t,
    uint8_t *, uint16_t, uint32_t);

void HAL_Delay(uint32_t ms);

#endif
