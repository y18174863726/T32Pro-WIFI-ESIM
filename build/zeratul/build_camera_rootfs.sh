#!/bin/bash

if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo -e "\033[31m"[ERROR]Please run source at top of zeratul project"\033[0m"
    exit 1
fi

if [ ! -d ${ZRT_ENV_OUT_CAMERA_DIR} ]; then
	mkdir -p ${ZRT_ENV_OUT_CAMERA_DIR}
fi

BUILD_DRIVERS=false
BUILD_APPS=false
COPY_USERLAND_BIN=false
BUILD_OUT_CAMERA_ROOTFS=false
BUILD_WITH_ROOT=false
ROOTFS_COMP_TYPE="lzma"
#Remove# unnecessary Ko in rootfs and put# to system partition,Please and `PUT_SYSTEM_KO` keep# same
REMOVE_ROOTFS_KO=(nfs.ko nfsve.ko nfsv3.ko lockd.ko sunrpc.ko grace.ko)
while getopts "rfcbot:" arg
do
    case $arg in
        r)
            BUILD_WITH_ROOT=true
            ;;
        f)
            BUILD_DRIVERS=true
            ;;
        c)
            COPY_USERLAND_BIN=true
            ;;
        b)
            BUILD_APPS=true
            ;;
        o)
            BUILD_OUT_CAMERA_ROOTFS=true
            ;;
        t)
            ROOTFS_COMP_TYPE="$OPTARG"
            ;;
        ?)
            echo "unkonw argument"
            exit 1
            ;;
    esac
done

# Only execute mknod command when -r parameter is specified
if [ ${BUILD_WITH_ROOT} = true ]; then
    echo "Requesting root privileges..."
    if ! sudo -v 2>/dev/null; then
        logger_info error_info "Failed to obtain sudo privileges, please check password or permissions"
        exit 1
    fi
    echo "Sudo privileges obtained"

    # Check if _rootfs_camera directory exists
    if [ ! -d ${ZRT_ENV_OUT_CAMERA_DIR}/_rootfs_camera ]; then
        logger_info error_info "_rootfs_camera directory does not exist, please run build without -r first"
        exit 1
    fi

    cd ${ZRT_ENV_OUT_CAMERA_DIR}/_rootfs_camera
    logger_info normal_info "Creating device nodes..."
    sudo mknod -m 660 ./dev/console            c   5   1
    sudo mknod -m 660 ./dev/cpu_dma_latency    c  10   52
    sudo mknod -m 660 ./dev/dsp                c  10  79
    sudo mknod -m 660 ./dev/framechan0         c  10  60
    sudo mknod -m 660 ./dev/framechan1         c  10  59
    sudo mknod -m 660 ./dev/framechan2         c  10  58
    sudo mknod -m 660 ./dev/full               c   1   7
    sudo mknod -m 660 ./dev/ipu                c  10  56
    sudo mknod -m 660 ./dev/isp-m0             c  10  61
    sudo mknod -m 660 ./dev/kern_enc           c  10  57
    sudo mknod -m 660 ./dev/ingenic_sfc0       c 238   0
    sudo mknod -m 660 ./dev/kmem               c   1   2
    sudo mknod -m 660 ./dev/kmsg               c   1  11
    sudo mknod -m 660 ./dev/log_main           c  10  54
    sudo mknod -m 660 ./dev/loop-control       c  10 237
    sudo mknod -m 660 ./dev/loop0              b   7   0
    sudo mknod -m 660 ./dev/loop1              b   7   1
    sudo mknod -m 660 ./dev/mem                c   1   1
    sudo mknod -m 660 ./dev/misc-ivdc          c  10  70
    sudo mknod -m 660 ./dev/mtd0               c  90   0
    sudo mknod -m 660 ./dev/mtd0ro             c  90   1
    sudo mknod -m 660 ./dev/mtd1               c  90   2
    sudo mknod -m 660 ./dev/mtd1ro             c  90   3
    sudo mknod -m 660 ./dev/mtd2               c  90   4
    sudo mknod -m 660 ./dev/mtd2ro             c  90   5
    sudo mknod -m 660 ./dev/mtd3               c  90   6
    sudo mknod -m 660 ./dev/mtd3ro             c  90   7
    sudo mknod -m 660 ./dev/mtd4               c  90   8
    sudo mknod -m 660 ./dev/mtd4ro             c  90   9
    sudo mknod -m 660 ./dev/mtd5               c  90  10
    sudo mknod -m 660 ./dev/mtd5ro             c  90  11
    sudo mknod -m 660 ./dev/mtd6               c  90  12
    sudo mknod -m 660 ./dev/mtd6ro             c  90  13
    sudo mknod -m 660 ./dev/mtd7               c  90  14
    sudo mknod -m 660 ./dev/mtd7ro             c  90  15
    sudo mknod -m 660 ./dev/mtdblock0          b  31   0
    sudo mknod -m 660 ./dev/mtdblock1          b  31   1
    sudo mknod -m 660 ./dev/mtdblock2          b  31   2
    sudo mknod -m 660 ./dev/mtdblock3          b  31   3
    sudo mknod -m 660 ./dev/mtdblock4          b  31   4
    sudo mknod -m 660 ./dev/mtdblock5          b  31   5
    sudo mknod -m 660 ./dev/mtdblock6          b  31   6
    sudo mknod -m 660 ./dev/mtdblock7          b  31   7
    sudo mknod -m 660 ./dev/network_latency    c  10  51
    sudo mknod -m 660 ./dev/network_throughput c  10  50
    sudo mknod -m 660 ./dev/null               c   1   3
    sudo mknod -m 660 ./dev/ptmx               c   5   2
    sudo mknod -m 660 ./dev/ptyp0              c   2   0
    sudo mknod -m 660 ./dev/ptyp1              c   2   1
    sudo mknod -m 660 ./dev/ram0               b   12   0
    sudo mknod -m 660 ./dev/ram1               b   12   1
    sudo mknod -m 660 ./dev/ram2               b   12   2
    sudo mknod -m 660 ./dev/ram3               b   12   3
    sudo mknod -m 660 ./dev/random             c   1   8
    sudo mknod -m 660 ./dev/rmem               c  10  53
    sudo mknod -m 660 ./dev/soc_vpu            c  10  49
    sudo mknod -m 660 ./dev/tty                c   5   0
    sudo mknod -m 660 ./dev/ttyS1              c   4  65
    sudo mknod -m 660 ./dev/ttyp0              c   3   0
    sudo mknod -m 660 ./dev/ttyp1              c   3   1
    sudo mknod -m 660 ./dev/tx-isp             c  10  71
    sudo mknod -m 660 ./dev/urandom            c   1   9
    sudo mknod -m 660 ./dev/watchdog           c  10  130
    sudo mknod -m 660 ./dev/watchdog0          c 252   10
    sudo mknod -m 660 ./dev/zero               c   1   5
    sudo mknod -m 660 ./dev/zram0              b 254   0
    sudo mknod -m 660 ./dev/zram1              b 254   1

    logger_info normal_info "Device nodes created"
    exit 0
fi

logger_info normal_info "Start build camera rootfs"
#Separate compressed file system
if [ ${BUILD_OUT_CAMERA_ROOTFS} = true ]; then
    logger_info normal_info "build out/camera/_rootfs_camera"
    if [ -d ${ZRT_ENV_OUT_CAMERA_DIR}/_rootfs_camera ]; then
        cd ${ZRT_ENV_OUT_CAMERA_DIR}/_rootfs_camera
        find . | cpio -H newc -o > ../rootfs_camera.cpio
        cd ..
        rm -f rootfs_camera.cpio.jzlzma
        cd ${ZRT_ENV_OUT_CAMERA_DIR}
        ${ZRT_ENV_TOOLS_DIR}/mark_rootfs/lzma_enc.sh rootfs_camera.cpio rootfs_camera.cpio.jzlzma
        rm rootfs_camera.cpio
        if [ ! -L ${ZRT_ENV_OUT_CAMERA_ROOTFS_FILE_PATH} ];then
            ln -s ${ZRT_ENV_OUT_CAMERA_DIR}/rootfs_camera.cpio.jzlzma ${ZRT_ENV_OUT_CAMERA_ROOTFS_FILE_PATH}
        fi
        exit 0
    else
        logger_info normal_info "No out/camera/_rootfs_camera , build failed"
        exit 1
    fi
fi


if [ ${BUILD_DRIVERS} = true ]; then
    logger_info normal_info "rebuild camera drivers again"
    ${ZRT_ENV_BUILD_DIR}/build_camera_drivers.sh -f
    if [ $? -ne 0 ]; then
	logger_info normal_info "Camera build drivers error"
	exit 1
    fi
else
    logger_info normal_info "use the drivers that already been built"
fi

cd ${ZRT_ENV_OUT_CAMERA_DIR}
# generate camera rootfs,copy to out/camera/
rm -rf ./_rootfs_camera
cp ${FILESYSTEM_PATH}/rootfs_camera ./_rootfs_camera -r
find ./_rootfs_camera -name .git\* | xargs rm -rf
#enter the rootfs directory
cd _rootfs_camera

sed -i "s/export TRANSFER_MODE=/export TRANSFER_MODE=${ZRT_ENV_TRANSFER_MODE}/g" etc/init.d/rcS
sed -i "s/export PRODUCT_MODE=/export PRODUCT_MODE=${ZRT_ENV_PRODUCT_MODE}/g" etc/init.d/rcS
sed -i "s/export SENSOR=/export SENSOR=${ZRT_ENV_SENSOR}/g" etc/init.d/rcS
sed -i "s/export SOC_TYPE=/export SOC_TYPE=${ZRT_ENV_SOC_TYPE}/g" etc/init.d/rcS
sed -i "s/export FLASH_TYPE=/export FLASH_TYPE=${ZRT_ENV_FLASH_TYPE}/g" etc/init.d/rcS

#
#sudo mknod -m 660 ./dev/avpu c 251, 0
#sudo mknod -m 660 ./dev/console c 5, 1
#sudo mknod -m 660 ./dev/cpu_dma_latency c 10, 74
#sudo mknod -m 660 ./dev/dbox c 10, 78
#sudo mknod -m 660 ./dev/dsp c 10, 79
#sudo mknod -m 660 ./dev/framechan0 c 10, 64
#sudo mknod -m 660 ./dev/framechan1 c 10, 65
#sudo mknod -m 660 ./dev/framechan2 c 10, 66
#sudo mknod -m 660 ./dev/full c 1, 7
#sudo mknod -m 660 ./dev/ipu c 10, 81
#sudo mknod -m 660 ./dev/isp-m0 c 10, 67
#sudo mknod -m 660 ./dev/kmsg c 1, 11
#sudo mknod -m 660 ./dev/kmem c 1, 2
#sudo mknod -m 660 ./dev/log_main c 10, 71
#sudo mknod -m 660 ./dev/loop-control c 10, 237
#sudo mknod -m 660 ./dev/loop0 b 7, 0
#sudo mknod -m 660 ./dev/loop1 b 7, 1
#sudo mknod -m 660 ./dev/mem c 1, 1
#sudo mknod -m 660 ./dev/misc-ivdc c 10, 68
#sudo mknod -m 660 ./dev/mtd0 c 90, 0
#sudo mknod -m 660 ./dev/mtd0ro c 90, 1
#sudo mknod -m 660 ./dev/mtd1 c 90, 2
#sudo mknod -m 660 ./dev/mtd1ro c 90, 3
#sudo mknod -m 660 ./dev/mtd2 c 90, 4
#sudo mknod -m 660 ./dev/mtd2ro c 90, 5
#sudo mknod -m 660 ./dev/mtd3 c 90, 6
#sudo mknod -m 660 ./dev/mtd3ro c 90, 7
#sudo mknod -m 660 ./dev/mtd4 c 90, 8
#sudo mknod -m 660 ./dev/mtd4ro c 90, 9
#sudo mknod -m 660 ./dev/mtd5 c 90, 10
#sudo mknod -m 660 ./dev/mtd5ro c 90, 11
#sudo mknod -m 660 ./dev/mtd6 c 90, 12
#sudo mknod -m 660 ./dev/mtd6ro c 90, 13
#sudo mknod -m 660 ./dev/mtd7 c 90, 14
#sudo mknod -m 660 ./dev/mtd7ro c 90, 15
#sudo mknod -m 660 ./dev/mtdblock0 b 31, 0
#sudo mknod -m 660 ./dev/mtdblock1 b 31, 1
#sudo mknod -m 660 ./dev/mtdblock2 b 31, 2
#sudo mknod -m 660 ./dev/mtdblock3 b 31, 3
#sudo mknod -m 660 ./dev/mtdblock4 b 31, 4
#sudo mknod -m 660 ./dev/mtdblock5 b 31, 5
#sudo mknod -m 660 ./dev/mtdblock6 b 31, 6
#sudo mknod -m 660 ./dev/mtdblock7 b 31, 7
#sudo mknod -m 660 ./dev/network_latency c 10, 76
#sudo mknod -m 660 ./dev/network_throughput c 10, 77
#sudo mknod -m 660 ./dev/null c 1, 3
#sudo mknod -m 660 ./dev/ptmx c 5, 2
#sudo mknod -m 660 ./dev/ram0 b 1, 0
#sudo mknod -m 660 ./dev/ram1 b 1, 1
#sudo mknod -m 660 ./dev/ram2 b 1, 2
#sudo mknod -m 660 ./dev/ram3 b 1, 3
#sudo mknod -m 660 ./dev/random c 1, 8
#sudo mknod -m 660 ./dev/rfkill c 10, 82
#sudo mknod -m 660 ./dev/rmem c 10, 83
#sudo mknod -m 660 ./dev/snapshot c 10, 231
#sudo mknod -m 660 ./dev/soc_vpu c 10, 84
#sudo mknod -m 660 ./dev/tisp c 253, 0
#sudo mknod -m 660 ./dev/tty c 5, 0
#sudo mknod -m 660 ./dev/ttyS1 c 4, 65
#sudo mknod -m 660 ./dev/tx-isp c 10, 69
#sudo mknod -m 660 ./dev/urandom c 1, 9
#sudo mknod -m 660 ./dev/zero c 1, 5
#sudo mknod -m 660 ./dev/zram0 b 254, 0
#sudo mknod -m 660 ./dev/zram1 b 254, 1
#

#enter the kernel directory
cd ${ZRT_ENV_KERNEL_DIR}

KERNELRELEASE=`cat include/config/kernel.release 2> /dev/null`
if [[ "$KERNELRELEASE" != *"$ZRT_ENV_KERNEL_RELEASE"* ]]; then
	logger_info error_info "Please enter ./build/build_camera_rootfs -f, kernel version ${KERNELRELEASE} != ${ZRT_ENV_KERNEL_RELEASE}"
	exit 1
fi
#return to the previous directory
cd -
rm ./lib/modules/* -rf
mkdir ./lib/modules/${KERNELRELEASE}

# copy in kernel source drivers
find ${ZRT_ENV_KERNEL_DIR}/_modules -name *.ko | xargs -i cp {} ./lib/modules/${KERNELRELEASE}/

# remove the ko u dont' want,
for i in ${REMOVE_ROOTFS_KO[*]}; do
    rm ./lib/modules/${KERNELRELEASE}/$i > /dev/null 2>&1
    logger_info normal_info "remove rootfs $i"
done
# copy prebuilt mmc ko
# user kernel mmc drivers
#cp ${ZRT_ENV_DRIVERS_DIR}/mmc/${ZRT_ENV_KERNEL_RELEASE}/* ./lib/modules/${KERNELRELEASE}/


# strip debug
mips-linux-gnu-strip --strip-debug ./lib/modules/${KERNELRELEASE}/*

# link
cd ./lib/modules/${KERNELRELEASE}/
for i in ${REMOVE_ROOTFS_KO[*]}; do
    if [ -n "$(find ${ZRT_ENV_KERNEL_DIR}/_modules -name $i -print -quit)" ]; then
        ln -s /system/lib/modules/$i $i
        logger_info normal_info "Create $i symlink to system"
    fi
done
cd ..
ln -s ./${KERNELRELEASE}/* .

# pack and compress
cd ${ZRT_ENV_OUT_CAMERA_DIR}/_rootfs_camera
find . | cpio -H newc -o > ../rootfs_camera.cpio
cd ..

rm -f ${ZRT_ENV_OUT_CAMERA_ROOTFS_FILE_PATH}
if [ $ROOTFS_COMP_TYPE = "lzma" ]; then
    rm -f rootfs_camera.cpio.jzlzma
    cd ${ZRT_ENV_OUT_CAMERA_DIR}
    ${ZRT_ENV_TOOLS_DIR}/mark_rootfs/lzma_enc.sh rootfs_camera.cpio rootfs_camera.cpio.jzlzma
	crc32 rootfs_camera.cpio
    rm rootfs_camera.cpio

    ln -s ${ZRT_ENV_OUT_CAMERA_DIR}/rootfs_camera.cpio.jzlzma ${ZRT_ENV_OUT_CAMERA_ROOTFS_FILE_PATH}

elif [ $ROOTFS_COMP_TYPE = "lzo" ]; then
    rm -f rootfs_camera.cpio.lzo
    lzop -9 -f rootfs_camera.cpio -o rootfs_camera.cpio.lzo
    cd ${ZRT_ENV_OUT_CAMERA_DIR}
    ${ZRT_ENV_TOOLS_DIR}/mark_rootfs/mark_rootfs_lzo rootfs_camera.cpio.lzo
    rm rootfs_camera.cpio

    ln -s ${ZRT_ENV_OUT_CAMERA_DIR}/rootfs_camera.cpio.lzo ${ZRT_ENV_OUT_CAMERA_ROOTFS_FILE_PATH}
else
    logger_info error_info "Error selecting compression type"
fi

logger_info normal_info "Generate Camera rootfs: ${ZRT_ENV_OUT_CAMERA_ROOTFS_FILE_PATH}"
