小核（RISC-V）固件工程。

产物 `riscv_fw_<SOC>_<sensor>….bin` 由 tag 打进 `tag.bin`。


怎么编译
--------
工具链：`riscv32-ingenicv0-elf-gcc` 要在 PATH 里。

板级目标，sensor 在 Makefile 中修改，或从环境变量获取：

	make PRJ009_riscv
	make PRJ008_riscv

	# 命令行覆盖
	make PRJ009_riscv SENSOR_NUM=2 SENSOR0=cv5003 SENSOR1=cv5003

`SOC` 缺省 `PRJ009`。`SENSOR_NUM`、`SENSOR0..3` 缺省取环境变量
`ZRT_ENV_SENSOR_NUM`、`ZRT_ENV_SENSOR0..3`，都没有时编 1 颗 `sc235hai`。

单目标，直接指定 sensor（目标名 = 产物名去掉 `riscv_fw_` 和 `.bin`）：

	make PRJ009_sc2356
	make PRJ009_gc2063_gc2063s1
	make PRJ009_gc2063_gc2063s1_gc2063s2_gc2063s3
	make PRJ008_sc2356

多摄目标名里第 1/2/3 摄带 `s1`/`s2`/`s3` 后缀；用 `SENSOR1..3` 变量时写不带后缀的名字。
一次 make 只编一个目标。

批量：

	./build_all_sensor.sh -h

产物在 `./out/` 顶层，中间文件在 `./out/<SOC>_<组合>/`。

清理：

	make clean             # 删 out/ 下的目标目录，保留 .bin
	make distclean         # 连 .bin 一起删
	make help


怎么使用
--------
1. 把 `./out/` 下的 `riscv_fw_*.bin` 拷到 SDK 的 `make_tag/riscv_fw/` 目录：

	cp ./out/riscv_fw_*.bin <sdk>/make_tag/riscv_fw/

2. 重新生成并烧录 `tag.bin`。


sensor 怎么选
-------------
按位次给 `SENSOR0..SENSOR3`，条数给 `SENSOR_NUM`（1~4）：

	# 单摄
	make SENSOR_NUM=1 SENSOR0=sc501ai

	# 双摄（两颗同型号）
	make SENSOR_NUM=2 SENSOR0=sc235hai SENSOR1=sc235hai

位次 0 取 `<名字>/<SOC>/<名字>.c`，位次 i≥1 取 `<名字>/<SOC>/<名字>si.c`。
名字是目录名：编 `sc235hais1.c` 写 `SENSOR1=sc235hai`。

每个 sensor 要有二次测光表 `sensor_aetable_2nd/libz_<名字><槽位>_2nd.c`，
某一代单开的放 `soc/<SOC>/sensor_aetable_2nd/`。缺表的不编。


源码目录
--------
	soc/PRJ009/                  lib/lib_isp_PRJ009.a + src/ 覆盖层
	soc/PRJ008/                  lib/lib_isp_PRJ008.a + src/ 覆盖层
	src/sensors/<名字>/<SOC>/    sensor 驱动
	src/sensors/sensor_common.c  公共实现
	sensor_aetable_2nd/          二次测光表


命名规则
--------
默认使用 RT-Thread 风格命名，全局变量 `g_` + 驼峰。
