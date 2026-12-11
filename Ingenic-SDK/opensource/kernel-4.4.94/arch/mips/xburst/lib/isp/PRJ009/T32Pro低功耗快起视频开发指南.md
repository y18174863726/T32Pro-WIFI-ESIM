# T32Pro 低功耗快起视频开发指南

> 适用对象：基于 PRJ009 工程进行产品适配的开发人员。
> 目标：配置低功耗快起视频的 ISP、FrameSource、内核编码、OSD 及其他视频相关功能。
> 说明：本文中的路径和行号以基线版本为参考；如代码版本不同，请以函数名和注释为准。

适用工程：`arch/mips/xburst/lib/isp/PRJ009`

---

## ⚠ 注意：T32Pro 低功耗快起视频功能的适配工作只需改动 tx-isp-fast.c 。如需改动其他文件，请先联系君正技术支持确认方案

## 0 总览

| 层级 | 路径 | 使用建议 |
|---|---|---|
| 入口 | `tx-isp-fast.c` | 产品适配的主要修改文件 |
| 策略/编排 | `sample/` | 仅作为功能代码参考，按需复制代码片段 |
| 内核态 IMP API | `imp/` | 作为接口使用，不建议修改 |
| 驱动与固件 | `firmware/`、`libPRJ009-firmware.hex` | 按产品版本配套使用，不建议修改 |

---

## 1 适配流程

1. 准备目标工程的 `tx-isp-fast.c`。
2. 按第 2.1 节确认全局参数。
3. 按第 2.2 节启用所需的 ISP 调参接口。
4. 按第 3 节选择所需的扩展功能。
5. 完成编译、启动、图像输出和功能回归验证。

**适配前请确认**：
- 多摄场景必须正确配置 `isp_cache_line`，否则可能触发 ISP overflow。
- `direct_mode != 0` 时，主码流不经过 IPU OSD 路径，不能使用 IPU OSD。

---

## 2 必须确认项

### 2.1 全局变量

配置位置：`tx-isp-fast.c:4-45` 的 `fast_sample_config_isp_insmod_param()`。

```c
static int fast_sample_config_isp_insmod_param(void)
{
	extern int isp_cache_line;
	extern int kernel_encode;
	extern unsigned int direct_mode;
	extern unsigned int ivdc_mem_line;
	extern unsigned int ivdc_mem_stride;

	isp_cache_line  = 0;
	kernel_encode   = 1;
	direct_mode     = 0;
	ivdc_mem_line   = 0;
	ivdc_mem_stride = 0;

	return 0;
}
```

#### 2.1.1 `isp_cache_line` —— 多摄 IPC 缓存行数

单摄填 0 即可。**多摄除双摄错位以外其余必须非 0**，否则 ISP 会 overflow。

内部已加保护：如果多摄填0会触发保护自动填值且内核打印会输出一条醒目提示：

```
************************************************************
* Multi-cam isp_cache_line cannot be 0; value set to: 1080  *
************************************************************
```

建议值：

| 摄像头数 | 取值 |
|---|---|
| 2 | `max(sensor0.height, sensor1.height)` |
| 3 / 4 | `sensor0.height + sensor1.height` |

如若看到本条打印说明该参数填写有遗漏。

#### 2.1.2 `kernel_encode` —— 内核编码总开关

1. `0` 表示关闭，`1` 表示开启。
2. 内核配置必须开启 `CONFIG_JZ_VPU_KERN_ENCODE`。

#### 2.1.3 `direct_mode` —— ISP 直通（IVDC）

| 值 | 含义 |
|---|---|
| 0 | 全部非直通 |
| 1 | 主摄直通 |
| 2 | 主摄 + 次摄直通 |
| 3 | 主摄、次摄、第三路直通 |
| 4 | 四路全直通 |

直通通道为每个 Sensor 的通道 0：`direct_mode=2` 对应 `{0, 3}`，`direct_mode=3` 对应 `{0, 3, 6}`，`direct_mode=4` 对应 `{0, 3, 6, 9}`。

**注意：**直通码流不经过 IPU。因此，**`direct_mode != 0` 时主码流不能使用 IPU OSD**。详见第 4 节。

#### 2.1.4 `ivdc_mem_line` / `ivdc_mem_stride` —— 直通的内存占用大小

- `ivdc_mem_line`：直通占用的内存行数。建议单摄设置为高度/2，多摄设置最大高度
- `ivdc_mem_stride`：多摄直通的内存步长。建议设置为最大宽度。**单摄设置无效**

`direct_mode = 0` 时这两个都保持 0。

---

### 2.2 相关宏

位置：`tx-isp-fast.c:47-50`，默认全部注释掉：

```c
/* #define FAST_SET_FPS */
/* #define FAST_SET_ANTIFLICK */
/* #define FAST_SET_FLIP */
/* #define ISP_DISCARD_ENABLE */
```

需要使用哪个功能请打开对应宏。对应的代码块在 `fast_sample_isp_api()` 里（`tx-isp-fast.c:51-130`）。

#### 2.2.1 设置帧率

```c
/* 取消宏注释 */
#define FAST_SET_FPS
```

```c
IMPISPSensorFPS fps;
fps.num = 15;
fps.den = 1;
for (i = 0; i < sensor_num; i++)
	IMP_ISP_Tuning_SetSensorFPS((IMPVI_NUM)i, &fps);
```

`num/den` 是分数形式，`15/1` 就是 15fps。要 12.5fps 写 `num=25, den=2`。**所有 sensor 帧率必须一致**。

#### 2.2.2 抗闪烁

```c
/* 取消宏注释 */
#define FAST_SET_ANTIFLICK
```

```c
IMPISPAntiflickerAttr flicker;
flicker.mode = IMPISP_ANTIFLICKER_AUTO_MODE;
flicker.freq = IMPISP_ANTIFLICKER_FREQ_50HZ;
```

`mode` 可选 `IMPISP_ANTIFLICKER_DISABLE_MODE` / `IMPISP_ANTIFLICKER_NORMAL_MODE` / `IMPISP_ANTIFLICKER_AUTO_MODE`，`freq` 用 `IMPISP_ANTIFLICKER_FREQ_50HZ` 或 `IMPISP_ANTIFLICKER_FREQ_60HZ` 枚举，**不要直接填数字 50**。

#### 2.2.3 镜像翻转

```c
/* 取消宏注释 */
#define FAST_SET_FLIP
```

```c
IMPISPHVFLIPAttr flip;
memset(&flip, 0x00, sizeof(IMPISPHVFLIPAttr));
flip.isp_mode[0] = IMPISP_FLIP_HV_MODE;
for (i = 0; i < sensor_num; i++)
	IMP_ISP_Tuning_SetHVFLIP((IMPVI_NUM)i, &flip);
```

结构体有两个字段：

- `isp_mode[3]` —— ISP 三个通道各自的翻转模式
- `sensor_mode` —— sensor 侧翻转 **快起阶段禁止使用**

`isp_mode[]` 可选值：`IMPISP_FLIP_NORMAL_MODE`（不翻）、`IMPISP_FLIP_H_MODE`（水平）、`IMPISP_FLIP_V_MODE`（垂直）、`IMPISP_FLIP_HV_MODE`（镜像翻转）。示例只设了 `isp_mode[0]`（主码流）。

#### 2.2.4 丢弃开头若干帧

```c
/* 取消宏注释 */
#define ISP_DISCARD_ENABLE
```

```c
IMPISPFrameDropAttr tfd;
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
	IMP_ISP_SetFrameDropOnce((IMPVI_NUM)i, &tfd);
}
```

- `lsize` —— 这次丢弃行为包含的帧数，`14` 表示看前 14 帧
- `fmark` —— 位掩码，bit N 为 0 表示第 N 帧丢掉。`0xfffffffe` 的 bit0 = 0，所以只丢第 1 帧。想丢前 3 帧就把 `fmark` 改成 `0xfffffff8`。

**`IMP_ISP_SetFrameDropOnce()` 是一次性的** —— 效果触发之后自动清空，无需手动关闭。

---

## 3 固定流程 + 拓展(可选)功能

位置：`tx-isp-fast.c:157-281`的 `tx_isp_init_fast()` 函数。这是模块入口。以下步骤存在前后依赖，请保持执行顺序：

```
 1  fast_sample_config_isp_insmod_param()       全局变量配置，对应2.1节
 2  fast_sample_init()                          全局参数 -> fast_param
 3  tx_isp_init()                               ISP 驱动初始化
 4  tx_isp_riscv_hf_apply_tiziano_result()      取 RISC-V 预跑的 3A 结果
    ┌─ [拓展(可选)功能] I2D        tx-isp-fast.c:189-192
    └─ [拓展(可选)功能] LDC        tx-isp-fast.c:194-197
 5  fast_sample_isp_init()                      IMP_ISP_Open / AddSensor / LDC OnlineInit
 6  fast_sample_framesource_init()              建 FrameSource 通道
    └─ [拓展(可选)功能] 拼接      tx-isp-fast.c:211-214
 7  fast_sample_framesource_streamon()
 8  frame_done_thread()                         注册帧回调 + IMP_FrameThread_Start()
 9  fast_sample_isp_api(fast_param.sensor_number)   ← 第 2.2 节的宏在这里生效
10  fast_sample_isp_streamon()                  sensor 出流
11  #ifdef CONFIG_JZ_VPU_KERN_ENCODE
       IMP_KernelEncoder_Start(&fpar)           内核编码器
    └─ [拓展(可选)功能] OSD        tx-isp-fast.c:251-254
12  fast_sample_proc_create()                   /proc/fast、/proc/ir_status
```

### 3.1 拓展(可选)功能

请从对应的 sample 文件中复制注释标出的代码段，放入 `tx-isp-fast.c` 的对应注释处。sample 中的函数为 `static`，不能跨文件直接调用。

#### I2D（`tx-isp-fast.c:189-192` → 参考 `sample/fast_sample_i2d_kernel_enc.c`）

```c
	/* 启动I2D功能 */
	for (i = 0; i < fast_param.sensor_number; i++) {
		fast_param.isp[i].ldc_online.func  = IMPISP_I2D_MODE;
		fast_param.isp[i].ldc_online.angle = IMPISP_LDC_I2D_90;
	}
	/* 结束 */
```

`angle` 可选 `IMPISP_LDC_I2D_0` / `_90` / `_180` / `_270`。需要在函数开头补一个 `int i;`。

#### LDC（`tx-isp-fast.c:194-197` → 参考 `sample/fast_sample_ldc_kernel_enc.c`）

```c
	/* 启动LDC功能 */
	/* 相关变量定义也需要迁移 */
	for (i = 0; i < fast_param.sensor_number; i++) {
		fast_param.isp[i].ldc_online.func = IMPISP_LDC_MODE;
		fast_param.isp[i].ldc_online.size = IMPISP_LUT_BLOCKSIZE_64x64;
	}
	/* 结束 */
```

`size` 是 LUT 块大小，可选 `IMPISP_LUT_BLOCKSIZE_8x8` / `16x16` / `32x32` / `64x64`。

#### 拼接（`tx-isp-fast.c:211-214` → 参考 `sample/fast_sample_joint_kernel_enc.c`）

```c
	/* 启动拼接功能 */
	/* 相关变量定义也需要迁移 */
	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 0;
	user_joint.position[1][0] = 3;
	ret = IMP_FrameSource_CreateJoint(&user_joint);
	if (ret < 0) { ... }

	memset(&user_joint, 0xff, sizeof(IMPFSJointAttr));
	user_joint.position[0][0] = 1;
	user_joint.position[1][0] = 4;
	ret = IMP_FrameSource_CreateJoint(&user_joint);
	if (ret < 0) { ... }
	/* 结束 */
```

要在函数开头补 `IMPFSJointAttr user_joint;`。

- `memset` 填 `0xff` 不是 0 —— `position` 里 `0xff` 表示“该分块没有放置通道”
- `position[row][col]` 是拼接版图，上面这段的意思是：通道 0 和通道 3 上下拼接为一路，通道 1 和通道 4 上下拼接为另一路。

#### OSD（`tx-isp-fast.c:251-254` → 参考 `sample/fast_sample_osd_kernel_enc.c`）

按需复制 `fast_sample_isposd_start()`（该文件 78~173 行）和 `fast_sample_ipuosd_start()`（182~229 行）的函数体内容。详见第 4 节。

---

## 4 两种OSD的使用方法

有两个 OSD 模块：**ISP OSD** 和 **IPU OSD**。

**同一路码流最多使用其一，不叠加。** 生效规则：

| 码流 | 生效 |
|---|---|
| 主码流，启了 ISP OSD | ISP OSD（主码流不支持IPU OSD） |
| 主码流，没启 ISP OSD，`direct_mode == 0` | IPU OSD |
| 主码流，没启 ISP OSD，`direct_mode != 0` | 走 IVDC 直通，无OSD |
| 子码流 | 一律 IPU OSD |

### 4.1 ISP OSD

先 `fast_sample_isposd_init()` 初始化模块，再逐个配置分块OSD信息。

| 类型 | 函数 | 关键字段 |
|---|---|---|
| 时间戳 | `fast_sample_isposd_draw_timestamp` | `left/top` 绝对坐标，`width/height` 要满足 `YYYY-MM-DD HH:MM:SS`，`stride = width * 4` |
| 线条 | `fast_sample_isposd_draw_line` | `startx/starty/endx/endy`、`width` 线宽、`alpha`、颜色是 **YUV** (`y/u/v`) |
| 色块 | `fast_sample_isposd_draw_cover` | `left/top/width/height`、颜色是 **RGB** (`r/g/b`) |
| 图片 | `fast_sample_isposd_draw_pic` | `anchor >= 0` 时贴到对应角并留 `margin`，否则用 `left/top`；`data` 是 BGRA 位图，`stride = width * 4` |

数量上限：`ISP_OSD_PIC_NUM 2`、`ISP_OSD_LINE_NUM 1`、`ISP_OSD_COVER_NUM 1`。

### 4.2 IPU OSD

先 `fast_sample_ipuosd_init()`，初始化模块，再逐个配置分块OSD信息。两个图层：

| 图层 | 函数 | 说明 |
|---|---|---|
| 时间戳 | `fast_sample_ipuosd_draw_timestamp` | `data` 填 NULL —— sample 内部按时间值变化重渲染，帧路径直接换 |
| 图片 | `fast_sample_ipuosd_draw_pic` | `data` 是 `fmt` 指定的原始位图 |

两个都用 `anchor` + `margin` 定位，`fmt` 一般填 `PIX_FMT_BGRA`。`IPU_OSD_PIC_NUM 1`，`IPU_OSD_MARGIN 16`。

`anchor` 可选值（`OSD_ANCHOR` 枚举）：`OSD_ANCHOR_TOP_LEFT` / `TOP_RIGHT` / `BOTTOM_LEFT` / `BOTTOM_RIGHT`。

---

## 5 `/proc` 接口

`fast_sample_proc_create()`（启动最后一步）建节点。

### `/proc/ir_status` —— 日夜状态

只读。值定义（`enum IR_STATUS`）：

| 值 | 含义 |
|---|---|
| `0` | 白天 |
| `1 << 0` | 夜晚 |
| `1 << 4` | 白光灯关（白天） |
| `2 << 4` | 白光灯开（夜晚） |

---

## 6 TTFF 测量

```c
#define DEBUG_TTFF(a, b, c) \
	printk("TTFF %s:%d %s:%d\n", a, b, (c==NULL? " " : c), \
	       *(volatile uint32_t *)0xb0002078 * 1024 / 24000)
```

定义在 `sample/include/fast_sample_common.h:28`。读 TCU3（`0xb0002078`）算出从上电到当前点的毫秒数。想知道某一步花了多久，在前后各插一行：

```c
DEBUG_TTFF(__func__, __LINE__, "before isp init");
ret = fast_sample_isp_init();
DEBUG_TTFF(__func__, __LINE__, "after isp init");
```
