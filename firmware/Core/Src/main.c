/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>

#include "selftest.h"

#include "mpu6050.h"

#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

static uint32_t adc_value = 0;
static uint8_t alarm_active = 0;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

typedef struct
{
    uint32_t seq;
    uint32_t tick;
    uint32_t value;
    uint32_t type;
} Event;

static Event event_buffer[32];
static uint32_t event_head = 0;
static uint32_t event_count = 0;
static uint32_t event_total = 0;

static void event_add(uint32_t type, uint32_t value)
{
    Event *e = &event_buffer[event_head];

    e->seq = ++event_total;
    e->tick = HAL_GetTick();
    e->type = type;
    e->value = value;

    event_head = (event_head + 1U) % 32U;

    if (event_count < 32U)
        event_count++;

    uint32_t oldest =
        (event_head + 32U - event_count) % 32U;

    uint32_t newest =
        (event_head + 31U) % 32U;

    char buf[96];

    int n = snprintf(buf, sizeof(buf),
        "EVENT total=%lu count=%lu oldest=%lu newest=%lu\r\n",
        (unsigned long)event_total,
        (unsigned long)event_count,
        (unsigned long)event_buffer[oldest].seq,
        (unsigned long)event_buffer[newest].seq);

    if (n > 0 && n < (int)sizeof(buf))
        HAL_UART_Transmit(&huart1,
            (uint8_t *)buf, n, 20);
}



static uint8_t rx_byte;
static uint8_t rx_buffer[128];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static volatile uint8_t rx_lost;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1)
        return;

    uint8_t next = (rx_head + 1U) % 128U;

    if (next != rx_tail)
    {
        rx_buffer[rx_head] = rx_byte;
        rx_head = next;
    }
    else
        rx_lost = 1;

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        rx_lost = 1;

        if (huart->RxState == HAL_UART_STATE_READY)
            HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
    }
}

static void uart_reply(const char *msg)
{
    HAL_UART_Transmit(&huart1,
        (uint8_t *)msg, strlen(msg), 100);
}

static void button_poll(void)
{
static GPIO_PinState stable = GPIO_PIN_SET;
static GPIO_PinState candidate = GPIO_PIN_SET;
static uint32_t button_tick = 0;

uint32_t now = HAL_GetTick();

GPIO_PinState current =
    HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12);

if (current != candidate)
{
    candidate = current;
    button_tick = now;
}

if (candidate != stable &&
    now - button_tick >= 10U)
{
    stable = candidate;

    if (stable == GPIO_PIN_RESET)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);

        event_add(1, 1);
uint8_t msg[] = "BUTTON PRESSED\r\n";

        HAL_UART_Transmit(&huart1, msg,
            sizeof(msg) - 1, 20);
    }
}



}

static void command_poll(HAL_StatusTypeDef status)
{
    static char cmd[32];
    static uint8_t len = 0;
    static uint8_t discard = 0;

    if (rx_lost)
    {
        __disable_irq();
        rx_tail = rx_head;
        rx_lost = 0;
        __enable_irq();

        len = 0;
        discard = 1;
        uart_reply("UART RX ERROR\r\n");
    }

    for (int i = 0; i < 16 && rx_tail != rx_head; i++)
    {
        char ch = rx_buffer[rx_tail];
        rx_tail = (rx_tail + 1U) % 128U;

        if (ch == '\r' || ch == '\n')
        {
            cmd[len] = 0;

            if (!discard && len > 0)
            {
                if (strcmp(cmd, "STATUS") == 0)
                {
                    char buf[128];

                    snprintf(buf, sizeof(buf),
                        "STATUS MPU=%s ADC=%lu ALARM=%u EVENTS=%lu TOTAL=%lu\r\n",
                        status == HAL_OK ? "OK" : "ERROR",
                        (unsigned long)adc_value,
                        (unsigned)alarm_active,
                        (unsigned long)event_count,
                        (unsigned long)event_total);

                    uart_reply(buf);
                }
                else if (strcmp(cmd, "RESET") == 0)
                {
                    uart_reply("RESET OK\r\n");
                    NVIC_SystemReset();
                }
                else
                    uart_reply("UNKNOWN COMMAND\r\n");
            }

            len = 0;
            discard = 0;
        }
        else if (!discard)
        {
            if (len < sizeof(cmd)-1)
                cmd[len++] = ch;
            else
                discard = 1;
        }
    }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  // SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  // MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  uint8_t welcome[] = "Hello from STM32!\r\n";
  HAL_UART_Transmit(&huart1, welcome,
  sizeof(welcome) - 1, HAL_MAX_DELAY);
  uint8_t mpu_ok[] = "MPU6050: OK\r\n";
  uint8_t mpu_error[] = "MPU6050: ERROR\r\n";

  if (HAL_I2C_IsDeviceReady(&hi2c1,
                         0x68 << 1, 3, 100) == HAL_OK)
  {
      HAL_UART_Transmit(&huart1, mpu_ok,
                      sizeof(mpu_ok) - 1, HAL_MAX_DELAY);
  }
  else
  {
      HAL_UART_Transmit(&huart1, mpu_error,
                      sizeof(mpu_error) - 1, HAL_MAX_DELAY);
  }
  MX_ADC1_Init();
  
uint8_t mpu_id = 0;
char mpu_msg[96];

HAL_StatusTypeDef mpu_status =
    MPU6050_GetID(&hi2c1, &mpu_id);

int mpu_len = snprintf(mpu_msg,
    sizeof(mpu_msg),
    "WHO_AM_I: 0x%02X status=%d\r\n",
    (unsigned int)mpu_id, (int)mpu_status);

if (mpu_len > 0 && mpu_len < sizeof(mpu_msg)) {
    HAL_UART_Transmit(&huart1,
        (uint8_t *)mpu_msg, mpu_len, 100);
}

mpu_status = MPU6050_Init(&hi2c1);

mpu_len = snprintf(mpu_msg,
    sizeof(mpu_msg),
    "MPU INIT: %s\r\n",
    mpu_status == HAL_OK ? "OK" : "ERROR");

if (mpu_len > 0 && mpu_len < sizeof(mpu_msg)) {
    HAL_UART_Transmit(&huart1,
        (uint8_t *)mpu_msg, mpu_len, 100);
}


SelfTest_Run(&hi2c1, &hadc1, &huart1, mpu_id, mpu_status);

HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
HAL_NVIC_EnableIRQ(USART1_IRQn);
HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
/* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
button_poll();
command_poll(mpu_status);
button_poll();

    
static uint32_t last_mpu = 0;
static uint8_t mpu_fault_reported = 0;

if (HAL_GetTick() - last_mpu >= 500)
{
    last_mpu = HAL_GetTick();

    int16_t ax, ay, az;

    
if (mpu_status != HAL_OK)
{
    mpu_status = MPU6050_Init(&hi2c1);
}

if (mpu_status == HAL_OK)
{
    mpu_status =
        MPU6050_ReadAccel(&hi2c1, &ax, &ay, &az);
}

if (mpu_status == HAL_OK)
{
    if (mpu_fault_reported)
    {
        mpu_fault_reported = 0;
        event_add(5, 0);

        uint8_t msg[] = "MPU RECOVERED\r\n";
        HAL_UART_Transmit(&huart1, msg,
            sizeof(msg)-1, 20);
    }

        mpu_len = snprintf(mpu_msg,
            sizeof(mpu_msg),
            "ACC X=%d Y=%d Z=%d\r\n",
            (int)ax, (int)ay, (int)az);
    }
    else
    {
        mpu_len = snprintf(mpu_msg,
            sizeof(mpu_msg),
            "MPU READ ERROR\r\n");

if (!mpu_fault_reported)
{
    mpu_fault_reported = 1;
    event_add(4, (uint32_t)mpu_status);
}

    }

    if (mpu_len > 0 &&
        mpu_len < sizeof(mpu_msg))
    {
        HAL_UART_Transmit(&huart1,
            (uint8_t *)mpu_msg,
            mpu_len, 100);
    }
}

    
button_poll();

static uint32_t last_adc = 0;
static uint8_t adc_started = 0;

if (!adc_started)
{
    last_adc = HAL_GetTick() - 250U;
    adc_started = 1;
}


    if (HAL_GetTick() - last_adc >= 500)
    {
        last_adc = HAL_GetTick();

        if (HAL_ADC_Start(&hadc1) == HAL_OK)
        {
            if (HAL_ADC_PollForConversion(&hadc1, 50) == HAL_OK)
            {

adc_value = HAL_ADC_GetValue(&hadc1);

uint8_t alarm_now = (adc_value > 3000U);

if (alarm_now != alarm_active)
{
    alarm_active = alarm_now;

    if (alarm_active)
    {
        event_add(2, adc_value);
uint8_t msg[] = "ALARM ON\r\n";
        HAL_UART_Transmit(&huart1, msg,
            sizeof(msg)-1, 20);
    }
    else
    {
        event_add(3, adc_value);
uint8_t msg[] = "ALARM OFF\r\n";
        HAL_UART_Transmit(&huart1, msg,
            sizeof(msg)-1, 20);
    }
}

                char buf[40];

                int n = snprintf(buf, sizeof(buf),
                    "ADC: %lu\r\n",
                    (unsigned long)adc_value);

                if (n > 0 && n < (int)sizeof(buf))
                {
                    HAL_UART_Transmit(&huart1,
                        (uint8_t *)buf, n, 100);
                }
            }

            HAL_ADC_Stop(&hadc1);
          }
    }
    
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
