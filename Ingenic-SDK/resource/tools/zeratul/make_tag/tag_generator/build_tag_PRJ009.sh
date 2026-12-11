#!/bin/bash
TAG_SENSOR_NUM=`sed -n 's/^#define CONFIG_CAMERA_NUMS \([^ ]*\).*/\1/p' ./config.h`
TAG_I2C_NUM=`sed -n 's/^#define CONFIG_I2C_NUM \([^ ]*\).*/\1/p' ./config.h`
TAG_SOC_TYPE=`sed -n 's/^#define CONFIG_SOC_TYPE \([^ ]*\).*/\1/p' ./config.h`
TAG_UART=`sed -n 's/^#define CONFIG_UART_CONSOLE \([^ ]*\).*/\1/p' ./config.h`
TAG_FLASH_TYPE=`sed -n 's/^#define CONFIG_FLASH_TYPE \([^ ]*\).*/\1/p' ./config.h`
TAG_QUIET=`sed -n 's/^#define CONFIG_QUIET_TYPE \([^ ]*\).*/\1/p' ./config.h`
QUIET=$TAG_QUIET
SOC_TYPE=$TAG_SOC_TYPE
FLASH_TYPE=$TAG_FLASH_TYPE
I2C_NUM=$TAG_I2C_NUM
SENSOR_NUM=$TAG_SENSOR_NUM
UART=$TAG_UART
CURR=$(pwd)
DDR_CAPACITY=${ZRT_ENV_DDR_CAPACITY:-1G}

#######################################################
#If kernel printing is enabled, please source debug and open kernel Eayly printk
#If you need to modify the partition information, please modify the relevant contents of @CMDLINE, and note that the size and offset of @BOOTINFO should be consistent with @CMDLINE
#######################################################

##More examples##
#double system:
#   BOOTINFO="SFC0:kernel=4M@0x80000 rootfs=2M@0x480000 kernel2=4M@0x680000 rootfs2=2M@0xa80000"
#double sfc&system:
#   BOOTINFO="SFC0:kernel=4M@0x480000 kernel2=4M@0x880000;SFC1:rootfs=2M@0x0 rootfs2=2M@0x200000"
#   BOOTINFO="SFC0:kernel=4M@0x480000 rootfs=2M@0x680000;SFC1:kernel2=4M@0x0 rootfs2=2M@0x400000"
#double sfc:
#   CMDLINE="... mtdparts=sfc0_nor:256K(boot),256K(tag),3M(rootfs),4M(recovery),3M(system),512K(config),16M@0(all);sfc1_nor:3M(kernel),16M@0(all) lpj=5984256 ${QUIET}"
#   BOOTINFO="SFC0:rootfs=3M@0x80000;SFC1:kernel=3M@0x0"

#######################################################
#           If the chip selected is PRJ009zn          #
#######################################################
if [ ${SOC_TYPE} = PRJ009ZL ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
		ENVINFO="senv;[HW];init_vw=2560;init_vh=1440;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_mmc:1024K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
		BOOTINFO="MMC0:kernel=4M@0x180000 rootfs=3M@0x580000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi

#######################################################
#           If the chip selected is PRJ009zn          #
#######################################################
if [ ${SOC_TYPE} = PRJ009ZN ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		if [ ${TAG_SENSOR_NUM} = 4 ]; then
			CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),768K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0x100000 rootfs=3M@0x500000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=1;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=1;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=1;init_vw_ch9=1920;init_vh_ch9=1080;nrvbs_ch9=1;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		else
			CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),4M(recovery),18M(system),2M(config),32M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
			ENVINFO="senv;[HW];init_vw=1600;init_vh=1200;init_max_vw=3280;init_max_vh=2160;nrvbs=2;joint_ch0=0;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;joint_ch3=0;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		fi
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_mmc:1024K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
		BOOTINFO="MMC0:kernel=4M@0x180000 rootfs=3M@0x580000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi


#######################################################
#           If the chip selected is PRJ009zx          #
#######################################################
# ZX is the 2Gbit DDR3 variant of ZN (boards.cfg: DDR3_2G_1066), so mem+rmem is
# 128M+128M instead of 64M+64M, everything else follows the ZN layout.
if [ ${SOC_TYPE} = PRJ009ZX ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		if [ ${TAG_SENSOR_NUM} = 4 ]; then
			CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),768K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0x100000 rootfs=3M@0x500000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=1;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=1;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=1;init_vw_ch9=1920;init_vh_ch9=1080;nrvbs_ch9=1;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		else
			CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;joint_ch0=0;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;joint_ch3=0;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		fi
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_mmc:1024K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
		BOOTINFO="MMC0:kernel=4M@0x180000 rootfs=3M@0x580000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi


#######################################################
#           If the chip selected is PRJ009a           #
#######################################################
if [ ${SOC_TYPE} = PRJ009A ]; then
	if [ "$DDR_CAPACITY" = "2G" ]; then
		if [ ${FLASH_TYPE} = NOR ]; then
			if [ ${TAG_SENSOR_NUM} = 4 ]; then
				CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),768K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
				BOOTINFO="SFC0:kernel=4M@0x100000 rootfs=3M@0x500000"
				ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=1;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=1;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=1;init_vw_ch9=1920;init_vh_ch9=1080;nrvbs_ch9=1;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
			else
				CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
				BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
				ENVINFO="senv;[HW];init_vw=3840;init_vh=2160;nrvbs=2;joint_ch0=0;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;joint_ch3=0;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
			fi
		elif [ ${FLASH_TYPE} = NAND ]; then
			CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		elif [ ${FLASH_TYPE} = EMMC ]; then
			CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_mmc:1024K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="MMC0:kernel=4M@0x180000 rootfs=3M@0x580000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		else
			echo "\033[31m"[INFO]flash type not support"\033[0m"
			exit 1
		fi
	else
		if [ ${FLASH_TYPE} = NOR ]; then
			if [ ${TAG_SENSOR_NUM} = 4 ]; then
				CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),768K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
				BOOTINFO="SFC0:kernel=4M@0x100000 rootfs=3M@0x500000"
				ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=1;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=1;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=1;init_vw_ch9=1920;init_vh_ch9=1080;nrvbs_ch9=1;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
			else
				CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
				BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
				ENVINFO="senv;[HW];init_vw=3840;init_vh=2160;nrvbs=2;joint_ch0=0;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;joint_ch3=0;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
			fi
		elif [ ${FLASH_TYPE} = NAND ]; then
			CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		elif [ ${FLASH_TYPE} = EMMC ]; then
			CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_mmc:1024K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="MMC0:kernel=4M@0x180000 rootfs=3M@0x580000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		else
			echo "\033[31m"[INFO]flash type not support"\033[0m"
			exit 1
		fi
	fi
fi


#######################################################
#           If the chip selected is PRJ009vl          #
#######################################################
if [ ${SOC_TYPE} = PRJ009VL ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),256K(tag),3M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all);sfc1_nand:20M(data1),20M(data2),20M(data3),-(data4) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=3M@0x80000 rootfs=3M@0x380000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi



#######################################################
#           If the chip selected is PRJ009vn          #
#######################################################
if [ ${SOC_TYPE} = PRJ009VN ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		if [ ${TAG_SENSOR_NUM} = 4 ]; then
			CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),768K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0x100000 rootfs=3M@0x500000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=1;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=1;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=1;init_vw_ch9=1920;init_vh_ch9=1080;nrvbs_ch9=1;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		else
			CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		fi
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=64M@0x0 rmem=64M@0x4000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),256K(tag),3M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all);sfc1_nand:20M(data1),20M(data2),20M(data3),-(data4) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=3M@0x80000 rootfs=3M@0x380000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi


#######################################################
#           If the chip selected is PRJ009vx          #
#######################################################
# VX is the 2Gbit DDR3 variant of VN (boards.cfg: DDR3_2G_933), so mem+rmem is
# 128M+128M instead of 64M+64M, everything else follows the VN layout.
if [ ${SOC_TYPE} = PRJ009VX ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		if [ ${TAG_SENSOR_NUM} = 4 ]; then
			CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),768K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0x100000 rootfs=3M@0x500000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=1;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=1;init_vw_ch6=1920;init_vh_ch6=1080;nrvbs_ch6=1;init_vw_ch9=1920;init_vh_ch9=1080;nrvbs_ch9=1;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		else
			CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
			BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
			ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
		fi
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=128M@0x0 rmem=128M@0x8000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),256K(tag),3M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all);sfc1_nand:20M(data1),20M(data2),20M(data3),-(data4) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=3M@0x80000 rootfs=3M@0x380000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi


#######################################################
#           If the chip selected is PRJ009dl          #
#######################################################
if [ ${SOC_TYPE} = PRJ009DL ]; then
	if [ ${FLASH_TYPE} = NOR ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),512K(tag),4M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all) lpj=5984256 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0xC0000 rootfs=3M@0x4C0000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = NAND ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nand:1M(boot),1M(tag),4M(kernel),4M(rootfs),5M(recovery),20M(system),8M(config),128M@0(all) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=4M@0x200000 rootfs=4M@0x600000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	elif [ ${FLASH_TYPE} = EMMC ]; then
		CMDLINE="console=${UART},115200n8 mem=32M@0x0 rmem=32M@0x2000000 root=/dev/ram0 rw rdinit=/linuxrc mtdparts=sfc0_nor:256K(boot),256K(tag),3M(kernel),3M(rootfs),3M(recovery),3M(system),512K(config),16M@0(all);sfc1_nand:20M(data1),20M(data2),20M(data3),-(data4) lpj=11968512 ${QUIET}"
		BOOTINFO="SFC0:kernel=3M@0x80000 rootfs=3M@0x380000"
		ENVINFO="senv;[HW];init_vw=1920;init_vh=1080;nrvbs=2;init_vw_ch3=1920;init_vh_ch3=1080;nrvbs_ch3=2;sensor_num=${SENSOR_NUM};rootfs_late_load;i2c_num=${I2C_NUM};eenv;"
	else
		echo "\033[31m"[INFO]flash type not support"\033[0m"
		exit 1
	fi
fi


USER0="senv;USER0;eenv;"




for s in $(seq 0 7); do
	ABS_DIR=$(pwd)
	FIND="#define CONFIG_SENSOR"
	FIND_NUM=${FIND}${s}
	NAME=$(sed -n "s/${FIND_NUM} \([^ ]*\).*/\1/p" ./config.h)
	if [ -n "$NAME" ]; then
		eval "SENSOR_NAME_LIST='${SENSOR_NAME_LIST}_${NAME}'"
		eval "SENSOR${s}_INIT_LIST='${ABS_DIR}/sensor_init_setting/PRJ009_${NAME}_init.bin'"
		eval "SENSOR${s}_AETABLE_LIST='${ABS_DIR}/sensor_start_table/${NAME}_ae_table.bin'"
		# Pass the path through even when the file is missing, so tag_generator
		# can warn about it the same way it does for a missing riscv fw.
		eval "LDC_PATH='${ABS_DIR}/sensor_ldc_bin/${NAME}-ldc-lut.bin'"
		eval "SENSOR${s}_LDC_LIST='${LDC_PATH}'"
		for iq in $(seq 0 4); do
			eval "IQ_NAME='CONFIG_S${s}IQ${iq}_NAME'"
			IQ_PATH=$(sed -n "s/#define ${IQ_NAME} \([^ ]*\).*/\1/p" ./config.h)
			eval "IQ_NAME_LIST=`echo "$IQ_PATH" | awk -v dir="$ABS_DIR/sensor_calibration_bin" '{gsub(/[^,]+/, dir "/" "&"); print}'`"
			if [ -n "${IQ_NAME_LIST}" ]; then
				eval "SENSOR${s}_CALIB_LIST[$iq]="${IQ_NAME_LIST}""
			fi
		done
	fi
done
# (sensor_nuam = 1) #
if [ ${TAG_SENSOR_NUM} -eq 1 ]; then
	# Traverse all sensors and find the corresponding riscv_fw for each sensor.
	FW_INDEX=0
	for s in $(seq 0 3); do
		FIND="#define CONFIG_SENSOR"
		FIND_NUM=${FIND}${s}
		NAME=$(sed -n "s/${FIND_NUM} \([^ ]*\).*/\1/p" ./config.h)
		if [ -n "$NAME" ]; then
			eval "RISCV_FW${FW_INDEX}_PATH='${ABS_DIR}/riscv_fw/riscv_fw_PRJ009_${NAME}.bin'"
			FW_INDEX=$((FW_INDEX + 1))
		fi
	done
	if [ $FW_INDEX -eq 0 ]; then
		echo -e "\e[33m[INFO]No sensor configured, using default firmware.\e[0m"
		eval "RISCV_FW0_PATH='${ABS_DIR}/riscv_fw/riscv_fw_PRJ009_common.bin'"
	fi
else
#（sensor_num > 1) #
	eval "RISCV_FW0_PATH='${ABS_DIR}/riscv_fw/riscv_fw_PRJ009${SENSOR_NAME_LIST}.bin'"
	if [ ! -e "$RISCV_FW0_PATH" ]; then
		echo -e "\e[33m[INFO]RISCV firmware does not exist, using default firmware.\e[0m"
		eval "RISCV_FW0_PATH='${ABS_DIR}/riscv_fw/riscv_fw_PRJ009_common.bin'"
	fi
fi

for i in $(seq 0 3); do
	if [ -n "$(eval echo \${RISCV_FW${i}_PATH})" ]; then
		echo "RISCV_FW${i}_PATH=$(eval echo \${RISCV_FW${i}_PATH})"
	fi
done

#######################################################
#                 make start table                    #
#######################################################
cd ${CURR}/sensor_start_table/
make clean && make
if [ $? -ne 0 ]; then
	echo -e "\033[31m"[ERROR]make sensor start table failed"\033[0m"
	exit 1
fi

#######################################################
#             make sensor init setting                #
#######################################################
cd ${CURR}/sensor_init_setting/
make clean && make
if [ $? -ne 0 ]; then
	echo -e "\033[31m"[ERROR]make sensor init setting failed"\033[0m"
	exit 1
fi

#######################################################
#                 make tag.bin                        #
#######################################################
cd ${CURR}/tag_generator/
make distclean && make tag_generator_host
if [ $? -ne 0 ]; then
	echo -e "\033[31m"[ERROR]tag_generator_PRJ009_host failed"\033[0m"
	exit 1
fi

./tag_generator_host --create --tag_path=tag.bin \
	--cmdline="${CMDLINE}" \
	--bootinfo="${BOOTINFO}" \
	--env="${ENVINFO}" \
	--user0="${USER0}" \
	--fwinfo="${ZRT_ENV_FW_VERSION}" \
	--sensor0_aetab="${SENSOR0_AETABLE_LIST}" \
	--sensor1_aetab="${SENSOR1_AETABLE_LIST}" \
	--sensor2_aetab="${SENSOR2_AETABLE_LIST}" \
	--sensor3_aetab="${SENSOR3_AETABLE_LIST}" \
	--sensor0_init="${SENSOR0_INIT_LIST}" \
	--sensor1_init="${SENSOR1_INIT_LIST}" \
	--sensor2_init="${SENSOR2_INIT_LIST}" \
	--sensor3_init="${SENSOR3_INIT_LIST}" \
	--sensor0_calibration_bin="${SENSOR0_CALIB_LIST[*]}" \
	--sensor1_calibration_bin="${SENSOR1_CALIB_LIST[*]}" \
	--sensor2_calibration_bin="${SENSOR2_CALIB_LIST[*]}" \
	--sensor3_calibration_bin="${SENSOR3_CALIB_LIST[*]}" \
	--sensor0_ldc="${SENSOR0_LDC_LIST}" \
	--sensor1_ldc="${SENSOR1_LDC_LIST}" \
	--sensor2_ldc="${SENSOR2_LDC_LIST}" \
	--sensor3_ldc="${SENSOR3_LDC_LIST}" \
	--riscv_fw0="${RISCV_FW0_PATH}" \
	--riscv_fw1="${RISCV_FW1_PATH}" \
	--riscv_fw2="${RISCV_FW2_PATH}" \
	--riscv_fw3="${RISCV_FW3_PATH}"
if [ $? -ne 0 ]; then
	echo -e "\033[31m"[ERROR]tag_generator_PRJ009_host failed"\033[0m"
	exit 1
fi
#######################################################
#                 Get  result                         #
#######################################################
if [ -s tag.bin ]; then
	echo -e "\033[32m"[INFO]Tag created successfully"\033[0m"
	exit 0
else
	echo -e "\033[31m"[INFO]Tag created failed"\033[0m"
	exit 1
fi
