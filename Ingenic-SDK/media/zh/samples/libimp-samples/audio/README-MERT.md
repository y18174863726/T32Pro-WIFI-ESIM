# sample-Ai-MERT-AEC：IMP AI/AO + MERT 录音 sample

`sample-Ai-MERT-AEC.c` 仿照同目录的 `sample-Ai-AEC.c`，用 MERT 0.2.x pipeline
（AIAEC → AIANR → EQ → DRC → AGC，模型跑在 TNPU 上）替换 IMP 内置的 webrtc AEC/NS/AGC，
从模拟 mic 录音并保存为 PCM。

> **验证状态**
> - 已用本目录的 `Makefile`（SDK 的 sample 编译体系）交叉编译通过，并核对了生成的 ELF：
>   解释器、依赖库、已链入的 MERT 符号。
> - sample 自身的控制流程已在 PC 上用假的 IMP/MERT 桩跑通：`make -C hosttest`（125 项，
>   ASan/UBSan、TSan 无报告）。
> - **还没有在真实板子上运行过。** 桩只模拟了 IMP 接口的文档行为，真实 SDK/TNPU 上的表现
>   （帧长、参考帧对齐、处理耗时、`IMP_AI_EnableAecRefFrame` 的前置条件等）需要首次上板确认，
>   步骤见[第 6 节](#6-首次上板)。

## 1. 功能与流程

| 模式 | 流程 | 输出 |
| --- | --- | --- |
| `duplex`（默认） | ① 录一段裸 mic 数据作为播放素材 `./test_for_play.pcm`（指定 `--play` 则跳过）<br>② 扬声器播放该文件，同时 AI 取 mic 帧和播放参考帧，送 MERT duplex pipeline | `./test_aec_record.pcm` |
| `record` | mic → MERT record pipeline（AIANR → EQ → DRC → AGC），不使用扬声器 | `./test_aec_record.pcm` |

PCM 格式：单声道、s16le、40 ms 一帧（16 kHz 640 点，8 kHz 320 点）。

duplex 模式的回声参考帧有两种来源（`--ref`）：

| `--ref` | 参考帧来源 | 说明 |
| --- | --- | --- |
| `sdk`（默认） | `IMP_AI_EnableAecRefFrame` + `IMP_AI_GetFrameAndRef` | 与 `sample-Ai-Ref.c` 相同，由 SDK 给出与 mic 帧对齐的参考帧 |
| `ao` | 本 sample 送往 AO 的 PCM | mic 第 k 帧固定配对第 k 个送入 AO 的帧，两者相差的时间由第一帧开始播放的时刻决定，用 `--ref-delay-ms` 校准。要求处理跟得上实时（`overrun` 为 0，SDK 不丢 mic 帧），否则帧序号配对会错位 |

两种来源都可以用 `--ref-delay-ms <n>` 把参考帧再延后 n 毫秒（毫秒精度）。

按头文件的说明，`IMP_AI_GetFrameAndRef` 返回的参考帧与采集帧时间戳对齐，所以 SDK 丢 mic 帧时
`sdk` 的配对不受影响；`ao` 按帧序号配对，一旦丢帧就会错位。因此默认用 `sdk`，`ao` 只作为
`IMP_AI_EnableAecRefFrame` 用不了时的备用方案。

## 2. 目录内容

| 路径 | 内容 |
| --- | --- |
| `sample-Ai-MERT-AEC.c` | sample 源码，和其它 sample 一样由 `Makefile` 编成同名可执行文件 |
| `mert/include/` | MERT 公共头文件（`mert.h`、`mert_config.h`、`version.h` 等） |
| `mert/lib/<uclibc\|glibc>/` | MERT 静态库：`libmert.a`、`liburanus_core.a`、`liburanus_tensor.a`、`libaie.a` |
| `mert/model/<uclibc\|glibc>/model_16k_1280.mgk` | 16 kHz 模型；两种 libc 的模型不同，不要混用 |
| `mert/import.sh` | 换 MERT 版本时，从发布包重新拷贝上面这些文件 |
| `hosttest/` | PC 上跑的主机侧自测，不参与板端编译 |

`mert/` 下的文件取自 MERT 0.2.0-gamma 发布包（构建时间 20261104-10:29:43，配套 TNPU 驱动
0x020115），与 SDK 里 `resource/application/carrier-server/ivs/T32Pro/mert` 中的对应文件相同。

`Makefile` 里为这个 sample 单独加了一段规则：编译时加 `-Imert/include` 等选项，链接时把
`libmert.a` 整个链入、Uranus 库成组解析；和其它 sample 不同，它**不用 `--gc-sections`**
（与 MERT 发布包自带 sample 的链接方式一致）。其它 sample 的编译命令没有变化。

## 3. 编译

和其它 sample 一样用 `Makefile.param` 里的工具链（前缀 `mips-linux-uclibc-gnu-`，在 SDK 的
`pc/toolchain/mips-gcc540-glibc222-r3.3.7.mxu2.cve2/bin` 下，先加到 `PATH`）：

```sh
export PATH=<SDK>/pc/toolchain/mips-gcc540-glibc222-r3.3.7.mxu2.cve2/bin:$PATH
cd <SDK>/board/Ingenic-SDK/media/zh/samples/libimp-samples/audio
make sample-Ai-MERT-AEC      # 只编译这一个；make 编译本目录的全部 sample
```

- 默认是 uclibc（`CONFIG_UCLIBC_BUILD=y`），也就是本板卡 rootfs 用的 libc，链接 `mert/lib/uclibc`。
  glibc 版本用 `make CONFIG_UCLIBC_BUILD=n CROSS_COMPILE=mips-linux-gnu-`，会自动换成
  `mert/lib/glibc`。
- MERT 静态链入可执行文件（约 1.9 MB）。板端只需要 `libstdc++.so.6` 等系统自带的常规库，
  不需要 `libmert.so`。板上 `/system/lib/libmert.so` 是旧版（只导出 `mert_aec_*` 接口），
  与本 sample 无关。
- 临时换一份 MERT 来编译（目录里有 `include/` 和 `lib/<libc>/`）：
  `make sample-Ai-MERT-AEC MERT_DIR=<MERT 包目录>`。要长期换成新的 MERT 版本，先执行
  `mert/import.sh <MERT 包目录>` 再重新编译；接口有变化时还要相应修改 sample。

## 4. 部署到板端

把可执行文件和模型放到板端的同一个目录：

```sh
# 主机
adb push sample-Ai-MERT-AEC /tmp
adb push mert/model/uclibc/model_16k_1280.mgk /tmp

# 板端
cd /tmp
./sample-Ai-MERT-AEC --help
```

模型默认取可执行文件同目录的 `model_16k_1280.mgk`，找不到再用 `./model.mgk`；也可以用
`--model-path` 指定别的路径（包括 `@resv`、`@resv:<name>` FASTAI 预留内存）。

本 SDK 的 rootfs 镜像里 `/system/bin/AEC_T32_16K_NS_UC_AI.mgk` 与
`mert/model/uclibc/model_16k_1280.mgk` 内容相同。板上有这个文件时可以不推模型，运行时加
`--model-path /system/bin/AEC_T32_16K_NS_UC_AI.mgk`。

## 5. 运行

### 5.1 默认流程（与 `sample-Ai-AEC.c` 相同）

```sh
cd /tmp                              # 输出文件写在当前目录，请用可写的目录
./sample-Ai-MERT-AEC
```

1. 提示按键 → 录 16 s 裸 mic 数据到 `./test_for_play.pcm`（这一步对着 mic 说话或放音乐）。
2. 提示按键 → 扬声器播放刚录的内容，同时用 MERT 做 AEC 录音 16 s，结果写
   `./test_aec_record.pcm`。

每步开始前会等待按键；从脚本运行或放到后台时加 `--no-wait`。

### 5.2 常用命令

```sh
# 只做降噪录音，不开扬声器（250 帧 = 10 s）
./sample-Ai-MERT-AEC --mode record --frames 250 --no-wait --out /tmp/rec.pcm

# 用现成的 PCM 做回声消除录音，不等待按键（500 帧 = 20 s）
./sample-Ai-MERT-AEC --play /tmp/speech.pcm --frames 500 --no-wait --out /tmp/aec.pcm

# 一直录到 Ctrl+C（duplex 模式下 --frames 0 必须配 --play）
./sample-Ai-MERT-AEC --play /tmp/speech.pcm --frames 0 --no-wait

# 对照：关闭 AEC/降噪，其余不变
./sample-Ai-MERT-AEC --play /tmp/speech.pcm --frames 500 --no-wait --model-path "" --out /tmp/bypass.pcm

# 保存送给 MERT 的 mic 和参考帧 PCM，用于离线分析和调参
./sample-Ai-MERT-AEC --play /tmp/speech.pcm --frames 500 --no-wait \
    --save-mic /tmp/mic.pcm --save-ref /tmp/ref.pcm --out /tmp/aec.pcm
```

`--save-mic`/`--save-ref` 得到的两个文件可以直接交给 MERT 发布包里的离线 sample
（`sample/new/sample_aec.c`）复现同一组输入。

### 5.3 参数

| 参数 | 说明 |
| --- | --- |
| `--mode duplex\|record` | 见第 1 节，默认 `duplex` |
| `--play <pcm>` | 经 AO 播放的 PCM（单声道 s16le，采样率同 `--sample-rate`）。不给出时先录一段 |
| `--out <pcm>` | 输出文件，默认 `./test_aec_record.pcm` |
| `--frames <n>` | 每一步录制的帧数（40 ms 一帧），默认 400（16 s）；0 = 录到 Ctrl+C，duplex 下放音结束 1 s 后自动停止 |
| `--sample-rate 8000\|16000` | 默认 16000。**8 kHz 需要 8k 模型**，这里只有 16k 模型 |
| `--model-path <路径>` | 模型文件路径、`@resv`、`@resv:<name>`；默认取可执行文件同目录的 `model_16k_1280.mgk`，找不到用 `./model.mgk`；`""` 关闭 AEC/降噪 |
| `--ref sdk\|ao` | 参考帧来源，默认 `sdk` |
| `--ref-delay-ms <n>` | 参考帧额外延后的毫秒数，默认 0 |
| `--save-mic <pcm>` | 另存送给 MERT 的 mic PCM |
| `--save-ref <pcm>` | 另存送给 MERT 的参考帧 PCM（仅 duplex） |
| `--eq-enable` `--drc-enable` `--agc-enable` | 0/1，默认 0；参数值与 MERT 发布包里 `sample/new/sample_aec.c` 相同 |
| `--ai-vol` `--ai-gain` | AI 音量 [-30,120]（60 为 0 dB，步长 0.5 dB）/ 模拟增益 [0,31]（-18～28.5 dB），默认 60 / 31（与 `sample-Ai-AEC.c` 相同） |
| `--ao-vol` `--ao-gain` | AO 音量 [-30,120]（60 为 0 dB）/ 模拟增益 [0,31]（-39～6 dB），默认 60 / 31 |
| `--no-wait` | 每步开始前不等待按键 |
| `--verbose` | 打印每一帧的处理耗时和 AO 队列状态 |

### 5.4 日志

正常输出示例（`<N>` 为实际数值）：

```
[INFO] MERT version: 0.2.0-gamma
[INFO] mode=duplex sample_rate=16000 frame=640 samples frames=400 model_path=/tmp/model_16k_1280.mgk ref=sdk ref_delay_ms=0 eq=0 drc=0 agc=0
[INFO] MERT pipeline init: <N> ms (model: /tmp/model_16k_1280.mgk)
[INFO] Start audio record aec test.
[INFO] Can create the ./test_aec_record.pcm file.
[INFO]  Start audio play test.
[INFO]  Play the ./test_for_play.pcm file.
[INFO] Please input any key to continue.
[INFO] Audio Out GetPubAttr samplerate:16000
   ...（AI/AO 属性、音量、增益）
[INFO] frame 25: process avg <N> us, max <N> us, overrun 0/25 (budget 40000 us)
   ...（每秒一行）
[INFO] Record end: 400 frames, 16000 ms -> ./test_aec_record.pcm
[INFO] MERT process time: avg <N> us, max <N> us, overrun 0 of 400 frames (budget 40000 us)
```

每秒一行处理耗时统计，`budget` 是一帧的时间长度 40 ms。`overrun` 统计处理时间超过 40 ms 的帧数，
它必须保持为 0，否则录音会跟不上实时。日志走 stdout/stderr，不经过 IMP 的日志设备。

## 6. 首次上板

按下面的顺序逐项确认，前一步通过再做下一步：

1. **TNPU 驱动**：`lsmod | grep tnpu`、`ls -l /dev/ingenic-npu`。开机脚本会执行 `insmod /lib/tnpu.ko`；
   本 SDK rootfs 里的 `/lib/tnpu.ko` 与 MERT 包 `tnpu_driver/tnpu.ko` 相同（驱动版本 0x020115），
   不需要另外更新。
2. **停掉占用 AI/AO 和 TNPU 的程序**：开机脚本 `/etc/init.d/rcS` 会启动 `hler_daemon`，
   运行本 sample 前先 `killall hler_daemon`（再用 `ps` 确认）。另外，SDK 的内置 AEC 和参考帧获取
   不能在同一个 AI 通道上同时打开。
3. **只录音**，确认采集链路和处理耗时：
   `./sample-Ai-MERT-AEC --mode record --frames 50 --no-wait --out /tmp/rec.pcm`
   检查 `/tmp/rec.pcm` 有 64000 字节、能正常播放，`overrun` 为 0。
4. **回声消除录音**：`./sample-Ai-MERT-AEC --play /tmp/speech.pcm --frames 100 --no-wait --out /tmp/aec.pcm`
   扬声器应播放素材，`/tmp/aec.pcm` 有 128000 字节。
5. **检查参考帧对齐**（AEC 效果不好时做）：加上 `--save-mic /tmp/mic.pcm --save-ref /tmp/ref.pcm`，
   用下面的脚本算 mic 里的回声相对参考帧的滞后时间：

   ```python
   # est_delay.py：python3 est_delay.py mic.pcm ref.pcm   （需要 numpy）
   import sys
   import numpy as np

   rate = 16000
   mic = np.fromfile(sys.argv[1], dtype=np.int16).astype(float)
   ref = np.fromfile(sys.argv[2], dtype=np.int16).astype(float)
   n = min(len(mic), len(ref), rate * 10)               # 最多取前 10 s
   mic, ref = mic[:n], ref[:n]
   nfft = 1 << (2 * n - 1).bit_length()
   c = np.fft.irfft(np.fft.rfft(mic, nfft) * np.conj(np.fft.rfft(ref, nfft)), nfft)
   c = np.concatenate((c[-(rate // 2):], c[:rate // 2 + 1]))   # 滞后量 -500 ms .. +500 ms
   d = int(np.argmax(c)) - rate // 2                     # mic[i] ~ g * ref[i - d]
   print("echo lags the reference by %.1f ms" % (d * 1000.0 / rate))
   ```

   - 结果为 `+X ms`：参考帧偏早，加 `--ref-delay-ms X`。
   - 结果为负：参考帧偏晚，`--ref-delay-ms` 帮不上忙，改用 `--ref ao`（先不带延时测一次，再按
     测得的正值设 `--ref-delay-ms`）。
   - 结果接近 0 但 AEC 仍然效果差，说明问题不在对齐上（增益、模型、扬声器与 mic 的耦合等）。

## 7. 常见问题

| 现象 | 原因和处理 |
| --- | --- |
| `/dev/ingenic-npu is not accessible` | TNPU 驱动没加载：`insmod /lib/tnpu.ko`，再 `dmesg \| tail` 看原因 |
| `model file is not readable` | 模型路径不对，用 `--model-path` 指定；模型要和 rootfs 的 libc 对应（uclibc 用 `mert/model/uclibc/`） |
| `mert_pipeline_init failed: ...` | 库本身打印了具体原因（模型不匹配、TNPU 内存不足等）。`echo "show" > /dev/ingenic-npu` 查看内存池 |
| `IMP_AI_EnableAecRefFrame failed` | 有其它程序（通常是 `hler_daemon`）占着这路 AI 或 TNPU，或 SDK 要求的调用顺序不满足；可先用 `--ref ao` |
| `reference frame is empty` | SDK 没有给出参考帧，远端按静音处理；确认扬声器在播放，或改用 `--ref ao` |
| `Audio Get Frame Data error` | 采集通道出错，程序会退出；看前后的 SDK 日志 |
| `overrun` 持续增长 | MERT 每帧处理超过 40 ms，录音跟不上实时；检查 TNPU 频率/内存池，或确认没有别的程序占用 TNPU |
| `no far-end frame within 1000 ms` | `--ref ao` 时放音线程超过 1 s 没送来数据（AO 阻塞），这一帧的参考按静音处理，对齐已不可靠；改用 `--ref sdk` |
| `N far-end frames were dropped` | `--ref ao` 时录音线程落后放音超过 2.5 s，参考帧对齐已失效；改用 `--ref sdk` |
| 输出破音 / 音量太小 | 调 `--ai-gain`（默认 31 即 +28.5 dB，与 `sample-Ai-AEC.c` 相同；其它 SDK sample 用 18～28） |
| 程序停在 `Please input any key` | 等待按键；脚本/后台运行加 `--no-wait` |
| Ctrl+C 后要等约 3 s 才退出 | 正常：关闭 AI 通道前和 `sample-Ai-AEC.c` 一样等待 3 s |

## 8. 与 `sample-Ai-AEC.c` 的差异

| `sample-Ai-AEC.c` | 本 sample |
| --- | --- |
| `IMP_AI_EnableAec`：SDK 内置 webrtc AEC | `IMP_AI_EnableAecRefFrame` + `IMP_AI_GetFrameAndRef` 取参考帧，AEC 由 MERT 完成 |
| `IMP_AI_EnableAlgo` / `IMP_AO_EnableAlgo`：webrtc NS/AGC/HPF | 不开启，避免和 MERT 的 AIANR/AGC 重复处理，也不依赖 `webrtc_profile.ini` |
| AI 设备 1 通道 0，16 kHz / 16 bit / 单声道，`frmNum=40`，`numPerFrm=640` | 相同；AO 设备 0 通道 0，`frmNum=20`，`numPerFrm=640` 也相同 |
| 音量 60、AI 增益 31、AO 增益 31 | 相同，可用参数改 |
| 固定录 400 帧 | `--frames` 可改，0 表示录到 Ctrl+C |
| 每步之前 `getchar()` | 相同，`--no-wait` 跳过（第二次等待会真正等到新的一行输入） |
| 播放文件的最后不足一帧被丢弃 | 补 0 后播放 |
| 放音线程自己配置和关闭 AO | 先使能 AO，再使能 AI 的参考帧通路（头文件对内置 AEC 的 `IMP_AI_EnableAec` 注明"应在两个通道同时使能后调用"，这里按同样的顺序做） |
| 日志用 `IMP_LOG_*` | `printf` 到 stdout/stderr，串口上一定能看到 |
| Ctrl+C 直接终止进程 | 捕获 SIGINT/SIGTERM，正常收尾后退出（退出码 0），出错时退出码 255；收尾时关闭 AI 通道前同样等待 3 s |
| 只依赖 SDK 的 `libimp.a` | 另外静态链入 `mert/` 下的 MERT 库，运行时需要 TNPU 驱动和模型 |

## 9. 主机侧自测（`hosttest/`）

`hosttest/stub_imp_mert.c` 提供假的 IMP AI/AO 和假的 MERT：假 mic 能"听到"假扬声器，所以可以
检查送给 MERT 的参考帧是否和回声对齐；同时统计 IMP/MERT 的调用顺序错误（未使能就取帧、取帧不
释放、关闭顺序不对等）。`hosttest/run.sh` 覆盖：

- `record` 模式、duplex（`--ref sdk` 和 `--ref ao`）、默认的两阶段流程；
- 参考帧对齐：参考帧偏早 37 ms 时测得 37 ms，`--ref-delay-ms 37` 后归零；`--ref ao` 测得的
  播放延迟与桩里设置的 AO 延迟一致；放音线程比第一帧 mic 晚启动时，录音线程会等第一帧参考，
  不会整体错后；
- 放音出错（文件为空）时 duplex 录音随之结束；
- 播放文件比录音短：放音结束后参考帧为静音（`--ref sdk` 和 `--ref ao` 都测）；
- SDK 每帧返回 20 ms 时的拼帧；
- Ctrl+C / SIGTERM 的收尾、`--frames 0` 的尾录、各种错误参数、MERT bypass、`PollingFrame`
  间歇失败、8 kHz、处理超时统计。

```sh
make -C hosttest                       # 用本机 gcc 编译并运行，约 10 秒
make -C hosttest SAN=address,undefined # 带 ASan/UBSan，任何报告都会让检查失败
make -C hosttest SAN=thread            # 带 TSan，发现数据竞争即失败，约 3 分钟
make -C hosttest clean
```

自测需要本机的 `gcc`、`bash`、`python3`（生成测试用的 PCM）。桩把 40 ms 的帧压缩到 8 ms 真实时间
运行。它验证的是 sample 自己的逻辑，不能代替板端测试。
