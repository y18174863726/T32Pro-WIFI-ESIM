#ifndef __CONFIG_PRJ_A_H__
#define __CONFIG_PRJ_A_H__

#define CONFIG_DDR_TYPE_DDR3
/* 1. 频率配置
 * PRJ-A DDR board configuration.
 * PRJ-A DDR 板级配置。
 *
 *    Supported DDR clock options / 支持的 DDR 时钟选项：
 *    DDR_400M, DDR_450M, DDR_500M, DDR_533M, DDR_540M, DDR_550M,
 *    DDR_560M, DDR_570M, DDR_580M, DDR_590M, DDR_600M, DDR_650M,
 *    DDR_667M, DDR_700M, DDR_750M, DDR_762M, DDR_800M, DDR_900M,
 *    DDR_933M, DDR_1066M.
 *
 */
#define DDR_667M

/* 2. 位宽CONFIG_DDRC_HALF_BUS 配置
 * 单颗 8bit  DDR，只接 DQ0-DQ7  : 打开 CONFIG_DDRC_HALF_BUS
 * 双颗 8bit  DDR，拼成 DQ0-DQ15 : 不打开 CONFIG_DDRC_HALF_BUS
 * 单颗 16bit DDR，接 DQ0-DQ15   : 不打开 CONFIG_DDRC_HALF_BUS
 */
#define CONFIG_DDRC_HALF_BUS


/* 3. 选择单颗颗粒容量-位宽-速率规格(单选) */
/* #define CONFIG_DDR3_512M_X8_800 */
/* #define CONFIG_DDR3_512M_X8_1066 */
/* #define CONFIG_DDR3_512M_X8_1333 */
/* #define CONFIG_DDR3_512M_X8_1600 */
/* #define CONFIG_DDR3_512M_X8_1866 */
/* #define CONFIG_DDR3_512M_X8_2133 */

/* #define CONFIG_DDR3_1G_X8_800 */
/* #define CONFIG_DDR3_1G_X8_1066 */
#define CONFIG_DDR3_1G_X8_1333
/* #define CONFIG_DDR3_1G_X8_1600 */
/* #define CONFIG_DDR3_1G_X8_1866 */
/* #define CONFIG_DDR3_1G_X8_2133 */

/* #define CONFIG_DDR3_2G_X8_800 */
/* #define CONFIG_DDR3_2G_X8_1066 */
/* #define CONFIG_DDR3_2G_X8_1333 */
/* #define CONFIG_DDR3_2G_X8_1600 */
/* #define CONFIG_DDR3_2G_X8_1866 */
/* #define CONFIG_DDR3_2G_X8_2133 */
/* PRJ008/PRJ009 X8单颗最大容量仅支持1Gb，2G_X8按1G使用。 */

/* #define CONFIG_DDR3_512M_X16_800 */
/* #define CONFIG_DDR3_512M_X16_1066 */
/* #define CONFIG_DDR3_512M_X16_1333 */
/* #define CONFIG_DDR3_512M_X16_1600 */
/* #define CONFIG_DDR3_512M_X16_1866 */
/* #define CONFIG_DDR3_512M_X16_2133 */

/* #define CONFIG_DDR3_1G_X16_800 */
/* #define CONFIG_DDR3_1G_X16_1066 */
/* #define CONFIG_DDR3_1G_X16_1333 */
/* #define CONFIG_DDR3_1G_X16_1600 */
/* #define CONFIG_DDR3_1G_X16_1866 */
/* #define CONFIG_DDR3_1G_X16_2133 */

/* #define CONFIG_DDR3_2G_X16_800 */
/* #define CONFIG_DDR3_2G_X16_1066 */
/* #define CONFIG_DDR3_2G_X16_1333 */
/* #define CONFIG_DDR3_2G_X16_1600 */
/* #define CONFIG_DDR3_2G_X16_1866 */
/* #define CONFIG_DDR3_2G_X16_2133 */

#endif
