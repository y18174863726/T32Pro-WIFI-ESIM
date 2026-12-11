/*
 * 加解密工具头文件。
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __SU_CIPHER_H__
#define __SU_CIPHER_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * 系统工具加解密管理头文件
 */

/**
 * @defgroup Sysutils_Cipher
 * @ingroup sysutils
 * @brief 加解密管理
 * @{
 */

/**
 * 选择加密算法.
 * @remarks 头文件定义了AES和DES两种算法枚举。
 */
typedef enum IN_UNF_CIPHER_ALG_E
{
	IN_UNF_CIPHER_ALG_AES = 0x0,	/**< AES加密算法；用于 SU_CIPHER_* AES句柄路径 */
	IN_UNF_CIPHER_ALG_DES = 0x1	/**< DES加密算法；当前DES公开路径只有独立的Init/Test/Exit，不通过 SU_CIPHER_Encrypt/Decrypt 处理 */
} IN_UNF_CIPHER_ALG;

/**
 * 选择加密模式.
 * @remarks 当前公共配置路径支持CBC和ECB两种模式，IN_UNF_CIPHER_WORK_MODE_OTHER
 * 为保留值。
 */
typedef enum IN_UNF_CIPHER_WORK_MODE_E
{
	IN_UNF_CIPHER_WORK_MODE_ECB = 0x0,		/**< ECB工作模式 */
	IN_UNF_CIPHER_WORK_MODE_CBC = 0x1,		/**< CBC工作模式 */
	IN_UNF_CIPHER_WORK_MODE_OTHER = 0x2	/**< 其它工作模式保留值 */
} IN_UNF_CIPHER_WORK_MODE;

/**
 * 选择加密使用的密钥长度.
 * @remarks 受硬件的限制,现阶段只支持128bit长度的KEY.
 */
typedef enum IN_UNF_CIPHER_KEY_LENGTH_E
{
	IN_UNF_CIPHER_KEY_AES_128BIT = 0x0,	/**< AES 128bit KEY长度 */
} IN_UNF_CIPHER_KEY_LENGTH;

/**
 * 选择加密算法一次处理的数据长度.
 * @remarks 受硬件的限制,现阶段只支持一次处理128bit长度的数据.
 */
typedef enum IN_UNF_CIPHER_BIT_WIDTH_E
{
	IN_UNF_CIPHER_BIT_WIDTH_128BIT = 0x0,	/**< 单次处理128bit数据宽度 */
} IN_UNF_CIPHER_BIT_WIDTH;

/**
 * 选择加密处理控制结构体.
 */
typedef struct IN_UNF_CIPHER_CTRL_S
{
	unsigned int key[4];				/**< 加密时使用的密钥 */
	unsigned int IV[4];					/**< 加密时使用的IV向量 */
	unsigned int enDataLen;				/**< 初始配置的数据长度；调用加密/解密接口时会被 dataLen 参数覆盖 */
	IN_UNF_CIPHER_ALG enAlg;			/**< 处理数据使用的加密算法*/
	IN_UNF_CIPHER_BIT_WIDTH enBitWidth;	/**< 加密算法一次处理的数据长度*/
	IN_UNF_CIPHER_WORK_MODE enWorkMode;	/**< 处理数据使用的加密算法的模式*/
	IN_UNF_CIPHER_KEY_LENGTH enKeyLen;	/**< 加密算法使用的KEY的长度*/
} IN_UNF_CIPHER_CTRL;

/**
 * @fn int SU_CIPHER_Init(void)
 *
 * 初始化AES加密模块。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会打开 /dev/aes，并申请/映射一块内部共享处理缓冲区，
 * 其中源缓冲区和目的缓冲区各占1MB。
 *
 * @attention 重复初始化会返回 @ref REINIT 。初始化失败路径不会完整回滚已打开的设备节点或映射状态，失败后建议结束进程或由外层做进程级恢复。
 * 成功初始化后，需通过
 * @ref SU_CIPHER_CreateHandle 获取句柄后再进行配置和加解密。
 */
int SU_CIPHER_Init(void);

/**
 * @fn int SU_CIPHER_DES_Init(void)
 *
 * 初始化DES模块。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会打开 /dev/jz-des。
 *
 * @attention 重复初始化会返回 @ref REINIT 。初始化失败路径不会完整回滚已打开的设备节点，失败后建议结束进程或由外层做进程级恢复。
 */
int SU_CIPHER_DES_Init(void);

/**
 * @fn int SU_CIPHER_Exit(void)
 *
 * 关闭AES加密模块。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 只有在所有通过 @ref SU_CIPHER_CreateHandle 创建的句柄都已销毁后，
 * 接口才允许退出。
 *
 * @attention 若仍有未销毁句柄，接口返回 @ref EXIT_ERR ；若模块未初始化，
 * 返回 @ref UNINIT 。
 * @attention 接口退出后不会把内部 cipher_fd 复位为-1；同一进程中再次调用
 * @ref SU_CIPHER_Init 仍可能被当成重复初始化处理。
 */
int SU_CIPHER_Exit(void);

/**
 * @fn int SU_CIPHER_DES_Exit(void)
 *
 * 关闭DES模块。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会关闭 /dev/jz-des，并清理后续DES调用依赖的模块打开状态。
 *
 * @attention 若模块未初始化，接口返回 @ref UNINIT 。
 * @attention 接口退出后不会把内部 des_fd 复位为-1；同一进程中再次调用
 * @ref SU_CIPHER_DES_Init 仍可能被当成重复初始化处理。
 */
int SU_CIPHER_DES_Exit(void);

/**
 * @fn int SU_CIPHER_DES_Test(void)
 *
 * 执行DES模块自检.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口会顺序触发多组 DES/TDES 的 ECB、CBC、CPU、DMA 测试项，
 * 并将每项的 pass/fail 结果打印到 stdout。
 *
 * @attention 调用前需先成功执行 @ref SU_CIPHER_DES_Init 。
 * @attention 当前实现把DES ioctl返回非0当作pass、返回0当作failed；这与常见ioctl返回约定相反，结果解释必须以当前驱动实现为准。
 */
int SU_CIPHER_DES_Test(void);

/**
 * @fn int SU_CIPHER_CreateHandle(void)
 *
 * 获取AES加密模块句柄。
 *
 * @retval 成功: 返回句柄.
 * @retval 失败: retval < 0.
 *
 * @remarks 调用前必须先成功执行 @ref SU_CIPHER_Init 。
 * @remarks 接口会复用已释放的内部槽位，并基于固定大小为16的参数数组管理句柄。
 *
 * @attention 该函数可以多次调用，每次成功调用都会返回一个句柄。退出模块前，应对每个
 * 已获取句柄调用 @ref SU_CIPHER_DestroyHandle 进行销毁。
 * @attention 同时存在或累计分配的句柄必须控制在0~15范围内，超过该范围不属于有效使用方式。
 */
int SU_CIPHER_CreateHandle(void);

/**
 * @fn int SU_CIPHER_DestroyHandle(int fd)
 *
 * 销毁AES加密模块句柄。
 *
 * @param[in] fd 需要销毁的句柄
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 调用者应传入由 @ref SU_CIPHER_CreateHandle 返回的有效句柄。
 *
 * @attention fd 必须是 @ref SU_CIPHER_CreateHandle 返回且尚未销毁的有效句柄；
 * 不要在没有可销毁句柄时调用。
 *
 */
int SU_CIPHER_DestroyHandle(int fd);

/**
 * @fn int SU_CIPHER_ConfigHandle(int hCipher, IN_UNF_CIPHER_CTRL* Ctrl)
 *
 * 配置AES句柄参数。
 *
 * @param[in] hCipher 需要进行配置的句柄.
 * @param[in] Ctrl 带有配置信息的结构体.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口仅把 Ctrl 中的参数拷贝到句柄对应的内部缓存，
 * 实际硬件配置会在 @ref SU_CIPHER_Encrypt 或 @ref SU_CIPHER_Decrypt 时下发。
 *
 * @attention Ctrl 不能为空；调用返回后SDK已完成内部拷贝，调用者可释放或复用 Ctrl。
 * @attention hCipher 必须是 @ref SU_CIPHER_CreateHandle 返回且尚未销毁的0~15句柄。
 * @attention Ctrl->enDataLen 只是初始值，后续会被
 * SU_CIPHER_Encrypt / SU_CIPHER_Decrypt 的 dataLen 参数覆盖。
 *
 */
int SU_CIPHER_ConfigHandle(int hCipher, IN_UNF_CIPHER_CTRL* Ctrl);

/**
 * @fn int SU_CIPHER_Encrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen)
 *
 * 开始进行数据加密。
 *
 * @param[in] hCipher 需要进行操作的句柄.
 * @param[in] srcAddr 需要进行加密的数据源地址.
 * @param[in] dstAddr 加密完成之后的数据存放地址.
 * @param[in] dataLen 需要处理的数据长度.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口使用内部共享缓冲区搬运数据，并通过互斥锁串行化并发调用。
 *
 * @attention 调用前应先完成 Init/CreateHandle/ConfigHandle 流程。
 * @attention srcAddr 和 dstAddr 必须指向有效缓冲区，且
 * dataLen 必须满足 16 <= dataLen <= 1MB (1024*1024)。
 * @attention hCipher 必须是已配置的0~15有效句柄，且已调用 @ref SU_CIPHER_ConfigHandle 。
 * @attention 本次调用会用 dataLen 覆盖句柄中已缓存的 enDataLen。
 * @attention 加/解密调用按模块级串行化处理；若配置参数或启动处理失败，应视为进程级异常，
 * 避免在同一进程内继续使用该模块。
 *
 */
int SU_CIPHER_Encrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen);

/**
 * @fn int SU_CIPHER_Decrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen);
 *
 * 开始进行数据解密。
 *
 * @param[in] hCipher 需要进行操作的句柄.
 * @param[in] srcAddr 需要进行解密的数据源地址.
 * @param[in] dstAddr 解密完成之后的数据存放地址.
 * @param[in] dataLen 需要处理的数据长度.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口使用内部共享缓冲区搬运数据，并通过互斥锁串行化并发调用。
 *
 * @attention 调用前应先完成 Init/CreateHandle/ConfigHandle 流程。
 * @attention srcAddr 和 dstAddr 必须指向有效缓冲区，且
 * dataLen 必须满足 16 <= dataLen <= 1MB (1024*1024)。
 * @attention hCipher 必须是已配置的0~15有效句柄，且已调用 @ref SU_CIPHER_ConfigHandle 。
 * @attention 本次调用会用 dataLen 覆盖句柄中已缓存的 enDataLen。
 * @attention 加/解密调用按模块级串行化处理；若配置参数或启动处理失败，应视为进程级异常，
 * 避免在同一进程内继续使用该模块。
 *
 */
int SU_CIPHER_Decrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen);

/**
 * 错误码.
 */
#define REINIT				-10	/**< 重复初始化 */
#define INIT_FAILED			-11	/**< 初始化失败*/
#define FAILED_GETHANDLE	-12 /**< 获取句柄失败*/
#define INVALID_PARA		-13	/**< 无效的参数*/
#define SET_PARA_FAILED		-14 /**< 设置参数失败*/
#define FAILURE				-15 /**< 操作失败*/
#define SET_DATALEN_ERR		-16	/**< 设置操作数据长度错误*/
#define EXIT_ERR			-17	/**< 模块退出失败*/
#define UNINIT				-18	/**< 模块未初始化*/
#define FAILED_DESHANDLE	-19 /**< 销毁句柄失败*/

/**
 * @}
 */
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __SU_CIPHER_H__ */
