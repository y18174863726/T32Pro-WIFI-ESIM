# PRJ009 MERT Release (0.2.0-gamma)

适用平台：PRJ009
- 版本：0.2.0-gamma（git cf1470c）
- 构建时间：20261104-10:29:43
- 16K 帧长：40 ms（对外 chip 帧 16K=640 / 8K=320）
- TNPU 驱动版本：0x020115
- Uranus Runtime：Magik Toolkit v3.2-0702 / InferenceKit（Uranus Core 0.0.8，op lib 260908）
- TNPU 驱动：本次测试不更新板端 `tnpu.ko`；包内 `tnpu_driver/` 保持原发布内容，仅供查阅
- 主核 SIMD：MXU2 AEC 前后处理链（构建期默认打开）
- 模型：本包不提供模型文件，`model_zoo/PRJ009/<libc>/` 为空，由用户自行添加
- AGC：固定数字增益走 MERT 内部整数定点链，作用于最终 int16 PCM 输出帧；自适应数字增益模式仍保留
- AEC 关闭方式：`model_path = NULL` 或空字符串 `""`（AEC/AIANR 走 bypass，不做推理），可只开 AGC
- FASTAI：`model_path` 支持 `@resv` / `@resv:<name>` 从预留内存加载模型
- 加载方式只由 `model_path` 决定；普通文件不存在或不可读时直接失败，不会隐式回退到 FASTAI

## 外部 Runtime（本次临时）

本次发布按临时要求统一使用 Magik Toolkit v3.2-0702 中的 external 库：

    magik-toolkit-v3.2-0702/InferenceKit/uranus

包内 `lib/<libc>/liburanus_*.{a,so}` 与 `libaie.{a,so}` 均来自上述目录，不再使用仓库内原
`external/` 目录中的对应库。项目版本使用 Uranus Core 0.0.8；仓库现有版本为 0.0.9，后续恢复仓库版本时需要重新回归。

本次仅替换项目/平台名称；算法功能、对外 API、`libmert.{a,so}` 文件名和 `mert_*` 符号均保持不变。

## 模型文件

`model_zoo` 目录由用户自行填充。sample 默认读取当前目录下的 `./model.mgk`，也可以用
`--model-path` 指定任意路径。`Makefile` 默认使用
`model_zoo/PRJ009/$(RUN_LIBC)/model_16k.mgk`，可通过 `MODEL_FILE=<name>` 覆盖。

    cp <your_model_16k.mgk> model_zoo/PRJ009/uclibc/model_16k.mgk
    cp model_zoo/PRJ009/uclibc/model_16k.mgk model.mgk

## 库边界

`libmert` 与 Uranus runtime 已拆分：

- `lib/<libc>/libmert.{a,so}` 只包含 MERT 算法自身对象，不包含 `liburanus_*` / `libaie` 对象。
- `shared_sample` 直接依赖 `libmert.so`、`liburanus_core.so`、`liburanus_tensor.so` 和 `libaie.so`。
- `static_sample` 链接 `libmert.a`、`liburanus_core.a`、`liburanus_tensor.a` 和 `libaie.a`。
- shared sample 的 `RPATH` 为 `$ORIGIN/../../lib/<libc>`，按包内目录部署时不需要绝对路径。
- `liburanus_extend` 以及 PRJ009 平台提供的其他 uranus 库一并放在 `lib/<libc>/`。

集成 shared sample / 动态库时，必须同时部署 `libmert.so` 及对应 libc 的 uranus/aie 动态库。
只部署 `libmert.so` 会在运行时缺少 `uranus_*` 符号。若使用 static sample，则不需要部署
`libmert.so` 或 uranus/aie 的 `.so`。

## FASTAI 模型快启

`libmert` 已包含 FASTAI 预留内存模型加载支持。加载方式只由 `model_path` 决定：

| `model_path` | 加载方式 |
| --- | --- |
| 存在且可读的普通文件 | 普通模型文件路径（默认方式） |
| `@resv` | FASTAI 预留内存；选择模型表中的第一个模型，单模型容器直接用这个 |
| `@resv:<name>` | FASTAI 预留内存；按名称选择，`<name>` 来自 `__MODEL_` 容器模型表，可带或不带 `.mgk` 后缀 |
| `NULL` / `""` | 不加载模型，AEC/AIANR bypass，可只运行 AGC |
| 其他情况 | 初始化失败，不回退到 FASTAI |

前置条件：

- kernel cmdline 提供预留区，格式为 `model_resv=<size>@<paddr>`。
- FASTAI 模型包位于预留区起始地址，包头 magic 为 `__MODEL_`。
- 运行进程有权限打开 `/dev/mem`；加载时通过 `mmap` 映射预留区，并以 `ModelPathType_Memory` 方式交给 Uranus。

sample 已提供 `--model-path` 参数：

    ./bin/uclibc/shared_sample_aec_uclibc mic.pcm far.pcm --model-path ./model_16k.mgk
    ./bin/uclibc/shared_sample_aec_uclibc mic.pcm far.pcm --model-path @resv
    ./bin/uclibc/shared_sample_aec_uclibc mic.pcm far.pcm --model-path "@resv:<容器模型名>"

## 目录

- `lib/<libc>/`：`libmert.{a,so}` 及独立的 `liburanus_*.{a,so}`、`libaie.{a,so}`
- `bin/<libc>/`：8 个 sample（new/compat × shared/static × glibc/uclibc）
- `include/`：对外头文件
- `model_zoo/PRJ009/<libc>/`：模型目录（本包为空，由用户自行添加）
- `sample/`：sample 源码（new = 0.2.* pipeline API，compat = 0.1.* 兼容 API）
- `tnpu_driver/`：TNPU 驱动源码
- `docs/`：API 参考

## 板端运行

    export LD_LIBRARY_PATH=$PWD/lib/uclibc:$LD_LIBRARY_PATH
    cp <your_model_16k.mgk> model.mgk
    ./bin/uclibc/shared_sample_aec_uclibc <mic.pcm> <far.pcm> --sample-rate 16000

## 只开 AGC（API 传入 NULL 关闭 AEC）

集成代码中设置 `mert_config_t::model_path = NULL`；0.1.x legacy API 也支持
`mert_aec_create(..., NULL, ...)` 或空字符串，AEC/AIANR 会 bypass，仅保留 AGC。

## 重新编译 sample

    make            # glibc + uclibc, shared + static, new + compat
    make uclibc     # 仅 uclibc
    make run MIC=<mic.pcm> [FAR=<far.pcm>] [RUN_LIBC=uclibc] [RUN_LINK=shared]
