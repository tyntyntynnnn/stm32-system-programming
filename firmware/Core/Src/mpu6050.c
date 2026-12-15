#include "mpu6050.h"

#define MPU_ADDR (0x68U << 1)
#define MPU_TIMEOUT 100U

static HAL_StatusTypeDef read_reg(
    I2C_HandleTypeDef *i2c,
    uint8_t reg, uint8_t *data, uint16_t len)
{
    HAL_StatusTypeDef status;

    status = HAL_I2C_Master_Transmit(
        i2c, MPU_ADDR, &reg, 1, MPU_TIMEOUT);

    if (status != HAL_OK)
        return status;

    HAL_Delay(2);

    return HAL_I2C_Master_Receive(
        i2c, MPU_ADDR, data, len, MPU_TIMEOUT);
}

static HAL_StatusTypeDef write_reg(
    I2C_HandleTypeDef *i2c,
    uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};

    return HAL_I2C_Master_Transmit(
        i2c, MPU_ADDR, data, 2, MPU_TIMEOUT);
}

HAL_StatusTypeDef MPU6050_GetID(
    I2C_HandleTypeDef *i2c, uint8_t *id)
{
    return read_reg(i2c, 0x75, id, 1);
}

HAL_StatusTypeDef MPU6050_Init(
    I2C_HandleTypeDef *i2c)
{
    uint8_t id = 0;
    HAL_StatusTypeDef status;

    status = MPU6050_GetID(i2c, &id);

    if (status != HAL_OK)
        return status;

    if (id != 0x68)
        return HAL_ERROR;

    status = write_reg(i2c, 0x6B, 0);

    if (status != HAL_OK)
        return status;

    HAL_Delay(100);

    return write_reg(i2c, 0x1C, 0);
}

HAL_StatusTypeDef MPU6050_ReadAccel(
    I2C_HandleTypeDef *i2c,
    int16_t *x, int16_t *y, int16_t *z)
{
    uint8_t data[6];

    HAL_StatusTypeDef status =
        read_reg(i2c, 0x3B, data, 6);

    if (status != HAL_OK)
        return status;

    *x = (int16_t)((data[0] << 8) | data[1]);
    *y = (int16_t)((data[2] << 8) | data[3]);
    *z = (int16_t)((data[4] << 8) | data[5]);

    return HAL_OK;
}
