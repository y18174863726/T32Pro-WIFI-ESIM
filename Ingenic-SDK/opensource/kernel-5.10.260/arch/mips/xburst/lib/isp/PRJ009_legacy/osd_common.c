#include "include/user/osd.h"
//#include "include/user/dates.h"
#include "include/osd/imp_common.h"
#include "include/osd/imp_isp.h"
#include "include/osd/imp_osd.h"
#include "include/osd/isp_osd.h"
#include "include/osd/osd_mem.h"
#include "include/tx-isp-common.h"
#include "include/fast_start_common.h"
//#include "include/osd/logodata_100x100_bgra.h"
#include "include/osd/bgramapinfo.h"
#include "include/user/osd.h"
#include <linux/delay.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/sched.h>
#include <linux/time.h>

extern IMP_Sample_OsdParam ipuosdparam;
extern IMP_Sample_OsdParam isposdparam;

static ISP_OSD_TimeConfig g_isp_osd_time = {
	.enable = ISP_OSD_ENABLE_TIMESTAMP,
	.left = 0,
	.top = 0,
	.width = OSD_REGION_WIDTH * OSD_LETTER_NUM,
	.height = OSD_REGION_HEIGHT,
	.stride = OSD_REGION_WIDTH * OSD_LETTER_NUM * 4,
	.group = 0,
};

int update_time(void *p)
{
	IMP_Sample_OsdParam *isposdparam = (IMP_Sample_OsdParam*)p;
	/* generate time */
	int ret = 0;
	int i = 0, j = 0;
	char DateStr[40] = { 0 };
	void *dateData = NULL;
	uint32_t *data = (void *)isposdparam->ptimestamps;
	IMPIspOsdAttrAsm stISPOSDAsm;
	struct tm tm;
	ktime_t next_start;
	const ktime_t period = ktime_set(1, 0);

	if (!g_isp_osd_time.enable) {
		printk("isposd timestamp disabled\n");
		return 0;
	}

	printk("isposd Thread started\n");
	next_start = ktime_get();
	while (!kthread_should_stop()) {
		ktime_t now;
		ktime_t sleep_time;
			time64_t boot_sec;
		unsigned int len = 0;
		int fontadv = 0;
		int penpos_t = 0;
		int penpos = 0;

		now = ktime_get();
		if (ktime_compare(now, next_start) < 0) {
			sleep_time = ktime_sub(next_start, now);
			set_current_state(TASK_INTERRUPTIBLE);
			schedule_hrtimeout(&sleep_time, HRTIMER_MODE_REL);
			if (kthread_should_stop())
				break;
		}

			boot_sec = div_u64(ktime_to_ns(ktime_get_boottime()), NSEC_PER_SEC);
			time64_to_tm(boot_sec, 0, &tm);
			snprintf(DateStr, sizeof(DateStr), "%04ld-%02d-%02d %02d:%02d:%02d",
				 tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
				 tm.tm_hour, tm.tm_min, tm.tm_sec);

		memset(data, 0, OSD_LETTER_NUM * OSD_REGION_HEIGHT * OSD_REGION_WIDTH * sizeof(uint32_t));

		len = strlen(DateStr);  //1970-1-1 0:0:0
		for (i = 0; i < len; i++) {
			switch (DateStr[i]) {
				case '0' ... '9':
					dateData = (void *)gBgramap[DateStr[i] - '0'].pdata; // Bitmap address.
					fontadv = gBgramap[DateStr[i] - '0'].width;  // Font width.
					penpos_t += gBgramap[DateStr[i] - '0'].width;    // Horizontal offset.
					break;
				case '-':
					dateData = (void *)gBgramap[10].pdata;
					fontadv = gBgramap[10].width;
					penpos_t += gBgramap[10].width;
					break;
				case ' ':
					dateData = (void *)gBgramap[11].pdata;
					fontadv = gBgramap[11].width;
					penpos_t += gBgramap[11].width;
					break;
				case ':':
					dateData = (void *)gBgramap[12].pdata;
					fontadv = gBgramap[12].width;
					penpos_t += gBgramap[12].width;
					break;
				default:
					break;
			}
			for (j = 0; j < gBgramapHight; j++) {
				memcpy((void *)((uint32_t *)data + j*OSD_LETTER_NUM*OSD_REGION_WIDTH + penpos),
						(void *)((uint32_t *)dateData + j*fontadv), fontadv*sizeof(uint32_t));
			}
			penpos = penpos_t;
		}

		memset(&stISPOSDAsm, 0, sizeof(stISPOSDAsm));
		stISPOSDAsm.type = ISP_OSD_REG_PIC;
		stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_type = IMP_ISP_PIC_ARGB_8888;
		stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_group = g_isp_osd_time.group;
		stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_argb_type = IMP_ISP_ARGB_TYPE_BGRA;
		stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_pixel_alpha_disable = IMPISP_TUNING_OPS_MODE_DISABLE;
		stISPOSDAsm.stsinglepicAttr.pic.osd_enable = 1;
		stISPOSDAsm.stsinglepicAttr.pic.osd_left = g_isp_osd_time.left;
		stISPOSDAsm.stsinglepicAttr.pic.osd_top = g_isp_osd_time.top;
		stISPOSDAsm.stsinglepicAttr.pic.osd_width = g_isp_osd_time.width;
		stISPOSDAsm.stsinglepicAttr.pic.osd_height = g_isp_osd_time.height;
		stISPOSDAsm.stsinglepicAttr.pic.osd_image = (char*)data;
		stISPOSDAsm.stsinglepicAttr.pic.osd_stride = g_isp_osd_time.stride;

		stISPOSDAsm.stsinglepicAttr.pic.pinum = isposdparam->phandles[ISP_OSD_HANDLE_TIMESTAMP];
		for (i = 0; i < sensor_number; i++) {
			ret = IMP_OSD_SetRgnAttr_PicISP(i, isposdparam->phandles[ISP_OSD_HANDLE_TIMESTAMP], &stISPOSDAsm);
			if (ret < 0) {
				printk("IMP_ISP_SetOSDAttr failed\n");
				return -1;
			}

			ret = IMP_OSD_ShowRgn_ISP(i, isposdparam->phandles[ISP_OSD_HANDLE_TIMESTAMP], 1);
			if (ret < 0) {
				printk("IMP_OSD_ShowRgn_ISP failed\n");
				return -1;
			}
		}

		do {
			next_start = ktime_add(next_start, period);
		} while (ktime_compare(ktime_get(), next_start) >= 0);
	}

	printk("isposd Thread stopped\n");
	return 0;
}

int update_thread(void *p)
{
	IMP_Sample_OsdParam *pipuosdpam = (IMP_Sample_OsdParam*)p;
	/* generate time */
	int i = 0, j = 0;
	char DateStr[40] = { 0 };
	void *dateData = NULL;
	uint32_t *data = (void *)pipuosdpam->ptimestamps;
	struct tm tm;
	ktime_t next_start;
	const ktime_t period = ktime_set(1, 0);

	printk("ipuosd Thread started\n");
	next_start = ktime_get();
	while(!kthread_should_stop()){
		ktime_t now;
		ktime_t sleep_time;
			time64_t boot_sec;
		unsigned int len = 0;
		int fontadv = 0;
		int penpos_t = 0;
		int penpos = 0;

		now = ktime_get();
		if (ktime_compare(now, next_start) < 0) {
			sleep_time = ktime_sub(next_start, now);
			set_current_state(TASK_INTERRUPTIBLE);
			schedule_hrtimeout(&sleep_time, HRTIMER_MODE_REL);
			if (kthread_should_stop())
				break;
		}

			boot_sec = div_u64(ktime_to_ns(ktime_get_boottime()), NSEC_PER_SEC);
			time64_to_tm(boot_sec, 0, &tm);
			snprintf(DateStr, sizeof(DateStr), "%04ld-%02d-%02d %02d:%02d:%02d",
				 tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
				 tm.tm_hour, tm.tm_min, tm.tm_sec);

		memset(data, 0, OSD_LETTER_NUM * OSD_REGION_HEIGHT * OSD_REGION_WIDTH * sizeof(uint32_t));

		// Copy bitmap data for each character into the timestamp buffer.
		len = strlen(DateStr);  //1970-1-1 0:0:0
		for (i = 0; i < len; i++) {
			switch (DateStr[i]) {
				case '0' ... '9':
					dateData = (void *)gBgramap[DateStr[i] - '0'].pdata; // Bitmap address.
					fontadv = gBgramap[DateStr[i] - '0'].width;  // Font width.
					penpos_t += gBgramap[DateStr[i] - '0'].width;    // Horizontal offset.
					break;
				case '-':
					dateData = (void *)gBgramap[10].pdata;
					fontadv = gBgramap[10].width;
					penpos_t += gBgramap[10].width;
					break;
				case ' ':
					dateData = (void *)gBgramap[11].pdata;
					fontadv = gBgramap[11].width;
					penpos_t += gBgramap[11].width;
					break;
				case ':':
					dateData = (void *)gBgramap[12].pdata;
					fontadv = gBgramap[12].width;
					penpos_t += gBgramap[12].width;
					break;
				default:
					break;
			}
			for (j = 0; j < gBgramapHight; j++) {
				memcpy((void *)((uint32_t *)data + j*OSD_LETTER_NUM*OSD_REGION_WIDTH + penpos),
					   (void *)((uint32_t *)dateData + j*fontadv), fontadv*sizeof(uint32_t));
			}
			penpos = penpos_t;
		}

		do {
			next_start = ktime_add(next_start, period);
		} while (ktime_compare(ktime_get(), next_start) >= 0);
	}
	printk("ipuosd Thread stopped\n");
	return 0;
}

int OSD_CreateRgn(uint32_t *timeStampData_ipu, int type)
{
	IMPRgnHandle *phandles;

	if(type == TX_ISP_ISP_OSD_MODE)
	{
		int i, j;

		if (sensor_number <= 0 || sensor_number > MAXSUPCHNMUN ||
		    ISP_OSD_HANDLE_NUM <= 0 ||
		    ISP_OSD_HANDLE_NUM > MAXISPOSDPIC) {
			printk("isposd config invalid, sensors:%d handles:%d\n",
			       sensor_number, ISP_OSD_HANDLE_NUM);
			return -1;
		}

		phandles = kmalloc(ISP_OSD_HANDLE_NUM * sizeof(IMPRgnHandle), GFP_KERNEL);
		if (!phandles)
			return -1;

		for (i = 0; i < sensor_number; i++) {
			for (j = 0; j < ISP_OSD_HANDLE_NUM; j++) {
				int handle = isp_osd_create_rgn(i, 0);

				if (handle < 0) {
					kfree(phandles);
					return -1;
				}
				if (i == 0) {
					phandles[j] = handle;
				} else if (phandles[j] != handle) {
					printk("isposd handle mismatch sensor%d index%d handle:%d expect:%d\n",
					       i, j, handle, phandles[j]);
					kfree(phandles);
					return -1;
				}
			}
		}
		isposdparam.phandles = phandles;
//            isposdparam.type = type;
	} else if(type == TX_ISP_IPU_OSD_MODE){
		int i, j;

		if (sensor_number <= 0 || IPU_OSD_HANDLE_NUM <= 0 ||
		    IPU_OSD_HANDLE_NUM > IPU_OSD_MAX_LAYER_NUM) {
			printk("ipu osd config invalid, sensors:%d handles:%d\n",
			       sensor_number, IPU_OSD_HANDLE_NUM);
			return -1;
		}

		phandles = kmalloc(IPU_OSD_HANDLE_NUM * sizeof(IMPRgnHandle), GFP_KERNEL);
		if (!phandles)
			return -1;

		for (i = 0; i < sensor_number; i++) {
			IMPRgnHandle *handles = ipu_osd_create_rgn(i, timeStampData_ipu);

			if (!handles) {
				kfree(phandles);
				return -1;
			}
			for (j = 0; j < IPU_OSD_HANDLE_NUM; j++) {
				if (i == 0) {
					phandles[j] = handles[j];
				} else if (phandles[j] != handles[j]) {
					printk("ipu osd handle mismatch group%d index%d handle:%d expect:%d\n",
					       i, j, handles[j], phandles[j]);
					kfree(handles);
					kfree(phandles);
					return -1;
				}
			}
			kfree(handles);
		}
		ipuosdparam.phandles = phandles;
//            ipuosdparam.type = type;
	} else {
		printk("invalid osd type:%d\n", type);
		return -1;
	}

	return 0;
}
