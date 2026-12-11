# 安全启动工具使用说明

## 简介

该工具用于对嵌入式系统镜像进行 AES 加密，支持以下文件类型：

- **uImage** - Linux 内核镜像
- **uboot** - 引导加载程序
- **rootfs** - SquashFS 文件系统

支持 **ECB** 和 **CBC** 两种加密模式，以及 **128位** 和 **256位** 密钥。

---

## 快速开始

### 1. 编译工具

```bash
./build.sh
```

编译生成 `aes_tool` 可执行文件。

### 2. 运行加密脚本

```bash
./crypto.sh
```

按提示选择加密模式、密钥长度等参数。

---

## 加密模式

| 模式 | 密钥长度 | 说明 |
|:---:|:---:|:---|
| ECB | 128/256 位 | 电子密码本模式，每块独立加密 |
| CBC | 128/256 位 | 密码块链接模式，需指定 IV |

---

## 使用示例

### 加密 uImage（CBC 模式，256位密钥）

```bash
$ ./crypto.sh
请选择加密类型:
1) uImage/文件加密
2) uboot加密
3) rootfs(squashfs)加密
选择 (1/2/3): 1

请选择加密模式:
1) ECB
2) CBC
选择 (1/2) [默认CBC]: 2

输入文件路径: uImage.bin
输出文件路径: uImage_enc.bin

请选择密钥位数:
1) 128bit 密钥
2) 256bit 密钥
选择 (1/2) [默认256bit]: 2

密钥 (十六进制) [默认全0]:
IV (十六进制) [默认: 99fc312e1c2be2292e008f259d0162eb]:

确认开始加密？ (y/n): y
开始加密...
Input size: 2097152 bytes
Output size: 2097172 bytes
pass

加密完成
```

---

## 内核启动配置

解密后的镜像由内核自动挂载，需配置启动参数：

```bash
setenv bootargs 'console=ttyS1,115200n8 mem=64M init=/linuxrc rootfstype=squashfs root=/dev/mtdcrypt_ram rw mtdparts=sfc0_nor:256k(boot),2560k(kernel),2048k(root),-(appfs) mtdcrypt=mtdblock2'
```

**参数说明：**

- `root=/dev/mtdcrypt_ram` - 使用解密后的虚拟块设备
- `mtdcrypt=mtdblock2` - 指定加密的 MTD 分区
- `mtdparts` - 定义各分区大小

---

## 注意事项

1. **密钥格式**
   - 必须是十六进制字符（0-9, a-f, A-F）
   - 128位密钥：32 个十六进制字符
   - 256位密钥：64 个十六进制字符

2. **依赖工具**
   - `openssl` - 加密核心
   - `perl` - 大端字节序转换（rootfs CBC 模式）
   - `dd`, `split`, `xargs` - 文件处理

---

## 文件说明

| 文件 | 说明 |
|:---|:---|
| `crypto.sh` | 主加密脚本（交互式） |
| `aes_tool.c` | uImage/uboot 加密工具源码 |
| `build.sh` | 编译脚本 |
| `README.md` | 本说明文档 |
