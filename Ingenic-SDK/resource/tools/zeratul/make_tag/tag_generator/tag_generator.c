#include <syslog.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <getopt.h>
#include <limits.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "../include/tag_common.h"
#include "tag_generator.h"
/*****************************User configurable*************************************/
struct tag_info_head tag_info;
struct sfc_init_info sfc_init;
struct fast_load_ldc_info fast_load_ldc_info;
struct extra_info extra_info;

static uint32_t crc32(uint32_t crc, const uint8_t *p, int len);
static void set_fast_load_ldc_info(uint32_t offset, uint32_t size, uint32_t mask);

static void init_tag_info_head(uint32_t mtd_size)
{
	memset(&tag_info, 0, sizeof(struct tag_info_head));
	tag_info.attr.head		= TAG_HEAD;
	tag_info.attr.version		= TAG_ATTR_VERSION;
	tag_info.attr.end		= TAG_END;
	tag_info.attr.head_crc          = 0;
	tag_info.attr.tag_mtd_size      = mtd_size;
	//set offset
	tag_info.attr.head_offset	= TAG_INFO_OFFSET;
	tag_info.attr.sensor_offset	= SENSOR_INIT_OFFSET;
	tag_info.attr.cmdline_offset	= CMDLINE_OFFSET;
	tag_info.attr.boot_offset	= BOOTINFO_OFFSET;
	tag_info.attr.aetable_offset	= AE_TABLE_OFFSET;
	tag_info.attr.uesr_offset	= USER0_OFFSET;
	tag_info.attr.fw_offset		= FWINFO_OFFSET;
	tag_info.attr.env_offset	= ENV_OFFSET;
	//set size
	tag_info.attr.head_size		= TAG_INFO_SIZE;
	tag_info.attr.sensor_size	= SENSOR_INIT_MAX_SIZE;
	tag_info.attr.cmdline_size	= CMDLINE_MAX_SIZE;
	tag_info.attr.boot_size		= BOOTINFO_MAX_SIZE;
	tag_info.attr.aetable_size	= AE_TABLE_MAX_SIZE;
	tag_info.attr.uesr_size		= USER0_MAX_SIZE;
	tag_info.attr.fw_size		= FWINFO_MAX_SIZE;
	tag_info.attr.env_size		= ENV_MAX_SIZE;
	//calibration bin attr
	tag_info.attr.calibration_bin_offset		= SENSOR_CALIBRATION_OFFSET;
	tag_info.attr.calibration_bin_total_size	= SENSOR_CALIBRATION_MAX_SIZE;
#if CALIBRATION_BIN_LZMA_COMPRESS
	tag_info.attr.calibration_is_comp		= CALIBRATION_BIN_LZMA_COMPRESS;
#endif
	tag_info.attr.calibration_without		= 0x0;
	//riscv attr
	tag_info.attr.riscv_fw_offset			= RISCV_FW_MAX_OFFSET;
	tag_info.attr.riscv_fw_total_size		= RISCV_FW_MAX_SIZE * MULTI_SENSOR_MAX;
#if RISCV_FW_LZMA_COMPRESS
	tag_info.attr.riscv_fw_is_comp			= RISCV_FW_LZMA_COMPRESS;
#endif
	tag_info.attr.riscv_fw_without			= 0x0;

	tag_info.attr.mask_boot_funcs			= ENABLE_MASK_BOOT_FUNC;

	//crc
	tag_info.attr.head_crc = crc32(0, (uint8_t *)&tag_info, sizeof(struct tag_info_head));
}

/*
 * enable: Enable the external configuration clock function, which is off by default.
 * crc: Checksum function.
 * vclk: Clock source setting, requires calculation.
 * sfc0_frequency, sfc1_frequency: SFC configuration clock.
 * sfc0_phase, sfc1_phase: SFC configuration phase.
 * sfc0_dtr.enable, sfc1_dtr.enable: Only valid on the T32Pro, flash DTR mode enable. Enabled when flash supports DTR read mode
 * sfc0_dtr.dummy, sfc1_dtr.dummy: reserved
 *
 * vclk support clk:
 *  1188MHZ: 0x062008b1
 *  1080MHZ: 0x059008b1 (uboot default configure)
 *  960MHZ: 0x04f008b1
 *Note:
 *  When using VCLK, please make sure to configure it according to the instructions. By using it, your actions are deemed as acknowledging the possible risks.
 *  You are solely responsible for the consequences of risks encountered during the design, development, production, and use, and Ingenic will not be responsible for it, nor will it bear any legal liability.
 *  To mitigate the existing risks, please engage in in-depth discussions with Ingenic at each stage
 */
static void init_sfc_info()
{
	memset(&sfc_init,0,sizeof(struct sfc_init_info));
	sfc_init.enable             = 0;
	sfc_init.crc                = 0;
	sfc_init.vclk               = 0x04f008b1;
	sfc_init.sfc0_frequency     = 80;
	sfc_init.sfc0_phase         = 5;
	sfc_init.sfc1_frequency     = 80;
	sfc_init.sfc1_phase         = 5;
	sfc_init.sfc0_dtr.enable	= 0;
	sfc_init.sfc1_dtr.enable	= 0;
}

static void init_fast_load_ldc_info(void)
{
	memset(&fast_load_ldc_info, 0xff, sizeof(struct fast_load_ldc_info));
	fast_load_ldc_info.enable  = LDC_ENABLE;

	fast_load_ldc_info.is_comp = 1;
	fast_load_ldc_info.magic   = LDC_INFO_MAGIC;
	fast_load_ldc_info.version = LDC_INFO_VERSION;
	set_fast_load_ldc_info(TAG_REGION_NONE, 0, 0);
}


static void set_tag_region(uint32_t idx, uint32_t offset, uint32_t size)
{
	extra_info.region[idx].offset = offset;
	extra_info.region[idx].size = size;
}

static void init_extra_info(void)
{
	uint32_t end = 0;
	int i;

	memset(&extra_info, 0xff, sizeof(struct extra_info));
	extra_info.magic    = EXTRA_INFO_MAGIC;
	extra_info.version  = EXTRA_INFO_VERSION;
	extra_info.info_crc = 0;

	set_tag_region(TAG_REGION_ITERM,       ITERM_MAIN_OFFSET,         ITERM_ALL_LEN);
	set_tag_region(TAG_REGION_CALIBRATION, SENSOR_CALIBRATION_OFFSET, SENSOR_CALIBRATION_MAX_SIZE);
	set_tag_region(TAG_REGION_RISCV_FW,    RISCV_FW_MAX_OFFSET,       RISCV_FW_MAX_SIZE * MULTI_SENSOR_MAX);
	if (fast_load_ldc_info.area_size)
		set_tag_region(TAG_REGION_LDC, fast_load_ldc_info.area_offset, fast_load_ldc_info.area_size);
	else
		set_tag_region(TAG_REGION_LDC, TAG_REGION_NONE,           TAG_REGION_NONE);
	set_tag_region(TAG_REGION_TAG_INFO,    TAG_INFO_OFFSET,           TAG_INFO_SIZE);
	set_tag_region(TAG_REGION_SFC_INFO,    SFC_INIT_OFFSET,           SFC_INIT_SIZE);
	set_tag_region(TAG_REGION_SENSOR_INIT, SENSOR_INIT_OFFSET,        SENSOR_INIT_MAX_SIZE);
	set_tag_region(TAG_REGION_CMDLINE,     CMDLINE_OFFSET,            CMDLINE_MAX_SIZE);
	set_tag_region(TAG_REGION_BOOTINFO,    BOOTINFO_OFFSET,           BOOTINFO_MAX_SIZE);
	set_tag_region(TAG_REGION_AE_TABLE,    AE_TABLE_OFFSET,           AE_TABLE_MAX_SIZE);
	set_tag_region(TAG_REGION_USER0,       USER0_OFFSET,              USER0_MAX_SIZE);
	set_tag_region(TAG_REGION_FWINFO,      FWINFO_OFFSET,             FWINFO_MAX_SIZE);
	set_tag_region(TAG_REGION_ENV,         ENV_OFFSET,                ENV_MAX_SIZE);

	for (i = 0; i < TAG_REGION_NUM; i++) {
		if (extra_info.region[i].size == TAG_REGION_NONE)
			continue;
		if (extra_info.region[i].offset + extra_info.region[i].size > end)
			end = extra_info.region[i].offset + extra_info.region[i].size;
	}
	extra_info.tag_size = end;

	uint32_t payload = (uint32_t)TAG_MTD_SET_SIZE;
	if (fast_load_ldc_info.area_size)
		payload = fast_load_ldc_info.area_offset + fast_load_ldc_info.area_size;
	if (extra_info.tag_size != payload) {
		printf("[Warning]tag map ends at %u but the payload is %u, "
		       "the two formulas have drifted apart\n",
		       extra_info.tag_size, payload);
	}

	extra_info.info_crc = crc32(0, (uint8_t *)&extra_info, sizeof(struct extra_info));
}

static void set_fast_load_ldc_info(uint32_t offset, uint32_t size, uint32_t mask)
{
	if (size == 0) {
		offset = TAG_REGION_NONE;
		mask   = 0;
	}
	fast_load_ldc_info.is_exist    = size ? 1 : 0;
	fast_load_ldc_info.area_offset = offset;
	fast_load_ldc_info.area_size   = size;
	fast_load_ldc_info.sensor_mask = mask;
	fast_load_ldc_info.flags       = (size && fast_load_ldc_info.is_comp) ? LDC_INFO_FLAG_LZMA : 0;
	fast_load_ldc_info.info_crc    = 0;
	fast_load_ldc_info.info_crc    = crc32(0, (uint8_t *)&fast_load_ldc_info, sizeof(struct fast_load_ldc_info));
}


#define MAX_CMDLINE_LENGTH                  2048
#define MAX_BUFF_LENGTH                     (512 * 1024)
#define MAX_IQ_BUFFER		(DECOMP_CALIBRATION_PER_SIZE * 4)
#define PATH_MAX		4096
#define MAX_SENSOR_NUM		4
#define MAX_RISCV_FW_NUM	4
#define MAX_IQ_NUM		4
#define MAX_SECTIONS_NUM	4

static uint8_t *riscv_fw_buff = NULL;

static bool g_create = false;
static bool g_update = false;
static bool g_dump = false;
static bool g_recover = false;
static bool g_sections = true;
static char g_tag_path[PATH_MAX] = { 0 };
static char g_cmdline[MAX_CMDLINE_LENGTH] = { 0 };


static char g_env[MAX_CMDLINE_LENGTH] = { 0  };
static char g_bootinfo[BOOTINFO_MAX_SIZE] = { 0 };
static char g_user0[USER0_MAX_SIZE] = { 0 };
static char g_fwinfo[FWINFO_MAX_SIZE] = { 0 };

static char g_sensor_init_path[MAX_SENSOR_NUM][PATH_MAX] = { 0 };
static char g_ae_table[MAX_SENSOR_NUM][PATH_MAX] = { 0 };
static char g_riscv_fw[MAX_RISCV_FW_NUM][PATH_MAX] = { 0 };
static char g_sensor0_calibration_bin[MAX_IQ_NUM][PATH_MAX]  = { 0 };
static char g_sensor1_calibration_bin[MAX_IQ_NUM][PATH_MAX]  = { 0 };
static char g_sensor2_calibration_bin[MAX_IQ_NUM][PATH_MAX]  = { 0 };
static char g_sensor3_calibration_bin[MAX_IQ_NUM][PATH_MAX]  = { 0 };
static char g_sensor_ldc[MAX_SENSOR_NUM][PATH_MAX] = { 0 };

static const char g_sensor_init_head[4] = {'S', 'E', 'N', 'S'};
static const char g_cmdline_head[4] = {'C', 'M', 'D', 'L'};
static const char g_env_head[4] = {'E', 'N', 'V', 'I'};
static const char g_bootinfo_head[4] = {'B', 'T', 'I', 'F'};
static const char g_user0_head[4] = {'U', 'S', 'R', '0'};
static const char g_riscv_head[4] = {'R', 'I', 'S', 'C'};
//static const char g_ae_table_head[4] = {'A', 'T', 'A', 'B'};
static const char g_fwinfo_head[4] = {'F', 'W', 'I', 'F'};



#define COLOR_RESET     "\033[0m"
#define COLOR_BLACK     "\033[30m"
#define COLOR_RED       "\033[31m"
#define COLOR_GREEN     "\033[32m"
#define COLOR_YELLOW    "\033[33m"
#define COLOR_BLUE      "\033[34m"
#define COLOR_MAGENTA   "\033[35m"
#define COLOR_CYAN      "\033[36m"
#define COLOR_WHITE     "\033[37m"
#define COLOR_BRIGHT_BLACK     "\033[90m"
#define COLOR_BRIGHT_RED       "\033[91m"
#define COLOR_BRIGHT_GREEN     "\033[92m"
#define COLOR_BRIGHT_YELLOW    "\033[93m"
#define COLOR_BRIGHT_BLUE      "\033[94m"
#define COLOR_BRIGHT_MAGENTA   "\033[95m"
#define COLOR_BRIGHT_CYAN      "\033[96m"
#define COLOR_BRIGHT_WHITE     "\033[97m"

#define print_color(color, fmt, ...) printf(color fmt COLOR_RESET, ##__VA_ARGS__)
#define print_success(fmt, ...) print_color(COLOR_GREEN, fmt, ##__VA_ARGS__)
#define print_error(fmt, ...) print_color(COLOR_RED, fmt, ##__VA_ARGS__)
#define print_warning(fmt, ...) print_color(COLOR_YELLOW, fmt, ##__VA_ARGS__)
#define print_info(fmt, ...) print_color(COLOR_CYAN, fmt, ##__VA_ARGS__)
#define print_debug(fmt, ...) print_color(COLOR_MAGENTA, fmt, ##__VA_ARGS__)
#define print_highlight(fmt, ...) print_color(COLOR_BRIGHT_YELLOW, fmt, ##__VA_ARGS__)

#define uswap_32(x) \
	((((x) & 0xff000000) >> 24) | \
	 (((x) & 0x00ff0000) >>  8) | \
	 (((x) & 0x0000ff00) <<  8) | \
	 (((x) & 0x000000ff) << 24))

#if __BYTE_ORDER == __LITTLE_ENDIAN
# define cpu_to_le32(x)		(x)
# define le32_to_cpu(x)		(x)
#else
# define cpu_to_le32(x)		uswap_32(x)
# define le32_to_cpu(x)		uswap_32(x)
#endif
#define tole(x) cpu_to_le32(x)

static const uint32_t crc_table[256] = {
	tole(0x00000000L), tole(0x77073096L), tole(0xee0e612cL), tole(0x990951baL),
	tole(0x076dc419L), tole(0x706af48fL), tole(0xe963a535L), tole(0x9e6495a3L),
	tole(0x0edb8832L), tole(0x79dcb8a4L), tole(0xe0d5e91eL), tole(0x97d2d988L),
	tole(0x09b64c2bL), tole(0x7eb17cbdL), tole(0xe7b82d07L), tole(0x90bf1d91L),
	tole(0x1db71064L), tole(0x6ab020f2L), tole(0xf3b97148L), tole(0x84be41deL),
	tole(0x1adad47dL), tole(0x6ddde4ebL), tole(0xf4d4b551L), tole(0x83d385c7L),
	tole(0x136c9856L), tole(0x646ba8c0L), tole(0xfd62f97aL), tole(0x8a65c9ecL),
	tole(0x14015c4fL), tole(0x63066cd9L), tole(0xfa0f3d63L), tole(0x8d080df5L),
	tole(0x3b6e20c8L), tole(0x4c69105eL), tole(0xd56041e4L), tole(0xa2677172L),
	tole(0x3c03e4d1L), tole(0x4b04d447L), tole(0xd20d85fdL), tole(0xa50ab56bL),
	tole(0x35b5a8faL), tole(0x42b2986cL), tole(0xdbbbc9d6L), tole(0xacbcf940L),
	tole(0x32d86ce3L), tole(0x45df5c75L), tole(0xdcd60dcfL), tole(0xabd13d59L),
	tole(0x26d930acL), tole(0x51de003aL), tole(0xc8d75180L), tole(0xbfd06116L),
	tole(0x21b4f4b5L), tole(0x56b3c423L), tole(0xcfba9599L), tole(0xb8bda50fL),
	tole(0x2802b89eL), tole(0x5f058808L), tole(0xc60cd9b2L), tole(0xb10be924L),
	tole(0x2f6f7c87L), tole(0x58684c11L), tole(0xc1611dabL), tole(0xb6662d3dL),
	tole(0x76dc4190L), tole(0x01db7106L), tole(0x98d220bcL), tole(0xefd5102aL),
	tole(0x71b18589L), tole(0x06b6b51fL), tole(0x9fbfe4a5L), tole(0xe8b8d433L),
	tole(0x7807c9a2L), tole(0x0f00f934L), tole(0x9609a88eL), tole(0xe10e9818L),
	tole(0x7f6a0dbbL), tole(0x086d3d2dL), tole(0x91646c97L), tole(0xe6635c01L),
	tole(0x6b6b51f4L), tole(0x1c6c6162L), tole(0x856530d8L), tole(0xf262004eL),
	tole(0x6c0695edL), tole(0x1b01a57bL), tole(0x8208f4c1L), tole(0xf50fc457L),
	tole(0x65b0d9c6L), tole(0x12b7e950L), tole(0x8bbeb8eaL), tole(0xfcb9887cL),
	tole(0x62dd1ddfL), tole(0x15da2d49L), tole(0x8cd37cf3L), tole(0xfbd44c65L),
	tole(0x4db26158L), tole(0x3ab551ceL), tole(0xa3bc0074L), tole(0xd4bb30e2L),
	tole(0x4adfa541L), tole(0x3dd895d7L), tole(0xa4d1c46dL), tole(0xd3d6f4fbL),
	tole(0x4369e96aL), tole(0x346ed9fcL), tole(0xad678846L), tole(0xda60b8d0L),
	tole(0x44042d73L), tole(0x33031de5L), tole(0xaa0a4c5fL), tole(0xdd0d7cc9L),
	tole(0x5005713cL), tole(0x270241aaL), tole(0xbe0b1010L), tole(0xc90c2086L),
	tole(0x5768b525L), tole(0x206f85b3L), tole(0xb966d409L), tole(0xce61e49fL),
	tole(0x5edef90eL), tole(0x29d9c998L), tole(0xb0d09822L), tole(0xc7d7a8b4L),
	tole(0x59b33d17L), tole(0x2eb40d81L), tole(0xb7bd5c3bL), tole(0xc0ba6cadL),
	tole(0xedb88320L), tole(0x9abfb3b6L), tole(0x03b6e20cL), tole(0x74b1d29aL),
	tole(0xead54739L), tole(0x9dd277afL), tole(0x04db2615L), tole(0x73dc1683L),
	tole(0xe3630b12L), tole(0x94643b84L), tole(0x0d6d6a3eL), tole(0x7a6a5aa8L),
	tole(0xe40ecf0bL), tole(0x9309ff9dL), tole(0x0a00ae27L), tole(0x7d079eb1L),
	tole(0xf00f9344L), tole(0x8708a3d2L), tole(0x1e01f268L), tole(0x6906c2feL),
	tole(0xf762575dL), tole(0x806567cbL), tole(0x196c3671L), tole(0x6e6b06e7L),
	tole(0xfed41b76L), tole(0x89d32be0L), tole(0x10da7a5aL), tole(0x67dd4accL),
	tole(0xf9b9df6fL), tole(0x8ebeeff9L), tole(0x17b7be43L), tole(0x60b08ed5L),
	tole(0xd6d6a3e8L), tole(0xa1d1937eL), tole(0x38d8c2c4L), tole(0x4fdff252L),
	tole(0xd1bb67f1L), tole(0xa6bc5767L), tole(0x3fb506ddL), tole(0x48b2364bL),
	tole(0xd80d2bdaL), tole(0xaf0a1b4cL), tole(0x36034af6L), tole(0x41047a60L),
	tole(0xdf60efc3L), tole(0xa867df55L), tole(0x316e8eefL), tole(0x4669be79L),
	tole(0xcb61b38cL), tole(0xbc66831aL), tole(0x256fd2a0L), tole(0x5268e236L),
	tole(0xcc0c7795L), tole(0xbb0b4703L), tole(0x220216b9L), tole(0x5505262fL),
	tole(0xc5ba3bbeL), tole(0xb2bd0b28L), tole(0x2bb45a92L), tole(0x5cb36a04L),
	tole(0xc2d7ffa7L), tole(0xb5d0cf31L), tole(0x2cd99e8bL), tole(0x5bdeae1dL),
	tole(0x9b64c2b0L), tole(0xec63f226L), tole(0x756aa39cL), tole(0x026d930aL),
	tole(0x9c0906a9L), tole(0xeb0e363fL), tole(0x72076785L), tole(0x05005713L),
	tole(0x95bf4a82L), tole(0xe2b87a14L), tole(0x7bb12baeL), tole(0x0cb61b38L),
	tole(0x92d28e9bL), tole(0xe5d5be0dL), tole(0x7cdcefb7L), tole(0x0bdbdf21L),
	tole(0x86d3d2d4L), tole(0xf1d4e242L), tole(0x68ddb3f8L), tole(0x1fda836eL),
	tole(0x81be16cdL), tole(0xf6b9265bL), tole(0x6fb077e1L), tole(0x18b74777L),
	tole(0x88085ae6L), tole(0xff0f6a70L), tole(0x66063bcaL), tole(0x11010b5cL),
	tole(0x8f659effL), tole(0xf862ae69L), tole(0x616bffd3L), tole(0x166ccf45L),
	tole(0xa00ae278L), tole(0xd70dd2eeL), tole(0x4e048354L), tole(0x3903b3c2L),
	tole(0xa7672661L), tole(0xd06016f7L), tole(0x4969474dL), tole(0x3e6e77dbL),
	tole(0xaed16a4aL), tole(0xd9d65adcL), tole(0x40df0b66L), tole(0x37d83bf0L),
	tole(0xa9bcae53L), tole(0xdebb9ec5L), tole(0x47b2cf7fL), tole(0x30b5ffe9L),
	tole(0xbdbdf21cL), tole(0xcabac28aL), tole(0x53b39330L), tole(0x24b4a3a6L),
	tole(0xbad03605L), tole(0xcdd70693L), tole(0x54de5729L), tole(0x23d967bfL),
	tole(0xb3667a2eL), tole(0xc4614ab8L), tole(0x5d681b02L), tole(0x2a6f2b94L),
	tole(0xb40bbe37L), tole(0xc30c8ea1L), tole(0x5a05df1bL), tole(0x2d02ef8dL)
};

/* ========================================================================= */
# if __BYTE_ORDER == __LITTLE_ENDIAN
#  define DO_CRC(x) crc = tab[(crc ^ (x)) & 255] ^ (crc >> 8)
# else
#  define DO_CRC(x) crc = tab[((crc >> 24) ^ (x)) & 255] ^ (crc << 8)
# endif

static uint32_t crc32_no_comp(uint32_t crc, const uint8_t *buf, int len)
{
	const uint32_t *tab = crc_table;
	const uint32_t *b =(const uint32_t *)buf;
	size_t rem_len;

	crc = cpu_to_le32(crc);
	/* Align it */
	if (((long)b) & 3 && len) {
		uint8_t *p = (uint8_t *)b;
		do {
			DO_CRC(*p++);
		} while ((--len) && ((long)p)&3);
		b = (uint32_t *)p;
	}

	rem_len = len & 3;
	len = len >> 2;
	for (--b; len; --len) {
		/* load data 32 bits wide, xor data 32 bits wide. */
		crc ^= *++b; /* use pre increment for speed */
		DO_CRC(0);
		DO_CRC(0);
		DO_CRC(0);
		DO_CRC(0);
	}
	len = rem_len;
	/* And the last few bytes */
	if (len) {
		uint8_t *p = (uint8_t *)(b + 1) - 1;
		do {
			DO_CRC(*++p); /* use pre increment for speed */
		} while (--len);
	}

	return le32_to_cpu(crc);
}

static uint32_t crc32 (uint32_t crc, const uint8_t *p, int len)
{
	return crc32_no_comp(crc ^ 0xffffffffL, p, len) ^ 0xffffffffL;
}
static int find_elf_strings(char *path, char *match_strings, unsigned int length)
{
#define MIN_LENGTH 4
	int count = 0 ;
	unsigned int length_elf = 0;
	FILE *file = fopen(path, "rb");
	if (file == NULL) {
		printf("Error opening file\n");
		return 1;
	}

	char current_string[256];
	int current_length = 0;
	int c;

	while ((c = fgetc(file)) != EOF && (length_elf < length)) {
		length_elf++;
		if (isprint(c)) {
			current_string[current_length++] = c;
		} else {
			if (current_length >= MIN_LENGTH) {
				current_string[current_length] = '\0';
				char *result = strstr(current_string, match_strings);
				if(result){
					count++;
				}
			}
			current_length = 0;
		}
	}
	fclose(file);
	return count;
}

static int file_size(int8_t *filename)
{
	struct stat statbuf;
	int ret ;
	ret = stat((char *)filename,&statbuf);
	if(ret !=0)
		return -1;
	return statbuf.st_size;
}
static char *select_sensor_calibration(int index)
{
	switch(index){
	case 0:
		return g_sensor0_calibration_bin[0][0] != 0 ? g_sensor0_calibration_bin[0]: NULL;
		//break;
	case 1:
		return g_sensor1_calibration_bin[0][0] != 0 ? g_sensor1_calibration_bin[0]: NULL;
		//break;
	case 2:
		return g_sensor2_calibration_bin[0][0] != 0 ? g_sensor2_calibration_bin[0]: NULL;
		//break;
	case 3:
		return g_sensor3_calibration_bin[0][0] != 0 ? g_sensor3_calibration_bin[0]: NULL;
		//break;
	default:
		break;
	}
	return NULL;
}
#define REPLACE_EXTENSION_INIT(original, new_string, result) do { \
	result = malloc(PATH_MAX); \
	strcpy((char *)result, (char *)original); \
		char *last_dot = strrchr(result, '.'); \
		if (last_dot) { \
			strcpy(last_dot, new_string); \
				strcat(result, ".bin"); \
		}else{ \
			free(result); \
			result = NULL;\
		}\
} while(0)

#define REPLACE_EXTENSION_DEINIT(result) do { \
	if(result){ \
		free(result); \
		result = NULL; \
	} \
} while(0)


#define ALIGN_4KB(ADDR)	(ADDR = (ADDR + 4096 - 1) & ~(4096 - 1))

static void get_sensor_calibration_path(int sensor_index)
{
	char (*ptr_sensor_iq)[PATH_MAX] = (char (*)[PATH_MAX])select_sensor_calibration(sensor_index);
	if(ptr_sensor_iq == NULL)
		return;
	for(int i = 0 ;i < MAX_IQ_NUM;i++){
		if ((strlen(ptr_sensor_iq[i]) != 0))
			printf("  [Sensor%d,IQ%d]files path %s\n",sensor_index,i,ptr_sensor_iq[i]);
	}
}

static void get_sensor_ldc_path(int sensor_index)
{
	if ((sensor_index < 0) || (sensor_index >= MAX_SENSOR_NUM))
		return;
	if (strlen(g_sensor_ldc[sensor_index]) != 0)
		printf("  [Sensor%d,LDC]files path %s\n", sensor_index, g_sensor_ldc[sensor_index]);
}

static int file_create_ok(const char *path)
{
	int fd = open(path, O_CREAT | O_TRUNC | O_RDWR, 0644);
	if (fd < 0) {
		printf("%s can't be create: %s\n", path, strerror(errno));
		return -1;
	}

	close(fd);

	unlink(path);
	return 0;
}

int write_to_file(const char *filename, const char *buffer, size_t length)
{
	int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
	if (fd == -1) {
		perror("Failed to open file for writing");
		return -1;
	}

	ssize_t written = write(fd, buffer, length);
	if (written == -1 || (size_t)written != length) {
		perror("Failed to write complete buffer to file");
		close(fd);
		return -1;
	}

	close(fd);
	return 0;
}

int read_from_file(const int8_t *filename,int8_t *buffer, uint32_t length, uint32_t rspace)
{
	uint32_t buf_len = 0;
	int fd = open((char *)filename, O_RDONLY);
	if (fd == -1) {
		perror("Failed to open file for reading");
		return -1;
	}
	buf_len = file_size((int8_t *)filename);
	if(buf_len < 0){
		printf("[%d]:%s file size -1\n",__LINE__,filename);
		close(fd);
		return -1;
	}else if(buf_len > rspace){
		printf("[%d]:%s The file size is larger than the available space.\n",__LINE__,filename);
		close(fd);
		return -1;
	}
	if(length == 0){
		length = buf_len;
	}

	lseek(fd, 0, SEEK_SET);
	ssize_t read_bytes = read(fd, buffer, length);
	if (read_bytes == -1 || (unsigned int)read_bytes != length) {
		perror("Failed to read complete file into buffer");
		close(fd);
		return -1;
	}

	close(fd);
	return read_bytes;
}

static int write_segment_to_buffer(uint8_t *to, uint8_t *from, int len)
{
	memset((void *)to, 0xff, len);
	memcpy((void *)to, from, len);
	return 0;
}

static int write_segment_to_file(int fd, uint32_t offset, uint8_t *from, int len)
{
	int ret;

	lseek(fd, offset, SEEK_SET);

	ret = write(fd, from, len);
	if (ret != len) {
		printf("write tag failed\n");
		return -1;
	}

	return 0;
}
static unsigned long long memparse(const char *ptr, char **retptr)
{
	char *endptr;	/* local pointer to end of parsed string */

	while(*ptr < '0' || *ptr > '9'){
		ptr++;
	}

	unsigned long long ret = strtoull(ptr, &endptr, 0);

	switch (*endptr) {
	case 'G':
	case 'g':
		ret <<= 10;
	case 'M':
	case 'm':
		ret <<= 10;
	case 'K':
	case 'k':
		ret <<= 10;
		endptr++;
	default:
		break;
	}

	if (retptr)
		*retptr = endptr;

	return ret;
}

static uint32_t get_mtd_size(char *cmdline_pt , char *prev_name)
{
	uint32_t size = 0;
	char *p = NULL;
	p = strstr((char *)cmdline_pt, (char *)prev_name);
	if(p == NULL) {
		return -1;
	}
	char *retptr;
	size = memparse(p, &retptr);
	return size;
}



static int sensor_iq_pack_input(char (*src_ptr)[PATH_MAX], char *list)
{
	int iq_count = 0;
	char *token = strtok(list," ");
	while (token != NULL) {
		if(token)
			strncpy(src_ptr[iq_count++],token,PATH_MAX-1);
		token = strtok(NULL, " ");
	}
	return 0;
}

int init_sensor_init_buf(int8_t *buf, int8_t *path)
{
	int fd = open((char *)path, O_RDONLY);
	if (fd < 0) {
		printf("open %s failed: %s\n", path, strerror(errno));
		goto out;
	}

	int buf_len = lseek(fd, 0, SEEK_END);
	if (buf_len < 0) {
		printf("lseek %s failed: %s\n", path, strerror(errno));
		goto out;
	} else if (buf_len == 0) {
		printf("length of %s is 0\n", path);
		goto out;
	} else if (buf_len > SENSOR_INIT_MAX_SIZE) {
		printf("length %d is too large, %d limit\n",
		       buf_len,
		       (int)SENSOR_INIT_MAX_SIZE);
		goto out;
	}

	lseek(fd, 0, SEEK_SET);
	buf_len = read(fd, (void *)buf, SENSOR_INIT_MAX_SIZE);
	if (buf_len < 0) {
		printf("read error\n");
		goto out;
	}

	struct sensor_init_setting_info *sensor_init = (struct sensor_init_setting_info *)buf;
	char *head_c = (char *)&sensor_init->head;
	head_c[0] = 'S';
	head_c[1] = 'E';
	head_c[2] = 'N';
	head_c[3] = 'S';

	sensor_init->len = buf_len;
	sensor_init->crc = crc32(0, (uint8_t *)buf, sensor_init->len);

	/* dump */
	printf("sensor init info:\n");
	printf("  head: %08x\n", sensor_init->head);
	printf("  length: %d\n", sensor_init->len);
	printf("  crc: %08x\n", sensor_init->crc);
	printf("  mclk freq: %u\n", sensor_init->mclk_freq);
	printf("  mclk index: %u\n", sensor_init->mclk_index);
	printf("  pin_mask: 0x%08x\n", sensor_init->pin_mask);
	printf("  i2c_addr: 0x%02x\n", sensor_init->i2c_addr);
	printf("  reg_addr_size: %u\n", sensor_init->reg_addr_size);
	printf("  reg_value_size: %u\n", sensor_init->reg_value_size);

	close(fd);
	return buf_len;
out:
	close(fd);
	return 0;
}

int init_ae_table_buf(uint8_t *buf, int8_t *path)
{
	int ret = -1;
	int fd = open((char *)path, O_RDONLY);
	if (fd < 0) {
		printf("open %s failed: %s\n", path, strerror(errno));
		ret = 0;
		goto out;
	}
	int buf_len = lseek(fd, 0, SEEK_END);
	if (buf_len < 0) {
		printf("lseek %s failed: %s\n", path, strerror(errno));
		ret = 0;
		goto out;
	} else if (buf_len == 0) {
		printf("length of %s is 0\n",  path);
		ret = 0;
		goto out;
	} else if (buf_len > AE_TABLE_MAX_SIZE) {
		printf("length %d is too large, %d limit\n",
		       buf_len,
		       (int)AE_TABLE_MAX_SIZE);
		ret = 0;
		goto out;
	}
	lseek(fd, 0, SEEK_SET);
	buf_len = read(fd, (void *)buf, AE_TABLE_MAX_SIZE);
	if (buf_len < 0) {
		printf("read error\n");
		ret = 0;
		goto out;
	}
	struct libz_attr_group *libz = (struct libz_attr_group *)buf;

	struct vol_start_value_table_info *aetab_info = (struct vol_start_value_table_info *)&libz->attr.info;
	char *head_c = (char *)&aetab_info->head;
	head_c[0] = 'A';
	head_c[1] = 'T';
	head_c[2] = 'A';
	head_c[3] = 'B';

	aetab_info->crc = crc32(0, libz->data,
				aetab_info->len_day_table + aetab_info->len_night_table +
				aetab_info->len_res1_table + aetab_info->len_res2_table);


	printf("ATAB info:\n");
	printf("  head: %08x\n", aetab_info->head);
	printf("  crc: %08x\n", aetab_info->crc);

	ret = buf_len;
out:
	return ret;
}

int init_riscv_fw_lzma_buff(uint8_t *buf, int8_t *path, int index)
{
	int ret = -1;
	int fd = -1;
	int fd_lzma = -1;
	int32_t buf_len = 0;
	char riscv_fw_lzma_path[PATH_MAX+10] = {0};
	char riscv_fw_lzma_cmd[2*PATH_MAX+100] = {0};
	int riscv_size = 0;
	/* temp_buf is used to read the uncompressed file */
	uint8_t *temp_buf = NULL;

	ret = find_elf_strings((char *)path, (char *)TAG_VERSION, RISCV_FW_MAX_SIZE*3);
	if(!ret){
		printf("Detection of RISC-V firmware failure, RISC-V firmware should be:%s\n",TAG_VERSION);
		exit(1);
	}

	fd = open((char *)path, O_RDONLY);
	if (fd < 0) {
		printf("[%d]:open %s failed: %s\n",__LINE__,path, strerror(errno));
		goto out;
	}

	buf_len = file_size(path);
	if(buf_len < 0){
		printf("[%d]:%s file size error\n",__LINE__,path);
		goto out;
	}

	temp_buf = (uint8_t *)malloc(buf_len);
	if(!temp_buf){
		printf("[%d]:failed to malloc temp buffer size %d\n",__LINE__,buf_len);
		goto out;
	}

	lseek(fd, 0, SEEK_SET);
	buf_len = read(fd, (void *)(temp_buf) , buf_len);
	if (buf_len < 0) {
		printf("[%d]read error\n",__LINE__);
		ret = -1;
		goto out;
	}

	struct riscv_fw_info info;
	char *head_c = (char *)&info.head;
	head_c[0] = 'R';
	head_c[1] = 'I';
	head_c[2] = 'S';
	head_c[3] = 'C';
	info.uncomp_len = buf_len;
	info.com_len = 0;
	/* Calculate CRC using a temp_buf */
	info.uncomp_fw_crc = crc32(0, temp_buf, info.uncomp_len);

	/*
	 * step 1:lzma compress file
	 * step 2:Add header information to buff
	 * step 3:write buff to file
	 * */
	sprintf(riscv_fw_lzma_path, "%s.%s", path, "jzlzma");
	sprintf(riscv_fw_lzma_cmd,"./lzma -z -k -f -9 -o %s %s;rm %s.lzma",riscv_fw_lzma_path, path, path);
	ret = system(riscv_fw_lzma_cmd);
	if(ret < 0){
		printf("[%d]cmd %s failed\n",__LINE__,riscv_fw_lzma_cmd);
		ret = 0;
		goto out;
	}

	fd_lzma = open(riscv_fw_lzma_path, O_RDWR);
	if (fd_lzma < 0) {
		printf("[%d]:open %s failed: %s\n",__LINE__,riscv_fw_lzma_path, strerror(errno));
		ret = 0;
		goto out;
	}
	riscv_size = file_size((int8_t *)riscv_fw_lzma_path);
	if(riscv_size < 0){
		printf("[%d] %s file size return %d\n",__LINE__,riscv_fw_lzma_path,riscv_size);
		ret = 0;
		goto out;
	}
	//get lzma file len
	info.com_len = riscv_size;
	info.index = index;
	lseek(fd_lzma, 0, SEEK_SET);
	ret = read(fd_lzma, buf + RISCV_HW_HEAD_SIZE, riscv_size);
	if (ret < 0) {
		printf("[%d]:read error\n",__LINE__);
		ret = 0;
		goto out;
	}
	info.comp_fw_crc = crc32(0, buf + RISCV_HW_HEAD_SIZE, info.com_len);
	//copy info to buff
	struct riscv_fw_head head;
	memcpy(&head.info, &info , sizeof(info));
	memcpy(buf, &head, RISCV_HW_HEAD_SIZE);


	/*Add header information to the original file*/
	int riscv_fw_size =  info.com_len + RISCV_HW_HEAD_SIZE;
	if(riscv_fw_size > RISCV_FW_MAX_SIZE){
		printf("[%d]:%s file size %d > RISCV_FW_MAX_SIZE\n",__LINE__,riscv_fw_lzma_path,riscv_size);
		ret = 0;
		goto out;
	}
	lseek(fd_lzma, 0, SEEK_SET);
#if 1
	ret = write(fd_lzma, buf, riscv_fw_size);
	if(ret != riscv_fw_size){
		printf("write %s return len %d failed should be %d\n",riscv_fw_lzma_path,ret, riscv_fw_size);
		ret = 0;
		goto out;
	}
#else
	ret = write(fd_lzma, buf + RISCV_HW_HEAD_SIZE, info.com_len);
	if(ret != info.com_len){
		printf("write %s return len %d failed should be %d\n",riscv_fw_lzma_path,ret, riscv_fw_size);
		ret = 0;
		goto out;
	}
#endif
	printf("Riscv info\n");
	printf("  compress(%s):\n", RISCV_FW_LZMA_COMPRESS ? "open":"close");
	printf("  head: %08x\n", info.head);
	printf("  index: %d\n", info.index);
	printf("  uncomp_fw_crc: %08x\n", info.uncomp_fw_crc);
	printf("  comp_fw_crc: %08x\n", info.comp_fw_crc);
	printf("  uncomp len: %d\n", info.uncomp_len);
	printf("  comp len: %d\n", info.com_len);

	ret = riscv_fw_size;
out:
	if(temp_buf){
		free(temp_buf);
		temp_buf = NULL;
	}
	close(fd);
	close(fd_lzma);
	return ret;
}

int init_riscv_fw_buf(uint8_t *buf, int8_t *path, int index)
{
	int ret = -1;
	int buf_len = 0;
	int fd = open((char *)path, O_RDONLY);
	if (fd < 0) {
		printf("open %s failed: %s\n", path, strerror(errno));
		ret = 0;
		goto open_failed;
	}

	buf_len = file_size(path);
	if (buf_len < 0) {
		printf("[%d]read error\n",__LINE__);
		ret = 0;
		goto out;
	}else if(buf_len > RISCV_FW_MAX_SIZE){
		printf("[%d]:%s file size %d > RISCV_FW_MAX_SIZE\n",__LINE__, path, buf_len);
		ret = 0;
		goto out;
	}

	lseek(fd, 0, SEEK_SET);
	buf_len = read(fd, (void *)(buf + sizeof(struct riscv_fw_head)), buf_len);
	if (buf_len < 0) {
		printf("[%d]read error\n",__LINE__);
		ret = 0;
		goto out;
	}
	struct riscv_fw_head *head = (struct riscv_fw_head *)buf;
	memset(head, 0, RISCV_HW_HEAD_SIZE);
	struct riscv_fw_info *info = (struct riscv_fw_info *)&head->info;
	char *head_c = (char *)&(head->info.head);
	head_c[0] = 'R';
	head_c[1] = 'I';
	head_c[2] = 'S';
	head_c[3] = 'C';
	info->uncomp_len = buf_len;
	info->com_len = 0;
	info->uncomp_fw_crc = crc32(0, head->data, (int)buf_len);

	info->index = index;
	printf("Riscv info\n");
	printf("  compress(%s):\n", RISCV_FW_LZMA_COMPRESS ? "open":"close");
	printf("  head: %08x\n", info->head);
	printf("  uncomp_fw_crc: %08x\n", info->uncomp_fw_crc);
	printf("  index: %d\n", info->index);
	printf("  uncomp len: %d\n", info->uncomp_len);
	printf("  comp len: %d\n", info->com_len);

	ret = buf_len + RISCV_HW_HEAD_SIZE;
out:
	close(fd);
open_failed:
	return ret;
}

int init_riscv_fw_lzma_update(uint8_t *buf,int8_t *path)
{
	int ret = -1;
	int fd = open((char *)path, O_RDONLY);
	if (fd < 0) {
		printf("open %s failed: %s\n", path, strerror(errno));
		ret = 0;
		goto out;
	}
	int buf_len = lseek(fd, 0, SEEK_END);
	if (buf_len < 0) {
		printf("lseek %s failed: %s\n", path, strerror(errno));
		ret = 0;
		goto out;
	} else if (buf_len == 0) {
		printf("length of %s is 0\n",  path);
		ret = 0;
		goto out;
	} else if (buf_len > RISCV_FW_SIZE) {
		printf("length %d is too large, %d limit\n",
		       buf_len,
		       (int)RISCV_FW_SIZE);
		ret = 0;
		goto out;
	}
	lseek(fd, 0, SEEK_SET);
	buf_len = read(fd, (void *)buf, RISCV_FW_SIZE);
	if (buf_len < 0) {
		printf("read error\n");
		ret = 0;
		goto out;
	}

	char head_c[4] = {0};
	head_c[0] = 'R';
	head_c[1] = 'I';
	head_c[2] = 'S';
	head_c[3] = 'C';

	if(strncmp((char *)buf, head_c, 4) != 0) {
		printf("[%d] :the head of %s isn`t RISC\n",__LINE__, path);
		return 0;
	}
	ret = buf_len;
out:
	return ret;
}

int init_calibration_fw_lzma_update(int sensor_index,uint8_t *buf)
{
	int fd = 0;
	uint32_t buf_len = 0;
	int ret = 0;
	//get sensor
	char  (*ptr_sensor_iq)[PATH_MAX] = (char  (*)[PATH_MAX])select_sensor_calibration(sensor_index);
	//init buffer
	if ((strlen(ptr_sensor_iq[0]) != 0) && (-1 != access(ptr_sensor_iq[0],F_OK))) {
		fd = open((char *)ptr_sensor_iq[0], O_RDONLY);
		if (fd < 0) {
			printf("[%d]:open %s failed: %s\n",__LINE__, ptr_sensor_iq[0], strerror(errno));
			goto out;
		}

		buf_len = file_size((int8_t *)ptr_sensor_iq[0]);
		if(buf_len < 0){
			printf("[%d]:%s file size -1\n",__LINE__, ptr_sensor_iq[0]);
			ret = 0;
			goto out;
		}

		if(buf_len > SENSOR_CALIBRATION_MAX_SIZE){
			printf("[%s %d] init_calibration_fw_lzma_buff failed\n",__func__,__LINE__);
			goto out;
		}

		ret = read(fd, (void *)(buf), buf_len);
		if(ret < 0){
			printf("[%d] :read error\n",__LINE__);
			ret = 0;
			goto out;
		}
		char head_c[4] = {0};
		head_c[0] = 'S';
		head_c[1] = 'S';
		head_c[2] = 'E';
		head_c[3] = 'T';
		if(strncmp((char*)buf, head_c, 4) != 0) {
			printf("[%d] :the head of %s isn`t SSET\n",__LINE__, ptr_sensor_iq[0]);
			return 0;
		}
	}
out:
	close(fd);
	return ret;
}

int init_calibration_sections(uint8_t *dst_name, IQ *iq, uint8_t *buffer, uint32_t base_addr,  uint32_t rspace)
{
	int st = 0;
	uint32_t total_size = 0;
	uint32_t buf_len = 0;
	char *src_path[MAX_SECTIONS_NUM] = {NULL};
	//init
	REPLACE_EXTENSION_INIT(dst_name, "-day", src_path[0]);
	if(src_path[0] == NULL){
		return 0;
	}
	REPLACE_EXTENSION_INIT(dst_name, "-night", src_path[1]);
	if(src_path[1] == NULL){
		return 0;
	}

	REPLACE_EXTENSION_INIT(dst_name, "-day-wdr", src_path[2]);

	REPLACE_EXTENSION_INIT(dst_name, "-night-wdr", src_path[3]);
	//read all sections
	int8_t *swb = (int8_t *)buffer;
	for(st = 0;st < MAX_SECTIONS_NUM;st++){
		if(-1 == access(src_path[st],F_OK)){
			if(st >= 2)
				continue;
			else{
				printf("%s not exit\n",src_path[st]);
				return -1;
			}
		}
		if(st == 0)
			iq->vmap.section[st].offset = base_addr;
		else
			iq->vmap.section[st].offset = iq->vmap.section[st - 1].offset + iq->vmap.section[st - 1].size;

		buf_len = read_from_file((int8_t *)src_path[st], swb, 0, rspace);
		iq->vmap.section[st].crc = crc32(0, (uint8_t *)swb, buf_len);
		ALIGN_4KB(buf_len);
		total_size += buf_len;
		iq->sections_cnt++;
		iq->vmap.section[st].size = buf_len;

		swb += buf_len;
	}
	if(total_size > PER_IQ_MAX_SIZE){
		printf("Please adjust the DECOMP_CALIBRATION_PER_SIZE to at least %d\n",total_size);
		total_size = -1;

	}
#if 0
	//write dst
	write_to_file(dst_name, buffer, total_size);
#endif

	REPLACE_EXTENSION_DEINIT(src_path[0]);
	REPLACE_EXTENSION_DEINIT(src_path[1]);
	REPLACE_EXTENSION_DEINIT(src_path[2]);
	REPLACE_EXTENSION_DEINIT(src_path[3]);
	return total_size;
}

int init_calibration_fw(uint8_t *src_path, IQ *iq, uint8_t *buf,uint32_t base_addr, uint32_t rspace)
{
	uint32_t total_size = 0;
	uint32_t buf_len = 0;
	//read IQ
	if(-1 == access((char *)src_path,F_OK)){
		return -1;
	}
	buf_len = read_from_file((int8_t *)src_path, (int8_t *)buf, 0, rspace);
	total_size += buf_len;
	iq->vmap.attrs.size = buf_len;
	iq->vmap.attrs.offset = base_addr;
	iq->vmap.attrs.crc = crc32(0, buf, iq->vmap.attrs.size);
	return total_size;
}

int init_calibration_fw_lzma_buff(int sensor_index,
				  uint8_t *buf,
				  struct sensor_calibration_info *sci,
				  uint32_t base_addr,
				  uint32_t rspace_size)
{
	int ret = -1;
	int j = 0;
	//get sensor
	char  (*ptr_sensor_iq)[PATH_MAX] = (char  (*)[PATH_MAX])select_sensor_calibration(sensor_index);
	//init buffer
	for(j = 0; j < MAX_IQ_NUM; j++){
		if(!strlen(ptr_sensor_iq[j])){
			continue;
		}
		if(g_sections){
			ret = init_calibration_sections((uint8_t *)ptr_sensor_iq[j],
							&(sci->sensor[sensor_index].iq_groups[j]),
							buf,
							base_addr,
							rspace_size);
		}else{
			ret = init_calibration_fw((uint8_t *)ptr_sensor_iq[j],
						  &(sci->sensor[sensor_index].iq_groups[j]),
						  buf,
						  base_addr,
						  rspace_size);
		}
		if(ret == -1){
			printf("[%s,%d] init buffer failed\n",__func__,__LINE__);
			exit(1);
		}else if(ret == 0){
			continue;
		}else{
			sci->sensor[sensor_index].iq_cnt++;
			buf += ret;
			base_addr += ret;
			rspace_size -= ret;
		}
	}
	return sci->sensor[sensor_index].iq_cnt;
}

int init_calibration_fw_lzma_compression(uint8_t *buf, uint8_t *path, struct sensor_calibration_info *phi)
{
	int i,j,s;
	int ret = -1;
	int fd_lzma = -1;
	int32_t ss_size = 0;

	char ss_lzma_path[PATH_MAX +10] = {0};
	char ss_lzma_cmd[2*PATH_MAX + 100] = {0};
	/*
	 * step 1:lzma compress file
	 * step 2:Add header information to buff
	 * step 3:write buff to file
	 * */
	sprintf(ss_lzma_path,"%s.%s",path,"jzlzma");
	sprintf(ss_lzma_cmd,"./lzma -z -k -f -9 -o %s %s;rm %s.lzma",ss_lzma_path, path, path);
	ret = system(ss_lzma_cmd);
	if(ret < 0){
		printf("[%d]cmd %s failed\n",__LINE__,ss_lzma_cmd);
		ret = 0;
		goto out;
	}
	fd_lzma = open(ss_lzma_path, O_RDWR);
	if (fd_lzma < 0) {
		printf("[%d]:open %s failed: %s\n",__LINE__,ss_lzma_path, strerror(errno));
		ret = 0;
		goto out;
	}

	ss_size = file_size((int8_t *)ss_lzma_path);
	if(ss_size < 0){
		printf("[%d] %s file size return %d\n",__LINE__,ss_lzma_path,ss_size);
		ret = 0;
		goto out;
	}
	//get lzma file len
	phi->com_len = ss_size;
	lseek(fd_lzma, 0, SEEK_SET);

	//ss_size is lzma file size
	ret = read(fd_lzma, buf + SENSOR_CALIBRATION_HEAD_SIZE, ss_size);
	if (ret < 0) {
		printf("[%d]:read error\n",__LINE__);
		ret = 0;
		goto out;
	}
	phi->comp_fw_crc = crc32(0, (uint8_t *)(buf + SENSOR_CALIBRATION_HEAD_SIZE), phi->com_len);

	//write header
	memcpy(buf, phi, SENSOR_CALIBRATION_HEAD_SIZE);
	/*Add header information to the original file*/
	ss_size = phi->com_len + SENSOR_CALIBRATION_HEAD_SIZE;
	if(ss_size > SENSOR_CALIBRATION_MAX_SIZE){
		print_error("[%d]:%s file size %d overflow, Please adjust the COMP_CALIBRATION_PART_SIZE\n",__LINE__,ss_lzma_path,ss_size);
		ret = 0;
		goto out;
	}

	lseek(fd_lzma, 0, SEEK_SET);
	ret = write(fd_lzma, buf, ss_size);
	if(ret != ss_size){
		printf("write %s return len %dfailed\n",ss_lzma_path,ret);
		ret = 0;
		goto out;
	}

	//debug
	printf("IQ head info\n");
	printf("  compress(%s):\n", CALIBRATION_BIN_LZMA_COMPRESS ? "open":"close");
	printf("  head: %#08x\n", phi->head);
	printf("  uncomp_fw_crc: %#08x\n", phi->uncomp_fw_crc);
	printf("  comp_fw_crc: %#08x\n", phi->comp_fw_crc);
	printf("  uncomp len: %d\n", phi->uncomp_len);
	printf("  comp len: %d\n", phi->com_len);
	for(i = 0;i < phi->sensor_cnt;i ++){
		printf("  Sensor%d\n",i);
		for(j = 0;j < phi->sensor[i].iq_cnt; j++){
			if(g_sections) {
				for(s = 0;s < phi->sensor[i].iq_groups[j].sections_cnt;s ++){
					if(phi->sensor[i].iq_groups[j].vmap.section[s].size){
						printf("   Section[%d]:vmap range %#08x-%#08x,crc %#x\n",s,
						       phi->sensor[i].iq_groups[j].vmap.section[s].offset,
						       phi->sensor[i].iq_groups[j].vmap.section[s].offset+ phi->sensor[i].iq_groups[j].vmap.section[s].size,
						       phi->sensor[i].iq_groups[j].vmap.section[s].crc);
					}
				}
			}else {
				if(phi->sensor[i].iq_groups[j].vmap.attrs.size){
					printf("   IQ[%d]:size %d,crc %#x\n",j, phi->sensor[i].iq_groups[j].vmap.attrs.size,
					       phi->sensor[i].iq_groups[j].vmap.attrs.crc);
				}
			}
		}
	}

out:
	close(fd_lzma);
	return ss_size;
}

int init_calibration_fw_buff(int sensor_index, uint8_t *buf)
{
	int ret = -1;
	int buf_len = 0;
	int fd = -1;
	//get sensor
	char  (*ptr_sensor_iq)[PATH_MAX] = (char  (*)[PATH_MAX])select_sensor_calibration(sensor_index);
	char *path = ptr_sensor_iq[0];
	if(path == NULL) {
		return 0;
	}

	fd = open((char *)path, O_RDONLY);
	if (fd < 0) {
		printf("open %s failed: %s\n", path, strerror(errno));
		ret = 0;
		goto out;
	}
	buf_len = file_size((int8_t *)path);
	if (buf_len < 0) {
		printf("read error\n");
		ret = 0;
		goto out;
	}else if(buf_len > (MAX_IQ_BUFFER)){
		printf("[%d]:%s file size %d > MAX_TAG_SENSOR_SETTING_SIZE:%d\n",__LINE__,path,buf_len, MAX_IQ_BUFFER);
		ret = 0;
		goto out;
	}

	lseek(fd, 0, SEEK_SET);
	ret = read(fd, (void *)(buf), buf_len);
	if(ret < 0){
		printf("[%d] :read error\n",__LINE__);
		ret = 0;
		goto out;
	}
	printf("Read %s size %d bytes\n",path, buf_len);
out:
	close(fd);
	return ret;
}
int init_calibration_fw_process(uint8_t *wr_buf_t)
{
	uint8_t *sensor_calib_buff = NULL;
	uint8_t *dst_files_path = NULL;

	int i = 0;
	int ret = 0;
	int32_t iq_write_buflen = 0;
	int32_t valid_iq_cnt = 0;
	sensor_calib_buff = (uint8_t *)malloc(MAX_IQ_BUFFER);
	if(!sensor_calib_buff){
		printf("failed to malloc sensor_calib_buff size\n");
		goto iq_failed;
	}
	dst_files_path = (uint8_t *)malloc(PATH_MAX);
	if(!dst_files_path){
		printf("failed to malloc PATH_MAX size\n");
		goto iq_failed;
	}
	uint8_t *iq_buffer_ptr = sensor_calib_buff;
	memset(iq_buffer_ptr, 0xff, MAX_IQ_BUFFER);

	struct sensor_calibration_head head;
	memset(&head, 0 ,SENSOR_CALIBRATION_HEAD_SIZE);
	struct sensor_calibration_info *info = &head.info;
	char *head_c = (char *)&(info->head);
	head_c[0] = 'S';
	head_c[1] = 'S';
	head_c[2] = 'E';
	head_c[3] = 'T';
	head.info.version = IQ_CFG_VERSION;
	head.info.per_max_size = PER_IQ_MAX_SIZE;

	if(CALIBRATION_BIN_LZMA_COMPRESS){
		if(g_update){
			printf("The JZLZMA does not support online updates.\n");
			ret = -1;
			goto iq_failed;
		}
		tag_info.attr.calibration_is_comp = 1;
		for(i = 0; i < MAX_SENSOR_NUM ;i++){
			if(select_sensor_calibration(i) == NULL){
				continue;
			}
			if(g_create){
				valid_iq_cnt += init_calibration_fw_lzma_buff(i,
									     (uint8_t *)(iq_buffer_ptr),
									     &head.info,
									     (valid_iq_cnt * PER_IQ_MAX_SIZE),
									     (MAX_IQ_BUFFER - (valid_iq_cnt * PER_IQ_MAX_SIZE)));
				if(!valid_iq_cnt){
					printf("calibration ini buffer failed\n");
					ret = -1;
					goto iq_failed;
				}
			}
			iq_buffer_ptr = (sensor_calib_buff + (valid_iq_cnt * PER_IQ_MAX_SIZE));
			tag_info.attr.calibration_without |= 1 << i;
			head.info.sensor_cnt++;
		}
		//Calculate raw data.
		head.info.uncomp_len	= valid_iq_cnt * PER_IQ_MAX_SIZE;
		head.info.uncomp_fw_crc = crc32(0, sensor_calib_buff, head.info.uncomp_len);
		//Write raw data
		sprintf((char *)dst_files_path,"%s","./sensor_common.bin");
		write_to_file((char *)dst_files_path, (char *)sensor_calib_buff, valid_iq_cnt * PER_IQ_MAX_SIZE);

		//clean raw
		memset(sensor_calib_buff, 0xff, valid_iq_cnt * PER_IQ_MAX_SIZE);
		//raw data compression
		iq_write_buflen = init_calibration_fw_lzma_compression((uint8_t *)(sensor_calib_buff), dst_files_path, &head.info);
		if(iq_write_buflen == 0){
			printf("[%s %d]failed to write senser calibration to buffer, please adjust the PER_IQ_MAX_SIZE size\n",__func__,__LINE__);
			ret = -1;
			goto iq_failed;
		}
		if (g_create){
			ret = write_segment_to_buffer((uint8_t *)(wr_buf_t + SENSOR_CALIBRATION_OFFSET), (uint8_t *)sensor_calib_buff, iq_write_buflen);
		}
		if (ret < 0) {
			printf("failed to write senser calibration to tag file\n");
			goto iq_failed;
		}

	}else{

	}

iq_failed:
	if(sensor_calib_buff){
		free(sensor_calib_buff);
		sensor_calib_buff = NULL;
	}
	if(dst_files_path){
		free(dst_files_path);
		sensor_calib_buff = NULL;
	}
	return ret;
}

#if LDC_ENABLE
static int32_t init_sensor_ldc_fw_lzma_compression(uint8_t *buf, uint8_t *path, struct ldc_config_info *phi)
{
	int32_t ss_size = 0;
	int fd_lzma = -1;
	char ss_lzma_path[PATH_MAX + 10] = {0};
	char ss_lzma_cmd[2*PATH_MAX + 100] = {0};
	uint8_t head_block[LDC_CONFIG_HEAD_SIZE];

	sprintf(ss_lzma_path, "%s.%s", path, "jzlzma");
	sprintf(ss_lzma_cmd, "./lzma -z -k -f -9 -o %s %s;rm %s.lzma", ss_lzma_path, path, path);
	if(system(ss_lzma_cmd) < 0){
		printf("[%d]cmd %s failed\n", __LINE__, ss_lzma_cmd);
		return 0;
	}

	fd_lzma = open(ss_lzma_path, O_RDWR);
	if(fd_lzma < 0){
		printf("[%d]:open %s failed: %s\n", __LINE__, ss_lzma_path, strerror(errno));
		return 0;
	}

	ss_size = file_size((int8_t *)ss_lzma_path);
	if(ss_size < 0){
		printf("[%d] %s file size return %d\n", __LINE__, ss_lzma_path, ss_size);
		close(fd_lzma);
		return 0;
	}
	if(ss_size + (int32_t)LDC_CONFIG_HEAD_SIZE > (int32_t)LDC_PART_MAX_SIZE){
		printf("[%d]:%s compressed to %d bytes, over the %d bytes uboot's "
		       "CONFIG_LDC_SRC_DATA_SIZE window holds\n",
		       __LINE__, ss_lzma_path, ss_size, (int)LDC_PART_MAX_SIZE);
		close(fd_lzma);
		return 0;
	}
	phi->com_len = ss_size;

	lseek(fd_lzma, 0, SEEK_SET);
	if(read(fd_lzma, buf + LDC_CONFIG_HEAD_SIZE, ss_size) != ss_size){
		printf("[%d]:read %s failed\n", __LINE__, ss_lzma_path);
		close(fd_lzma);
		return 0;
	}
	phi->comp_fw_crc = crc32(0, (uint8_t *)(buf + LDC_CONFIG_HEAD_SIZE), phi->com_len);

	memset(head_block, 0, sizeof(head_block));
	memcpy(head_block, phi, sizeof(*phi));
	memcpy(buf, head_block, LDC_CONFIG_HEAD_SIZE);

	ss_size = phi->com_len + LDC_CONFIG_HEAD_SIZE;
	lseek(fd_lzma, 0, SEEK_SET);
	if(write(fd_lzma, buf, ss_size) != ss_size){
		printf("[%d]:write %s failed\n", __LINE__, ss_lzma_path);
		close(fd_lzma);
		return 0;
	}
	close(fd_lzma);

	printf("LDC head info\n");
	printf("  head: %#08x (magic %#08x)\n", phi->head, LDC_CONFIG_HEAD_MAGIC);
	printf("  version: %#x\n", phi->version);
	printf("  uncomp_fw_crc: %#08x\n", phi->uncomp_fw_crc);
	printf("  comp_fw_crc: %#08x\n", phi->comp_fw_crc);
	printf("  uncomp len: %u\n", phi->uncomp_len);
	printf("  comp len: %u\n", phi->com_len);
	printf("  sensor cnt: %u\n", phi->sensor_cnt);
	printf("  per_max_size: %u\n", phi->per_max_size);
	printf("  total write len: %d (header %d + comp %u)\n",
	       ss_size, (int)LDC_CONFIG_HEAD_SIZE, phi->com_len);

	return ss_size;
}

static int init_sensor_ldc_fw_process(uint8_t *wr_buf_t)
{
	uint8_t *ldc_buff = NULL;
	int i = 0;
	int ret = 0;
	int32_t write_len = 0;
	uint32_t per_max_size = 0;
	uint32_t valid_cnt = 0;
	uint32_t sensor_mask = 0;
	struct ldc_config_info info;
	char dst_files_path[PATH_MAX] = {0};

	if(!g_create){
		printf("[Warning]ldc is not packed on --update (the tag cannot grow); "
		       "the tag keeps the area it already has\n");
		return 0;
	}

	ldc_buff = (uint8_t *)malloc(LDC_PART_MAX_SIZE);
	if(!ldc_buff){
		printf("[%s %d]failed to malloc %u bytes for the ldc area\n",
		       __func__, __LINE__, (unsigned)LDC_PART_MAX_SIZE);
		return -1;
	}

	memset(ldc_buff, 0xff, LDC_PART_MAX_SIZE);

	for(i = 0; i < MAX_SENSOR_NUM; i++){
		int ldc_file_len;

		if(!g_sensor_ldc[i][0])
			continue;
		if(access(g_sensor_ldc[i], F_OK) != 0){
			printf("\033[1;33m[Warning]ldc lut not exist(%s)\033[0m\n", g_sensor_ldc[i]);
			continue;
		}
		ldc_file_len = file_size((int8_t *)g_sensor_ldc[i]);
		if(ldc_file_len <= 0){
			printf("\033[1;33m[Warning]ldc lut %s is %d bytes, skipped\033[0m\n",
			       g_sensor_ldc[i], ldc_file_len);
			continue;
		}
		if(ldc_file_len > (int)DECOMP_LDC_PER_SIZE){
			printf("\033[1;31m[%s %d]%s is %d bytes but the ldc slot bound is %d "
			       "bytes; grow DECOMP_LDC_PER_SIZE in tag_generator.h\033[0m\n",
			       __func__, __LINE__, g_sensor_ldc[i], ldc_file_len,
			       (int)DECOMP_LDC_PER_SIZE);
			ret = -1;
			goto out;
		}
		if((uint32_t)ldc_file_len > per_max_size)
			per_max_size = (uint32_t)ldc_file_len;
	}

	if(!per_max_size){
		printf("[Warning]ldc is on but this build has no ldc file to pack; "
		       "the tag carries no ldc area and the boot will skip it\n");
		ret = 0;
		goto out;
	}

	per_max_size = (per_max_size + LDC_SLOT_ALIG - 1) & ~(uint32_t)(LDC_SLOT_ALIG - 1);
	printf("[LDC] slot size = %u bytes (align %u)\n", per_max_size, (unsigned)LDC_SLOT_ALIG);

	for(i = 0; i < MAX_SENSOR_NUM; i++){
		if(!g_sensor_ldc[i][0])
			continue;
		if(access(g_sensor_ldc[i], F_OK) != 0)
			continue;
		if(file_size((int8_t *)g_sensor_ldc[i]) <= 0)
			continue;

		printf("[LDC] sensor%d: %s -> slot%u (offset 0x%x)\n",
		       i, g_sensor_ldc[i], valid_cnt, valid_cnt * per_max_size);
		if(read_from_file((int8_t *)g_sensor_ldc[i],
				  (int8_t *)(ldc_buff + valid_cnt * per_max_size),
				  0, per_max_size) < 0){
			printf("[%s %d]failed to read %s into its slot\n",
			       __func__, __LINE__, g_sensor_ldc[i]);
			ret = -1;
			goto out;
		}
		sensor_mask |= 1u << i;
		valid_cnt++;
	}

	memset(&info, 0, sizeof(info));
	info.head             = LDC_CONFIG_HEAD_MAGIC;
	info.version          = LDC_CONFIG_VERSION;
	info.per_max_size     = per_max_size;
	info.sensor_cnt       = valid_cnt;
	info.uncomp_len       = valid_cnt * per_max_size;
	if(info.uncomp_len > LDC_PART_MAX_SIZE){
		printf("[%s %d]%u sensor(s) x %u bytes = %u bytes would decompress past "
		       "uboot's CONFIG_LDC_DEC_DATA_SIZE (%u)\n",
		       __func__, __LINE__, valid_cnt, per_max_size,
		       info.uncomp_len, (unsigned)LDC_PART_MAX_SIZE);
		ret = -1;
		goto out;
	}
	info.uncomp_fw_crc = crc32(0, ldc_buff, info.uncomp_len);
	printf("[LDC] valid_cnt=%u sensor_cnt=%u mask=0x%x uncomp_len=%u uncomp_crc=0x%08x\n",
	       valid_cnt, info.sensor_cnt, sensor_mask, info.uncomp_len, info.uncomp_fw_crc);

	sprintf(dst_files_path, "%s", "./ldc_common.bin");
	if(write_to_file(dst_files_path, (char *)ldc_buff, info.uncomp_len) < 0){
		printf("[%s %d]failed to write %s\n", __func__, __LINE__, dst_files_path);
		ret = -1;
		goto out;
	}
	write_len = init_sensor_ldc_fw_lzma_compression(ldc_buff, (uint8_t *)dst_files_path, &info);
	if(write_len <= 0){
		printf("[%s %d]failed to compress the ldc tables, see the lzma output above\n",
		       __func__, __LINE__);
		ret = -1;
		goto out;
	}

	if(write_segment_to_buffer((uint8_t *)(wr_buf_t + LDC_PART_OFFSET),
				   (uint8_t *)ldc_buff, write_len) < 0){
		printf("[%s %d]failed to write the ldc area into the tag\n", __func__, __LINE__);
		ret = -1;
		goto out;
	}
	set_fast_load_ldc_info(LDC_PART_OFFSET, (uint32_t)write_len, sensor_mask);
	printf("[LDC] area: offset 0x%x size %d, %u slot(s) of %u bytes\n",
	       (unsigned)LDC_PART_OFFSET, write_len, valid_cnt, per_max_size);

out:
	if(ldc_buff){
		free(ldc_buff);
		ldc_buff = NULL;
	}
	return ret;
}
#endif /*LDC_ENABLE*/

void dump_tag_info_head()
{

}

int dump_tag(const char *path)
{

	uint8_t *buf = (uint8_t *)malloc(MAX_BUFF_LENGTH);
	if (buf == NULL) {
		printf("malloc dump buf failed:%s\n", strerror(errno));
		return -1;
	}

	int fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	printf("dump tag:\n");

	int len = read(fd, buf, MAX_BUFF_LENGTH);
	if (len == 0) {
		printf("empty file\n");
		return -1;
	}

	close(fd);

	if (*(uint32_t *)buf != TAG_HEAD) {
		printf("[%d]Invalid tag main head\n",__LINE__);
		return -1;
	}

	if (*(uint32_t *)(buf + ITERM_MAIN_OFFSET + ITERM_MAIN_LEN - 4) != TAG_END) {
		printf("[%d]Invalid tag main end\n",__LINE__);
		return -1;
	}

	if (*(uint32_t *)(buf + ITERM_BACK_OFFSET) != TAG_HEAD) {
		printf("[%d]Invalid tag backup head\n",__LINE__);
		return -1;
	}

	if (*(uint32_t *)(buf + ITERM_BACK_LEN + ITERM_BACK_OFFSET - 4) != TAG_END) {
		printf("[%d]Invalid tag backup end\n",__LINE__);
		return -1;
	}


	char *cmdline_p = (char *)(buf + CMDLINE_OFFSET);
	uint32_t *cmdline_head_p = (uint32_t *)&g_cmdline_head;
	if (*(uint32_t *)cmdline_p != *cmdline_head_p) {
		printf("Invalid cmdline\n");
	} else {
		printf("cmdline: %s\n", cmdline_p + MAX_HEAD_SIZE);
	}

	char *env_p = (char *)(buf + ENV_OFFSET);
	uint32_t *env_head_p = (uint32_t *)&g_env_head;
	if (*(uint32_t *)env_p != *env_head_p) {
		printf("Invalid env\n");
	} else {
		printf("env: %s\n", env_p + MAX_HEAD_SIZE);
	}

	struct sensor_init_setting_info *sensor_init = (struct sensor_init_setting_info *)(buf + SENSOR_INIT_OFFSET);
	uint32_t *sensor_init_head_p = (uint32_t *)g_sensor_init_head;
	if (sensor_init->head != *sensor_init_head_p) {
		printf("Invalid sensor init setting\n");
	} else {
		printf("Sensor init setting:\n");
		printf("  length: %d\n", sensor_init->len);
		printf("  crc: %08x\n", sensor_init->crc);
		printf("  mclk freq: %u\n", sensor_init->mclk_freq);
		printf("  mclk index: %u\n", sensor_init->mclk_index);
		printf("  pin_mask: 0x%08x\n", sensor_init->pin_mask);
		printf("  i2c_addr: 0x%02x\n", sensor_init->i2c_addr);
		printf("  reg_addr_size: %u\n", sensor_init->reg_addr_size);
		printf("  reg_value_size: %u\n", sensor_init->reg_value_size);
	}

	struct riscv_fw_info *riscv_info = (struct riscv_fw_info *)(buf + RISCV_FW_OFFSET);
	uint32_t *riscv_fw_head_p = (uint32_t *)g_riscv_head;
	if (riscv_info->head != *riscv_fw_head_p) {
		printf("Invalid riscv fw setting\n");
	} else {
		printf("Riscv fw:\n");
		printf("  head: %08x\n",   riscv_info->head);
		printf("  src len: %d\n",  riscv_info->uncomp_len);
		printf("  lzma len: %d\n", riscv_info->com_len);
		printf("  src crc: %08x\n",    riscv_info->uncomp_fw_crc);
	}

	char *bootinfo_p = (char *)(buf + BOOTINFO_OFFSET);
	uint32_t *bootinfo_head_p = (uint32_t *)&g_bootinfo_head;
	if (*(uint32_t *)bootinfo_p != *bootinfo_head_p) {
		printf("Invalid bootinfo\n");
	} else {
		printf("bootinfo: %s\n", bootinfo_p + MAX_HEAD_SIZE);
	}

	char *user0_p = (char *)(buf + USER0_OFFSET);
	uint32_t *user0_head_p = (uint32_t *)&g_user0_head;
	if (*(uint32_t *)user0_p != *user0_head_p) {
		printf("Invalid user0\n");
	} else {
		printf("user0 params: %s\n", user0_p + MAX_HEAD_SIZE);
	}

	char *fwinfo_p = (char *)(buf + FWINFO_OFFSET);
	uint32_t *fwinfo_head_p = (uint32_t *)&g_fwinfo_head;
	if (*(uint32_t *)fwinfo_p != *fwinfo_head_p) {
		printf("Invalid fwinfo\n");
	} else {
		printf("fwinfo: %s\n", fwinfo_p + MAX_HEAD_SIZE);
	}

	/* dump the bakup. */
	printf("\nDump the backup info:\n");
	char *cmdline_bak_p = (char *)(buf + CMDLINE_OFFSET + ITERM_BACK_OFFSET);
	if (*(uint32_t *)cmdline_bak_p != *cmdline_head_p) {
		printf("Invalid cmdline\n");
	} else {
		printf("cmdline: %s\n", cmdline_bak_p + MAX_HEAD_SIZE);
	}

	char *env_bak_p = (char *)(buf + ENV_OFFSET + ITERM_BACK_OFFSET);
	if (*(uint32_t *)env_bak_p != *env_head_p) {
		printf("Invalid env\n");
	} else {
		printf("env: %s\n", env_bak_p + MAX_HEAD_SIZE);
	}

	struct sensor_init_setting_info *sensor_init_bak = (struct sensor_init_setting_info *)(buf + SENSOR_INIT_OFFSET + ITERM_BACK_OFFSET);
	if (sensor_init_bak->head != *sensor_init_head_p) {
		printf("Invalid sensor init setting\n");
	} else {
		printf("Sensor init setting:\n");
		printf("  head: %08x\n", sensor_init_bak->head);
		printf("  length: %d\n", sensor_init_bak->len);
		printf("  crc: %08x\n", sensor_init_bak->crc);
		printf("  mclk freq: %u\n", sensor_init_bak->mclk_freq);
		printf("  mclk index: %u\n", sensor_init_bak->mclk_index);
		printf("  index: %u\n", sensor_init_bak->index);
		printf("  pin_mask: 0x%08x\n", sensor_init_bak->pin_mask);
		printf("  i2c_addr: 0x%02x\n", sensor_init_bak->i2c_addr);
		printf("  i2c_index: 0x%02x\n", sensor_init_bak->i2c_index);
		printf("  reg_addr_size: %u\n", sensor_init_bak->reg_addr_size);
		printf("  reg_value_size: %u\n", sensor_init_bak->reg_value_size);
	}

	char *bootinfo_bak_p = (char *)(buf + BOOTINFO_OFFSET + ITERM_BACK_OFFSET);
	if (*(uint32_t *)bootinfo_bak_p != *bootinfo_head_p) {
		printf("Invalid bootinfo\n");
	} else {
		printf("bootinfo: %s\n", bootinfo_bak_p + MAX_HEAD_SIZE);
	}

	char *user0_bak_p = (char *)(buf + USER0_OFFSET + ITERM_BACK_OFFSET);
	if (*(uint32_t *)user0_bak_p != *user0_head_p) {
		printf("Invalid user0\n");
	} else {
		printf("user0 params: %s\n", user0_bak_p + MAX_HEAD_SIZE);
	}

	char *fwinfo_bak_p = (char *)(buf + FWINFO_OFFSET + ITERM_BACK_OFFSET);
	if (*(uint32_t *)fwinfo_bak_p != *fwinfo_head_p) {
		printf("Invalid fwinfo\n");
	} else {
		printf("fwinfo: %s\n", fwinfo_bak_p + MAX_HEAD_SIZE);
	}

	return 0;
}

int recover_tag(const char *path)
{
	int ret = -1, repair = 0;

	uint8_t *buf = (uint8_t *)malloc(MAX_TAG_ITER_SIZE);
	if (buf == NULL) {
		printf("malloc dump buf failed:%s\n", strerror(errno));
		return -1;
	}

	int tag_fd = open(path, O_RDWR);
	if (tag_fd < 0)
		return -1;

	int len = read(tag_fd, buf, MAX_TAG_ITER_SIZE);
	if (len == 0) {
		printf("empty file\n");
		goto err;
	}
	if (*(uint32_t *)buf != TAG_HEAD) {
		printf("[%d]Invalid tag main head\n",__LINE__);
		return -1;
	}

	if (*(uint32_t *)(buf + ITERM_MAIN_OFFSET + ITERM_MAIN_LEN - 4) != TAG_END) {
		printf("[%d]Invalid tag main end\n",__LINE__);
		return -1;
	}

	if (*(uint32_t *)(buf + ITERM_BACK_OFFSET) != TAG_HEAD) {
		printf("[%d]Invalid tag backup head\n",__LINE__);
		return -1;
	}

	if (*(uint32_t *)(buf + ITERM_BACK_LEN + ITERM_BACK_OFFSET - 4) != TAG_END) {
		printf("[%d]Invalid tag backup end\n",__LINE__);
		return -1;
	}

	char *cmdline_p = (char *)(buf + CMDLINE_OFFSET);
	uint32_t *cmdline_head_p = (uint32_t *)&g_cmdline_head;
	if (*(uint32_t *)cmdline_p != *cmdline_head_p) {
		printf("Invalid cmdline, repair...\n");
		uint8_t *cmdline_bak_p = (uint8_t *)(buf + CMDLINE_OFFSET + ITERM_BACK_OFFSET);
		ret = write_segment_to_file(tag_fd, CMDLINE_OFFSET, cmdline_bak_p, SEGMENT_SIZE);
		if (ret < 0) {
			printf("failed to write cmdline to tag file\n");
			goto err;
		}
		repair++;
	}

	char *env_p = (char *)(buf + ENV_OFFSET);
	uint32_t *env_head_p = (uint32_t *)&g_env_head;
	if (*(uint32_t *)env_p != *env_head_p) {
		printf("Invalid env, repair...\n");
		uint8_t *env_bak_p = (uint8_t *)(buf + ENV_OFFSET + ITERM_BACK_OFFSET);
		ret = write_segment_to_file(tag_fd, ENV_OFFSET, env_bak_p, SEGMENT_SIZE);
		if (ret < 0) {
			printf("failed to write env to tag file\n");
			goto err;
		}
		repair++;
	}

	struct sensor_init_setting_info *sensor_init = (struct sensor_init_setting_info *)(buf + SENSOR_INIT_OFFSET);
	uint32_t *sensor_init_head_p = (uint32_t *)&g_sensor_init_head;
	if (sensor_init->head != *sensor_init_head_p) {
		printf("Invalid sensor init setting, repair...\n");
		uint8_t *sensor_init_bak = (uint8_t *)(buf + SENSOR_INIT_OFFSET + ITERM_BACK_OFFSET);
		ret = write_segment_to_file(tag_fd, SENSOR_INIT_OFFSET, sensor_init_bak, SEGMENT_SIZE);
		if (ret < 0) {
			printf("failed to write sensor init to tag file\n");
			goto err;
		}
		repair++;
	}

	char *bootinfo_p = (char *)(buf + BOOTINFO_OFFSET);
	uint32_t *bootinfo_head_p = (uint32_t *)&g_bootinfo_head;
	if (*(uint32_t *)bootinfo_p != *bootinfo_head_p) {
		printf("Invalid bootinfo, repair...\n");
		uint8_t *bootinfo_bak_p = (uint8_t *)(buf + BOOTINFO_OFFSET + ITERM_BACK_OFFSET);
		ret = write_segment_to_file(tag_fd, BOOTINFO_OFFSET, bootinfo_bak_p, SEGMENT_SIZE);
		if (ret < 0) {
			printf("failed to write bootinfo to tag file\n");
			goto err;
		}
		repair++;
	}

	char *user0_p = (char *)(buf + USER0_OFFSET);
	uint32_t *user0_head_p = (uint32_t *)&g_user0_head;
	if (*(uint32_t *)user0_p != *user0_head_p) {
		printf("Invalid user0, repair...\n");
		uint8_t *user0_bak_p = (uint8_t *)(buf + USER0_OFFSET + ITERM_BACK_OFFSET);
		ret = write_segment_to_file(tag_fd, USER0_OFFSET, user0_bak_p, SEGMENT_SIZE);
		if (ret < 0) {
			printf("failed to write user0 to tag file\n");
			goto err;
		}
		repair++;
	}

	char *fwinfo_p = (char *)(buf + FWINFO_OFFSET);
	uint32_t *fwinfo_head_p = (uint32_t *)&g_fwinfo_head;
	if (*(uint32_t *)fwinfo_p != *fwinfo_head_p) {
		printf("Invalid fwinfo, repair...\n");
		uint8_t *fwinfo_bak_p = (uint8_t *)(buf + FWINFO_OFFSET + ITERM_BACK_OFFSET);
		ret = write_segment_to_file(tag_fd, FWINFO_OFFSET, fwinfo_bak_p, SEGMENT_SIZE);
		if (ret < 0) {
			printf("failed to write bootinfo to tag file\n");
			goto err;
		}
		repair++;
	}

	ret = 0;
	if (repair)
		printf("recover %d segment\n", repair);
	else
		printf("tag is ok\n");
	//	dump_tag(path);
err:
	close(tag_fd);

	return ret;
}

static void usage(void)
{
	printf("Usage:\n");
	printf("tag_generator <option 1> <option 2> [..]:\n");
	printf("\n");
	printf("Options:\n");
	printf("  -d <file>    dump tag file\n");
	printf("  -r <file>    recover tag file(copy backup segment to the invalid)\n");
	printf("  --create\n");
	printf("  --update\n");
	printf("  --tag_path <file path to create or update>\n");
	printf("  --cmdline <cmdline string>\n");
	printf("  --env <environment string>\n");
	printf("  --bootinfo <bootinfo string>\n");
	printf("  --user0 <user0 string>\n");
	printf("  --fwinfo <fwinfo string>\n");
	printf("  --sensor_init <file path of [sensor]_init.bin>\n");
	printf("  --aetab <file path of ae_table_[sensor].bin>\n");
	printf("  --riscv_fw <file path of riscv_fw.bin>\n");
	printf("  --sensor_calibration <file path of [sensor]_setting_mode0.bin>\n");
	printf("  --sensor_ldc <file path of [sensor]-ldc-lut.bin>\n");
	printf("\n");
}

int main(int argc, char *argv[])
{
	int ret = 0;
	int i = 0;

	if (argc == 1) {
		usage();
		return 0;
	}

	while (1) {
		int option_index = 0;
		static struct option long_options[] = {
			{"create", no_argument, 0, 0},
			{"update", no_argument, 0, 0},
			{"tag_path", required_argument, 0, 0},
			{"cmdline", required_argument, 0, 0},
			{"env", required_argument, 0, 0},
			{"bootinfo", required_argument, 0, 0},
			{"user0", required_argument, 0, 0},
			{"fwinfo", required_argument, 0, 0},
			{"sections", required_argument, 0, 0},
			{"sensor0_init", required_argument, 0, 0},
			{"sensor1_init", required_argument, 0, 0},
			{"sensor2_init", required_argument, 0, 0},
			{"sensor3_init", required_argument, 0, 0},
			{"sensor0_aetab", required_argument, 0, 0},
			{"sensor1_aetab", required_argument, 0, 0},
			{"sensor2_aetab", required_argument, 0, 0},
			{"sensor3_aetab", required_argument, 0, 0},
			{"riscv_fw0", required_argument, 0, 0},
			{"riscv_fw1", required_argument, 0, 0},
			{"riscv_fw2", required_argument, 0, 0},
			{"riscv_fw3", required_argument, 0, 0},
			{"sensor0_calibration_bin", required_argument, 0, 0},
			{"sensor1_calibration_bin", required_argument, 0, 0},
			{"sensor2_calibration_bin", required_argument, 0, 0},
			{"sensor3_calibration_bin", required_argument, 0, 0},
	/* ldc config table */
			{"sensor0_ldc", required_argument, 0, 0},
			{"sensor1_ldc", required_argument, 0, 0},
			{"sensor2_ldc", required_argument, 0, 0},
			{"sensor3_ldc", required_argument, 0, 0},
			{0, 0, 0, 0}
		};

		int c = getopt_long_only(argc, argv, "d:r:",
					 long_options, &option_index);
		if (c == -1) break;

		char const *option;
		switch (c) {
		case 0:
			option = long_options[option_index].name;
			if (strcmp(option, "create") == 0) {
				g_create = true;
			} else if (strcmp(option, "update") == 0) {
				g_update = true;
			} else if (strcmp(option, "tag_path") == 0) {
				strncpy(g_tag_path, optarg, PATH_MAX - 1);
			} else if (strcmp(option, "cmdline") == 0) {
				strncpy(g_cmdline, optarg, MAX_CMDLINE_LENGTH - 1);
			} else if (strcmp(option, "env") == 0) {
				strncpy(g_env, optarg, MAX_CMDLINE_LENGTH - 1);
			} else if (strcmp(option, "bootinfo") == 0) {
				strncpy(g_bootinfo, optarg, SEGMENT_SIZE - 1);
			} else if (strcmp(option, "user0") == 0) {
				strncpy(g_user0, optarg, SEGMENT_SIZE - 1);
			} else if (strcmp(option, "fwinfo") == 0) {
				strncpy(g_fwinfo, optarg, SEGMENT_SIZE - 1);
			} else if (strcmp(option, "sections") == 0) {
				g_sections = (atoi(optarg) > 0) ? true: false;
			} else if (strcmp(option, "sensor0_init") == 0) {
				strncpy(&g_sensor_init_path[0][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor1_init") == 0) {
				strncpy(&g_sensor_init_path[1][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor2_init") == 0) {
				strncpy(&g_sensor_init_path[2][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor3_init") == 0) {
				strncpy(&g_sensor_init_path[3][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor0_aetab") == 0) {
				strncpy(&g_ae_table[0][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor1_aetab") == 0) {
				strncpy(&g_ae_table[1][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor2_aetab") == 0) {
				strncpy(&g_ae_table[2][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor3_aetab") == 0) {
				strncpy(&g_ae_table[3][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "riscv_fw0") == 0) {
				strncpy(&g_riscv_fw[0][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "riscv_fw1") == 0) {
				strncpy(&g_riscv_fw[1][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "riscv_fw2") == 0) {
				strncpy(&g_riscv_fw[2][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "riscv_fw3") == 0) {
				strncpy(&g_riscv_fw[3][0], optarg, PATH_MAX -1);
			} else if (strcmp(option, "sensor0_calibration_bin") == 0) {
				char *list_t = malloc(PATH_MAX);
				memset(list_t,0,PATH_MAX);
				strncpy(list_t, optarg, PATH_MAX -1);
				sensor_iq_pack_input((char (*)[PATH_MAX])&g_sensor0_calibration_bin[0][0],list_t);
				free(list_t);
			} else if (strcmp(option, "sensor1_calibration_bin") == 0) {
				char *list_t = malloc(PATH_MAX);
				memset(list_t,0,PATH_MAX);
				strncpy(list_t, optarg, PATH_MAX -1);
				sensor_iq_pack_input((char (*)[PATH_MAX])&g_sensor1_calibration_bin[0][0],list_t);
				free(list_t);
			} else if (strcmp(option, "sensor2_calibration_bin") == 0) {
				char *list_t = malloc(PATH_MAX);
				memset(list_t,0,PATH_MAX);
				strncpy(list_t, optarg, PATH_MAX -1);
				sensor_iq_pack_input((char (*)[PATH_MAX])&g_sensor2_calibration_bin[0][0],list_t);
				free(list_t);
			} else if (strcmp(option, "sensor3_calibration_bin") == 0) {
				char *list_t = malloc(PATH_MAX);
				memset(list_t,0,PATH_MAX);
				strncpy(list_t, optarg, PATH_MAX -1);
				sensor_iq_pack_input((char (*)[PATH_MAX])&g_sensor3_calibration_bin[0][0],list_t);
				free(list_t);
			} else if (strcmp(option, "sensor0_ldc") == 0) {
				strncpy(g_sensor_ldc[0], optarg, PATH_MAX - 1);
			} else if (strcmp(option, "sensor1_ldc") == 0) {
				strncpy(g_sensor_ldc[1], optarg, PATH_MAX - 1);
			} else if (strcmp(option, "sensor2_ldc") == 0) {
				strncpy(g_sensor_ldc[2], optarg, PATH_MAX - 1);
			} else if (strcmp(option, "sensor3_ldc") == 0) {
				strncpy(g_sensor_ldc[3], optarg, PATH_MAX - 1);
			}
			break;
		case 'd':
			g_dump = true;
			strncpy(g_tag_path, optarg, PATH_MAX -1);
			break;

		case 'r':
			g_recover = true;
			strncpy(g_tag_path, optarg, PATH_MAX -1);
			break;

		default:
			usage();
			return -1;
			break;

		}
	}

	if (strlen(g_tag_path) == 0) {
		printf("please set <tag_path>\n");
		return -1;
	}

	if (g_dump) {
		if (access(g_tag_path, R_OK) != 0) {
			printf("%s can't be read\n", g_tag_path);
			return -1;
		}
		return dump_tag(g_tag_path);
	}

	if (g_recover) {
		if (access(g_tag_path, R_OK) != 0) {
			printf("%s can't be read\n", g_tag_path);
			return -1;
		}
		ret = recover_tag(g_tag_path);
		if (ret < 0)
			printf("recover tag failed\n");
		return ret;
	}

	if (g_create && g_update) {
		printf("create and update can't be enabled at the same time\n");
		return -1;
	}

	if (!(g_create || g_update)) {
		printf("at least choose create or update\n");
		return -1;
	}

	if (g_create) {
		if (file_create_ok(g_tag_path) != 0) {
			printf("%s can't be created\n", g_tag_path);
			return -1;
		}
	}

	if (g_update) {
		if (access(g_tag_path, R_OK | W_OK) != 0) {
			printf("%s can't be accessed\n", g_tag_path);
			return -1;
		}
	}

	printf("Show arguments:\n");
	printf("  create=%s\n", g_create ? "true" : "false");
	printf("  update=%s\n", g_update ? "true" : "false");
	printf("  tag_path=%s\n", g_tag_path);
	printf("  cmdline=%s\n", g_cmdline);
	printf("  env=%s\n", g_env);
	printf("  g_bootinfo=%s\n", g_bootinfo);
	printf("  g_user0=%s\n", g_user0);
	printf("  g_fwinfo=%s\n", g_fwinfo);


	uint8_t *wr_buf = (uint8_t *)malloc(TAG_MTD_SET_SIZE * MAX_SENSOR_NUM);
	if (wr_buf == NULL) {
		printf("malloc tag buffer failed:%s\n", strerror(errno));
		return -1;
	}
	memset(wr_buf, 0xff, TAG_MTD_SET_SIZE * MAX_SENSOR_NUM);
	uint8_t *segment_buf = NULL;
	int tag_fd = 0, tag_len = 0;
	uint32_t tag_size = get_mtd_size((char *)g_cmdline,(char *)"(boot)");
	if((tag_size < ITERM_ALL_LEN) || (tag_size < TAG_MTD_SET_SIZE)){
		printf("tag mtd size%d but range(%d %d)\n",tag_size, ITERM_ALL_LEN, TAG_MTD_SET_SIZE);
		return -1;
	}
#if LDC_ENABLE
	uint32_t tag_part_size = tag_size;
	tag_size = TAG_MTD_SET_SIZE;
#else
	if(tag_size > TAG_MTD_SET_SIZE){
		tag_size = TAG_MTD_SET_SIZE;
	}
#endif
	init_tag_info_head(tag_size);
	init_sfc_info();
	init_fast_load_ldc_info();

	for(i = 0;i < MAX_SENSOR_NUM; i++){
		if(g_sensor_init_path[i][0] && g_ae_table[i][0]){
			printf("  [Sensor%d]sensor_init=%s\n", i, g_sensor_init_path[i]);
			printf("  [Sensor%d]ae_table=%s\n", i, g_ae_table[i]);
			tag_info.attr.cameras_on_dev++;
		}
		if(g_riscv_fw[i][0])
			printf("  [Sensor%d]riscv_fw=%s\n", i, g_riscv_fw[i]);
		get_sensor_calibration_path(i);
		get_sensor_ldc_path(i);
	}


	if (g_create) {
		tag_fd = open(g_tag_path, O_CREAT | O_TRUNC | O_RDWR, 0644);
		if (tag_fd < 0) {
			printf("%s can't be create: %s\n", g_tag_path, strerror(errno));
			goto free_buf2;
		}
		tag_len = tag_size;
		/* write the head and thed end */
		*(uint32_t *)(wr_buf + ITERM_MAIN_OFFSET) = TAG_HEAD;
	} else if (g_update) {
		tag_fd = open(g_tag_path, O_RDWR);
		if (tag_fd < 0) {
			printf("%s can't be read/write: %s\n", g_tag_path, strerror(errno));
			goto free_buf2;
		}

		tag_len = read(tag_fd, wr_buf, TAG_MTD_SET_SIZE);
		if (tag_len < 0) {
			printf("read tag file failed:%s\n", strerror(errno));
			goto free_buf2;
		} else if (tag_len == 0) {
			printf("empty tag file\n");
			goto free_buf2;
		} else if (tag_len != TAG_MTD_SET_SIZE) {
			printf("invalid tag size:%d\n", tag_len);
			goto free_buf2;
		}

		/* verify valid tag or not */
		if (*(uint32_t *)wr_buf != TAG_HEAD) {
			printf("invalid tag head\n");
			goto free_buf2;
		}

		if (*(uint32_t *)(wr_buf + MAX_TAG_ITER_SIZE - 4) != TAG_END) {
			printf("invalid tag end\n");
			goto free_buf2;
		}
	}

	/* Sensor init Setting */
	int sensor_init_buf_len = 0;
	int8_t *sensor_init_buf = (int8_t *)malloc(SENSOR_INIT_MAX_SIZE);
	if(!sensor_init_buf){
		printf("failed to malloc sensor_init size%d\n",SENSOR_INIT_MAX_SIZE);
		goto close_file;
	}
	memset((void *)(sensor_init_buf), 0xff, SENSOR_INIT_MAX_SIZE);
	for(i = 0; i < MAX_SENSOR_NUM ;i++){
		if (strlen(g_sensor_init_path[i]) != 0) {
			sensor_init_buf_len += init_sensor_init_buf((int8_t *)(sensor_init_buf + sensor_init_buf_len), (int8_t *)g_sensor_init_path[i]);
			if (!sensor_init_buf_len) {
				printf("init_sensor_init_buf failed\n");
				goto close_file;
			}
		}
		if(sensor_init_buf_len > SENSOR_INIT_MAX_SIZE){
			printf("[%s %d]failed to write senser_init to tag file\n", __func__, __LINE__);
			goto close_file;
		}
	}
	if(sensor_init_buf_len){
		if (g_create){
			ret = write_segment_to_buffer((uint8_t *)(wr_buf + SENSOR_INIT_OFFSET), (uint8_t *)sensor_init_buf, SENSOR_INIT_MAX_SIZE);
		}else if (g_update){
			ret = write_segment_to_file(tag_fd, (uint32_t)SENSOR_INIT_OFFSET, (uint8_t *)sensor_init_buf, SENSOR_INIT_MAX_SIZE);
		}
		if (ret < 0) {
			printf("[%s %d]failed to write senser_init to tag file\n", __func__, __LINE__);
			goto close_file;
		}
	} else if(g_create){
		printf("[%s %d]failed to write senser_init to tag file\n", __func__, __LINE__);
		goto close_file;
	}
	if(sensor_init_buf)
		free(sensor_init_buf);
	/* Sensor init Setting end */
	/* cmdline */
	segment_buf = (uint8_t *)malloc(CMDLINE_MAX_SIZE);
	if(!segment_buf){
		printf("[%s %d] malloc cmdline size%d failed\n",__func__,__LINE__,CMDLINE_MAX_SIZE);
		goto close_file;
	}
	if (strlen(g_cmdline) != 0) {
		uint8_t *cmdline_p = segment_buf;
		memset((void *)(cmdline_p), 0xff, CMDLINE_MAX_SIZE);
		cmdline_p[0] = 'C';
		cmdline_p[1] = 'M';
		cmdline_p[2] = 'D';
		cmdline_p[3] = 'L';
		strcpy((void *)(cmdline_p + MAX_HEAD_SIZE), g_cmdline);

		if (g_create)
			ret = write_segment_to_buffer(wr_buf + CMDLINE_OFFSET, cmdline_p, CMDLINE_MAX_SIZE);
		else if (g_update)
			ret = write_segment_to_file(tag_fd, CMDLINE_OFFSET, cmdline_p, CMDLINE_MAX_SIZE);

		if (ret < 0) {
			printf("failed to write cmdline to tag file\n");
			goto close_file;
		}
	}
	if(segment_buf){
		free(segment_buf);
		segment_buf = NULL;
	}
	/* cmdline end */

	/* env */
	segment_buf = malloc(ENV_MAX_SIZE);
	if(!segment_buf){
		printf("[%s %d] malloc envinfo size%d failed\n",__func__,__LINE__, ENV_MAX_SIZE);
		goto close_file;
	}
	if (strlen(g_env) != 0) {
		uint8_t *env_p = segment_buf;
		memset((void *)(env_p), 0xff, ENV_MAX_SIZE);
		env_p[0] = 'E';
		env_p[1] = 'N';
		env_p[2] = 'V';
		env_p[3] = 'I';
		strcpy((void *)(env_p + MAX_HEAD_SIZE), g_env);
		*(uint32_t *)(env_p + ENV_MAX_SIZE - 4) = TAG_END;

		if (g_create)
			ret = write_segment_to_buffer(wr_buf + ENV_OFFSET, env_p, ENV_MAX_SIZE);
		else if (g_update)
			ret = write_segment_to_file(tag_fd, ENV_OFFSET, env_p, ENV_MAX_SIZE);

		if (ret < 0) {
			printf("failed to write env to tag file\n");
			goto close_file;
		}
	}
	if(segment_buf){
		free(segment_buf);
		segment_buf = NULL;
	}

	/* env end */

	/* bootinfo */
	segment_buf = malloc(BOOTINFO_MAX_SIZE);
	if(!segment_buf){
		printf("[%s %d] malloc bootinfo size%d failed\n",__func__,__LINE__, BOOTINFO_MAX_SIZE);
		goto close_file;
	}
	if (strlen(g_bootinfo) != 0) {
		uint8_t *bootinfo_p = segment_buf;
		memset((void *)(bootinfo_p), 0xff, BOOTINFO_MAX_SIZE);
		bootinfo_p[0] = 'B';
		bootinfo_p[1] = 'T';
		bootinfo_p[2] = 'I';
		bootinfo_p[3] = 'F';
		strcpy((void *)(bootinfo_p + MAX_HEAD_SIZE), g_bootinfo);

		if (g_create){
			ret = write_segment_to_buffer(wr_buf + BOOTINFO_OFFSET, bootinfo_p, BOOTINFO_MAX_SIZE -( MAX_HEAD_SIZE + 1));
		}else if (g_update){
			ret = write_segment_to_file(tag_fd, BOOTINFO_OFFSET, bootinfo_p, BOOTINFO_MAX_SIZE -( MAX_HEAD_SIZE + 1));
		}
		if (ret < 0) {
			printf("failed to write bootinfo to tag file\n");
			goto close_file;
		}
	}
	if(segment_buf){
		free(segment_buf);
		segment_buf = NULL;
	}
	/* bootinfo end */

	/* user0 */
	segment_buf = malloc(USER0_MAX_SIZE);
	if(!segment_buf){
		printf("[%s %d] malloc user size%d failed\n",__func__,__LINE__,USER0_MAX_SIZE);
		goto close_file;
	}
	if (strlen(g_user0) != 0) {
		uint8_t *user0_p = segment_buf;
		memset((void *)(user0_p), 0xff, USER0_MAX_SIZE);

		user0_p[0] = 'U';
		user0_p[1] = 'S';
		user0_p[2] = 'R';
		user0_p[3] = '0';
		strcpy((void *)(user0_p + MAX_HEAD_SIZE), g_user0);

		if (g_create){
			ret = write_segment_to_buffer(wr_buf + USER0_OFFSET, user0_p, strlen(g_user0) + MAX_HEAD_SIZE + 1);
		}else if (g_update){
			ret = write_segment_to_file(tag_fd, USER0_OFFSET, user0_p, USER0_MAX_SIZE);
		}
		if (ret < 0) {
			printf("failed to write user0 to tag file\n");
			goto close_file;
		}
	}
	if(segment_buf){
		free(segment_buf);
		segment_buf = NULL;
	}
	/* user0 end */

	/* Sensor start AE Table */
	uint8_t *ae_table_buf = (uint8_t *)malloc(AE_TABLE_MAX_SIZE);
	int ae_table_buf_len = 0;
	memset((void *)(ae_table_buf), 0xff, AE_TABLE_MAX_SIZE);
	for(i = 0; i < MAX_SENSOR_NUM ;i++){
		if (strlen(g_ae_table[i]) != 0) {
			ae_table_buf_len += init_ae_table_buf((uint8_t *)(ae_table_buf + ae_table_buf_len), (int8_t *)g_ae_table[i]);
			if (!ae_table_buf_len) {
				printf("ae_table_buf_len failed\n");
				goto close_file;
			}
		}
		if(ae_table_buf_len > AE_TABLE_MAX_SIZE){
			printf("[%s %d]failed to write start table to tag file\n",__func__,__LINE__);
			goto close_file;
		}
	}
	if(ae_table_buf_len){
		if (g_create){
			ret = write_segment_to_buffer(wr_buf + AE_TABLE_OFFSET, ae_table_buf, AE_TABLE_MAX_SIZE);
		}else if (g_update){
			ret = write_segment_to_file(tag_fd, AE_TABLE_OFFSET, ae_table_buf, AE_TABLE_MAX_SIZE);
		}
		if (ret < 0) {
			printf("[%s %d]failed to write start table to tag file\n",__func__,__LINE__);
			goto close_file;
		}
	}
	if(ae_table_buf){
		free(ae_table_buf);
		ae_table_buf = NULL;
	}
	/* Sensor init Setting end */


	/* fwinfo */
	segment_buf = malloc(FWINFO_MAX_SIZE);
	if(!segment_buf){
		printf("[%s %d] malloc user size%d failed\n",__func__,__LINE__, FWINFO_MAX_SIZE);
		goto close_file;
	}
	if (strlen(g_fwinfo) != 0) {
		uint8_t *fwinfo_p = segment_buf;
		memset((void *)(fwinfo_p), 0xff, FWINFO_MAX_SIZE);
		fwinfo_p[0] = 'F';
		fwinfo_p[1] = 'W';
		fwinfo_p[2] = 'I';
		fwinfo_p[3] = 'F';
		strcpy((void *)(fwinfo_p + MAX_HEAD_SIZE), g_fwinfo);
		if (g_create) {
			ret = write_segment_to_buffer(wr_buf + FWINFO_OFFSET, fwinfo_p, strlen(g_fwinfo) + MAX_HEAD_SIZE + 1);
		} else if (g_update) {
			ret = write_segment_to_file(tag_fd, FWINFO_OFFSET, fwinfo_p, SEGMENT_SIZE);
			/* fwinfo backup should be update at the same time. */
			ret += write_segment_to_file(tag_fd, FWINFO_OFFSET + ITERM_BACK_OFFSET, fwinfo_p, SEGMENT_SIZE);
		}
		if (ret < 0) {
			printf("failed to write fwinfo to tag file\n");
			goto close_file;
		}
		*(uint32_t *)(wr_buf + ITERM_MAIN_OFFSET + ITERM_MAIN_LEN - 4) = TAG_END;
	}
	if(segment_buf){
		free(segment_buf);
		segment_buf = NULL;
	}
	/* fwinfo end */

	if (g_update) {
		uint32_t calibration_fw_len = 0;
		uint8_t *calibration_fw_buff = (uint8_t *)malloc(COMP_CALIBRATION_PART_SIZE*2);
		if(!calibration_fw_buff){
			printf("failed to malloc calibration fireware size\n");
			goto close_file;
		}
		memset(calibration_fw_buff, 0xff, COMP_CALIBRATION_PART_SIZE*2);
		for(i = 0; i < MAX_SENSOR_NUM ;i++){
			if (select_sensor_calibration(i) == NULL)
				continue;
			calibration_fw_len += init_calibration_fw_lzma_update(i, calibration_fw_buff);
			if (!calibration_fw_len) {
				printf("[%s %d]failed to write calibration fw to tag file\n",__func__,__LINE__);
				free(calibration_fw_buff);
				goto close_file;
			}
			if(calibration_fw_len > COMP_CALIBRATION_PART_SIZE){
				printf("[%s %d]failed to write calibration fw to tag file\n",__func__,__LINE__);
				free(calibration_fw_buff);
				goto close_file;
			}
		}
		if (calibration_fw_len) {
			ret = write_segment_to_file(tag_fd, (uint32_t)CALIBRATION_PART_OFFSET, (uint8_t *)calibration_fw_buff, COMP_CALIBRATION_PART_SIZE);
			if (ret == -1) {
				free(calibration_fw_buff);
				goto close_file;
			}
		}
		free(calibration_fw_buff);
	} else {
#if CALIBRATION_WITHOUT_IS_ENABLE
		ret = init_calibration_fw_process(wr_buf);
		if(ret < 0){
			goto close_file;
		}
#endif/*CALIBRATION_WITHOUT_IS_ENABLE*/
	}
	/* riscv fw */
#if RISCV_FW_WITHOUT_IS_ENABLE
	uint32_t riscv_fw_len = 0, riscv_fw_index_len = 0;
	uint32_t riscv_fw_index_offset = RISCV_FW_OFFSET;
	riscv_fw_buff = (uint8_t *)malloc(RISCV_FW_SIZE*4);
	if(!riscv_fw_buff){
		printf("failed to malloc riscv fireware size\n");
		goto close_file;
	}
	memset(riscv_fw_buff, 0xff, RISCV_FW_SIZE*4);

	for(i = 0; i < MAX_SENSOR_NUM ;i++){
//		memset(riscv_fw_buff, 0xff, RISCV_FW_SIZE);
		if ((strlen(g_riscv_fw[i]) != 0) && (-1 != access(g_riscv_fw[i],F_OK))) {
			if(RISCV_FW_LZMA_COMPRESS){//lzma compress
				if(g_create){
					riscv_fw_index_len = init_riscv_fw_lzma_buff((uint8_t *)(riscv_fw_buff + riscv_fw_len), (int8_t *)g_riscv_fw[i], i);
					tag_info.attr.riscv_fw_is_comp = 1;
					tag_info.attr.riscv_fw_nums++;
				}else if(g_update){
					riscv_fw_index_len += init_riscv_fw_lzma_update((uint8_t *)(riscv_fw_buff + riscv_fw_len), (int8_t *)g_riscv_fw[i]);
				}
			}else{//not lzma
				if(g_create){
					riscv_fw_index_len = init_riscv_fw_buf((uint8_t *)(riscv_fw_buff + riscv_fw_len), (int8_t *)g_riscv_fw[i], i);
					tag_info.attr.riscv_fw_is_comp = 0;
					tag_info.attr.riscv_fw_nums++;
				}
			}
			if (!riscv_fw_index_len) {
				printf("[%s %d]failed to write riscv fw to tag file\n",__func__,__LINE__);
				goto close_file;
			}
			if(riscv_fw_index_len > RISCV_FW_MAX_SIZE * 4){
				printf("[%s %d]failed to write riscv fw to tag file\n",__func__,__LINE__);
				goto close_file;
			}

			if (g_create){
				ret = write_segment_to_buffer((uint8_t *)(wr_buf + riscv_fw_index_offset), (uint8_t *)(riscv_fw_buff + riscv_fw_len), riscv_fw_index_len);
				riscv_fw_index_offset += RISCV_FW_MAX_SIZE;
			}else if (g_update){
				ret = write_segment_to_file(tag_fd, (uint32_t)RISCV_FW_OFFSET, (uint8_t *)riscv_fw_buff, RISCV_FW_MAX_SIZE);
			}
			riscv_fw_len += riscv_fw_index_len;
			tag_info.attr.riscv_fw_without |= 1<<i;
		}else if(strlen(g_riscv_fw[i]) != 0){
			printf("\033[1;33m[Warning]riscv fw not exist(%s)\033[0m\n", g_riscv_fw[i]);
		}
	}
	/* riscv fw end */
#endif /*RISCV_FW_WITHOUT_IS_ENABLE*/
#if LDC_ENABLE
	ret = init_sensor_ldc_fw_process(wr_buf);
	if(ret < 0){
		printf("[%s %d]failed to pack the ldc area\n",__func__,__LINE__);
		goto close_file;
	}
	if(g_create){
		tag_size = LDC_PART_OFFSET + fast_load_ldc_info.area_size;
		tag_len  = tag_size;
		tag_info.attr.tag_mtd_size = tag_size;
		if(tag_size > tag_part_size){
			printf("\033[1;33m[Warning]tag payload is %u bytes but the (tag) "
			       "partition the cmdline declares is %u; grow the (tag) entry "
			       "in mtdparts or drop an ldc table\033[0m\n",
			       tag_size, tag_part_size);
		}
		if(tag_size < TAG_MTD_SET_SIZE ||
		   tag_size > (uint32_t)(TAG_MTD_SET_SIZE * MAX_SENSOR_NUM)){
			printf("[%s %d]tag payload %u does not fit the %u byte buffer\n",
			       __func__,__LINE__, tag_size,
			       (unsigned)(TAG_MTD_SET_SIZE * MAX_SENSOR_NUM));
			goto close_file;
		}
	}
#endif/*LDC_WITHOUT_IS_ENABLE*/
	/* backup create*/
	if (g_create) {
		/*copy struct tag_head_info*/
		tag_info.attr.head_crc = 0;
		tag_info.attr.head_crc = crc32(0, (uint8_t *)&tag_info, TAG_INFO_HEAD_SIZE);
		memcpy((wr_buf+ ITERM_MAIN_OFFSET + MAX_HEAD_SIZE) , &tag_info, TAG_INFO_HEAD_SIZE);
		/*write sfc clk*/
		sfc_init.crc = 0;
		sfc_init.crc = crc32(0,(uint8_t *)&sfc_init,sizeof(struct sfc_init_info));
		memcpy((wr_buf+ SFC_INIT_OFFSET),&sfc_init,sizeof(struct sfc_init_info));
		/*write version*/
		strcpy((char *)(wr_buf+ VERSION_SAVE_OFFSET), (char *)TAG_VERSION);
		init_extra_info();
		memcpy((wr_buf + EXTRA_INFO_OFFSET), &extra_info, sizeof(struct extra_info));
		memcpy((wr_buf + LDC_INFO_OFFSET), &fast_load_ldc_info, sizeof(struct fast_load_ldc_info));

		/* tag bak */
		if(ITERM_MAIN_LEN > ITERM_BACK_LEN){
			printf("iterm and iterm back error\n");
			goto close_file;
		}else{
			memcpy(wr_buf + ITERM_BACK_OFFSET, wr_buf, ITERM_BACK_LEN);
		}
		/* tag bak end*/

		lseek(tag_fd, 0, SEEK_SET);
		ret = write(tag_fd, wr_buf, tag_len);
		if (ret != tag_len) {
			printf("%s write tag size (%d %d)faled: %s\n", __func__,ret, tag_len, strerror(errno));
		}
		/*Create a tag backup partition*/
		if(TAG_BACKUP_NUM >= 1){
			for(int i=0;i<TAG_BACKUP_NUM;i++){
				ret = write(tag_fd, wr_buf, tag_len);
				if (ret != tag_len) {
					printf("%s write tag size (%d %d)faled: %s\n", __func__,ret, tag_len, strerror(errno));
				}
			}
		}
#if ENABLE_MASK_BOOT_FUNC
		printf("The control logic for uboot has been disabled, and the sensor_start_table logic is no longer effective.\n");
#endif
	}
	/*copy struct tag_head_info*/

close_file:
	close(tag_fd);
free_buf2:

	if(segment_buf){
		free(segment_buf);
		segment_buf = NULL;
	}
	if(wr_buf){
		free(wr_buf);
		wr_buf = NULL;
	}

	return 0;

}
