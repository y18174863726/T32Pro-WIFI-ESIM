# RISC-V 固件变更记录

## 版本范围

从 `t32p/riscv_project` 升级到 `riscv_rtos`。

## 功能变更

- 引入 RT-Thread Nano 4.1.1，支持小核任务、定时器、同步和中断管理。
- 增加 RPMsg-Lite 跨核通信框架，支持大核与小核之间的消息通道(开发中/未启用)。
- 增加 Wi-Fi 模组授时接口，可通过 UART 获取 UTC 时间并换算本地小时。
- 增加 RISC-V 与大核共享的快速控制参数区，传递传感器启动信息和时间信息。
- 兼容 u-boot 在 SPL 阶段配置 sensor：新 u-boot 在放行小核前完成 sensor 上电、复位和寄存器写入，并置 `spl_sensor_setting=1`；小核检测到后跳过自身配置，等待 `sensor_setting_done`（超时 1s）。旧 u-boot 不置位时按原有流程由小核配置。
- 增加 `hvflip` 配置和传感器翻转接口。
- 增加软光敏二次测光表，支持按传感器和通道选择对应 AE 表。
- 增加标签主分区/备份分区读取兼容。
- AGAIN/DGAIN 参数统一为线性域，与大核传感器参数保持一致。
- 增加时钟树检查、ISP 时钟配置和日志级别控制。

## 命名规范

- 统一小核全局变量命名：`g_` + 驼峰。核心代码中的全局变量统一加 `g_` 前缀（如 `g_sensorNum`、`g_tagHeadGlobal`、`g_sensorInfo`）。
- 命名规则见 `README.md` 的“命名规则”一节。

### 变量改名对照

| 原名 | 现名 |
|---|---|
| `g_env_p` | `g_envP` |
| `g_cmdline_p` | `g_cmdlineP` |
| `g_ir_mode` | `g_irMode` |
| `g_hvflip_mode` | `g_hvflipMode` |
| `g_mem_size` | `g_memSize` |
| `g_rmem_size` | `g_rmemSize` |
| `g_rmem_start` | `g_rmemStart` |
| `g_start_ae_table` | `g_startAeTable` |
| `g_start_ae_table_data` | `g_startAeTableData` |
| `g_start_pwm_cfg` | `g_startPwmCfg` |
| `g_start_gpio_cfg` | `g_startGpioCfg` |
| `g_sc_head` | `g_scHead` |
| `g_iq_data_addr` | `g_iqDataAddr` |
| `g_sensor_array_init_phase` | `g_sensorArrayInitPhase` |
| `g_start_intt` | `g_startIntt` |
| `g_start_again` | `g_startAgain` |
| `g_start_dgain` | `g_startDgain` |
| `g_softPhStartev` | `g_softPhStartEv` |
| `g_awbCunt` | `g_awbCount` |
| `g_fw_tail` | `g_fwTail` |
| `g_szSensorAttr` | `g_sensorAttr` |
| `LOGREAD_ADDR` | `g_logReadAddr` |

## 构建与传感器支持

- 同一工程支持 `PRJ009` 和 `PRJ008` 两代芯片。

- PRJ008支持不变，PRJ009双摄待验证

- 传感器驱动统一按以下目录组织：

  `src/sensors/<sensor>/<SOC>/`

- 支持按 SOC 选择对应 ISP 库、覆盖层和传感器实现。

- 批量构建脚本支持指定 SOC

## 目录调整

- `src/sensor/` 拆分为 `src/sensors/<sensor>/<SOC>/`。
- 原 `lib/` 按芯片代次拆分为：

  `soc/PRJ009/lib/`
  `soc/PRJ008/lib/`

- 增加 `soc/<SOC>/src/`，用于存放 SOC 专用覆盖代码。
- `sensor_start_aetable/` 更名为 `sensor_aetable_2nd/`，用于存放二次测光表。
- 增加 `rtthread/`，包含 RT-Thread 内核、BSP 和 RISC-V 上下文切换代码。
- 增加 `rpmsg-lite/`、`include/rpmsg/` 和 `src/rpmsg/`，用于跨核通信。
- 增加 `doc/` 下的《T33/T32Pro RISC-V 调试使用指南》。
- 链接脚本由 `utils/link.riscv.t32.ld` 调整为 `utils/link.riscv.ld`。

## 集成注意事项

- 默认构建目标为 `PRJ009`、单摄和 `gc8613a`：

  `make  PRJ009_riscv`

- 选择SOC和SENSOR：

  `详细见Makefile中进行修改`

- 每个参与构建的传感器必须提供对应的二次测光表：

  `sensor_aetable_2nd/libz_<sensor>_2nd.c`

- `EPOCH_TIME_EN` 默认关闭；启用授时前需确认 UART 引脚、主控授时服务和时区配置一致。

- `RISCV_STANDBY_ENABLE` 默认关闭；启用待命模式时必须同步保留大核侧的 RISC-V 内存窗口和 RPMsg 配置 (开发未完成，不使用)。

- 生成的 `.bin` 固件需复制到 tag 工程的 `riscv_fw/` 目录，并重新生成、烧录 `tag.bin`。

- 固件与 u-boot 可独立升级：新 u-boot + 旧固件、旧 u-boot + 新固件均沿用「小核配置 sensor」；只有新 u-boot + 新固件由 SPL 配置 sensor，小核只等待完成标志。

- `lib_tisp*.h`、`lib_isp_<SOC>.a` 必须使用目标 SOC 对应版本，不能混用 `PRJ008` 与 `PRJ009` 文件。

- ISP 库内 `lib_tisp_version` 是版本串（`extern const char lib_tisp_version[]`，内容形如 `lib_isp PRJ009`），可直接打印，也可 `strings` 认出。
