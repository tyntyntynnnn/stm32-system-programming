#!/bin/bash
set -eu

mkdir -p tests/build
cd tests/build

rm -f mpu6050.gcda

gcc -Wall -Wextra -O0 -g --coverage -I.. -I../../firmware/Core/Inc -c ../../firmware/Core/Src/mpu6050.c -o mpu6050.o

gcc -Wall -Wextra -I.. -I../../firmware/Core/Inc ../test_mpu6050.c mpu6050.o --coverage -o test_mpu6050

./test_mpu6050

gcov -b mpu6050.gcno

python3 ../test_lab3.py

python3 ../test_commands.py
