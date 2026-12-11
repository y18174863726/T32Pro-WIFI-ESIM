# Ingenic HASH AF_ALG Sample

该示例通过 Linux AF_ALG 用户接口调用 Ingenic HASH 内核驱动。常规验证使用
SHA-256。

## 内核配置

内核配置至少需要开启以下选项：

```text
CONFIG_NET=y
CONFIG_CRYPTO=y
CONFIG_CRYPTO_HW=y
CONFIG_CRYPTO_HASH=y
CONFIG_CRYPTO_USER_API=y
CONFIG_CRYPTO_USER_API_HASH=y
CONFIG_CRYPTO_DEV_INGENIC_SHA=y
```

同时建议开启以下通用算法配置：

```text
CONFIG_CRYPTO_SHA256=y
CONFIG_CRYPTO_SHA512=y
```

部分基础选项会被 Kconfig 自动选择。可以在内核根目录检查最终配置：

```sh
grep -E 'CONFIG_CRYPTO_(HW|HASH|SHA256|SHA512|USER_API|USER_API_HASH|DEV_INGENIC_SHA)=' .config
```

## 板端验证

1. 检查驱动和算法是否注册：

```sh
dmesg | grep -E 'ingenic-hash|reg alg'
cat /proc/crypto | grep -E 'sha256|ingenic'
```

2. 创建测试文件：

```sh
printf '123456789' > input.txt
wc -c input.txt
```

3. 计算 SHA-256：

```sh
./sample_crypto_hash input.txt sha256
```

参数格式：

```text
sample_crypto_hash <输入文件> <算法名称>
```

`123456789` 的 SHA-256 预期结果为：

```text
15e2b0d3c33891ebb0f1ef609ec419420c20e320ce94c65fbc8c3312448eb225
```

如果板端提供 `sha256sum`，也可以直接比较：

```sh
./sample_crypto_hash input.txt sha256
sha256sum input.txt
```

两边摘要一致表示验证通过。

## 其他算法

内核驱动还会注册 MD5、SHA-224、SHA-384 和 SHA-512。当前示例的输出
缓冲区只有 32 字节，常规验证建议使用以下不超过 32 字节摘要的算法：

```sh
./sample_crypto_hash input.txt md5
./sample_crypto_hash input.txt sha224
./sample_crypto_hash input.txt sha256
```

当前代码不应直接用于 SHA-384 或 SHA-512 测试，因为它们分别需要 48 字节和
64 字节输出缓冲区。

## 注意事项

- 必须同时提供输入文件和算法名称；当前示例未检查参数个数。
- 板端需要提供 `/lib/ld-uClibc.so.0`。
- 驱动注册成功只能说明算法可用，最终以 sample 输出和参考摘要一致为准。
