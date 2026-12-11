#ifndef __LIB_TX_ISP_H__
#define __LIB_TX_ISP_H__

#include <linux/platform_device.h>
#include <linux/types.h>

#include "lib_base.h"
#include "tx-isp-common.h"

#define ISP_PRINTK(format, ...) printk("[ISP][%s, %d]: " format, __func__, __LINE__, ##__VA_ARGS__)

#endif /* __LIB_TX_ISP_H__ */