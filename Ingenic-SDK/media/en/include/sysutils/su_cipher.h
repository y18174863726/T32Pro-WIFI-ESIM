/*
 * Cipher utils header file.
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
 * Sysutils encryption and decryption management header file
 */

/**
 * @defgroup Sysutils_Cipher
 * @ingroup sysutils
 * @brief Encryption and decryption management
 * @{
 */

/**
 * Select an encryption algorithm.
 * @remarks The header defines enum values for both AES and DES.
 */
typedef enum IN_UNF_CIPHER_ALG_E
{
	IN_UNF_CIPHER_ALG_AES = 0x0,	/**< AES cipher algorithm; used by the SU_CIPHER_* AES-handle path */
	IN_UNF_CIPHER_ALG_DES = 0x1	/**< DES cipher algorithm; the current public DES path has only separate Init/Test/Exit APIs and is not processed through SU_CIPHER_Encrypt/Decrypt */
} IN_UNF_CIPHER_ALG;

/**
 * Select the encryption mode.
 * @remarks The common configuration path supports ECB and CBC.
 * IN_UNF_CIPHER_WORK_MODE_OTHER is reserved.
 */
typedef enum IN_UNF_CIPHER_WORK_MODE_E
{
	IN_UNF_CIPHER_WORK_MODE_ECB = 0x0,		/**< ECB work mode */
	IN_UNF_CIPHER_WORK_MODE_CBC = 0x1,		/**< CBC work mode */
	IN_UNF_CIPHER_WORK_MODE_OTHER = 0x2	/**< Reserved work-mode value */
} IN_UNF_CIPHER_WORK_MODE;

/**
 * Select the encryption key length used.
 * @remarks Due to hardware limits, only a 128-bit key length is currently
 * supported.
 */
typedef enum IN_UNF_CIPHER_KEY_LENGTH_E
{
	IN_UNF_CIPHER_KEY_AES_128BIT = 0x0,	/**< AES 128-bit key length */
} IN_UNF_CIPHER_KEY_LENGTH;

/**
 * Select the data length of encryption algorithm at a process.
 * @remarks Due to hardware limits, only 128-bit processing width is currently
 * supported.
 */
typedef enum IN_UNF_CIPHER_BIT_WIDTH_E
{
	IN_UNF_CIPHER_BIT_WIDTH_128BIT = 0x0,	/**< 128-bit data width per operation */
} IN_UNF_CIPHER_BIT_WIDTH;

/**
 * Select the encryption process control structure.
 */
typedef struct IN_UNF_CIPHER_CTRL_S
{
	unsigned int key[4];				/**< Key used for encryption/decryption */
	unsigned int IV[4];					/**< IV used for encryption/decryption */
	unsigned int enDataLen;				/**< Initial configured data length; overwritten by the dataLen argument of Encrypt/Decrypt */
	IN_UNF_CIPHER_ALG enAlg;			/**< Encryption algorithm used in processing data */
	IN_UNF_CIPHER_BIT_WIDTH enBitWidth;	/**< Data width processed per cipher operation */
	IN_UNF_CIPHER_WORK_MODE enWorkMode;	/**< Cipher work mode used for processing */
	IN_UNF_CIPHER_KEY_LENGTH enKeyLen;	/**< Key length used by the cipher algorithm */
} IN_UNF_CIPHER_CTRL;

/**
 * @fn int SU_CIPHER_Init(void)
 *
 * Initialize the AES cipher module.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API opens /dev/aes and allocates/maps an
 * internal shared processing buffer, with 1MB reserved for source data and 1MB
 * reserved for destination data.
 *
 * @attention Repeated initialization returns @ref REINIT . Failure paths do not
 * fully roll back already opened device nodes or mapping state; after an init
 * failure, prefer process-level recovery.
 * After successful
 * initialization, obtain a handle with @ref SU_CIPHER_CreateHandle before
 * configuring or processing data.
 */
int SU_CIPHER_Init(void);

/**
 * @fn int SU_CIPHER_DES_Init(void)
 *
 * Initialize the DES module.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API opens /dev/jz-des.
 *
 * @attention Repeated initialization returns @ref REINIT . Failure paths do not
 * fully roll back already opened device nodes; after an init failure, prefer
 * process-level recovery.
 */
int SU_CIPHER_DES_Init(void);

/**
 * @fn int SU_CIPHER_Exit(void)
 *
 * Close the AES cipher module.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks exit succeeds only after all handles
 * created by @ref SU_CIPHER_CreateHandle have been destroyed.
 *
 * @attention If active handles still exist, the function returns
 * @ref EXIT_ERR . If the module was never initialized, it returns
 * @ref UNINIT .
 * @attention The API does not reset the internal cipher_fd back to -1 after
 * exit; calling @ref SU_CIPHER_Init again in the same process may still be
 * treated as repeated initialization.
 */
int SU_CIPHER_Exit(void);

/**
 * @fn int SU_CIPHER_DES_Exit(void)
 *
 * Close the DES module.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API closes /dev/jz-des and clears the
 * module-open state used by later DES calls.
 *
 * @attention If the module was never initialized, the function returns
 * @ref UNINIT .
 * @attention The API does not reset the internal des_fd back to -1 after
 * exit; calling @ref SU_CIPHER_DES_Init again in the same process may still be
 * treated as repeated initialization.
 */
int SU_CIPHER_DES_Exit(void);

/**
 * @fn int SU_CIPHER_DES_Test(void)
 *
 * Run the DES module self-test.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API triggers a series of DES/TDES ECB, CBC,
 * CPU, and DMA test items and prints pass/fail results to stdout.
 *
 * @attention Call @ref SU_CIPHER_DES_Init successfully before running this
 * test.
 * @attention The current implementation treats a non-zero DES ioctl return as
 * pass and zero as failure, which is the opposite of the common ioctl
 * convention. Interpret results according to the current driver behavior.
 */
int SU_CIPHER_DES_Test(void);

/**
 * @fn int SU_CIPHER_CreateHandle(void)
 *
 * Get an AES cipher handle.
 *
 * @retval success: returns the handle value.
 * @retval failure: retval < 0.
 *
 * @remarks Call @ref SU_CIPHER_Init successfully before using this function.
 * @remarks The API reuses freed internal slots and manages
 * handles with a fixed internal parameter array of size 16.
 *
 * @attention This function can be called multiple times, and each successful
 * call returns one handle. Destroy every acquired handle with
 * @ref SU_CIPHER_DestroyHandle before exiting the module.
 * @attention Keep simultaneous and cumulative allocated handles in the 0-15
 * range; values outside that range are not valid usage.
 */
int SU_CIPHER_CreateHandle(void);

/**
 * @fn int SU_CIPHER_DestroyHandle(int fd)
 *
 * Destroy an AES cipher handle.
 *
 * @param[in] fd Handle to destroy
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks Pass a valid handle returned by @ref SU_CIPHER_CreateHandle .
 *
 * @attention fd must be a valid handle returned by
 * @ref SU_CIPHER_CreateHandle and not yet destroyed. Do not call this API when
 * no destroyable handle exists.
 *
 */
int SU_CIPHER_DestroyHandle(int fd);

/**
 * @fn int SU_CIPHER_ConfigHandle(int hCipher, IN_UNF_CIPHER_CTRL* Ctrl)
 *
 * Configure parameters for an AES handle.
 *
 * @param[in] hCipher Handle to configure.
 * @param[in] Ctrl Configuration information structure.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API only copies Ctrl into the internal
 * cache for the handle. Hardware parameters are pushed later by
 * @ref SU_CIPHER_Encrypt or @ref SU_CIPHER_Decrypt .
 *
 * @attention Ctrl must not be NULL. The SDK has copied it internally when
 * this call returns, so the caller may release or reuse Ctrl.
 * @attention hCipher must be a 0-15 handle returned by
 * @ref SU_CIPHER_CreateHandle and not yet destroyed.
 * @attention Ctrl->enDataLen is only an initial
 * value and will later be overwritten by the dataLen argument passed to
 * @ref SU_CIPHER_Encrypt or @ref SU_CIPHER_Decrypt .
 *
 */
int SU_CIPHER_ConfigHandle(int hCipher, IN_UNF_CIPHER_CTRL* Ctrl);

/**
 * @fn int SU_CIPHER_Encrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen)
 *
 * Start encrypting data.
 *
 * @param[in] hCipher Handle to operate on.
 * @param[in] srcAddr Source address of required encrypted data.
 * @param[in] dstAddr Target address to store encrypted data.
 * @param[in] dataLen Data length to process.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API copies data through an internal shared
 * buffer and serializes concurrent calls with a mutex.
 *
 * @attention Complete the Init/CreateHandle/ConfigHandle sequence before
 * calling this interface.
 * @attention srcAddr and dstAddr must point to valid buffers, and
 * dataLen must satisfy 16 <= dataLen <= 1MB (1024*1024).
 * @attention hCipher must be a configured 0-15 valid handle returned by this
 * module, and @ref SU_CIPHER_ConfigHandle must have been called.
 * @attention This call overwrites the cached enDataLen value in the handle
 * with the provided dataLen.
 * @attention Encrypt/decrypt calls are serialized at module scope. If parameter
 * configuration or start processing fails, treat it as a process-level fault and
 * avoid continuing to use this module in the same process.
 *
 */
int SU_CIPHER_Encrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen);

/**
 * @fn int SU_CIPHER_Decrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen);
 *
 * Start decrypting data.
 *
 * @param[in] hCipher Handle to operate on.
 * @param[in] srcAddr Source address of required decrypted data.
 * @param[in] dstAddr Target address to store decrypted data.
 * @param[in] dataLen Data length to process.
 *
 * @retval 0 Success.
 * @retval Non-0 Failure.
 *
 * @remarks The API copies data through an internal shared
 * buffer and serializes concurrent calls with a mutex.
 *
 * @attention Complete the Init/CreateHandle/ConfigHandle sequence before
 * calling this interface.
 * @attention srcAddr and dstAddr must point to valid buffers, and
 * dataLen must satisfy 16 <= dataLen <= 1MB (1024*1024).
 * @attention hCipher must be a configured 0-15 valid handle returned by this
 * module, and @ref SU_CIPHER_ConfigHandle must have been called.
 * @attention This call overwrites the cached enDataLen value in the handle
 * with the provided dataLen.
 * @attention Encrypt/decrypt calls are serialized at module scope. If parameter
 * configuration or start processing fails, treat it as a process-level fault and
 * avoid continuing to use this module in the same
 * process.
 *
 */
int SU_CIPHER_Decrypt(int hCipher, unsigned int * srcAddr, unsigned int * dstAddr, unsigned int dataLen);

/**
 * Error Code.
 */
#define REINIT				-10	/**< Repeat initialization */
#define INIT_FAILED			-11	/**< Initialization failed */
#define FAILED_GETHANDLE	-12 /**< Failed to get handle */
#define INVALID_PARA		-13	/**< Invalid parameter */
#define SET_PARA_FAILED		-14 /**< Failed to set parameters */
#define FAILURE				-15 /**< Operation failed */
#define SET_DATALEN_ERR		-16	/**< Invalid data length */
#define EXIT_ERR			-17	/**< Module exit failed */
#define UNINIT				-18	/**< Module not initialized */
#define FAILED_DESHANDLE	-19 /**< Failed to destroy handle */

/**
 * @}
 */
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __SU_CIPHER_H__ */
