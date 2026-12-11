# MERT 降噪回声消除算法 API 参考 0.1.*

Date: 2026-07

## 1 适用范围

本文档适用于 MERT SDK 0.1.* 兼容 API。

0.1.* API 通过 `mert_aec_api.h` 对外提供，主要用于已接入旧版 `mert_aec_*` 接口的项目。0.2.* SDK 当前仍兼容这些接口，但后续版本预计会弃用。新项目请使用 0.2.* 新 API。

## 2 头文件

```c
#include "mert_aec_api.h"
```

0.1.* API 不需要引用 `mert.h`、`mert_config.h` 或 `version.h`。

## 3 调用顺序

0.1.* API 推荐调用顺序如下：

```c
MertAecHandle *handle;

handle = mert_aec_create(sample_rate, suppression_ratio, "./model.mgk", 0);
if (handle == NULL) {
    return -1;
}

/* 可选：设置 EQ、DRC、AGC 参数和开关。 */

mert_aec_process(handle, mic, far, out, frame_size);

mert_aec_free(handle);
```

0.1.* API 将创建、模型加载、模块初始化等内部流程封装在 `mert_aec_create()` 中。多数接口返回 `void`，错误主要通过空 handle、日志或无操作方式体现。

## 4 数据类型

### 4.1 MertAecHandle

```c
typedef void MertAecHandle;
```

`MertAecHandle` 是旧版 AEC handle 类型，由 `mert_aec_create()` 创建，由 `mert_aec_free()` 释放。

### 4.2 eq_param_t

```c
typedef struct eq_param {
    int enable;
    int band_num;
    float freq_low;
    float freq_high;
    float *band_value;
    int mode;
} eq_param_t;
```

| 字段 | 说明 |
| --- | --- |
| `enable` | `1` 表示启用 EQ，`0` 表示 bypass EQ |
| `band_num` | 频段数量 |
| `freq_low` | 起始频率 |
| `freq_high` | 结束频率 |
| `band_value` | 每个频段的增益数组 |
| `mode` | EQ 模式 |

### 4.3 drc_param_t

```c
typedef struct drc_param {
    int enable;
    float thd_low;
    float thd_high;
    float ratio;
} drc_param_t;
```

| 字段 | 说明 |
| --- | --- |
| `enable` | `1` 表示启用 DRC，`0` 表示 bypass DRC |
| `thd_low` | 低阈值 |
| `thd_high` | 高阈值 |
| `ratio` | 压缩比例 |

### 4.4 agc_param_t

```c
typedef struct agc_param {
    int enable;
    int mode;
    int gain_maxdb;
    int limi_enable;
    int target_dbfs;
} agc_param_t;
```

| 字段 | 说明 |
| --- | --- |
| `enable` | `1` 表示启用 AGC，`0` 表示 bypass AGC |
| `mode` | AGC 模式。`0` 表示固定数字增益；`1` 为旧配置兼容值，SDK 内部映射到底层自适应数字增益；`2` 也兼容为自适应数字增益 |
| `gain_maxdb` | `mode=0` 时表示实际固定增益，单位为 dB；`mode=1/2` 时表示自适应数字增益的增益上限 |
| `limi_enable` | limiter 开关。`mode=0` 且开启时，按 `target_dbfs` 截断；关闭时只做 int16 满幅截断 |
| `target_dbfs` | 目标电平；`mode=0` 且 limiter 开启时作为固定增益后的硬限幅门限 |

`mode=0` 的固定数字增益按以下方式处理：

```text
linear_gain = 10^(gain_maxdb / 20)
y[n] = clip(round(x[n] * linear_gain), low, high)
```

其中 `limi_enable=1` 时，`high = 32767 * 10^(-target_dbfs / 20)`，`low = -32768 * 10^(-target_dbfs / 20)`；`limi_enable=0` 时，`high = 32767`，`low = -32768`。该模式不使用自适应增益状态，静音段不会继续抬升增益。

0.1.* API 中，EQ、DRC、AGC 参数结构体内部带有 `enable` 字段。0.2.* 新 API 同样通过各模块参数结构体中的 `enable` 字段控制模块开关。

兼容说明：旧版本中 `mode=1` 曾表示自适应模拟增益，但当前 SDK 没有对外生效的模拟增益闭环。为避免客户侧配置无效模拟增益，0.1.* 兼容 API 会将 `mode=1` 映射到底层自适应数字增益；`mode=2` 仍作为旧配置兼容值接收。新项目请使用 0.2.* 的 `MERT_AGC_MODE_FIXED_DIGITAL` 或 `MERT_AGC_MODE_ADAPTIVE_DIGITAL`。

## 5 API 说明

### 5.1 mert_aec_create

```c
MertAecHandle *mert_aec_create(int sample_rate,
                               float suppression_ratio,
                               char *dir_bin,
                               int memsize);
```

创建兼容 AEC handle。

| 参数 | 说明 |
| --- | --- |
| `sample_rate` | 采样率，当前支持 `8000` 和 `16000` |
| `suppression_ratio` | 兼容旧版本的抑制参数，当前内部映射到新 API 的 AIAEC 和 AIANR 抑制参数 |
| `dir_bin` | 模型文件路径；FASTAI 快启使用 `@resv`（预留区第一个模型）或 `@resv:<容器模型名>` |
| `memsize` | 兼容保留参数，当前实现由 SDK 内部分配内存 |

返回非 `NULL` 表示成功，返回 `NULL` 表示失败。

### 5.2 mert_aec_process

```c
void mert_aec_process(MertAecHandle *handle,
                      short *input_mic,
                      short *input_far,
                      short *output,
                      int size);
```

处理 mic/far 输入并输出处理后的 PCM。

| 参数 | 说明 |
| --- | --- |
| `handle` | `mert_aec_create()` 返回的 handle |
| `input_mic` | 近端 mic 输入 |
| `input_far` | 远端 far 输入，可以为 `NULL` |
| `output` | 输出 buffer |
| `size` | sample 数，不是字节数 |

兼容 API 内部按当前采样率对应的 `frame_size` 分帧处理。若 `size` 不是整帧倍数，尾部不足一帧的数据会按兼容逻辑处理。

### 5.3 mert_aec_free

```c
void mert_aec_free(MertAecHandle *handle);
```

释放兼容 AEC handle。传入 `NULL` 时直接返回。

### 5.4 mert_aec_suspend / mert_aec_resume

```c
void mert_aec_suspend(MertAecHandle *handle);
void mert_aec_resume(MertAecHandle *handle);
```

兼容保留接口。

### 5.5 mert_aec_eq_set

```c
void mert_aec_eq_set(MertAecHandle *handle, eq_param_t eq_param);
```

设置 EQ 参数和开关。`eq_param.enable` 为 `1` 表示启用 EQ，为 `0` 表示 bypass EQ。

### 5.6 mert_aec_drc_set

```c
void mert_aec_drc_set(MertAecHandle *handle, drc_param_t drc_param);
```

设置 DRC 参数和开关。`drc_param.enable` 为 `1` 表示启用 DRC，为 `0` 表示 bypass DRC。

### 5.7 mert_aec_agc_set

```c
void mert_aec_agc_set(MertAecHandle *handle, agc_param_t agc_param);
```

设置 AGC 参数和开关。`agc_param.enable` 为 `1` 表示启用 AGC，为 `0` 表示 bypass AGC。`agc_param.mode` 支持 `0`、`1`、`2`：`0` 按 `gain_maxdb` 做固定数字增益，并按 `limi_enable` 和 `target_dbfs` 截断；`1` 和 `2` 都会按自适应数字增益处理。

## 6 使用示例

```c
#include "mert_aec_api.h"

int run_legacy_one_frame(short *mic, short *far, short *out)
{
    MertAecHandle *handle;
    int sample_rate = 16000;
    int frame_size = 640;

    handle = mert_aec_create(sample_rate, 0.0f, "./model.mgk", 0);
    if (handle == NULL) {
        return -1;
    }

    mert_aec_process(handle, mic, far, out, frame_size);
    mert_aec_free(handle);
    return 0;
}
```

## 7 Sample

0.1.* 兼容 API sample 路径：

```text
samples/old_api_sample/sample_aec.c
```

sample 只引用 `mert_aec_api.h`，不引用内部头文件。

## 8 迁移到 0.2.*

建议新项目和后续维护项目逐步从 0.1.* 兼容 API 迁移到 0.2.* 新 API。

| 0.1.* API | 0.2.* API |
| --- | --- |
| `mert_aec_create()` | `mert_context_create()` + `mert_pipeline_create()` + `mert_pipeline_init()` |
| `mert_aec_process()` | `mert_duplex_pipeline_process()` |
| `mert_aec_eq_set()` | `mert_pipeline_set_module_param(..., MERT_MODULE_EQ, ...)`，通过 `mert_eq_param_t::enable` 控制开关 |
| `mert_aec_drc_set()` | `mert_pipeline_set_module_param(..., MERT_MODULE_DRC, ...)`，通过 `mert_drc_param_t::enable` 控制开关 |
| `mert_aec_agc_set()` | `mert_pipeline_set_module_param(..., MERT_MODULE_AGC, ...)`，通过 `mert_agc_param_t::enable` 控制开关；旧 `mode=1/2` 迁移为 `MERT_AGC_MODE_ADAPTIVE_DIGITAL` |
| `mert_aec_free()` | `mert_pipeline_destroy()` + `mert_context_destroy()` |
