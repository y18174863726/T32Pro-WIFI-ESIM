#ifndef __RISCV_TISP_H__
#define __RISCV_TISP_H__

#include "config.h"
#include "lib_tisp.h"
#include <tx-isp-common.h>

/* 初始化：每 sensor 的参数、内存划分、VIC。 */
int isp_init(struct tx_isp_video_in **video_in, tisp_init_par_t *stTispInitPar);
/* 起流：帧模式、日志级别、每帧 3A 打印、开流、VIC start。 */
void isp_stream_on(void);
/* 二次测光示例：客户自己实现，在 3A 循环里逐帧调，到点自己做一次。 */
void isp_second_ae_process_custom(void);
/* 停机交接：AE 兜底、cache 刷新、停流、soft_ev 回写、结果打印。 */
void isp_stop_handover(void);

#endif /* __RISCV_TISP_H__ */
