#ifndef __TX_ISP_CORE_H__
#define __TX_ISP_CORE_H__

#include <tx-isp-common.h>
#include <lib_tisp.h>

#define TX_ISP_DRIVER_VERSION "H20240624a"
/* apical ISP channel define */
struct tx_isp_core_device {
    /* the common parameters */
    struct tx_isp_video_in *vin[4];
};

extern struct tx_isp_core_device *g_ispcore;

int isp_mbus_to_bayer(uint32_t mbus_code);

#endif /* __TX_ISP_CORE_H__  */
