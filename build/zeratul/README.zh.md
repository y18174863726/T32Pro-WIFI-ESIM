# Zeratul 构建脚本说明

## 1) 目录概览

本目录包含用于解压 SDK 包、构建摄像机固件各组件、并打包最终镜像的 Shell 脚本。

大部分脚本依赖 `.env` 中的环境变量（通常由项目环境初始化脚本 `source` 后生成）。

## 2) 通用前置条件

- 建议在项目根目录运行脚本。
- 先初始化环境（示例）：

```bash
source build/Tassadar_env_setup.sh
```

- 确保系统安装了必要工具（`make`、`cpio`、`lzma`、`lzop`、`7z`、`dd` 等）。

## 3) 脚本说明

### `build_camera_all.sh`
- 一键全量构建并打包。会校验工具链/环境，按需构建 boot/tag/kernel/rootfs/system/recovery/config，并按分区偏移打包最终 `.bin` 固件。
- 用法：

```bash
./build/zeratul/build_camera_all.sh -j8
```

### `build_camera_boot.sh`
- 根据 SOC/Flash/板卡版本（及可选 Flash 大小）匹配并拷贝预编译 boot 二进制到输出目录。
- 用法：

```bash
./build/zeratul/build_camera_boot.sh
```

### `build_camera_config.sh`
- 主要用于 NAND 场景，生成 config 分区镜像（UBIFS + UBI 封装）并输出 config 文件。
- 用法：

```bash
./build/zeratul/build_camera_config.sh
```

### `build_camera_drivers.sh`
- 编译内核模块（`make modules` + `make modules_install`）并安装到内核 `_modules` 目录；支持强制使用 defconfig。
- 用法：

```bash
./build/zeratul/build_camera_drivers.sh -f
./build/zeratul/build_camera_drivers.sh -j8
```

### `build_camera_recovery.sh`
- 使用 recovery defconfig 编译恢复模式内核镜像（`uImage.lzma`），输出 recovery 分区文件。
- 用法：

```bash
./build_camera_recovery.sh
./build/zeratul/build_camera_recovery.sh -f
./build/zeratul/build_camera_recovery.sh -j8
```

### `build_camera_rootfs.sh`
- 组装 rootfs 内容、拷贝内核模块、移除部分 `.ko` 并软链到 system 分区，最终打包压缩 rootfs（lzma/lzo）；也支持使用 root 权限创建设备节点。
- 用法：

```bash
./build_camera_rootfs.sh
./build/zeratul/build_camera_rootfs.sh -f -c -b
./build/zeratul/build_camera_rootfs.sh -o
./build/zeratul/build_camera_rootfs.sh -t lzo
./build/zeratul/build_camera_rootfs.sh -r
```

- 参数：
  - `-f`：重新编译驱动
  - `-c`：复制用户态程序（脚本保留参数）
  - `-b`：构建应用（脚本保留参数）
  - `-o`：仅重新打包已有 out rootfs
  - `-t <lzma|lzo>`：压缩类型
  - `-r`：使用 sudo 创建设备节点

### `build_camera_system.sh`
- 构建 system 分区镜像；将指定内核模块复制到 `system/lib/modules`；根据 Flash 类型打包为 squashfs（NOR/NOR_NAND）或 UBIFS/UBI（NAND）。
- 用法：

```bash
./build/zeratul/build_camera_system.sh
./build/zeratul/build_camera_system.sh -f
```

### `build_camera_tag.sh`
- 通过 tag 生成工具，按平台/传感器/Flash 配置生成 tag 元数据二进制。
- 用法：

```bash
./build/zeratul/build_camera_tag.sh
```

### `build_camera_uImage.sh`
- 编译摄像机固件内核 `uImage`，可选重新加载默认 defconfig，最后将产物软链接到配置的内核输出路径。
- 用法：

```bash
./build/zeratul/build_camera_uImage.sh
./build/zeratul/build_camera_uImage.sh -f
./build/zeratul/build_camera_uImage.sh -j8
```

### `pad_camera_u-boot.sh`
- 基于固定偏移，将自定义 u-boot 内容填充/替换到基础 boot 固件中，生成定制 boot 文件。
- 用法：

```bash
./pad_camera_u-boot.sh -i u-boot-with-spl.bin -o boot_custom -b prebuilt/zeratul_boot/bin/boot_PRJ007ZL_NOR_V1.bin
```

## 4) 典型流程

1. 初始化环境：`source build/Tassadar_env_setup.sh`
2. 全量构建：`./build_camera_all.sh -j8`
3. 固件会输出到环境变量指定目录（通常是 `out/...`）。