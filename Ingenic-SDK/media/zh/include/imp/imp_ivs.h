/*
 * IMP智能视频分析头文件。
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_IVS_H__
#define __IMP_IVS_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

#include <imp/imp_common.h>

/**
 * @file
 * IMP IVS模块
 */

#define IMP_IVS_DEFAULT_TIMEOUTMS		(-1)

/**
 * @defgroup IMP_IVS
 * @ingroup imp
 * @brief IVS智能分析通用接口API
 *
 * @section concept 1 相关概念
 * IMP IVS 通过IVS通用接口API调用实例化的IMPIVSInterface以将智能分析算法嵌入到SDK中来分析SDK中的frame图像。
 *
 * @subsection IMPIVSInterface 1.1 IMPIVSInterface
 * IMPIVSInterface 为通用算法接口，具体算法通过实现此接口并将其传给IMP IVS达到在SDK中运行具体算法的目的。\n
 * 一个channel有且仅为单个算法实例的载体，必须将具体实现的通用算法接口传给具体的channel才能在SDK中运行算法。	\n
 * IMPIVSInterface 成员param为成员函数init的参数。 \n
 * IMP_IVS会在传给成员函数ProcessAsync参数的frame时对其进行外部加锁，ProcessAsync必须在使用完frame后调用IMP_IVS_ReleaseData释放frame，以免死锁。
 *
 * @section ivs_usage 2 使用方法
 * 以移动侦测算法为例，函数的具体实现见sample-move_c.c文件\n
 * step.1 初始化系统，可调用示例中的sample_system_init()函数。\n
 * 整个应用程序只能初始化系统一次，若之前初始化了，这儿不需要再初始化。\n
 * step.2 初始化framesource \n
 * 若算法所使用的framesource通道已创建，直接使用已经创建好的通道即可。\n
 * 若算法所使用的framesource通道未创建，可调用示例中的sample_framesource_init(IVS_FS_CHN, &fs_chn_attr)创建。\n
 * step.3 创建ivs具体算法通道组。\n
 * 多个算法可以共用一个通道组，也可以分别使用通道组，具体见sample_ivs_move_init()。\n
 * @code
 * int sample_ivs_move_init(int grp_num)
 * {
 *  	int ret = 0;
 *
 *		ret = IMP_IVS_CreateGroup(grp_num);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_CreateGroup(%d) failed\n", grp_num);
 *			return -1;
 *		}
 *		return 0;
 * }
 * @endcode
 * step.4 绑定算法通道组和framesource通道组
 * @code
 *	IMPCell framesource_cell = {DEV_ID_FS, IVS_FS_CHN, 0};
 *	IMPCell ivs_cell = {DEV_ID_IVS, 0, 0};
 *	ret = IMP_System_Bind(&framesource_cell, &ivs_cell);
 *	if (ret < 0) {
 *		IMP_LOG_ERR(TAG, "Bind FrameSource channel%d and ivs0 failed\n", IVS_FS_CHN);
 *		return -1;
 *	}
 * @endcode
 * step.5 启动framesource和算法。建议算法通道号和算法编号一致，以便可以直接对应当前操作哪一个算法。
 * @code
 *	IMP_FrameSource_SetFrameDepth(0, 0);
 *	ret = sample_framesource_streamon(IVS_FS_CHN);
 *	if (ret < 0) {
 *		IMP_LOG_ERR(TAG, "ImpStreamOn failed\n");
 *		return -1;
 *	}
 *	ret = sample_ivs_move_start(0, 0, &inteface);
 *	if (ret < 0) {
 *		IMP_LOG_ERR(TAG, "sample_ivs_move_start(0, 0) failed\n");
 *		return -1;
 *	}
 * @endcode
 *
 * step.6 获取算法结果 \n
 * Polling结果、获取结果和释放结果必须严格对应，不能中间有中断;
 * 只有Polling结果正确返回，获取到的结果才会被更新，否则获取到的结果无法预知。
 * @code
 *	for (i = 0; i < NR_FRAMES_TO_IVS; i++) {
 *		ret = IMP_IVS_PollingResult(0, IMP_IVS_DEFAULT_TIMEOUTMS);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_PollingResult(%d, %d) failed\n", 0, IMP_IVS_DEFAULT_TIMEOUTMS);
 *			return -1;
 *		}
 *		ret = IMP_IVS_GetResult(0, (void **)&result);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_GetResult(%d) failed\n", 0);
 *			return -1;
 *		}
 *		IMP_LOG_INFO(TAG, "frame[%d], result->ret=%d\n", i, result->ret);
 *
 *		ret = IMP_IVS_ReleaseResult(0, (void *)result);
 *		if (ret < 0) {
 *			IMP_LOG_ERR(TAG, "IMP_IVS_ReleaseResult(%d) failed\n", 0);
 *			return -1;
 *		}
 *	}
 * @endcode
 * step.7 释放资源
 * @code
 *  sample_ivs_move_stop(0, inteface);
 *  sample_framesource_streamoff(1);
 *  IMP_System_UnBind(&framesource_cell, &ivs_cell);
 *  sample_ivs_move_exit(0);
 *  sample_framesource_exit(IVS_FS_CHN);
 *  sample_system_exit();
 * @endcode
 * @{
 */

/**
 * ivs 的通用接口
 */
typedef struct IMPIVSInterface IMPIVSInterface;

/**
 * IVS算法接口回调表。
 */
struct IMPIVSInterface {
	void  *param;													/**< 输入参数，param 与 paramSize 必须同时为 NULL/0 或同时有效 */
	int   paramSize;												/**< 参数空间大小，单位：byte */
	IMPPixelFormat pixfmt;											/**< 算法要求的输入图像格式 */
	int  (*init)(IMPIVSInterface *inf);								/**< 初始化函数，可使用 param/paramSize 完成算法初始化 */
	void (*exit)(IMPIVSInterface *inf);								/**< 注销函数，释放算法私有资源 */
	int  (*preProcessSync)(IMPIVSInterface *inf, IMPFrameInfo *frame);/**< 同步预处理函数；在视频链路输入线程中同步执行，不能长时间阻塞或等待同一链路推进；SDK不会对传入frame额外加锁，因此无需调用 IMP_IVS_ReleaseData；preProcessSync 和 processAsync 至少实现一个，返回值：>=0 正确，<0 错误 */
	int  (*processAsync)(IMPIVSInterface *inf, IMPFrameInfo *frame);/**< 异步处理函数；在SDK为该通道创建的IVS处理线程中执行；SDK调用前会额外锁住frame，使用完后必须尽快调用 IMP_IVS_ReleaseData(frame->virAddr) 解锁；preProcessSync 和 processAsync 至少实现一个；返回值：0 检测并产出新结果，1 跳帧且不更新结果，-1 错误 */
	int  (*getResult)(IMPIVSInterface *inf, void **result);			/**< 获取结果资源；在调用 IMP_IVS_GetResult 的用户线程中同步执行，若外部需要调用 IMP_IVS_GetResult，则必须实现 */
	int  (*releaseResult)(IMPIVSInterface *inf, void *result);		/**< 释放结果资源；在调用 IMP_IVS_ReleaseResult 的用户线程中同步执行，若外部需要调用 IMP_IVS_ReleaseResult，则必须实现 */
	int	 (*getParam)(IMPIVSInterface *inf, void *param);			/**< 获得算法参数；若外部需要调用 IMP_IVS_GetParam 则应实现 */
	int	 (*setParam)(IMPIVSInterface *inf, void *param);			/**< 算法自行定义的参数更新回调；通过 IMP_IVS_SetParam 更新参数时，接口不会直接调用它，而是先把新参数拷贝到创建通道时提供的参数缓冲区，由算法后续处理 */
	int	 (*flushFrame)(IMPIVSInterface *inf);						/**< 停止接收或排空缓存时在调用 IMP_IVS_StopRecvPic 的用户线程中执行，用于释放由 processAsync 缓存的所有frame */
	void *priv;														/**< 算法私有上下文，仅供算法实现内部使用 */
};

/**
 * 创建通道组
 *
 * @fn int IMP_IVS_CreateGroup(int GrpNum);
 *
 * @param[in] GrpNum IVS功能对应的通道组号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 重复创建同一组时，接口直接返回成功；首次创建还会分配一块共享帧缓存。
 * @attention 调用方必须保证 0 <= GrpNum < NR_MAX_IVS_GROUPS，等于或超过边界值不属于有效输入。
 */
int IMP_IVS_CreateGroup(int GrpNum);

/**
 * 销毁通道组
 *
 * @fn int IMP_IVS_DestroyGroup(int GrpNum);
 *
 * @param[in] GrpNum IVS功能对应的通道组号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 重复销毁同一组时，接口直接返回成功；销毁后还会释放对应共享帧缓存。
 * @attention 调用方必须保证 0 <= GrpNum < NR_MAX_IVS_GROUPS，等于或超过边界值不属于有效输入。
 */
int IMP_IVS_DestroyGroup(int GrpNum);
/**
 * 创建IVS功能对应的通道
 *
 * @fn int IMP_IVS_CreateChn(int ChnNum, IMPIVSInterface *handler);
 *
 * @param[in] ChnNum 通道号
 *
 * @param[in] handler IVS功能句柄
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 成功创建后，接口会准备同步资源并启动算法处理线程；若算法初始化回调存在且返回失败，则创建失败。
 *
 * @attention 典型IVS顺序为：@ref IMP_IVS_CreateGroup -> @ref IMP_IVS_CreateChn ->
 * @ref IMP_IVS_RegisterChn -> @ref IMP_System_Bind -> @ref IMP_IVS_StartRecvPic ->
 * @ref IMP_IVS_PollingResult / @ref IMP_IVS_GetResult / @ref IMP_IVS_ReleaseResult ->
 * @ref IMP_IVS_StopRecvPic -> @ref IMP_System_UnBind -> @ref IMP_IVS_UnRegisterChn ->
 * @ref IMP_IVS_DestroyChn -> @ref IMP_IVS_DestroyGroup。
 * @attention 算法参数指针与参数长度必须匹配；preProcessSync 和 processAsync 至少实现一个；若要走结果获取流程，还应实现 getResult 和 releaseResult。
 * @attention 调用方必须保证 0 <= ChnNum < NR_MAX_IVS_CHANNEL，等于或超过边界值不属于有效输入。
 * @attention SDK仅保存 handler 指针，不拷贝结构体；从CreateChn成功到DestroyChn结束，
 * 调用方必须保持 handler 及其 param 缓冲区有效。
 */
int IMP_IVS_CreateChn(int ChnNum, IMPIVSInterface *handler);

/**
 * 销毁IVS功能句柄对应的通道
 *
 * @fn int IMP_IVS_DestroyChn(int ChnNum);
 *
 * @param[in] ChnNum 通道号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 接口会直接 cancel/join 处理线程，并调用算法退出回调释放算法私有资源。
 *
 * @attention 典型销毁顺序为先 @ref IMP_IVS_StopRecvPic ，再解除上游绑定、
 * @ref IMP_IVS_UnRegisterChn ，最后销毁通道；不要在接收和处理线程仍可能投递结果时直接销毁。
 * @attention 建议先停止接收图像并从Group注销后再销毁，以避免算法仍持有缓存frame或结果资源。
 * @attention 调用时不得仍有未通过 IMP_IVS_ReleaseData 解锁的processAsync帧，
 * 或未通过 IMP_IVS_ReleaseResult 释放的结果资源。
 * @attention 只能销毁由 @ref IMP_IVS_CreateChn 成功创建且尚未销毁的通道。
 */
int IMP_IVS_DestroyChn(int ChnNum);

/**
 * 注册通道到通道组
 *
 * @fn int IMP_IVS_RegisterChn(int GrpNum, int ChnNum);
 *
 * @param[in] GrpNum IVS功能对应的通道组号
 *
 * @param[in] ChnNum IVS功能对应的通道号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 将号为Chnnum的通道注册到号为Grpnum通道组中。
 * @remark 接口记录通道所属的组号；若通道原先已注册到其他组，也会改为新的组号。
 * @attention 调用前必须已成功创建目标Group和目标通道；不要在运行中把已注册通道改挂到其他Group。
 * @attention 已经 @ref IMP_IVS_StartRecvPic 后不要重新注册通道；如需改Group，应先停止接收并解除绑定。
 * @attention GrpNum 和 ChnNum 都必须小于对应 NR_MAX_IVS_* 边界值。
 */
int IMP_IVS_RegisterChn(int GrpNum, int ChnNum);

/**
 * 从通道组注消通道
 *
 * @fn int IMP_IVS_UnRegisterChn(int ChnNum);
 *
 * @param[in] ChnNum IVS功能对应的通道号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 接口仅清除通道记录的 group_index，不会额外停止算法线程或释放缓存frame。
 * @attention 注销前应先 @ref IMP_IVS_StopRecvPic 并解除 @ref IMP_System_Bind 关系；
 * 注销本身不会阻止上游继续送帧，也不会回收未释放的结果对象。
 * @attention 调用方必须保证 0 <= ChnNum < NR_MAX_IVS_CHANNEL，等于或超过边界值不属于有效输入。
 */
int IMP_IVS_UnRegisterChn(int ChnNum);

/**
 * 通道开始接收图像
 *
 * @fn int IMP_IVS_StartRecvPic(int ChnNum);
 *
 * @param[in] ChnNum 通道号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 通道号为Chnnum的IVS功能通道开始接收图像做智能分析。
 * @remark 接口仅将通道标记为开始接收；重复调用直接返回成功，也不会额外校验通道是否已注册到Group。
 * @attention 调用前应已创建Group、创建通道、注册通道并完成上游 @ref IMP_System_Bind；
 * 否则通道即使标记为开始接收，也可能没有有效图像输入。
 * @attention Start后不要修改 handler、算法参数缓冲区或绑定关系；需要调整时先Stop并确认结果已释放。
 * @attention 调用方必须保证 0 <= ChnNum < NR_MAX_IVS_CHANNEL，等于或超过边界值不属于有效输入。
 */
int IMP_IVS_StartRecvPic(int ChnNum);

/**
 * 通道停止接收图像
 *
 * @fn int IMP_IVS_StopRecvPic(int ChnNum);
 *
 * @param[in] ChnNum 通道号
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 通道号为Chnnum的IVS功能通道停止接收图像，暂停智能分析。
 * @remark 若算法实现了 flushFrame，接口会在停止时尽量等待同步点并调用它释放由 processAsync 缓存的frame；最长约等待1秒，超时后返回。
 * @attention Stop只停止后续接收，不会自动释放已经通过 @ref IMP_IVS_GetResult 返回给调用方的结果；
 * 销毁或注销前仍需完成 Get/Release 配对。
 * @attention 调用方必须保证 0 <= ChnNum < NR_MAX_IVS_CHANNEL，等于或超过边界值不属于有效输入。
 */
int IMP_IVS_StopRecvPic(int ChnNum);

/**
 * 阻塞判断是否可以获得IVS功能已计算出的智能分析结果
 *
 * @fn int IMP_IVS_PollingResult(int ChnNum, int timeoutMs);
 *
 * @param[in] ChnNum IVS功能对应的通道号
 *
 * @param[in] timeoutMs 最大等待时间，单位ms; IMP_IVS_DEFAULT_TIMEOUTMS:库内部默认的等待时间,0:不等待,>0:用户设定的等待时间,<0:接口约等待10秒，并非一直阻塞
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 只有该通道创建时参数IMPIVSInterface结构体中ProcessAsync函数成员返回0时，即实际检测正常返回时，此Polling函数才返回成功
 * @remark timeoutMs == 0 时只尝试一次；timeoutMs > 0 使用相对毫秒超时；
 * timeoutMs < 0 固定等待约10秒，不是无限等待。
 *
 * @attention 调用前应先启动对应通道接收图像。该接口成功返回后，通常再调用
 * @ref IMP_IVS_GetResult 获取结果.
 * @attention 成功返回会消费一个结果信号；同一通道的 Polling/Get/Release
 * 流程应由调用方串行化。
 * @attention 如果成功Polling后不调用 @ref IMP_IVS_GetResult ，该次结果信号已经被消费，
 * 后续再Polling只会等待新的结果。
 */
int IMP_IVS_PollingResult(int ChnNum, int timeoutMs);

/**
 * 获得IVS功能计算出的智能分析结果
 *
 * @fn int IMP_IVS_GetResult(int ChnNum, void **result);
 *
 * @param[in] ChnNum IVS功能对应的通道号
 *
 * @param[out] result IVS功能对应的通道号输出的结果，返回此通道对应的智能分析算法结果指针，外部不需要分配空间。
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 根据不同IVS功能绑定的通道,输出其对应的结果.
 *
 * @attention 调用前应先保证 IMP_IVS_PollingResult 成功返回，且通道对应算法必须实现 getResult。
 * @attention result 必须为有效输出指针；返回结果的所有权由算法回调定义，
 * 使用后应按同一通道调用 IMP_IVS_ReleaseResult。
 * @attention 不要跨通道释放结果，也不要在 @ref IMP_IVS_StopRecvPic 或
 * @ref IMP_IVS_DestroyChn 之后继续使用已取得但未释放的结果指针。
 */
int IMP_IVS_GetResult(int ChnNum, void **result);

/**
 * 释放IVS功能计算出的结果资源
 *
 * @fn int IMP_IVS_ReleaseResult(int ChnNum, void *result);
 *
 * @param[in] ChnNum IVS功能对应的通道号
 *
 * @param[in] result IVS功能对应的通道号输出的结果
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 根据不同IVS功能绑定的通道,释放其输出的结果资源.
 *
 * @attention 必须与 IMP_IVS_GetResult 成对使用，并传入原始结果指针；通道对应算法必须实现 releaseResult。
 * @attention 每个结果指针只释放一次；释放后调用方不得继续访问该指针。
 */
int IMP_IVS_ReleaseResult(int ChnNum, void *result);

/**
 * 释放传给Datacallback的参数frame
 *
 * @fn int IMP_IVS_ReleaseData(void *virAddr);
 *
 * @param[in] virAddr 需要解锁的frame虚拟地址，通常传入 frame->virAddr
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 必须使用此函数释放传给 processAsync 的frame参数，否则会造成死锁。
 * @remark 此接口仅供算法提供商使用，算法使用客户无须关注。
 *
 * @attention 只用于释放Data callback中传入的frame地址，不用于释放
 * @ref IMP_IVS_GetResult 返回的结果指针.
 * @attention 对同一 frame->virAddr 只能调用一次；若 processAsync 缓存frame，
 * 必须由算法在释放缓存时调用本接口解锁。
 */
int IMP_IVS_ReleaseData(void *virAddr);

/**
 * 获取通道算法参数
 *
 * @fn int IMP_IVS_GetParam(int chnNum, void *param);
 *
 * @param[in] chnNum IVS功能对应的通道号
 * @param[out] param 算法参数输出缓冲区指针
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 接口依赖算法回调 getParam；若未实现则返回失败。
 * @attention param 必须指向调用方提供的有效输出缓冲区，大小和布局由算法回调定义。
 */
int IMP_IVS_GetParam(int chnNum, void *param);

/**
 * 设置通道算法参数
 *
 * @fn int IMP_IVS_SetParam(int chnNum, void *param);
 *
 * @param[in] chnNum IVS功能对应的通道号
 * @param[in] param 算法参数虚拟地址指针
 *
 * @retval 0 成功
 * @retval -1 失败
 *
 * @remark 接口会按创建通道时提供的参数大小直接复制到参数缓冲区，并标记参数待生效；
 * 真正的 setParam 回调会在后续视频链路处理线程中、下一帧处理前执行。
 *
 * @attention param 不能为空，且其内容布局必须与创建通道时提供的参数缓冲区一致。
 * @attention 只有创建通道时提供了非NULL的 handler->param 且 paramSize > 0，
 * 本接口才会保存参数数据。
 */
int IMP_IVS_SetParam(int chnNum, void *param);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_IVS_H__ */
