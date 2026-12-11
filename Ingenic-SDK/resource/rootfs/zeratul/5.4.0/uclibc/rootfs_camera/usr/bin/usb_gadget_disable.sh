#!/bin/sh
# 通用 USB gadget 销毁脚本

G=/sys/kernel/config/usb_gadget/g1

# 1. unbind（最重要）
[ -e ${G}/UDC ] && echo "" > ${G}/UDC 2>/dev/null

# 2. 停 adbd
killall adbd 2>/dev/null || true
sleep 1

# 3. umount ffs
mountpoint -q /dev/usb-ffs/adb && umount /dev/usb-ffs/adb
rmdir /dev/usb-ffs/adb 2>/dev/null

# 4. 清理 gadget（允许失败）
rm -f ${G}/configs/c.1/ffs.adb
rm -f ${G}/configs/c.1/mass_storage.0

rmdir ${G}/configs/c.1/strings/0x409 2>/dev/null
rmdir ${G}/configs/c.1 2>/dev/null

rmdir ${G}/strings/0x409 2>/dev/null

rmdir ${G}/functions/ffs.adb 2>/dev/null
rmdir ${G}/functions/mass_storage.0 2>/dev/null

rmdir ${G} 2>/dev/null

echo "USB gadget disabled"

