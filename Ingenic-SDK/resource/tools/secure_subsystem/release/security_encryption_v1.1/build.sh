#!/bin/bash

echo "编译AES加密工具..."
echo "需要openssl开发库，请确保已安装"

# 检查openssl
if ! pkg-config --exists openssl; then
	echo "错误: 未找到openssl开发库"
	echo "请安装: sudo apt-get install libssl-dev"
	exit 1
fi

# 编译
gcc -o aes_tool aes_tool.c -lcrypto -Wall

if [ $? -eq 0 ]; then
	echo "编译成功!"
	echo "执行权限: chmod +x aes_tool"
	chmod +x aes_tool
	echo "测试: ./aes_tool.sh"
else
	echo "编译失败"
	exit 1
fi
