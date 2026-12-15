# Hardware Components


## STM32F103C8T6

Платформа: Blue Pill.
Ядро: ARM Cortex-M3.
Flash: 64 КБ.
RAM: 20 КБ.

## MPU-6050

Інтерфейс: I2C.
Адреса: 0x68.
SCL: PB6.
SDA: PB7.
Живлення: 3.3 V.
Призначення: вимірювання прискорення та обертання.

## Потенціометр

Інтерфейс: ADC1.
Сигнальний контакт: PA0.
Діапазон ADC: 0-4095.
Призначення: імітація аналогового датчика.

## Кнопка

Контакт: PB12.
Режим: GPIO Input, Pull-up.
Активний рівень: LOW.

## Світлодіод

Контакт: PC13.
Режим: GPIO Output.

## UART

TX: PA9.
RX: PA10.
Швидкість: 115200 біт/с.

## Діагностичний вихід

Контакт: PB0.
Режим: GPIO Output.

## Середовище тестування

Wokwi Simulator.
Випробування на фізичній платі не проводилися.


## Datasheets

- STM32F103C8T6: https://www.st.com/resource/en/datasheet/stm32f103c8.pdf
- MPU-6050: https://product.tdk.com/system/files/dam/doc/product/sensor/mortion-inertial/imu/data_sheet/mpu-6000-datasheet1.pdf
- Pushbutton: https://docs.wokwi.com/parts/wokwi-pushbutton
- Potentiometer: https://docs.wokwi.com/parts/wokwi-potentiometer
- Logic Analyzer: https://docs.wokwi.com/parts/wokwi-logic-analyzer
