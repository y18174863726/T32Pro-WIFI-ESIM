#ifndef __TAG_GENERA_T23_H
#define __TAG_GENERA_T23_H

#include <stdint.h>
#include <stdbool.h>
#include "../include/tag_common.h"

/**
 *
 * TAG INFO:Start position contains the first 4 bytes
 * ENV INFO:The end position contains the last 4 bytes
 *
 *  /iterm Primary partition\
 *  |    |---------|0KB     |-->TAG_HEAD   (0xa108c309, first 4 bytes)
 *  |    | TAG INFO|        |   +0x0004  struct tag_info_attr, 256B, ends 0x104
 *  |    |  4KB    |        |   +0x0104~ +0x07FF  free
 *  |    |         |        |   +0x0800  VERSION_SAVE, 1KB, "V1.0.0"
 *  |    |---------|3KB     |
 *  |    |---------|3KB     |
 *  |    | SFC INFO|        |   SFC_INIT, 1KB
 *  |    |         |        |   +0x000  sfc_init_info, 20B, do not move
 *  |    |         |        |   +0x014~ +0x2FF  FREE for sfc, 748B
 *  |    |         |        |   +0x300  EXTRA INFO, 128B, tag map
 *  |    |         |        |   +0x380  LDC INFO,   128B, ldc off/size
 *  |    |---------|4KB     |
 *  |    |---------|4KB     |
 *  |    | Sensor  |        |   SENSOR_INIT, 4KB
 *  |    |---------|8KB     |
 *  |    |---------|8KB     |
 *  |    | CMDLINE |        |   4KB
 *  |    |---------|12KB    |
 *  |    |---------|12KB    |
 *  |    |Boot INFO|        |   4KB
 *  |    |---------|16KB    |
 *  |    |---------|16KB    |
 *  |    | AE Table|        |   4KB
 *  |    |---------|20KB    |
 *  |    |---------|20KB    |
 *  |    |  USER0  |        |   4KB
 *  |    |---------|24KB    |
 *  |    |---------|24KB    |
 *  |    | FW INFO |        |   4KB
 *  |    |---------|28KB    |
 *  |    |---------|28KB    |
 *  |    |   ENV   |        |   4KB
 *  |    |---------|32KB    |-->TAG_END    (0x55aacc33, last 4 bytes)
 *  / iterm Backup partition\  (the primary above, shifted by ITERM_BACK_OFFSET)
 *  |    |---------|32KB    |-->TAG_HEAD   (0xa108c309, first 4 bytes)
 *  |    | TAG INFO|        |   +0x0004  struct tag_info_attr, 256B, ends 0x104
 *  |    |  4KB    |        |   +0x0104~ +0x07FF  free
 *  |    |         |        |   +0x0800  VERSION_SAVE, 1KB, "V1.0.0"
 *  |    |---------|35KB    |
 *  |    |---------|35KB    |
 *  |    | SFC INFO|        |   SFC_INIT, 1KB
 *  |    |         |        |   +0x000  sfc_init_info, 20B, do not move
 *  |    |         |        |   +0x014~ +0x2FF  FREE for sfc, 748B
 *  |    |         |        |   +0x300  EXTRA INFO, 128B, tag map
 *  |    |         |        |   +0x380  LDC INFO,   128B, ldc off/size
 *  |    |---------|36KB    |
 *  |    |---------|36KB    |
 *  |    | Sensor  |        |   SENSOR_INIT, 4KB
 *  |    |---------|40KB    |
 *  |    |---------|40KB    |
 *  |    | CMDLINE |        |   4KB
 *  |    |---------|44KB    |
 *  |    |---------|44KB    |
 *  |    |Boot INFO|        |   4KB
 *  |    |---------|48KB    |
 *  |    |---------|48KB    |
 *  |    | AE Table|        |   4KB
 *  |    |---------|52KB    |
 *  |    |---------|52KB    |
 *  |    |  USER0  |        |   4KB
 *  |    |---------|56KB    |
 *  |    |---------|56KB    |
 *  |    | FW INFO |        |   4KB
 *  |    |---------|60KB    |
 *  |    |---------|60KB    |
 *  |    |   ENV   |        |   4KB
 *  |    |---------|64KB    |-->TAG_END    (0x55aacc33, last 4 bytes)
 *  /-----RISCV&SENSOR------\
 *  |                       |
 *  |                       |-->CALIBRATION_PART_OFFSET (64KB)
 *  |  calibration bins     |   COMP_CALIBRATION_PART_SIZE
 *  |  (sensor IQ files)    |   (200K, 268K or 360K by CONFIG_SENSOR_NUM)
 *  |                       |-->RISCV_FW_OFFSET
 *  |  riscv fw             |   RISCV_FW_SIZE
 *  |                       |-->LDC_PART_OFFSET
 *  |  ldc tables (lzma)    |
 *  |                       |-->end of payload
 *  | RISCV和效果文件区域， |
 *  | 可定义长度可压缩。用户|
 *  | 自定义                |
 *  | Riscv and effect file |
 *  | area, which can be    |
 *  | defined and compressed|
 *  | in length.            |
 *  | User defined          |
 *  |-----------------------|
 *
 * The end of that area is the tag *payload* size, not the (tag) partition size.
 * What decides the partition is the (tag) entry in the mtdparts CMDLINE, which
 * build_tag_*.sh picks (512K and 768K variants exist in the script today, and
 * the ldc patch grows it to 1M) - and the BOOTINFO kernel@ offset has to move
 * with it. MAX_TAG_SIZE in u-boot's tag.h is a third, separate number again.
 * */

/*****************************User configurable*************************************/

#define MULTI_SENSOR_MAX				1

#define TAG_BACKUP_NUM                      0
#define SEGMENT_SIZE                        (4 * 1024)

/*calibration bin offset in flash*/
#define CALIBRATION_PART_OFFSET			(64 * 1024)
#define CALIBRATION_WITHOUT_IS_ENABLE		1
#define CALIBRATION_BIN_LZMA_COMPRESS		1
/*Maximum space per IQ file.*/
#define DECOMP_CALIBRATION_PER_SIZE		(300 * 1024)
/*jzlzma compression maximum*/
#if CONFIG_SENSOR_NUM == 4
#define COMP_CALIBRATION_PART_SIZE		(360 * 1024)
#elif CONFIG_SENSOR_NUM == 3
#define COMP_CALIBRATION_PART_SIZE		(268 * 1024)
#else
#define COMP_CALIBRATION_PART_SIZE		(200 * 1024)
#endif

/*RISCV fw offset in flash*/
#define RISCV_FW_WITHOUT_IS_ENABLE		1
#define RISCV_FW_LZMA_COMPRESS			1
#define RISCV_FW_SIZE				(178 * 1024)
/*Mask uboot control logic, 1 means masked, 0 means not masked*/
#define ENABLE_MASK_BOOT_FUNC	1

#define LDC_ENABLE				0

/* User cannot modify */
#define MAX_TAG_ITER_MA_SIZE                (32 * 1024)
#define MAX_TAG_ITER_BK_SIZE                (32 * 1024)
#define MAX_TAG_ITER_SIZE                   (MAX_TAG_ITER_MA_SIZE + MAX_TAG_ITER_BK_SIZE)
#define MAX_HEAD_SIZE                       4
#define TAG_HEAD                            0xa108c309
#define TAG_END                             0x55aacc33
#define TAG_INFO_ATTR_ALIG                  256

#define ITERM_MAIN_OFFSET                   0
#define ITERM_MAIN_LEN                      (MAX_TAG_ITER_MA_SIZE)
#define ITERM_BACK_OFFSET                   (ITERM_MAIN_OFFSET + ITERM_MAIN_LEN)
#define ITERM_BACK_LEN                      (MAX_TAG_ITER_BK_SIZE)
#define ITERM_ALL_LEN                       (ITERM_MAIN_LEN + ITERM_BACK_LEN)
#if (ITERM_ALL_LEN != MAX_TAG_ITER_SIZE)
#error ITERM_ALL_LEN and MAX_TAG_ITER_SIZE disagree
#endif
#if (ITERM_BACK_LEN < ITERM_MAIN_LEN)
#error the iterm backup is smaller than the primary it copies
#endif

/*default:0KB ~ 4KB*/
#define TAG_INFO_OFFSET                     0
#define TAG_INFO_SIZE                       SEGMENT_SIZE /* 4K bytes */
struct __attribute__((aligned(TAG_INFO_ATTR_ALIG))) tag_info_attr{
	uint32_t head;
	uint32_t head_crc;
	uint32_t version;
	uint32_t tag_mtd_size;
	//64KB
	uint32_t head_size;
	uint32_t sensor_size;
	uint32_t cmdline_size;
	uint32_t boot_size;
	uint32_t uesr_size;
	uint32_t aetable_size;
	uint32_t fw_size;
	uint32_t env_size;
	uint32_t head_offset;
	uint32_t sensor_offset;
	uint32_t cmdline_offset;
	uint32_t boot_offset;
	uint32_t uesr_offset;
	uint32_t aetable_offset;
	uint32_t fw_offset;
	uint32_t env_offset;
	//calibration
	uint32_t calibration_bin_offset;
	uint32_t calibration_bin_total_size;
	uint32_t calibration_is_comp;
	uint32_t calibration_without;
	uint32_t calibration_bin_nums;//rev
	//riscv
	uint32_t riscv_fw_offset;
	uint32_t riscv_fw_total_size;
	uint32_t riscv_fw_is_comp;
	uint32_t riscv_fw_without;
	uint32_t riscv_fw_nums;
	//option riscv and calibration index
	uint32_t cr_switch_index;
	//One device, one camera. There are multiple devices.
	uint32_t multi_cameras;
	//There are several cameras on the device.
	uint32_t cameras_on_dev;
	bool mask_boot_funcs;
	uint32_t end;
};
struct tag_info_head {
	struct tag_info_attr attr;
	uint8_t data[0]; /* Just a way for get data */
};
#define TAG_INFO_HEAD_SIZE	sizeof(struct tag_info_head)
typedef char tag_info_attr_fits_in_one_alig[(sizeof(struct tag_info_head) == TAG_INFO_ATTR_ALIG) ? 1 : -1];

/*default:2KB ~ 3KB*/
#define VERSION_SAVE_OFFSET                 (TAG_INFO_OFFSET + 2 * 1024)
#define VERSION_SAVE_SIZE                   (1 * 1024)
#if (VERSION_SAVE_OFFSET < TAG_INFO_OFFSET + TAG_INFO_ATTR_ALIG)
#error VERSION_SAVE starts inside tag_info_attr
#endif
#if (VERSION_SAVE_OFFSET + VERSION_SAVE_SIZE > TAG_INFO_OFFSET + TAG_INFO_SIZE)
#error VERSION_SAVE runs past the end of the TAG INFO region
#endif

/*default:3KB ~ 4KB*/
#define SFC_INIT_OFFSET                     (TAG_INFO_OFFSET + 3 * 1024)
#define SFC_INIT_SIZE                       (1 * 1024)
#define SFC_INIT_SLOT_SIZE                  (128)
#define SFC_INIT_SLOT_NUM                   (SFC_INIT_SIZE / SFC_INIT_SLOT_SIZE)
#define SFC_INIT_SLOT_OFFSET(n)             (SFC_INIT_OFFSET + (n) * SFC_INIT_SLOT_SIZE)
#define SFC_INIT_INFO_SLOT                  0

#define SFC_INIT_FREE_OFFSET                SFC_INIT_SLOT_OFFSET(SFC_INIT_INFO_SLOT + 1)
#define SFC_INIT_FREE_SIZE                  (EXTRA_INFO_OFFSET - SFC_INIT_FREE_OFFSET)

#define LDC_INFO_MAGIC                      (0x4c444349U) /* "LDCI" */
#define LDC_INFO_VERSION                    (0x01)
#define LDC_INFO_SIZE                       (128)
#define LDC_INFO_OFFSET                     (SFC_INIT_OFFSET + SFC_INIT_SIZE - LDC_INFO_SIZE)
#define LDC_INFO_FLAG_LZMA                  (1u << 0)
#define TAG_REGION_NONE                     (0xffffffffU)

struct fast_load_ldc_info {
	uint32_t magic;         /*LDC_INFO_MAGIC*/
	uint8_t  version;       /*LDC_INFO_VERSION*/
	uint8_t  enable;        /*1 = this build packs ldc, 0 = it does not, 0xff = not written*/
	uint8_t  is_exist;      /*1 = a table was packed, 0 = none was, 0xff = not written*/
	uint8_t  is_comp;       /*1 = the area is lzma compressed, 0 = not, 0xff = not written*/
	uint32_t info_crc;      /*crc32 over LDC_INFO_SIZE bytes, this field read as 0*/
	uint32_t area_offset;   /*area offset from the tag's start, TAG_REGION_NONE if none*/
	uint32_t area_size;     /*area size in the tag, 0 when there is none*/
	uint32_t flags;         /*LDC_INFO_FLAG_*; 0 when there is no area*/
	uint32_t sensor_mask;   /*bit N set = sensor N's table is in the area*/
	uint32_t reserved[25];  /*0xff; 28 + 25 x 4 = LDC_INFO_SIZE*/
};

#define EXTRA_INFO_MAGIC                    (0x58494e46U) /* "XINF" */
#define EXTRA_INFO_VERSION                  (0x0001)
#define EXTRA_INFO_SIZE                     (128)
#define EXTRA_INFO_OFFSET                   (LDC_INFO_OFFSET - EXTRA_INFO_SIZE)
#define EXTRA_INFO_REGION_MAX               (14)

struct tag_region {
	uint32_t offset;                        /*from the tag's start*/
	uint32_t size;
};
enum {
	TAG_REGION_ITERM = 0,                   /*the 64K iterm block, main + backup*/
	TAG_REGION_CALIBRATION,                 /*calibration bins, all sensors*/
	TAG_REGION_RISCV_FW,                    /*riscv fw, one slot per sensor*/
	TAG_REGION_LDC,                         /*ldc tables - empty in this tree*/
	TAG_REGION_TAG_INFO,
	TAG_REGION_SFC_INFO,
	TAG_REGION_SENSOR_INIT,
	TAG_REGION_CMDLINE,
	TAG_REGION_BOOTINFO,
	TAG_REGION_AE_TABLE,
	TAG_REGION_USER0,
	TAG_REGION_FWINFO,
	TAG_REGION_ENV,
	TAG_REGION_NUM,                         /*13 named*/
};
struct extra_info {
	uint32_t magic;                         /*EXTRA_INFO_MAGIC*/
	uint32_t version;                       /*EXTRA_INFO_VERSION*/
	uint32_t info_crc;                      /*crc32 over EXTRA_INFO_SIZE bytes, this field read as 0*/
	uint32_t tag_size;                      /*the tag's payload size: end of its last present region*/
	struct tag_region region[EXTRA_INFO_REGION_MAX];
};

struct sfc_dtr_info{
	uint8_t enable;
	uint8_t dummy;
};

struct sfc_init_info{
	uint32_t enable;
	uint32_t crc;
	uint32_t vclk;
	uint8_t sfc0_frequency;
	uint8_t sfc0_phase;
	uint8_t sfc1_frequency;
	uint8_t sfc1_phase;
	struct sfc_dtr_info sfc0_dtr;
	struct sfc_dtr_info sfc1_dtr;
};

typedef char fast_load_ldc_info_fits_in_one_block[(sizeof(struct fast_load_ldc_info) == LDC_INFO_SIZE) ? 1 : -1];
typedef char extra_info_fits_in_one_block[(sizeof(struct extra_info) == EXTRA_INFO_SIZE) ? 1 : -1];

typedef char tag_region_names_fit[((int)TAG_REGION_NUM <= EXTRA_INFO_REGION_MAX) ? 1 : -1];
#if (SFC_INIT_OFFSET < VERSION_SAVE_OFFSET + VERSION_SAVE_SIZE)
#error SFC_INIT starts inside VERSION_SAVE
#endif
#if (SFC_INIT_OFFSET + SFC_INIT_SIZE > TAG_INFO_OFFSET + TAG_INFO_SIZE)
#error SFC_INIT runs past the end of the TAG INFO region
#endif
#if (SFC_INIT_SIZE % SFC_INIT_SLOT_SIZE)
#error SFC_INIT_SIZE is not a whole number of SFC_INIT_SLOT_SIZE blocks
#endif
#if ((LDC_INFO_OFFSET - SFC_INIT_OFFSET) % SFC_INIT_SLOT_SIZE)
#error LDC_INFO_OFFSET does not land on a SFC_INIT_SLOT_SIZE boundary
#endif
#if ((EXTRA_INFO_OFFSET - SFC_INIT_OFFSET) % SFC_INIT_SLOT_SIZE)
#error EXTRA_INFO_OFFSET does not land on a SFC_INIT_SLOT_SIZE boundary
#endif
#if (SFC_INIT_FREE_SIZE < SFC_INIT_SLOT_SIZE)
#error the descriptors have eaten the room sfc_init_info grows into
#endif
#if (LDC_INFO_OFFSET < EXTRA_INFO_OFFSET + EXTRA_INFO_SIZE)
#error LDC INFO and EXTRA INFO overlap
#endif
#if (LDC_INFO_OFFSET + LDC_INFO_SIZE > SFC_INIT_OFFSET + SFC_INIT_SIZE)
#error LDC INFO runs past the end of the SFC INFO region
#endif
typedef char sfc_init_info_fits_in_one_block[(sizeof(struct sfc_init_info) <= SFC_INIT_SLOT_SIZE) ? 1 : -1];

/*default:4KB ~ 8KB*/
#define SENSOR_INIT_OFFSET                  (TAG_INFO_OFFSET + TAG_INFO_SIZE)
#define SENSOR_INIT_MAX_SIZE                SEGMENT_SIZE /* 4K bytes */
#if (SENSOR_INIT_OFFSET != TAG_INFO_OFFSET + TAG_INFO_SIZE)
#error SENSOR_INIT does not start where TAG INFO ends
#endif

/*default:8KB ~ 12KB*/
#define CMDLINE_OFFSET                      (SENSOR_INIT_OFFSET + SENSOR_INIT_MAX_SIZE)
#define CMDLINE_MAX_SIZE                    SEGMENT_SIZE /* 4K bytes */
#if (CMDLINE_OFFSET != SENSOR_INIT_OFFSET + SENSOR_INIT_MAX_SIZE)
#error CMDLINE does not start where SENSOR_INIT ends
#endif

/*default:12KB ~ 16KB*/
#define BOOTINFO_OFFSET                     (CMDLINE_OFFSET + CMDLINE_MAX_SIZE)
#define BOOTINFO_MAX_SIZE                   SEGMENT_SIZE /* 4K bytes */
#if (BOOTINFO_OFFSET != CMDLINE_OFFSET + CMDLINE_MAX_SIZE)
#error BOOTINFO does not start where CMDLINE ends
#endif

/*default:16KB ~ 20KB*/
#define AE_TABLE_OFFSET                     (BOOTINFO_OFFSET + BOOTINFO_MAX_SIZE)
#define AE_TABLE_MAX_SIZE                   SEGMENT_SIZE /* 4K bytes */
#if (AE_TABLE_OFFSET != BOOTINFO_OFFSET + BOOTINFO_MAX_SIZE)
#error AE_TABLE does not start where BOOTINFO ends
#endif

/*default:20KB ~ 24KB*/
#define USER0_OFFSET                        (AE_TABLE_OFFSET + AE_TABLE_MAX_SIZE)
#define USER0_MAX_SIZE                      SEGMENT_SIZE /* 4K bytes */
#if (USER0_OFFSET != AE_TABLE_OFFSET + AE_TABLE_MAX_SIZE)
#error USER0 does not start where AE_TABLE ends
#endif

/*default:24KB ~ 28KB*/
#define FWINFO_OFFSET                       (USER0_OFFSET + USER0_MAX_SIZE)
#define FWINFO_MAX_SIZE                     SEGMENT_SIZE /* the last 4K bytes */
#if (FWINFO_OFFSET != USER0_OFFSET + USER0_MAX_SIZE)
#error FWINFO does not start where USER0 ends
#endif

/*default:28KB ~ 32KB*/
#define ENV_OFFSET                          (FWINFO_OFFSET + FWINFO_MAX_SIZE)
#define ENV_MAX_SIZE                        SEGMENT_SIZE /* 4K bytes */
#if (ENV_OFFSET != FWINFO_OFFSET + FWINFO_MAX_SIZE)
#error ENV does not start where FWINFO ends
#endif
#if (ENV_OFFSET + ENV_MAX_SIZE != ITERM_MAIN_OFFSET + ITERM_MAIN_LEN)
#error ENV no longer ends at the end of the iterm primary - TAG_END would be written twice, to two addresses
#endif

#define SENSOR_CALIBRATION_OFFSET           CALIBRATION_PART_OFFSET
#define SENSOR_CALIBRATION_MAX_SIZE         COMP_CALIBRATION_PART_SIZE
#define PER_IQ_MAX_SIZE			    DECOMP_CALIBRATION_PER_SIZE
#if (SENSOR_CALIBRATION_OFFSET < MAX_TAG_ITER_SIZE)
#error sensor calibration offset add is incorrect - the bins would start inside the iterm block
#endif

#define RISCV_FW_OFFSET				(COMP_CALIBRATION_PART_SIZE + CALIBRATION_PART_OFFSET)
#define RISCV_FW_MAX_OFFSET                 RISCV_FW_OFFSET
#define RISCV_FW_MAX_SIZE                   RISCV_FW_SIZE
/*
 * len: 原始未压缩文件长度
 * lzma_len: lzma压缩之后文件长度
 * */
struct __attribute__((aligned(TAG_RISCV_HEAD_ALIG))) riscv_fw_info{
	unsigned int head;
	unsigned int head_crc;
	unsigned int uncomp_fw_crc;
	unsigned int comp_fw_crc;
	unsigned int index;
	int uncomp_len;
	int com_len;
};
struct riscv_fw_head {
	struct riscv_fw_info info;
	uint8_t data[0]; /* Just a way for get data */
};
#define RISCV_HW_HEAD_SIZE	sizeof(struct riscv_fw_head)
#if (RISCV_FW_MAX_OFFSET < (SENSOR_CALIBRATION_OFFSET + SENSOR_CALIBRATION_MAX_SIZE))
#error riscv offset add is incorrect - the riscv fw would start inside the calibration bins
#endif

/*LDC config table offset in flash, after the riscv fw region*/
#define LDC_PART_OFFSET				(RISCV_FW_OFFSET + RISCV_FW_SIZE * MULTI_SENSOR_MAX)
/*Maximum space per LDC config table (uncompressed).*/
#define DECOMP_LDC_PER_SIZE			(544 * 1024)
#define LDC_SLOT_ALIG				(4 * 1024)
#define LDC_MAX_SENSORS				4
#define LDC_PART_MAX_SIZE			(LDC_MAX_SENSORS * DECOMP_LDC_PER_SIZE)
typedef char ldc_head_fits_in_its_header[(LDC_CONFIG_HEAD_SIZE == 64) ? 1 : -1];
#if (DECOMP_LDC_PER_SIZE > LDC_PART_MAX_SIZE)
#error DECOMP_LDC_PER_SIZE is wider than the whole decompressed area
#endif

#if  !RISCV_FW_WITHOUT_IS_ENABLE && !CALIBRATION_WITHOUT_IS_ENABLE
#define TAG_MTD_SET_SIZE			(ITERM_ALL_LEN)
#elif !CALIBRATION_WITHOUT_IS_ENABLE
#define TAG_MTD_SET_SIZE			(ITERM_ALL_LEN + RISCV_FW_MAX_SIZE)
#elif !RISCV_FW_WITHOUT_IS_ENABLE
#define TAG_MTD_SET_SIZE			(ITERM_ALL_LEN + SENSOR_CALIBRATION_MAX_SIZE)
#else
#define TAG_MTD_SET_SIZE			(ITERM_ALL_LEN + SENSOR_CALIBRATION_MAX_SIZE + RISCV_FW_MAX_SIZE * MULTI_SENSOR_MAX)
#endif
#if (TAG_MTD_SET_SIZE < ITERM_ALL_LEN)
#error TAG_MTD_SET_SIZE is smaller than the iterm block it has to contain
#endif
#if (TAG_MTD_SET_SIZE < RISCV_FW_MAX_OFFSET)
#error TAG_MTD_SET_SIZE does not reach the riscv fw offset
#endif
#if LDC_ENABLE && (LDC_PART_OFFSET != TAG_MTD_SET_SIZE)
#error LDC_PART_OFFSET and TAG_MTD_SET_SIZE disagree - the ldc area would not start where the tag without one ends
#endif
#endif
