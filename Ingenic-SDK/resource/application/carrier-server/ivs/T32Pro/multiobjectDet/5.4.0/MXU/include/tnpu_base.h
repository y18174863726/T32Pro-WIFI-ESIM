#ifndef __TNPU_BASE_H__
#define __TNPU_BASE_H__

#include <stdint.h>
#include <stdlib.h>

#include "tnpu_ioctl.h"
#include "tnpu_bo.h"

#define TNPU_DDR_OFFSET                 (0x80000000)
#define TNPU_CCU_PADDR                  (0x12700000)
#define TNPU_CVA_PADDR                  (0x15030000)
#define TNPU_ORAM_DMA_PADDR             (0x15050000)
#define TNPU_LUT_PADDR                  (0x15060000)
#define TNPU_NNA_PADDR                  (0x15070000)
#define TNPU_DRAM_PADDR                 (0x150b0000)
#define TNPU_SIMD_DMA_PADDR             (0x150c0000)
#define TNPU_ORAM_PADDR        	        (0x15100000)
#define TNPU_DRAM_SIZE                  (0x2000)

/* CTL */
// #define TNPU_JOB_BACKGROUND          /* in tnpu_ioctl.h */

/* DEVICE */
// #define TNPU_TASK_DEVICE_V0          /* in tnpu_ioctl.h */
// #define TNPU_TASK_DEVICE_V1          /* in tnpu_ioctl.h */
// #define TNPU_TASK_DEVICE_CSC         /* in tnpu_ioctl.h */
// #define TNPU_TASK_DEVICE_LUT         /* in tnpu_ioctl.h */
// #define TNPU_TASK_DEVICE_NNA         /* in tnpu_ioctl.h */

/* NICE */
// #define TNPU_TASK_NICE_LOW           /* in tnpu_ioctl.h */
// #define TNPU_TASK_NICE_MEDIUM        /* in tnpu_ioctl.h */
// #define TNPU_TASK_NICE_HIGH          /* in tnpu_ioctl.h */

#ifdef __cplusplus
extern "C" {
#endif

/* tnpu_wait_t :
 *	unsigned int             id;
 *	unsigned long long       seqno;
 *	unsigned int             timeout_us;
 */
typedef tnpu_ioctl_wait_t    tnpu_wait_t;


/* tnpu_submit_t :
 *	unsigned int             device[2];
 *	unsigned int             pc[2];
 *	unsigned int             arg[2][4];
 *	int                      nice;
 *	int                      oram;
 *	unsigned int             ctl;
 *	tnpu_wait_t              wait;
 */
typedef tnpu_ioctl_submit_t  tnpu_submit_t;



/* Configure dynamic library link libraries for TNPU */
/* If vaddr is NULL, it will be loaded from the current directory.
 *
 * If there are other dependencies in the dynamic library,
 *             they will be searched and loaded from the current directory.
 */
tnpu_ret_t tnpu_load(const char *name, void *vaddr, unsigned int *sharelib_id);
tnpu_ret_t tnpu_unload(unsigned int sharelib_id);

/* TNPU task core */
tnpu_ret_t tnpu_submit(tnpu_submit_t *submit);
tnpu_ret_t tnpu_submit_chain(tnpu_submit_t *submit, unsigned int chain_num);
tnpu_ret_t tnpu_wait(tnpu_wait_t *wait);

/* Used to record the current timer counter value. */
tnpu_ret_t tnpu_get_timer(uint64_t *timeri_cnt_value);

/* Create CMA to avoid frequent memory migration */
tnpu_ret_t tnpu_create_bo_pool(unsigned int size);
tnpu_ret_t tnpu_destroy_bo_pool(void);
unsigned int tnpu_bo_pool_avail(void);
unsigned int tnpu_bo_pool_size(void);
tnpu_ret_t  tnpu_continuous_mem_pool_add(unsigned int paddr, unsigned int size);
unsigned int tnpu_continuous_mem_pool_size(void);

/* Return the version of the library */
unsigned int tnpu_lib_version(void);

/* Other */
tnpu_ret_t tnpu_ctx_init(void);   // unnecessary
void tnpu_ctx_deinit(void); // unnecessary

#ifdef __cplusplus
}
#endif

#endif // __TNPU_BASE_H__
