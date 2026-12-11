#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../ingenic_lzma.h"

#define LZMA_DEVICE "/dev/jz_lzma"

int main(int argc, char *argv[])
{
    struct lzma_file_info file_info;
    struct stat input_stat;
    int fd;

    if (argc != 4) {
        fprintf(stderr, "usage: %s CHANNEL INPUT OUTPUT\n", argv[0]);
        return EXIT_FAILURE;
    }
    file_info.channel = (char)strtol(argv[1], NULL, 10);
    if (file_info.channel < 0 || file_info.channel > 1) {
        fprintf(stderr, "CHANNEL must be 0 or 1\n");
        return EXIT_FAILURE;
    }
    if (stat(argv[2], &input_stat) != 0 || input_stat.st_size < 0) {
        perror("stat input");
        return EXIT_FAILURE;
    }
    file_info.input_name = argv[2];
    file_info.output_name = argv[3];
    file_info.size = input_stat.st_size;
    fd = open(LZMA_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open /dev/jz_lzma");
        return EXIT_FAILURE;
    }
    if (ioctl(fd, IOCTL_LAMA_WORK, &file_info) != 0) {
        perror("ioctl IOCTL_LAMA_WORK");
        close(fd);
        return EXIT_FAILURE;
    }
    close(fd);
    return EXIT_SUCCESS;
}
