# carrier-server 功能、编译与使用说明

本文档基于 2026-08-27 当前源码整理，主要对应以下实现：

- `CMakeLists.txt`
- `conf/src/Options.cpp`
- `video/src/RTSPServer.cpp`
- `video/src/VideoInput.cpp`
- `audio/src/`
- `webserver/server.c`

本文档由源码目录 `doc/README` 与 `doc/carrier_serve-use-guide.md` 合并整理而成：README
中的历史版本记录、构建验证记录、生产裁剪说明与后续优化点已并入本文档对应章节，不再
单独维护 README。命令和开关以当前代码为准。运行参数可执行 `carrier-server --help`
查看，运行后 CLI 可输入 `help` 查看当前编译版本实际支持的命令。

## 1. 支持功能介绍

### 1.1 视频采集与编码

- 支持 1 至 4 个 Sensor，通过 `--sensornum=1..4` 选择。
- 每个 Sensor 预留三个通道，通道映射如下。

| Sensor | 主码流 | 次码流 | 第三码流 |
| --- | ---: | ---: | ---: |
| Sensor0 | CHN0 | CHN1 | CHN2 |
| Sensor1 | CHN3 | CHN4 | CHN5 |
| Sensor2 | CHN6 | CHN7 | CHN8 |
| Sensor3 | CHN9 | CHN10 | CHN11 |

- 主、次码流支持 H.264/H.265，通过 `--mpt`、`--spt` 选择，默认均为 H.265。
- 第三码流 CHN2/5/8/11 只保留 FrameSource 原始输出，默认 `nrVBs=1`，不创建 Encoder、不绑定 Encoder、不创建 OSD，也没有 RTSP URL。
- 支持 `CBR`、`VBR`、`FIXQP`、`SMART`、`CVBR`、`AVBR` 等编码控制模式。
- 支持运行后修改 Sensor 帧率和部分 SDK 允许运行时设置的编码参数。
- `--stream` 与 `--streamcnt` 只设置 `IMP_Encoder_SetMaxStreamCnt()` 的编码器内部最大 stream 数量，不用于选择视频通道、RTSP 会话、OSD 或 Inject。

需要注意：`CARRIER_ENABLE_THIRD_STREAM=ON` 只创建并启用 CHN2/5/8/11 的 FrameSource 原始输出；当前 `RTSPServer.cpp` 只发布 `main`、`second` 两类 RTSP 会话，没有发布 `third` RTSP URL。第三路不是编码码流，不能通过 carrier-server 的 RTSP 地址拉取。

### 1.2 RTSP 推流

- 基于 Live555 提供 RTSP/RTP 服务，默认端口为 `8554`。
- 当前发布的 URL 如下，其中 `<board-ip>` 为板端 IP。

| Sensor | 主码流 URL | 次码流 URL |
| --- | --- | --- |
| Sensor0 | `rtsp://<board-ip>:8554/sensor0/main` | `rtsp://<board-ip>:8554/sensor0/second` |
| Sensor1 | `rtsp://<board-ip>:8554/sensor1/main` | `rtsp://<board-ip>:8554/sensor1/second` |
| Sensor2 | `rtsp://<board-ip>:8554/sensor2/main` | `rtsp://<board-ip>:8554/sensor2/second` |
| Sensor3 | `rtsp://<board-ip>:8554/sensor3/main` | `rtsp://<board-ip>:8554/sensor3/second` |

- 实际生成哪些 Sensor URL 由 `--sensornum` 决定。
- `second` URL 还要求编译时启用 `CARRIER_ENABLE_SECOND_STREAM`。
- 当前第三码流没有 RTSP URL。
- H.265 新客户端接入时按 SDK 标记的 IDR 帧作为独立解码起点，避免把 CRA 当作可独立解码帧。
- 编码帧时间戳会映射到 wall clock，并在时钟发生明显校准时重新基准化；发送给 RTSP 的时间戳保证单调递增。

### 1.3 音频

- 启动时添加 `--audio` 可启用音频采集和 RTSP 音频子会话。
- 当前音频固定输出为单声道、16 kHz、PCMU（G.711 μ-law）。
- 音频只添加到 `sensor0/main` RTSP 会话，其他 RTSP URL 当前不附带音频。
- 编译 `IS_MERT=open` 时启用 MERT AEC 路径，并自动认为音频已启用。

### 1.4 OSD

支持时间戳、FPS、码率、启动字符串、图片、直线、矩形和遮挡区域等 OSD 能力。当前默认规则如下。

| 通道 | 默认 OSD 后端 | 时间戳/FPS/码率默认状态 |
| --- | --- | --- |
| CHN0/3/6/9 | ISPOSD | 仅时间戳开启，FPS/码率关闭 |
| CHN1/4/7/10 | IPUOSD | 仅时间戳开启，FPS/码率关闭 |
| CHN2/5/8/11 | 无 OSD（FrameSource 原始输出） | 不适用 |

- `--ipuosd-main` 可将所有主码流切换为 IPUOSD，要求 `--dm=0`。
- Inject 选中的主通道固定使用 IPUOSD，其他主通道仍按默认规则处理。
- `--strings=<text>` 对所有已编码通道启用字符串 OSD，字符串区域固定为最多 55 个可见字节，建议使用 ASCII 字符；CHN2/5/8/11 为原始 FrameSource 输出，不支持 OSD。
- 普通 ISPOSD/IPUOSD 线程每 500 ms 更新一次。
- Inject 所选主通道的时间戳在每帧送入 Inject 通道前更新，并直接显示对应源帧的原始 `frame->timeStamp` 十进制数值，更新间隔参数为 `0`。
- CLI 支持全局或按 CHN0..11 单独开关时间戳、FPS 和码率显示。
- ISPOSD 与 IPUOSD 更新线程只在存在对应后端通道时创建，不保留空轮询线程。
- Web API 的 ISP OSD 使用独立保留区域，不覆盖 carrier-server 自己的时间戳、FPS、码率和字符串区域。
- OSD rmem 池按实际 Sensor 数量计算：IPUOSD 为每个 Sensor 预留 512 KiB（单/双/三/四摄分别为 512 KiB/1 MiB/1.5 MiB/2 MiB）；ISPOSD 按启用的主通道和 Web 保留区域计算。IPUOSD 的 FPS、码率和字符串 Region 默认延迟到首次启用时创建，默认启动只分配时间戳 Region。

### 1.5 Web API 与调试工具

- Web 服务默认监听 `8000` 端口。
- 静态文件默认从板端 `/system/bin/web_root` 提供。
- WebSocket JSON-RPC 地址为 `ws://<board-ip>:8000/websocket`。
- 当前注册了 ISP 调节、编码参数查询、分辨率切换、码流格式切换、ISP OSD、算法控制、IR-CUT 等接口。
- `CARRIER_ENABLE_WEB_DEBUG_TOOLS=ON` 时额外注册 `IMPDBG` 和 `LOGCAT`。
- `IMPDBG` 默认调用 `/usr/bin/impdbg`，`LOGCAT` 默认调用 `/usr/bin/logcat -t 20`。这两个调试工具按绝对路径查找，不依赖 carrier-server 的启动工作目录；`LOGCAT` 使用 `-t 20` 非阻塞抓取最近 20 行，Web RPC 不会因为 logcat 持续跟随而卡住。

### 1.6 JPEG 抓拍

- JPEG 默认不编译，`CARRIER_ENABLE_JPEG` 默认值为 `OFF`。
- 启用后也不会创建常驻 JPEG 编码通道。
- 只有 CLI 输入 `snap` 时，才从 CHN0 获取一帧并临时执行 JPEG 编码（`IMP_Encoder_InputJpege`），因此不会占用编码通道 12。
- JPEG 输出目录由启动参数 `--snappath` 设置，默认 `/tmp`。

### 1.7 算法

- `IS_IVS=open` 可启用多目标检测算法路径。
- `IS_MERT=open` 可启用 MERT 音频/AEC 路径。
- 算法包按 `ISVP_PROJECT=PRJ007/PRJ008/PRJ009` 分别选择 T32、T33、T32Pro 目录。
- 算法关闭时不会链接对应算法库。

### 1.8 Inject YUV

- Inject 默认关闭，通过编译开关启用。
- 一次构建只能选择 CHN0/3/6/9 中一个 Sensor 主通道进行 Inject。
- 内部使用 CHN12 作为外部 Inject FrameSource 通道，CHN12 不对外提供 RTSP URL。
- 源 YUV 经 CHN12 注入后，仍使用所选主通道编号的 Encoder 和 `sensorN/main` RTSP URL。
- Inject 功能一直工作，但 NV12 和编码码流保存默认关闭，只有 CLI 输入 `injectsave:on` 才开始保存。

## 2. 各个文件夹功能介绍

| 路径 | 功能 |
| --- | --- |
| `audio/` | 音频采集、PCMU 转换、Live555 音频 Source/Subsession，以及可选 MERT AEC 对接。`inc/` 为头文件，`src/` 为实现。 |
| `conf/` | carrier-server 全局默认配置、Sensor 型号表、启动参数解析、`--help` 输出。 |
| `video/` | 视频主链路，包括 ISP、FrameSource、Encoder、OSD、Inject、JPEG、CLI、RTSP ServerMediaSession 和编码 FD 分发。 |
| `webserver/` | Mongoose Web/WS 服务、JSON-RPC 接口、Web ISP OSD、分辨率/码流切换、IMPDBG 和 LOGCAT。 |
| `webserver/web_root/` | Web 静态页面源码。部署到板端时默认放到 `/system/bin/web_root`。 |
| `rtsp/` | RTSP 依赖目录。当前主要内容为完整 Live555 源码包和预编译库。 |
| `rtsp/live555/prebuilt/` | carrier-server 日常编译实际链接的 Live555 头文件和静态库，按工具链版本及 glibc/uClibc 分类。 |
| `rtsp/live555/prebuilt-dbg/` | Live555 调试预编译包，不是当前默认链接目录。 |
| `rtsp/live555/liveMedia/` | Live555 媒体会话、Source、Sink、RTSP 等核心源码。 |
| `rtsp/live555/groupsock/` | Live555 RTP/RTCP 网络套接字封装。 |
| `rtsp/live555/UsageEnvironment/` | Live555 环境、错误信息和调度抽象。 |
| `rtsp/live555/BasicUsageEnvironment/` | Live555 基础事件循环和任务调度实现。 |
| `rtsp/live555/WindowsAudioInputDevice/` | Live555 上游 Windows 音频输入示例，与当前 MIPS 板端 carrier-server 无关，不参与编译。 |
| `rtsp/live555/testProgs/` | Live555 上游测试程序集合，不参与 carrier-server 编译。 |
| `rtsp/live555/mediaServer/` | Live555 通用文件媒体服务器示例，不是 carrier-server 使用的 RTSP 服务入口。 |
| `rtsp/live555/proxyServer/` | Live555 RTSP 代理服务器示例，不参与 carrier-server 编译。 |
| `ivs/T32/` | PRJ007/T32 算法、MERT 和 TNPU 相关包。 |
| `ivs/T33/` | PRJ008/T33 算法、MERT 和 TNPU 相关包。 |
| `ivs/T32Pro/` | PRJ009/T32Pro 算法、MERT 和 TNPU 相关包。 |
| `doc/` | 使用说明文档（本文档）。 |
| `build-verify/` | 已生成的常规构建验证目录，不属于源代码。 |
| `build-inject-verify/` | 已生成的 Inject 构建验证目录，不属于源代码。 |

顶层关键文件：

| 文件 | 功能 |
| --- | --- |
| `CMakeLists.txt` | 编译选型、工具链/SDK/Live555/算法库路径、编译宏和目标生成规则。 |
| `doc/carrier_serve-use-guide.md` | 当前功能、编译、启动、CLI、Inject、版本记录和验证记录的集中说明（本文档）。 |

注：历史版本中的 `af/`、`rcf/`、`socket/`、`tuntool/` 源码目录已从源码包删除，构建和运行时都不会再包含这些目录对应的服务或监听端口。

## 3. CMake 编译选型及配置含义

### 3.1 CMake 选项

| CMake 变量 | 类型/允许值 | 默认值 | 含义 |
| --- | --- | --- | --- |
| `CMAKE_BUILD_TYPE` | CMake build type | `MinSizeRel` | 当前默认以体积优化方式构建。 |
| `CARRIER_SDK_LAYOUT` | `source/release` | `source` | SDK 布局选择。`source` 使用内部源码生成 SDK；`release` 使用 Tassadar 对外发布 SDK 的中文目录。 |
| `CARRIER_SOURCE_SDK_DIR` | 目录或空 | 空 | 内部源码生成 SDK 根目录；为空时读取 `ISVP_ENV_RELEASE_DIR_SDK`。 |
| `CARRIER_RELEASE_SDK_DIR` | 目录或空 | 空 | Tassadar SDK 根目录；为空时读取 `TASSADAR_ENV_SDK_DIR`，实际编译目录固定追加 `media/zh`。 |
| `ONLY_USE_GLIBC` | `ON/OFF` | `OFF` | 只构建 glibc 目标。不能和 `ONLY_USE_UCLIBC` 同时为 `ON`。 |
| `ONLY_USE_UCLIBC` | `ON/OFF` | `OFF` | 只构建 uClibc 目标。 |
| `IS_WEBSERVER` | `open/close` | `open` | 是否编译并启动 Web/WebSocket JSON-RPC 服务。 |
| `CARRIER_ENABLE_WEB_DEBUG_TOOLS` | `ON/OFF` | `ON` | Web 中是否注册 `IMPDBG`、`LOGCAT` 调试接口；要求 Web 本身已开启。 |
| `CARRIER_ENABLE_CLI` | `ON/OFF` | `ON` | 是否编译 stdin 交互 CLI。运行时还可通过 `--nocli` 禁用。 |
| `CARRIER_ENABLE_JPEG` | `ON/OFF` | `OFF` | 是否编译 CLI `snap` 的 JPEG 后端；不会创建常驻 JPEG 通道。 |
| `CARRIER_ENABLE_FRAME_INJECT_YUV` | `ON/OFF` | `OFF` | 是否启用主通道 YUV Inject 链路。 |
| `CARRIER_FRAME_INJECT_SOURCE_CHANNEL` | `0/3/6/9` | `0` | Inject 源主通道及对应 Encoder 通道，一次构建只允许一个。仅在 Inject 开启时生效。 |
| `CARRIER_FRAME_INJECT_SAVE_DIR` | 目录字符串 | `/tmp` | Inject 诊断文件初始保存目录，可在运行后用 `injectpath` 修改。 |
| `CARRIER_ENABLE_SECOND_STREAM` | `ON/OFF` | `ON` | 是否创建每个 Sensor 的次码流 CHN1/4/7/10，并发布 `sensorN/second` RTSP。 |
| `CARRIER_ENABLE_THIRD_STREAM` | `ON/OFF` | `ON` | 是否创建每个 Sensor 的第三路 FrameSource 原始输出 CHN2/5/8/11；固定 `nrVBs=1`，不创建 Encoder/OSD，也没有 `third` RTSP 会话。 |
| `IS_IVS` | `open/close` | `close` | 是否启用 IVS 多目标检测。 |
| `IVS_ALGO_LINK` | `static/shared` | `shared` | IVS 算法库使用静态或动态链接。只在 IVS 开启时有实际意义。 |
| `IS_MERT` | `open/close` | `close` | 是否启用 MERT 音频/AEC。 |
| `ISVP_PROJECT` | `PRJ007/PRJ008/PRJ009` | 无 | IVS 或 MERT 开启时必须指定，用于选择 T32/T33/T32Pro 算法包。 |
| `DISVP_PROJECT` | 同 `ISVP_PROJECT` | 无 | 旧构建命令兼容别名；新命令应使用 `ISVP_PROJECT`。 |

当 `ONLY_USE_GLIBC=OFF` 且 `ONLY_USE_UCLIBC=OFF` 时，会依次生成两套目标：

- `build/bin/glibc/carrier-server`
- `build/bin/uclibc/carrier-server`

### 3.2 依赖的构建环境变量

| 环境变量 | 含义 |
| --- | --- |
| `ISVP_ENV_RELEASE_DIR_SDK` | 内部源码生成 SDK 根目录，在默认 `source` 模式且未设置 `CARRIER_SOURCE_SDK_DIR` 时使用。头文件固定使用其 `include` 链接，库使用 `lib/<libc>`。 |
| `TASSADAR_ENV_SDK_DIR` | Tassadar SDK 根目录，在 `release` 模式且未设置 `CARRIER_RELEASE_SDK_DIR` 时使用。最终使用其 `media/zh/include` 和 `media/zh/lib/<libc>`。 |
| `ISVP_SDK_VERSION` | 写入程序版本信息的 SDK 版本。 |
| `ISVP_SOC_TYPE` | 写入编译宏的 SoC 类型。 |

编译器版本必须能映射到 `CMakeLists.txt` 中支持的 Live555 `prebuilt` 目录，否则 CMake 会直接报错。日常编译只链接预编译 Live555，不会重新编译 `rtsp/live555` 源码。

### 3.3 常用编译示例

默认生产版本，uClibc、非 Inject、JPEG 关闭：

```bash
cmake -H. -Bbuild-default \
  -DONLY_USE_UCLIBC=ON \
  -DCARRIER_ENABLE_FRAME_INJECT_YUV=OFF \
  -DCARRIER_ENABLE_JPEG=OFF
cmake --build build-default -- -j2
```

使用 Tassadar 对外发布 SDK 的 `media/zh` 构建 uClibc 版本：

```bash
cmake -H. -Bbuild-release-sdk \
  -DCARRIER_SDK_LAYOUT=release \
  -DONLY_USE_UCLIBC=ON
cmake --build build-release-sdk -- -j2
```

两种模式会分别定义 `CARRIER_SDK_FROM_SOURCE` 或
`CARRIER_SDK_FROM_RELEASE`，供确实存在 API 差异的代码做条件编译；当前公共业务代码不
依赖该宏分支。

启用 JPEG CLI 抓拍：

```bash
cmake -H. -Bbuild-jpeg \
  -DONLY_USE_UCLIBC=ON \
  -DCARRIER_ENABLE_JPEG=ON
cmake --build build-jpeg -- -j2
```

启用 Sensor1 主通道 CHN3 Inject：

```bash
cmake -H. -Bbuild-inject-chn3 \
  -DONLY_USE_UCLIBC=ON \
  -DCARRIER_ENABLE_FRAME_INJECT_YUV=ON \
  -DCARRIER_FRAME_INJECT_SOURCE_CHANNEL=3 \
  -DCARRIER_FRAME_INJECT_SAVE_DIR=/tmp
cmake --build build-inject-chn3 -- -j2
```

启用 PRJ009 IVS，共享库链接：

```bash
cmake -H. -Bbuild-ivs \
  -DONLY_USE_UCLIBC=ON \
  -DIS_IVS=open \
  -DIVS_ALGO_LINK=shared \
  -DISVP_PROJECT=PRJ009
cmake --build build-ivs -- -j2
```

### 3.4 生产裁剪构建说明

默认生产版本只保留视频、音频、算法（通过 `IS_IVS`/`IS_MERT` 控制）、OSD、RTSP 和 Web
链路，并保留 CLI。JPEG 不创建常驻编码通道，只有 CLI `snap` 时获取一帧 CHN0 并调用
`IMP_Encoder_InputJpege` 临时编码，因此不会占用编码通道 12。未使用的 `af/`、`rcf/`、
`socket/`、`tuntool/` 历史源码目录已删除，也不会启动这些目录原先对应的额外服务或监听端口。

Live555 源码包仍保留在 `rtsp/live555`，用于后续版本升级；carrier-server 日常构建
不会编译该目录，而是直接链接 `rtsp/live555/prebuilt/<toolchain>/lib/<libc>/`
下已验证的四个静态库（BasicUsageEnvironment、UsageEnvironment、groupsock、liveMedia）。
只有明确升级 Live555 时，才需要手动执行其编译脚本并更新对应的 `prebuilt` 目录。

启用 `CARRIER_ENABLE_FRAME_INJECT_YUV` 做 4K 注入测试时，建议先挂载 NFS，并将
`CARRIER_FRAME_INJECT_SAVE_DIR` 设置为 `/mnt`。4K NV12 单帧约 12.4 MiB，写入板端
`/tmp` 会占用 tmpfs，和 RTSP/JPEG 同时运行可能触发 OOM。

## 4. carrier-server 启动参数

长参数支持 `--name=value` 和 `--name value` 两种形式。`-h` 是 Sensor0 主码流高度，不是帮助参数；帮助参数为 `--help` 或 `-?`。

### 4.1 帮助与服务参数

| 参数 | 默认值 | 功能 | 示例 |
| --- | --- | --- | --- |
| `--help` / `-?` | 无 | 打印启动参数帮助后退出，不初始化 ISP、Encoder、RTSP。 | `./carrier-server --help` |
| `-p <port>` | `8554` | RTSP 监听端口，范围 `1..65535`。 | `-p=8554` |
| `--nocli` | CLI 开启 | 禁用运行后的 stdin CLI。编译时关闭 CLI 时该功能本来就不存在。 | `--nocli` |

启动参数帮助由程序直接输出，不会初始化 ISP、编码器或 RTSP；其中 `-h` 仍然是 Sensor0
主码流高度参数，例如 `-h=2160`，不能作为帮助选项。

### 4.2 Sensor 与通道参数

| 参数 | 默认值 | 功能 | 示例 |
| --- | --- | --- | --- |
| `--sensornum <1..4>` | `1` | 启用的 Sensor 数量。 | `--sensornum=2` |
| `--st <name>` | `gc2063` | Sensor0 型号，并按型号表设置默认主分辨率和 I2C 地址。 | `--st=gc8613a` |
| `--st1/--st2/--st3 <name>` | `gc2063s1/s2/s3` | Sensor1/2/3 型号。 | `--st1=gc8613as1` |
| `--vi <0\|1>` | `0` | Sensor0 与 Sensor2 共用接口，`0=MIPI`、`1=DVP`。 | `--vi=0` |
| `--vi1 <0\|1>` | `0` | Sensor1 与 Sensor3 共用接口，`0=MIPI`、`1=DVP`。 | `--vi1=0` |
| `--sboot/--sboot1/--sboot2/--sboot3 <n>` | `0` | 对应 Sensor 的 SDK 默认启动模式。板级测试应显式传入固件要求的值。 | `--sboot=1` |
| `--fps/--fps1/--fps2/--fps3 <n>` | `25` | 对应 Sensor 输入帧率分子，分母固定为 `1`，校验范围 `1..120`。 | `--fps=30` |
| `--wdr <0\|1>` | `0` | 启用 Sensor0 的 WDR 模式，在 `IMP_ISP_Open()` 之后、`AddSensor` 之前下发。 | `--wdr=1` |
| `--wdr1/--wdr2/--wdr3 <0\|1>` | `0` | 对 Sensor1/2/3 做同样的 WDR 使能；对应 Sensor 未启用时只告警，不下发。 | `--sensornum=2 --wdr=1 --wdr1=1` |
| `--w/--h <n>` | `1920/1080` | Sensor0 主码流宽高。短参数 `-w/-h` 也可使用。 | `-w=3840 -h=2160` |
| `--w1/--h1` | `1920/1080` | Sensor1 主码流宽高。 | `--w1=1920 --h1=1080` |
| `--w2/--h2` | `1920/1080` | Sensor2 主码流宽高。 | `--w2=1920 --h2=1080` |
| `--w3/--h3` | `1920/1080` | Sensor3 主码流宽高。 | `--w3=1920 --h3=1080` |
| `--sw/--sh <n>` | `720/576` | 所有 Sensor 次码流的统一宽高。 | `--sw=720 --sh=576` |
| `--nrvbs <1..32>` | `2` | FrameSource VB 缓冲数量。 | `--nrvbs=2` |
| `--dm <0\|1\|2\|3\|4>` | `0` | 仅配置 Encoder `chnAttr.bEnableIvdc`：`0` 全部关闭，`1` 启用 CHN0，`2` 启用 CHN0/3，`3` 启用 CHN0/3/6，`4` 启用 CHN0/3/6/9。ISP/FrameSource 驱动的全局 `direct_mode` 由板级驱动配置，不由 carrier-server 设置。 | `--sensornum=2 --dm=2` |

Sensor 接口只有两组：Sensor0/2 使用 `--vi`，Sensor1/3 使用 `--vi1`。已删除的 `--vi2`、`--vi3` 不再支持。

`--wdrN` 只负责在 `AddSensor` 之前把 ISP 侧 WDR 打开，传感器本身要按 WDR 时序启动，必须同时传与该
Sensor 匹配的 `--sbootN`；ISP 初始化尾部会回读一次 `IMP_ISP_WDR_ENABLE_GET`，日志里
`sensorN WDR 已生效` 才算真的进 WDR，报 `WDR 未生效` 说明 `--wdr` 与 `--sboot` 没配套。

### 4.3 编码参数

普通模式的多摄直通示例：

```bash
# 双摄：CHN0、CHN3 走 IVDC 直通
./carrier-server --sensornum=2 --dm=2

# 三摄：CHN0、CHN3、CHN6 走 IVDC 直通
./carrier-server --sensornum=3 --dm=3

# 四摄：CHN0、CHN3、CHN6、CHN9 走 IVDC 直通
./carrier-server --sensornum=4 --dm=4
```

`--dm` 只用于计算 Encoder 的 `chnAttr.bEnableIvdc`，不是设置 FrameSource/ISP 驱动的全局
`direct_mode`。全局 `direct_mode` 由板级 ISP 驱动在加载时确定，carrier-server 不会修改它。
普通版本中应让 Encoder 的 IVDC 配置与板级驱动实际模式一致；未启用的 Sensor 不会创建对应通道。
直通主通道的 `IMPFrameInfo::virAddr` 不可用于读取 NV12，抓帧、Inject、主通道
IPUOSD 和依赖 CPU 读写 YUV 的算法应使用 `--dm=0`。Inject 构建即使传入其他值，
也会在参数检查阶段强制回退到 `0`。

| 参数 | 默认值 | 功能 | 示例 |
| --- | --- | --- | --- |
| `--mpt <h264\|h265>` | `h265` | 设置全部 Sensor 主码流编码格式。 | `--mpt=h265` |
| `--spt <h264\|h265>` | `h265` | 设置全部 Sensor 次码流编码格式。 | `--spt=h264` |
| `--rc <mode>` | `cbr` | 编码码率控制，支持 `cbr/vbr/fixqp/avbr/cvbr/smart`。 | `--rc=vbr` |
| `--bitrate <kbps>` | `1500` | 编码目标码率，必须大于 `0`。 | `--bitrate=4000` |
| `--qp <0..51>` | `28` | FIXQP 使用的 QP。 | `--rc=fixqp --qp=28` |
| `--stream <1..3>` | `2` | 传给每个 Encoder 通道的 `IMP_Encoder_SetMaxStreamCnt()`。 | `--stream=2` |
| `--streamcnt <1..3>` | `2` | `--stream` 的兼容别名，语义完全相同。 | `--streamcnt=2` |
| `--zrt <0\|1>` | `0` | 编码零延迟模式。 | `--zrt=1` |

### 4.4 OSD、音频和 JPEG 参数

| 参数 | 默认值 | 功能 | 示例 |
| --- | --- | --- | --- |
| `--ipuosd-main` | 关闭 | 将 CHN0/3/6/9 主通道切换为 IPUOSD，要求 `--dm=0`。 | `--dm=0 --ipuosd-main` |
| `--strings <text>` | 空 | 在所有已编码通道叠加字符串，最多 55 个可见字节；第三路原始输出不支持 OSD。 | `--strings=site-A` |
| `--audio` | 关闭 | 开启音频采集，并添加到 `sensor0/main`。MERT 开启时音频自动启用。 | `--audio` |
| `--snappath <dir>` | `/tmp` | CLI `snap` 的 JPEG 保存目录。JPEG 未编译时只记录该值，不会生成文件。 | `--snappath=/mnt/jpeg` |
| `--autoir` | 关闭 | 开启 ISP 自动日夜切换线程。 | `--autoir` |

### 4.5 板级覆盖参数

| 参数组 | 功能 | 示例 |
| --- | --- | --- |
| `--i2c/--i2c1/--i2c2/--i2c3 <hex>` | 覆盖 Sensor0..3 I2C 地址。 | `--i2c=0x31` |
| `--reset_gpio/--reset_gpio1/--reset_gpio2/--reset_gpio3 <n>` | 覆盖对应 Sensor reset GPIO。 | `--reset_gpio=25` |
| `--pwdn_gpio/--pwdn_gpio1/--pwdn_gpio2/--pwdn_gpio3 <n>` | 覆盖对应 Sensor power-down GPIO。 | `--pwdn_gpio=26` |
| `--switch_gpio/--switch_gpio1/--switch_gpio2/--switch_gpio3 <n>` | 覆盖对应 Sensor switch GPIO。 | `--switch_gpio=27` |
| `--i2c_index/--i2c_index1/--i2c_index2/--i2c_index3 <n>` | 覆盖对应 Sensor I2C 控制器索引。 | `--i2c_index=0` |
| `--mclk/--mclk1/--mclk2/--mclk3 <n>` | 覆盖对应 Sensor MCLK 索引。 | `--mclk=0` |

已删除且不再接受的启动参数包括：`vi2`、`vi3`、`imove`、`tune`、`jointmode`、`dualmode`。

### 4.6 常规启动示例

```bash
cd /system/bin
./carrier-server \
  --st=gc8613a \
  --sensornum=1 \
  --vi=0 \
  --sboot=1 \
  --fps=30 \
  -w=3840 -h=2160 \
  --dm=0 \
  --nrvbs=2 \
  --streamcnt=2 \
  --mpt=h265
```

双摄或单摄启动均需显式带上 `--sboot`（或双摄时的 `--sboot1`）参数，板级测试应传入
固件要求的值，不要依赖默认值。需要使用 CLI 时应以前台方式运行。后台启动脚本通常会让
stdin 立即进入 EOF，CLI 线程将无法继续接收串口输入。

## 5. 运行后 CLI 参数

CLI 必须在编译时使用 `CARRIER_ENABLE_CLI=ON`，且启动时不能带 `--nocli`。命令使用冒号传递参数，例如 `showfps:1`，不是空格形式。CLI 输入缓冲区为 64 字节，单行命令应控制在 63 字节以内。

### 5.1 常规和 Inject 共用命令

| CLI 命令 | 常规模式 | Inject 模式 | 功能与示例 |
| --- | --- | --- | --- |
| `help` | 支持 | 支持 | 打印当前编译版本支持的命令、格式和示例。 |
| `showtimestamp` | 支持 | 支持 | 开启全部已编码通道的时间戳 OSD；CHN2/5/8/11 无 OSD。 |
| `notimestamp` | 支持 | 支持 | 关闭全部已编码通道的时间戳 OSD。 |
| `showfps` | 支持 | 支持 | 开启全部已编码通道的 FPS OSD 和串口 FPS 输出；CHN2/5/8/11 为原始输出，不支持 OSD。 |
| `nofps` | 支持 | 支持 | 关闭全部已编码通道的 FPS OSD 和串口 FPS 输出，统计仍继续计算。 |
| `showbitrate` | 支持 | 支持 | 开启全部已编码通道的码率 OSD 和串口码率输出。 |
| `nobitrate` | 支持 | 支持 | 关闭全部已编码通道的码率 OSD 和串口码率输出，统计仍继续计算。 |
| `showtimestamp:<chn>` | 支持 | 支持 | 开启指定已编码通道时间戳，例如 `showtimestamp:0`。 |
| `notimestamp:<chn>` | 支持 | 支持 | 关闭指定已编码通道时间戳，例如 `notimestamp:0`。 |
| `showfps:<chn>` | 支持 | 支持 | 开启指定通道 FPS OSD 和串口输出，例如 `showfps:1`。 |
| `nofps:<chn>` | 支持 | 支持 | 关闭指定通道 FPS OSD 和串口输出；统计仍继续，重新打开时可立即显示。 |
| `showbitrate:<chn>` | 支持 | 支持 | 开启指定通道码率 OSD 和串口输出，例如 `showbitrate:1`。 |
| `nobitrate:<chn>` | 支持 | 支持 | 关闭指定通道码率 OSD 和串口输出。 |
| `setfps0:<num>x<den>` | 支持 | 支持 | 设置 Sensor0 FPS，例如 `setfps0:30x1`。 |
| `setfps1:<num>x<den>` | 支持 | 支持 | 设置 Sensor1 FPS；要求 `--sensornum>=2`。 |
| `setfps2:<num>x<den>` | 支持 | 支持 | 设置 Sensor2 FPS；要求 `--sensornum>=3`。 |
| `setfps3:<num>x<den>` | 支持 | 支持 | 设置 Sensor3 FPS；要求 `--sensornum=4`。 |
| `snap` | 条件支持 | 条件支持 | 抓取 CHN0 一帧 JPEG；要求 `CARRIER_ENABLE_JPEG=ON`。未编译时返回禁用提示。 |
| `encoderparamset` | 支持 | 支持 | 读取 `/tmp/encoderparam.conf`，将文件中的运行时编码参数应用到已创建 Encoder 通道。 |
| `exit` | 支持 | 支持 | 走统一反初始化路径后退出 carrier-server。 |

单通道 OSD 命令只接受 `0..11`，并要求对应 Sensor 和码流已通过编译选项及启动配置启用。它只改变显示状态，不改变通道使用 ISPOSD 还是 IPUOSD。

CLI 帮助输出示例（实际输出与编译宏一致）：

```text
> help
  showfps:1
  nofps:1
  setfps0:30x1
  snap
```

### 5.2 `encoderparamset` 文件格式

`encoderparamset` 不接收行内参数，固定读取 `/tmp/encoderparam.conf`。推荐格式：

```ini
# 对所有已创建编码通道生效
all.fps=25/1
all.gop=50
all.rc_mode=CBR
all.target_bitrate=1500
all.max_bitrate=1500

# CHN0 覆盖 all 中的同名项
chn0.target_bitrate=4000
chn0.max_bitrate=4000
chn0.min_qp=15
chn0.max_qp=45
```

规则：

- 范围可写为 `all.<key>` 或 `chn0.<key>` 到 `chn11.<key>`。
- `chnN` 的同名参数覆盖 `all`。
- 空行、以 `#` 或 `;` 开头的行会忽略。
- 数值支持十进制和 `0x` 前缀；布尔值支持 `true/on/false/off`。
- `rc_mode` 支持 `FIXQP/CBR/VBR/SMART/CVBR/AVBR/QVBR` 或 SDK 枚举数值。
- `fps` 使用 `NUM/DEN`，也可分别配置 `fps_num`、`fps_den`。
- 只会处理已经创建的 Encoder 通道。

当前代码覆盖的参数组如下。

| 参数组 | 主要 key |
| --- | --- |
| 帧率/GOP/码率 | `fps`、`fps_num`、`fps_den`、`gop`、`target_bitrate`、`max_bitrate` |
| RC 模式 | `rc_mode` |
| FIXQP | `iqp`、`pqp`、`bqp`、`blk_qp_en` |
| 通用 RC | `max_qp`、`min_qp`、`initial_qp`、`max_i_qp`、`min_i_qp`、`i_bias_lvl`、`quality_level`、`max_i_prop`、`min_i_prop` |
| 码率/帧大小 | `bitrate`、`max_bitrate`、`target_bitrate`、`max_i_picture_size`、`max_p_picture_size`、`ip_qp_delta`、`pp_qp_delta`、`static_time`、`fluc_level`、`change_pos` |
| SMART/AVBR/CVBR/QVBR | `min_still_rate`、`max_still_qp`、`super_smart_en`、`sup_smt_*`、`long_max_bitrate`、`long_min_bitrate`、`short_stat_time`、`long_stat_time`、`extra_bitrate`、`max_reencode_times`、`maxbr_pct`、`max_psnr`、`min_psnr`、`target_psnr` |
| I/P 帧 QP 边界 | `min_qp_i`、`max_qp_i`、`min_qp_p`、`max_qp_p`，四项必须同时提供 |
| 裁剪 | `crop_enable`、`crop_x`、`crop_y`、`crop_w`、`crop_h` |
| Frame Used | `frm_used_enable`、`frm_used_mode`、`frm_used_times` |
| HSkip | `hskip_type`、`hskip_m`、`hskip_n`、`hskip_scene_cnt`、`hskip_scenecut`、`hskip_black_enhance` |
| Super Frame | `super_mode`、`super_i_bits`、`super_p_bits`、`super_b_bits`、`super_priority`、`super_max_reencode` |
| H.264/H.265 变换 | `chroma_qp_offset`、`chroma_cr_qp_offset`、`chroma_cb_qp_offset` |
| 其他运行时设置 | `qpg_mode`、`srd_enable`、`srd_level`、`gdr_enable`、`gdr_cycle`、`gdr_frames`、`pskip_enable`、`pskip_max_frames`、`pskip_thr`、`motion_enable`、`motion_level`、`auto_vui` |

该接口直接调用 SDK 运行时 Set API，目前没有为每个字段统一补齐严格的上下限校验。错误值可能被 SDK 拒绝，也可能造成画质、码率或稳定性异常。生产环境修改前应保存原参数并先在单通道上验证。`jpeg_qp` 虽然解析代码中存在，但 carrier-server 没有常驻 JPEG 通道，因此不用于控制 CLI `snap` 的临时 JPEG 编码。

### 5.3 Inject 专属 CLI

以下命令只在 `CARRIER_ENABLE_FRAME_INJECT_YUV=ON` 的构建中存在。普通版本输入这些命令会返回 `Unknown command`。

| CLI 命令 | 默认值 | 功能与示例 |
| --- | --- | --- |
| `injectsave:on` | `off` | 开启诊断保存，清零本轮计数并请求所选 Encoder 输出 IDR。保存目标为 `N` 张 NV12，以及将 `5*N` 帧编码数据连续写入一个码流文件。 |
| `injectsave:off` | `off` | 关闭诊断保存。Inject 转发和 RTSP 编码仍继续，只停止文件保存。 |
| `injectpath:<dir>` | CMake 的 `CARRIER_FRAME_INJECT_SAVE_DIR`，默认 `/tmp` | 修改 NV12 和单个编码码流文件的保存目录，并重置本轮保存计数。例如 `injectpath:/mnt`。目录存在性和可写性在实际写文件时检查。 |
| `injectcnt:<n>` | `1` | 设置 NV12 数量 `N`，范围 `1..100000`；同时把 `5*N` 帧编码数据写入一个码流文件。例如 `injectcnt:2` 表示 2 张 NV12，以及一个包含 10 帧的码流文件。 |
| `injectstatus` | 无 | 显示 Inject 源/编码通道、保存开关、目录、NV12 进度、编码帧进度和本轮开始时间戳。 |

推荐输入顺序：

```text
injectpath:/mnt
injectcnt:2
injectsave:on
injectstatus
```

抓取完成后可输入：

```text
injectsave:off
injectstatus
```

注：Inject 保存路径命令是 `injectpath:<dir>`；`injectpatch` 不属于支持命令。

## 6. Inject 使用介绍

### 6.1 数据链路

以编译选择 CHN3 为例：

```text
Sensor1 主 FrameSource CHN3
        |
        | IMP_FrameSource_GetFrame(CHN3)
        v
复制 NV12 + 使用 source_frame->timeStamp 更新 IPUOSD
        |
        | DequeueBuffer/QueueBuffer
        v
内部外部注入 FrameSource CHN12
        |
        | IMP_System_Bind
        v
Encoder CHN3
        |
        v
rtsp://<board-ip>:8554/sensor1/main
```

关键点：

- CHN12 只是内部 Inject 缓冲通道，不是新增摄像头，也不是 RTSP 通道。
- 所选源主通道不再直接绑定到 Encoder；Encoder 改为接收 CHN12 的输出。
- Encoder 编号仍是所选主通道编号，所以 RTSP URL 不变。
- 次码流和其他 Sensor 通道不经过 Inject，不受该链路替换影响。
- `GetFrame(CHN0/3/6/9)` 与 `ReleaseFrame()` 严格成对；外部 Inject 的 `DequeueBuffer(CHN12)` 与 `QueueBuffer(CHN12)` 严格成对。
- 一次二进制只能 Inject 一个主通道，不能在 CLI 中切换 Inject 源通道。

### 6.2 摄像头数量与 Inject 通道

| 摄像头数量 | 可编译选择的 Inject 主通道 | 对应 RTSP |
| ---: | --- | --- |
| 1 | CHN0 | `sensor0/main` |
| 2 | CHN0、CHN3 | `sensor0/main` 或 `sensor1/main` |
| 3 | CHN0、CHN3、CHN6 | `sensor0/main`、`sensor1/main` 或 `sensor2/main` |
| 4 | CHN0、CHN3、CHN6、CHN9 | `sensor0/main`、`sensor1/main`、`sensor2/main` 或 `sensor3/main` |

运行时 Sensor 数量不足会在 ISP 初始化前拒绝启动。例如编译选择 CHN6 时，启动参数必须包含 `--sensornum>=3`。

### 6.3 编译 Inject 版本

CHN0：

```bash
cmake -H. -Bbuild-inject-chn0 \
  -DONLY_USE_UCLIBC=ON \
  -DCARRIER_ENABLE_FRAME_INJECT_YUV=ON \
  -DCARRIER_FRAME_INJECT_SOURCE_CHANNEL=0
cmake --build build-inject-chn0 -- -j2
```

CHN3、CHN6、CHN9 只需将 `CARRIER_FRAME_INJECT_SOURCE_CHANNEL` 分别改为 `3`、`6`、`9`。

### 6.4 启动 Inject 版本

CHN3 双摄示例：

```bash
cd /system/bin
./carrier-server \
  --sensornum=2 \
  --st=gc8613a \
  --st1=gc8613as1 \
  --vi=0 --vi1=0 \
  --sboot=1 --sboot1=1 \
  --fps=30 --fps1=30 \
  -w=3840 -h=2160 \
  --w1=3840 --h1=2160 \
  --dm=0 \
  --mpt=h265
```

Inject 强制要求 `--dm=0`，即关闭 Encoder 的 `bEnableIvdc`。如果传入其他值，当前启动参数校验会打印提示并强制改为 `0`；这不会修改 ISP 驱动的全局 `direct_mode`。Inject 所选主通道固定使用 IPUOSD 且要求 `--dm=0`；其他主通道仍默认使用 ISPOSD，除非显式传入 `--ipuosd-main`。

### 6.5 Inject 时间戳与 OSD

- Inject 线程取得 `source_frame->timeStamp` 后，直接将原始微秒时间戳格式化为十进制数值并写入所选通道的 IPUOSD，例如 `1234567890123`，不再转换为 NTP/日历时间。
- OSD 设置发生在 `QueueBuffer(CHN12)` 之前，目标是让送入 Encoder 的 YUV 使用该源帧对应的时间戳 OSD。
- `inject_frame->timeStamp` 同步设置为 `source_frame->timeStamp`。
- OSD 和 NV12 文件名使用原始 SDK `frame->timeStamp`；RTSP RTP 时间戳仍单独映射为 wall clock 并保证单调，不应混为同一概念。
- Inject 所选主通道不会再被 500 ms 周期 IPUOSD 线程覆盖时间戳；该通道时间戳由 Inject 线程逐帧更新。

### 6.6 保存 NV12 和编码帧

Inject 运行本身不会自动写文件。只有输入 `injectsave:on` 后才保存：

- 保存 `injectcnt` 指定的 `N` 张 NV12。
- 将所选 Encoder 的 `5*N` 帧 H.264/H.265 数据按输出顺序追加到一个文件。
- H.264 文件后缀为 `.h264`，H.265 文件后缀为 `.h265`。
- 每轮 `injectsave:on` 只创建一个编码码流文件，不再为每个编码帧创建独立文件。
- 文件名格式包含原始时间戳、帧序号和 capture generation：

```text
<timestamp>-<index>-g<generation>.nv12
<capture_start_timestamp>-g<generation>.h265
<capture_start_timestamp>-g<generation>.h264
```

以 `injectcnt:2` 为例，目标结果为：

- 2 个 `.nv12` 文件。
- 1 个 `.h265` 或 `.h264` 文件，其中连续保存 10 帧编码数据。
- `injectstatus` 最终应显示 `NV12=2/2, encoded=10/10`。

4K NV12 单帧约为 `3840 * 2160 * 1.5 = 12,441,600` 字节。板端 `/tmp` 通常是内存文件系统，不适合连续保存 4K 数据，建议先挂载 NFS：

```bash
mount -t nfs -o nolock 10.3.2.4:/home_b/nfsroot/jszhang/t32p /mnt
```

然后在 CLI 中配置：

```text
injectpath:/mnt
injectcnt:1
injectsave:on
```

保存实现使用同步写入和 `fsync()`，抓取数量过大或 NFS 性能不足会影响实时链路。首次验证建议保持 `injectcnt:1`，确认文件大小、时间戳和码流正常后再逐步增加。

### 6.7 Inject 与常规版本的关系

| 项目 | 常规版本 | Inject 版本 |
| --- | --- | --- |
| 默认构建 | 是 | 否，需要显式开启宏 |
| 主通道输入 Encoder | 原主 FrameSource 直接绑定 | 所选主通道改为内部 CHN12 注入后绑定 |
| RTSP URL | `sensorN/main` | 不变，仍为 `sensorN/main` |
| 所选主通道 OSD | 默认 ISPOSD，可用 `--ipuosd-main` 切 IPUOSD | 固定 IPUOSD |
| 主通道时间戳更新 | 500 ms 周期更新 | 所选通道逐帧、QueueBuffer 前更新 |
| NV12/码流保存 | 不支持 `inject*` 命令 | 支持，但默认关闭，必须 `injectsave:on` |
| 次码流 | 正常 | 正常，不经过 Inject |
| JPEG `snap` | 取 CHN0；要求 JPEG 编译开启 | 同样取 CHN0；与 Inject 抓帧通过互斥锁串行化 |

## 7. 编译环境与工具链

`CMakeLists.txt` 通过 `mips-linux-gnu-gcc -v` 识别编译器版本，并映射到对应的
Live555 `prebuilt` 目录；未列出的编译器版本会直接报错退出。当前支持以下工具链：

| GCC 版本 | 映射的 `prebuilt` 目录 | 典型用途 |
| --- | --- | --- |
| 4.7.2（Ingenic r2.4.2 2024.11-08） | `4.7.2` | 老工具链，uClibc。 |
| 4.7.2（Ingenic r2.4.2.mxu2.cve2 2025.07-17） | `4.7.2_mxu2_cve2` | 老工具链 + MXU2 CVE2。 |
| 5.4.0（Ingenic r3.3.7.mxu2.cve2-gcc540 2025.07-04） | `5.4.0_mxu2_cve2` | 当前主要使用的工具链，对应 SDK `prebuilt/toolchain/runtime/gcc_540_r337_mxu2_cve2/`。 |
| 11.5.0（Ingenic Linux-Release6.0.11 xburst1 2026.05-21） | `11.5.0` | 新工具链，uClibc-ng。 |

对应 `prebuilt` 目录下按 `glibc/`、`uclibc/` 存放 Live555 四个静态库，目录缺失时
CMake 会报 `Prebuilt Live555 package not found`。

## 8. 版本更新记录

### V5.0.0

1. 更新 carrier-server 架构，将文件分类。
2. 裁剪算法代码，优化代码结构。
3. 解决 carrier 配置编码等参数产生的异常问题。
4. 解决 carrier 显示 OSD 异常问题。
5. RCF、UDP discovery、tunetool 和变焦变倍源码包已从 carrier-server 源码包删除。

### V5.0.1

1. 修改双摄下参数列表名称为 `***s1`（例如 `--st1`、`--sboot1`、`--i2c1` 等）。
2. 修改主码流和次码流 `nrvbs` 为 carrier-server 列表控制，默认为 2。

注意：当前执行 carrier-server 单摄或双摄均需带上 `--sboot`（双摄另有 `--sboot1`）参数。

### V5.0.2

1. 修复热重建（Web 切分辨率/码流类型）多次切换后的段错误：Live555 scheduler
   增加递归锁保护（schedule/unschedule/create/delete/trigger 事件操作 +
   SingleStep 锁拆分、handler 锁外调用），避免热重建线程与 Live555 事件线程
   并发操作 DelayQueue 导致链表破坏（do_page_fault SIGSEGV）。
2. `VideoInput::videoSource()` 复用已有视频源：修复播放器反复 SETUP 时泄漏
   Live555 eventTrigger（32 个触发器耗尽后 `createEventTrigger` 返回 0、取流
   回调永不触发、播放器重试形成 streamOn 刷屏循环）。
3. H264/H265 视频源构造函数增加 `createEventTrigger` 返回 0 检查。
4. EncoderFdDispatcher 回调增加 busy 保护，避免移除 handler 时回调并发
   use-after-free。
5. 重编 Live555 prebuilt `libBasicUsageEnvironment.a`（glibc/uclibc）覆盖
   `rtsp/live555/prebuilt/5.4.0_mxu2_cve2`，include 同步更新。

## 9. 构建与板端验证记录

### 9.1 已完成的高优先级修改

- GetFrame/ReleaseFrame 成对约束。
- RTSP 编码帧时间戳保持（wall clock 映射、校准重新基准化、单调递增）。
- Stream FD 统一分发（EncoderFdDispatcher）。
- Live555 预编译库直链。
- OSD 区域拆分、固定 55 字符 ISP/IPU 文字区域、按实际通道尺寸布局裁剪、仅在内容变化时更新 Region。
- 统一 rollback/deinit。
- 参数基础校验。
- Web 调试工具（IMPDBG/LOGCAT）编译开关。

默认、Inject、JPEG 三个 MIPS/uClibc 产物均已构建；默认 ISP OSD、`--ipuosd-main`、Web
OSD、IMPDBG、LOGCAT、CLI 和 Inject 均在 PRJ009 板端完成过验证；默认只显示时间戳、
关闭 FPS/码率的行为已重新上板确认。

### 9.2 2026-08-24 NTP/RTSP 回归

- 默认 H.265 主码流连续重连 5 次均无解码错误。
- 双 TCP 客户端中途加入时两端均无 `Could not find ref with POC`。
- 重启后首次拉流 15 秒无解码错误，OSD 与板端 `date` 一致。
- H.265 重连关键帧只接受 SDK 标记的 IDR 19/20，不再把带 leading picture 的 CRA 21 当作可独立解码起点。
- Inject 已验证默认不保存；`injectcnt:2` 配合 `injectsave:on` 得到 2 张 4K NV12（每张 12,441,600 字节）和 10 帧 H.265 码流，`injectstatus` 返回 `NV12=2/2, encoded=10/10`。
- JPEG 默认关闭，`snap` 在未编译 JPEG 时返回禁用提示。
- 前台进程通过 `exit` 正常回收 Web、编码器、FrameSource 和 ISP。
- 默认主通道 ISPOSD 的 Timestamp、FPS、Bitrate 和 String 现按字体高度加 8 像素间距从左上角紧凑排列；空间不足时行间距压缩到最小 1 像素，与 IPUOSD 布局一致。

### 9.3 此前构建/板测产物（历史记录）

以下产物为 2026-08-24 修改前的构建记录，不代表当前源码行为，仅保留归档：

| 产物 | 编译开关 | MD5 | 状态 |
| --- | --- | --- | --- |
| `/home_b/nfsroot/jszhang/t32p/carrier-server-ntp-default-20260824` | `CARRIER_ENABLE_FRAME_INJECT_YUV=OFF`、`CARRIER_ENABLE_JPEG=OFF`、Web 调试工具开启 | `81d64ea4f7376996e7f7c1c9681c6960` | 已替换到板端并验证 NTP OSD、连续重连、双客户端加入和重启后首连。 |
| `/home_b/nfsroot/jszhang/t32p/carrier-server-ntp-inject-20260824` | `CARRIER_ENABLE_FRAME_INJECT_YUV=ON`、`CARRIER_ENABLE_JPEG=OFF`、Web 调试工具开启 | `8c37dbdc63bb0e2639a596e146575bce` | 已验证 Inject CHN0 将对应帧 raw timestamp 映射为 NTP 日历时间后叠加。 |

### 9.4 板级限制与未覆盖项

- PRJ009 当前 3.10 内核在同一次开机中退出媒体链路后立即再次初始化 ISP，可能在
  `__do_softirq` 报 `soft lockup` 并由看门狗复位；版本或模式切换回归应先重启板卡，
  每次开机只初始化一次媒体 SDK。这是板级 SDK/内核复初始化限制，不是 CLI `exit`
  资源回收失败。
- 尚未覆盖的不是当前功能阻塞项，而是扩展回归：四 Sensor 的全部 MIPI/DVP 组合、所有
  分辨率下长时间 RTSP 拉流、NFS 写满/断链恢复，以及 Web `IMPDBG` 输入白名单的进一步
  收紧。
- 生产版本建议保持 `CARRIER_ENABLE_JPEG=OFF`、`CARRIER_ENABLE_FRAME_INJECT_YUV=OFF`，
  需要诊断时再单独构建对应版本。

### 9.5 2026-08-29 热重建稳定性回归

- 板端脚本连续切换分辨率/码流类型 100 次通过：无段错误、无 streamOn 刷屏循环、
  Web 常驻不退出。
- 最终产物 MD5（热重建稳定性修复，含 Live555 锁 + videoSource 复用）：
  - uclibc：`e1e51850d18201bb9734920abbe3192a`
  - glibc：`9cd4df4bfe9243d0b4a557700a397041`

## 10. 后续可优化点

以下是当前源码中仍然值得处理、但不影响现有默认运行的项目：

| 目录 | 优先级 | 优化点 | 主要风险/收益 |
| --- | --- | --- | --- |
| `conf` | 中 | 将剩余的 `strToInt()`、`sscanf()`、`htoi()` 逐步统一为带尾随字符检查的 `strtol()` 解析器。 | 进一步拒绝 Web/历史兼容参数中的尾随字符、越界和空参数。 |
| `conf` | 中 | 将 Sensor0/2、Sensor1/3 的接口约束和 Sensor 配置收拢到结构体，减少 `gconf_*` 全局变量。 | 降低四 Sensor 配置错配和命名拼写错误（如 `Thrid`）的概率。 |
| `conf` | 中 | 用精确字符串匹配替换 `st/st1/st2/st3` 当前的前缀匹配。 | 防止相似 Sensor 名称被错误识别。 |
| `conf` | 中 | 继续收紧 `stream`/`streamcnt` 的范围校验和错误提示，并保持其只作用于编码器 stream 上限。 | 避免调用方误把它当作 RTSP 或 OSD 通道开关。 |
| `video` | 中 | 将当前两级全局/单通道 OSD 状态进一步封装为结构体接口。 | 保持现有语义不变，减少后续新增显示项时的状态变量数量。 |
| `video` | 中 | 继续对 Inject/JPEG/算法路径做长时间压力测试。 | 进一步确认异常输入、超时和资源耗尽时不泄漏 VB/线程。 |
| `video` | 中 | OSD 区域按实际已编码通道和显示项延迟创建，第三路 CHN2/5/8/11 不创建 OSD 区域。 | 降低 rmem 占用和初始化时间。 |
| `video` | 中 | 将 OSD、CLI、帧抓取、编码统计从 `VideoInput.cpp` 拆分为独立模块。 | 缩小单文件变更面，便于测试和后续维护。 |
| `video` | 低 | 用通道分辨率计算更多非文字图元的默认坐标，减少硬编码。 | 覆盖低分辨率和多 Sensor 组合时显示更稳定。 |
