# CHANGELOG

## 0.2.0-gamma - PRJ009

### Platform Package

- Package platform: PRJ009
- Frame size: 40 ms at 16 kHz (16K chip frame 640, 8K chip frame 320)
- MIPS toolchain variant: 540
- Default runtime libc: uclibc
- TNPU driver version: 0x020115
- External runtime: Magik Toolkit v3.2-0702 / InferenceKit
- Uranus Core version: 0.0.8
- Uranus op lib version: 260908
- Git commit: cf1470c
- Build time: 20261104-10:29:43
- Release date: 20261104

### Platform Assets

- `lib/<libc>/libmert.{a,so}`: MERT algorithm library only
- `lib/<libc>/liburanus_*.{a,so}` and `libaie.{a,so}`: separate Uranus runtime libraries
- Shared sample `DT_NEEDED`: `libmert.so`, `liburanus_core.so`, `liburanus_tensor.so`, `libaie.so`
- Static sample: links MERT and Uranus/AIE static archives; no `libmert.so` runtime dependency
- Model directory: model_zoo/PRJ009 (empty in this package; models are added by the customer)
- TNPU driver source: tnpu_driver

### Temporary External Runtime

- 本次临时统一改用 Magik Toolkit v3.2-0702 InferenceKit 的 external 库。
- 包内 Uranus/AIE 静态库和动态库均复制自该目录；`libmert.{a,so}` 仍只包含 MERT 自身对象。
- 本次不更新板端 `tnpu.ko`，包内 `tnpu_driver/` 保持原发布内容。
- 项目版本使用 Uranus Core 0.0.8；仓库现有版本为 0.0.9，后续恢复仓库版本时需要重新回归。
- 本次仅替换项目/平台名称；算法功能、对外 API、`libmert.{a,so}` 文件名和 `mert_*` 符号均保持不变。

### Changes

1. 恢复 `libmert` 与 Uranus 库分离：`libmert.{a,so}` 只包含 MERT 自身对象，Uranus core/tensor/aie 作为独立库发布；shared sample 显式链接独立动态库，static sample 显式链接独立静态库。
2. shared sample 使用包内相对 `RPATH`：`$ORIGIN/../../lib/<libc>`，不再依赖构建机绝对路径。
3. 修复 AGC 固定数字增益路径：`legacy fixed-digital` 改为 MERT 内部整数定点实现，按 `gain_db` 生成 Q16 增益系数并乘到最终 int16 PCM 输出帧，再按 `target_dbfs` 限幅；`adaptive-digital` 仍使用原有自适应算法。
4. 修复 0.1.x legacy API 兼容问题：`mert_aec_create(..., NULL, ...)` 和空字符串 `""` 按 AEC/AIANR bypass 处理，可只保留 AGC。
5. 继承 0.2.0-gamma 的 FASTAI 预留内存加载、MXU2 AEC SIMD 和最终 int16 PCM 帧 AGC 作用位置等特性。
6. 本包不包含 model_zoo 模型文件，`model_zoo/PRJ009/{glibc,uclibc}/` 保留为空目录，由用户按目标 libc 自行添加 16K 模型。

### Packaged Files
- Makefile: 5713 bytes, sha256=4c7eeacb375df2ab259e24d7b984dfdd9db049928baf684bce2267eb1a62ebb4
- README.md: 5188 bytes, sha256=c53f3ab2fb87ae6d96b4246497849000cd324643a02c38109ac18e2a768472d9
- bin/glibc/shared_sample_aec_compat_glibc: 15496 bytes, sha256=475fe23d0dd82a14889b99950bb54fc9922b7444f7ee00280a4173306e4caac6
- bin/glibc/shared_sample_aec_glibc: 20108 bytes, sha256=714d20143da9ad58c109d2022e1f891f6022ca7845ad842ad415e749127cd6d5
- bin/glibc/static_sample_aec_compat_glibc: 153220 bytes, sha256=8c390139e8727b716ed5de264f764ee126422b809472875b7c9c7099c38756e0
- bin/glibc/static_sample_aec_glibc: 155708 bytes, sha256=147ffe3cfd11e1d9a88ea25f04501d0e687e020929b058ae6ddde352f5b880cf
- bin/uclibc/shared_sample_aec_compat_uclibc: 11696 bytes, sha256=1655c206be2703e2529682a5142f3fc0c7d14dc8854e3880b06381e058de190d
- bin/uclibc/shared_sample_aec_uclibc: 14620 bytes, sha256=433b3c482d39e4ed94c9f883fef383c231c9af5dd7d103caf1eb3d678dd6ec86
- bin/uclibc/static_sample_aec_compat_uclibc: 147040 bytes, sha256=c657d5e1216bfbbedb64faf209ba6e60c73c00f1928936df85f35048e29dd5cd
- bin/uclibc/static_sample_aec_uclibc: 149576 bytes, sha256=ab1b3cefd2d7bc5812c8d43314de9d62d6586761f57f6a075fd6b7ad3842e3de
- docs/MERT降噪回声消除算法_API参考_0.1.x.md: 7718 bytes, sha256=e7f267043629eb2be92a9402e2a873942eedd97d72d8e6db3202250e246350be
- docs/MERT降噪回声消除算法_API参考_0.2.x.md: 17684 bytes, sha256=0a4bd8560394d68ed95141eeed943b951d7611faadeb3d3f77cab1a8c847d864
- docs/Mert-PRJ009-测试报告-V0.2.1.docx: 107232 bytes, sha256=2457f5c3ad2343287558a2dcd2f4e02d269db86992a4238176d9c1c92e9ae34f
- include/mert.h: 2523 bytes, sha256=20491599055674d254e1635898282314400f3d87341d340075ba5d23a19faed3
- include/mert_aec_api.h: 1384 bytes, sha256=fbaf3cf321e1cf5abf3635a1e2923053e8b707b94fb31c51f6044b8504148a05
- include/mert_config.h: 2552 bytes, sha256=125d6a6dab55610b553629ba68800e2dfc5147c5c7578fa1f088f2f6da3d8dc9
- include/version.h: 886 bytes, sha256=5478b89e6a820932c368fb1e54442be24a711d2e06d6aa9f64948626106017ec
- lib/glibc/libaie.a: 12386 bytes, sha256=19c40628181535cfee237983df8aa2adaf101103a8a58dfd2e068bb19a09a264
- lib/glibc/libaie.so: 15208 bytes, sha256=5f25f8e62ad252da7a6795ed238a445730dae8610deabcf2c0b5418844491367
- lib/glibc/libmert.a: 111334 bytes, sha256=e414dd0a6c2f896d249a9dd3799aee7764e96f489f06bb4d5a2203efd2db9046
- lib/glibc/libmert.so: 93672 bytes, sha256=4a6b412082d210ed980680f33df7062df7ce0082cf1a9c914cdc9d2fd33a5dc6
- lib/glibc/liburanus_core.a: 262168 bytes, sha256=a0b27fe08e42876bcc7af41a10bbe69f4d7ad81ac7e405cc6988e52b3be62b7a
- lib/glibc/liburanus_core.so: 48784 bytes, sha256=8171e754143e1e7456f6d01f47f4ee8983b3df5ab6168ce18b94fafa3033c3fc
- lib/glibc/liburanus_extend.a: 195986 bytes, sha256=0cede9c76085e3b67c65104aa4e6016e630381d19e33ea00c8917d509ce863bd
- lib/glibc/liburanus_extend.so: 188624 bytes, sha256=a145c02b38d9ff3de1e3ab3ef77af525d00a19bfe97ee326afeaa5837fd16e18
- lib/glibc/liburanus_rawdet.a: 32386 bytes, sha256=de640877bfdac73a856dfdf0e82e6aa55b22e225afc0c9ffa33f293384749182
- lib/glibc/liburanus_rawdet.so: 35408 bytes, sha256=3463d733d4c7599b75b3a0b9289e83ae548becad24b55d5f5529cab0474461f8
- lib/glibc/liburanus_tensor.a: 89510 bytes, sha256=6475090908e63a5bceeaaceabb94328a983999084537eb127d272e40d86db88d
- lib/glibc/liburanus_tensor.so: 64300 bytes, sha256=9c3784e08b5736e4c4441dc59ad9f6f272b8cc173b9ecdd84d27a3e817765042
- lib/uclibc/libaie.a: 12386 bytes, sha256=19c40628181535cfee237983df8aa2adaf101103a8a58dfd2e068bb19a09a264
- lib/uclibc/libaie.so: 13968 bytes, sha256=3e931d94cc2894436d41d952326b1444bf95a7cf06baf30dde907094638c237f
- lib/uclibc/libmert.a: 111382 bytes, sha256=2a0745c6e5e1e7097b3641a30a8d3ba249c7d363efd9f3b090478d664ca0b123
- lib/uclibc/libmert.so: 92296 bytes, sha256=da693c18a85a9744e35cc77d7d456283fff5a04fefc106d079cf48abba314ce2
- lib/uclibc/liburanus_core.a: 264656 bytes, sha256=f9de2bd093c7f8290587a2dfcecea4d695e7171bc2e47cd9e88526396e3a1fe8
- lib/uclibc/liburanus_core.so: 44820 bytes, sha256=23c61e9bd4baf3b770d27279b4327e8dbd91e5b1e02ddb2358a45ca28c8ae026
- lib/uclibc/liburanus_extend.a: 196058 bytes, sha256=d8653274091d22906942c5e05f398ef3f5226728a2b7f7b17e947c4bc6848325
- lib/uclibc/liburanus_extend.so: 189600 bytes, sha256=70fdb972ec5e3fea87bd3ef4e3960e76b94879d5ef06477f5eadea2e08e8da84
- lib/uclibc/liburanus_rawdet.a: 32386 bytes, sha256=0ddb766dc234b20e4f93b325692cd0f477b50d62cf3b42be829a2eb932b30da0
- lib/uclibc/liburanus_rawdet.so: 34292 bytes, sha256=5e73c90222764f20b8849843319da74c388b029a18940628b39c7412ff9b591f
- lib/uclibc/liburanus_tensor.a: 89718 bytes, sha256=2d9459ad7db62852501a12f7adbbff24c245d261ec4903429d273e1a64907e75
- lib/uclibc/liburanus_tensor.so: 59116 bytes, sha256=648151851dd733f389c6f5bc8368726e9a337e5996cc70af2813a7e0ea0767e6
- sample/compat/sample_aec.c: 7500 bytes, sha256=f4fc33119c0b98465afe1a031590dff7683a31b3df81a48f860161fa950d09cf
- sample/new/sample_aec.c: 14310 bytes, sha256=0c8f8981f08434f90220890e1d0763660048b3c71ec58830e2211cb4ee25d1a7
- tnpu_driver/Makefile: 464 bytes, sha256=08d00fa11fc4bfc541ae928383db2e7949ef579bea7368e1321bd7744b8a6baf
- tnpu_driver/perf_tools/tnpu_perf_dump.py: 5104 bytes, sha256=c72ed3220902d0a1d6fe1de3b95510edf561b04bb1e84ef13e0340aa8d9290a5
- tnpu_driver/readme.txt: 7895 bytes, sha256=9630952f8f2ad3dfba1b94f84352353bcc9129b1fbb090626d61c8c1f28e7bd6
- tnpu_driver/tnpu_boot_code.h: 5496 bytes, sha256=a9f97a3acf8111c2da74339594e54b053fcb4719c9306e23325f6ddefa6cc5aa
- tnpu_driver/tnpu_core.c: 74713 bytes, sha256=056196311b01a32151b7803e79964f5af6930cee800b945be56de3365755cbfb
- tnpu_driver/tnpu_drv.c: 12664 bytes, sha256=af0827e31e4bf8153f09e51790471e47e7afd0c6529f03ec4cb1d81d367c5b48
- tnpu_driver/tnpu_drv.h: 4075 bytes, sha256=393381b43dba90303f2bc206bfb9bc11555c4df5554060376efd754e79382baa
- tnpu_driver/tnpu_ioctl.h: 3647 bytes, sha256=85ed7eebac4a545492d03436984dae70bbe1d1b8e9c6c4065756972ff7ccf065
- tnpu_driver/tnpu_mem_bo.c: 36519 bytes, sha256=ffd633f8c421231b3630f4a5a8eda0d69422b4cf1a6d20628cd2d8b4d66c2ffb
- tnpu_driver/tnpu_register.h: 8817 bytes, sha256=f5c0ff01178c5241aa0d850cf9d2267b9e57ec235317b0f2dc4cb58f70596f97
