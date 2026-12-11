#!/bin/sh

GPIO_NUM=$1
DELAY_MS=100

echo ${GPIO_NUM} > /sys/class/gpio/export
echo out > /sys/class/gpio/gpio${GPIO_NUM}/direction
echo ${GPIO_NUM} > /sys/class/gpio/gpio${GPIO_NUM}/value

while [ 1 ]; do

    for i in `seq 0 3`; do
        echo 1 > /sys/class/gpio/gpio${GPIO_NUM}/value
        usleep ${DELAY_MS}000
        echo 0 > /sys/class/gpio/gpio${GPIO_NUM}/value
        usleep ${DELAY_MS}000
    done

    sleep 1

done

echo ${GPIO_NUM} > /sys/class/gpio/unexport
