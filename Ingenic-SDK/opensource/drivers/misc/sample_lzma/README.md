# Ingenic LZMA 硬件解压驱动

将 Ingenic LZMA 硬件解压引擎移植为 Linux 外部模块，一套源码同时适配 kernel-3.10、kernel-4.4 和 kernel-5.10。

硬件提供两个独立通道（CH0 / CH1），通过 `/dev/jz_lzma` misc 设备对外提供服务。

## 目录结构

```
├── Makefile
├── ingenic_lzma.c        ← 驱动源码（3.10 / 4.4 / 5.10 三核适配）
├── ingenic_lzma.h        ← 公共头文件
├── TEST.md               ← 测试方法文档
├── test/
│   ├── Makefile          ← 测试程序构建
│   ├── sample_lzma.c     ← 用户态测试程序
│   └── run_test.sh       ← 自动化测试脚本
└── testdata/
    ├── source_md5.txt    ← 源文件 MD5 校验和
    ├── lzma_bin_file/    ← 54 组 LZMA 压缩输入
    └── lzma_src_file/    ← 54 组未压缩源文件
```

## 编译

### 驱动

通过环境变量 `TASSADAR_ENV_KERNEL_DIR` 指定目标内核路径：

```bash
# 3.10
export TASSADAR_ENV_KERNEL_DIR=~/work/isvp/opensource/kernel
make

# 4.4
export TASSADAR_ENV_KERNEL_DIR=~/work/isvp/opensource/kernel-4.4.94
make

# 5.10
export TASSADAR_ENV_KERNEL_DIR=~/work/isvp/opensource/kernel-5.10
make
```

编译前确保已设置 MIPS 工具链：

```bash
export PATH=/opt/mips-gcc-xxxxxxxxx/bin:$PATH
export ARCH=mips CROSS_COMPILE=mips-linux-gnu-
```

### 测试程序

```bash
cd test && make
```

产物为 `test/sample_lzma`。可通过 `CC` 指定交叉编译器：

```bash
make clean;make
```

## 部署与加载

将 `ingenic_lzma.ko`、`sample_lzma` 和 `testdata/` 复制到开发板可访问路径后：

```bash
insmod ingenic_lzma.ko
ls -l /dev/jz_lzma          # 确认设备节点
dmesg | grep jz_lzma        # 查看 probe 日志
```

## 测试

详见 [TEST.md](TEST.md)。

### 自动化测试

```bash
# CH0
./test/run_test.sh 0 outdata

# CH1
./test/run_test.sh 1 outdata
```

### 单 case 手动验证

```bash
./test/sample_lzma 0 testdata/lzma_bin_file/lzma1.bin /tmp/out
expected=$(grep "source1$" testdata/source_md5.txt | awk '{print $1}')
actual=$(md5sum /tmp/out | awk '{print $1}')
[ "$actual" = "$expected" ] && echo "PASS" || echo "FAIL"
```

### 判据

输出文件 MD5 与 `testdata/source_md5.txt` 中对应记录的 MD5 一致为 PASS，不一致为 FAIL。

## ioctl 接口

```c
#define JZLZMA_IOC_MAGIC  'L'
#define IOCTL_LAMA_WORK   _IOW(JZLZMA_IOC_MAGIC, 01, struct lzma_file_info)

struct lzma_file_info {
    char *input_name;    // 输入文件路径
    char *output_name;   // 输出文件路径
    off_t size;          // 输入文件大小（字节）
    char channel;        // 硬件通道：0 或 1
};
```

使用示例：

```c
int fd = open("/dev/jz_lzma", O_RDWR);
struct lzma_file_info info = {
    .input_name  = "/tmp/in.lzma",
    .output_name = "/tmp/out.bin",
    .size        = stat_buf.st_size,
    .channel     = 0
};
ioctl(fd, IOCTL_LAMA_WORK, &info);
close(fd);
```

## 内核兼容

驱动通过预处理器宏自适应三个内核版本：

| 差异点 | 3.10 / 4.4（< 4.14） | 5.10 |
|--------|-------------------|------|
| 文件 I/O | `vfs_read` / `vfs_write` + `set_fs(KERNEL_DS)` | `kernel_read` / `kernel_write` |
| `filp_open` 返回值 | 失败返回 `NULL` | 失败返回 `ERR_PTR` |
| 版本判断 | `LINUX_VERSION_CODE < KERNEL_VERSION(4,14,0)` | — |

## 验证结果

| 内核 | CH0 | CH1 | 用例 |
|------|-----|-----|------|
| 3.10.14 | 54/54 PASS | 54/54 PASS | case1～54 |
| 4.4.94 | 54/54 PASS | 54/54 PASS | case1～54 |
| 5.10.260 | 54/54 PASS | 54/54 PASS | case1～54 |
