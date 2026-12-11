#include <syslog.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <getopt.h>
#include <limits.h>

#define MAX_TAG_SIZE (64 * 1024)
#define HALF_TAG_SIZE (MAX_TAG_SIZE / 2)
#define SEGMENT_SIZE (4 * 1024)
#define MAX_CMDLINE_LENGTH 1024
#define MAX_HEAD_SIZE 4 /* head size for each segment */
#define TAG_HEAD						0xa108c309
#define TAG_END							0x55aacc33

#define TAG_INFO_OFFSET					0
#define TAG_INFO_SIZE					SEGMENT_SIZE /* 4K bytes */
#define SENSOR_INIT_OFFSET				(TAG_INFO_OFFSET + TAG_INFO_SIZE)
#define SENSOR_INIT_MAX_SIZE				SEGMENT_SIZE /* 4K bytes */
#define CMDLINE_OFFSET					(SENSOR_INIT_OFFSET + SENSOR_INIT_MAX_SIZE)
#define CMDLINE_MAX_SIZE				SEGMENT_SIZE /* 4K bytes */
#define ENV_OFFSET					(CMDLINE_OFFSET + CMDLINE_MAX_SIZE)
#define ENV_MAX_SIZE					SEGMENT_SIZE /* 4K bytes */
#define BOOTINFO_OFFSET					(ENV_OFFSET + ENV_MAX_SIZE)
#define BOOTINFO_MAX_SIZE				SEGMENT_SIZE /* 4K bytes */
#define FWINFO_OFFSET					(HALF_TAG_SIZE - FWINFO_MAX_SIZE)
#define FWINFO_MAX_SIZE					SEGMENT_SIZE /* the last 4K bytes */
#define TAG_SIZE					MAX_TAG_SIZE

static const char g_fwinfo_head[4] = {'F', 'W', 'I', 'F'};

static void usage(void)
{
	printf("Usage:\n");
	printf("get_fwinfo <fw file path>\n");
}

int get_fwinfo(const char *tag_path, char *fwinfo, int max_size)
{
	uint8_t *wr_buf = (uint8_t *)malloc(MAX_TAG_SIZE);
	if (wr_buf == NULL) {
		printf("malloc tag buffer failed:%s\n", strerror(errno));
		return -1;
	}
	memset(wr_buf, 0xff, MAX_TAG_SIZE);

	int tag_fd = open(tag_path, O_RDWR);
	if (tag_fd < 0) {
		printf("%s can't be read: %s\n", tag_path, strerror(errno));
		return -1;
	}

	int tag_len = read(tag_fd, wr_buf, MAX_TAG_SIZE);
	if (tag_len < 0) {
		printf("read tag file failed:%s\n", strerror(errno));
		return -1;
	} else if (tag_len == 0) {
		printf("empty tag file\n");
		return -1;
	} else if (tag_len != TAG_SIZE) {
		printf("invalid tag size:%d\n", tag_len);
		return -1;
	}

	/* verify valid tag or not */
	if (*(uint32_t *)wr_buf != TAG_HEAD) {
		printf("invalid tag head\n");
		return -1;
	}

	if (*(uint32_t *)(wr_buf + TAG_SIZE - 4) != TAG_END) {
		printf("invalid tag end\n");
		return -1;
	}

	uint8_t *fwinfo_p = wr_buf + FWINFO_OFFSET;
	uint32_t *fwinfo_head_p = (uint32_t *)&g_fwinfo_head;
	if (*(uint32_t *)fwinfo_p != *fwinfo_head_p) {
		printf("Invalid fwinfo\n");
		return -1;
	}

	strncpy(fwinfo, (char *)fwinfo_p + MAX_HEAD_SIZE, max_size - 1);

	return 0;
}

int main(int argc, char *argv[])
{
	int ret;

	if (argc != 2) {
		usage();
		return 0;
	}

	char fwinfo[2048];
	ret = get_fwinfo(argv[1], fwinfo, 2048);
	if (ret < 0) {
		printf("Invalid fwinfo\n");
	}

	printf("%s\n", fwinfo);

	return 0;
}
