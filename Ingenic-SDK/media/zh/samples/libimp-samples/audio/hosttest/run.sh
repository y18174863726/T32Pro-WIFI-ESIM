#!/bin/bash
#
# 主机侧自测：用 stub_imp_mert.c 的桩在 PC 上跑 ../sample-Ai-MERT-AEC.c 的各条路径。
# 用法：./run.sh <sample-host 可执行文件> <临时目录>  （通常通过本目录的 make 调用）
#
# Host-side self test: runs the sample against the stub IMP/MERT implementation.
# Usage: ./run.sh <host binary> <scratch dir>

set -u

BIN=$(readlink -f "$1")
WORK=$2
mkdir -p "$WORK" || exit 2
cd "$WORK" || exit 2

FRAME_BYTES=1280 # 640 samples * 2
# 桩中一帧的真实时长：默认 8 ms（比实时快 5 倍）。消毒器构建跟不上这个速度时，用环境变量
# STUB_FRAME_US 放慢（例如 200000），下面与时间有关的期望值随之换算。
FRAME_US_REAL=${STUB_FRAME_US:-8000}
passes=0
fails=0

ok()
{
	passes=$((passes + 1))
	echo "  PASS: $1"
}

bad()
{
	fails=$((fails + 1))
	echo "  FAIL: $1"
}

# expect <描述> <期望值> <实际值>
expect()
{
	if [ "$2" = "$3" ]; then
		ok "$1 ($3)"
	else
		bad "$1: expected '$2', got '$3'"
	fi
}

# expect_range <描述> <最小值> <最大值> <实际值>
expect_range()
{
	if [ "$4" -ge "$2" ] && [ "$4" -le "$3" ]; then
		ok "$1 ($4)"
	else
		bad "$1: expected $2..$3, got '$4'"
	fi
}

# rep <key>：取 report.txt 中任意位置的 key=value（找不到返回 NA）
rep()
{
	local value
	value=$(tr ' ' '\n' < report.txt | sed -n "s/^$1=//p" | head -1)
	echo "${value:-NA}"
}

# in_range <value> <center> <tolerance>（浮点；空值/NA 视为不满足）
in_range()
{
	[ -n "$1" ] && [ "$1" != "NA" ] &&
		awk -v v="$1" -v c="$2" -v t="$3" 'BEGIN { d = v - c; if (d < 0) d = -d; exit !(d <= t) }'
}

# run [环境变量=值 ...] -- <sample 参数...>
run()
{
	local env_vars=()
	while [ "$1" != "--" ]; do
		env_vars+=("$1")
		shift
	done
	shift
	: > report.txt
	env "${env_vars[@]}" STUB_REPORT=report.txt "$BIN" "$@" > run.log 2>&1 < /dev/null
	RC=$?
}

fsize()
{
	stat -c %s "$1" 2>/dev/null || echo -1
}

frames_of()
{
	echo $(( $(fsize "$1") / FRAME_BYTES ))
}

# 播放素材：60 帧（2.4 s）白噪声，0.8 s 有声 / 0.8 s 安静交替。
# 种子与桩里的近端信号不同，避免参考帧和近端信号自己相关。
python3 - "$FRAME_BYTES" <<'EOF'
import struct, sys
frame_bytes = int(sys.argv[1])
samples = bytearray()
n = 0
while len(samples) < 400 * frame_bytes:
    on = (n // 12800) % 2 == 0
    amp = 9000 if on else 100
    x = (n * 2654435761 + 987654321) & 0xFFFFFFFF
    x = ((x ^ (x >> 13)) * 0x5bd1e995) & 0xFFFFFFFF
    x ^= x >> 15
    value = (x % 20001) - 10000
    samples += struct.pack("<h", value * amp // 10000)
    n += 1
open("play.pcm", "wb").write(samples[:60 * frame_bytes])
open("long.pcm", "wb").write(samples)
EOF
: > empty.pcm
head -c $((20 * FRAME_BYTES)) play.pcm > short.pcm
# 桩只检查模型文件是否可读；sample 默认在当前目录找 ./model.mgk
printf "FAKE-MODEL-FOR-HOSTTEST\n" > model.mgk

echo "== 1. record 模式"
run -- --mode record --frames 50 --no-wait --out rec.pcm --save-mic mic.pcm
expect "record: exit code" 0 "$RC"
expect "record: output frames" 50 "$(frames_of rec.pcm)"
expect "record: mic dump frames" 50 "$(frames_of mic.pcm)"
expect "record: MERT record calls" 50 "$(rep process_record)"
expect "record: no duplex calls" 0 "$(rep process_duplex)"
expect "record: MERT released" 1 "$(rep mert_destroyed)"
expect "record: no AO traffic" 0 "$(rep ao_frames)"
expect "record: no IMP misuse" 0 "$(rep imp_violations)"
if cmp -s rec.pcm mic.pcm; then ok "record: output equals mic dump (stub passes audio through)"; else bad "record: output differs from mic dump"; fi
if grep -q "overrun 0/25" run.log; then ok "record: per-second statistics printed"; else bad "record: no per-second statistics"; fi

echo "== 2. duplex，参考帧来自 IMP_AI_GetFrameAndRef"
run -- --play play.pcm --frames 60 --no-wait --out aec.pcm --save-mic mic.pcm --save-ref ref.pcm
expect "duplex/sdk: exit code" 0 "$RC"
expect "duplex/sdk: output frames" 60 "$(frames_of aec.pcm)"
expect "duplex/sdk: mic dump frames" 60 "$(frames_of mic.pcm)"
expect "duplex/sdk: ref dump frames" 60 "$(frames_of ref.pcm)"
expect "duplex/sdk: MERT duplex calls" 60 "$(rep process_duplex)"
expect "duplex/sdk: AO frames" 60 "$(rep ao_frames)"
expect "duplex/sdk: no IMP misuse" 0 "$(rep imp_violations)"
expect "duplex/sdk: get == release" "$(rep get)" "$(rep release)"
if in_range "$(rep lag_mean_ms)" 0 2.5; then ok "duplex/sdk: reference aligned with echo (lag $(rep lag_mean_ms) ms)"; else bad "duplex/sdk: lag $(rep lag_mean_ms) ms"; fi
if in_range "$(rep residual)" 0 0.8; then ok "duplex/sdk: echo cancelled (residual $(rep residual))"; else bad "duplex/sdk: residual $(rep residual)"; fi
if [ "$(rep lag_n)" -gt 20 ]; then ok "duplex/sdk: lag measured on $(rep lag_n) frames"; else bad "duplex/sdk: lag measured on only $(rep lag_n) frames"; fi
if cmp -s aec.pcm mic.pcm; then bad "duplex/sdk: output identical to mic"; else ok "duplex/sdk: output differs from mic"; fi

echo "== 3. 参考帧比回声早 37 ms，用 --ref-delay-ms 补偿"
run STUB_SDK_REF_ERR_MS=-37 -- --play play.pcm --frames 60 --no-wait --out aec37.pcm
if in_range "$(rep lag_mean_ms)" 37 4; then ok "reference 37 ms early: measured lag $(rep lag_mean_ms) ms"; else bad "reference 37 ms early: lag $(rep lag_mean_ms) ms"; fi
if in_range "$(rep residual)" 1 1.5; then ok "reference 37 ms early: echo not cancelled (residual $(rep residual))"; else bad "reference 37 ms early: residual $(rep residual), expected > 1"; fi
run STUB_SDK_REF_ERR_MS=-37 -- --play play.pcm --frames 60 --no-wait --ref-delay-ms 37 --out aec37c.pcm
if in_range "$(rep lag_mean_ms)" 0 4; then ok "--ref-delay-ms 37: lag $(rep lag_mean_ms) ms"; else bad "--ref-delay-ms 37: lag $(rep lag_mean_ms) ms"; fi
if in_range "$(rep residual)" 0 0.8; then ok "--ref-delay-ms 37: echo cancelled (residual $(rep residual))"; else bad "--ref-delay-ms 37: residual $(rep residual)"; fi

echo "== 4. --ref ao：参考帧取自送往 AO 的数据"
run -- --ref ao --play play.pcm --frames 60 --no-wait --out aecao.pcm
expect "ref ao: exit code" 0 "$RC"
expect "ref ao: output frames" 60 "$(frames_of aecao.pcm)"
expect "ref ao: no IMP misuse" 0 "$(rep imp_violations)"
expect "ref ao: no SDK reference path" 0 "$(grep -c EnableAecRefFrame report.txt)"
L0=$(awk -v v="$(rep lag_mean_ms)" 'BEGIN { printf "%d", (v >= 0 ? v + 0.5 : v - 0.5) }')
# 预期：AO 延迟 2 帧（80 ms）+ 5 ms
if in_range "$(rep lag_mean_ms)" 85 8; then ok "ref ao: playback latency measured $(rep lag_mean_ms) ms (expected ~85 ms)"; else bad "ref ao: latency $(rep lag_mean_ms) ms, expected ~85 ms"; fi
if in_range "$(rep lag_std_ms)" 0 2.5; then ok "ref ao: latency is stable (std $(rep lag_std_ms) ms)"; else bad "ref ao: latency jitter $(rep lag_std_ms) ms"; fi
# 录音结束时 AO 里还剩约 2 帧（AO 延迟）没播完，会被 ClearChnBuf 丢掉
expect_range "ref ao: playback kept up with the recording" 56 60 "$(rep ao_played)"
if in_range "$(rep residual)" 1 1.5; then ok "ref ao without delay: echo not cancelled (residual $(rep residual))"; else bad "ref ao without delay: residual $(rep residual), expected > 1"; fi
run -- --ref ao --play play.pcm --frames 60 --no-wait --ref-delay-ms "$L0" --out aecaoc.pcm
if in_range "$(rep lag_mean_ms)" 0 4; then ok "ref ao with --ref-delay-ms $L0: lag $(rep lag_mean_ms) ms"; else bad "ref ao with --ref-delay-ms $L0: lag $(rep lag_mean_ms) ms"; fi
if in_range "$(rep residual)" 0 0.8; then ok "ref ao with --ref-delay-ms $L0: echo cancelled (residual $(rep residual))"; else bad "ref ao with --ref-delay-ms $L0: residual $(rep residual)"; fi

# 放音线程比第一帧 mic 晚启动 2 帧：录音线程要等第一帧参考，否则参考帧整体错后且没有报错。
# AO 延迟设为 0，预期滞后 = 2 帧 + 5 ms 声学延迟。
run STUB_AO_LATENCY_FRAMES=0 STUB_PLAY_START_FRAMES=2 -- --ref ao --play play.pcm --frames 60 --no-wait --out aeclate.pcm
expect "ref ao, late playback start: exit code" 0 "$RC"
expect "ref ao, late playback start: output frames" 60 "$(frames_of aeclate.pcm)"
expect "ref ao, late playback start: MERT duplex calls" 60 "$(rep process_duplex)"
expect "ref ao, late playback start: no IMP misuse" 0 "$(rep imp_violations)"
if in_range "$(rep lag_mean_ms)" 85 4; then ok "ref ao, late playback start: lag $(rep lag_mean_ms) ms (expected ~85)"; else bad "ref ao, late playback start: lag $(rep lag_mean_ms) ms, expected ~85"; fi
if in_range "$(rep lag_std_ms)" 0 2.5; then ok "ref ao, late playback start: lag is stable (std $(rep lag_std_ms) ms)"; else bad "ref ao, late playback start: lag jitter $(rep lag_std_ms) ms"; fi
if grep -q "no far-end frame within" run.log; then bad "ref ao, late playback start: timed out waiting for the far-end frame"; else ok "ref ao, late playback start: no wait timeout"; fi
run STUB_AO_LATENCY_FRAMES=0 STUB_PLAY_START_FRAMES=2 -- --ref ao --play play.pcm --frames 60 --no-wait --ref-delay-ms 85 --out aeclatec.pcm
if in_range "$(rep lag_mean_ms)" 0 4; then ok "ref ao, late playback start, --ref-delay-ms 85: lag $(rep lag_mean_ms) ms"; else bad "ref ao, late playback start, --ref-delay-ms 85: lag $(rep lag_mean_ms) ms"; fi
if in_range "$(rep residual)" 0 0.8; then ok "ref ao, late playback start, --ref-delay-ms 85: echo cancelled (residual $(rep residual))"; else bad "ref ao, late playback start, --ref-delay-ms 85: residual $(rep residual)"; fi

echo "== 5. SDK 每帧返回 20 ms（640 字节）"
run STUB_SDK_FRAME_BYTES=640 -- --play play.pcm --frames 40 --no-wait --out aec20.pcm --save-ref ref20.pcm
expect "20 ms SDK frames: exit code" 0 "$RC"
expect "20 ms SDK frames: output frames" 40 "$(frames_of aec20.pcm)"
expect "20 ms SDK frames: ref dump frames" 40 "$(frames_of ref20.pcm)"
expect "20 ms SDK frames: MERT duplex calls" 40 "$(rep process_duplex)"
expect "20 ms SDK frames: no IMP misuse" 0 "$(rep imp_violations)"
if in_range "$(rep lag_mean_ms)" 0 3; then ok "20 ms SDK frames: lag $(rep lag_mean_ms) ms"; else bad "20 ms SDK frames: lag $(rep lag_mean_ms) ms"; fi
if in_range "$(rep residual)" 0 0.8; then ok "20 ms SDK frames: echo cancelled (residual $(rep residual))"; else bad "20 ms SDK frames: residual $(rep residual)"; fi

echo "== 6. 默认流程：先录播放素材，再做 AEC 录音（与 sample-Ai-AEC.c 相同）"
rm -f test_for_play.pcm test_aec_record.pcm
run -- --frames 40 --no-wait
expect "two phases: exit code" 0 "$RC"
expect "two phases: play source frames" 40 "$(frames_of test_for_play.pcm)"
expect "two phases: AEC output frames" 40 "$(frames_of test_aec_record.pcm)"
expect "two phases: MERT duplex calls" 40 "$(rep process_duplex)"
expect "two phases: AO frames" 40 "$(rep ao_frames)"
expect "two phases: no IMP misuse" 0 "$(rep imp_violations)"
expect "two phases: MERT released" 1 "$(rep mert_destroyed)"
rm -f test_for_play.pcm test_aec_record.pcm
run -- --frames 10
expect "two phases without --no-wait (stdin at EOF): exit code" 0 "$RC"
expect "two phases: play source frames" 10 "$(frames_of test_for_play.pcm)"
expect "two phases: AEC output frames" 10 "$(frames_of test_aec_record.pcm)"
expect "two phases: no IMP misuse" 0 "$(rep imp_violations)"

echo "== 7. Ctrl+C"
# run_bg / stop_bg：后台直接运行 sample，$! 就是 sample 自己的 PID
run_bg()
{
	: > report.txt
	STUB_REPORT=report.txt "$BIN" "$@" > run.log 2>&1 < /dev/null &
	RUN_PID=$!
}

stop_bg()
{
	kill -"$1" "$RUN_PID"
	wait "$RUN_PID"
	RC=$?
}

run_bg --frames 0 --play long.pcm --no-wait --out ctrlc.pcm
stop_us=1500000 # 录 1.5 s 后发 Ctrl+C；按 FRAME_US_REAL 换算，期望录到 stop_us/FRAME_US_REAL 帧左右
sleep 1.5
stop_bg INT
expect "Ctrl+C: exit code" 0 "$RC"
if grep -q "Stopped by user" run.log; then ok "Ctrl+C: reported"; else bad "Ctrl+C: not reported"; fi
expect_range "Ctrl+C: frames before stop" $((stop_us / FRAME_US_REAL / 2)) \
    $((stop_us / FRAME_US_REAL + stop_us / FRAME_US_REAL / 4 + 2)) "$(frames_of ctrlc.pcm)"
expect "Ctrl+C: no IMP misuse" 0 "$(rep imp_violations)"
expect "Ctrl+C: get == release" "$(rep get)" "$(rep release)"
expect "Ctrl+C: MERT released" 1 "$(rep mert_destroyed)"
run_bg --frames 0 --play long.pcm --no-wait --ref ao --out ctrlc2.pcm
sleep 1.0
stop_bg TERM
expect "SIGTERM (ref ao): exit code" 0 "$RC"
expect "SIGTERM (ref ao): no IMP misuse" 0 "$(rep imp_violations)"
expect "SIGTERM (ref ao): get == release" "$(rep get)" "$(rep release)"
expect "SIGTERM (ref ao): MERT released" 1 "$(rep mert_destroyed)"

echo "== 8. --frames 0：放音结束后再录 1 s"
run -- --frames 0 --play short.pcm --no-wait --out tail.pcm
expect "frames 0: exit code" 0 "$RC"
# 尾录时长是真实时间 1 s；桩把一帧压缩到 FRAME_US_REAL，所以尾录帧数不是 25
tail_frames=$((1000 * 1000 / FRAME_US_REAL))
expect_range "frames 0: 20 frames played + ${tail_frames} frame tail" $((20 + tail_frames)) $((28 + tail_frames)) "$(frames_of tail.pcm)"
expect "frames 0: no IMP misuse" 0 "$(rep imp_violations)"

echo "== 9. 错误路径"
run -- --frames 0 --no-wait
expect "--frames 0 without --play: exit code" 255 "$RC"
run -- --play missing.pcm --no-wait
expect "missing play file: exit code" 255 "$RC"
expect "missing play file: no IMP calls" 0 "$(rep imp_calls)"
run -- --play empty.pcm --no-wait --frames 20 --out emptyout.pcm
expect "empty play file: exit code" 255 "$RC"
expect "empty play file: no IMP misuse" 0 "$(rep imp_violations)"
expect "empty play file: MERT released" 1 "$(rep mert_destroyed)"
# 放音出错后 duplex 录音随之结束，不会把 --frames 录满
expect_range "empty play file: recording stops with the failed playback" 0 2 "$(frames_of emptyout.pcm)"
run -- --model-path /nonexistent/model.mgk --no-wait --mode record
expect "missing model: exit code" 255 "$RC"
expect "missing model: no IMP calls" 0 "$(rep imp_calls)"
run STUB_MERT_VERSION=9.9.9 -- --no-wait --mode record
expect "MERT version mismatch: exit code" 255 "$RC"
expect "MERT version mismatch: no IMP calls" 0 "$(rep imp_calls)"
run -- --bogus-option
expect "unknown option: exit code" 255 "$RC"
if grep -q "usage:" run.log; then ok "unknown option: usage printed"; else bad "unknown option: no usage"; fi
run -- --play
expect "dangling option value: exit code" 255 "$RC"
run -- --sample-rate 44100 --no-wait
expect "bad sample rate: exit code" 255 "$RC"
run -- --help
expect "--help: exit code" 0 "$RC"
if grep -q -- "--ref-delay-ms" run.log; then ok "--help: lists options"; else bad "--help: incomplete"; fi

echo "== 10. MERT bypass（--model-path \"\"）"
run -- --model-path "" --play play.pcm --frames 20 --no-wait --out bypass.pcm
expect "bypass: exit code" 0 "$RC"
expect "bypass: output frames" 20 "$(frames_of bypass.pcm)"
expect "bypass: MERT duplex calls" 20 "$(rep process_duplex)"
expect "bypass: no IMP misuse" 0 "$(rep imp_violations)"
if grep -q "model_path=(bypass)" run.log; then ok "bypass: reported"; else bad "bypass: not reported"; fi

echo "== 11. PollingFrame 间歇失败"
run STUB_POLL_FAIL_EVERY=3 -- --play play.pcm --frames 30 --no-wait --out poll.pcm
expect "poll failures: exit code" 0 "$RC"
expect "poll failures: output frames" 30 "$(frames_of poll.pcm)"
if [ "$(rep poll_fail)" -gt 0 ]; then ok "poll failures: $(rep poll_fail) injected and tolerated"; else bad "poll failures: none injected"; fi
expect "poll failures: no IMP misuse" 0 "$(rep imp_violations)"

echo "== 12. 8 kHz"
run -- --sample-rate 8000 --mode record --frames 30 --no-wait --out rec8k.pcm
expect "8 kHz: exit code" 0 "$RC"
expect "8 kHz: output bytes (30 x 640)" $((30 * 640)) "$(fsize rec8k.pcm)"
expect "8 kHz: MERT record calls" 30 "$(rep process_record)"
expect "8 kHz: no IMP misuse" 0 "$(rep imp_violations)"

echo "== 13. 处理耗时超过帧长时统计 overrun"
run STUB_PROCESS_US=60000 -- --mode record --frames 6 --no-wait --out slow.pcm
expect "slow processing: exit code" 0 "$RC"
expect "slow processing: output frames" 6 "$(frames_of slow.pcm)"
if grep -Eq "overrun [1-9][0-9]* of 6 frames" run.log; then ok "slow processing: overrun counted"; else bad "slow processing: overrun not counted"; fi

echo "== 14. 播放文件比录音短：录满 --frames，参考帧后段为静音"
run -- --play short.pcm --frames 40 --no-wait --out mix.pcm --save-ref mixref.pcm
expect "short play file: exit code" 0 "$RC"
expect "short play file: output frames" 40 "$(frames_of mix.pcm)"
expect "short play file: MERT duplex calls" 40 "$(rep process_duplex)"
expect "short play file: no IMP misuse" 0 "$(rep imp_violations)"
tail_bytes=$(tail -c $((8 * FRAME_BYTES)) mixref.pcm | tr -d '\0' | wc -c)
expect "short play file: reference is silent after playback" 0 "$tail_bytes"

# --ref ao 同样的情形：放音线程先于录音线程收尾（FlushChnBuf 期间参考队列为空），录音线程
# 等到放音线程结束的通知后取到静音，不能出现等待超时
run -- --ref ao --play short.pcm --frames 40 --no-wait --out mixao.pcm --save-ref mixaoref.pcm
expect "short play file (ref ao): exit code" 0 "$RC"
expect "short play file (ref ao): output frames" 40 "$(frames_of mixao.pcm)"
expect "short play file (ref ao): MERT duplex calls" 40 "$(rep process_duplex)"
expect "short play file (ref ao): no IMP misuse" 0 "$(rep imp_violations)"
if grep -q "no far-end frame within" run.log; then bad "short play file (ref ao): timed out waiting for the far-end frame"; else ok "short play file (ref ao): no wait timeout"; fi
tail_bytes=$(tail -c $((8 * FRAME_BYTES)) mixaoref.pcm | tr -d '\0' | wc -c)
expect "short play file (ref ao): reference is silent after playback" 0 "$tail_bytes"
run -- --ref ao --play short.pcm --frames 0 --no-wait --out tailao.pcm
expect "short play file (ref ao), --frames 0: exit code" 0 "$RC"
expect_range "short play file (ref ao), --frames 0: 20 frames played + ${tail_frames} frame tail" \
    $((20 + tail_frames)) $((28 + tail_frames)) "$(frames_of tailao.pcm)"

echo "== 15. record 模式忽略 duplex 专用参数"
run -- --mode record --frames 10 --no-wait --play play.pcm --ref ao --save-ref ref_ignored.pcm --out rec2.pcm
expect "record with duplex options: exit code" 0 "$RC"
expect "record with duplex options: no AO traffic" 0 "$(rep ao_frames)"
if grep -q "ignored in record mode" run.log; then ok "record with duplex options: warning printed"; else bad "record with duplex options: no warning"; fi

echo
echo "hosttest: $passes passed, $fails failed"
[ "$fails" -eq 0 ]
