#!/bin/sh

SD_MOUNT="/tmp/mnt/sdcard"
SD_DEV="/dev/mmcblk0p1"

sleep 1

rm -rf /tmp/mnt/sdcard/*

umount "$SD_MOUNT"
if mountpoint -q "$SD_MOUNT"; then
    umount -l "$SD_MOUNT"
fi

rm -rf /config/hecsion.data
sync
