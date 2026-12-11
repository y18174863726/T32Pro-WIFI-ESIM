#!/bin/bash
#$1 :input file path
#$2 :output file path
#jz_lzma_out.bin :lzma file
ls -l ${ZRT_ENV_OUT_CAMERA_DIR}/$1
${ZRT_ENV_TOOLS_DIR}/mark_rootfs/lzma -z -k -f -9 ${ZRT_ENV_OUT_CAMERA_DIR}/$1
${ZRT_ENV_TOOLS_DIR}/mark_rootfs/mark_rootfs_lzma ./jz_lzma_out.bin $2
#cp $2 /mnt/hgfs/my_share/
#cp ./jz_lzma_out.bin /mnt/hgfs/my_share/
rm rootfs_camera.cpio.lzma
rm jz_lzma_out.bin
