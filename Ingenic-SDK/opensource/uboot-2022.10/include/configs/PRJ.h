#ifndef __CONFIG_PRJ_H
#define __CONFIG_PRJ_H

#define INGENIC_UBOOT_VERSIONS "H20261117a"

#define voe() printf("%s %d\n", __FILE__, __LINE__)

/**
 * Basic configuration(SOC, Cache, UART, DDR).
 */
/* #define CONFIG_SPL_ALIOS_BOOT */
#define CFG_CPU_SEL_PLL		APLL
#define CFG_DDR_SEL_PLL		MPLL
#define CFG_MACPHY_SEL_PLL	APLL

/*
 * APLL/MPLL 不再单独配置, 由 CPU/DDR 频率派生:
 *   APLL = CPU
 *   MPLL = (DDR > 800MHz) ? DDR : DDR*2   (DDR 时钟 = MPLL/2 分频, 低频档需倍频)
 */
#define CFG_SYS_APLL_FREQ	CONFIG_SYS_CPU_FREQ
#define CFG_SYS_MPLL_FREQ	((CONFIG_SYS_MEM_FREQ > 800000000) ? \
				 CONFIG_SYS_MEM_FREQ : (CONFIG_SYS_MEM_FREQ * 2))

#define  CGU_CLK_SRC {				\
		{MSC, MPLL},			\
		{SRC_EOF,SRC_EOF}		\
	}

#define CFG_SYS_SDRAM_BASE              0x80000000 /* cached (KSEG0) address */
#define CFG_SYS_INIT_SP_OFFSET          0x200000
#define CFG_SDRAM_MAX_SIZE              0x10000000
#define CFG_SPL_VERSION 1

#define CONFIG_SYS_SDRAM_BASE           CFG_SYS_SDRAM_BASE
#define CONFIG_SYS_INIT_SP_OFFSET       CFG_SYS_INIT_SP_OFFSET
#define CONFIG_SYS_UBOOT_BASE           0

#if defined(CONFIG_SPL_MMC_SUPPORT)
#define CONFIG_SYS_MONITOR_LEN                  (640*1024)
#define CFG_SYS_MMCSD_RAW_MODE_U_BOOT_OFFSET    (CONFIG_SPL_PAD_TO / 1024 + 17)  /* spl_size + gpt_offset */
#define CONFIG_SYS_MMCSD_RAW_MODE_U_BOOT_SECTOR (CFG_SYS_MMCSD_RAW_MODE_U_BOOT_OFFSET * 2)
#elif defined(CONFIG_SPL_SFC_NOR_SUPPORT)
#define CONFIG_SYS_MONITOR_LEN                  (400*1024)
#elif defined(CONFIG_SPL_SFC_NAND_SUPPORT)
#define CONFIG_SYS_MONITOR_LEN                  (640*1024)

#define CFG_SFC_QUAD
#define CFG_SPI_NAND_BPP                        (2048 + 64)      /*Bytes Per Page*/
#define CFG_SPI_NAND_PPB                        (64)             /*Page Per Block*/
#define CFG_SYS_NAND_BASE                       0xb3441000
#endif


/* DDR 默认配置 */
#ifdef CONFIG_PRJ_A
#define CFG_DDR3_DEF_TIMING         TIM_DDR3_512M_X8_1333
#ifdef CONFIG_PRJ009
#define CFG_DDR3_DEF_DDRPAR         EFUSE_DDRPAR_V5
#else
#define CFG_DDR3_DEF_DDRPAR         EFUSE_DDRPAR_V4
#endif
#define CFG_DDR3_DEF_DDRP_WRAP      DDRPWRAP_V0

#define CFG_DDR2_DEF_TIMING         KGD_DDR2_512_667
#define CFG_DDR2_DEF_DDRPAR         EFUSE_DDRPAR_V2
#define CFG_DDR2_DEF_DDRP_WRAP      DDRPWRAP_V3

#define CFG_LPDDR3_DEF_TIMING       KGD_LPDDR3_1G_800
#define CFG_LPDDR3_DEF_DDRPAR       EFUSE_DDRPAR_V1
#define CFG_LPDDR3_DEF_DDRP_WRAP    DDRPWRAP_V0
#else
#define CFG_DDR3_DEF_TIMING         KGD_DDR3_1G_1066
#define CFG_DDR3_DEF_DDRPAR         EFUSE_DDRPAR_V1
#define CFG_DDR3_DEF_DDRP_WRAP      DDRPWRAP_V1

#define CFG_DDR2_DEF_TIMING         KGD_DDR2_512_667
#define CFG_DDR2_DEF_DDRPAR         EFUSE_DDRPAR_V2
#define CFG_DDR2_DEF_DDRP_WRAP      DDRPWRAP_V3

#define CFG_LPDDR3_DEF_TIMING       KGD_LPDDR3_1G_800
#define CFG_LPDDR3_DEF_DDRPAR       EFUSE_DDRPAR_V1
#define CFG_LPDDR3_DEF_DDRP_WRAP    DDRPWRAP_V0
#endif

/* 打开 CONFIG_DDRP_ODT_DQ_DRIVER_TEST 后在 DDR 初始化时交互输入 <odt> <cmd> <clk> <dq> <rtt> <dic> */

/**
 * Environment variables configuration (when not using external file)
 */
#ifndef CONFIG_USE_DEFAULT_ENV_FILE
#define BOOTARGS_CONSOLE              "console=ttyS1,115200n8 "
#define BOOTARGS_MEM_DEF              "mem=64M@0x0 rmem=64M@0x4000000 "                        /* 默认内存分配 */
#define BOOTARGS_MEM_256              "mem=22M@0x0 rmem=10M@0x1600000 "                         /* 256Mb(32MB) DDR */
#define BOOTARGS_MEM_512              "mem=41M@0x0 rmem=23M@0x2900000 "                        /* 512Mb(64MB) DDR */
#define BOOTARGS_MEM_1G               "mem=64M@0x0 rmem=64M@0x4000000 "                        /* 1Gb(128MB)  DDR */
#define BOOTARGS_MEM_2G               "mem=128M@0x0 rmem=128M@0x8000000 "                      /* 2Gb(256MB)  DDR */
#define BOOTARGS_MEM_4G               "mem=128M@0x0 rmem=128M@0x8000000 mem=256M@0x50000000 "  /* 4Gb(512MB)  DDR */
#define BOOTARGS_MEM_8G               "mem=128M@0x0 rmem=128M@0x8000000 mem=512M@0x50000000 "  /* 8Gb(1GB)    DDR */
/* rootfs config */
#define BOOTARGS_MMC_ROOTFS           "root=/dev/mmcblk0p2 rw rootdelay=1 "
#define BOOTARGS_SQUASHFS_ROOTFS      "rootfstype=squashfs root=/dev/mtdblock2 rw "
#define BOOTARGS_UBI_ROOTFS           "ubi.mtd=2 root=ubi0:rootfs rootfstype=ubifs rw "
#define BOOTARGS_JFFS2_ROOTFS         "rootfstype=jffs2 root=/dev/mtdblock2 rw "
/* partition config */
#define BOOTARGS_SFCNOR_FDT_PARTITION "mtdparts=sfc0_nor:512k(boot),2560k(kernel),2048k(root),64k(dtb),-(appfs) "
#define BOOTARGS_SFCNOR_PARTITION     "mtdparts=sfc0_nor:512k(boot),2560k(kernel),2048k(root),-(appfs) "
#define BOOTARGS_SFCNAND_PARTITION    "mtdparts=sfc0_nand:1M(uboot),3M(kernel),20M(root),-(appfs) "
/* #define BOOTARGS_SFCNOR_PARTITION     " mtdparts=sfc0_nor:256k(boot),2560k(kernel),2048k(root),-(appfs),16M@0(all)" */
/* bootcmd config */
#define BOOTCMD_MMC                   "mmc read ${kernel_addr_r} 0x1800 0x3000; bootm ${kernel_addr_r} "
#define BOOTCMD_SFCNOR                "sf probe;sf read ${kernel_addr_r} 0x80000 0x280000;bootm ${kernel_addr_r} "
#define BOOTCMD_SFCNAND               "mtd read spi-nand0 ${kernel_addr_r} 0x100000 0x300000;bootm ${kernel_addr_r} "

#define BOOTARGS_INIT    " init=/linuxrc "
#ifdef CONFIG_FAST_BOOT
#define BOOTARGS_FAST   "lpj=11968512 quiet "
#else
#define BOOTARGS_FAST ""
#endif

#if defined(CONFIG_PRJ_A)
	/* PRJ_A 运行期由 board_late_init 依据 DDR_SIZE 选择 bootargs_mem, DEF 作兜底 */
	#define BOOTARGS_MEM BOOTARGS_CONSOLE "${bootargs_mem} "
#elif defined(CONFIG_DDR2_256M_667)
	#define BOOTARGS_MEM BOOTARGS_CONSOLE BOOTARGS_MEM_256
#elif defined(CONFIG_DDR_PARAMS_STRUCT)
	#define BOOTARGS_MEM BOOTARGS_CONSOLE BOOTARGS_MEM_DEF
#elif defined(CONFIG_PRJ_N) || defined(CONFIG_PRJ_NQ) || defined(CONFIG_PRJ_ZN) || defined(CONFIG_PRJ_VN) || defined(CONFIG_PRJ_VNP)
	#define BOOTARGS_MEM BOOTARGS_CONSOLE BOOTARGS_MEM_1G
#elif defined(CONFIG_PRJ_XQ) || defined(CONFIG_PRJ_ZX)
	#define BOOTARGS_MEM BOOTARGS_CONSOLE BOOTARGS_MEM_2G
#elif defined(CONFIG_PRJ_LQ) || defined(CONFIG_PRJ_ZL) || defined(CONFIG_PRJ_VL)
	#define BOOTARGS_MEM BOOTARGS_CONSOLE BOOTARGS_MEM_512
#else
	#define BOOTARGS_MEM BOOTARGS_CONSOLE "${bootargs_mem} "
#endif

#ifdef CONFIG_SPL_MMC_SUPPORT
	#define BOOTARGS_ROOTFS BOOTARGS_MMC_ROOTFS
	#define BOOTARGS_PARTITION ""
	#define CONFIG_BOOTCOMMAND BOOTCMD_MMC
#elif defined(CONFIG_SPL_SFC_NOR_SUPPORT)
	#define BOOTARGS_ROOTFS BOOTARGS_SQUASHFS_ROOTFS
	#define BOOTARGS_PARTITION BOOTARGS_SFCNOR_PARTITION
	#define CONFIG_BOOTCOMMAND BOOTCMD_SFCNOR
#elif defined(CONFIG_SPL_SFC_NAND_SUPPORT)
	#define BOOTARGS_ROOTFS BOOTARGS_UBI_ROOTFS
	#define BOOTARGS_PARTITION BOOTARGS_SFCNAND_PARTITION
	#define CONFIG_BOOTCOMMAND BOOTCMD_SFCNAND
#endif

#define CONFIG_USE_BOOTARGS
#define CONFIG_BOOTARGS BOOTARGS_MEM BOOTARGS_INIT BOOTARGS_ROOTFS BOOTARGS_PARTITION BOOTARGS_FAST

/* Network configuration */
#define CONFIG_GATEWAYIP    192.168.2.1
#define CONFIG_IPADDR       192.168.2.121
#define CONFIG_NETMASK      255.255.255.0
#define CONFIG_SERVERIP     10.3.2.4

/* Boot configuration */
#define CONFIG_BOOTDELAY    1

#ifdef CONFIG_FIT
#define PRJ_DEFAULT_KERNEL_ADDR_R "0x82000000"
#else
#define PRJ_DEFAULT_KERNEL_ADDR_R "0x80600000"
#endif

/* Additional environment variables */
#ifdef CONFIG_PRJ_A
/* PRJ_A 不预置 bootargs_mem: 首启由 board_late_init 依 DDR_SIZE 动态填,
 * 之后尊重用户 saveenv 的值 */
#define CONFIG_EXTRA_ENV_SETTINGS \
    "kernel_addr_r=" PRJ_DEFAULT_KERNEL_ADDR_R "\0"
#else
#define CONFIG_EXTRA_ENV_SETTINGS \
    "kernel_addr_r=" PRJ_DEFAULT_KERNEL_ADDR_R "\0"  \
    "bootargs_mem=mem=64M@0x0 rmem=64M@0x4000000\0"
#endif

#endif /* CONFIG_USE_DEFAULT_ENV_FILE */

#ifndef REG32
#define REG32(addr) (*((volatile unsigned int *)(addr)))
#endif

#endif /* __CONFIG_ISVP_PRJ_H */
