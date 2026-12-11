#include<crc32.h>

static const unsigned int crc_table[8] = {
        0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL,
        0x076dc419L, 0x706af48fL, 0xe963a535L, 0x9e6495a3L,
};

unsigned int crc32(const unsigned int *p, unsigned int len)
{
        int i = 0;
        unsigned int crc = crc_table[0];

        for(i = 0; i < len; i++){
                crc ^= *p++;
                crc = crc ^ crc_table[crc & 0x7];
        }

        return crc;
}
