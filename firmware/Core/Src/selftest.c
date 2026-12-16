#include "selftest.h"
#include "mpu6050.h"
#include <stdio.h>

void SelfTest_Run(
    I2C_HandleTypeDef *i2c,
    ADC_HandleTypeDef *adc,
    UART_HandleTypeDef *uart,
    uint8_t mpu_id,
    HAL_StatusTypeDef mpu_status)
{


int16_t test_x, test_y, test_z;

int test_mpu =
    (mpu_id == 0x68 &&
     mpu_status == HAL_OK &&
     MPU6050_ReadAccel(i2c,
         &test_x, &test_y, &test_z) == HAL_OK);

int test_adc = 0;

if (HAL_ADC_Start(adc) == HAL_OK)
{
    if (HAL_ADC_PollForConversion(adc, 50) == HAL_OK)
    {
        test_adc = HAL_ADC_GetValue(adc) <= 4095;
    }

    HAL_ADC_Stop(adc);
}

int test_button =
    HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12) == GPIO_PIN_SET;

char test_msg[128];

int test_len = snprintf(
    test_msg, sizeof(test_msg),
    "SELFTEST: MPU=%s ADC=%s BUTTON_IDLE=%s\r\n",
    test_mpu ? "OK" : "FAIL",
    test_adc ? "OK" : "FAIL",
    test_button ? "OK" : "FAIL");

if (test_len > 0 && test_len < sizeof(test_msg))
{
    HAL_UART_Transmit(uart,
        (uint8_t *)test_msg, test_len, 100);
}


}
