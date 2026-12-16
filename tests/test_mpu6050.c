#include "mpu6050.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static I2C_HandleTypeDef bus;
static int tx_count;
static int fail_tx;
static int fail_rx;
static uint8_t reg;
static uint8_t id;
static uint8_t writes[4][2];

static void reset_mock(void)
{
    tx_count = 0;
    fail_tx = 0;
    fail_rx = 0;
    reg = 0;
    id = 0x68;
    memset(writes, 0, sizeof(writes));
}

HAL_StatusTypeDef HAL_I2C_Master_Transmit(
    I2C_HandleTypeDef *i2c,
    uint16_t addr, uint8_t *data,
    uint16_t len, uint32_t timeout)
{
    assert(i2c == &bus);
    assert(addr == (0x68U << 1));
    assert(timeout == 100);
    assert(len == 1 || len == 2);

    tx_count++;

    if (tx_count == fail_tx)
        return HAL_ERROR;

    reg = data[0];

    if (len == 2 && tx_count <= 4)
    {
        writes[tx_count-1][0] = data[0];
        writes[tx_count-1][1] = data[1];
    }

    return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_Master_Receive(
    I2C_HandleTypeDef *i2c,
    uint16_t addr, uint8_t *data,
    uint16_t len, uint32_t timeout)
{
    assert(i2c == &bus);
    assert(addr == (0x68U << 1));
    assert(timeout == 100);

    if (fail_rx)
        return HAL_TIMEOUT;

    if (reg == 0x75 && len == 1)
    {
        data[0] = id;
        return HAL_OK;
    }

    if (reg == 0x3B && len == 6)
    {
        uint8_t raw[6] =
            {0x20,0x00,0xE0,0x00,0x40,0x00};

        memcpy(data, raw, 6);
        return HAL_OK;
    }

    return HAL_ERROR;
}

void HAL_Delay(uint32_t ms)
{
    (void)ms;
}

int main(void)
{
    uint8_t result;
    int16_t x, y, z;

    reset_mock();
    assert(MPU6050_GetID(&bus, &result) == HAL_OK);
    assert(result == 0x68);
    puts("PASS 01: WHO_AM_I");

    reset_mock();
    fail_tx = 1;
    assert(MPU6050_GetID(&bus, &result) == HAL_ERROR);
    puts("PASS 02: ID transmit error");

    reset_mock();
    fail_rx = 1;
    assert(MPU6050_GetID(&bus, &result) == HAL_TIMEOUT);
    puts("PASS 03: ID receive timeout");

    reset_mock();
    assert(MPU6050_Init(&bus) == HAL_OK);
    assert(writes[1][0] == 0x6B);
    assert(writes[1][1] == 0);
    assert(writes[2][0] == 0x1C);
    assert(writes[2][1] == 0);
    puts("PASS 04: Initialization");

    reset_mock();
    id = 0x55;
    assert(MPU6050_Init(&bus) == HAL_ERROR);
    puts("PASS 05: Wrong device ID");

    reset_mock();
    fail_rx = 1;
    assert(MPU6050_Init(&bus) == HAL_TIMEOUT);
    puts("PASS 06: Init timeout");

    reset_mock();
    fail_tx = 2;
    assert(MPU6050_Init(&bus) == HAL_ERROR);
    puts("PASS 07: Wake-up error");

    reset_mock();
    fail_tx = 3;
    assert(MPU6050_Init(&bus) == HAL_ERROR);
    puts("PASS 08: Config error");

    reset_mock();
    assert(MPU6050_ReadAccel(&bus,&x,&y,&z) == HAL_OK);
    assert(x == 8192);
    assert(y == -8192);
    assert(z == 16384);
    puts("PASS 09: Acceleration XYZ");

    reset_mock();
    fail_tx = 1;
    assert(MPU6050_ReadAccel(&bus,&x,&y,&z) == HAL_ERROR);
    puts("PASS 10: Accel transmit error");

    reset_mock();
    fail_rx = 1;
    assert(MPU6050_ReadAccel(&bus,&x,&y,&z) == HAL_TIMEOUT);
    puts("PASS 11: Accel receive timeout");

    puts("ALL 11 TESTS PASSED");

    return 0;
}
