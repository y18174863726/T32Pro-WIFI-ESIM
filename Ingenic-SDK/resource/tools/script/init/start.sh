#!/bin/sh

START_CMD="carrier-server"

DRV_PATH=/lib/modules

check_return() {
	if [ $? -ne 0 ]; then
		echo "err: $1" >&2
		echo exit
		exit 1
	fi
}

SOC_NAME=
SENSOR_NUM=1
ISP_PARAM=
CARRIER_SERVER_PARAM=
IVDC_MEM_LINE=
PRJ008_ISP_CLKNAME=sclka
PRJ008_ISPA_CLKNAME=sclka  # 新增：ISPA时钟源变量
PRJ008_VPU_CLKNAME=sclka   # 新增：VPU时钟源变量
PRJ009_ISP_CLKNAME=sclka
PRJ009_ISPA_CLKNAME=sclka
PRJ009_VPU_CLKNAME=sclka


GC8613A_WIDTH=3840
GC8613A_HEIGHT=2160
GC8613A_BOOT=0
GC8613A_FPS=20
GC8613A_IVDC_MEM_LINE=2160
GC5613_WIDTH=2880
GC5613_HEIGHT=1620
GC5613_BOOT=0
GC5613_FPS=25
GC5613_IVDC_MEM_LINE=810


update_sensor_param() {
    local sensor=$1
    sensor=$(echo "$sensor" | grep -oE '[gscvjxkos][a-z0-9]+' | sed -n '1p' | tr 'a-z' 'A-Z')

    if [ -z "$sensor" ]; then
        echo "Error: update_sensor_param not found sensor"
        return 1
    fi

    local PARAMS="WIDTH HEIGHT BOOT FPS IVDC_MEM_LINE"
    local var_name val
    local WIDTH="" HEIGHT="" BOOT="" FPS="" IVDC_MEM_LINE=""

    for param in $PARAMS; do
        var_name="${sensor}_${param}"
        eval "val=\${$var_name:-}"
        if [ -n "$val" ]; then
            #echo "found: $var_name=$val"
            eval "$param=\$val"
        else
            echo "Warn: not found $var_name"
        fi
    done

    CARRIER_SERVER_PARAM="--sensornum=${SENSOR_NUM} --dm=${SENSOR_NUM} --nrvbs=2"

    if [ -n "$BOOT" ]; then
        if [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot=${BOOT} --sboot2=${BOOT}"
        else
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot=${BOOT}"
        fi
    else
        if [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot=0 --sboot2=0"
        else
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot=0"
        fi
    fi
    if [ -n "$FPS" ]; then
        if [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM}  --fps=${FPS}  --fps2=${FPS}"
        else
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --fps=${FPS}"
        fi
    else
        if [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM}  --fps=15 --fps2=15"
        elif [ "$SENSOR_NUM" -eq 2 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --fps=15"
        else
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --fps=25"
        fi
    fi

    if { [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ]; } && [ -n "$WIDTH" ] && [ -n "$HEIGHT" ]; then
        CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} -w=${WIDTH} -h=${HEIGHT} -w2=${WIDTH} -h2=${HEIGHT}"
    elif { [ "$SENSOR_NUM" -eq 1 ] || [ "$SENSOR_NUM" -eq 2 ]; } && [ -n "$WIDTH" ] && [ -n "$HEIGHT" ]; then
        CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} -w=${WIDTH} -h=${HEIGHT}"
    elif [ "$SENSOR_NUM" -eq 1 ] || [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ]; then
        CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM}"
    fi

    if [ -n "$IVDC_MEM_LINE" ]; then
        ISP_PARAM="${ISP_PARAM} ivdc_mem_line=${IVDC_MEM_LINE}"
    else
        if [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ];then
            ISP_PARAM="${ISP_PARAM} ivdc_mem_line=1620"
        else
            ISP_PARAM="${ISP_PARAM} ivdc_mem_line=810"
        fi
    fi

    return 0
}

update_sensor_param1() {
    local sensor=$1
    sensor=$(echo "$sensor" | grep -oE '[gscvjxkos][a-z0-9]+' | sed -n '1p' | tr 'a-z' 'A-Z')

    sensor="${sensor%S1}"
    if [ -z "$sensor" ]; then
        echo "Error: update_sensor_param not found sensor"
        return 1
    fi

    local PARAMS="WIDTH HEIGHT BOOT FPS IVDC_MEM_LINE"
    local var_name val
    local WIDTH="" HEIGHT="" BOOT="" FPS="" IVDC_MEM_LINE=""

    for param in $PARAMS; do
        var_name="${sensor}_${param}"
        eval "val=\${$var_name:-}"
        if [ -n "$val" ]; then
            #echo "found: $var_name=$val"
            eval "$param=\$val"
        else
            echo "Warn: not found $var_name"
        fi
    done

    if [ -n "$BOOT" ]; then
        if [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot1=${BOOT} --sboot3=${BOOT}"
        elif [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ]; then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot1=${BOOT}"
        fi
    else
        if [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot1=0 --sboot3=0"
        elif [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ]; then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --sboot1=0"
        fi
    fi
    if [ -n "$FPS" ]; then
        if [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM}  --fps1=${FPS}  --fps3=${FPS}"
        elif [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ]; then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --fps1=${FPS}"
        fi
    else
        if [ "$SENSOR_NUM" -eq 4 ];then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM}  --fps1=15 --fps3=15"
        elif [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ]; then
            CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} --fps1=15"
        fi
    fi

    if { [ "$SENSOR_NUM" -eq 4 ]; } && [ -n "$WIDTH" ] && [ -n "$HEIGHT" ]; then
        CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} -w1=${WIDTH} -h1=${HEIGHT} -w3=${WIDTH} -h3=${HEIGHT}"
    elif { [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ]; } && [ -n "$WIDTH" ] && [ -n "$HEIGHT" ]; then
        CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM} -w1=${WIDTH} -h1=${HEIGHT}"
    elif [ "$SENSOR_NUM" -eq 2 ] || [ "$SENSOR_NUM" -eq 3 ] || [ "$SENSOR_NUM" -eq 4 ]; then
        CARRIER_SERVER_PARAM="${CARRIER_SERVER_PARAM}"
    fi

    return 0
}

lsmod | grep "audio" > /dev/null
if [ $? -ne 0 ]; then
    if [ "$SOC_NAME" = "PRJ007" ] || [ "$SOC_NAME" = "PRJ009" ]; then
        insmod ${DRV_PATH/%\//}/audio.ko dmic_enable=1
    else
        insmod ${DRV_PATH/%\//}/audio.ko
    fi
    check_return "insmod audio"
fi

lsmod | grep "tnpu" > /dev/null
if [ $? -ne 0 ]; then
	if [ -f "/lib/modules/tnpu.ko" ]; then
        insmod ${DRV_PATH/%\//}/tnpu.ko
        check_return "insmod tnpu"
	fi
fi

insmod_one_sensor()
{
    echo 1 >/proc/jz/sinfo/info
    check_return "start sinfo"

    SENSOR_INFO=`cat /proc/jz/sinfo/info`
    check_return "get sensor type"
    echo ${SENSOR_INFO}

    SENSOR=${SENSOR_INFO#*:}

    update_sensor_param "$SENSOR"

    if [ "$SOC_NAME" = "PRJ008" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ008_ISP_CLKNAME} isp_clk=380000000 clka_name=${PRJ008_ISPA_CLKNAME} isp_clka=500000000 clkv_name=${PRJ008_VPU_CLKNAME} isp_clkv=380000000 direct_mode=${SENSOR_NUM}"
    elif [ "$SOC_NAME" = "PRJ009" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ009_ISP_CLKNAME} isp_clk=600000000 clka_name=${PRJ009_ISPA_CLKNAME} isp_clka=600000000 clkv_name=${PRJ009_VPU_CLKNAME} isp_clkv=600000000 direct_mode=${SENSOR_NUM} isp_memopt=0x7"
    else
        ISP_PARAM="${ISP_PARAM} clk_name=mpll isp_clk=225000000 direct_mode=${SENSOR_NUM}"
    fi

    lsmod | grep "tx_isp" > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/tx-isp-${SOC_NAME}.ko ${ISP_PARAM}
	    check_return "insmod isp drv"
    fi

    lsmod | grep ${SENSOR} > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/sensor_${SENSOR}_${SOC_NAME}.ko
	    check_return "insmod sensor drv"
    fi
    CARRIER_SERVER_PARAM="--st=${SENSOR} ${CARRIER_SERVER_PARAM}"
    echo ${ISP_PARAM}
    echo ${CARRIER_SERVER_PARAM}
}

insmod_double_sensor()
{
    echo 1 >/proc/jz/sinfo/info
    check_return "start sinfo"

    SENSOR_INFO=`cat /proc/jz/sinfo/info`
    check_return "get sensor type"
    echo ${SENSOR_INFO}

    echo 2 >/proc/jz/sinfo/info
    check_return "start sinfos1"

    SENSOR_INFO_S1=`cat /proc/jz/sinfo/infos1`
    check_return "get sensors1 type"
    echo ${SENSOR_INFO_S1}

    SENSOR=${SENSOR_INFO#*:}

    SENSOR_S1=${SENSOR_INFO_S1#*:}

    update_sensor_param "$SENSOR"
    update_sensor_param1 "$SENSOR_S1"

    if [ "$SOC_NAME" = "PRJ008" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ008_ISP_CLKNAME} isp_clk=380000000 clka_name=${PRJ008_ISPA_CLKNAME} isp_clka=500000000 clkv_name=${PRJ008_VPU_CLKNAME} isp_clkv=380000000 isp_cache_line=1620 direct_mode=${SENSOR_NUM}"
    elif [ "$SOC_NAME" = "PRJ009" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ009_ISP_CLKNAME} isp_clk=600000000 clka_name=${PRJ009_ISPA_CLKNAME} isp_clka=600000000 clkv_name=${PRJ009_VPU_CLKNAME} isp_clkv=600000000 isp_cache_line=1620 direct_mode=${SENSOR_NUM}"
    else
        ISP_PARAM="${ISP_PARAM} clk_name=mpll isp_clk=225000000 isp_clka=500000000 isp_clks=500000000 isp_clkv=500000000 isp_cache_line=1620 direct_mode=${SENSOR_NUM}"
    fi
    lsmod | grep "tx_isp" > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/tx-isp-${SOC_NAME}.ko ${ISP_PARAM}
	    check_return "insmod isp drv"
    fi

    lsmod | grep ${SENSOR} > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/sensor_${SENSOR}_${SOC_NAME}.ko
	    check_return "insmod sensor drv"
    fi
    lsmod | grep ${SENSOR_S1} > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S1}_${SOC_NAME}.ko
	    check_return "insmod sensor drv"
    fi
    CARRIER_SERVER_PARAM="--st=${SENSOR} --st1=${SENSOR_S1} ${CARRIER_SERVER_PARAM}"
    echo ${ISP_PARAM}
    echo ${CARRIER_SERVER_PARAM}

}

insmod_third_sensor()
{
    echo 1 >/proc/jz/sinfo/info
    check_return "start sinfo"

    SENSOR_INFO=`cat /proc/jz/sinfo/info`
    check_return "get sensor type"
    echo ${SENSOR_INFO}

    echo 2 >/proc/jz/sinfo/info
    check_return "start sinfos1"

    SENSOR_INFO_S1=`cat /proc/jz/sinfo/infos1`
    check_return "get sensors1 type"
    echo ${SENSOR_INFO_S1}

    SENSOR=${SENSOR_INFO#*:}

    SENSOR_S1=${SENSOR_INFO_S1#*:}

    SENSOR_S2="${SENSOR}s2"

    update_sensor_param "$SENSOR"
    update_sensor_param1 "$SENSOR_S1"

    if [ "$SOC_NAME" = "PRJ008" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ008_ISP_CLKNAME} isp_clk=380000000 clka_name=${PRJ008_ISPA_CLKNAME} isp_clka=500000000 clkv_name=${PRJ008_VPU_CLKNAME} isp_clkv=380000000 isp_cache_line=2160 direct_mode=${SENSOR_NUM}"
    elif [ "$SOC_NAME" = "PRJ009" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ009_ISP_CLKNAME} isp_clk=600000000 clka_name=${PRJ009_ISPA_CLKNAME} isp_clka=600000000 clkv_name=${PRJ009_VPU_CLKNAME} isp_clkv=600000000 direct_mode=${SENSOR_NUM} isp_cache_line=3500 isp_memopt=0x17 ivdc_mem_line=3000 ivdc_mem_stride=4096"
    else
        ISP_PARAM="${ISP_PARAM} clk_name=mpll isp_clk=225000000 isp_clka=500000000 isp_clks=500000000 isp_clkv=500000000 isp_cache_line=2160 direct_mode=${SENSOR_NUM}"
    fi

    lsmod | grep "tx_isp" > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/tx-isp-${SOC_NAME}.ko ${ISP_PARAM}
	    check_return "insmod isp drv"
    fi

    lsmod | grep ${SENSOR} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR}_${SOC_NAME}.ko mode=1
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    lsmod | grep ${SENSOR_S1} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S1}_${SOC_NAME}.ko mode=0
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S1}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    lsmod | grep ${SENSOR_S2} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S2}_${SOC_NAME}.ko mode=2
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S2}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    CARRIER_SERVER_PARAM="--st=${SENSOR} --st1=${SENSOR_S1} --st2=${SENSOR_S2} ${CARRIER_SERVER_PARAM}"
    echo ${ISP_PARAM}
    echo ${CARRIER_SERVER_PARAM}
}

insmod_four_sensor()
{

    echo 1 >/proc/jz/sinfo/info
    check_return "start sinfo"

    SENSOR_INFO=`cat /proc/jz/sinfo/info`
    check_return "get sensor type"
    echo ${SENSOR_INFO}

    echo 2 >/proc/jz/sinfo/info
    check_return "start sinfos1"

    SENSOR_INFO_S1=`cat /proc/jz/sinfo/infos1`
    check_return "get sensors1 type"
    echo ${SENSOR_INFO_S1}

    SENSOR=${SENSOR_INFO#*:}

    SENSOR_S1=${SENSOR_INFO_S1#*:}

    SENSOR_S2="${SENSOR}s2"
    SENSOR_S3="${SENSOR_S1%s1}s3"

    update_sensor_param "$SENSOR"
    update_sensor_param1 "$SENSOR_S1"

    if [ "$SOC_NAME" = "PRJ008" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ008_ISP_CLKNAME} isp_clk=380000000 clka_name=${PRJ008_ISPA_CLKNAME} isp_clka=500000000 clkv_name=${PRJ008_VPU_CLKNAME} isp_clkv=380000000 isp_cache_line=2160 direct_mode=${SENSOR_NUM}"
    elif [ "$SOC_NAME" = "PRJ009" ];then
        ISP_PARAM="${ISP_PARAM} clk_name=${PRJ009_ISP_CLKNAME} isp_clk=600000000 clka_name=${PRJ009_ISPA_CLKNAME} isp_clka=600000000 clkv_name=${PRJ009_VPU_CLKNAME} isp_clkv=600000000 direct_mode=${SENSOR_NUM} isp_cache_line=3500 isp_memopt=0x17 ivdc_mem_line=3000 ivdc_mem_stride=4096"
    else
        ISP_PARAM="${ISP_PARAM} clk_name=mpll isp_clk=225000000 isp_clka=500000000 isp_clks=500000000 isp_clkv=500000000 isp_cache_line=2160 direct_mode=${SENSOR_NUM}"
    fi
    lsmod | grep "tx_isp" > /dev/null
    if [ $? -ne 0 ] ;then
	    insmod ${DRV_PATH/%\//}/tx-isp-${SOC_NAME}.ko ${ISP_PARAM}
	    check_return "insmod isp drv"
    fi
    lsmod | grep ${SENSOR} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR}_${SOC_NAME}.ko mode=1
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    lsmod | grep ${SENSOR_S1} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S1}_${SOC_NAME}.ko mode=1
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S1}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    lsmod | grep ${SENSOR_S2} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S2}_${SOC_NAME}.ko mode=2
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S2}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    lsmod | grep ${SENSOR_S3} > /dev/null
    if [ $? -ne 0 ] ;then
        if [ "$SOC_NAME" = "PRJ009" ]; then
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S3}_${SOC_NAME}.ko mode=2
        else
	        insmod ${DRV_PATH/%\//}/sensor_${SENSOR_S3}_${SOC_NAME}.ko
        fi
	    check_return "insmod sensor drv"
    fi
    CARRIER_SERVER_PARAM="--st=${SENSOR} --st1=${SENSOR_S1} --st2=${SENSOR_S2} --st3=${SENSOR_S3} ${CARRIER_SERVER_PARAM}"
    echo ${ISP_PARAM}
    echo ${CARRIER_SERVER_PARAM}
}

lsmod | grep "sinfo" > /dev/null
if [ $? -ne 0 ] ;then
	insmod ${DRV_PATH/%\//}/sinfo.ko
	check_return "insmod sinfo"
fi
echo $SENSOR_NUM

case "$SENSOR_NUM" in
    1)
        echo "insmod_one_sensor"
        insmod_one_sensor
        ;;
    2)
        echo "insmod_double_sensor"
        insmod_double_sensor
        ;;
    3)
        echo "insmod_third_sensor"
        insmod_third_sensor
        ;;
    4)
        echo "insmod_four_sensor"
        insmod_four_sensor
        ;;
    *)
        echo "Error： Not supprt '$SENSOR_NUM' sesnors"
        ;;
esac

# 轮询等待网络接口节点出现（最多 100 秒，适配 USB/wifi 晚加载）
NETIF=
for _ in $(seq 1 100); do
    for iface in eth0 usb0 wlan0; do
        if [ -d "/sys/class/net/$iface" ]; then
            NETIF=$iface
            break 2
        fi
    done
    sleep 1
done

# 有节点则等待获取 IP（最多 20 秒）
if [ -n "$NETIF" ]; then
    for _ in $(seq 1 20); do
        if ip addr show $NETIF | grep -q "inet "; then
            break
        fi
        sleep 1
    done
fi

if [ -f "/system/bin/ntpclient" ]; then
    export TZ=CST-8
    cd /system/bin/
    ./ntpclient -s -c 10 -i 10000 -h 203.107.6.88 >/dev/null &
fi

echo ${START_CMD##*/} start
./${START_CMD} ${CARRIER_SERVER_PARAM} &
echo ${START_CMD##*/} exit
