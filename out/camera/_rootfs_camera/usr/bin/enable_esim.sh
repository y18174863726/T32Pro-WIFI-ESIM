#!/bin/sh
#umount_mmc.sh
usb_gadget_disable.sh
#rmmod_mmc
rmmod_usb
insmod_usb_4g
#insmod_mmc
sleep 3
quectel-CM &
