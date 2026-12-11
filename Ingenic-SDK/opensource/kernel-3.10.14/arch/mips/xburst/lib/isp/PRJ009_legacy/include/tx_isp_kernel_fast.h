#ifndef __TX_ISP_KERNEL_FAST__
#define __TX_ISP_KERNEL_FAST__


int tx_isp_kernel_resize(void);
int tx_isp_kernel_prepare(void);
int frame_channel_open_fast(uint32_t chn_num);
int tx_isp_raw_fs_prepare_vinum(int vinum);

long tx_isp_unlocked_ioctl_first(unsigned int cmd, unsigned long arg);
long isp_core_tunning_unlocked_ioctl_fast(int vinum, unsigned int get_or_set, unsigned int cmd, unsigned long arg);

#endif /* __TX_ISP_KERNEL_FAST__ */
