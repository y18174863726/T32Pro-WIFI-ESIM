#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <locale.h>
#include <wchar.h>

#define MEM_DEV "/dev/mem"
#define RMEM_DEV "/dev/rmem"
#define CMD_LINE "/proc/cmdline"

unsigned long memparse(char *ptr, char **retptr)
{
    char *endptr;
    unsigned long long size = strtoull(ptr, &endptr, 0);

    switch (*endptr) {
    case 'G':
    case 'g':
        size *= 1024;
    case 'M':
    case 'm':
        size *= 1024;
    case 'K':
    case 'k':
        size *= 1024;
        endptr++;
    default:
        break;
    }

    if (retptr)
        *retptr = endptr;

    return size;
}

int main(int argc, char **argv)
{
    // 设置locale以支持中文
    setlocale(LC_ALL, "en_US.UTF-8");

    int ret = 0;
    int mem_fd = 0, rmem_fd = 0;
    FILE *cmdline_fd = NULL;
    char *pcCmdline = NULL, *p = NULL;
    int mem_size = 0, rmem_start = 0, rmem_size = 0;
    char *retptr = NULL;
    unsigned char* log_head;
    int log_offset = 0;
    int log_addr = 0;

    pcCmdline = (char *)malloc(1024);
    if (pcCmdline == NULL) {
        printf("malloc cmdline failed\n");
        return -1;
    }

    mem_fd = open(MEM_DEV, O_RDWR | O_SYNC);
    rmem_fd = open(RMEM_DEV, O_RDWR | O_SYNC);
    if (mem_fd <= 0 || rmem_fd <= 0) {
        printf("open %s %s failed\n", MEM_DEV, RMEM_DEV);
        free(pcCmdline);
        return -1;
    }

    cmdline_fd = fopen(CMD_LINE, "r");
    if (cmdline_fd == NULL) {
        perror("open cmdline failed");
        free(pcCmdline);
        close(mem_fd);
        close(rmem_fd);
        return -1;
    }

    fread(pcCmdline, 1024, 1, cmdline_fd);
    fclose(cmdline_fd);

    /* read kernel */
    p = strstr(pcCmdline, "mem=");
    if (p == NULL) {
        printf("mem parse error\n");
        free(pcCmdline);
        close(mem_fd);
        close(rmem_fd);
        return -1;
    }
    mem_size = memparse(p + 4, &retptr);

    p = strstr(pcCmdline, "rmem=");
    if (p == NULL) {
        printf("rmem parse error\n");
        free(pcCmdline);
        close(mem_fd);
        close(rmem_fd);
        return -1;
    }
    rmem_size = memparse(p + 5, &retptr);
    if (*retptr == '@')
        rmem_start = memparse(retptr + 1, NULL);

    printf("mem_size=0x%x, rmem_start=0x%x rmem_size=0x%x\n", mem_size, rmem_start, rmem_size);
    free(pcCmdline);

    void *kmem_vaddr = mmap(NULL, mem_size, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, 0x0);
    if (kmem_vaddr == MAP_FAILED) {
        printf("mem mmap failed\n");
        close(mem_fd);
        close(rmem_fd);
        return -2;
    }

    void *rmem_vaddr = mmap(NULL, rmem_size, PROT_READ | PROT_WRITE, MAP_SHARED, rmem_fd, rmem_start);
    if (rmem_vaddr == MAP_FAILED) {
        printf("rmem mmap failed\n");
        munmap(kmem_vaddr, mem_size);
        close(mem_fd);
        close(rmem_fd);
        return -2;
    }

    if (argc == 2) {
        log_addr = strtoul(argv[1], NULL, 16);
        if (log_addr == 0 || log_addr >= 256 * 1024 * 1024) {
            munmap(kmem_vaddr, mem_size);
            munmap(rmem_vaddr, rmem_size);
            close(mem_fd);
            close(rmem_fd);
            return -3;
        }

        if (log_addr < mem_size) {
            log_head = (unsigned char *)((unsigned long)kmem_vaddr + log_addr);
            printf("log in mem\n");
        } else if (log_addr >= rmem_start && log_addr < rmem_start + rmem_size) {
            log_head = (unsigned char *)((unsigned long)rmem_vaddr + (log_addr - rmem_start));
            printf("log in rmem\n");
        } else {
            printf("addr error\n");
            munmap(kmem_vaddr, mem_size);
            munmap(rmem_vaddr, rmem_size);
            close(mem_fd);
            close(rmem_fd);
            return -3;
        }
        printf("LOG_ADDR = 0x%X offset=0x%x\n", log_addr, log_addr - rmem_start);
    } else if (argc == 1) {
        log_addr = rmem_start + rmem_size - (32 * 1024);
        printf("LOG_ADDR = 0x%x\n", log_addr);
        log_head = (unsigned char *)((unsigned long)rmem_vaddr + rmem_size - (32 * 1024));
    } else {
        printf("argc error = %d\n", argc);
        munmap(kmem_vaddr, mem_size);
        munmap(rmem_vaddr, rmem_size);
        close(mem_fd);
        close(rmem_fd);
        return -4;
    }

    // 简化的打印逻辑 - 直接按字节输出，让终端处理编码
    int max_log_size = 32 * 1024;

    if (*(volatile unsigned int *)log_head == 0x474F4C52) {
        /* 新环：+0x00 magic('RLOG')、+0x04 widx 为累计写入字节数，正文从 +0x10 起 */
        unsigned int widx = *(volatile unsigned int *)(log_head + 4);
        int log_data = max_log_size - 16;
        unsigned int log_start;
        unsigned int log_end;

        if (widx > (unsigned int)log_data) {
            log_start = widx % log_data;
            log_end = log_start + log_data;
        } else {
            log_start = 0;
            log_end = widx;
        }

        for (; log_start < log_end; log_start++)
            putchar(log_head[16 + (log_start % log_data)]);
    } else {
        while (log_offset < max_log_size) {
            unsigned char c = log_head[log_offset];

            // 终止条件：遇到空字符或连续无效字符
            if (c == 0x00) {
                /* putchar('#'); */
                break;
            }

            // 直接输出字符，让终端处理编码
            putchar(c);

            log_offset++;

            // 如果连续多个字节都是0xFF，可能是无效数据区域
            if (log_offset > 10) {
                int all_ff = 1;
                int i;
                for (i = 0; i < 5; i++) {
                    if (log_head[log_offset - i] != 0xFF) {
                        all_ff = 0;
                        break;
                    }
                }
                if (all_ff) {
                    break;
                }
            }
        }
    }

    /* printf("\n"); // 最后换行 */

    munmap(kmem_vaddr, mem_size);
    munmap(rmem_vaddr, rmem_size);
    close(mem_fd);
    close(rmem_fd);

    return 0;
}
