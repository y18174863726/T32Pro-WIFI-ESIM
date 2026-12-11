# T32Pro 低功耗快起视频移植指南

> 适用对象：需要将 PRJ007/PRJ008/PRJ009_legacy 工程移植至 PRJ009 的开发人员。
> 适用范围：T32Pro 低功耗快起视频功能。本文仅说明代码移植方法；Senosr、分辨率、内存及启动参数等平台配置，请以项目实际配置为准。

| | 路径 | 开关位置 |
|---|---|---|
| PRJ009（当前版本，推荐使用） | `arch/mips/xburst/lib/isp/PRJ009` | `tx-isp-fast.c` 中的 注释宏 和 拓展功能 |
| PRJ009_legacy（兼容版本） | `arch/mips/xburst/lib/isp/PRJ009_legacy` | `include/fast_start_common.h:38-45` 中的 8 个编译宏 |

配套文档：
- [T32Pro 低功耗快起视频开发指南](T32Pro低功耗快起视频开发指南.md)

---

## ⚠ 注意：T32Pro 低功耗快起视频功能的适配工作只需改动 tx-isp-fast.c 。如需改动其他文件，请先联系君正技术支持确认方案

## 0 移植步骤

1. 准备 PRJ009 版本的 `tx-isp-fast.c`。
2. **修改全局变量。** 对照旧工程里 `isp_cache_line`、`kernel_encode`、`direct_mode`、`ivdc_mem_line`、`ivdc_mem_stride` 的值。
3. 列出旧工程已启用的宏，并根据本文各节确认对应移植方式。
4. 逐个移植功能代码块；从对应 sample 复制到注释处，并确认变量声明和插入位置。

---

## 1 `JOINT_MODE` —— 多通道拼接

### PRJ009_legacy（兼容版本）

两处代码，**初始化侧**（`tx-isp-fast.c:1961`，在 `g_chn` 填充循环之后）：

```c
#ifdef JOINT_MODE
	IMPFSJointAttr user_joint;

	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 0;
	user_joint.position[1][0] = 3;
	ret = fast_framesource_createjoint(&user_joint);

	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 1;
	user_joint.position[1][0] = 4;
	ret = fast_framesource_createjoint(&user_joint);
#endif
```

**编码侧**（`enc_video()` 里，`VPU_Kern_Init()` 之后）：

```c
#ifdef JOINT_MODE
	int joint_enc_chn[12]  = {0, 3};
	int joint_enc_chn1[12] = {1, 4};

	VPU_Encoder_SetJointAttr(joint_enc_chn, 2);
	VPU_Encoder_SetJointAttr(joint_enc_chn1, 2);
#endif
```

### PRJ009（当前版本）

**代码移植方式：复制功能代码块。**参考 `sample/fast_sample_joint_kernel_enc.c`。

插入位置：`tx-isp-fast.c:211-214` 的拼接注释，也就是 `fast_sample_framesource_init()` 之后、`fast_sample_framesource_streamon()` 之前。

```c
	/* 启动拼接功能 */
	/* 相关变量定义也需要移植 */
	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 0;
	user_joint.position[1][0] = 3;
	ret = IMP_FrameSource_CreateJoint(&user_joint);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameSource_CreateJoint failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}

	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 1;
	user_joint.position[1][0] = 4;
	ret = IMP_FrameSource_CreateJoint(&user_joint);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameSource_CreateJoint failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}
	/* 结束 */
```

函数开头补 `IMPFSJointAttr user_joint;`。

## 2 `FAST_LDC_ONLINE` —— 在线 LDC

## 2.1 LDC —— 畸变矫正

### PRJ009_legacy（兼容版本）

三处改动（`tx-isp-fast.c:1395`，在 `register_sensor()` 里 `TISP_VIDIOC_S_INPUT` 之后、`addr = set_isp_buf(vi_num, addr);` 之前）：

```c
#ifdef FAST_LDC_ONLINE
	isp_ldc_online_init(vi_num);
#endif
```

**设模式 + 设置属性**（`:1810`）：

```c
#ifdef FAST_LDC_ONLINE
	isp_ldc_set_mode(LDC_ONLINE_MODE);
	for (vi_num = 0; vi_num < sensor_number; vi_num++) {
		isp_ldc_set_attr(&i2d_attr[vi_num], vi_num);
	}
#endif
```
```c
if(vi_num == 0)
{
    pi2d_attr->vinum = vi_num;
    pi2d_attr->func = LDC_ISP_I2D_MODE; 
    pi2d_attr->state = IMPISP_OPS_MODE_ENABLE;
    if (pi2d_attr->func == LDC_ISP_HLDC_MODE || pi2d_attr->func == LDC_ISP_LDC_MODE) {
            pi2d_attr->size = LDC_LUT_BLOCKSIZE_8x8;
            pi2d_attr->lut_offset = LDC_LUT_OFFSET_SIZE;
            pi2d_attr->lut_mode = JZ_ISP_ONLINE_LDC_LUT_MODE;
    }else{
            pi2d_attr->angle = LDC_ISP_I2D_90;
    }
}
```

### PRJ009（当前版本）

**代码移植方式：复制功能代码块。**参考 `sample/fast_sample_ldc_kernel_enc.c`。

插入位置：`tx-isp-fast.c:194-197` 的 LDC 注释，也就是 `tx_isp_riscv_hf_apply_tiziano_result()` 之后、`fast_sample_isp_init()` 之前。
**注意：**`ldc_online.size` 必须与 LUT 表生成参数一致。

```c
	/* 启动LDC功能 */
	/* 相关变量定义也需要移植 */
	for (i = 0; i < fast_param.sensor_number; i++) {
		fast_param.isp[i].ldc_online.func = IMPISP_LDC_MODE;
		fast_param.isp[i].ldc_online.size = IMPISP_LUT_BLOCKSIZE_64x64;
	}
	/* 结束 */
```

函数开头补 `int i;`。

### 移植要点

1. **必须在 `fast_sample_isp_init()` 之前配置。**
2. `IMP_ISP_LDC_SetMode()` 只能设一次。同一个 Sensor 上的 LDC 和 I2D 只能二选一（见第 2.2 节）。
3. `size` 字段（`IMPISP_LUT_BLOCKSIZE_8x8` / `16x16` / `32x32` / `64x64`）只对 LDC / HLDC 有意义，要和LUT表生成参数保持一致。I2D 用的是 `angle`。

---

## 2.2 I2D —— 旋转

PRJ009_legacy（兼容版本）的 I2D 配置位于 `FAST_LDC_OFFLINE` 中（使用 `i2dattr.rotate_enable` / `rotate_angle`）。PRJ009（当前版本）将 I2D 独立出来，与在线 LDC 共用 `ldc_online` 字段。

**代码移植方式：复制功能代码块。**参考 `sample/fast_sample_i2d_kernel_enc.c`，插入位置为 `tx-isp-fast.c:189-192` 的 I2D 注释（位于 LDC 注释上方）：

```c
	/* 启动I2D功能 */
	for (i = 0; i < fast_param.sensor_number; i++) {
		fast_param.isp[i].ldc_online.func  = IMPISP_I2D_MODE;
		fast_param.isp[i].ldc_online.angle = IMPISP_LDC_I2D_90;
	}
	/* 结束 */
```

`angle` 可选 `IMPISP_LDC_I2D_0` / `_90` / `_180` / `_270`，与 PRJ009_legacy（兼容版本）的 `rotate_angle`（0/90/180/270）一一对应。

**和 LDC 不能同时开**（`IMP_ISP_LDC_SetMode` 只能设一次）。

---

## 3 `FAST_SET_FLIP` —— 镜像翻转 ⚠️ 行为有变化

### PRJ009_legacy（兼容版本）

`tx-isp-fast.c:1851`：

```c
#ifdef FAST_SET_FLIP
	for (i = 0; i < sensor_number; i++) {
		tisp_hv_flip_t flip;
		memset(&flip, 0, sizeof(tisp_hv_flip_t));
		flip.isp_mode[0] = IMPISP_FLIP_ISP_HV_MODE;
		get_or_set = 0;
		ret = isp_core_tunning_unlocked_ioctl_fast(i, get_or_set,
		                                           IMAGE_TUNING_CID_HV_FLIP,
		                                           (unsigned long)&flip);
		if (ret)
			printk(KERN_ERR "isp_core_tunning_unlocked_ioctl_fast HV_FLIP failed for sensor: %d\n", vi_num);
	}
#endif
```

### PRJ009（当前版本）

**配置方式：启用调参宏。**在 `tx-isp-fast.c:49` 取消注释：

```c
#define FAST_SET_FLIP
```

对应代码块已经在 `fast_sample_isp_api()` 里写好了（`tx-isp-fast.c` 第 51~130 行区间内）：

```c
#ifdef FAST_SET_FLIP
	{
		IMPISPHVFLIPAttr flip;
		memset(&flip, 0x00, sizeof(IMPISPHVFLIPAttr));
		flip.isp_mode[0] = IMPISP_FLIP_HV_MODE;
		for (i = 0; i < sensor_num; i++) {
			ret = IMP_ISP_Tuning_SetHVFLIP((IMPVI_NUM)i, &flip);
			if (ret)
				printk(KERN_ERR "IMP_ISP_Tuning_SetHVFLIP failed ret=%d, vinum=%d\n", ret, i);
		}
	}
#endif
```

### 注意

### ⚠️ `sensor_mode` 现在会被硬性拦截

这是移植时需要重点确认的兼容性变化。PRJ009（当前版本）在 `IMP_ISP_Tuning_SetHVFLIP()` 中增加了检查

低功耗 Sensor 固件不支持在快起阶段修改 Sensor 侧翻转。

需要 Sensor 侧翻转时，请在小核 Sensor 配置中设置，ISP 会同步该状态。

接口详细使用说明请参考：`imp/include/fast_imp_isp.h`

---

## 4 `FAST_SET_FPS` —— 设置帧率

### PRJ009_legacy（兼容版本）

`PRJ009/tx-isp-fast.c:2087`，在 `sensor_stream_on(i)` 循环之后：

```c
#ifdef FAST_SET_FPS
	int32_t tmp = 0;
	int32_t fps = 15;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_ONESHOT_CONTROL, (long)TISP_ONESHOT_ENABLE);

	tmp = (fps << 16) | 1;
	for (i = 0; i < sensor_number; i++) {
		get_or_set = 0;
		isp_core_tunning_unlocked_ioctl_fast(i, get_or_set,
		                                     IMAGE_TUNING_CID_CONTROL_FPS,
		                                     (unsigned long)tmp);
	}

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_ONESHOT_CONTROL, (long)TISP_ONESHOT_DISABLE);
#endif
```

帧率编码成一个 32 位整数：高 16 位分子、低 16 位分母，`(15 << 16) | 1` 就是 15/1。

### PRJ009（当前版本）

**配置方式：启用调参宏。**在 `tx-isp-fast.c:47` 取消注释：

```c
#define FAST_SET_FPS
```

对应代码块：

```c
#ifdef FAST_SET_FPS
	{
		IMPISPSensorFPS fps;
		fps.num = 15;
		fps.den = 1;
		for (i = 0; i < sensor_num; i++) {
			ret = IMP_ISP_Tuning_SetSensorFPS((IMPVI_NUM)i, &fps);
			if (ret)
				printk(KERN_ERR "IMP_ISP_Tuning_SetSensorFPS failed ret=%d, vinum=%d\n", ret, i);
		}
	}
#endif
```

---

## 5 `FAST_SET_ANTIFLICK` —— 抗闪烁

### PRJ009_legacy（兼容版本）

`PRJ009/tx-isp-fast.c:1909`：

```c
#ifdef FAST_SET_ANTIFLICK
	for (i = 0; i < sensor_number; i++) {
		tisp_anfiflicker_attr_t flicker_attr;
		flicker_attr.mode = ISP_ANTIFLICKER_AUTO_MODE;
		flicker_attr.freq = 50;
		get_or_set = 0;
		isp_core_tunning_unlocked_ioctl_fast(i, get_or_set,
		                                     IMAGE_TUNING_CID_AE_ANTIFLICKER_ATTR,
		                                     (unsigned long)&flicker_attr);
	}
#endif
```

### PRJ009（当前版本）

**配置方式：启用调参宏。**在 `tx-isp-fast.c:48` 取消注释：

```c
#define FAST_SET_ANTIFLICK
```

对应代码块：

```c
#ifdef FAST_SET_ANTIFLICK
	{
		IMPISPAntiflickerAttr flicker;
		flicker.mode = IMPISP_ANTIFLICKER_AUTO_MODE;
		flicker.freq = IMPISP_ANTIFLICKER_FREQ_50HZ;
		for (i = 0; i < sensor_num; i++) {
			ret = IMP_ISP_Tuning_SetAntiFlickerAttr((IMPVI_NUM)i, &flicker);
			if (ret)
				printk(KERN_ERR "IMP_ISP_Tuning_SetAntiFlickerAttr failed ret=%d, vinum=%d\n", ret, i);
		}
	}
#endif
```

### 注意

**请使用枚举值配置 `freq`。**PRJ009（当前版本）要求使用枚举类型，不要直接填写数字 `50`。

---

## 6 `ISP_DISCARD_ENABLE` —— 丢弃开头若干帧

### PRJ009_legacy（兼容版本）

**两段代码，必须配对。**

**使能段**（`PRJ009/tx-isp-fast.c:1864`）：

```c
#ifdef ISP_DISCARD_ENABLE
	tisp_frame_drop_attr_t tfd[VI_MAX];
	memset(&tfd, 0, sizeof(tisp_frame_drop_attr_t));

	for (i = 0; i < sensor_number; i++) {
		tfd[i].vinum = i;
		for (j = 0; j < 3; j++) {
			if (frame_channel_width[i*3+j] &&
			    frame_channel_height[i*3+j] &&
			    frame_channel_nrvbs[i*3+j]) {
				tfd[i].fdrop[j].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
				tfd[i].fdrop[j].lsize  = 14;
				tfd[i].fdrop[j].fmark  = 0xfffffffe;
			}
		}
		ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_FRAME_DROP, (unsigned long)&tfd[i]);
		if (ret != 0)
			printk(KERN_ERR "TISP_VIDIOC_SET_FRAME_DROP enable failed\n");
	}
#endif
```

**关闭段**（`:2143`，在 `tx_isp_frame0_done_int_handler(int count)` 里）：

```c
#ifdef ISP_DISCARD_ENABLE
	if (count == 14) {            /* 和上面的 lsize = 14 配对 */
		...
		tfd[i].fdrop[j].enable = IMPISP_TUNING_OPS_MODE_DISABLE;
		tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_FRAME_DROP, (unsigned long)&tfd[i]);
	}
#endif
```

PRJ009_legacy（兼容版本）的丢帧配置会持续生效，因此需要在帧回调中计数到第 14 帧时手动关闭。`count == 14` 与 `lsize = 14` 必须保持一致。

### PRJ009（当前版本）

**配置方式：启用调参宏。**在 `tx-isp-fast.c:50` 取消注释：

```c
#define ISP_DISCARD_ENABLE
```

对应代码块：

```c
#ifdef ISP_DISCARD_ENABLE
	{
		IMPISPFrameDropAttr tfd;
		int j;

		for (i = 0; i < sensor_num; i++) {
			memset(&tfd, 0x00, sizeof(IMPISPFrameDropAttr));
			for (j = 0; j < 3; j++) {
				int chn = i * 3 + j;
				if (fast_param.fchannel[chn].width &&
				    fast_param.fchannel[chn].height &&
				    fast_param.fchannel[chn].nrvbs) {
					tfd.fdrop[j].enable = IMPISP_TUNING_OPS_MODE_ENABLE;
					tfd.fdrop[j].lsize  = 14;
					tfd.fdrop[j].fmark  = 0xfffffffe;
				}
			}
			ret = IMP_ISP_SetFrameDropOnce((IMPVI_NUM)i, &tfd);
			if (ret)
				printk(KERN_ERR "IMP_ISP_SetFrameDropOnce failed ret=%d, vinum=%d\n", ret, i);
		}
	}
#endif
```

### ⚠️ 当前版本无需移植关闭逻辑

`IMP_ISP_SetFrameDropOnce()` 是一次性的，`lsize` 帧数走完自动关闭。

## 7 OSD —— 移植旧版本的 OSD 配置

PRJ009_legacy（兼容版本）的 OSD 不在上述 8 个宏中，而是通过 `kernel_osd` 全局变量及 `ipu_osd_init` / `create_rgn` / `destroy_rgn` / `ipu_deinit` / `ipu_osd_set` / `ipu_osd_set_offset` 实现（声明在 `fast_start_common.h`）。

PRJ009（当前版本）请参考 `sample/fast_sample_osd_kernel_enc.c`，在 `tx-isp-fast.c:251-254` 的 OSD 注释处插入代码（位于 `IMP_KernelEncoder_Start()` 之后、`frame_done_thread()` 之前）。

按需复制 `fast_sample_isposd_start()`（该文件 78~173 行）和 `fast_sample_ipuosd_start()`（182~229 行）函数体中的代码。这两个函数为 `static`，不能跨文件直接调用。

结构上变化比较大，有两个模块：

| 模块 | 初始化函数 |  类型 |
|---|---|---|
| ISP OSD | `fast_sample_isposd_init()` | 时间戳、线条（YUV 颜色）、色块（RGB 颜色）、图片（BGRA） |
| IPU OSD | `fast_sample_ipuosd_init()` | 时间戳（`data` 填 NULL，内部重渲染）、图片 |

归属规则（**同一路码流最多一个模块，不叠加**）：

| 码流 | 归属 |
|---|---|
| 主码流 + 启了 ISP OSD | ISP OSD |
| 主码流 + 没启 ISP OSD + `direct_mode == 0` | IPU OSD |
| 主码流 + 没启 ISP OSD + `direct_mode != 0` | **没有 OSD** |
| 子码流 | 一律 IPU OSD |

细节见《T32Pro 低功耗快起视频开发指南》第 4 节。

---

## 8 移植检查清单

以下问题在移植验证中最常见，建议逐项确认：

**1. 多摄未配置 `isp_cache_line`，导致 ISP overflow。**
- 在 PRJ009_legacy（兼容版本）中，该参数是全局变量；PRJ009（当前版本）将其移至 `tx-isp-fast.c:4-45`，默认值为 0。系统会自动补值并打印提示：

```
* Multi-cam isp_cache_line cannot be 0; value set to: 1080  *
```

**2. `FAST_SET_FLIP` 修改了 `sensor_mode`，导致 ISP 初始化失败。**
- PRJ009（当前版本）会拒绝该操作，返回 `-1` 并终止 `tx_isp_init_fast()`。串口关键字为 `Sensor mirror/flip cannot be set in fast-boot stage`；请将 Sensor 侧翻转移至小核中。

**3. `ISP_DISCARD_ENABLE` 把 `count == 14` 那段无需再设置。**
- `IMP_ISP_SetFrameDropOnce()` 是一次性的，`lsize` 窗口走完自动失效。

**4. LDC / I2D 配置时机过晚，功能不生效。**
- 必须在 `fast_sample_isp_init()` **之前**填 `fast_param.isp[i].ldc_online`。那两个注释（`:189-192` 和 `:194-197`）的位置就是对的，别挪到别处。

**5. LDC 和 I2D 同时开。**
- `IMP_ISP_LDC_SetMode()` 只能设一次，同一 sensor 上二选一。

**6. `FAST_SET_ANTIFLICK` 的 `freq` 还填 50。**
- PRJ009（当前版本）要求使用枚举值，不应假设枚举值为 50。

**7. 直通 + IPU OSD 贴主码流。**
- `direct_mode != 0` 时主码流走 IVDC 不经过IPU，请改为ISP OSD。

**8. 复制了 sample 的函数调用，而不是函数体。**
- `fast_sample_isposd_start()` / `fast_sample_ipuosd_start()` 为 `static`，不能跨文件调用；请复制函数体内容。

---
