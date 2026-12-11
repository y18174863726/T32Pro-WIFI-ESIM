#include "lib_base.h"
#include "lib_tx_isp.h"

struct tx_isp_fs_device {
	/* the common parameters */
	struct tx_isp_subdev sd;
	spinlock_t slock;
};

#define miscdev_to_frame_chan_misc(mdev) (container_of((mdev), frame_chan_misc_t, misc))

typedef struct frame_chan_misc {
    struct miscdevice misc;
	char name[32];
	void *data; /* 存放底层传过来的framechan */
} frame_chan_misc_t;

int frame_channel_misc_register(int chn, char *name, void *data);
void frame_channel_misc_deregister(int chn, char *name);
int fs_channel_open_fast(uint32_t chn_num);
int frame_channel_open_fast(uint32_t chn_num);
