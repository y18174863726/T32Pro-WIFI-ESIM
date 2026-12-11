#!/bin/sh
    echo 4096 > /proc/sys/vm/min_free_kbytes
    echo 1048576 > /proc/sys/vm/dirty_background_bytes
    echo 3145728 > /proc/sys/vm/dirty_bytes
    echo 200 > /proc/sys/vm/vfs_cache_pressure

if [ -d /config/test ]; then
    # µÚÒ»¶Î£º/config/test ´æÔÚ
    /tmp/mnt/sdcard/hler_daemon &
    /tmp/mnt/sdcard/file_catalog_agent &
    updater &
    hecsion-http-daemon &

elif [ -d /config/adb ]; then
    # µÚ¶þ¶Î£º/config/adb ²»´æÔÚ»ò²»ÊÇÄ¿Â¼
    #gpiotool B 23 out0
    #gpiotool B 24 out0
    hecsion-http-daemon &
    file_catalog_agent &
    # qmi8658 &
    updater &

else
	if [ -d /config/fatok ]; then
            mkdir -p /config/adb/
            reboot
        fi
     	if [ ! -d /etc/ESIM ]; then
        	insmod_usb &
        	sleep 1
        	usb_gadget_enable.sh &
        	insmod_wifi
        	echo "start wifi adb"
        	camera-factory 10 &
    	else
        	sleep 1
        	echo "start esim adb"
        	camera-factory 10
        	camera-factory 21
        	camera-factory 22
        	rmmod_usb_4g
        	gpiotool B 11 out0
        	insmod_usb
        	usb_gadget_enable.sh
    	fi
fi
#uart-daemon &
