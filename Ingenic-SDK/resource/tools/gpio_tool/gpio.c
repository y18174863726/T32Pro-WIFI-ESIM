#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <string.h>
#include <ctype.h>
#include "gpio.h"

#define SHADOW_MODE
#define GETCHIPID (0x1300002c)

typedef enum {
	SOC_START = 0,
	SOC_T32,
	SOC_T32Pro,
	SOC_T33,
	SOC_T33_END,
} CPUID;

CPUID cpu_id = SOC_START;

struct gpio_parameter
{
    int gpio_pin;
    int group;
    int drive_strength;
    int gpio_pull;
    int function;
};

char *drive_com_tab[4] = {"ds_mode1", "ds_mode2", "ds_mode3", "ds_mode4"};
char *drive_com_tab1[4] = {"2ma", "4ma", "8ma", "12ma"};
char *pull_com_tab[3] = {"up", "down", "no"};
char *func_com_tab[7] = {"func0", "func1", "func2", "func3", "out0", "out1", "input"};

static int regrw(uint32 addr, uint32 *value, int is_write)
{
	void *map_base, *virt_addr;
	off_t target;
	unsigned page_size, mapped_size, offset_in_page;
	int fd, width = 32, ret = 0;

	target = addr;
	fd = open("/dev/mem", is_write ? (O_RDWR | O_SYNC) : (O_RDONLY | O_SYNC));
	if (fd < 0) {
		printf("open /dev/mem failed\n");
		return -1;
	}

	mapped_size = page_size = getpagesize();
	offset_in_page = (unsigned)target & (page_size - 1);
	if (offset_in_page + width > page_size) {
		/* This access spans pages.
		 * Must map two pages to make it possible: */
		mapped_size *= 2;
	}
	map_base = mmap(NULL,
			mapped_size,
			is_write ? (PROT_READ | PROT_WRITE) : PROT_READ,
			MAP_SHARED,
			fd,
			target & ~(off_t)(page_size - 1));
	if (map_base == MAP_FAILED) {
		printf("mmap failed\n");
		ret = -1;
		goto close_fd;
	}

	virt_addr = (char*)map_base + offset_in_page;

	if (!is_write)
		*value = *(volatile uint32*)virt_addr;
	else
		*(volatile uint32*)virt_addr = *value;

	if (munmap(map_base, mapped_size) == -1)
		printf("munmap failed\n");

close_fd:
	close(fd);

	return ret;
}

static int get_cpuinfo(uint32 addr, uint32 *value)
{
	return regrw(addr, value, 0);
}

void travers_table(struct gpio_parameter *gpio_par, char *str)
{
    int i;
    for (i = 0; i < 4; ++i)
    {
		if(cpu_id == SOC_T33) {
			if (strcasecmp(drive_com_tab[i], str) == 0)
			{
				gpio_par->drive_strength = i + 1;
				return;
			}
		}else {
			if (strcasecmp(drive_com_tab1[i], str) == 0)
			{
				gpio_par->drive_strength = i;
				return;
			}
		}
    }
    for (i = 0; i < 3; ++i)
    {
        if (strcasecmp(pull_com_tab[i], str) == 0)
        {
            gpio_par->gpio_pull = i;
            return;
        }
    }
    for (i = 0; i < 7; ++i)
    {
        if (strcasecmp(func_com_tab[i], str) == 0)
        {
            gpio_par->function = i;
            return;
        }
    }
}

int my_atoi(char *nptr)
{
    char *cp = NULL;
    int value = 0;
    for (cp = nptr; isdigit(*cp); ++cp)
    {
        value = value * 10 + (*cp - '0');
    }
    if (*cp)
        return -1;
    else
        return value;
}

void gpio_set_pull(struct gpio_parameter gpio_par)
{
    if (gpio_par.gpio_pull == 0)
    { /*pull up*/
        PxPDENC(gpio_base) = 1 << gpio_par.gpio_pin;
        PxPUENS(gpio_base) = 1 << gpio_par.gpio_pin;
    }
    else if (gpio_par.gpio_pull == 1)
    { /*pull down*/
        PxPUENC(gpio_base) = 1 << gpio_par.gpio_pin;
        PxPDENS(gpio_base) = 1 << gpio_par.gpio_pin;
    }
    else if (gpio_par.gpio_pull == 2)
    { /*UP and DOWN Disable*/
        PxPDENC(gpio_base) = 1 << gpio_par.gpio_pin;
        PxPUENC(gpio_base) = 1 << gpio_par.gpio_pin;
    }
}
void gpio_set_func(struct gpio_parameter gpio_par)
{
    uint32 pin_mask = 1 << gpio_par.gpio_pin;
    uint32 pin_erzo = 0 << gpio_par.gpio_pin;
	//shadow mode
#ifdef SHADOW_MODE
	PxSHDS(gpio_base)= 0x1;
#endif
    if (gpio_par.function > 3)
    {
        switch (gpio_par.function)
        {
        case 4:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) |= pin_mask;
			PxPAT1(gpio_base) &= ~pin_mask;
			PxPAT0(gpio_base) &= ~pin_mask;
            break;
        case 5:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) |= pin_mask;
			PxPAT1(gpio_base) &= ~pin_mask;
			PxPAT0(gpio_base) |= pin_mask;
            break;
        case 6:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) |= pin_mask;
			PxPAT1(gpio_base) |= pin_mask;
            break;
        default:
            printf("Function parameter error!!!\n");
            break;
        }
    }
    else
    {
        switch (gpio_par.function)
        {
        case 0:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) &= ~pin_mask;
			PxPAT1(gpio_base) &= ~pin_mask;
			PxPAT0(gpio_base) &= ~pin_mask;
            break;
        case 1:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) &= ~pin_mask;
			PxPAT1(gpio_base) &= ~pin_mask;
			PxPAT0(gpio_base) |= pin_mask;
            break;
        case 2:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) &= ~pin_mask;
			PxPAT1(gpio_base) |= pin_mask;
			PxPAT0(gpio_base) &= ~pin_mask;
            break;
        case 3:
			PxINT(gpio_base) &= ~pin_mask;
			PxMSK(gpio_base) &= ~pin_mask;
			PxPAT1(gpio_base) |= pin_mask;
			PxPAT0(gpio_base) |= pin_mask;
            break;
        default:
            printf("Function parameter error!!!\n");
            break;
        }
    }
	//shadow mode
#ifdef SHADOW_MODE
    PxUPD(gpio_base) = 0x1;
	PxSHDC(gpio_base) = 0x1;
#endif
}

void gpio_set_drive_strength1(struct gpio_parameter gpio_par)
{
    uint32 pin_offset = (gpio_par.gpio_pin % 16) * 2;
    uint32 ma;
    if (gpio_par.drive_strength >= 0 && gpio_par.drive_strength < 4)
    {
        ma = gpio_par.drive_strength;
    }
    else
    {
        printf("Drive strength parameter error!!!\n");
        return;
    }
    if (gpio_par.gpio_pin > 15)
    {
        if (ma & 0x01)
            PxDRV1S(gpio_base) = 1 << pin_offset;
        else
            PxDRV1C(gpio_base) = 1 << pin_offset;

        if (ma & 0x02)
            PxDRV1S(gpio_base) = 1 << (pin_offset + 1);
        else
            PxDRV1C(gpio_base) = 1 << (pin_offset + 1);
    }
    else
    {
        if (ma & 0x01)
            PxDRV0S(gpio_base) = 1 << pin_offset;
        else
            PxDRV0C(gpio_base) = 1 << pin_offset;

        if (ma & 0x02)
            PxDRV0S(gpio_base) = 1 << (pin_offset + 1);
        else
            PxDRV0C(gpio_base) = 1 << (pin_offset + 1);
    }
}

void gpio_set_drive_strength(struct gpio_parameter gpio_par)
{
	uint32 pin_offset = gpio_par.gpio_pin;
	uint32 mode;

	if (pin_offset >= 32 || pin_offset < 0) {
		printf("Invalid GPIO pin offset!\n");
		return;
	}

	if (gpio_par.drive_strength >= 1 && gpio_par.drive_strength <= 4)
	{
		mode = gpio_par.drive_strength;
	}
	else
	{
		printf("Drive strength parameter error!!!\n");
		return;
	}

	if (mode == 1) {
		PxDRV1C(gpio_base) = 1 << pin_offset;
		PxDRV0C(gpio_base) = 1 << pin_offset;
	}else if(mode == 2) {
		PxDRV1C(gpio_base) = 1 << pin_offset;
		PxDRV0S(gpio_base) = 1 << pin_offset;
	}else if(mode == 3) {
		PxDRV1S(gpio_base) = 1 << pin_offset;
		PxDRV0C(gpio_base) = 1 << pin_offset;
	}else if(mode == 4) {
		PxDRV1S(gpio_base) = 1 << pin_offset;
		PxDRV0S(gpio_base) = 1 << pin_offset;
	}
}

void gpio_show_pull(struct gpio_parameter gpio_par)
{
    uint32 pin_mask = 1 << gpio_par.gpio_pin;
    if (PxPUEN(gpio_base) & pin_mask)
    {
        printf("Pull up enable\n");
    }
    else
    {
        printf("Pull up disable\n");
    }
    if (PxPDEN(gpio_base) & pin_mask)
    {
        printf("Pull down enable\n");
    }
    else
    {
        printf("Pull down disable\n");
    }
}
void gpio_show_func(struct gpio_parameter gpio_par)
{
    uint32 pin_mask = 1 << gpio_par.gpio_pin;
    uint32 pxint = PxINT(gpio_base);
    uint32 pxmsk = PxMSK(gpio_base);
    uint32 pxpat1 = PxPAT1(gpio_base);
    uint32 pxpat0 = PxPAT0(gpio_base);
    printf("PxINT= 0x%08x\n", pxint);
    printf("PxMSK= 0x%08x\n", pxmsk);
    printf("PxPAT1=0x%08x\n", pxpat1);
    printf("PxPAT0=0x%08x\n", pxpat0);
    printf("INT  MSK  PAT1  PAT0\n");
    printf(" %d    %d    %d     %d\n", !!(pxint & pin_mask), !!(pxmsk & pin_mask), !!(pxpat1 & pin_mask), !!(pxpat0 & pin_mask));
    printf("GPIO pin level:%d\n", !!(PxPIN(gpio_base) & pin_mask));
    if (pxint & pin_mask)
    {
        if (pxpat1 & pin_mask)
        {
            if (pxpat0 & pin_mask)
            {
                printf("Rise Edge trigger interrupt\n"); //上升沿中断
            }
            else
            {
                printf("Fall Edge trigger interrupt\n"); //下降沿中断
            }
        }
        else
        {
            if (pxpat0 & pin_mask)
            {
                printf("High Level trigger interrupt\n"); //高电平中断
            }
            else
            {
                printf("Low  Level trigger interrupt\n"); //低电平中断
            }
        }
        if (pxmsk & pin_mask)
        {
            printf("interrupt is disable\n");
        }
        else
        {
            printf("interrupt is enable\n");
        }
    }
    else
    {
        if (pxmsk & pin_mask)
        {
            if (pxpat1 & pin_mask)
            {
                printf("gpio status is input=%d\n", !!(PxPIN(gpio_base) & pin_mask));
            }
            else
            {
                printf("gpio status is output=%d\n", !!(pxpat0 & pin_mask));
            }
        }
        else
        {
            if (pxpat1 & pin_mask)
            {
                printf("gpio status is func %d\n", (!!(pxpat0 & pin_mask)) + 2);
            }
            else
            {
                printf("gpio status is func %d\n", !!(pxpat0 & pin_mask));
            }
        }
    }
}

void gpio_show_drive_strength1(struct gpio_parameter gpio_par)
{
    uint32 pin_offset = (gpio_par.gpio_pin % 16) * 2;
    if (gpio_par.gpio_pin > 15)
    {
        switch ((PxDRV1(gpio_base) >> pin_offset) & 0x3)
        {
        case 0:
            printf("Drive strength is 2mA\n");
            break;
        case 1:
            printf("Drive strength is 4mA\n");
            break;
        case 2:
            printf("Drive strength is 8mA\n");
            break;
        case 3:
            printf("Drive strength is 12mA\n");
            break;
        }
    }
    else
    {
        switch ((PxDRV0(gpio_base) >> pin_offset) & 0x3)
        {
        case 0:
            printf("Drive strength is 2mA\n");
            break;
        case 1:
            printf("Drive strength is 4mA\n");
            break;
        case 2:
            printf("Drive strength is 8mA\n");
            break;
        case 3:
            printf("Drive strength is 12mA\n");
            break;
        }
    }
}

void gpio_show_drive_strength(struct gpio_parameter gpio_par)
{
	uint32 pin_offset = gpio_par.gpio_pin;
	uint32 port = gpio_par.group;
	uint32 drv0;
	uint32 drv1;

	if (pin_offset >= 32 || pin_offset < 0) {
		printf("Invalid GPIO pin offset!\n");
		return;
	}
	drv0 = (PxDRV0(gpio_base) >> pin_offset) & 0x1;
	drv1 = (PxDRV1(gpio_base) >> pin_offset) & 0x1;

	switch ((drv1 << 1) | drv0) {
		case 0b00:
			if(port == 0 && (pin_offset >=12 && pin_offset <=22)) {
				printf("now drive_strength use mode 1,typical values is 3.0mA\n");
			}else {
				printf("now drive_strength use mode 1,typical values is 9.8mA\n");
			}
			break;
		case 0b01:
			if(port == 0 && (pin_offset >=12 && pin_offset <=22)) {
				printf("now drive_strength use mode 2,typical values is 6.1mA\n");
			}else {
				printf("now drive_strength use mode 2,typical values is 19.7mA\n");
			}
			break;
		case 0b10:
			if(port == 0 && (pin_offset >=12 && pin_offset <=22)) {
				printf("now drive_strength use mode 3,typical values is 9.2mA\n");
			}else {
				printf("now drive_strength use mode 3,typical values is 29.7mA\n");
			}
			break;
		case 0b11:
			if(port == 0 && (pin_offset >=12 && pin_offset <=22)) {
				printf("now drive_strength use mode 4,typical values is 12.2mA\n");
			}else {
				printf("now drive_strength use mode 4,typical values is 39.5mA\n");
			}
			break;
	}
}

int main(int argc, char *argv[])
{
    int i;
    uint32 n = argc;
    struct gpio_parameter gpio_par;
    static int memfd = 0;
	uint32 soc_id = 0;

	cpu_id = get_cpuinfo(GETCHIPID, &soc_id);
	if (soc_id == 0x10032005) {
		cpu_id = SOC_T32Pro;
	} else if(((soc_id & (0xffff<<12))>>12) == 0x33){
		cpu_id = SOC_T33;
	} else if(((soc_id & (0xffff<<12))>>12) == 0x32){
		cpu_id = SOC_T32;
	} else {
		printf("Not support soc id:0x%08x\n",soc_id);
		return -1;
	}

    if (n >= 3 && n < 7)
    {
        if (strcasecmp("A", argv[1]) == 0)
            gpio_par.group = 0;
        else if (strcasecmp("B", argv[1]) == 0)
            gpio_par.group = 1;
        else if (strcasecmp("C", argv[1]) == 0)
            gpio_par.group = 2;
        else
            goto error;

        gpio_par.gpio_pin = my_atoi(argv[2]);
        if (!(gpio_par.gpio_pin >= 0 && gpio_par.gpio_pin < 32))
            goto error;
    }
    else
        goto error;

    gpio_par.drive_strength = -1;
    gpio_par.function = -1;
    gpio_par.gpio_pull = -1;

    if (n > 3)
    {
        travers_table(&gpio_par, argv[3]);
    }
    if (n > 4)
    {
        travers_table(&gpio_par, argv[4]);
    }
    if (n > 5)
    {
        travers_table(&gpio_par, argv[5]);
    }
    //**********************************************************************

    if ((memfd = open("/dev/mem", O_RDWR | O_SYNC)) < 0)
    {
        printf("open /dev/mem failed!\n");
        return -1;
    }
    gpio_base = (uint32)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, memfd, GPIOA_BASE_PHY + gpio_par.group * 0x1000);
    if (gpio_base == (uint32)MAP_FAILED)
    {
        printf("mmap failed!\n");
        goto mmapabc;
    }

	if (gpio_par.gpio_pull >= 0) {
		gpio_set_pull(gpio_par);
	}
	if (gpio_par.function >= 0) {
		gpio_set_func(gpio_par);
	}
	if (gpio_par.drive_strength >= 0) {
		if(cpu_id == SOC_T33) {
			gpio_set_drive_strength(gpio_par);
		}else {
			gpio_set_drive_strength1(gpio_par);
		}
	}

	if(cpu_id == SOC_T33) {
		printf("-------- T33 gpio status --------\n");
	} else if (cpu_id == SOC_T32Pro) {
		printf("-------- T32Pro gpio status --------\n");
	} else {
		printf("-------- T32 gpio status --------\n");
	}
    gpio_show_func(gpio_par);
    gpio_show_pull(gpio_par);
	if(cpu_id == SOC_T33) {
		gpio_show_drive_strength(gpio_par);
	}else {
		gpio_show_drive_strength1(gpio_par);
	}

    if (munmap((void *)gpio_base, 0x1000) < 0) //ABC
        printf("munmap failed!\n");
mmapabc:
    close(memfd);
    printf("--------------------------------\n");
    return 0;

error:
	printf("Parameter error!!!\n");
	if(cpu_id == SOC_T33) {
		printf("./gpiotool <A|B|C> <0-31> [ds_mode1|ds_mode2|ds_mode3|ds_mode4] [up|down|no] [func0|func1|func2|func3|out0|out1|input]\n");
	}else {
		printf("./gpiotool <A|B|C> <0-31> [2mA|4mA|8mA|12mA] [up|down|no] [func0|func1|func2|func3|out0|out1|input]\n");
	}

    return 1;
}
