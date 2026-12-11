#!/bin/sh

rmmod_usb_4g
gpiotool B 11 out0
gpiotool B 15 out0
insmod_usb
usb_gadget_enable.sh