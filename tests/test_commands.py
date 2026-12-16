from pathlib import Path
import subprocess

root = Path(__file__).resolve().parent.parent
s = (root / "firmware/Core/Src/main.c").read_text()

a = s.index("static uint8_t rx_byte;")
b = s.index("static void button_poll(", a)
rx_code = s[a:b]

a = s.index("static void command_poll(")
b = s.index("/* USER CODE END 0 */", a)
cmd_code = s[a:b]

header = r"""
@include <stdint.h>
@include <stdio.h>
@include <string.h>
@include <assert.h>

typedef enum {
    HAL_OK,
    HAL_ERROR
} HAL_StatusTypeDef;

typedef struct {
    int Instance;
    int RxState;
} UART_HandleTypeDef;

enum { USART1 = 1, HAL_UART_STATE_READY = 0 };

static UART_HandleTypeDef huart1 = {1, 0};
static uint32_t adc_value = 3500;
static uint8_t alarm_active = 1;
static uint32_t event_count = 32;
static uint32_t event_total = 35;

static char tx_last[128];
static int tx_count;
static int reset_count;

void __disable_irq(void) {}
void __enable_irq(void) {}

void NVIC_SystemReset(void)
{
    assert(strcmp(tx_last, "RESET OK\r\n") == 0);
    reset_count++;
}

int HAL_UART_Receive_IT(UART_HandleTypeDef *u,
                       uint8_t *data, int n)
{
    (void)u;
    (void)data;
    (void)n;
    return HAL_OK;
}

int HAL_UART_Transmit(UART_HandleTypeDef *u,
                     uint8_t *data, int n, int timeout)
{
    (void)u;
    (void)timeout;
    assert(n >= 0 && n < 128);
    memcpy(tx_last, data, n);
    tx_last[n] = 0;
    tx_count++;
    return HAL_OK;
}
""".replace("@", chr(35))

tests = r"""
static void feed(const char *text)
{
    while (*text)
    {
        rx_byte = (uint8_t)*text++;
        HAL_UART_RxCpltCallback(&huart1);
    }
}

static void poll_all(HAL_StatusTypeDef status)
{
    do {
        command_poll(status);
    } while (rx_tail != rx_head);
}

int main(void)
{
    feed("STATUS\r\n");
    poll_all(HAL_OK);
    assert(strcmp(tx_last,
        "STATUS MPU=OK ADC=3500 ALARM=1 EVENTS=32 TOTAL=35\r\n") == 0);
    assert(tx_count == 1);
    puts("PASS 01: STATUS OK");

    feed("STATUS\n");
    poll_all(HAL_ERROR);
    assert(strstr(tx_last, "MPU=ERROR") != NULL);
    puts("PASS 02: STATUS ERROR");

    int before = tx_count;
    feed("STA");
    poll_all(HAL_OK);
    assert(tx_count == before);
    feed("TUS\n");
    poll_all(HAL_OK);
    assert(tx_count == before + 1);
    assert(strstr(tx_last, "MPU=OK") != NULL);
    puts("PASS 03: Partial command");

    feed("TEST\n");
    poll_all(HAL_OK);
    assert(strcmp(tx_last, "UNKNOWN COMMAND\r\n") == 0);
    puts("PASS 04: Unknown command");

    before = tx_count;
    for (int i = 0; i < 40; i++)
        feed("A");
    feed("\n");
    poll_all(HAL_OK);
    assert(tx_count == before);
    feed("STATUS\n");
    poll_all(HAL_OK);
    assert(tx_count == before + 1);
    puts("PASS 05: Long command recovery");

    for (int i = 0; i < 140; i++)
        feed("A");
    assert(rx_lost == 1);
    poll_all(HAL_OK);
    assert(strcmp(tx_last, "UART RX ERROR\r\n") == 0);
    feed("\nSTATUS\n");
    poll_all(HAL_OK);
    assert(strstr(tx_last, "MPU=OK") != NULL);
    puts("PASS 06: RX buffer overflow");

    HAL_UART_ErrorCallback(&huart1);
    poll_all(HAL_OK);
    assert(strcmp(tx_last, "UART RX ERROR\r\n") == 0);
    feed("\nSTATUS\n");
    poll_all(HAL_OK);
    assert(strstr(tx_last, "MPU=OK") != NULL);
    puts("PASS 07: UART error recovery");

    feed("RESET\n");
    poll_all(HAL_OK);
    assert(strcmp(tx_last, "RESET OK\r\n") == 0);
    assert(reset_count == 1);
    puts("PASS 08: RESET");

    puts("ALL 8 COMMAND TESTS PASSED");
    return 0;
}
"""

build = root / "tests/build"
build.mkdir(exist_ok=True)

src = build / "test_commands_generated.c"
exe = build / "test_commands"

src.write_text(header + rx_code + cmd_code + tests)

subprocess.run([
    "gcc", "-std=c11", "-Wall", "-Wextra",
    "-O0", "-g", str(src), "-o", str(exe)
], check=True)

subprocess.run([str(exe)], check=True)
