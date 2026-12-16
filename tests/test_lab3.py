from pathlib import Path
import subprocess

root = Path(__file__).resolve().parent.parent
s = (root / "firmware/Core/Src/main.c").read_text()

a = s.index("typedef struct", s.index("USER CODE BEGIN 0"))
b = s.index("static uint8_t rx_byte;", a)
event_code = s[a:b]

a = s.index("uint8_t alarm_now =")
b = s.index("char buf[40];", a)
alarm_code = s[a:b]

header = r"""
@include <stdint.h>
@include <stdio.h>
@include <string.h>
@include <assert.h>

static int huart1;
static uint32_t adc_value;
static uint8_t alarm_active;
static uint32_t tick = 123;
static char tx_last[128];

uint32_t HAL_GetTick(void)
{
    return tick;
}

int HAL_UART_Transmit(int *uart, uint8_t *data,
                      int n, int timeout)
{
    (void)uart;
    (void)timeout;
    assert(n >= 0 && n < 128);
    memcpy(tx_last, data, n);
    tx_last[n] = 0;
    return 0;
}
""".replace("@", chr(35))

tests = r"""
int main(void)
{
    event_add(1, 100);
    assert(event_count == 1);
    assert(event_total == 1);
    assert(event_buffer[0].seq == 1);
    assert(event_buffer[0].tick == 123);
    assert(event_buffer[0].value == 100);
    assert(event_buffer[0].type == 1);
    puts("PASS 01: First event");

    for (int i = 2; i <= 32; i++)
        event_add(1, i);

    assert(event_count == 32);
    assert(event_head == 0);
    puts("PASS 02: Full buffer");

    for (int i = 33; i <= 35; i++)
        event_add(1, i);

    assert(event_count == 32);
    assert(event_total == 35);
    assert(event_head == 3);

    for (int i = 0; i < 32; i++)
        assert(event_buffer[(3+i)%32].seq == (uint32_t)(4+i));

    puts("PASS 03: Ring buffer overwrite");

    event_head = 0;
    event_count = 0;
    event_total = 0;

    adc_value = 3000;
    alarm_update();
    assert(alarm_active == 0 && event_total == 0);
    puts("PASS 04: Alarm threshold");

    adc_value = 3001;
    alarm_update();
    assert(alarm_active == 1 && event_total == 1);
    assert(event_buffer[0].type == 2);
    assert(strcmp(tx_last, "ALARM ON\r\n") == 0);
    puts("PASS 05: Alarm ON");

    adc_value = 4095;
    alarm_update();
    assert(alarm_active == 1 && event_total == 1);
    puts("PASS 06: No duplicate alarm ON");

    adc_value = 3000;
    alarm_update();
    assert(alarm_active == 0 && event_total == 2);
    assert(event_buffer[1].type == 3);
    assert(strcmp(tx_last, "ALARM OFF\r\n") == 0);
    puts("PASS 07: Alarm OFF");

    adc_value = 0;
    alarm_update();
    assert(alarm_active == 0 && event_total == 2);
    puts("PASS 08: No duplicate alarm OFF");

    puts("ALL 8 LAB3 TESTS PASSED");
    return 0;
}
"""

build = root / "tests/build"
build.mkdir(exist_ok=True)

src = build / "test_lab3_generated.c"
exe = build / "test_lab3"

src.write_text(
    header + event_code +
    "\nstatic void alarm_update(void)\n{\n" +
    alarm_code + "\n}\n" + tests
)

subprocess.run([
    "gcc", "-std=c11", "-Wall", "-Wextra",
    "-O0", "-g", str(src), "-o", str(exe)
], check=True)

subprocess.run([str(exe)], check=True)
