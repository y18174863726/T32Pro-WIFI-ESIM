# T32P ISP Proc 节点说明

本文档说明 `/proc/jz/isp/` 下各调试节点的内容和字段含义。

查看方式：

```sh
ls /proc/jz/isp
cat /proc/jz/isp/<node>
```

## 整体说明

`/proc/jz/isp/` 节点用于现场确认 ISP 数据链路、模块配置、中断计数和 buffer 状态。节点是否存在取决于当前固件、驱动版本和模块注册状态。

| 节点 | 模块 | 内容范围 |
| --- | --- | --- |
| `isp-w00` | VIN | Sensor 基本信息、状态、分辨率、HTS/VTS/FPS、控制总线、I2C/SPI、MCLK、GPIO、MIPI/DVP 数据接口、曝光和增益。 |
| `isp-w01` | MIPI CSI | CSI/MIPI link、host 时钟使能状态、frame start/done 计数、错误计数和错误类型。 |
| `isp-w02` | VIC | VIC 普通中断、DMA/通道中断和错误中断计数。 |
| `isp-m0` | ISP Core | ISP Core/Tiziano 汇总和每路 sensor 的 frame/channel done 计数、统计中断、模块 done、RCFG 和错误中断。 |
| `isp-ldc` | LDC | LDC 基础子设备信息。 |
| `isp-msca` | MSCA | 已开启 stream 的 MSCA 通道、输出尺寸、stride、裁剪缩放、fw 软件 buffer 链表和 OSD/画线/遮挡配置。 |
| `isp-ivdc` | IVDC | IVDC direct 配置、输出尺寸、DDR buffer、寄存器、中断、帧计数和异常计数。 |
| `isp-fs` | Frame Source | FS 各输出通道和原始旁路通道的状态、格式、buffer 数量、buffer 流转计数和异常计数。 |
| `isp-tuning` | Tuning | ISP firmware/base 配置，以及按 sensor 分组的 BASE、AE、AWB、GIB、Effect 图像效果运行时调试信息。 |

常见状态值：

| 值 | 含义 |
| --- | --- |
| `UNDEF` | 未定义、未注册或未初始化。 |
| `SLAKE` | 已注册，等待初始化或激活。 |
| `INIT` | 已完成初始化，未进入工作态。 |
| `IDLE` | 空闲态。 |
| `RESET` | 复位态。 |
| `BUSY` | 工作态，stream on 后进入该状态。 |
| `ON` / `OFF` | 功能开启 / 关闭。 |
| `UNK` | 当前值没有匹配到已知枚举。 |
| `-` | 当前项无效、未配置或不适用。 |

检查原则：

- 帧流状态按上游至下游计数确认：CSI `frm_done` -> VIC `frm_done` -> ISP/MSCA/IVDC done -> FS `qbufs/done/dqbufs` 和 buffer `qbuf/done/dqbufs`。
- 错误定位需结合本节点错误计数和上游节点计数。
- `qbufs/done/dqbufs`、`*_cnt`、`*_done`、`*_err` 类字段表示累计计数，具体以各节点说明为准。

## isp-w00 / VIN

`isp-w00` 显示 VIN 和 sensor 基础信息，用于确认 sensor 注册状态、工作状态、时钟、总线、GPIO、曝光和增益。当前输出按 active sensor 分块显示，块名为 `TISP SENSOR n INFO`。

### SENSOR n STATE

`isp-w00` 按 sensor 分块显示。`n` 为 sensor/VIN 编号；未启用、未注册或无 active sensor 的编号不显示。

| 参数 | 含义 |
| --- | --- |
| `state` | sensor video 状态，来自 `sensor->video.state`。 |
| `name` | sensor 驱动注册名。 |
| `width` | sensor 当前输出宽度。 |
| `height` | sensor 当前输出高度。 |
| `hts` | sensor 一行总周期，来自 sensor attr 的 `total_width`。 |
| `vts` | sensor 一帧总行数，来自 sensor attr 的 `total_height`。 |
| `fps` | 当前帧率，按 sensor packed fps 解析后显示整数。 |

### SENSOR n I2C CLOCK

| 参数 | 含义 |
| --- | --- |
| `cbus` | sensor 控制总线类型，显示为 `i2c`、`spi` 或 `unk`。 |
| `i2c_bus` | I2C adapter 编号；SPI sensor 时该列不作为 I2C 总线解释。 |
| `i2c_addr` | sensor I2C 地址。 |
| `mclk` | 当前 MCLK 实际频率，按 `MHZ/KHZ/HZ` 显示。 |
| `rst_gpio` | reset GPIO，格式如 `PA(20)`；`-` 表示未配置。 |
| `pwdn_gpio` | power-down GPIO，格式同 reset。 |
| `sync_gpio` | sensor frame sync PWM GPIO，未配置 fsync PWM 时显示 `-`。 |

### SENSOR n DATA BUS

| 参数 | 含义 |
| --- | --- |
| `dbus_type` | sensor 数据接口类型，例如 `MIPI`、`DVP`、`BT601`、`BT656`、`BT1120`。 |
| `dtype` | sensor 数据类型，`LINEAR` 表示线性模式，`WDR` 表示宽动态模式。 |
| `mipi_clk` | MIPI lane clock 配置值，来自 sensor attr。 |
| `lanes` | MIPI lane 数，仅 MIPI sensor 有效。 |
| `hvflip` | sensor 当前水平/垂直翻转模式值。 |

### SENSOR n EXPOSURE

| 参数 | 含义 |
| --- | --- |
| `it_line` | 当前长曝光积分时间，单位为 sensor line。 |
| `it_min` | 长曝光最小积分行数。 |
| `it_max` | 长曝光最大积分行数。 |
| `it_dly` | 长曝光配置生效延迟帧数。 |
| `expo_fs` | 曝光配置 frame sync 标志，表示该 sensor 曝光同步更新策略。 |
| `ag_reg` | 当前长曝光模拟增益寄存器域，来自 `attr->expo >> 16`。 |
| `expo_pack` | sensor 驱动打包的曝光值，低 16 bit 为 `it_line`，高 16 bit 为 `ag_reg`。 |

### SENSOR n SHORT EXPOSURE

该块只在 WDR/短曝光字段非零时显示。

| 参数 | 含义 |
| --- | --- |
| `it_s` | 当前短曝光积分时间，单位是 sensor line。 |
| `its_min` | 短曝光最小积分行数。 |
| `its_max` | 短曝光最大积分行数。 |
| `ags_reg` | 当前短曝光模拟增益寄存器域。 |
| `it_dly` | 短曝光配置生效延迟帧数。 |
| `expo_s` | sensor 驱动打包的短曝光值。 |

### SENSOR n GAIN

| 参数 | 含义 |
| --- | --- |
| `again_val` | 当前 sensor 实际模拟增益，来自增益分配函数返回的量化值，以十进制显示。对应的寄存器域单独见 `ag_reg`。 |
| `ag_x_min` | 模拟增益最小值，以 1024 表示 1x 的定点格式。 |
| `ag_x_max` | 模拟增益最大值。 |
| `ag_dly` | 模拟增益配置生效延迟帧数。 |
| `dgain_val` | 当前 sensor 实际数字增益值；I2C 下发使用独立的数字增益寄存器值。 |
| `dg_min` | sensor 数字增益最小值。 |
| `dg_max` | sensor 数字增益最大值。 |
| `dg_dly` | sensor 数字增益配置生效延迟帧数。 |

VIN 检查项：

- `it_line` 和曝光块中的 `ag_reg` 均为 sensor 属性保存的寄存器域；GAIN 块中的 `again_val/dgain_val` 是实际量化后的 sensor 增益值。AE/Tuning 节点中的 `AE.again/AE.dgain` 是算法侧增益值。
- 调试命令读取 sensor 寄存器后，读取结果由 `isp-w00` 节点输出。

## isp-w01 / MIPI CSI

`isp-w01` 显示 CSI/MIPI 接收链路状态，用于确认 MIPI 输入、CSI host 时钟、帧计数和 CSI 错误寄存器。

### TISP CSI INFO

| 参数 | 含义 |
| --- | --- |
| `dphy` | T32P 共享 D-PHY 数量，固定为 1。 |
| `hosts` | 当前使用的物理 CSI host 数量，来自 `msensor_num`。 |
| `sensors` | 当前配置的逻辑 sensor 数量，来自 `multi_mode.sensor_num`。 |
| `phy_rstz` | CSI PHY reset 状态缓存值。 |

### CSI MIPI LINK

| 参数 | 含义 |
| --- | --- |
| `host` | 物理 CSI host 编号。 |
| `state` | 该物理 host 汇总后的状态；映射到该 host 的任一路逻辑 sensor 为 `BUSY` 时显示 `BUSY`。 |
| `sensor_ids` | 映射到该物理 host 的 sensor 编号，使用 `&` 分隔，例如 `0&2`。映射关系来自 sensor attr 的 `mipi.index`。 |

四摄时，通常为 `sensor 0/2 -> host 0`、`sensor 1/3 -> host 1`。

无 active MIPI input 时显示 `no active mipi input`。

### CSIx HOST INFO

| 参数 | 含义 |
| --- | --- |
| `clk_en` | 当前 CSI host 对应的 D-PHY clock 是否使能，`ON` 表示该 host clock path 已打开。 |
| `frm_start` | CSI VC0 frame start 计数。 |
| `frm_done` | CSI VC0 frame done 计数。 |
| `err_cnt` | CSI host 错误累计数；每次 VIC frame-start 采样时，`err1` 非零加 1，`err2` 非零加 1。 |
| `err1` | 最近一次导致 `err_cnt` 增加的 CSI 错误寄存器 1 状态。 |
| `err2` | 最近一次导致 `err_cnt` 增加的 CSI 错误寄存器 2 状态。 |
| `err_type` | CSI 错误方向，`CLK_OFF` 表示该 host 时钟未打开，`TIMING_ERR` 表示保存了错误状态，`-` 表示尚未采样到错误。 |

CSI 检查项：

- `frm_start/frm_done` 同步递增表示 CSI 已收到完整帧。
- `clk_en` 为 `OFF` 时检查 CSI stream on、D-PHY 初始化和 sensor MIPI clock。
- `err1/err2` 非零且 `err_type` 为 `TIMING_ERR` 时检查 sensor lane、MIPI clock、data type、外置 PHY 初始化和 CSI 配置。

## isp-w02 / VIC

`isp-w02` 顶部的 `TISP SENSOR FRAME INFO` 固定按 `sensor0`、`sensor1`、`sensor2`、`sensor3` 四列显示每路独立的累计帧数：

```text
                 sensor0     sensor1     sensor2     sensor3
   frm_start         171         171           0           0
   frm_done          171         170           0           0
```

`frm_start` 按当前帧的 sensor ID 累加，`frm_done` 按上一帧的 sensor ID 累加，表示该路已完成的帧数。三摄、四摄时，sensor0/sensor2 共用 VIC0，sensor1/sensor3 共用 VIC1，软件使用 VIC switch 信息区分各路。未产生对应帧中断的路在计数清零后保持 0；oneshot enable 清调试计数时会同时清零全部四路。

下方的 `VIC n INTP INFO` 按物理 VIC 分块显示中断、DMA/通道和错误计数。`fr_done_hw` 是该物理 VIC 的硬件累计值，多路共用时不能作为单个 sensor 的帧数。

### VIC n INTP INFO

| 参数 | 含义 |
| --- | --- |
| `frm_start` | VIC frame start 中断累计计数。 |
| `frm_done` | VIC frame done 中断累计计数。 |
| `err_cnt` | VIC 错误中断累计计数。 |
| `fr_done_hw` | VIC 硬件 frame done 计数寄存器当前值。 |
| `ch0 start` | VIC channel 0 start 计数。 |
| `ch1 start` | VIC channel 1 start 计数。 |
| `ch0 done` | VIC channel 0 done 计数。 |
| `ch1 done` | VIC channel 1 done 计数。 |
| `dma0 irq` - `dma3 irq` | 各 DMA IRQ 计数。 |

当前 `TX_ISP_VIC_DMA_MAX_NUM` 为 2，`dma2 irq/dma3 irq` 暂未由 FS/VIC 软件路径处理。

### VIC n ERR INTP INFO

| 参数 | 含义 |
| --- | --- |
| `fifoOvf` | FIFO overflow 错误计数。 |
| `errCh0W` - `errCh3W` | channel 宽度错误计数。 |
| `errCh0H` - `errCh3H` | channel 高度错误计数。 |
| `errHvf` | HV flip 相关错误计数。 |
| `errDvpHcom` | DVP hsync/common 相关错误计数。 |
| `dmaFifoOvf` | DMA FIFO overflow 错误计数。 |
| `errCtlLim` | 控制限制错误计数。 |
| `errLineBuf` | line buffer 错误计数。 |
| `mipiFidOvf` | MIPI frame id overflow 错误计数。 |

VIC 检查项：

- CSI `frm_done` 递增但 VIC `frm_start/frm_done` 不递增时检查 VIC route、接口格式和宽高配置。
- VIC `err_cnt` 或错误计数递增时检查错误类型对应的宽高、FIFO、line buffer 和 DMA 配置。

## isp-m0 / ISP Core

`isp-m0` 显示 ISP Core/Tiziano 侧信息，包括 ISP frame/channel done 计数、统计中断、模块 done、RCFG 和错误中断。ISP 模式、day/night、WDR、RAW bit、Bayer 信息在 `isp-tuning` 的 `TUNING BASE INFO` 中显示。

### CORE INTP INFO

| 参数 | 含义 |
| --- | --- |
| `frameNum` | 所有 sensor 汇总的 ISP frame 计数。 |
| `ch0done` | 所有 sensor 汇总的 channel 0 done 计数。 |
| `ch1done` | 所有 sensor 汇总的 channel 1 done 计数。 |
| `ch2done` | 所有 sensor 汇总的 channel 2 done 计数。 |
| `sensor` | sensor 编号。 |
| `frameNum`（sensor 行） | 当前 sensor 的整帧完成计数。 |
| `ch0done` - `ch2done`（sensor 行） | 当前 sensor 的 ISP channel 0-2 frame done 计数。 |

### CORE ISP ERR INTP INFO

| 参数 | 含义 |
| --- | --- |
| `errorNum` | ISP 错误中断累计次数。 |
| `value` | 最近一次 ISP 错误值。 |
| `errCh0Crop` - `errCh2Crop` | ISP 输出通道 crop 错误计数。 |
| `errFraStart` | frame start 异常计数。 |
| `errFmSize` | frame size 异常计数。 |
| `errOverflow` | ISP overflow 异常计数。 |
| `errIpcComp` | IPC compare/complete 异常计数。 |
| `errMdnsComp`、`errMdnsComp[1]`、`errMdnsComp[2]` | MDNS compare/complete 异常计数。 |
| `errAwbSta` | AWB stat 异常计数。 |
| `errAeSta` | AE stat 异常计数。 |
| `errAeHist` | AE histogram 异常计数。 |
| `errAfSta` | AF stat 异常计数。 |
| `errOdvp` | ODVP 异常计数。 |
| `errLsfAuto` | LSF auto 异常计数。 |
| `errDmacLast` | DMAC last 异常计数。 |

当前输出分三组显示：第一组为 `errorNum/value/errCh0Crop/errCh1Crop/errCh2Crop/errFraStart`；第二组为 `errOverflow/errIpcComp/errMdnsComp/errAwbSta/errAeSta/errAeHist/errOdvp`；第三组为 `errAfSta/errLsfAuto/errMdnsComp[1]/errMdnsComp[2]/errDmacLast/errFmSize`。

### CORE STAT INTP INFO

| 参数 | 含义 |
| --- | --- |
| `AWB`、`AE_S`、`AE_H`、`AF`、`GSM`、`LCE`、`TMO`、`DEFOG`、`LSF` | 各统计模块中断计数。 |
| `FBF` | FBF 统计/中断计数。 |
| `WDR` | WDR 统计/中断计数。 |

### CORE MODULE DONE INFO

| 参数 | 含义 |
| --- | --- |
| `ipc_s`、`ipc_d` | IPC start/done 计数。 |
| `tpraw`、`lsc`、`awbg`、`dpc`、`rdns`、`blc`、`dg`、`tmo`、`dmsc` | RAW 域和前级模块 done 计数。 |
| `trgb`、`ccm`、`gamma`、`defog`、`csc`、`tpyuv`、`mdns`、`ydns`、`bcsh`、`clm`、`ysp` | RGB/YUV 域处理模块 done 计数。 |
| `sdns`、`cdns`、`csccr`、`lce`、`awb`、`ae`、`af`、`gsm`、`msca`、`ldc` | 后级、统计、MSCA 和 LDC 相关 done 计数。 |

### CORE RCFG INFO

RCFG 用于确认 shadow 配置是否被硬件取走。

| 参数 | 含义 |
| --- | --- |
| `ipc`、`decmp`、`dpc`、`rdns`、`blc`、`dg`、`lsc`、`awbg`、`wdr`、`tmo`、`dmsc`、`ccm` | 对应模块 RCFG 计数。 |
| `gamma`、`defog`、`csc`、`ysp`、`mdns`、`lce`、`ydns`、`bcsh`、`clm`、`sdns`、`cdns`、`csccr` | 对应模块 RCFG 计数。 |
| `msca`、`ldc_ot`、`ldc`、`ch0`、`ch1`、`chn2`、`awb`、`ae`、`af`、`gsm`、`all`、`wdma`、`rdma`、`lsf` | 输出、统计和 DMA 相关 RCFG 计数。 |

ISP Core 检查项：

- CSI/VIC 有帧但 `frameNum` 或 `chxdone` 不递增时检查 Core stream、Tiziano init 和输入分辨率。
- `RCFG` 不递增时检查 RCFG engine 和 shadow 配置更新流程。
- `ERR INTP` 增长时，根据具体错误列回查对应模块配置。

## isp-ldc / LDC

`isp-ldc` 显示 LDC 基础子设备信息。

| 参数 | 含义 |
| --- | --- |
| `Module Name` | 模块名，正常为 `isp-ldc`。 |
| `Num Inpads` | LDC 输入 pad 数。 |
| `Num Outpads` | LDC 输出 pad 数。 |

## isp-msca / MSCA

`isp-msca` 显示 MSCA 输出通道信息。proc 仅打印已开启 stream 的通道；未初始化时只显示 `TISP MSCA INFO` 和错误提示。

### TISP MSCA SENSOR n CHx INFO

`n` 为 sensor/VIN 编号，`x` 为 MSCA 输出通道编号。该块只在对应通道 stream on 后显示。

### MSCA SENSOR n CHx BASIC

| 参数 | 含义 |
| --- | --- |
| `stream` | 软件通道 stream 状态。 |
| `channeldone` | 该 MSCA 输出通道成功匹配 buffer 的 frame-done 累计次数。 |
| `out_w` | 输出宽度。 |
| `out_h` | 输出高度。 |
| `stride` | 当前软件 buffer 的 stride；没有可用 buffer 时按当前输出格式计算。 |

### MSCA SENSOR n CHx GEOMETRY

| 参数 | 含义 |
| --- | --- |
| `fcrop` | 前级 crop 开关。 |
| `fcrop_x` | 前级 crop 起始 X。 |
| `fcrop_y` | 前级 crop 起始 Y。 |
| `fcrop_w` | 前级 crop 宽度。 |
| `fcrop_h` | 前级 crop 高度。 |
| `scaler` | scaler 开关。 |
| `scale_w` | scaler 输出宽度。 |
| `scale_h` | scaler 输出高度。 |
| `crop` | MSCA 输出 crop 开关。 |
| `crop_x` | 输出 crop 起始 X。 |
| `crop_y` | 输出 crop 起始 Y。 |
| `crop_w` | 输出 crop 宽度。 |
| `crop_h` | 输出 crop 高度。 |

### MSCA SENSOR n CHx BUFFER LIST

该块显示 fw 层维护的软件 buffer 链表快照，不读取 Tiziano/MSCA 硬件地址 FIFO。空链表不显示；有 buffer 时按 `bbuf`、`qbuf` 顺序显示，同一链表最多显示首尾两个 buffer。

| 参数 | 含义 |
| --- | --- |
| `buf_list` | MSCA 软件链表名，`bbuf` 表示飞行队列，`qbuf` 表示等待队列。 |
| `addr_y` | buffer Y/主平面地址。 |
| `addr_uv` | buffer UV/副平面地址。 |
| `stride` | 该 buffer 当前 stride。 |
| `buf_done` | 该 buffer 在 MSCA frame-done 中成功完成的累计次数。 |

MSCA buffer 链表含义：

- `qbuf`：fw_msca 持有的用户 buffer 队列。单摄 FIFO 模式下，buffer 写入硬件地址 FIFO 后仍在 `qbuf_list` 中等待 frame done 匹配；多摄模式下，该队列保存等待 RCFG handoff 的 buffer。
- `bbuf`：多摄模式使用的飞行队列。buffer 从 `qbuf_list` 移到 `bbuf_list` 并写入 RCFG shadow 后，等待对应 frame done 回收。

上层 buffer 总数需结合 `isp-fs` 的 `nrvbs` 和各 buffer 明细确认。MSCA BUFFER LIST 仅显示当前挂在 MSCA 软件链表中的 buffer。

`channeldone` 是该通道所有成功 frame-done 的累计值；`buf_done` 只统计当前仍在 MSCA 软件链表中的 buffer。buffer 暂时位于 FS done/user 阶段时不会出现在 MSCA BUFFER LIST 中，因此两者不能直接按当前列表求和核对。

### MSCA SENSOR n OSD SUMMARY

该块由 Tiziano MSCA debug 输出。只要 sensor 有 active MSCA 通道就显示 summary；overlay、draw、mask 明细只在对应数量非 0 时显示。

| 参数 | 含义 |
| --- | --- |
| `sensor` | sensor/VIN 编号。 |
| `active_ch` | 当前 active 的 MSCA 通道组合。 |
| `overlay` | 已启用 OSD overlay 数量。 |
| `draw` | 已启用画线/画框数量。 |
| `mask` | 已启用遮挡块数量。 |

### MSCA SENSOR n OSD OVERLAY

该块仅在 `overlay` 非 0 时显示。

| 参数 | 含义 |
| --- | --- |
| `osd` | OSD overlay 编号。 |
| `en` | overlay 开关。 |
| `x` | overlay 起始 X。 |
| `y` | overlay 起始 Y。 |
| `w` | overlay 宽度。 |
| `h` | overlay 高度。 |
| `stride` | overlay buffer stride。 |

### MSCA SENSOR n DRAW LINE BOX

该块仅在 `draw` 非 0 时显示。

| 参数 | 含义 |
| --- | --- |
| `idx` | line/box 配置索引。 |
| `type` | 绘制类型。 |
| `x`、`y`、`w`、`h` | 矩形区域位置和尺寸。 |
| `sx`、`sy`、`ex`、`ey` | 线段起点和终点。 |
| `line_w` | 线宽。 |
| `alpha` | 透明度。 |
| `mask` | 是否启用 line mask。 |
| `color` | YUV 打包后的颜色值。 |

### MSCA SENSOR n MASK COVER

该块仅在 `mask` 非 0 时显示。

| 参数 | 含义 |
| --- | --- |
| `ch` | MSCA 输出通道。 |
| `mask` | mask 编号。 |
| `en` | mask 开关。 |
| `x` | mask 起始 X。 |
| `y` | mask 起始 Y。 |
| `w` | mask 宽度。 |
| `h` | mask 高度。 |
| `color` | mask 颜色值。 |

MSCA 检查项：

- `qbuf` 持续堆积且 `channeldone` 不增长时检查 stream on 和下游 frame done。
- 多摄下 `bbuf` 有值但 FS 无 done 时检查 MSCA frame done、RCFG handoff、LAST_ADDR 匹配和 FS DQUEUE 事件。
- OSD、mask、裁剪、缩放异常时检查 BASIC 和 GEOMETRY 中的尺寸及开关。

## isp-ivdc / IVDC

`isp-ivdc` 显示 IVDC 模块信息，包括 direct 模式、输出尺寸、DDR buffer、寄存器、中断、帧计数和异常计数。

### TISP IVDC INFO

| 参数 | 含义 |
| --- | --- |
| `direct` | 当前 direct mode，`OFF`、`DIRECT1` - `DIRECT4`。 |
| `stream_ch` | 当前 IVDC stream on 通道标记。 |
| `width` | IVDC 输出宽度。 |
| `height` | IVDC 输出高度。 |
| `ddr_size` | IVDC DDR buffer 大小。 |
| `mem_line` | IVDC DDR memory line 配置。 |
| `threshold` | IVDC threshold line 配置。 |
| `stride` | IVDC memory stride。 |

### IVDC INTP REG

| 参数 | 含义 |
| --- | --- |
| `int_en` | IVDC 中断 enable 状态。 |
| `int_state` | IVDC 中断状态寄存器当前值。 |
| `hw_int_en` | IVDC 硬件异常中断 enable 状态。 |
| `hw_int_st` | IVDC 硬件异常中断状态寄存器当前值。 |

### IVDC CFG INFO

| 参数 | 含义 |
| --- | --- |
| `isp_size` | IVDC ISP 输入尺寸。 |
| `vpu0_size` | IVDC VPU0 size 寄存器当前值。 |
| `vpu1_size` | IVDC VPU1 size 寄存器当前值。 |
| `stride` | IVDC 硬件 stride 寄存器。 |
| `isp_en` | IVDC ISP input enable 状态。 |
| `ddr_y_line` | DDR Y 最大/配置行数。 |
| `ddr_uv_line` | DDR UV 最大/配置行数。 |
| `vpu0_fifo` | VPU0 FIFO 状态寄存器。 |
| `vpu1_fifo` | VPU1 FIFO 状态寄存器。 |

### IVDC FRAME INFO

| 参数 | 含义 |
| --- | --- |
| `isp_start` | IVDC ISP frame start 计数。 |
| `isp_done` | IVDC ISP frame done 计数。 |
| `vpu0_done` | VPU0 frame done 计数。 |
| `vpu1_done` | VPU1 frame done 计数。 |
| `isp_half` | ISP half done 计数。 |
| `vpu_half` | VPU half done 总计数。 |
| `half_full0` | DDR half full 0 计数。 |
| `half_full1` | DDR half full 1 计数。 |
| `work_to` | work timeout 计数。 |
| `wait_to` | wait timeout 计数。 |
| `isp_rst` | ISP reset 相关计数。 |
| `isp_err` | ISP frame error 计数。 |

### IVDC ERR INTP INFO

| 参数 | 含义 |
| --- | --- |
| `sid_disc` | SID discard 计数。 |
| `cmd_ovf` | VPU command FIFO overflow 计数。 |
| `checksum` | checksum error 计数。 |
| `addr_hit` | output address hit error 计数。 |
| `work_sid` | VPU work SID error 计数。 |
| `chk_point` | VPU check point error 计数。 |
| `work_ovf` | IVDC work overflow 计数。 |
| `ack_to` | VPU ack timeout 计数。 |
| `frm_lost` | ISP frame lost 计数。 |
| `sync_to` | sync hit timeout 计数。 |
| `check_to` | check hit timeout 计数。 |
| `hw_err` | IVDC hardware internal error 计数。 |
| `y_bfifo` | Y buffer FIFO overflow 计数。 |
| `c_bfifo` | C/UV buffer FIFO overflow 计数。 |
| `y_ddr` | Y DDR overflow 计数。 |
| `c_ddr` | C/UV DDR overflow 计数。 |
| `abd_over` | abandon over threshold 计数。 |
| `disc_over` | discard over threshold 计数。 |
| `stitich_sid` | stitch SID error 计数。 |
| `y_ddr_max` | `IVDC_DDR_PDIFF_MAX` 中记录的 Y DDR 最大行水位。 |
| `uv_ddr_max` | `IVDC_DDR_PDIFF_MAX` 中记录的 UV DDR 最大行水位。 |

IVDC 检查项：

- `isp_start` 增长但 `vpu*_done` 不增长时检查 IVDC 配置、VPU size、stride 和 FIFO。
- overflow/timeout 类计数增长时检查 DDR 行数、stride、buffer size 和 direct mode。

## isp-fs / Frame Source

`isp-fs` 显示 Frame Source 通道、buffer 队列和帧计数，是用户态 QBUF/DQBUF 与 MSCA/VIC/IVDC 硬件完成事件之间的连接点。

正常路径仅打印已 streaming 的 `FS CHxx` / `FS ORIG CHx` 通道；未开启的通道不显示。只有 FS 设备未初始化时，节点会打印 `TISP FS INFO` 和 `Frame source device not initialized`。

### 通道命名

| 显示 | 含义 |
| --- | --- |
| `FS CHxx` | 已开启的处理后输出通道，对应 MSCA/IVDC 输出。每个 sensor 最多有 3 个输出通道。 |
| `FS ORIG CHx` | 已开启的 VIC raw/orig 原始旁路通道。每个 sensor 最多有 2 个 orig 通道。 |
| `framechanN` | 普通 FS misc channel 名称。 |
| `framechan-origN` | 原始旁路 FS misc channel 名称。 |

底层全局 index 规则为：普通输出 `vin * 3 + ch`；原始旁路 `SENSOR_NUM * 3 + vin * 2 + orig_ch`。proc 中 `FS ORIG CHx` 显示 orig 区域内的相对编号。

### FS CHxx / FS ORIG CHx INFO

| 参数 | 含义 |
| --- | --- |
| `ch` | proc 显示通道编号。普通通道为 `FS CHxx` 编号，orig 通道为 `FS ORIG CHx` 编号。 |
| `state` | FS channel 状态。 |
| `pixfmt` | 当前输出像素格式，如 `NV12`、`NV21`、`YUV422`、`RAW8`。 |
| `width` | 当前通道输出宽度。 |
| `height` | 当前通道输出高度。 |
| `stream` | FS queue streaming 状态。 |
| `nrvbs` | 当前申请到的 buffer 数量，来自 `vbq->num_buffers`。 |

### FS 队列和流转计数

| 参数 | 含义 |
| --- | --- |
| `qbufs` | buffer 成功进入 FS queued/active 流转的累计次数，包含用户 QBUF 成功入队，也包含 direct/IVDC 通道 DQBUF 后的内部回队。 |
| `done` | buffer 被下游硬件完成并进入 FS done 流程的累计次数，为各 buffer `done` 计数之和。 |
| `dqbufs` | 用户 DQBUF 成功从 `done_list` 取出 buffer 的累计次数。 |
| `lost` | FS 发现 buffer 状态不符合预期导致丢帧/丢 buffer 的累计计数。 |
| `error` | FS done 事件找不到对应 queued buffer 的异常累计计数。 |
| `cancel` | queue cancel/streamoff 次数。 |

### FS Buffer 明细

| 参数 | 含义 |
| --- | --- |
| `vb_state` | FS vb2 队列状态，来自 `fs_vb2_buffer.state`。 |
| `buf_state` | buffer 主流程调试状态，来自 `frame_channel_buffer.debug_state`；原 `state` 字段继续保存用户传入的拼接标志。 |
| `addr_y` | `frame_channel_buffer.addr`，即下游模块当前使用的 Y/主平面地址。 |
| `addr_uv` | `frame_channel_buffer.addr_uv`，即下游模块当前使用的 UV/副平面地址。 |
| `qbuf` | 该 buffer 成功进入 FS queued/active 流转的次数。 |
| `done` | 该 buffer 被硬件完成并进入 done 流程的次数。 |
| `dqbufs` | 该 buffer 成功从 FS done_list 取出并返回用户态的累计次数。 |

| `vb_state` 值 | 对应 enum | 含义 |
| --- | --- | --- |
| `DEQ` | `FS_VB2_BUF_STATE_DEQUEUED` | buffer 已出队或处于用户侧可用状态。 |
| `QUEUED` | `FS_VB2_BUF_STATE_QUEUED` | buffer 已进入 FS queued_list。 |
| `PREP` | `FS_VB2_BUF_STATE_PREPARED` | buffer 已完成 QBUF 前置准备。 |
| `ACTIVE` | `FS_VB2_BUF_STATE_ACTIVE` | buffer 已投递给下游模块。 |
| `DONE` | `FS_VB2_BUF_STATE_DONE` | buffer 已进入 FS done_list，等待用户 DQBUF。 |
| `ERROR` | `FS_VB2_BUF_STATE_ERROR` | FS 队列状态异常。 |

| `buf_state` 值 | 对应 enum | 含义 |
| --- | --- | --- |
| `USER` | `TX_ISP_BUF_STATE_FREE` | buffer 新分配或队列已复位，当前未进入下游处理链路。 |
| `FS_Q` | `TX_ISP_BUF_STATE_FS_QBUF` | FS 已接收 QBUF，正在向下游模块投递。 |
| `IVDC_ACTIVE` | `TX_ISP_BUF_STATE_IVDC_ACTIVE` | direct 通道当前由 FS 队列头交给 IVDC 处理的 buffer；该状态持续到该 buffer 完成。 |
| `MSCA_Q` | `TX_ISP_BUF_STATE_MSCA_QBUF` | buffer 已进入 MSCA `qbuf_list`，等待或已写入单摄 FIFO 后等待 frame done 匹配。 |
| `MSCA_BUSY` | `TX_ISP_BUF_STATE_MSCA_BBUF` | 多摄模式下 buffer 已进入 MSCA `bbuf_list`，等待对应 frame done 回收。 |
| `DONE` | `TX_ISP_BUF_STATE_DONE` | 下游已经处理完成，buffer 将进入或已经进入 FS done 流程，等待用户 DQBUF。 |
| `DEQ` | `TX_ISP_BUF_STATE_DEQUEUED` | FS 已将 buffer 返回用户态，等待下一次 QBUF。 |
| `ERROR` | `TX_ISP_BUF_STATE_ERROR` | buffer 投递、frame done 匹配或回收流程出现异常。 |

direct/IVDC 通道的 FS 完成事件来自 IVDC，而不是 MSCA frame done；QBUF 仍沿 FS -> IVDC -> MSCA 反向传递。队首 buffer 显示 `IVDC_ACTIVE`，其余已回队 buffer 显示 `FS_Q`；完成后进入 `DONE`，用户 DQBUF 后自动回到 `FS_Q`。`IVDC_ACTIVE` 表示 buffer 的当前处理阶段，不表示瞬时中断事件；IVDC 的 frame start、frame done 和错误事件通过 IVDC 节点中的累计计数观察。该路径使用 `0x8xxxxxxx` 形式的硬件路由地址，不表示普通 DDR 用户 buffer 地址；多个逻辑 buffer 可能显示相同的路由地址，应结合 `buf_state`、`qbuf`、`done` 和 `dqbufs` 区分。

FS 检查项：

- `qbufs` 和各 buffer 的 `qbuf` 用于确认 buffer 是否持续进入硬件流转；direct/IVDC 自动回队通道需持续增加。
- `done` 和各 buffer 的 `done` 用于确认下游是否持续完成帧处理。
- `dqbufs` 用于确认用户态是否持续取出完成帧。
- `qbufs` 增长但 `done` 不增长时检查下游 MSCA/VIC/IVDC 完成事件。
- `done` 增长但 `dqbufs` 不增长时检查用户态 DQBUF 流程。

## isp-tuning / Tuning

`isp-tuning` 显示 ISP firmware/base 配置和图像效果相关运行时信息。节点先打印全局 `TUNING ISP INFO`，再按已初始化 sensor 打印 `TUNING SENSOR n`，每个 sensor 内包含 BASE、AE、AWB、GIB 和 Effect 信息。该节点主要使用 `字段 : 值` 格式。

### TUNING ISP INFO

| 参数 | 含义 |
| --- | --- |
| `ISP.version` | 当前 firmware 版本字符串。 |
| `ISP.memopt` | ISP memory option 配置值，按 16 进制显示。 |
| `ISP.cache_line` | ISP cache line 配置。 |
| `ISP.sensor_num` | 当前 multi-sensor 配置中的 sensor 数量。 |

### TUNING SENSOR n

| 参数 | 含义 |
| --- | --- |
| `TUNING SENSOR n` | 第 `n` 路 sensor/tuning 上下文。仅已完成 init 参数配置的 sensor 会显示。 |

### TUNING BASE INFO

| 参数 | 含义 |
| --- | --- |
| `BASE.isp_mode` | 当前 sensor 的 ISP 工作模式，显示 `normal`、`oneshot` 或 `UNK`。 |
| `BASE.dn_mode` | 当前 sensor 的 day/night 工作模式，显示 `day`、`night`、`custom` 或 `UNK`。 |
| `BASE.wdr` | 当前 sensor 的 WDR 状态，显示 `linear` 或 `wdr`。 |
| `BASE.raw_bits` | 当前 sensor 的 RAW bit depth。 |
| `BASE.bayer` | 当前 sensor 的 Bayer 排列。 |
| `BASE.bypass` | TOP bypass 按模块展开显示，模块值为 `OFF` 表示 bypass bit 为 1，`ON` 表示 bypass bit 为 0。 |
| `BASE.flip_ch0` - `BASE.flip_ch2` | 各输出通道当前 mirror/flip 状态；读取失败时显示 `-`。 |

### Ae Info

| 参数 | 含义 |
| --- | --- |
| `AE.mode` | AE 当前模式。 |
| `AE.it` | AE 当前长曝光积分时间。 |
| `AE.again` | AE 当前模拟增益。 |
| `AE.dgain` | AE 当前 sensor 数字增益。 |
| `AE.isp_dg` | AE 当前 ISP 数字增益。 |
| `AE.total_db` | AE 当前总增益 dB 表示值。 |
| `AE.ev_log2` | AE EV log2 值。 |
| `AE.ae_ev` | AE 曝光值。 |
| `AE.stable` | AE 稳定状态。 |
| `AE.target` | AE 目标亮度。 |
| `AE.mean` | AE 当前统计平均亮度。 |
| `AE.luma` | AE scene luma 值。 |
| `AE.bv` | AE 当前 BV 值。 |
| `AE.static_err` | AE statistic frame start/end 不一致的累计次数。 |
| `AE.hist_err` | AE hist statistic frame start/end 不一致的累计次数。 |
| `AE.hlc_en` | HLC 开关。 |
| `AE.hlc_str` | HLC 强度。 |
| `AE.blc_en` | BLC 开关。 |
| `AE.blc_str` | BLC 强度。 |
| `AE.target_comp_en` | AE target compensation 使能。 |
| `AE.target_comp` | AE target compensation 值。 |
| `AE.start_en` | AE start 参数使能。 |
| `AE.start_ev` | AE start EV。 |
| `AE.flicker_mode` | antiflicker 模式。 |
| `AE.flicker_freq` | antiflicker 频率。 |
| `AE.flicker_flag` | 当前 flicker 检测标志。 |
| `Antiflicker` | antiflicker 模式和频率的可读摘要。 |
| `Antiflicker nodes` | antiflicker step 节点列表。 |
| `AE.ev_list` | EV list；未启用时显示 `Disable`。 |
| `AE.at_list` | AT list；未启用时显示 `Disable`。 |
| `AE.expo_us` | AE exposure list 中的曝光时间列表。 |
| `AE.expo_again` | AE exposure list 中的模拟增益列表。 |
| `AE.expo_dgain` | AE exposure list 中的数字增益列表。 |

### AWB Info

| 参数 | 含义 |
| --- | --- |
| `AWB.awb_mode` | AWB 模式，常见为 auto、manual、custom。 |
| `AWB.freeze` | 当前调试输出固定为 `OFF`，不代表实际 AWB 冻结状态；现有 T32P AWB 运行时没有接入该状态读取。 |
| `AWB.global_rg` | AWB 全局统计 R gain。 |
| `AWB.global_bg` | AWB 全局统计 B gain。 |
| `AWB.weight_rg` | AWB 加权统计 R gain。 |
| `AWB.weight_bg` | AWB 加权统计 B gain。 |
| `AWB.rgain` | 当前 AWB R gain。 |
| `AWB.bgain` | 当前 AWB B gain。 |
| `AWB.start_rg` | AWB 起始 R gain。 |
| `AWB.start_bg` | AWB 起始 B gain。 |
| `AWB.ct` | AWB 当前色温。 |
| `AWB.stat_err` | AWB statistic frame start/end 不一致的累计次数。 |

### GIB Info

| 参数 | 含义 |
| --- | --- |
| `GIB.r` | BLC/GIB R black level。 |
| `GIB.gr` | BLC/GIB Gr black level。 |
| `GIB.gb` | BLC/GIB Gb black level。 |
| `GIB.b` | BLC/GIB B black level。 |
| `GIB.ir` | IR black level 当前未接入 T32P BLC，调试输出固定为 `0`，不代表实测 IR 黑电平。 |

### Effect Info

| 参数 | 含义 |
| --- | --- |
| `EFFECT.sinter_r` | SINTER 模块效果比例。 |
| `EFFECT.temper_r` | TEMPER 模块效果比例。 |
| `EFFECT.drc_r` | DRC 模块效果比例。 |
| `EFFECT.dpc_r` | DPC 模块效果比例。 |
| `EFFECT.defog_r` | DEFOG 模块效果比例。 |
| `EFFECT.defog_en` | DEFOG 模块使能。 |

Tuning 检查项：

- grep 单项时使用字段全名，例如 `grep 'AE.it' /proc/jz/isp/isp-tuning`。
- AE/AWB 数值来自 Tiziano runtime；sensor 原始曝光增益见 `isp-w00`。
