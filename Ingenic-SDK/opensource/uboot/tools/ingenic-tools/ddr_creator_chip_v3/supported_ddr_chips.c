// #include <config.h>
#include <config.h>
#include <stdio.h>
#include "ddr_params_creator.h"

/* supported_ddr_chips.c */
struct ddr_chip_info supported_ddr_chips[] = {
	CONFIG_SUPPORT_DDR_CHIP
};

int init_supported_ddr(void)
{

	return sizeof(supported_ddr_chips)/ sizeof(struct ddr_chip_info);
}

void create_supported_ddr_params(struct ddr_reg_value *reg_values)
{
	struct ddr_chip_info *p;
	struct ddr_reg_value *reg;

	int i;

	for(i = 0; i < sizeof(supported_ddr_chips) / sizeof(struct ddr_chip_info); i++) {
		p = &supported_ddr_chips[i];
		reg = &reg_values[i];

		__ps_per_tck = (1000000000 / (p->freq / 1000));

		p->init(p);

		create_one_ddr_params(p, reg);
	}
}
