#!/bin/sh
gpiotool B 15 out1
insmod_usb_4g
sleep 1
udhcpc -i usb0
