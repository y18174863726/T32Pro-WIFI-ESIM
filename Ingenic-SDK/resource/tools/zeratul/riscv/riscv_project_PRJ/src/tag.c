#include <riscv.h>
#include "log.h"
#include <tag.h>
/* #include <crc32.h> */
#include <stdlib.h>
#include <linux/ctype.h>
#include <riscv_gpio.h>
#include <riscv_isp.h>
#include <tx-isp-common.h>

static char *g_cmdlineP = NULL;
char *g_envP = NULL;
static uint32_t base_addr = 0;
/* int g_sensorNum = 0; */
/* int user_wdr_mode = 0; */
int g_riscvNum = 0;
#if SOC_PRJ008
int g_mdnsEn = 0;
#endif
int g_softPhStartEv[SENSOR_NUM_MAX] = {1000, 1000, 1000, 1000};
int g_softSecEv[SENSOR_NUM_MAX] = {200, 200 , 200, 200};
int g_irMode = 2;
char g_debugMode = 0;
int g_evValue[2]={0,0};
#if SOC_PRJ008
int g_useNumSensor = 0;
#endif
int g_hvflipMode[SENSOR_NUM_MAX] = {0};
#if 0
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
#endif

unsigned long long simple_strtoull(const char *cp, char **endp,
					unsigned int base)
{
	unsigned long long result = 0, value;

	if (*cp == '0') {
		cp++;
		if ((*cp == 'x' || *cp == 'X') && isxdigit(cp[1])) {
			base = 16;
			cp++;
		}

		if (!base)
			base = 8;
	}

	if (!base)
		base = 10;

	while (isxdigit(*cp) && (value = isdigit(*cp) ? *cp - '0'
		: (islower(*cp) ? toupper(*cp) : *cp) - 'A' + 10) < base) {
		result = result * base + value;
		cp++;
	}

	if (endp)
		*endp = (char *) cp;

	return result;
}

static unsigned long parse_num(const char* addr, const char *strs ,int dfv)
{
	char* num_str = strstr(addr, strs);
	if (num_str == NULL) {
		return dfv;
	}
	num_str += strlen(strs);
	return atoi(num_str);
}

static unsigned long long memparse(const char *ptr, char **retptr)
{
	char *endptr;	/* local pointer to end of parsed string */

	unsigned long long ret = simple_strtoull(ptr, &endptr, 0);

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

unsigned int g_memSize = 0;
unsigned int g_rmemSize = 0;
unsigned int g_rmemStart = 0;
struct tag_info_head *g_pTagHead;
struct tag_info_head g_tagHeadGlobal;
struct vol_start_value_table_info g_startAeTable[SENSOR_NUM_MAX] = {0};
struct pwm_config g_startPwmCfg[SENSOR_NUM_MAX] = {0};
struct gpio_user_config g_startGpioCfg[SENSOR_NUM_MAX] = {0};
struct vol_start_value_table g_startAeTableData[VI_MAX][RISCV_AETABLE_LEN];

int tag_head_info_analysis(char *buf)
{
	/* uint32_t tag_head_crc = 0; */
	struct tag_info_head local_tag_head;

	memset(&g_tagHeadGlobal, 0 , TAG_INFO_HEAD_SIZE);
	g_pTagHead = (struct tag_info_head *)(buf+4);
	memcpy(&local_tag_head, g_pTagHead, TAG_INFO_HEAD_SIZE);
	local_tag_head.attr.head_crc = 0;
#if 0
	tag_head_crc = g_pTagHead->attr.head_crc;
	if(tag_head_crc != crc32(0, &local_tag_head, TAG_INFO_HEAD_SIZE)){
		printf("tag_head_crc=0x%x now_crc=0x%x\n", tag_head_crc, crc32(0, &local_tag_head, TAG_INFO_HEAD_SIZE));
		return -1;
	}
#endif
	memcpy(&g_tagHeadGlobal , g_pTagHead, TAG_INFO_HEAD_SIZE);
	return 0;
}

void load_tag_params(void)
{
	char *q;
	int i;

/* LOAD_ENV_NUM 用于解析带下标的数字参数，支持 0x、0 前缀和十进制；
 * 参数依次为：前缀、目标数组、默认值、数组长度。 */
#define LOAD_ENV_NUM(prefix, dest, def_val, nmax)			\
	do {								\
		int _i, _plen = strlen(prefix);				\
		char *_p = g_envP;					\
									\
		for (_i = 0; _i < (nmax); _i++)				\
			(dest)[_i] = (def_val);				\
		while ((_p = strstr(_p, prefix)) != NULL) {		\
			char *_v = _p + _plen;				\
									\
			/* 前缀后为 N=VALUE。 */		\
			if (_v[0] < '0' || _v[0] > '9' || _v[1] != '=') { \
				_p = _v;				\
				continue;				\
			}						\
			_i = _v[0] - '0';				\
			if (_i < (nmax))				\
				(dest)[_i] = simple_strtoull(_v + 2, NULL, 0); \
			_p = _v + 2;					\
		}							\
	} while (0)
	LOAD_ENV_NUM("soft_ph_startev", g_softPhStartEv, 750, SENSOR_NUM_MAX);
	LOAD_ENV_NUM("soft_sec_ev",     g_softSecEv,     200, SENSOR_NUM_MAX);
	LOAD_ENV_NUM("ev_value",        g_evValue,        100, 2);
	LOAD_ENV_NUM("hvflip_mode_s",   g_hvflipMode,     0, SENSOR_NUM_MAX);
#undef LOAD_ENV_NUM

	/* 参数有效性检查。 */
	for (i = 0; i < SENSOR_NUM_MAX; i++) {
		if (g_hvflipMode[i] > TX_ISP_SENSOR_HVFLIP_HVFLIP) {
			printf_info("tag param: hvflip_mode_s%d=%d out of range, use 0\n",
				i, g_hvflipMode[i]);
			g_hvflipMode[i] = TX_ISP_SENSOR_HVFLIP_NOMAL;
		}
	}

	g_irMode = 2;
	q = strstr(g_envP, "ir_mode_s0=");
	if (q != NULL) {
		q += strlen("ir_mode_s0=");
		if (strncmp(q, "off", 3) == 0)
			g_irMode = 0;
		else if (strncmp(q, "on", 2) == 0)
			g_irMode = 1;
	}

	/* g_sensorNum = parse_num(g_envP,"sensor_num=",0); */

	/* 调试开关。 */
	g_debugMode = parse_num(g_envP,"debug=",0);

#if SOC_PRJ008
	/* 传感器数量。 */
	g_useNumSensor = parse_num(g_envP,"use_num_sensor=",0);
	if (g_useNumSensor > SENSOR_NUM_MAX) {
		g_useNumSensor = SENSOR_NUM_MAX;
	}
#endif

	/* ISP 帧数。 */
	g_riscvNum = parse_num(g_envP,"riscv_num=", ISP_FRAME_NUM);
#if SOC_PRJ008
	g_mdnsEn = parse_num(g_envP,"mdns_en=", MDNS_ENABLE);
#endif
}

int load_tag(char *tag_buf)
{
	unsigned int table_len = 0;
	char *p = NULL;
	char *retptr = NULL;
	char *cmdline_p;
	char *cmdline_bak_p;
	uint32_t cmdline_head;
	uint8_t *cmdline_head_p = (uint8_t *)&cmdline_head;

	tag_buf = (char *)((unsigned int)tag_buf & (~(0x7<<29)));
	printf_debug("load tag addr:0x%x\n", (unsigned int)tag_buf);

	if ((*(uint32_t *)tag_buf != TAG_HEAD) ||
	    (*(uint32_t *)(tag_buf + MAX_TAG_ITER_MA_SIZE - 4) != TAG_END)) {
		/* 主分区无效时使用备份分区。 */
		if ((*(uint32_t *)(tag_buf + 32 * 1024) != TAG_HEAD) ||
		    (*(uint32_t *)(tag_buf + MAX_TAG_ITER_MA_SIZE + 32 * 1024 - 4) != TAG_END)) {
			printf("tag error\n");
			return -1;
		}
		if (tag_head_info_analysis(tag_buf + 32 * 1024) < 0) {
			printf("%s\n",TAG_ERROR_HEAD_PRINTF(TAG_INFO_CRC_ERROR));
			return -1;
		}
	}else{
		if (tag_head_info_analysis(tag_buf) < 0) {
			printf("%s\n",TAG_ERROR_HEAD_PRINTF(TAG_INFO_CRC_ERROR));
			return -1;
		}
	}

	cmdline_p = (char *)(tag_buf + GET_TAG_BLOCK_OFFSET(cmdline));
	cmdline_bak_p = (char *)(tag_buf + GET_TAG_BLOCK_OFFSET(cmdline) + 32 * 1024);
	cmdline_head_p[0] = 'C';
	cmdline_head_p[1] = 'M';
	cmdline_head_p[2] = 'D';
	cmdline_head_p[3] = 'L';
	if (*(uint32_t *)cmdline_p == cmdline_head) {
		g_cmdlineP = cmdline_p + MAX_HEAD_SIZE;
	}else if(*(uint32_t *)cmdline_bak_p == cmdline_head){
		g_cmdlineP = cmdline_bak_p + MAX_HEAD_SIZE ;
	}else {
		printf("%s\n",TAG_ERROR_CMD_PRINTF(-2));
		return -1;
	}

	p = strstr(g_cmdlineP, "mem=");
	if (p == NULL) {
		printf("%s\n",TAG_ERROR_SYS_PRINTF(-2));
		return -1;
	}
	g_memSize = memparse(p + 4, &retptr);

	p = strstr(g_cmdlineP, "rmem=");
	if (p == NULL) {
		printf("%s\n",TAG_ERROR_SYS_PRINTF(-2));
		return -1;
	}
	g_rmemSize = memparse(p + 5, &retptr);
	if (*retptr == '@')
		g_rmemStart = memparse(retptr + 1, NULL);

	char *env_p = (char *)(tag_buf + GET_TAG_BLOCK_OFFSET(env));
	char *env_bak_p = (char *)(tag_buf + GET_TAG_BLOCK_OFFSET(env) + 32*1024);
	uint32_t env_head,i;
	uint8_t *env_head_p = (uint8_t *)&env_head;
	env_head_p[0] = 'E';
	env_head_p[1] = 'N';
	env_head_p[2] = 'V';
	env_head_p[3] = 'I';
	if (*(uint32_t *)env_p == env_head) {
		g_envP = env_p + MAX_HEAD_SIZE;
	}else if(*(uint32_t *)env_bak_p == env_head){
		g_envP = env_bak_p + MAX_HEAD_SIZE;
	}else {
		printf("%s\n",TAG_ERROR_ENV_PRINTF(-2));
		return -1;
	}

	load_tag_params();

	base_addr = 0;
	uint32_t ae_table_head = 0;
	uint8_t *ae_table_head_p = (uint8_t *)&ae_table_head;
	ae_table_head_p[0] = 'A';
	ae_table_head_p[1] = 'T';
	ae_table_head_p[2] = 'A';
	ae_table_head_p[3] = 'B';
	if(GET_TAG_BLOCK_NUMS > SENSOR_NUM_MAX){
		printf("%s\n",TAG_ERROR_ATAB_PRINTF(-1));
	}else{
		base_addr = (uint32_t)(tag_buf + GET_TAG_BLOCK_OFFSET(aetable));
		for(i = 0; i < GET_TAG_BLOCK_NUMS;i++){
			struct libz_attr_group *start_grp	= (struct libz_attr_group *)(base_addr);
			struct libz_attr_group *start_bak_grp   = (struct libz_attr_group *)(base_addr + 32*1024);
			if (start_grp->attr.info.head == ae_table_head) {
				table_len = VOL_START_TABLE_SIZE * (start_grp->attr.info.len_day_table + start_grp->attr.info.len_night_table + start_grp->attr.info.len_res1_table + start_grp->attr.info.len_res2_table);
				if(table_len/VOL_START_TABLE_SIZE > RISCV_AETABLE_LEN){
					printf("tablelen[%d] greater than RISC-V tablelen[%d], Please increase the tableleng of RISC-V.\n", table_len, RISCV_AETABLE_LEN);
					return -1;
				}
				/* printf("table len data:0x%x\n", (unsigned int)start_grp->data); */
				memcpy(&g_startAeTable[i], &start_grp->attr.info, sizeof(struct vol_start_value_table_info));
				memcpy(g_startAeTableData[i], start_grp->data, table_len);
				memcpy(&g_startPwmCfg[i],  &start_grp->attr.pwmc, sizeof(struct pwm_config));
				memcpy(&g_startGpioCfg[i], &start_grp->attr.gpioc, sizeof(struct gpio_user_config));
				base_addr			    = (uint32_t)GET_NEXT_AETAB(start_grp);//get next addr
			}else if (start_bak_grp->attr.info.head == ae_table_head) {
				table_len = VOL_START_TABLE_SIZE * (start_bak_grp->attr.info.len_day_table + start_bak_grp->attr.info.len_night_table + start_bak_grp->attr.info.len_res1_table + start_bak_grp->attr.info.len_res2_table);
				if(table_len/VOL_START_TABLE_SIZE > RISCV_AETABLE_LEN){
					printf("tablelen[%d] greater than RISC-V tablelen[%d], Please increase the tableleng of RISC-V.\n", table_len, RISCV_AETABLE_LEN);
					return -1;
				}
				memcpy(&g_startAeTable[i], &start_bak_grp->attr.info, sizeof(struct vol_start_value_table_info));
				memcpy(g_startAeTableData[i], start_bak_grp->data, table_len);
				memcpy(&g_startPwmCfg[i],  &start_bak_grp->attr.pwmc, sizeof(struct pwm_config));
				memcpy(&g_startGpioCfg[i], &start_bak_grp->attr.gpioc, sizeof(struct gpio_user_config));
				base_addr			    = (uint32_t)GET_NEXT_AETAB(start_bak_grp);//get next addr
			}else {
				printf("%s\n",TAG_ERROR_ATAB_PRINTF(-3));
			}
		}
	}
#if 0
	for(i = 0; i < 4; i++){
		printf("pwm 0 period %d duty_ns %d enable %d port %d pins %d func %d\n", g_startPwmCfg[0]->period_ns[i], g_startPwmCfg[0]->duty_ns[i], g_startPwmCfg[0]->gpio[i].enable,
			   g_startPwmCfg[0]->gpio[i].port, g_startPwmCfg[0]->gpio[i].func, g_startPwmCfg[0]->gpio[i].pins);
	}
	for(i = 0; i < 4; i++){
		printf("pwm 1 period %d duty_ns %d enable %d port %d pins %d func %d\n", g_startPwmCfg[1]->period_ns[i], g_startPwmCfg[1]->duty_ns[i], g_startPwmCfg[1]->gpio[i].enable,
			   g_startPwmCfg[1]->gpio[i].port, g_startPwmCfg[1]->gpio[i].func, g_startPwmCfg[1]->gpio[i].pins);
	}
#endif
	return 0;
}


void tag_gpio_control(void)
{
	int i = 0;
	struct gpio_user_config *io_info;
	int set;
	GET_STARTTABLE_GPIO(io_info, SENSOR0_INDEX);
	for(i = 0;i < 8;i++){
		printf_debug("io_info->gpio[%d].enable=%d\n",i,io_info->gpio[i].enable);
		if(io_info->gpio[i].enable){
			gpio_direction_output(io_info->gpio[i].pin_mask, io_info->gpio[i].output);
			if(io_info->gpio[i].pullup)
				set = GPIO_PULL_UP;
			else if(io_info->gpio[i].pulldown)
				set = GPIO_PULL_DOWN;
			else
				set = GPIO_DISABLE_PULL;
			gpio_set_pull(io_info->gpio[i].pin_mask ,set);
		}
	}
}
