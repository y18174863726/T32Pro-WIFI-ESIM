# CHANGELOG

## 0.2.0-gamma - PRJ007

### Platform Package

- Package platform: PRJ007
- Frame size: 40 ms at 16 kHz (16K chip frame 640, 8K chip frame 320)
- MIPS toolchain variant: 540
- Default runtime libc: glibc
- TNPU driver version: 0x010216
- External runtime: Magik Toolkit v3.2-0702 / InferenceKit
- Uranus Core version: 0.0.7
- Uranus op lib version: 260820
- Git commit: cf1470c
- Build time: 20261104-10:29:39
- Release date: 20261104

### Platform Assets

- `lib/<libc>/libmert.{a,so}`: MERT algorithm library only
- `lib/<libc>/liburanus_*.{a,so}` and `libaie.{a,so}`: separate Uranus runtime libraries
- Shared sample `DT_NEEDED`: `libmert.so`, `liburanus_core.so`, `liburanus_tensor.so`, `libaie.so`
- Static sample: links MERT and Uranus/AIE static archives; no `libmert.so` runtime dependency
- Model directory: model_zoo/PRJ007 (empty in this package; models are added by the customer)
- TNPU driver source: tnpu_driver

### Temporary External Runtime

- 本次临时统一改用 Magik Toolkit v3.2-0702 InferenceKit 的 external 库。
- 包内 Uranus/AIE 静态库和动态库均复制自该目录；`libmert.{a,so}` 仍只包含 MERT 自身对象。
- 本次不更新板端 `tnpu.ko`，包内 `tnpu_driver/` 保持原发布内容。
- Uranus Core 0.0.7 与仓库现有版本一致。
- 本次仅替换项目/平台名称；算法功能、对外 API、`libmert.{a,so}` 文件名和 `mert_*` 符号均保持不变。

### Changes

1. 恢复 `libmert` 与 Uranus 库分离：`libmert.{a,so}` 只包含 MERT 自身对象，Uranus core/tensor/aie 作为独立库发布；shared sample 显式链接独立动态库，static sample 显式链接独立静态库。
2. shared sample 使用包内相对 `RPATH`：`$ORIGIN/../../lib/<libc>`，不再依赖构建机绝对路径。
3. 修复 AGC 固定数字增益路径：`legacy fixed-digital` 改为 MERT 内部整数定点实现，按 `gain_db` 生成 Q16 增益系数并乘到最终 int16 PCM 输出帧，再按 `target_dbfs` 限幅；`adaptive-digital` 仍使用原有自适应算法。
4. 修复 0.1.x legacy API 兼容问题：`mert_aec_create(..., NULL, ...)` 和空字符串 `""` 按 AEC/AIANR bypass 处理，可只保留 AGC。
5. 继承 0.2.0-gamma 的 FASTAI 预留内存加载、MXU2 AEC SIMD 和最终 int16 PCM 帧 AGC 作用位置等特性。
6. 本包不包含 model_zoo 模型文件，`model_zoo/PRJ007/{glibc,uclibc}/` 保留为空目录，由用户按目标 libc 自行添加 16K 模型。

### Packaged Files
- Makefile: 5712 bytes, sha256=ef1c00b57c3b39d24d463b24c2dc1b2f9f54bf2fe8d53532da2ec5d18ef45fef
- README.md: 5119 bytes, sha256=733f62a419f23634736e342566131582d1cced28d55b7a34e54eddee806dd3c0
- bin/glibc/shared_sample_aec_compat_glibc: 15496 bytes, sha256=475fe23d0dd82a14889b99950bb54fc9922b7444f7ee00280a4173306e4caac6
- bin/glibc/shared_sample_aec_glibc: 20108 bytes, sha256=714d20143da9ad58c109d2022e1f891f6022ca7845ad842ad415e749127cd6d5
- bin/glibc/static_sample_aec_compat_glibc: 154820 bytes, sha256=5bd2a39342cc9ed14c30490e45461aff761022d6063de46e47b431638fa0065a
- bin/glibc/static_sample_aec_glibc: 156412 bytes, sha256=eaf393e36da62634a3dcc25a2e0b1abdaee6baad517817c7c913eab089fcdbe3
- bin/uclibc/shared_sample_aec_compat_uclibc: 11696 bytes, sha256=1655c206be2703e2529682a5142f3fc0c7d14dc8854e3880b06381e058de190d
- bin/uclibc/shared_sample_aec_uclibc: 14620 bytes, sha256=433b3c482d39e4ed94c9f883fef383c231c9af5dd7d103caf1eb3d678dd6ec86
- bin/uclibc/static_sample_aec_compat_uclibc: 148040 bytes, sha256=4a8c4e98ff99fee3b7e53ae41c2dd3fdefc35f7e4271dd13c18667469d797edc
- bin/uclibc/static_sample_aec_uclibc: 150496 bytes, sha256=727c3ee4045974d133e3d2acc0e46359e43c0ee2ce558fb061d9a5567afb8123
- docs/MERT降噪回声消除算法_API参考_0.1.x.md: 7718 bytes, sha256=e7f267043629eb2be92a9402e2a873942eedd97d72d8e6db3202250e246350be
- docs/MERT降噪回声消除算法_API参考_0.2.x.md: 17684 bytes, sha256=0a4bd8560394d68ed95141eeed943b951d7611faadeb3d3f77cab1a8c847d864
- docs/Mert-PRJ007-测试报告-V0.2.1.docx: 106969 bytes, sha256=7ab988e3a8af9426d4e2d658e986737e7ca48217fd1ad730df9dad3b0af84b30
- include/mert.h: 2523 bytes, sha256=20491599055674d254e1635898282314400f3d87341d340075ba5d23a19faed3
- include/mert_aec_api.h: 1384 bytes, sha256=fbaf3cf321e1cf5abf3635a1e2923053e8b707b94fb31c51f6044b8504148a05
- include/mert_config.h: 2552 bytes, sha256=125d6a6dab55610b553629ba68800e2dfc5147c5c7578fa1f088f2f6da3d8dc9
- include/version.h: 886 bytes, sha256=b214a7d46d5a3664f0695bcd4848d2ce40f9ea833307179f2ddd97d8c2ce88c1
- lib/glibc/libaie.a: 12720 bytes, sha256=a6b65e3b69a88b74f31cb828e6cf9339189c870d763e47ca7e0517fa489287f2
- lib/glibc/libaie.so: 15332 bytes, sha256=8fd6e7220b13980a37819774f2954139bd0de604a47bdd509fc89285de89a0e8
- lib/glibc/libmert.a: 111334 bytes, sha256=7c6b9dc89638f6b459b2d0e3c03d90f08ea5bf63e1db664f660bb1e1208a7de0
- lib/glibc/libmert.so: 93672 bytes, sha256=47fb612b094c32cd22dd64b87fc7885864aa92ef5c85e4a27df4009d7f8212f1
- lib/glibc/liburanus_core.a: 260672 bytes, sha256=2e68cee40a48cfcedadbcf0411a21cdd99516c20e400df24b46c37de44ad1b29
- lib/glibc/liburanus_core.so: 49792 bytes, sha256=2bd2cf2072ef3fc45c329ef267a9c4214eee9f3704e5a20c1b561fe86b687372
- lib/glibc/liburanus_extend.a: 132948 bytes, sha256=a96e2b5d842dc40032201da487dee9c84af08957c77cf4fbe88c5d051ed59167
- lib/glibc/liburanus_extend.so: 119144 bytes, sha256=6230382cb73267c6ed615ced5b201caa02d5cbd263d9037f8a5459716eed3170
- lib/glibc/liburanus_tensor.a: 81374 bytes, sha256=1751040f9a4de6c746c343398de889ec0c66fcb635201e15b7222f072bb2eea6
- lib/glibc/liburanus_tensor.so: 56428 bytes, sha256=913dbd8f5b988faba449adea92c5f4df2b3e79a673de528d66eede1260ae92f8
- lib/uclibc/libaie.a: 13160 bytes, sha256=9345ef67c2b20ec8cbbab94ff68003f735fcaa8adbae831581990be442e7b11d
- lib/uclibc/libaie.so: 14384 bytes, sha256=3f4156198b51607e42f60dffd1efb905901a53403399aabd40222b033b61bab3
- lib/uclibc/libmert.a: 111382 bytes, sha256=8cac49bdcf98b7828daee4aa271b51a046817f885d046c7bac72d5d5a4dc0cf2
- lib/uclibc/libmert.so: 92296 bytes, sha256=bd2f8ea28530af87c1a82b1946f2519b697585e106470eba19ca34785a5ee7ba
- lib/uclibc/liburanus_core.a: 262884 bytes, sha256=2700b6617925a38c8865c57027f93e96140b17ab0c070bfe42e98551dd6c1743
- lib/uclibc/liburanus_core.so: 45116 bytes, sha256=ed74d028d36e8af6351a250c4ee9d7eb008b13710fe48451f4d2980db38cda48
- lib/uclibc/liburanus_extend.a: 133072 bytes, sha256=64d88fe97c706766bf604c23011aa4e35469cc8a6e5fd5bfe9d9bb8cdb56a8d4
- lib/uclibc/liburanus_extend.so: 118148 bytes, sha256=8ed84d44b05733262b357afa6817925b5d946aa7580f75c8a423f3f4c94d536f
- lib/uclibc/liburanus_tensor.a: 81582 bytes, sha256=323e685b7f077476c5e189e3d619c8b1643b1d2e4dd5b420e51c2e0a3cb5829e
- lib/uclibc/liburanus_tensor.so: 55020 bytes, sha256=2221c08fc2a7e0efe7097e6f6b962836af5962c3b549c758a00546b6f396cf79
- sample/compat/sample_aec.c: 7500 bytes, sha256=f4fc33119c0b98465afe1a031590dff7683a31b3df81a48f860161fa950d09cf
- sample/new/sample_aec.c: 14310 bytes, sha256=0c8f8981f08434f90220890e1d0763660048b3c71ec58830e2211cb4ee25d1a7
- tnpu_driver/Makefile: 453 bytes, sha256=7f034eed768ae107869b360b0f5afc6c3c10a614c2f7f6116de17da925eb397f
- tnpu_driver/README: 1644 bytes, sha256=b117baf2a5632a98bbf1c2a1f1d3e53a8c422c6bdda96de2bf07b2976ec2bfd6
- tnpu_driver/tnpu_boot_code.h: 2471 bytes, sha256=b2b0cc3002f507aba8b27acb6aca8bb099c76245c6c43b6fa1d847a255762e88
- tnpu_driver/tnpu_boot_code_fence.h: 2855 bytes, sha256=ba51eabc7b201c0b1eb947bb6fc4d0f41d8540505ac3ab5a6f4fa8f666bdfda6
- tnpu_driver/tnpu_core.c: 42099 bytes, sha256=f703251ac7e0de78a40f4479116a0924a4fc1c12b63ef3c8648e37d98931fa52
- tnpu_driver/tnpu_drv.c: 13635 bytes, sha256=d549ccff382177103f13de15cc1a1af92c9b9766745bd618cd268253dd96d83f
- tnpu_driver/tnpu_drv.h: 2985 bytes, sha256=9fbfe25258bf336bb241db80a3b0dd6bf739edb6382f09cbaecfb0723e2d397d
- tnpu_driver/tnpu_ioctl.h: 3006 bytes, sha256=1b51908dbf96c744404200880cc4de4968eec73e0c234fb71476643d2b9ba889
- tnpu_driver/tnpu_mem_bo.c: 26433 bytes, sha256=a84fc09a376b2fcbd062df550784f5f6370db88960f6bfd077c268e90420c6a5
- tnpu_driver/tnpu_moniter/build.sh: 473 bytes, sha256=8c3eb9f775555d8f8365dec2cbf6e611a7f1aa0e8ea545d5e4e03d1687ec68cf
- tnpu_driver/tnpu_moniter/tnpu_moniter.c: 2773 bytes, sha256=8bac34bd20c2435bbb0de5c2e9fc6eaa7608fdd44926ea156d211f5f2bca5019
- tnpu_driver/tnpu_register.h: 4739 bytes, sha256=01b8fe0f0501f118e842dded6693ef5643fd476c697d6bba9053966ff4d7590c
