# LZMA 硬件解压测试方法

## 测试原理

```
压缩文件 (.bin) → 硬件LZMA解压 → 输出文件 → MD5比对 → source_md5.txt
```

1. 将 LZMA 压缩文件送入硬件解压
2. 计算解压输出文件的 MD5
3. 与预先记录的未压缩源文件 MD5 比对
4. 一致为 PASS，不一致为 FAIL

## 测试数据

| 目录 | 内容 | 说明 |
|------|------|------|
| `testdata/lzma_bin_file/` | lzma1.bin ~ lzma54.bin | LZMA 压缩输入 |
| `testdata/lzma_src_file/` | source0 ~ source54 | 未压缩源文件（原文） |
| `testdata/source_md5.txt` | 文件名 + MD5 | 所有源文件的 MD5 校验和 |

## 运行测试

```bash
# 在项目根目录执行

# CH0
./test/run_test.sh 0 outdata

# CH1
./test/run_test.sh 1 outdata
```

输出文件保存到 `outdata/ch{0,1}_case{1..54}.out`，结果保存到 `outdata/result_ch{0,1}.txt`。

## 单 case 手动验证

```bash
# CH0, case1
./test/sample_lzma 0 testdata/lzma_bin_file/lzma1.bin /tmp/out
expected=$(grep "source1$" testdata/source_md5.txt | awk '{print $1}')
actual=$(md5sum /tmp/out | awk '{print $1}')
[ "$actual" = "$expected" ] && echo "PASS" || echo "FAIL: expected $expected, got $actual"
```

## 判据

| 方式 | 条件 |
|------|------|
| PASS | 输出文件 MD5 = `source_md5.txt` 中对应记录的 MD5 |
| FAIL | MD5 不一致（输出文件不存在则脚本报错退出） |

测试不依赖串口日志或驱动打印。
