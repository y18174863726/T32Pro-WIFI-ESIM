#!/bin/sh

FIRMWARE="/tmp/mnt/sdcard/firmware.bin"
LOADER="QDloader_mips"
LOG_FILE="/tmp/qdloader.log"

SUCCESS_FLAG="Upgrade module successfully"
USB_ERR_FLAG="/sys/bus/usb/devices/"

gpio_reset() {
    echo "reset GPIO B11"
    gpiotool B 11 out0
    sleep 1
    gpiotool B 11 out1
    sleep 1
}

start_loader() {
    echo "start QDloader_mips"
    : > $LOG_FILE
    $LOADER -f $FIRMWARE > $LOG_FILE 2>&1 &
}

kill_loader() {
    echo "kill QDloader_mips"
    killall QDloader_mips 2>/dev/null
    sleep 1
}

# ===== 首次启动 =====
start_loader
sleep 5

# ===== 首次异常检测（只做一次） =====
if grep -q "$USB_ERR_FLAG" $LOG_FILE; then
    echo "USB abnormal, do reset once"
    kill_loader
    gpio_reset
    start_loader
fi

# ===== 持续监听成功标志（60秒超时） =====
echo "start listening esim-ota update"

TIMEOUT=90
START_TIME=$(date +%s)

while true; do
    NOW=$(date +%s)
    ELAPSED=$((NOW - START_TIME))

    if grep -q "$SUCCESS_FLAG" $LOG_FILE; then
        echo "ota-esim update success"
        exit 0
    fi

    if [ $ELAPSED -ge $TIMEOUT ]; then
        echo "ota-esim update failed: timeout ${TIMEOUT}s"
        exit 1
    fi

    sleep 1
done
