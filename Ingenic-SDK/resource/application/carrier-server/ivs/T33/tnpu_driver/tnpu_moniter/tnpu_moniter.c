#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/select.h>

#include "tnpu_ioctl.h"

int main(int argc, char *argv[])
{
    int ret;
    tnpu_read_comamnd_t cmd;
    tnpu_read_version_t version;
    tnpu_read_ratio_t ratio;
    fd_set read_fds;
    struct timeval timeout;


    int fd = open("/dev/ingenic-npu", O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Open /dev/ingenic-npu failed: %s\n", strerror(errno));
        return 1;
    }

    version.cmd = TNPU_READ_VERSION;
    ret = read(fd, &version, sizeof(version.cmd));
    if (ret != sizeof(version.cmd)) {
        if (ret < 0)
            fprintf(stderr, "Read tnpu version failed: %s\n", strerror(errno));
        else
            fprintf(stderr, "Read tnpu version failed: ret=%d\n", ret);
        close(fd);
        return ret < 0 ? ret : 1;
    }

    printf("<TNPU> driver version=0x%x\n\n", version.version);
    fflush(stdout);

    cmd = TNPU_READ_DUTY_INIT;
    ret = read(fd, &cmd, sizeof(cmd));
    if (ret != sizeof(cmd)) {
        if (ret < 0)
            fprintf(stderr, "Init tnpu duty monitor failed: %s\n", strerror(errno));
        else
            fprintf(stderr, "Init tnpu duty monitor failed: ret=%d\n", ret);
        close(fd);
        return ret < 0 ? ret : 1;
    }

    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(STDIN_FILENO, &read_fds);
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;
        ret = select(STDIN_FILENO + 1, &read_fds, NULL, NULL, &timeout);
        if (ret < 0) {
            fprintf(stderr, "Wait input failed: %s\n", strerror(errno));
            close(fd);
            return 1;
        }
        if (ret > 0) {
            char ch = getchar();
            if (ch == 'q') {
                break;
            }
        }
        ratio.cmd = TNPU_READ_DUTY_SHOW;
        ret = read(fd, &ratio, sizeof(ratio));
        if (ret != sizeof(ratio)) {
            if (ret < 0)
                fprintf(stderr, "Read tnpu duty ratio failed: %s\n", strerror(errno));
            else
                fprintf(stderr, "Read tnpu duty ratio failed: ret=%d\n", ret);
            close(fd);
            return ret < 0 ? ret : 1;
        }

        printf("\033[A\r<TNPU> Duty ratio = %.2f%%  \n",
                ratio.all ? ((double)ratio.run * 100.0) / ratio.all : 0.0);
        fflush(stdout);
    }

    cmd = TNPU_READ_DUTY_STOP;
    ret = read(fd, &cmd, sizeof(cmd));
    if (ret != sizeof(cmd)) {
        if (ret < 0)
            fprintf(stderr, "Stop tnpu duty monitor failed: %s\n", strerror(errno));
        else
            fprintf(stderr, "Stop tnpu duty monitor failed: ret=%d\n", ret);
        close(fd);
        return ret < 0 ? ret : 1;
    }
    close(fd);
    return 0;
}
