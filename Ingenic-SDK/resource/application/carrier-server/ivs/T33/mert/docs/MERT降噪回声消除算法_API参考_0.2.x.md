# MERT 降噪回声消除算法 API 参考 0.2.*

Date: 2026-07

## 1 适用范围

本文档适用于 MERT SDK 0.2.* 新 API。

0.2.* 新 API 使用 pipeline 方式组织算法模块，支持基础配置保存、pipeline 配置、初始化、在线调参、在线模块开关和逐帧处理。

0.2.* SDK 当前兼容 0.1.* API，但 0.1.* API 属于兼容接口，后续版本预计会弃用。新项目请使用本文档说明的新 API。

## 2 头文件

0.2.* 新 API 使用以下对外头文件：

```c
#include "mert.h"
#include "mert_config.h"
#include "version.h"
```

`version.h` 由构建流程生成，并同步到 `build/include`。新 API 使用前建议先进行版本检查，确认编译期头文件版本和运行期库版本一致。

```c
#include "mert.h"
#include "version.h"

#include <stdio.h>
#include <string.h>

static int version_check(void)
{
    const char *runtime_version = mert_get_version();

    if (runtime_version == NULL ||
        strcmp(runtime_version, MERT_SDK_VERSION) != 0) {
        fprintf(stderr, "MERT version mismatch: header=%s runtime=%s\n",
                MERT_SDK_VERSION,
                runtime_version != NULL ? runtime_version : "(null)");
        return -1;
    }

    return 0;
}
```

新项目不建议引用 `mert_aec_api.h`。该头文件只用于 0.1.* 兼容 API。

## 3 Pipeline 和模块

0.2.* 新 API 当前支持三类 pipeline。

| Pipeline 类型 | 场景 | 默认模块顺序 |
| --- | --- | --- |
| `MERT_PIPELINE_TYPE_DUPLEX` | 双工通话，近端 mic 和远端 far 同时输入 | AIAEC -> AIANR -> EQ -> DRC -> AGC |
| `MERT_PIPELINE_TYPE_RECORD` | 录音链路 | AIANR -> EQ -> DRC -> AGC |
| `MERT_PIPELINE_TYPE_PLAYBACK` | 播放链路 | AIANR -> EQ -> DRC -> AGC |

当前模块说明如下：

| 模块 ID | 功能 |
| --- | --- |
| `MERT_MODULE_AIAEC` | AI 回声消除，对近端 mic 中的远端回声进行抑制 |
| `MERT_MODULE_AIANR` | AI 降噪，对噪声进行抑制 |
| `MERT_MODULE_EQ` | 均衡器，对指定频段进行增益调节 |
| `MERT_MODULE_DRC` | 动态压缩器，对声音动态范围进行压缩控制 |
| `MERT_MODULE_AGC` | 自动增益控制，提高输出音量和响度稳定性 |

当前 0.2.* 实现中，`MERT_MODULE_AIANR` 是对外开放的逻辑降噪模块，底层不单独加载 AIANR 模型资源，而是复用 AIAEC 底层模型路径。对外的模块配置和参数仍按 `AIAEC`、`AIANR` 分离，模块开关由各自参数结构体中的 `enable` 字段控制。

### 3.1 Pipeline 配置规则

0.2.* 第一版支持模块裁剪，但模块相对顺序固定。

`MERT_PIPELINE_TYPE_DUPLEX` 配置规则：

- 必须开启 `MERT_MODULE_AIAEC` 和 `MERT_MODULE_AIANR`。
- `MERT_MODULE_AIAEC` 必须是第一个模块，`MERT_MODULE_AIANR` 必须是第二个模块。
- `MERT_MODULE_AIAEC` 和 `MERT_MODULE_AIANR` 之间不可插入其他模块。
- `MERT_MODULE_AIAEC` 之前不可插入 `AGC`、`EQ`、`DRC` 等模块。
- `EQ`、`DRC`、`AGC` 可按需裁剪，但相对顺序必须保持 `EQ -> DRC -> AGC`。

`MERT_PIPELINE_TYPE_RECORD` 和 `MERT_PIPELINE_TYPE_PLAYBACK` 配置规则：

- 不能启用 `MERT_MODULE_AIAEC`。
- 第一个模块必须是 `MERT_MODULE_AIANR`。
- `EQ`、`DRC`、`AGC` 可按需裁剪，但相对顺序必须保持 `EQ -> DRC -> AGC`。

`mert_pipeline_set_config()` 内部会默认执行 pipeline 配置校验，外部不需要单独调用 validate 接口。

### 3.2 采样率、帧长和通道

| 采样率 | 每帧 samples | 通道 |
| --- | --- | --- |
| 8000 Hz | 320 | mono |
| 16000 Hz | 640 | mono |

`mert_config_t::num_channels` 当前必须配置为 `1`。0.2.* 第一版不在 SDK API 中提供输入输出通道适配，多通道复制、抽取或重排建议由业务侧在调用 SDK 前后完成。

## 4 调用顺序

推荐调用顺序如下：

```c
mert_config_t config;
mert_context_t *context;
mert_pipeline_t *pipeline;
int status;

if (version_check() != 0) {
    return -1;
}

context = mert_context_create(&config);
if (context == NULL) {
    return -1;
}

pipeline = mert_pipeline_create(context, MERT_PIPELINE_TYPE_DUPLEX);
if (pipeline == NULL) {
    mert_context_destroy(context);
    return -1;
}

/* 可选：mert_pipeline_set_config 必须在 init 前调用。 */

status = mert_pipeline_init(pipeline);
if (status != MERT_OK) {
    mert_pipeline_destroy(pipeline);
    mert_context_destroy(context);
    return -1;
}

/* init 后可在线设置模块参数和 enable 开关。 */

/* 调用 process 逐帧处理。 */

mert_pipeline_destroy(pipeline);
mert_context_destroy(context);
```

各阶段语义如下：

| 阶段 | 接口 | 语义 |
| --- | --- | --- |
| 配置保存 | `mert_context_create()` | 校验并保存 `mert_config_t`，不加载模型，不实例化模块 |
| pipeline 创建 | `mert_pipeline_create()` | 确定 pipeline 类型和默认模块配置，不加载模型，不实例化模块 |
| pipeline 配置 | `mert_pipeline_set_config()` | 可选接口，用于调整模块列表，必须在 `mert_pipeline_init()` 前调用 |
| pipeline 初始化 | `mert_pipeline_init()` | 加载共享 AEC 模型，对已启用模块分配运行期内存，并完成模块实例化 |
| 在线调参和开关 | `mert_pipeline_set_module_param()` | 必须在 `mert_pipeline_init()` 后调用，支持运行中调参和开关模块 |
| 处理 | `mert_*_pipeline_process()` | 每次处理一帧音频，帧长度由 `mert_config_t::frame_size` 决定 |
| 释放 | `mert_pipeline_destroy()`、`mert_context_destroy()` | 释放 pipeline 和 context 资源 |

如果调用顺序不合理，SDK 会打印错误日志并返回错误码。`mert_pipeline_set_module_param()` 和 process 接口在 init 前调用会返回 `MERT_ERR_BAD_STATE`。

## 5 数据类型

### 5.1 mert_status_t

```c
typedef enum MERT_API {
    MERT_OK = 0,
    MERT_ERR_INVALID_ARG = -1,
    MERT_ERR_NO_MEMORY = -2,
    MERT_ERR_BAD_STATE = -3,
    MERT_ERR_UNSUPPORTED = -4,
    MERT_ERR_PIPELINE_INVALID = -5,
    MERT_ERR_MODULE_INIT_FAIL = -6,
    MERT_ERR_MODULE_RUN_FAIL = -7
} mert_status_t;
```

| 返回值 | 含义 |
| --- | --- |
| `MERT_OK` | 成功 |
| `MERT_ERR_INVALID_ARG` | 参数为空、参数值非法或参数大小不足 |
| `MERT_ERR_NO_MEMORY` | 内存分配失败 |
| `MERT_ERR_BAD_STATE` | 调用状态不正确，例如 init 前调参或重复 init |
| `MERT_ERR_UNSUPPORTED` | 当前配置或模块不支持 |
| `MERT_ERR_PIPELINE_INVALID` | pipeline 模块配置不合法 |
| `MERT_ERR_MODULE_INIT_FAIL` | 模块初始化失败 |
| `MERT_ERR_MODULE_RUN_FAIL` | 模块运行失败 |

### 5.2 mert_config_t

```c
typedef struct MERT_API {
    int sample_rate_hz;
    int frame_size;
    int num_channels;
    const char *model_path;
} mert_config_t;
```

| 字段 | 说明 |
| --- | --- |
| `sample_rate_hz` | 采样率，当前支持 `8000` 和 `16000` |
| `frame_size` | 每帧 sample 数，8000 Hz 对应 320，16000 Hz 对应 640 |
| `num_channels` | 通道数，当前必须为 `1` |
| `model_path` | 模型文件路径，例如 `./model.mgk`；FASTAI 快启使用 `@resv` 或 `@resv:<模型名>` 从预留内存加载 |

模型加载方式只由 `model_path` 的内容决定：

| `model_path` | 加载方式 |
| --- | --- |
| 存在且可读的普通文件路径 | 普通模型文件路径（默认方式） |
| `@resv` | FASTAI 预留内存路径，选择模型表中的第一个模型 |
| `@resv:<模型名>` | FASTAI 预留内存路径，按名称选择模型 |
| `NULL` | 不加载模型，AEC/AIANR 走 bypass，可只运行 AGC |
| 其他情况（包括普通文件不存在或不可读） | 初始化失败，不回退到 FASTAI |

FASTAI 预留区只有一个模型时，优先使用 `@resv`，客户不需要知道容器内的模型名。使用 `@resv:<模型名>` 时，名称来自 FASTAI `__MODEL_` 容器模型表的 `name` 字段，不是 SDK 固定字符串，也不是 `model_zoo` 中的文件名；名称区分大小写，最长 32 字节，以 `.mgk` 结尾时可以省略 `.mgk`。名称不匹配时初始化失败，并打印预留区中实际可用的模型列表，不会静默改选其他模型。

sample 可直接通过参数选择加载方式，无需修改源码：

```sh
# 普通文件
./shared_sample_aec_uclibc mic.pcm far.pcm --model-path ./model_16k.mgk

# FASTAI 预留内存：选择第一个模型
./shared_sample_aec_uclibc mic.pcm far.pcm --model-path @resv

# FASTAI 预留内存：按容器中的模型名选择（仅容器含多个模型时需要）
./shared_sample_aec_uclibc mic.pcm far.pcm --model-path "@resv:<容器模型名>"

```

如需关闭 AEC，客户在 API 配置中把 `model_path` 设为 `NULL` 即可；sample 不提供额外的 bypass 命令行开关。

### 5.3 mert_pipeline_config_t

```c
#define MERT_PIPELINE_MAX_MODULES 5

typedef struct MERT_API {
    mert_pipeline_type_t type;
    uint32_t num_modules;
    mert_module_id_t modules[MERT_PIPELINE_MAX_MODULES];
} mert_pipeline_config_t;
```

外部可通过 `mert_get_default_pipeline()` 获取默认配置，再按规则裁剪模块后传给 `mert_pipeline_set_config()`。

### 5.4 mert_frame_t

```c
typedef struct MERT_API {
    int16_t *data;
    uint32_t reserved[4];
} mert_frame_t;
```

`mert_frame_t` 表示一帧 PCM 数据。`data` 指向 `int16_t` PCM buffer，buffer 内 sample 数由 `mert_config_t::frame_size` 决定。结构体中不重复保存 `samples` 和 `sample_rate`。

### 5.5 模块参数

模块参数结构体中的 `enable` 字段用于控制模块开关：`1` 表示启用模块，`0` 表示 bypass 模块。`mert_pipeline_set_module_param()` 会同时更新模块参数和开关状态。

默认状态：

- `AIAEC` 和 `AIANR` 根据 pipeline 默认模块配置启用。
- `EQ`、`DRC`、`AGC` 默认 `enable = 0`。

```c
typedef struct MERT_API {
    int enable;
    float residual_echo_suppression;
} mert_aiaec_param_t;

typedef struct MERT_API {
    int enable;
    float noise_suppression;
} mert_aianr_param_t;

typedef struct MERT_API {
    int enable;
    mert_eq_type_t type;
    int freq_low_hz;
    int freq_high_hz;
    int gain_count;
    float gain_db[MERT_EQ_MAX_BANDS];
} mert_eq_param_t;

typedef struct MERT_API {
    int enable;
    float threshold_low;
    float threshold_high;
    float ratio;
} mert_drc_param_t;

typedef enum MERT_API {
    MERT_AGC_MODE_FIXED_DIGITAL = 0,
    MERT_AGC_MODE_ADAPTIVE_DIGITAL = 1
} mert_agc_mode_t;

typedef struct MERT_API {
    int enable;
    mert_agc_mode_t mode;
    int max_gain_db;
    int limiter_enabled;
    int target_level_dbfs;
} mert_agc_param_t;
```

`noise_suppression` 属于 `AIANR` 参数。`AIAEC` 参数只保留回声相关抑制参数。

`mert_agc_param_t::mode` 当前仅支持以下两个值：

| 枚举 | 值 | 说明 |
| --- | --- | --- |
| `MERT_AGC_MODE_FIXED_DIGITAL` | `0` | 固定数字增益，按 `max_gain_db` 对每个样点施加同一线性增益 |
| `MERT_AGC_MODE_ADAPTIVE_DIGITAL` | `1` | 自适应数字增益 |

0.2.* 新 API 不开放自适应模拟增益。传入 `0`、`1` 之外的 AGC mode 会返回 `MERT_ERR_UNSUPPORTED`。

`MERT_AGC_MODE_FIXED_DIGITAL` 不运行 WebRTC legacy 自适应或压缩 AGC，而是执行固定倍数缩放：

```text
linear_gain = 10^(max_gain_db / 20)
y[n] = clip(round(x[n] * linear_gain), low, high)
```

- `limiter_enabled = 1`：`high = 32767 * 10^(-target_level_dbfs / 20)`，`low = -32768 * 10^(-target_level_dbfs / 20)`，超过上限的样点直接截断到该范围。
- `limiter_enabled = 0`：只在 int16 满幅处截断，`high = 32767`，`low = -32768`。
- `max_gain_db` 在固定模式下表示实际固定增益，不是自适应模式中的增益上限；`target_level_dbfs` 只影响限幅门限，不改变固定增益值。
- 该模式不使用上下行电平、VAD 或历史增益，因此静音段不会继续抬升增益。

## 6 API 说明

### 6.1 Context API

```c
mert_context_t *mert_context_create(const mert_config_t *config);
int mert_context_get_config(const mert_context_t *context,
                            mert_config_t *config);
void mert_context_destroy(mert_context_t *context);
```

`mert_context_create()` 只校验并保存基础配置，不加载模型，不实例化模块。返回非 `NULL` 表示成功，返回 `NULL` 表示失败。

### 6.2 Pipeline 创建和配置

```c
mert_pipeline_t *mert_pipeline_create(mert_context_t *context,
                                      mert_pipeline_type_t pipeline_type);
int mert_pipeline_set_config(mert_pipeline_t *pipeline,
                             const mert_pipeline_config_t *config);
int mert_pipeline_get_config(const mert_pipeline_t *pipeline,
                             mert_pipeline_config_t *config);
int mert_get_default_pipeline(mert_pipeline_type_t pipeline_type,
                              mert_pipeline_config_t *config);
```

`mert_pipeline_create()` 确定 pipeline 类型并生成默认模块配置，不加载模型资源，不实例化模块。

`mert_pipeline_set_config()` 用于设置自定义模块列表，必须在 `mert_pipeline_init()` 前调用。该接口内部会执行 pipeline 配置校验。

### 6.3 Pipeline 初始化和释放

```c
int mert_pipeline_init(mert_pipeline_t *pipeline);
int mert_pipeline_deinit(mert_pipeline_t *pipeline);
void mert_pipeline_destroy(mert_pipeline_t *pipeline);
```

`mert_pipeline_init()` 加载当前 pipeline 需要的共享 AEC 模型资源，并对当前配置中启用的模块分配运行期内存、完成模块实例化。

`mert_pipeline_deinit()` 释放 `mert_pipeline_init()` 阶段申请的模型和模块运行期资源。调用后如需继续处理，需要重新调用 `mert_pipeline_init()`。

`mert_pipeline_destroy()` 销毁 pipeline，传入 `NULL` 时直接返回。

### 6.4 在线参数和开关

```c
int mert_pipeline_set_module_param(mert_pipeline_t *pipeline,
                                   mert_module_id_t module,
                                   const void *param,
                                   size_t param_size);
int mert_pipeline_get_module_param(const mert_pipeline_t *pipeline,
                                   mert_module_id_t module,
                                   void *param,
                                   size_t param_size);
```

这些接口用于在线调参和在线开关模块。`mert_pipeline_set_module_param()` 必须在 `mert_pipeline_init()` 后调用。设置 `MERT_MODULE_AGC` 参数时，`mert_agc_param_t::mode` 只接受 `MERT_AGC_MODE_FIXED_DIGITAL` 和 `MERT_AGC_MODE_ADAPTIVE_DIGITAL`。

示例：

```c
mert_eq_param_t eq_param;
int i;

status = mert_pipeline_get_module_param(pipeline, MERT_MODULE_EQ,
                                        &eq_param, sizeof(eq_param));
if (status == MERT_OK) {
    eq_param.enable = 1;
    eq_param.type = MERT_EQ_TYPE_LINEAR;
    eq_param.freq_low_hz = 5000;
    eq_param.freq_high_hz = 8000;
    eq_param.gain_count = MERT_EQ_MAX_BANDS;
    for (i = 0; i < MERT_EQ_MAX_BANDS; ++i) {
        eq_param.gain_db[i] = 0.0f;
    }
    status = mert_pipeline_set_module_param(pipeline, MERT_MODULE_EQ,
                                            &eq_param, sizeof(eq_param));
}
```

### 6.5 处理接口

```c
int mert_duplex_pipeline_process(mert_pipeline_t *pipeline,
                                 const mert_frame_t *capture,
                                 const mert_frame_t *render,
                                 mert_frame_t *output);
int mert_record_pipeline_process(mert_pipeline_t *pipeline,
                                 const mert_frame_t *input,
                                 mert_frame_t *output);
int mert_playback_pipeline_process(mert_pipeline_t *pipeline,
                                   const mert_frame_t *input,
                                   mert_frame_t *output);
```

每次处理一帧 PCM。帧长由 `mert_config_t::frame_size` 决定。

### 6.6 版本接口

```c
const char *mert_get_version(void);
```

获取运行期 SDK 版本字符串。该接口声明在 `version.h` 中。

## 7 使用示例

```c
#include "mert.h"
#include "version.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

int run_one_frame(int16_t *mic, int16_t *far, int16_t *out)
{
    mert_config_t config;
    mert_context_t *context = NULL;
    mert_pipeline_t *pipeline = NULL;
    mert_frame_t capture;
    mert_frame_t render;
    mert_frame_t output;
    int status;

    if (strcmp(mert_get_version(), MERT_SDK_VERSION) != 0) {
        return -1;
    }

    memset(&config, 0, sizeof(config));
    config.sample_rate_hz = 16000;
    config.frame_size = 640;
    config.num_channels = 1;
    config.model_path = "./model.mgk";

    context = mert_context_create(&config);
    if (context == NULL) {
        return -1;
    }

    pipeline = mert_pipeline_create(context, MERT_PIPELINE_TYPE_DUPLEX);
    if (pipeline == NULL) {
        mert_context_destroy(context);
        return -1;
    }

    status = mert_pipeline_init(pipeline);
    if (status != MERT_OK) {
        mert_pipeline_destroy(pipeline);
        mert_context_destroy(context);
        return -1;
    }

    memset(&capture, 0, sizeof(capture));
    memset(&render, 0, sizeof(render));
    memset(&output, 0, sizeof(output));
    capture.data = mic;
    render.data = far;
    output.data = out;

    status = mert_duplex_pipeline_process(pipeline, &capture, &render, &output);

    mert_pipeline_destroy(pipeline);
    mert_context_destroy(context);
    return status == MERT_OK ? 0 : -1;
}
```

## 8 Sample

0.2.* 新 API sample 路径：

```text
samples/new_api_sample/sample_aec.c
```

sample 只引用对外开放头文件。构建时对外头文件会同步到 `build/include`。
