/*
 * IMP System header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_SYSTEM_H__
#define __IMP_SYSTEM_H__

#include "imp_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * IMP System header file
 */

/**
 * @defgroup imp IMP(Ingenic Media Platform)
 */

/**
 * @defgroup IMP_System
 * @ingroup imp
 * @brief System module, including base services and inter-module binding.
 * @section concept 1 Concept
 * System control connects modules and defines data-flow relationships. Key concepts:

 *
 * @subsection device 1.1 Device
 * A Device represents a functional module. For example, FrameSource outputs video frames, and Encoder performs video or image encoding. \n
 * A Device is a logical collection, not a concrete data-flow node.
 *
 * @subsection group 1.2 Group
 * A Group is the smallest data-input unit. A Device can contain several Groups. Each Group has one input and can have multiple outputs (@ref output).
 * A Group also acts as a container for functional Channels. See @ref channel.
 *
 * @subsection output 1.3 Output
 * Output is the smallest data-output unit of a Group. A Group can contain several Outputs, and each Output produces one data stream.
 *
 * @subsection cell 1.4 Cell
 * Cell combines Device, Group, and Output information. See @ref IMPCell.\n
 * Cell is mainly used for Bind (@ref bind). Output identifies an output node, and Group identifies an input node.\n
 * During Bind, the source Cell uses Device, Group, and Output; the destination Cell uses Device and Group, while Output is ignored.
 *
 * @subsection channel 1.5 Channel
 * A Channel is a single functional unit. Its function is selected when the Channel is created.\n
 * For Encoder, a Channel performs H.264, JPEG, or another configured encoding function.
 * For IVS, a Channel runs one configured analysis algorithm.
 * For OSD, Region is the Channel-like concept. A Region is a concrete overlay area, such as PIC or COVER.\n
 *
 * For FrameSource, one Channel outputs one original image stream; the FrameSource Channel is represented as a Group.
 *
 * A Channel usually must be registered to a Group before receiving data, except for FrameSource.
 * The maximum number of registered Channels depends on the Device.
 *
 * @section bind 2 Bind
 * After two Groups are bound, data from the source Group is sent to the destination Group automatically.
 * In IMP_System_Bind(IMPCell *srcCell, IMPCell *dstCell), srcCell uses deviceID, groupID, and outputID,
 * while dstCell uses only deviceID and groupID because a Group is the input node. \n
 * The following figure shows a Bind example.
 *
 * @image HTML system_bind0.jpg
 * The image shows one FrameSource output bound to one Encoder Group.
 * The Encoder Group registers two Channels, so it outputs both H.264 and JPEG streams.
 *
 * Sample code in this situation:
 * @code
 * IMPCell fs_chn0 = {DEV_ID_FS, 0, 0};			//FrameSource deviceID:DEV_ID_FS groupID:0 outputID:0
 * IMPCell enc_grp0 = {DEV_ID_ENC, 0, 0};		//ENC deviceID:DEV_ID_ENC groupID:0 outputID:0; outputID is ignored for dstCell.
 * int ret = IMP_System_Bind(&fs_chn0, &enc_grp0);
 * if (ret < 0)
 *     printf("Bind FrameSource Channel0 and Encoder Group0 failed\n");
 * @endcode
 *
 * Data streams are connected through Bind. Binding strategy depends on the product data flow.
 * The following diagram shows a typical dual-stream product.
 *
 * @image html typical_application.png
 *
 * In the figure above, FrameSource has two outputs: Channel0 primary stream (1280x720) and Channel1 secondary stream (640x360).
 *
 * Main stream: FrameSource Channel0 binds to OSD Group0, and OSD Group0 binds to Encoder Group0.
 *	* OSD Group0 registers two Regions for timestamp and string overlays.
 *	* Encoder Group0 registers H.264 and JPEG Channels. If the JPEG output size differs from FrameSource Channel0, the JPEG Channel scales the image for capture when direct_mode=0 is applied.
 * Second stream: FrameSource Channel1 binds to IVS Group0, IVS Group0 binds to OSD Group1, and OSD Group1 binds to Encoder Group1.
 *	* IVS Group0 registers one Channel for motion detection.
 *	* OSD Group1 registers two Regions for timestamp and string overlays.
 *	* Encoder Group1 registers one H.264 Channel.
 *	* IVS is placed before OSD because OSD timestamps can affect motion detection.
 *
 *Main stream data stream Bind:
 * @code
 * Bind the main stream:
 * @code
 * IMPCell fs_chn0 = {DEV_ID_FS, 0, 0};
 * IMPCell osd_grp0 = {DEV_ID_OSD, 0, 0};
 * IMPCell enc_grp0 = {DEV_ID_ENC, 0, 0};
 * int ret = IMP_System_Bind(&fs_chn0, &osd_grp0);
 * if (ret < 0)
 *     printf("Bind FrameSource Channel0 and OSD Group0 failed\n");
 *
 * int ret = IMP_System_Bind(&osd_grp0, &enc_grp0);
 * if (ret < 0)
 *     printf("Bind OSD Group0 and Encoder Group0 failed\n");
 * @endcode
 * Bind the second stream:
 * @code
 * IMPCell fs_chn1_output0 = {DEV_ID_FS, 1, 0};
 * IMPCell osd_grp1 = {DEV_ID_OSD, 1, 0};
 * IMPCell enc_grp1 = {DEV_ID_ENC, 1, 0};
 * IMPCell fs_chn1_output1 = {DEV_ID_FS, 1, 1};
 * IMPCell ivs_grp0 = {DEV_ID_IVS, 0, 0};
 *
 * int ret = IMP_System_Bind(&fs_chn1_output0, &osd_grp1);
 * if (ret < 0)
 *     printf("Bind FrameSource Channel1 and OSD Group1 failed\n");
 *
 * int ret = IMP_System_Bind(&osd_grp1, &enc_grp1);
 * if (ret < 0)
 *     printf("Bind OSD Group1 and Encoder Group1 failed\n");
 *
 * int ret = IMP_System_Bind(&fs_chn1_output1, &ivs_grp0);
 * if (ret < 0)
 *     printf("Bind FrameSource Channel1 Output1 and IVS failed\n");
 * @endcode
 *
 * @attention It is recommended that all Bind operations are performed during system initialization.
 * @attention Bind and UnBind cannot be changed while FrameSource is enabled; disable FrameSource before UnBind.
 * @attention DestroyGroup can be processed after "UnBind".
 *
 * Bind can form a tree structure, as shown below.
 *
 * @image html different_output.png
 * In the image above, channel 1 (Group.1) of FrameSource binds two Groups through Output.0 and Output.1, allowing the IVS Group and OSD Group to run in parallel.
 * @attention This binding mode may affect normal motion detection and is not recommended for that use case.
 * @{
 */

/**
 * IMP Version definition.
 */
typedef struct {
	char aVersion[64];	/**< IMP version string buffer, with a maximum size of 64 bytes including the terminator */
} IMPVersion;

/* IMP cache flush direction definitions */
typedef enum {
	DMA_BIDIRECTIONAL = 0,
	DMA_TO_DEVICE = 1,
	DMA_FROM_DEVICE = 2,
	DMA_NONE = 3,
} IMPBufFlushCacheDir;

/**
 * @fn int IMP_System_Init(void)
 *
 * Initialize the IMP.
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks This API initializes IMP global resources and prepares the system
 * layer used by all IMP modules.
 *
 * @attention A typical startup sequence is IMP_ISP_Open -> IMP_ISP_AddSensor
 * -> IMP_ISP_EnableSensor -> IMP_System_Init -> create FrameSource/Encoder/OSD
 * business modules. ISP Open/AddSensor/EnableSensor are sensor-preparation steps
 * that happen before system init; do not interpret this API as "every IMP API must
 * be called after it".
 * @attention This API initializes global FrameSource, OSD, Encoder, and related
 * module state. Configure global options such as OSD pool size or encoder
 * multi-process mode before this call when those options are needed. Do not
 * initialize the system twice.
 */
int IMP_System_Init(void);

/**
 * @fn int IMP_System_Exit(void)
 *
 * Deinitialize the IMP.
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks This API releases IMP global resources that were initialized by
 * @ref IMP_System_Init.
 *
 * @attention Before calling this API, stop stream/encoding threads, release every
 * obtained Frame or Stream, then tear down the business path in reverse order:
 * Stop/Disable, UnBind, UnRegister/Destroy Channel/Group.
 * @attention A typical shutdown sequence is: stop stream consumers ->
 * IMP_FrameSource_DisableChn -> IMP_System_UnBind -> destroy
 * Encoder/FrameSource/OSD resources -> IMP_System_Exit ->
 * IMP_ISP_DisableTuning -> IMP_ISP_DisableSensor -> IMP_ISP_DelSensor ->
 * IMP_ISP_Close. To use IMP again after exit, call @ref IMP_System_Init again.
 */
int IMP_System_Exit(void);

/**
 * @fn int64_t IMP_System_GetTimeStamp(void)
 *
 * Get the current timestamp(unit is usec).
 *
 * @retval timestamp(usec).
 *
 * @remarks The timestamp uses the IMP system time base and is returned in
 * microseconds.
 *
 * @attention Call @ref IMP_System_Init before querying the timestamp.
 */
int64_t IMP_System_GetTimeStamp(void);

/**
 * @fn int IMP_System_RebaseTimeStamp(int64_t basets)
 *
 * Set the timestamp(usec).
 *
 * @param[in] basets Base timestamp.
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks This API rebases the IMP timestamp to the specified microsecond
 * value.
 *
 * @attention Rebase the timestamp only when all modules that consume IMP
 * timestamps can tolerate a time-base change.
 */
int IMP_System_RebaseTimeStamp(int64_t basets);

/**
 * @fn uint32_t IMP_System_ReadReg32(uint32_t regAddr)
 *
 * Read the register(32bit) value.
 *
 * @param[in] regAddr Physical address register
 *
 * @retval Value of the the register(32bit).
 *
 * @remarks If the register read fails, this API returns 0.
 *
 * @attention Use this API only for documented physical registers. Reading an
 * invalid or unsupported address may affect system behavior.
 */
uint32_t IMP_System_ReadReg32(uint32_t regAddr);

/**
 * @fn void IMP_System_WriteReg32(uint32_t regAddr, uint32_t value)
 *
 * Write the value to register(32bit).
 *
 * @param[in] regAddr Physical address
 * @param[in] value    Value to be written
 *
 * @retval void.
 *
 * @remarks This API does not return a status value; failures are reported by
 * the SDK log.
 *
 * @attention Use this API only when the register address and meaning are known; invalid access can cause system errors.
 */
void IMP_System_WriteReg32(uint32_t regAddr, uint32_t value);

/**
 * @fn int IMP_System_GetVersion(IMPVersion *pstVersion)
 *
 * Get the version of IMP library.
 *
 * @param[out] pstVersion Pointer to IMPVersion.
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks On success, this API writes a version string in the form IMP-<SDK_VERSION> into pstVersion->aVersion.
 *
 * @attention pstVersion must be a valid output pointer.
 */
int IMP_System_GetVersion(IMPVersion *pstVersion);

/**
 * @fn const char* IMP_System_GetCPUInfo(void)
 *
 * Get CPU model information.
 *
 * @retval CPU model string.
 *
 * @remarks The return value is the SDK-recognized CPU model string, or
 * "Unknown" when the CPU ID is not recognized.
 *
 * @attention The returned pointer refers to static SDK data and must not be
 * modified or freed by the caller.
 */
const char* IMP_System_GetCPUInfo(void);

/**
 * @fn int IMP_System_Bind(IMPCell *srcCell, IMPCell *dstCell)
 *
 * Bind the source Cell and the destination Cell.
 *
 * @param[in] srcCell The source Cell pointer.
 * @param[in] dstCell The destination Cell pointer.
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks According to the concepts of Device, Group and Output, Every Device might have several Groups, every Group several Outputs,
 * Group is the Device input interface, Output is the output interface, so Binding will be the process of linking the Device's Outputs to the Device's inputs.
 * @remarks After binding succeeds, data produced by the source Cell is
 * delivered to the destination Cell automatically.
 * @remarks Both srcCell and dstCell must point to valid IMPCell
 * descriptors.
 * @remarks The API reads the two IMPCell objects only during the call and does
 * not retain caller-owned structure pointers after success. The source and
 * destination group modules must already exist. srcCell->outputID must be
 * below the source group's output count.
 *
 * @attention It is recommended to establish binding relationships during system
 * or module initialization. A typical order is to create module groups/channels,
 * bind them, and then enable/start the data flow, for example after
 * IMP_FrameSource_CreateChn and
 * IMP_Encoder_CreateGroup/IMP_Encoder_CreateChn/IMP_Encoder_RegisterChn, then
 * call IMP_FrameSource_EnableChn and IMP_Encoder_StartRecvPic.
 * @attention Do not change a running data path until the related modules have
 * been stopped or disabled. The source output ID and destination group must match
 * the modules that were actually created.
 */
int IMP_System_Bind(IMPCell *srcCell, IMPCell *dstCell);

/**
 * @fn int IMP_System_UnBind(IMPCell *srcCell, IMPCell *dstCell)
 *
 * UnBind source Cell and the destination Cell.
 *
 * @param[in] srcCell The source Cell pointer.
 * @param[in] dstCell The destination Cell pointer.
 *
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks This API removes the binding relationship between the specified
 * source Cell and destination Cell.
 * @remarks The API reads the two IMPCell objects only during the call and does
 * not retain caller-owned structure pointers.
 *
 * @attention Both pointers must be valid and must describe an existing binding.
 * Before unbinding a running data path, stop stream consumers, release obtained
 * Stream/Frame objects, and stop or disable the related modules. Typically
 * stop/disable downstream consumers first, then unbind, then destroy
 * groups/channels.
 */
int IMP_System_UnBind(IMPCell *srcCell, IMPCell *dstCell);

/**
 * @fn int IMP_System_GetBindbyDest(IMPCell *dstCell, IMPCell *srcCell)
 *
 * Gets the source Cell information that is bound to the destination Cell.
 *
 * @param[in] dstCell The destination Cell pointer.
 * @param[out] srcCell The source Cell pointer.
 *
 *
 * @retval 0 Success.
 * @retval OtherValues Failure.
 *
 * @remarks On success, srcCell is filled with the source-side binding
 * information currently connected to dstCell.
 *
 * @attention dstCell and srcCell must both be valid pointers.
 * @attention srcCell is fully filled with the source device ID, source group
 * ID, and source output ID; callers do not need to preinitialize its contents.
 */
int IMP_System_GetBindbyDest(IMPCell *dstCell, IMPCell *srcCell);

/**
 * @brief IMP_System_MemPoolRequest(int poolId, size_t size, const char *name);
 *
 * Request memory pool on Rmem
 *
 * @param[in] poolId     ID of the application.
 * @param[in] size		 Request mempool size.
 * @param[in] name		 The Pool name.
 *
 * @retval	0			success.
 * @retval  OtherValues Failure.
 *
 * @remarks
 * Video memory pool mainly provides large physical continuous memory management function
 * for media business, which is responsible for memory allocation and recovery, and gives
 * full play to the role of memory buffer pool, so that physical memory resources can be
 * used reasonably in various media processing modules. The video memory pool is based on
 * the original reserved memory rmem (the page table is not created by the kernel) for
 * large memory management. Each application for a memory pool is physical continuous
 * memory, and then applying for memory on this memory pool is also applying for physical
 * continuous memory. If a memory pool is used, the size of the memory pool must be
 * configured before system initialization. The size and number of memory pool
 * applications vary according to different services.
 *
 * @attention Configure memory pools before @ref IMP_System_Init when modules
 * need to allocate from the reserved memory pool. Release the pool only after
 * all users of the pool have stopped and freed their resources.
 */
int IMP_System_MemPoolRequest(int poolId, size_t size, char *name);

/**
 * @brief IMP_System_MemPoolFree
 *
 * @param[in] poolId:  Release memory from the mempool rmem.
 *
 * @retval:  0, success
 * @retval:  < 0, failure
 *
 * @attention: Memory pool release is prohibited while the stream is running.
 * It can only be performed after all resources have been released.
 * Also note that in the SDK, some memory allocations do not use the memory pool.
 * Frequent allocation and release may cause allocation failures due to memory fragmentation.
 * In general, it is recommended to release the memory pool only when the rmem
 * memory is needed for other purposes.
 * @attention: On success, the API also clears the cached pool-ID associations kept by the FrameSource and Encoder modules.
 */
int IMP_System_MemPoolFree(int poolId);

/**
 * @fn int32_t IMP_Buf_CreatePool(uint32_t *poolID, uint32_t size, const char *name, uint32_t alignsize)
 *
 * @brief Create rmem memory pool for client side use
 *
 * @param[in/out] poolID: Output parameter, stores the ID of the created buffer pool after successful creation. This poolID is used for IMP_Buf_Alloc.
 * @param[in] size: Total memory size of the buffer pool (in bytes)
 * @param[in] name: Name of the buffer pool
 * @param[in] alignsize: Memory alignment size of the buffer pool (in bytes, usually a power of 2)
 *
 * @retval:  Success, returns 0
 * @retval:  Failure, returns non-zero error code
 *
 * @attention: poolID and name must both be non-NULL. The created buffer
 * pool must be actively destroyed via IMP_Buf_DestroyPool to avoid memory
 * leaks; alignsize must be non-zero and aligned to system_get_alignwidth().
 * @attention: The returned poolID is the primary handle for later alloc/free/destroy operations and should be preserved by the caller.
 * @attention: name is read only during the call and may be released or reused
 * by the caller after return.
 *
 */
int32_t IMP_Buf_CreatePool(uint32_t *poolID, uint32_t size, const char *name, uint32_t alignsize);

/**
 * @fn int32_t IMP_Buf_DestroyPool(uint32_t poolID, const char *name)
 *
 * @brief Destroy rmem memory pool used by client side
 *
 * @param[in] poolID: ID of the buffer pool to be destroyed (the poolID created by IMP_Buf_CreatePool)
 * @param[in] name: Name of the buffer pool (used for verification to ensure the correct pool is destroyed)
 *
 * @retval:  Success, returns 0
 * @retval:  Failure, returns non-zero error code
 *
 * @attention: Before destruction, ensure all allocated buffers in the pool have been released via IMP_Buf_Free; otherwise, it will cause memory leaks or program exceptions.
 * @attention: a valid poolID takes precedence and name is ignored; name lookup is attempted only when poolID is invalid.
 *
 */
int32_t IMP_Buf_DestroyPool(uint32_t poolID, const char *name);

/**
 * @fn void* IMP_Buf_Alloc(uint32_t poolID, const char *poolname, uint32_t size, const char *name, uint32_t alignsize)
 *
 * @brief Allocate memory from the rmem memory pool created by IMP_Buf_CreatePool
 *
 * @param[in] poolID: ID of the buffer pool to allocate memory from (the poolID created by IMP_Buf_CreatePool)
 * @param[in] poolname: Name of the buffer pool (used for verification)
 * @param[in] size: Size of the memory block to be allocated (in bytes)
 * @param[in] name: Name of the allocated memory block (used for identification and debugging)
 * @param[in] alignsize: Alignment size of the memory block (in bytes)
 *
 * @retval:  Success, returns the address of the allocated memory
 * @retval:  Failure, returns NULL
 *
 * @attention: Allocated memory must be released via IMP_Buf_Free, and alignsize must be non-zero and aligned to system_get_alignwidth().
 * @attention: a valid poolID takes precedence; if neither poolID nor poolname resolves to a pool, allocation falls back to the global root pool.
 * @attention: name must be non-NULL. poolname is used only when poolID is
 * invalid. Both strings are read only during the call.
 *
 */
void* IMP_Buf_Alloc(uint32_t poolID, const char *poolname, uint32_t size, const char *name, uint32_t alignsize);

/**
 * @fn int32_t IMP_Buf_Free(uint32_t poolID, void *addr)
 *
 * @brief Free memory from the rmem memory pool created by IMP_Buf_CreatePool
 *
 * @param[in] poolID: ID of the buffer pool to which the memory block belongs (the poolID created by IMP_Buf_CreatePool)
 * @param[in] addr: Address of the memory block to be released (must be a valid address allocated from this pool)
 *
 * @retval:  Success, returns 0
 * @retval:  Failure, returns non-zero error code
 *
 * @attention: Do not release the same address repeatedly or release an address not allocated from this pool; otherwise, it will cause memory errors or program crashes.
 * @attention: If poolID is invalid, the API falls back to a global address lookup, which works functionally but is slower.
 *
 */
int32_t IMP_Buf_Free(uint32_t poolID, void *addr);

/**
 * @brief Convert an rmem buffer virtual address to a physical address
 *
 * @param[in] vaddr: Buffer virtual address returned by IMP_Buf_Alloc
 *
 * @retval:  Success, returns the corresponding physical address
 * @retval:  Failure, returns NULL
 *
 * @attention: vaddr must belong to a buffer pool created by IMP_Buf_CreatePool.
 *
 */
uint32_t IMP_Buf_Vaddr2Paddr(void *vaddr);

/**
 * @brief Convert an rmem buffer physical address to a virtual address
 *
 * @param[in] paddr: Buffer physical address returned by IMP_Buf_Vaddr2Paddr or another valid source
 *
 * @retval:  Success, returns the corresponding virtual address
 * @retval:  Failure, returns NULL
 *
 * @attention: paddr must belong to a buffer pool created by IMP_Buf_CreatePool.
 *
 */
void *IMP_Buf_Paddr2Vaddr(uint32_t paddr);

/**
 * @brief IMP_Buf_FlushCache
 * @param Synchronize data between rmem memory and cache.
 * @param[in] vaddr: Virtual address of the rmem buffer
 * @param[in] size: Size of the rmem buffer
 * @param[in] dir: Cache synchronization direction
 *
 * @retval:  Success, returns 0
 *
 * @attention: vaddr must be an rmem address and rmem must be initialized.
 *
 */
int IMP_Buf_FlushCache(void *vaddr, size_t size, IMPBufFlushCacheDir dir);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_SYSTEM_H__ */
