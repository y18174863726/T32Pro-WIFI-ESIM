# Ingenic AES AF_ALG Sample

该示例通过 Linux AF_ALG 用户接口调用 Ingenic AES 内核驱动，当前固定使用
AES-256-CBC 模式。

## 内核配置

内核配置至少需要开启以下选项：

```text
CONFIG_NET=y
CONFIG_CRYPTO=y
CONFIG_CRYPTO_HW=y
CONFIG_CRYPTO_AES=y
CONFIG_CRYPTO_SKCIPHER=y
CONFIG_CRYPTO_USER_API=y
CONFIG_CRYPTO_USER_API_SKCIPHER=y
CONFIG_CRYPTO_DEV_INGENIC_AES=y
```

其中部分基础选项会被 Kconfig 自动选择。可以在内核根目录检查最终配置：

```sh
grep -E 'CONFIG_CRYPTO_(HW|AES|SKCIPHER|USER_API|USER_API_SKCIPHER|DEV_INGENIC_AES)=' .config
```

## 板端验证

1. 检查驱动和算法是否注册：

```sh
dmesg | grep -E 'ingenic aes|reg alg'
cat /proc/crypto | grep -E 'cbc\(aes\)|ecb\(aes\)'
```

2. 创建 48 字节 key 文件。前 32 字节为 AES-256 key，后 16 字节为 CBC IV：

```sh
dd if=/dev/zero of=key.bin bs=1 count=48
wc -c key.bin
```

3. 创建 16 字节对齐的输入文件：

```sh
printf '1234567890abcdef' > input.txt
wc -c input.txt
```

4. 执行加密和解密：

```sh
./sample_crypto_aes input.txt encrypted.bin key.bin 1
./sample_crypto_aes encrypted.bin decrypted.txt key.bin 0
```

参数格式：

```text
sample_crypto_aes <输入文件> <输出文件> <key文件> <操作>
```

操作值：

```text
1：加密
0：解密
```

5. 比较原文和解密结果：

```sh
cmp input.txt decrypted.txt
echo $?
```

`cmp` 无输出且返回 `0` 表示验证通过。内核日志中应分别出现 `enc: 1,
cbc: 1` 和 `enc: 0, cbc: 1`。

## 注意事项

- 输入长度必须是 AES 块大小 16 字节的整数倍，示例本身不负责填充。
- `key.bin` 必须存在且至少为 48 字节，否则当前示例可能因文件读取失败而崩溃。
- 板端需要提供 `/lib/ld-uClibc.so.0`。
- 串口上用户程序输出和内核日志可能交错，不影响加解密结果。
