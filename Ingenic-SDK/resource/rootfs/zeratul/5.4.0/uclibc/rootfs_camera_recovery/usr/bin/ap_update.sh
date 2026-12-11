#!/bin/sh

UPDATE_AP_SSID=Zeratul_Recovery

## Enable AP
killall udhcpd
udhcpd /etc/udhcpd.conf &
apmode --ssid=${UPDATE_AP_SSID}

mkdir -p /tmp/ftp
tcpsvd 0 21 ftpd -w /tmp/ftp/ &

cd /tmp/ftp/
TIMEOUT=240

while [[ "$TIMEOUT" != 0 ]]
do
    md5sum -c UPDATE.md5
    if [ $? -ne 0 ]; then
	echo "Wait Update, ${TIMEOUT}"
	sleep 1
	let "TIMEOUT-=1"
	continue
    else
	tf_update.sh /tmp/ftp/
	break
    fi
done
