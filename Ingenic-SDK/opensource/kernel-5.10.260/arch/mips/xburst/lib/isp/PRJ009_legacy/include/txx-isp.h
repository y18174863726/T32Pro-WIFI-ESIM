/*
 * Video Class definitions of Tomahawk series SoC.
 *
 * Copyright 2017, <xianghui.shen@ingenic.com>
 *
 * This file is licensed under the terms of the GNU General Public
 * License version 2.  This program is licensed "as is" without any
 * warranty of any kind, whether express or implied.
 */

#ifndef __TX_ISP_H__
#define __TX_ISP_H__

#define DUMMY_CLOCK_RATE 0x0000ffff

/* --------------------------------------------------------------------------
 * T-video constants
 */

/*
 * the names of subdev are defined here.
 */
#define TX_ISP_VIN_NAME "isp-w00"
#define TX_ISP_CSI_NAME "isp-w01"
#define TX_ISP_VIC_NAME "isp-w02"
#define TX_ISP_CORE_NAME "isp-m0"
#define TX_ISP_IVDC_NAME "isp-ivdc"
#define TX_ISP_LDC_NAME "isp-ldc"
#define TX_ISP_MSCA_NAME "isp-msca"

/* the name of subdev resource */
#define TX_ISP_DEV_NAME "isp-device"
#define TX_ISP_IRQ_NAME "isp-irq"
#define TX_ISP_IRQ_ID "isp-irq-id"

/* Video pad Descriptor */
struct tx_isp_pad_descriptor {
	unsigned char type;
	unsigned char links_type;
	/*unsigned char  links_type[TX_ISP_LINKS_PER_PADS];*/
};

/*
   @ name: the clock's name
   @ rate: the rate of the clock.
   */
struct tx_isp_device_clk {
	const char *name;
	unsigned long rate;
};

/* All TX descriptors have these 2 fields at the beginning */
struct tx_isp_descriptor {
	unsigned char type;
	unsigned char subtype;
	unsigned char parentid;
	unsigned char unitid;
};

/* Video device entity Descriptor */
struct tx_isp_device_descriptor {
	unsigned char type;
	unsigned char subtype;
	unsigned char parentid;
	unsigned char unitid;
	unsigned char entity_num;
	struct platform_device **entities;
};

/* Video subdev entity Descriptor */
struct tx_isp_subdev_descriptor {
	unsigned char type;
	unsigned char subtype;
	unsigned char parentid;
	unsigned char unitid;
	unsigned char clks_num;
	struct tx_isp_device_clk *clks;
	unsigned char pads_num;
	struct tx_isp_pad_descriptor *pads;
};

/* Video widget entity Descriptor */
struct tx_isp_widget_descriptor {
	unsigned char type;
	unsigned char subtype;
	unsigned char parentid;
	unsigned char unitid;
	unsigned char clks_num;
	struct tx_isp_device_clk *clks;
};

#endif /*__TX_ISP_H__*/
