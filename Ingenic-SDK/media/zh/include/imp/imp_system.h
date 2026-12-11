/*
 * IMP系统头文件。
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
 * IMP系统模块头文件
 */

/**
 * @defgroup imp IMP（Ingenic Media Platform）
 */

/**
 * @defgroup IMP_System
 * @ingroup imp
 * @brief 系统控制模块，包括IMP的基础功能以及模块间绑定的相关功能
 * @section concept 1 相关概念
 * 系统控制主要实现连接各模块，定义数据流的功能。以下是一些重要概念：
 *
 * @subsection device 1.1 Device（设备）
 * 设备是完成某一（类）功能的集合。如FrameSource完成FrameSource数据的输出，编码器完成视频编码或者图像编码的功能。FrameSource和编码器均属于设备。\n
 * 设备只是一个集合的概念，并不是具体的数据流节点。
 *
 * @subsection group 1.2 Group（组）
 * 组是一路数据输入的最小单位。一个设备可以有多个组，每个组只能接收一路数据输入。组可以有多路输出（@ref output ）。\n
 * 组也是具体“功能”的容器，可以详见@ref channel 部分的解释。
 *
 * @subsection output 1.3 Output（输出）
 * 输出是一个组的一路数据输出的最小单位。一个组可以有多个输出，每个输出只能输出一路数据。
 *
 * @subsection cell 1.4 Cell（单元）
 * 单元指包含了设备、组、输出信息的集合，以 @ref IMPCell 的数据结构呈现。\n
 * 单元主要用来绑定（@ref bind）。根据设备、组、输出的定义，输出作为数据输出的节点，而组作为数据输入的节点。\n
 * 绑定时，数据输出节点的单元索引到输出，数据输入节点的单元索引到输入的组（因此作为数据输入的单元，输出是一个无意义值）。
 *
 * @subsection channel 1.5 Channel（通道）
 * 通道通常指一个单一功能的单元，通道在创建（实例化）时被指定具体功能。\n
 * 例如：\n
 * * 对于编码器，一个通道完成一路H.264编码或者JPEG编码的功能，具体的编码功能（类型、参数）在通道创建时指定
 * * 对于IVS，一个通道完成一个具体的算法功能，具体的算法类型参数在通道创建时指定
 * * 对于OSD，有一个同通道类似的概念区域，一个区域是一个具体的叠加区域，可以是PIC（图像）、COVER（遮挡）等
 * * 对于FrameSource，一个通道输出一路原始图像，FrameSource的通道实际上就是组
 *
 * 通道作为功能单元，通常需要注册到组中（FrameSource除外），才能接收到数据。通道注册到组中后，会得到组输入的数据。\n
 * 不同设备的组可注册的通道数也不同。
 *
 * @section bind 2 模块绑定
 * 两个组经过绑定连接后，源组的数据会自动发到目的组。\n
 * 由于组是数据输入的最小单元，输出是数据输出的最小单元，因此IMP_System_Bind(IMPCell *srcCell, IMPCell *dstCell)的两个参数中srcCell的deviceID, groupID, outputID是有效的
 * 而dstCell仅deviceID和groupID有效，outputID作为数据输入是无意义的。\n
 * 下图是绑定示例。
 * @image html system_bind0.jpg
 * 在上图中，实现了FrameSource的一路输出绑定到编码器的一个组。
 * 在编码器组中注册了两个通道，因此编码器组有H.264和JPEG两路输出。
 * 参考代码：
 * @code
 * IMPCell fs_chn0 = {DEV_ID_FS, 0, 0};			// FrameSource deviceID:DEV_ID_FS groupID:0 outputID:0
 * IMPCell enc_grp0 = {DEV_ID_ENC, 0, 0};		// 编码器 deviceID:DEV_ID_ENC groupID:0 outputID:0, enc_grp0 的第三个参数无意义。
 * int ret = IMP_System_Bind(&fs_chn0, &enc_grp0);
 * if (ret < 0)
 *     printf("Bind FrameSource Channel0 and Encoder Group0 failed\n");
 * @endcode
 * 绑定将系统的数据流串接起来，根据不同的产品功能需求，绑定策略也可能不同。
 *
 * 以下是典型双路码流产品应用绑定的示意图：
 *
 * @image html typical_application.png
 *
 * 上图中，FrameSource有两路输出，分别是通道0主码流(1280x720)和通道1从码流(640x360)。\n
 * * 主码流：FrameSource的通道0绑定到OSD组.0，OSD组.0绑定到编码器组.0。其中：
 *   * OSD组.0 注册了两个区域，分别用来显示时间戳和字符串信息
 *   * 编码器组.0 注册了两个通道，分别进行H.264编码和JPEG编码。其中JPEG编码通道的图像大小如果不等于输入设置（FrameSource的通道0），在非直通下就会进行缩放，达到任意分辨率抓拍的目的，
 * * 从码流：FrameSource的通道1绑定到IVS组.0，IVS组.0绑定到OSD组.1，OSD组.1绑定到编码器组.1。其中：
 *   * IVS组.0 注册了一个通道，用来进行移动侦测
 *   * OSD组.1 注册了两个区域，分别用来显示时间戳和字符串信息
 *   * 编码器组.1 注册了一个通道，进行H.264编码
 *   * IVS绑定在OSD之前，是因为OSD的时间戳可能造成IVS移动侦测的误判
 *
 * 参考代码：\n
 * 主码流数据流绑定：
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
 * 从码流数据流绑定：
 * @code
 * IMPCell fs_chn1_output0 = {DEV_ID_FS, 1, 0};
 * IMPCell ivs_grp0 = {DEV_ID_IVS, 0, 0};
 * IMPCell osd_grp1 = {DEV_ID_OSD, 1, 0};
 * IMPCell enc_grp1 = {DEV_ID_ENC, 1, 0};
 *
 * int ret = IMP_System_Bind(&fs_chn1_output0, &ivs_grp0);
 * if (ret < 0)
 *     printf("Bind FrameSource Channel1 and IVS Group0 failed\n");
 *
 * int ret = IMP_System_Bind(&ivs_grp0, &osd_grp1);
 * if (ret < 0)
 *     printf("Bind IVS Group0 and OSD Group1 failed\n");
 *
 * int ret = IMP_System_Bind(&osd_grp1, &enc_grp1);
 * if (ret < 0)
 *     printf("Bind OSD Group1 and Encoder Group1 failed\n");
 *
 * @endcode
 *
 * @attention 建议所有的绑定操作在系统初始化时进行。
 * @attention 在FrameSource使能后，绑定和解绑操作不能动态调用，需要禁用FrameSource后才可进行解绑。
 * @attention 销毁组要在解绑之后才能进行。
 *
 * 绑定可以呈树状结构，下图是一个例子：
 * @image html different_output.png
 * 上图中，FrameSource的通道1（组.1）后端分别绑定了两个组，分别从输出0和输出1输出数据。本例中这样绑定的好处是，IVS组可以与OSD组.1并行工作。
 * @attention 此例中的绑定方式可能对普通移动侦测造成影响，因此普通移动侦测不建议采用这种方式。
 *
 * @{
 */

/**
 * IMP系统版本号定义.
 */
typedef struct {
	char aVersion[64];	/**< IMP系统版本号字符串缓冲区，最大长度为64byte（含结束符） */
} IMPVersion;

/* IMP 刷Cache 方向定义 */
typedef enum {
       DMA_BIDIRECTIONAL = 0,
       DMA_TO_DEVICE = 1,
       DMA_FROM_DEVICE = 2,
       DMA_NONE = 3,
} IMPBufFlushCacheDir;

/**
 * @fn int IMP_System_Init(void)
 *
 * IMP系统初始化.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 此API会初始化IMP全局资源，并准备各IMP模块共用的系统层.
 *
 * @attention 典型启动顺序为：IMP_ISP_Open -> IMP_ISP_AddSensor
 * -> IMP_ISP_EnableSensor -> IMP_System_Init -> 创建FrameSource/Encoder/OSD等业务模块。
 * ISP Open/AddSensor/EnableSensor 属于系统初始化前的Sensor准备流程，不要被理解为
 * “所有IMP接口都必须在本接口之后调用”。
 * @attention 本接口初始化FrameSource、OSD、Encoder等全局模块状态；调用前如需调整
 * OSD池大小、编码多进程等全局选项，应先完成对应的Set接口配置。不要重复初始化。
 */
int IMP_System_Init(void);

/**
 * @fn int IMP_System_Exit(void)
 *
 * IMP系统去初始化.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 此API会释放由 @ref IMP_System_Init 初始化的IMP全局资源.
 *
 * @attention 调用前应先停止取流/编码线程，释放所有已获取但未归还的Frame或Stream，
 * 再按业务链路反向执行Stop/Disable、UnBind、UnRegister/Destroy Channel/Group。
 * @attention 典型退出顺序为：停止获取码流 -> IMP_FrameSource_DisableChn
 * -> IMP_System_UnBind -> 销毁Encoder/FrameSource/OSD资源 -> IMP_System_Exit
 * -> IMP_ISP_DisableTuning -> IMP_ISP_DisableSensor -> IMP_ISP_DelSensor
 * -> IMP_ISP_Close。若退出后需要再次使用IMP，应重新调用 @ref IMP_System_Init。
 */
int IMP_System_Exit(void);

/**
 * @fn int64_t IMP_System_GetTimeStamp(void)
 *
 * 获得IMP系统的时间戳，单位：us。
 *
 * @retval 时间（us）
 *
 * @remarks 返回值使用IMP系统时间基准，单位：us.
 *
 * @attention 查询时间戳前应先调用 @ref IMP_System_Init.
 */
int64_t IMP_System_GetTimeStamp(void);

/**
 * @fn int IMP_System_RebaseTimeStamp(int64_t basets)
 *
 * 设置IMP系统的时间戳，单位：us。
 *
 * @param[in] basets 基础时间。
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口会将IMP时间戳重新设置到指定的 us 值.
 *
 * @attention 仅在所有依赖IMP时间戳的模块都可以接受时间基准变化时调用.
 */
int IMP_System_RebaseTimeStamp(int64_t basets);

/**
 * @fn uint32_t IMP_System_ReadReg32(uint32_t regAddr)
 *
 * 读取32bit寄存器的值。
 *
 * @param[in] regAddr 寄存器的物理地址。
 *
 * @retval 寄存器的值（32bit）
 *
 * @remarks 若读取失败，该接口返回 0.
 *
 * @attention 仅用于已明确说明的物理寄存器。读取无效或不支持的地址可能影响
 * 系统行为.
 */
uint32_t IMP_System_ReadReg32(uint32_t regAddr);

/**
 * @fn void IMP_System_WriteReg32(uint32_t regAddr, uint32_t value)
 *
 * 向32bit寄存器中写值。
 *
 * @param[in] regAddr 寄存器的物理地址。
 * @param[in] value 要写入的值。
 *
 * @retval 无
 *
 * @remarks 该接口不返回状态值，失败信息通过SDK日志输出.
 *
 * @attention 在不明确寄存器的含义之前请谨慎调用此API，否则可能会导致系统错误。
 */
void IMP_System_WriteReg32(uint32_t regAddr, uint32_t value);

/**
 * @fn int IMP_System_GetVersion(IMPVersion *pstVersion)
 *
 * 获取IMP系统版本号.
 *
 * @param[out] pstVersion IMP系统版本号结构体指针.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 成功时会向pstVersion->aVersion写入形如“IMP-<SDK_VERSION>”的版本字符串。
 *
 * @attention pstVersion 必须是有效的输出指针.
 */
int IMP_System_GetVersion(IMPVersion *pstVersion);

/**
 * @fn const char* IMP_System_GetCPUInfo(void)
 *
 * 获取CPU型号信息.
 *
 * @retval CPU型号字符串.
 *
 * @remarks 返回值为SDK识别到的CPU型号字符串；若无法识别则返回 "Unknown".
 *
 * @attention 返回指针指向SDK内部静态数据，调用者不得修改或释放.
 */
const char* IMP_System_GetCPUInfo(void);

/**
 * @fn int IMP_System_Bind(IMPCell *srcCell, IMPCell *dstCell)
 *
 * 绑定源单元和目的单元.
 *
 * @param[in] srcCell 源单元指针.
 * @param[in] dstCell 目的单元指针.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 根据设备、组和输出的概念，每个设备可能有多个组，每个组可能有多个输出，
 * 组作为设备的输入接口，而输出作为设备的输出接口。因此绑定实际上是将输出设备的某
 * 个输出连接到输入设备的某个组上.
 * @remarks 绑定成功后，源单元（输出）产生的数据会自动传送到目的单元（组）.
 * @remarks srcCell 和 dstCell 都必须指向有效的 IMPCell 描述.
 * @remarks 接口只在调用期间读取两个IMPCell，成功后不会保存调用方结构体指针；
 * 但源/目的Group对应模块必须已经创建。srcCell->outputID 必须小于源Group输出数。
 *
 * @attention 建议在系统或模块初始化阶段完成绑定关系。典型顺序是先创建各模块的Group/Channel，
 * 再Bind，最后Enable/Start数据流，例如 IMP_FrameSource_CreateChn、
 * IMP_Encoder_CreateGroup/IMP_Encoder_CreateChn/IMP_Encoder_RegisterChn
 * 之后再绑定，最后 IMP_FrameSource_EnableChn 和 IMP_Encoder_StartRecvPic。
 * @attention 运行中的数据链路不应直接变更绑定，应先停止或禁用相关模块；源端输出ID和目的Group必须与模块实际创建状态一致。
 */
int IMP_System_Bind(IMPCell *srcCell, IMPCell *dstCell);

/**
 * @fn int IMP_System_UnBind(IMPCell *srcCell, IMPCell *dstCell)
 *
 * 解除源单元和目的单元的绑定.
 *
 * @param[in] srcCell 源单元指针.
 * @param[in] dstCell 目的单元指针.
 *
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该接口用于解除指定源单元和目的单元之间的绑定关系.
 * @remarks 接口只在调用期间读取两个IMPCell，不保存调用方结构体指针.
 *
 * @attention 两个指针都必须有效，并且应描述一个已存在的绑定关系。解除运行中
 * 数据链路的绑定前，应先停止获取码流、释放已获取的Stream/Frame，并停止或禁用相关模块；
 * 通常先Stop/Disable下游消费端，再UnBind，最后销毁Group/Channel。
 */
int IMP_System_UnBind(IMPCell *srcCell, IMPCell *dstCell);

/**
 * @fn int IMP_System_GetBindbyDest(IMPCell *dstCell, IMPCell *srcCell)
 *
 * 获取绑定在目的单元的源单元信息.
 *
 * @param[in] dstCell 目的单元指针.
 * @param[out] srcCell 源单元指针.
 *
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 成功时srcCell会返回当前绑定到dstCell的源端信息。
 *
 * @attention dstCell 和 srcCell 都必须是有效指针.
 * @attention srcCell 会被整体回填为源设备ID、源组ID以及源输出ID；调用方不需要预初始化其内容。
 */
int IMP_System_GetBindbyDest(IMPCell *dstCell, IMPCell *srcCell);

/**
 * @brief IMP_System_MemPoolRequest(int poolId, size_t size, const char *name);
 *
 * 在rmem 内存上申请内存池
 *
 * @param[in] poolId     申请的poolID.
 * @param[in] size		 申请大小.
 * @param[in] name		 pool名称.
 *
 * @retval    0			 成功.
 * @retval	  非0		 失败.
 *
 * @remarks
 * 视频内存池主要向媒体业务提供大块物理连续内存管理功能,负责内存的分配和回收,
 * 充分发挥内存缓存池的作用,让物理内存资源在各个媒体处理模块中合理使用.
 * 视频内存池建立在原rmem 内存RMEM（不由内核建立页表）的基础上进行大块内存管理,
 * 每申请一个内存池都是物理连续的内存，之后在该内存池上申请内存同样是申请物理连续的内存.
 * 若使用内存池，必须在系统初始化之前配置内存池大小，根据业务的不同,
 * 内存池申请的大小和数量不同。
 *
 * @attention 当模块需要从rmem内存池分配内存时，应在
 * @ref IMP_System_Init 前完成内存池配置。释放内存池前应确保所有使用者已停止
 * 并释放相关资源.
 */
int IMP_System_MemPoolRequest(int poolId, size_t size, char *name);

/**
 * @brief IMP_System_MemPoolFree
 *
 * @param[in] poolId:  释放rmem内存池内存
 *
 * @retval:  等于0, 成功
 * @retval:  小于0, 失败
 *
 * @attention: 内存池释放, 在码流运行时, 禁止释放,只有在所有资源退出后, 才能够进行释放
 * 且由于sdk中, 相关内存申请并不走内存池, 若频繁申请释放, 可能由于内存碎片导致申请
 * 失败的情况, 一般建议只有在需要rmem 内存用作他用时, 进行内存池释放
 * @attention: 成功释放后，接口还会清除FrameSource和编码器模块缓存的poolId绑定状态。
 */
int IMP_System_MemPoolFree(int poolId);

/**
 * @brief IMP_Buf_CreatePool
 * @param 创建用户端使用的rmem内存池
 * @param[in/out] poolID: 输出参数，创建成功后存放缓冲区池的ID，该poolID用于IMP_Buf_Alloc
 * @param[in] size: 缓冲区池的总内存大小（byte）
 * @param[in] name: 缓冲区池的名称
 * @param[in] alignsize: 缓冲区池的内存对齐大小（byte，通常为2的幂次）
 *
 * @retval:  成功，返回0
 * @retval:  失败，返回非0错误码
 *
 * @attention: poolID 和 name 都不能为空。创建的缓冲区池需通过
 * IMP_Buf_DestroyPool 主动销毁，否则会造成内存泄漏；alignsize需为非0且按
 * system_get_alignwidth() 对齐。
 * @attention: 返回的poolID是后续Alloc/Free/Destroy的主句柄，建议优先保存并使用该句柄。
 * @attention: name 仅在调用期间读取，返回后调用者可释放或复用该字符串。
 *
 */
int32_t IMP_Buf_CreatePool(uint32_t *poolID, uint32_t size, const char *name, uint32_t alignsize);

/**
 * @brief IMP_Buf_DestroyPool
 * @param 销毁用户端使用的rmem内存池
 * @param[in] poolID: 要销毁的缓冲区池ID（IMP_Buf_CreatePool创建的poolID）
 * @param[in] name: 缓冲区池的名称（用于校验，确保销毁正确的池）
 *
 * @retval:  成功，返回0
 * @retval:  失败，返回非0错误码
 *
 * @attention: 销毁前需确保池内所有已分配的缓冲区均已通过IMP_Buf_Free释放，否则会导致内存泄漏或程序异常。
 * @attention: 若poolID有效则优先按poolID定位并忽略name；仅在poolID无效时才尝试按name匹配。
 *
 */
int32_t IMP_Buf_DestroyPool(uint32_t poolID, const char *name);

/**
 * @brief IMP_Buf_Alloc
 * @param 申请IMP_Buf_CreatePool的内存池内存
 * @param[in] poolID: 要分配内存的缓冲区池ID（IMP_Buf_CreatePool创建的poolID）
 * @param[in] poolname: 缓冲区池的名称（用于校验）
 * @param[in] size: 要分配的内存块大小（byte）
 * @param[in] name: 分配的内存块名称（用于标识和调试）
 * @param[in] alignsize: 内存块的对齐大小（byte）
 *
 * @retval:  成功，返回分配的内存地址
 * @retval:  失败，返回NULL
 *
 * @attention: 分配的内存必须通过IMP_Buf_Free释放；alignsize需为非0且按system_get_alignwidth()对齐。
 * @attention: 若poolID有效则优先按poolID分配；若poolID和poolname都无法匹配到池，则会退回全局root pool分配。
 * @attention: name 必须为非NULL；poolname 在poolID无效时才用于查找池。两个字符串均只在调用期间读取。
 *
 */
void* IMP_Buf_Alloc(uint32_t poolID, const char *poolname, uint32_t size, const char *name, uint32_t alignsize);

/**
 * @brief IMP_Buf_Free
 * @param 释放IMP_Buf_CreatePool内存池内存
 * @param[in] poolID: 内存块所属的缓冲区池ID（IMP_Buf_CreatePool创建的poolID）
 * @param[in] addr: 要释放的内存地址（必须是从该池分配的有效地址）
 *
 * @retval:  成功，返回0
 * @retval:  失败，返回非0错误码
 *
 * @attention: 禁止重复释放同一地址、释放非该池分配的地址，否则会导致内存错误或程序崩溃。
 * @attention: 若poolID无效，会退回到全局地址搜索释放，功能上可用但开销更高。
 *
 */
int32_t IMP_Buf_Free(uint32_t poolID, void *addr);

/**
 * @brief IMP_Buf_Vaddr2Paddr
 * @param 将rmem缓冲区虚拟地址转换为物理地址
 * @param[in] vaddr: 由IMP_Buf_Alloc返回的缓冲区虚拟地址
 *
 * @retval:  成功，返回对应的物理地址
 * @retval:  失败，返回NULL
 *
 * @attention: vaddr必须位于IMP_Buf_CreatePool创建的缓冲区池内。
 *
 */
uint32_t IMP_Buf_Vaddr2Paddr(void *vaddr);

/**
 * @brief IMP_Buf_Paddr2Vaddr
 * @param 将rmem缓冲区物理地址转换为虚拟地址
 * @param[in] paddr: 由IMP_Buf_Vaddr2Paddr或其他有效途径获取的缓冲区物理地址
 *
 * @retval:  成功，返回对应的虚拟地址
 * @retval:  失败，返回NULL
 *
 * @attention: paddr必须位于IMP_Buf_CreatePool创建的缓冲区池内。
 *
 */
void *IMP_Buf_Paddr2Vaddr(uint32_t paddr);


/**
 * @brief IMP_Buf_FlushCache
 * @param 将rmem内存的数据和cache数据同步。
 * @param[in] vaddr: rmem缓冲区虚拟地址
 * @param[in] size: rmem缓冲区大小
 * @param[in] dir: Cache同步方向
 *
 * @retval:  成功 0
 *
 * @attention: vaddr必须是rmem地址，且rmem已经初始化。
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
