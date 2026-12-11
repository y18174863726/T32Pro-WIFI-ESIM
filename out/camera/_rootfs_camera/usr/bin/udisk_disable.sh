#!/bin/sh

usb_gadget_disable.sh
rmmod_usb
gpiotool B 11 out1
gpiotool B 15 out1
insmod_usb_4g
