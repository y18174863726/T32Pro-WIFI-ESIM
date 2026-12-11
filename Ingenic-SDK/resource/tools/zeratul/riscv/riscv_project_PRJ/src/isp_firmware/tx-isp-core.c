#include <riscv.h>
#include <tx-isp-core.h>
#include "log.h"

struct tx_isp_core_device gstIspCore = {0};
struct tx_isp_core_device *g_ispcore = &gstIspCore;

int isp_mbus_to_bayer(uint32_t mbus_code)
{
	int bayer = -1;

	switch (mbus_code) {
	case TISP_VI_FMT_SBGGR8_1X8:
	case TISP_VI_FMT_SGBRG8_1X8:
	case TISP_VI_FMT_SGRBG8_1X8:
	case TISP_VI_FMT_SRGGB8_1X8:
	case TISP_VI_FMT_SRGIB8_1X8:
	case TISP_VI_FMT_SBGIR8_1X8:
	case TISP_VI_FMT_SRIGB8_1X8:
	case TISP_VI_FMT_SBIGR8_1X8:
	case TISP_VI_FMT_SGRBI8_1X8:
	case TISP_VI_FMT_SGBRI8_1X8:
	case TISP_VI_FMT_SIRBG8_1X8:
	case TISP_VI_FMT_SIBRG8_1X8:
	case TISP_VI_FMT_SRGGI8_1X8:
	case TISP_VI_FMT_SBGGI8_1X8:
	case TISP_VI_FMT_SGRIG8_1X8:
	case TISP_VI_FMT_SGBIG8_1X8:
	case TISP_VI_FMT_SGIRG8_1X8:
	case TISP_VI_FMT_SGIBG8_1X8:
	case TISP_VI_FMT_SIGGR8_1X8:
	case TISP_VI_FMT_SIGGB8_1X8:
		bayer = 0;
		break;
	case TISP_VI_FMT_SBGGR10_1X10:
	case TISP_VI_FMT_SGBRG10_1X10:
	case TISP_VI_FMT_SGRBG10_1X10:
	case TISP_VI_FMT_SRGGB10_1X10:
	case TISP_VI_FMT_SRGIB10_1X10:
	case TISP_VI_FMT_SBGIR10_1X10:
	case TISP_VI_FMT_SRIGB10_1X10:
	case TISP_VI_FMT_SBIGR10_1X10:
	case TISP_VI_FMT_SGRBI10_1X10:
	case TISP_VI_FMT_SGBRI10_1X10:
	case TISP_VI_FMT_SIRBG10_1X10:
	case TISP_VI_FMT_SIBRG10_1X10:
	case TISP_VI_FMT_SRGGI10_1X10:
	case TISP_VI_FMT_SBGGI10_1X10:
	case TISP_VI_FMT_SGRIG10_1X10:
	case TISP_VI_FMT_SGBIG10_1X10:
	case TISP_VI_FMT_SGIRG10_1X10:
	case TISP_VI_FMT_SGIBG10_1X10:
	case TISP_VI_FMT_SIGGR10_1X10:
	case TISP_VI_FMT_SIGGB10_1X10:
		bayer = 1 << 16;
		break;
	case TISP_VI_FMT_SBGGR12_1X12:
	case TISP_VI_FMT_SGBRG12_1X12:
	case TISP_VI_FMT_SGRBG12_1X12:
	case TISP_VI_FMT_SRGGB12_1X12:
	case TISP_VI_FMT_SRGIB12_1X12:
	case TISP_VI_FMT_SBGIR12_1X12:
	case TISP_VI_FMT_SRIGB12_1X12:
	case TISP_VI_FMT_SBIGR12_1X12:
	case TISP_VI_FMT_SGRBI12_1X12:
	case TISP_VI_FMT_SGBRI12_1X12:
	case TISP_VI_FMT_SIRBG12_1X12:
	case TISP_VI_FMT_SIBRG12_1X12:
	case TISP_VI_FMT_SRGGI12_1X12:
	case TISP_VI_FMT_SBGGI12_1X12:
	case TISP_VI_FMT_SGRIG12_1X12:
	case TISP_VI_FMT_SGBIG12_1X12:
	case TISP_VI_FMT_SGIRG12_1X12:
	case TISP_VI_FMT_SGIBG12_1X12:
	case TISP_VI_FMT_SIGGR12_1X12:
	case TISP_VI_FMT_SIGGB12_1X12:
		bayer = 2 << 16;
		break;
	default:
		printf("[ %s:%d ] the format(0x%08x) of input couldn't be handled!\n", __func__,
		       __LINE__, (unsigned int)mbus_code);
		bayer = -1;
		break;
	}

	switch (mbus_code) {
	case TISP_VI_FMT_SRGGB8_1X8:
	case TISP_VI_FMT_SRGGB10_1X10:
	case TISP_VI_FMT_SRGGB12_1X12:
		bayer += 0;
		break;
	case TISP_VI_FMT_SBGGR8_1X8:
	case TISP_VI_FMT_SBGGR10_1X10:
	case TISP_VI_FMT_SBGGR12_1X12:
		bayer += 1;
		break;
	case TISP_VI_FMT_SGRBG8_1X8:
	case TISP_VI_FMT_SGRBG10_1X10:
	case TISP_VI_FMT_SGRBG12_1X12:
		bayer += 2;
		break;
	case TISP_VI_FMT_SGBRG8_1X8:
	case TISP_VI_FMT_SGBRG10_1X10:
	case TISP_VI_FMT_SGBRG12_1X12:
		bayer += 3;
		break;
	case TISP_VI_FMT_SRGIB8_1X8:
	case TISP_VI_FMT_SRGIB10_1X10:
	case TISP_VI_FMT_SRGIB12_1X12:
		bayer += 4;
		break;
	case TISP_VI_FMT_SBGIR8_1X8:
	case TISP_VI_FMT_SBGIR10_1X10:
	case TISP_VI_FMT_SBGIR12_1X12:
		bayer += 5;
		break;
	case TISP_VI_FMT_SRIGB8_1X8:
	case TISP_VI_FMT_SRIGB10_1X10:
	case TISP_VI_FMT_SRIGB12_1X12:
		bayer += 6;
		break;
	case TISP_VI_FMT_SBIGR8_1X8:
	case TISP_VI_FMT_SBIGR10_1X10:
	case TISP_VI_FMT_SBIGR12_1X12:
		bayer += 7;
		break;
	case TISP_VI_FMT_SGRBI8_1X8:
	case TISP_VI_FMT_SGRBI10_1X10:
	case TISP_VI_FMT_SGRBI12_1X12:
		bayer += 8;
		break;
	case TISP_VI_FMT_SGBRI8_1X8:
	case TISP_VI_FMT_SGBRI10_1X10:
	case TISP_VI_FMT_SGBRI12_1X12:
		bayer += 9;
		break;
	case TISP_VI_FMT_SIRBG8_1X8:
	case TISP_VI_FMT_SIRBG10_1X10:
	case TISP_VI_FMT_SIRBG12_1X12:
		bayer += 10;
		break;
	case TISP_VI_FMT_SIBRG8_1X8:
	case TISP_VI_FMT_SIBRG10_1X10:
	case TISP_VI_FMT_SIBRG12_1X12:
		bayer += 11;
		break;
	case TISP_VI_FMT_SRGGI8_1X8:
	case TISP_VI_FMT_SRGGI10_1X10:
	case TISP_VI_FMT_SRGGI12_1X12:
		bayer += 12;
		break;
	case TISP_VI_FMT_SBGGI8_1X8:
	case TISP_VI_FMT_SBGGI10_1X10:
	case TISP_VI_FMT_SBGGI12_1X12:
		bayer += 13;
		break;
	case TISP_VI_FMT_SGRIG8_1X8:
	case TISP_VI_FMT_SGRIG10_1X10:
	case TISP_VI_FMT_SGRIG12_1X12:
		bayer += 14;
		break;
	case TISP_VI_FMT_SGBIG8_1X8:
	case TISP_VI_FMT_SGBIG10_1X10:
	case TISP_VI_FMT_SGBIG12_1X12:
		bayer += 15;
		break;
	case TISP_VI_FMT_SGIRG8_1X8:
	case TISP_VI_FMT_SGIRG10_1X10:
	case TISP_VI_FMT_SGIRG12_1X12:
		bayer += 16;
		break;
	case TISP_VI_FMT_SGIBG8_1X8:
	case TISP_VI_FMT_SGIBG10_1X10:
	case TISP_VI_FMT_SGIBG12_1X12:
		bayer += 17;
		break;
	case TISP_VI_FMT_SIGGR8_1X8:
	case TISP_VI_FMT_SIGGR10_1X10:
	case TISP_VI_FMT_SIGGR12_1X12:
		bayer += 18;
		break;
	case TISP_VI_FMT_SIGGB8_1X8:
	case TISP_VI_FMT_SIGGB10_1X10:
	case TISP_VI_FMT_SIGGB12_1X12:
		bayer += 19;
		break;
	default:
		printf("[ %s:%d ] the format(0x%08x) of input couldn't be handled!\n", __func__,
		       __LINE__, (unsigned int)mbus_code);
		bayer = -1;
		break;
	}
	return bayer;
}
