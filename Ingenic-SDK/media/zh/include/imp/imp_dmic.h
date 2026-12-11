#ifndef __IMP_DMIC_H
#define __IMP_DMIC_H

#include <stdint.h>
#include "imp_audio.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * DMIC采样率。
 */
typedef enum {
	DMIC_SAMPLE_RATE_8000 = 8000,	/**< 8 kHz 采样率 */
	DMIC_SAMPLE_RATE_16000 = 16000,	/**< 16 kHz 采样率 */
	DMIC_SAMPLE_RATE_48000 = 48000,	/**< 48 kHz 采样率 */
} IMPDmicSampleRate;

/**
 * DMIC采样位宽。
 */
typedef enum {
	DMIC_BIT_WIDTH_16 = 16,	/**< 16bit 采样精度 */
	DMIC_BIT_WIDTH_24 = 24,	/**< 24bit 采样精度 */
} IMPDmicBitWidth;

/**
 * DMIC声道模式。
 */
typedef enum {
	DMIC_SOUND_MODE_MONO = 1,	/**< 单声道 */
	DMIC_SOUND_MODE_STEREO = 2,	/**< 立体声；接口不支持 */
} IMPDmicSoundMode;

/**
 * DMIC 输入设备属性。
 */
typedef struct {
	IMPDmicSampleRate samplerate;	/**< 采样率；当前枚举仅定义 8/16/48 kHz，算法路径按实际值计算帧时长 */
	IMPDmicBitWidth bitwidth;	/**< 采样精度；设备启用接口支持 16/24bit，AEC/NS/AGC/HPF算法路径仅支持16bit */
	IMPDmicSoundMode soundmode;	/**< 声道模式；接口仅支持 DMIC_SOUND_MODE_MONO */
	int frmNum;					/**< 设备侧缓存帧数；必须大于0，且后续 usrFrmDepth 不能超过该值 */
	int numPerFrm;				/**< 每帧采样点数；必须大于0，建议使用 10 ms 的整数倍，AEC/NS/AGC/HPF 路径依赖这一约束 */
	int chnCnt;					/**< 麦克风通道数；有效范围[1, 4]，超过4会失败，0没有实际采集意义 */
} IMPDmicAttr;

/**
 * DMIC 音频帧。
 */
typedef struct {
	IMPDmicBitWidth bitwidth;	/**< 采样精度；GetFrame时由SDK回填 */
	IMPDmicSoundMode soundmode;	/**< 声道模式；GetFrame时由SDK回填 */
	uint32_t *virAddr;		/**< 帧数据虚拟地址；SDK内部缓冲，Release后失效，调用方不得释放 */
	uint32_t phyAddr;		/**< 帧数据物理地址；当前软件路径通常不依赖该字段 */
	int64_t timeStamp;		/**< 时间戳，单位 us */
	int seq;				/**< 帧序号 */
	int len;				/**< 帧长度，单位：byte */
} IMPDmicFrame;

/**
 * DMIC 通道输出帧。
 */
typedef struct {
	IMPDmicFrame rawFrame;	/**< 原始采集帧；IMP_DMIC_GetFrame 成功时总会返回 */
	IMPDmicFrame aecFrame;	/**< AEC 处理后的帧；仅在 IMP_DMIC_EnableAec 成功后有效 */
} IMPDmicChnFrame;

/**
 * DMIC 通道参数。
 */
typedef struct {
	int usrFrmDepth;	/**< 用户可读取的缓存深度，取值范围 [2, frmNum] */
	int Rev;			/**< 保留；当前实现不读取，建议初始化为0 */
} IMPDmicChnParam;

/**
 * 单路麦克配置状态。
 */
typedef struct {
	int dmic_id;	/**< 麦克编号 */
	int dmic_en;	/**< 是否启用：0 表示关闭，非 0 表示开启 */
} DmicXInfo;

/**
 * 当前 SDK 约束：
 * 1. 仅提供 1 个 DMIC 设备（dmicDevId = 0）。
 * 2. 仅提供 1 个 DMIC 通道（dmicChnId = 0）。
 * 3. 调用方必须保证 dmicDevId == 0 且 dmicChnId == 0。
 */

/**
 * @fn int IMP_DMIC_SetUserInfo(int dmicDevId, int aecDmicId, int need_aec)
 * 记录用户对 DMIC 阵列和 AEC 的使用需求。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] aecDmicId 需要作为 AEC 主参考的麦克编号，当前有效范围为 0~3。
 * @param[in] need_aec 是否有 AEC 需求，0 表示不需要，1 表示需要。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 该接口只记录用户需求，不会实际开启 AEC。
 *
 * @attention 当前仅支持 dmicDevId == 0；aecDmicId 必须位于 [0, 3]。
 * need_aec 非0时按1记录。
 */
int IMP_DMIC_SetUserInfo(int dmicDevId, int aecDmicId, int need_aec);

/**
 * @fn int IMP_DMIC_SetPubAttr(int dmicDevId, IMPDmicAttr *attr)
 * 设置 DMIC 输入设备属性。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] attr 设备属性指针。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark attr->chnCnt 大于 4 时失败。
 * @remark attr->numPerFrm 应配置为 10 ms 的整数倍；否则后续 AEC/NS/AGC/HPF 功能可能无法启用。
 *
 * @attention attr 不能为NULL；需要在 IMP_DMIC_Enable 前调用。
 */
int IMP_DMIC_SetPubAttr(int dmicDevId, IMPDmicAttr *attr);

/**
 * @fn int IMP_DMIC_GetPubAttr(int dmicDevId, IMPDmicAttr *attr)
 * 获取 DMIC 输入设备属性。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[out] attr 设备属性输出指针。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention attr 必须是有效输出指针；当前实现会整体拷贝内部保存的设备属性。
 * @attention 通常在 @ref IMP_DMIC_SetPubAttr 后调用；若未设置过属性，返回的是SDK内部默认/残留状态，
 * 不应作为硬件实际配置依据。调用方必须保证 dmicDevId >= 0。
 */
int IMP_DMIC_GetPubAttr(int dmicDevId, IMPDmicAttr *attr);

/**
 * @fn int IMP_DMIC_Enable(int dmicDevId)
 * 启用 DMIC 输入设备。
 *
 * @param[in] dmicDevId DMIC 设备号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 重复启用同一设备时，接口直接返回成功。
 *
 * @attention 接口仅支持 dmicDevId == 0。PRJ008平台不支持此接口，不会真正启动DMIC。
 * 接口仅支持 DMIC_SOUND_MODE_MONO，且采样精度仅支持 16/24bit。
 */
int IMP_DMIC_Enable(int dmicDevId);

/**
 * @fn int IMP_DMIC_Disable(int dmicDevId)
 * 禁用 DMIC 输入设备。
 *
 * @param[in] dmicDevId DMIC 设备号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 重复禁用同一设备时，接口直接返回成功。
 * @remark 当前实现会通知并等待录音线程退出，反初始化DMIC设备，销毁设备级互斥锁和条件变量。
 *
 * @attention 禁用设备前应先禁用DMIC通道，并确保没有尚未Release的DMIC帧。
 */
int IMP_DMIC_Disable(int dmicDevId);

/**
 * @fn int IMP_DMIC_EnableChn(int dmicDevId, int dmicChnId)
 * 启用 DMIC 输入通道。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 重复启用同一通道时，接口直接返回成功。
 *
 * @attention 必须先成功调用 IMP_DMIC_Enable。典型顺序为
 * IMP_DMIC_SetPubAttr -> IMP_DMIC_Enable -> IMP_DMIC_SetChnParam
 * -> IMP_DMIC_EnableChn -> IMP_DMIC_GetFrame/IMP_DMIC_ReleaseFrame
 * -> IMP_DMIC_DisableChn -> IMP_DMIC_Disable。
 * @attention 调用方必须保证 0 <= dmicDevId < MAX_DMIC_DEV 且
 * 0 <= dmicChnId < MAX_DMIC_CHN。
 * @attention 若 usrFrmDepth 未正确配置到 [2, frmNum] 范围内，启用会失败。
 */
int IMP_DMIC_EnableChn(int dmicDevId, int dmicChnId);

/**
 * @fn int IMP_DMIC_DisableChn(int dmicDevId, int dmicChnId)
 * 禁用 DMIC 输入通道。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention 需要在设备和通道都处于启用状态时调用。调用前应停止取帧线程并释放所有
 * 通过 IMP_DMIC_GetFrame 获得但尚未 IMP_DMIC_ReleaseFrame 的帧。
 * @attention 调用方必须保证 0 <= dmicDevId < MAX_DMIC_DEV 且
 * 0 <= dmicChnId < MAX_DMIC_CHN。
 */
int IMP_DMIC_DisableChn(int dmicDevId, int dmicChnId);

/**
 * @fn int IMP_DMIC_SetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam)
 * 设置 DMIC 输入通道参数。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] chnParam 通道参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention chnParam 必须有效；需要在 IMP_DMIC_EnableChn 前调用。
 * @attention chnParam->usrFrmDepth 的有效范围为 [2, frmNum]。
 */
int IMP_DMIC_SetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam);

/**
 * @fn int IMP_DMIC_GetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam)
 * 获取 DMIC 输入通道参数。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[out] chnParam 通道参数输出指针。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention chnParam 必须为有效输出指针；需要在设备已启用后调用。
 * @attention 输出值是SDK内部保存的通道参数，只有成功返回后可信；调用方必须保证
 * dmicDevId >= 0 且 dmicChnId >= 0。
 */
int IMP_DMIC_GetChnParam(int dmicDevId, int dmicChnId, IMPDmicChnParam *chnParam);

/**
 * @fn int IMP_DMIC_GetFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPBlock block)
 * 获取 DMIC 音频帧。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[out] chnFrm 输出的音频帧。
 * @param[in] block 阻塞或非阻塞模式。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 成功时 chnFrm->rawFrame 总是有效；只有在 IMP_DMIC_EnableAec 成功后，chnFrm->aecFrame 才有效。
 * BLOCK 模式会等待内部音频队列可读，非阻塞模式无数据时返回失败。
 * @attention chnFrm 必须为有效输出指针。返回的帧缓冲由 SDK 管理，使用完成后必须调用
 * IMP_DMIC_ReleaseFrame 归还。
 */
int IMP_DMIC_GetFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPBlock block);

/**
 * @fn int IMP_DMIC_ReleaseFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm)
 * 释放通过 IMP_DMIC_GetFrame 或 IMP_DMIC_GetFrameAndRef 获取的音频帧。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] chnFrm 待归还的音频帧。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 接口会把 chnFrm 中记录的内部缓冲节点归还给DMIC通道。
 *
 * @attention 需要与原始获取到的 chnFrm 一一配对使用，不要自行修改其中的地址信息。
 * 调用后 rawFrame、aecFrame 以及 ref 中指向的同批数据均失效。
 */
int IMP_DMIC_ReleaseFrame(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm);

/**
 * @fn int IMP_DMIC_EnableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn)
 * 打开参考帧获取功能。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] audioAoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 成功后，可通过 IMP_DMIC_GetFrameAndRef 同时获取输入帧和参考帧。
 * @attention 需要在设备和通道启用后调用。audioAoDevId 和 aoChn 当前未参与实现检查，
 * 参考路径实际跟随当前DMIC内部配置。
 * @attention 该模式与 IMP_DMIC_EnableAec 互斥，不能同时开启。
 */
int IMP_DMIC_EnableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_DMIC_DisableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn)
 * 关闭参考帧获取功能。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] audioAoDevId 音频输出设备号。
 * @param[in] aoChn 音频输出通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention 需要与 IMP_DMIC_EnableAecRefFrame 配套使用。调用时设备和通道仍需保持启用。
 * @attention 调用前应停止使用 @ref IMP_DMIC_GetFrameAndRef 取新帧，并释放所有已取得的DMIC帧；
 * audioAoDevId 和 aoChn 当前不参与实现检查。
 */
int IMP_DMIC_DisableAecRefFrame(int dmicDevId, int dmicChnId, int audioAoDevId, int aoChn);

/**
 * @fn int IMP_DMIC_GetFrameAndRef(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPDmicFrame *ref, IMPBlock block)
 * 同时获取 DMIC 输入帧和参考帧。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[out] chnFrm 输入音频帧。
 * @param[out] ref 参考帧。
 * @param[in] block 阻塞或非阻塞模式。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark BLOCK 模式会等待内部音频队列可读，非阻塞模式无数据时返回失败。
 *
 * @attention chnFrm 和 ref 必须为有效输出指针；需要先成功调用 IMP_DMIC_EnableAecRefFrame。
 * @attention ref 与 chnFrm 对应同一批数据；当 chnFrm 被 IMP_DMIC_ReleaseFrame 归还后，ref 也随之失效。
 */
int IMP_DMIC_GetFrameAndRef(int dmicDevId, int dmicChnId, IMPDmicChnFrame *chnFrm, IMPDmicFrame *ref, IMPBlock block);

/**
 * @fn int IMP_DMIC_EnableAec(int dmicDevId, int dmicChnId, int aoDevId, int aoChId)
 * 启用 DMIC 回声消除功能。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] aoDevId 用作回声参考的音频输出设备号。
 * @param[in] aoChId 用作回声参考的音频输出通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 成功后，IMP_DMIC_GetFrame 返回的 aecFrame 才有效。
 * @attention 需要在设备和通道启用后调用。aoDevId 和 aoChId 当前未参与实现检查，
 * AEC参考路径实际跟随当前DMIC内部配置。
 * @attention numPerFrm 必须为 10 ms 的整数倍，且接口仅支持 16bit 采样精度。
 * @attention 该模式与 IMP_DMIC_EnableAecRefFrame 互斥，不能同时开启。
 */
int IMP_DMIC_EnableAec(int dmicDevId, int dmicChnId, int aoDevId, int aoChId);

/**
 * @fn int IMP_DMIC_DisableAec(int dmicDevId, int dmicChnId)
 * 关闭 DMIC 回声消除功能。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 接口会释放AEC句柄并关闭内部参考路径。
 *
 * @attention 需要与 IMP_DMIC_EnableAec 配套使用。调用时设备和通道仍需保持启用。
 */
int IMP_DMIC_DisableAec(int dmicDevId, int dmicChnId);

/**
 * @fn int IMP_DMIC_PollingFrame(int dmicDevId, int dmicChnId, unsigned int timeout_ms)
 * 等待 DMIC 音频帧就绪。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] timeout_ms 期望等待时间，单位 ms。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 接口未使用 timeout_ms，调用后会一直等待到音频数据准备好或出现错误。
 * @remark 当前实现只等待原始DMIC队列就绪，不会消费数据节点。
 * @attention 该接口成功返回后，可继续调用 IMP_DMIC_GetFrame 获取音频数据。
 */
int IMP_DMIC_PollingFrame(int dmicDevId, int dmicChnId, unsigned int timeout_ms);

/**
 * @fn int IMP_DMIC_SetVol(int dmicDevId, int dmicChnId, int dmicVol)
 * 设置 DMIC 输入音量。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] dmicVol 输入音量。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 有效范围为 [-30, 120]；超出范围时接口会自动截断。
 * @remark -30 表示静音，60 对应 0 dB，每增加或减少 1 表示 0.5 dB 步进。
 * @attention 该接口可直接覆盖当前音量，不需要先 Get 再 Set；它更新SDK保存的
 * 软件音量系数，不向DMIC设备下发ioctl。
 */
int IMP_DMIC_SetVol(int dmicDevId, int dmicChnId, int dmicVol);

/**
 * @fn int IMP_DMIC_GetVol(int dmicDevId, int dmicChnId, int *dmicVol)
 * 获取 DMIC 输入音量。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[out] dmicVol 音量输出指针。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention dmicVol 不能为空；输出为SDK内部软件音量值，只有成功返回后可信。
 * @attention 当前实现不要求设备/通道已启用，但调用方必须保证 dmicDevId >= 0 且
 * dmicChnId >= 0，并理解未设置过音量时返回的是内部默认值。
 */
int IMP_DMIC_GetVol(int dmicDevId, int dmicChnId, int *dmicVol);

/**
 * @fn int IMP_DMIC_SetGain(int dmicDevId, int dmicChnId, int dmicGain)
 * 设置 DMIC 输入增益。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[in] dmicGain 输入增益。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 有效范围为 [0, 31]；超出范围时接口会自动截断。
 * @attention 需要在设备启用后调用；调用方必须保证设备/通道号位于有效范围内。
 */
int IMP_DMIC_SetGain(int dmicDevId, int dmicChnId, int dmicGain);

/**
 * @fn int IMP_DMIC_GetGain(int dmicDevId, int dmicChnId, int *dmicGain)
 * 获取 DMIC 输入增益。
 *
 * @param[in] dmicDevId DMIC 设备号。
 * @param[in] dmicChnId DMIC 通道号。
 * @param[out] dmicGain 增益输出指针。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention dmicGain 不能为空；输出为SDK内部保存的增益值，只有成功返回后可信。
 * @attention 该接口不会重新从硬件读取寄存器；通常应在 @ref IMP_DMIC_SetGain 成功后使用。
 * 调用方必须保证 dmicDevId >= 0 且 dmicChnId >= 0。
 */
int IMP_DMIC_GetGain(int dmicDevId, int dmicChnId, int *dmicGain);

/**
 * @fn int IMP_DMIC_EnableNs(IMPDmicAttr *attr, int mode)
 * 启用噪声抑制功能。
 *
 * @param[in] attr 音频属性。
 * @param[in] mode 噪声抑制级别，建议使用 0~3。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark attr->numPerFrm 需要是 10 ms 的整数倍。当前实现固定作用于 dmicDevId=0, dmicChnId=0。
 * @remark 当 mode 超出范围时，接口按 3 处理；级别越高，降噪越强，但也更容易损失语音细节。
 * @attention attr 必须有效。AEC 处理链已经包含降噪能力；若已启用 AEC，通常无需再单独启用 NS。
 */
int IMP_DMIC_EnableNs(IMPDmicAttr *attr, int mode);

/**
 * @fn int IMP_DMIC_DisableNs(void)
 * 禁用噪声抑制功能。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 本接口固定清理 dmicDevId=0, dmicChnId=0 的NS状态；可作为幂等清理接口使用。
 * @attention 作为 IMP_DMIC_EnableNs 的配套清理接口使用；调用时不要并发启停同一DMIC通道的NS处理。
 */
int IMP_DMIC_DisableNs(void);

/**
 * @fn int IMP_DMIC_EnableAgc(IMPDmicAttr *attr, IMPAudioAgcConfig agcConfig)
 * 启用自动增益控制功能。
 *
 * @param[in] attr 音频属性。
 * @param[in] agcConfig 自动增益参数。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark attr->numPerFrm 需要是 10 ms 的整数倍。当前实现固定作用于 dmicDevId=0, dmicChnId=0。
 * @remark 增益过大可能导致失真或破音，请结合 IMPAudioAgcConfig 谨慎调节。
 * @attention attr 必须有效。AEC 处理链已经包含 AGC 能力；若已启用 AEC，通常无需再单独启用 AGC。
 */
int IMP_DMIC_EnableAgc(IMPDmicAttr *attr, IMPAudioAgcConfig agcConfig);

/**
 * @fn int IMP_DMIC_DisableAgc(void)
 * 禁用自动增益控制功能。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 当前实现固定关闭 dmicDevId=0, dmicChnId=0 的AGC状态。
 * @attention 作为 IMP_DMIC_EnableAgc 的配套清理接口使用；调用时DMIC设备应仍保持启用，
 * 否则当前内部状态复位路径会返回失败。不要并发启停同一DMIC通道的AGC处理。
 */
int IMP_DMIC_DisableAgc(void);

/**
 * @fn int IMP_DMIC_EnableHpf(IMPDmicAttr *attr)
 * 启用高通滤波功能。
 *
 * @param[in] attr 音频属性。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark attr->numPerFrm 需要是 10 ms 的整数倍。当前实现固定作用于 dmicDevId=0, dmicChnId=0。
 * @attention attr 必须有效。建议先通过 IMP_DMIC_SetHpfCoFrequency 设置截止频率；
 * 启用时会检查截止频率必须位于 [0, attr->samplerate]。
 * @attention AEC 处理链已经包含 HPF 能力；若已启用 AEC，通常无需再单独启用 HPF。
 */
int IMP_DMIC_EnableHpf(IMPDmicAttr *attr);

/**
 * @fn int IMP_DMIC_SetHpfCoFrequency(int cofrequency)
 * 设置高通滤波截止频率。
 *
 * @param[in] cofrequency 截止频率。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @attention 建议在 IMP_DMIC_EnableHpf 前完成配置。当前实现只保存数值，
 * 已启用HPF后再调用不会重新初始化现有滤波器。
 * @attention 截止频率必须在后续 @ref IMP_DMIC_EnableHpf 所用采样率范围内，即
 * [0, attr->samplerate]；负数或超过采样率会导致启用HPF失败。
 */
int IMP_DMIC_SetHpfCoFrequency(int cofrequency);

/**
 * @fn int IMP_DMIC_DisableHpf(void)
 * 禁用高通滤波功能。
 *
 * @retval 0 成功。
 * @retval 非0 失败。
 *
 * @remark 当前实现固定关闭 dmicDevId=0, dmicChnId=0 的HPF状态。
 * @attention 作为 IMP_DMIC_EnableHpf 的配套清理接口使用；调用时DMIC设备应仍保持启用，
 * 否则当前内部状态复位路径会返回失败。不要并发启停同一DMIC通道的HPF处理。
 */
int IMP_DMIC_DisableHpf(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif
