#!/bin/sh

if [ -f "/system/bin/daemon" ]; then
    cp /system/bin/daemon /tmp
    cp /system/bin/version /tmp
    cd /tmp
    ./daemon&
else
    # 按优先级 eth0 -> usb0 -> wlan0 选择存在的网络接口后执行 udhcpc
    for iface in eth0 usb0 wlan0; do
        if [ -d "/sys/class/net/$iface" ]; then
            udhcpc -i "$iface" &
            break
        fi
    done
fi

cp /system/init/setir  /tmp/

echo 1 > /proc/sys/vm/overcommit_memory

cd /system/init/
/system/init/start.sh
