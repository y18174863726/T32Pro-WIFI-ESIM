#!/bin/sh

echo "Hello Recovery" > /dev/console

echo "start update ..." > /dev/console

tf_update.sh

RET=$?

# 只有 tf_update 明确成功(0) 才清 recovery 进正式环境；
# 其它退出码（保持 recovery 的 11、各步失败的 1/2/5..12）一律保持 recovery。
if [ $RET -eq 0 ]; then
    echo "update success !" > /dev/console
    rm -rf /tmp/mnt/sdcard/upgrade.zip
    tag_env_info --set HW recovery 0
    sleep 1
    tag_env_info --get HW recovery > /dev/console
    sleep 2
    reboot
else
    echo "update failure ! (ret=$RET), keep recovery mode." > /dev/console
    # 不清 recovery，下次开机仍进 recovery 重试（卡插好/包放好后）
    reboot
fi
