# Laboratory Work 2

Student: Yehor Shatylenko
Group: IO-32

## Hardware and pinout

| Component | STM32 pin |
|---|---|
| MPU6050 SCL | PB6 |
| MPU6050 SDA | PB7 |
| UART TX | PA9 |
| UART RX | PA10 |
| ADC potentiometer | PA0 |
| Button | PB12 |
| LED | PC13 |
| Diagnostic GPIO | PB0 |

## Sensor results

WHO_AM_I: 0x68
MPU initialization: OK
Accelerometer range: +-2g

X: 8192 = 0.5g
Y: -8192 = -0.5g
Z: 16384 = 1g

ADC measured value: 2017

Self-test:
MPU=OK ADC=OK BUTTON_IDLE=OK

## Timing measurements

UART bit duration: 8.675 us
UART estimated baud rate: 115274 bit/s
I2C clock period: 10 us
I2C frequency: 100 kHz
Button response: approximately 7 ms
Required button response: <= 50 ms

## Architecture

Application: main.c
Self-test module: selftest.c
Sensor driver: mpu6050.c
Hardware abstraction: STM32 HAL

## Unit tests and CI

Tests passed: 11/11
Driver line coverage: 100% (31/31)
Driver branch coverage: 100% (10/10)
GitHub Actions: SUCCESS

## Issues and solutions

1. Python IndentationError.
Solution: restored indentation.

2. MPU6050 register read error.
Solution: replaced HAL_I2C_Mem_Read
with Master_Transmit and Master_Receive.

3. Large VCD capture.
Solution: created a shorter capture
and selected suitable downsampling.

4. Incorrect timing cursor placement.
Solution: aligned cursors with signal edges.

## Limitations

Testing performed in Wokwi.
Physical hardware was not tested.
Button latency measured for one event.
Coverage applies to MPU6050 driver only.

## Logic analyzer files

capture.vcd
capture_short.vcd
