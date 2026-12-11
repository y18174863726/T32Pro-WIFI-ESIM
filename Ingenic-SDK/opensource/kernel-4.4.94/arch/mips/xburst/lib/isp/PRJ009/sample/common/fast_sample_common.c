#include "fast_sample_common.h"
#include "fast_sample_common_riscv.h"
#include <linux/mutex.h>

struct tx_isp_sensor_fast_attr  __attribute__((weak)) sensor0;
struct tx_isp_sensor_fast_attr  __attribute__((weak)) sensor1;
struct tx_isp_sensor_fast_attr  __attribute__((weak)) sensor2;
struct tx_isp_sensor_fast_attr  __attribute__((weak)) sensor3;

struct chn_conf g_chn[FS_CHN_MAX] = {0};
FastInitParam fast_param;

const char *const tx_isp_fast_sample_tag __attribute__((weak));

int32_t fast_sample_init(void)
{
	int i = 0;

	if (tx_isp_fast_sample_tag)
		printk(KERN_INFO "fast sample entry: %s\n", tx_isp_fast_sample_tag);

	memset(&fast_param, 0x00, sizeof(FastInitParam));

	fast_param.camera_mode = camera_mode;
	fast_param.use_num_sensor = use_num_sensor;
	fast_param.sensor_number = sensor_number;
	fast_param.i2c_num = i2c_num;

	fast_param.riscv.is_pass = 1;

	fast_param.isp[0].sensor.calibration_mode = sensor_calibration_mode;
	fast_param.isp[1].sensor.calibration_mode = sensor0_calibration_mode;
	fast_param.isp[2].sensor.calibration_mode = sensor1_calibration_mode;

	fast_param.is_night = IR_STATUS_DAY;
	fast_param.isp[0].sensor_wdr_mode = 0;
	fast_param.isp[0].user_wdr_mode = user_wdr_mode;

	fast_param.direct_mode = direct_mode;
	for (i = 0; i < FS_CHN_MAX; i++) {
		fast_param.fchannel[i].width = frame_channel_width[i];
		fast_param.fchannel[i].height = frame_channel_height[i];
		fast_param.fchannel[i].max_width = frame_channel_max_width[i];
		fast_param.fchannel[i].max_height = frame_channel_max_height[i];
		fast_param.fchannel[i].nrvbs = frame_channel_nrvbs[i];
	}

	fast_param.ldc_enable = 0;

	memset(g_chn, 0x00, sizeof(g_chn));

	return 0;
}

static int sensor_info_init(int vinum, IMPSensorInfo *info)
{
	struct tx_isp_sensor_fast_attr *sensor = NULL;
	switch(vinum){
	case 3:
		sensor = SENSOR_DRIVER_ATTR_INIT(3);
		strcpy(info->name, sensor->name);
		strcpy(info->i2c.type, sensor->name);
		info->cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		info->i2c.addr = sensor->i2c_addr;
		if(i2c_num == 2)
			info->i2c.i2c_adapter_id = 1;
		else
			info->i2c.i2c_adapter_id = 0;
		info->rst_gpio = -1;//PC27
		info->pwdn_gpio = -1;
		info->power_gpio = -1;
		info->switch_gpio = GPIO_PC(04);
		info->switch_gpio_state = -1;
		info->video_interface =  IMPISP_SENSOR_VI_MIPI_CSI1;
		info->mclk = IMPISP_SENSOR_MCLK1;
		info->default_boot = 0;//need match sensor driver
		info->sensor_id = 3;
		break;

	case 2:
		sensor = SENSOR_DRIVER_ATTR_INIT(2);
		strcpy(info->name, sensor->name);
		strcpy(info->i2c.type, sensor->name);
		info->cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		info->i2c.addr = sensor->i2c_addr;
		info->i2c.i2c_adapter_id = 0;
		info->rst_gpio = -1;//PC27
		info->pwdn_gpio = -1;
		info->power_gpio = -1;
		info->switch_gpio = GPIO_PC(02);
		info->switch_gpio_state = -1;
		info->video_interface =  IMPISP_SENSOR_VI_MIPI_CSI0;
		info->mclk = IMPISP_SENSOR_MCLK0;
		info->default_boot = 0;//need match sensor driver
		info->sensor_id = 2;
		break;

	case 1:
		sensor = SENSOR_DRIVER_ATTR_INIT(1);
		strcpy(info->name, sensor->name);
		strcpy(info->i2c.type, sensor->name);
		info->cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		info->i2c.addr = sensor->i2c_addr;
		if(i2c_num == 2)
			info->i2c.i2c_adapter_id = 1;
		else
			info->i2c.i2c_adapter_id = 0;
		info->rst_gpio = -1;//PC27
		info->pwdn_gpio = -1;
		info->power_gpio = -1;
		info->switch_gpio = GPIO_PC(04);
		info->switch_gpio_state = -1;
		info->video_interface =  IMPISP_SENSOR_VI_MIPI_CSI1;
		info->mclk = IMPISP_SENSOR_MCLK1;
		info->default_boot = 0;//need match sensor driver
		info->sensor_id = 1;
		break;

	case 0:
		sensor = SENSOR_DRIVER_ATTR_INIT(0);
		strcpy(info->name, sensor->name);
		strcpy(info->i2c.type, sensor->name);
		info->cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		info->i2c.addr = sensor->i2c_addr;
		info->i2c.i2c_adapter_id = 0;
		info->rst_gpio = GPIO_PA(15);//-1;//PC27
		info->pwdn_gpio = -1;
		info->power_gpio = -1;
		info->switch_gpio = GPIO_PC(02);
		info->switch_gpio_state = -1;
		info->video_interface =  IMPISP_SENSOR_VI_MIPI_CSI0;
		info->mclk = IMPISP_SENSOR_MCLK0;
		info->default_boot = 3;//0;//need match sensor driver
		info->sensor_id = 0;
		break;
	default:
		printk(KERN_ERR "*********** sensor_number must be > 0 !!! ***********\n");
		return -1;
		break;
	}

	fast_param.isp[vinum].sensor.width = sensor->width;
	fast_param.isp[vinum].sensor.height = sensor->height;

	return 0;
}

static int get_sensor_info(int vinum, IMPSensorInfo *info)
{
	int ret = 0;

	switch(vinum) {
	case 0:
		SENSOR_DRIVER_CHECK(0);
		break;
	case 1:
		SENSOR_DRIVER_CHECK(1);
		break;
	case 2:
		SENSOR_DRIVER_CHECK(2);
		break;
	case 3:
		SENSOR_DRIVER_CHECK(3);
		break;
	}

	memset(info, 0x00, sizeof(IMPSensorInfo));
	ret = sensor_info_init(vinum, info);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] sensor_info_init failed ret=%d\n", __func__, __LINE__, ret);
		return -1;
	}

#if 0
	const struct tx_isp_riscv_sensor_info *sinfo;

	sinfo = tx_isp_riscv_hf_get_sensor_info(vinum);
	if (sinfo != NULL) {
		printk("sensor vinum%d riscv: boot %d i2c 0x%02x/%d mclk %d rst %d pwdn %d sw %d/%d pwr %d\n",
		       vinum, sinfo->default_boot, sinfo->i2c_addr, sinfo->i2c_index,
		       sinfo->mclk_index, sinfo->reset_gpio, sinfo->pwdn_gpio,
		       sinfo->switch_gpio, sinfo->switch_gpio_state, sinfo->power_gpio);
		if (sinfo->default_boot >= 0)
			info->default_boot = sinfo->default_boot;
		if (sinfo->i2c_addr >= 0)
			info->i2c.addr = sinfo->i2c_addr;
		if (sinfo->i2c_index >= 0)
			info->i2c.i2c_adapter_id = sinfo->i2c_index;
		if (sinfo->mclk_index >= 0)
			info->mclk = (IMPSensorMclk)sinfo->mclk_index;
		if (sinfo->reset_gpio >= 0)
			info->rst_gpio = sinfo->reset_gpio;
		if (sinfo->pwdn_gpio >= 0)
			info->pwdn_gpio = sinfo->pwdn_gpio;
		if (sinfo->switch_gpio >= 0)
			info->switch_gpio = sinfo->switch_gpio;
		if (sinfo->switch_gpio_state >= 0)
			info->switch_gpio_state = sinfo->switch_gpio_state;
		if (sinfo->power_gpio >= 0)
			info->power_gpio = sinfo->power_gpio;
	}
#endif

	return ret;
}

static int fast_insmod_sensor_driver(int vinum)
{
	struct tx_isp_sensor_fast_attr *sensor = NULL;
	int ret = 0;

	switch (vinum) {
	case 0:
		sensor = SENSOR_DRIVER_ATTR_INIT(0);
		break;
	case 1:
		sensor = SENSOR_DRIVER_ATTR_INIT(1);
		break;
	case 2:
		sensor = SENSOR_DRIVER_ATTR_INIT(2);
		break;
	case 3:
		sensor = SENSOR_DRIVER_ATTR_INIT(3);
		break;
	}
	printk("LIB[%s.%d]sensor id:%d sensor name:%s\n",__func__,__LINE__,vinum,sensor->name);
	ret = sensor->init_sensor();
	if(ret < 0) {
		printk("init_sensor %d failed\n",vinum);
	}

	return ret;
}

static int set_fast_isp_settings(void)
{
	IMPISPFastTizianoPar param;
	struct tx_isp_sensor_fast_attr *sensor = NULL;
	int iq_index = 0;
	int vinum = 0;
	int ret = 0;

	sensor = SENSOR_DRIVER_ATTR_INIT(0);

	fast_param.isp[0].sensor_wdr_mode = sensor->wdr;
	if (fast_param.isp[0].sensor_wdr_mode) {
		if(fast_param.isp[0].user_wdr_mode == 1) {
			printk("only WDR mode\n");
			param.vinum = 0;
			param.updateCsccr = 1;
			param.wdr_mode = IMPISP_FAST_WDR_MODE;
			iq_index = get_sensor_start_iq_index(0);
			if(fast_param.is_night == IR_STATUS_NIGHT){
				param.dn_mode = IMPISP_FAST_DN_NIGHT;
				param.paddr = virt_to_phys((void *)get_sensor_setting(param.vinum, iq_index, IMPISP_FAST_WDR_NIGHT));
				param.size = get_sensor_setting_len(param.vinum, iq_index, IMPISP_FAST_WDR_NIGHT);
			} else {
				param.dn_mode = IMPISP_FAST_DN_DAY;
				param.paddr = virt_to_phys((void *)get_sensor_setting(param.vinum, iq_index, IMPISP_FAST_WDR_DAY));
				param.size = get_sensor_setting_len(param.vinum, iq_index, IMPISP_FAST_WDR_DAY);
			}
			ret = IMP_ISP_SetFastTizianoParam((IMPVI_NUM)vinum, &param);
			if (ret < 0) {
				printk(KERN_ERR "[%s %d] IMP_ISP_SetTizianoParam failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		} else {
			printk("LINEAR mode based on WDR OPEN\n");
			//          tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_ISP_WDR_OPEN,.....);
			param.vinum = 0;
			param.updateCsccr = 1;
			param.wdr_mode = IMPISP_FAST_LINEAR_MODE;
			iq_index = get_sensor_start_iq_index(0);
			if(fast_param.is_night == IR_STATUS_NIGHT){
				param.dn_mode = IMPISP_FAST_DN_NIGHT;
				param.paddr = virt_to_phys((void *)get_sensor_setting(param.vinum, iq_index, IMPISP_FAST_LINEAR_NIGHT));
				param.size = get_sensor_setting_len(param.vinum, iq_index, IMPISP_FAST_LINEAR_NIGHT);
			} else {
				param.dn_mode = IMPISP_FAST_DN_DAY;
				param.paddr = virt_to_phys((void *)get_sensor_setting(param.vinum, iq_index, IMPISP_FAST_LINEAR_DAY));
				param.size = get_sensor_setting_len(param.vinum, iq_index, IMPISP_FAST_LINEAR_DAY);
			}
			ret = IMP_ISP_SetFastTizianoParam((IMPVI_NUM)vinum, &param);
			if (ret < 0) {
				printk(KERN_ERR "[%s %d] IMP_ISP_SetTizianoParam failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		}
	}else{
		printk("only LINEAR mode\n");
		for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
			param.vinum = vinum;
			param.updateCsccr = 1;
			param.wdr_mode = IMPISP_FAST_LINEAR_MODE;
			iq_index = get_sensor_start_iq_index(param.vinum);
			if(fast_param.is_night == IR_STATUS_NIGHT){
				param.dn_mode = IMPISP_FAST_DN_NIGHT;
				param.paddr = virt_to_phys((void *)get_sensor_setting(param.vinum, iq_index, IMPISP_FAST_LINEAR_NIGHT));
				param.size = get_sensor_setting_len(param.vinum, iq_index, IMPISP_FAST_LINEAR_NIGHT);
			} else {
				param.dn_mode = IMPISP_FAST_DN_DAY;
				param.paddr = virt_to_phys((void *)get_sensor_setting(param.vinum, iq_index, IMPISP_FAST_LINEAR_DAY));
				param.size = get_sensor_setting_len(param.vinum, iq_index, IMPISP_FAST_LINEAR_DAY);
			}
			ret = IMP_ISP_SetFastTizianoParam((IMPVI_NUM)vinum, &param);
			if (ret < 0) {
				printk(KERN_ERR "[%s %d] IMP_ISP_SetTizianoParam failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		}
	}

	return 0;
}

int fast_sample_bin_parse(int vinum, IMPISPFastBinInfo *info)
{
	int i = 0;
	int iq_index = get_sensor_start_iq_index(vinum);

	info->binAttr.binMode = IMPISP_FAST_BIN_MODE_ADDR;
	info->binAttr.binNum = get_sensor_section_num(vinum, iq_index);
	printk("to tiziano iq_index:%d binNum:%d\n", iq_index, info->binAttr.binNum);
	if (info->binAttr.binNum < 0) {
		printk(KERN_ERR "TIZIANO ISP binNum get  Failed!\n");
		return -1;
	}
	for (i = 0; i < info->binAttr.binNum; i++) {
		info->binAttr.vaddr[i] = (uint32_t)get_sensor_setting(vinum, iq_index, i);
		info->binAttr.paddr[i] = virt_to_phys((void *)info->binAttr.vaddr[i]);
		info->binAttr.binSize[i] = get_sensor_setting_len(vinum, iq_index, i);
		get_sensor_setting_md5(vinum, iq_index, i);
	}

	return 0;
}

int save_fast_isp_default_bin(void)
{
	IMPISPFastBinInfo *info = NULL;
	int vinum = 0;
	int ret = 0;

	info = (IMPISPFastBinInfo *)vmalloc(sizeof(IMPISPFastBinInfo) * SENSOR_NUM_MAX);
	if (info == NULL) {
		return -1;
	}

	for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
		ret = fast_sample_bin_parse(vinum, &info[vinum]);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_sample_bin_parse failed ret=%d\n", __func__, __LINE__, ret);
			goto exit;
		}
	}
	ret = IMP_ISP_SetFastDefaultBin(info);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_ISP_SetFastDefaultBin failed ret=%d\n", __func__, __LINE__, ret);
		goto exit;
	}

exit:
	vfree(info);

	return ret;
}

static int fast_sample_set_isp_cache_line(void)
{
	extern int isp_cache_line;
	int ret = 0;

	if (isp_cache_line == 0 && fast_param.sensor_number > 1) {
		IMPSensorInfo info;
		int vinum;
		for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
			ret = get_sensor_info(vinum, &info);
			if (ret < 0) {
				printk(KERN_ERR "[%s %d] get_sensor_info failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
				return ret;
			}
		}

		switch(fast_param.sensor_number){
		case 2:
			isp_cache_line = fast_param.isp[0].sensor.height;
			if (isp_cache_line < fast_param.isp[1].sensor.height) {
				isp_cache_line = fast_param.isp[1].sensor.height;
			}
			break;
		case 3:
		case 4:
			isp_cache_line = fast_param.isp[0].sensor.height +
				fast_param.isp[1].sensor.height;
			break;
		}
		printk("************************************************************\n");
		printk("* Multi-cam isp_cache_line cannot be 0; value set to: %04d *\n", isp_cache_line);
		printk("************************************************************\n");
	}

	return ret;
}

int32_t fast_sample_isp_init(void)
{
	IMPSensorInfo info;
	int vinum = 0;
	int ret = 0;

	IMP_ISP_SetRiscvIsRun(!fast_param.riscv.is_run);

	ret = IMP_ISP_Open();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_ISP_Open failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	if (fast_param.sensor_number > 1) {
		IMPISPCameraInputMode mode;

		memset(&mode, 0x00, sizeof(mode));
		mode.sensor_num = fast_param.sensor_number;
		ret = IMP_ISP_SetCameraInputMode(&mode);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_ISP_SetCameraInputMode failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
	}

	for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
		if (fast_param.isp[vinum].ldc_online.func == IMPISP_I2D_MODE ||
		    fast_param.isp[vinum].ldc_online.func == IMPISP_HLDC_MODE ||
		    fast_param.isp[vinum].ldc_online.func == IMPISP_LDC_MODE){
			fast_param.ldc_enable = 1;
		}
	}

	if (fast_param.ldc_enable == 1) {
		ret = IMP_ISP_LDC_SetMode(IMPISP_ONLINE_MODE);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_ISP_LDC_SetMode failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}
		printk("Using T33 Online LDC mode!\n");

		for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
			IMPISPLDCInitOnlineAttr attr;
			uint8_t *lut;
			int vaddr;

			memset(&attr, 0, sizeof(attr));
			switch (fast_param.isp[vinum].ldc_online.func) {
			case IMPISP_I2D_MODE:
				attr.func = fast_param.isp[vinum].ldc_online.func;
				attr.angle = fast_param.isp[vinum].ldc_online.angle;
				ret = IMP_ISP_LDC_OnlineInit((IMPVI_NUM)vinum, &attr);
				break;
			case IMPISP_HLDC_MODE:
			case IMPISP_LDC_MODE:
				lut = get_sensor_ldc_data(vinum);
				if (lut == NULL || get_sensor_ldc_size(vinum) == 0) {
					printk("[LDC] vinum%d has no ldc table, ldc disabled on this channel\n",
					       vinum);
					break;
				}
				attr.func = fast_param.isp[vinum].ldc_online.func;
				attr.size = fast_param.isp[vinum].ldc_online.size;
				ret = IMP_ISP_LDC_OnlineInit((IMPVI_NUM)vinum, &attr);
				vaddr = (int)lut;
				ret = IMP_ISP_LDC_OnlineSetLut((IMPVI_NUM)vinum, vaddr);
				break;
			default:
				break;
			}
		}
	}

	ret = set_fast_isp_settings();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] set_fast_isp_settings failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
		ret = fast_insmod_sensor_driver(vinum);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] fast_insmod_sensor_driver failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
			return ret;
		}
	}

	ret = fast_sample_set_isp_cache_line();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] fast_sample_set_isp_cache_line failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
		return ret;
	}

	for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
		ret = get_sensor_info(vinum, &info);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] get_sensor_info failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
			return ret;
		}
		ret = IMP_ISP_AddSensor((IMPVI_NUM)vinum, &info);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_ISP_AddSensor failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
			return ret;
		}
	}

	return ret;
}

int32_t fast_sample_isp_streamon(void)
{
	int ret = 0;
	IMPSensorInfo info;
	int vinum;
	int i;

	/* 只有Framesource开流时ISP OSD/FrameDrop/Autozoom的配置才会刷新生效 */
	for (i = 0; i < fast_param.sensor_number * 3; i++) {
		if(!(fast_param.fchannel[i].width > 0 && fast_param.fchannel[i].height > 0 && fast_param.fchannel[i].nrvbs > 0)) {
			continue;
		}
		ret = IMP_FrameSource_StreamOnChn(i);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameSource_StreamOnChn failed ret=%d, channel=%d\n", __func__, __LINE__, ret, i);
			return ret;
		}
	}

	for (vinum = 0; vinum < fast_param.sensor_number; vinum++) {
		ret = get_sensor_info(vinum, &info);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] get_sensor_info failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
			return ret;
		}
		ret = IMP_ISP_EnableSensor((IMPVI_NUM)vinum, &info);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_ISP_EnableSensor failed ret=%d, vinum=%d\n", __func__, __LINE__, ret, vinum);
			return ret;
		}
	}

	ret = save_fast_isp_default_bin();
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] save_fast_isp_default_bin failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	return ret;
}

int32_t fast_sample_framesource_init(void)
{
	int ret = 0;
	int i = 0;

	for (i = 0; i < fast_param.sensor_number * 3; i++) {
		if(!(fast_param.fchannel[i].width > 0 && fast_param.fchannel[i].height > 0 && fast_param.fchannel[i].nrvbs > 0)) {
			continue;
		}
		g_chn[i].fs_chn_attr.picWidth = fast_param.fchannel[i].width;
		g_chn[i].fs_chn_attr.picHeight = fast_param.fchannel[i].height;
		g_chn[i].fs_chn_attr.nrVBs = fast_param.fchannel[i].nrvbs;
		g_chn[i].fs_chn_attr.pixFmt = PIX_FMT_NV12;
		g_chn[i].enable = 1;

		ret = IMP_FrameSource_CreateChn(i, &g_chn[i].fs_chn_attr);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameSource_CreateChn failed ret=%d, channel=%d\n", __func__, __LINE__, ret, i);
			return ret;
		}

		ret = IMP_FrameSource_SetChnAttr(i, &g_chn[i].fs_chn_attr);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameSource_SetChnAttr failed ret=%d, channel=%d\n", __func__, __LINE__, ret, i);
			return ret;
		}
	}

	return ret;
}

int32_t fast_sample_framesource_streamon(void)
{
	int ret = 0;
	int i;

	for (i = 0; i < fast_param.sensor_number * 3; i++) {
		if(!(fast_param.fchannel[i].width > 0 && fast_param.fchannel[i].height > 0 && fast_param.fchannel[i].nrvbs > 0)) {
			continue;
		}
		ret = IMP_FrameSource_EnableChn(i);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameSource_EnableChn failed ret=%d, channel=%d\n", __func__, __LINE__, ret, i);
			return ret;
		}
	}

	return ret;
}

int32_t fast_sample_enc_kernel_streamon(void)
{
	int ret = 0;
#ifdef CONFIG_JZ_VPU_KERN_ENCODE
	IMPEncoderFastStartPar fpar;
	extern int kernel_encode;
	int i = 0;

	if (!kernel_encode)
		return ret;

	memset(&fpar, 0x00, sizeof(IMPEncoderFastStartPar));
	fpar.direct_mode = fast_param.direct_mode;
	for (i = 0; i < fast_param.sensor_number * 3; i++) {
		IMPFSJointResultPar joint_par;
		IMPISPSensorFps fps;

		ret = IMP_ISP_Tuning_GetSensorFPS((IMPVI_NUM)(i/3), &fps);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_ISP_Tuning_GetSensorFPS failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}

		ret = IMP_FrameSource_GetJointResultPar(i, &joint_par);
		if (ret < 0) {
			printk(KERN_ERR "[%s %d] IMP_FrameSource_GetJointResultPar failed ret=%d\n", __func__, __LINE__, ret);
			return ret;
		}

		fpar.channel[i].joint_mode = joint_par.enable;
		if(fast_param.fchannel[i].width > 0 && fast_param.fchannel[i].height > 0 && fast_param.fchannel[i].nrvbs > 0) {
			fpar.channel[i].enable = 1;
		} else {
			fpar.channel[i].enable = 0;
		}
		fpar.channel[i].width = fast_param.fchannel[i].width;
		fpar.channel[i].height = fast_param.fchannel[i].height;
		fpar.channel[i].encType = fast_param.kenc[i].type;
		fpar.channel[i].Iqp = fast_param.kenc[i].Iqp;
		fpar.channel[i].Pqp = fast_param.kenc[i].Pqp;
		fpar.channel[i].fps = fps.num / fps.den;
	}

	ret = IMP_KernelEncoder_Start(&fpar);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_KernelEncoder_Start failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}
#endif

	return ret;
}

/*
 * 快起资源释放：把本次快起申请的东西按依赖倒序还回去。
 *
 * 由 /proc/fast 的 FAST_IOC_RELEASE 触发，用途是快起阶段结束、控制权交给用户态
 * 之前把内核侧占的东西放掉。
 *
 * 顺序是有依赖的，不能调换：
 *   1. 先停帧线程。线程里会调 VPU_Encoder_SendFrame()，编码通道必须在没有人送帧
 *      之后才能销毁。IMP_FrameThread_Exit() 会等线程真正退出才返回。
 *   2. 再清 OSD 图元、放 OSD buffer。帧线程已经退出，帧路径没人走了，
 *      时间戳的点阵缓冲也不会再被 OSD 刷新读到。
 *   3. 然后销毁编码通道、退出 VPU 内核编码模块，并释放 FrameSource 本层的结构
 *      （拼接管理结构、通道记录）。
 *   4. 最后释放 rmem 记账链表 —— 前面几层的 buffer 都是从这里分出去的，
 *      它必须最后走。
 *
 * ISP 侧不做 stream-off / 关 sensor：那是快起交接的对象，用户态接手后继续用，
 * 这里只放内核自己占的资源。
 *
 * 每层的 Exit 都是幂等的，所以本函数可重复调用。
 * 各层的 Exit 都可能睡眠（kthread_stop / vfree），只能在进程上下文调用。
 */
int32_t fast_sample_release(void)
{
	IMP_FrameThread_Exit();

	fast_sample_osd_exit();

	IMP_FrameSource_Exit();

	IMP_Alloc_Exit();

	printk(KERN_INFO "[%s] fast resource released\n", __func__);

	return 0;
}

void _jz_osd_exit(void)
{
	fast_sample_osd_exit();
}

/*
 * firmware 侧的 FrameDone 中断回调，签名由 libPRJ009-firmware.hex 里的弱符号定下，
 * 必须保留这个定义，否则链接不过。
 *
 * 这里刻意留空：帧线程直接阻塞在 LISTEN_BUF 上，由 firmware 在同一个 FrameDone
 * 中断里唤醒，不需要再从这个回调转一手。三个参数因此都用不上。
 */
int tx_isp_kernel_cd_int_handler(int chn, int buf_index, long long time)
{
	return 0;
}
