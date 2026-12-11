#!/bin/sh
ifconfig usb0 down
rmmod_usb_4g
gpiotool B 15 out0
