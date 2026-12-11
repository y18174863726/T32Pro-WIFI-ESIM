#include <asm/ddr_innophy.h>
#include <generated/ddr_reg_values.h>
#include <config.h>
#include <common.h>
#include <ddr/ddr_chips_v3.h>	/* CONFIG_DDR_MATCH_LIST (generated) */

DECLARE_GLOBAL_DATA_PTR;

static const unsigned char ddrp_wrap[DDRPWRAP_NUM][38] = {
	DDRPWRAP_CONFIG_V1,
	DDRPWRAP_CONFIG_V2,
	DDRPWRAP_CONFIG_V3,
};

inline const unsigned char *get_ddrp_map(unsigned char ddrp_wrap_v)
{
	return (DDRPWRAP_V0 == ddrp_wrap_v) ? NULL : ddrp_wrap[ddrp_wrap_v];
}

#if defined(CONFIG_DDR_PARAMS_STRUCT)
void get_ddr_params_normal()
{
	unsigned int size = 0;
	unsigned int found = 0;
	unsigned int i = 0;
	unsigned int timing_version = gd->arch.gi->ddr_config.ddr_par.ddr_timing_v;

	size = ARRAY_SIZE(supported_ddr_reg_values);

	if (size == 1)
	{
		found = 1;
		global_reg_value = &supported_ddr_reg_values[0];
	}
	else
	{
		for (i = 0; i < size; i++)
		{
			global_reg_value = &supported_ddr_reg_values[i];
			if (timing_version == DDR_TIMING_V) // 根据timing_version匹配对应频率参数
			{
				found = 1;
				// printf("kgd name is %s\n", global_reg_value->h.name);
				break;
			}
		}
		if (!found)
		{
			printf("unknown kgd info %x\n", timing_version);
			while(1); //在 CONFIG_DDR_PARAMS_STRUCT模式下如果 unknown kgd info 直接停机
		}
	}
	// printf("global_reg_value %s\n", global_reg_value->h.name);
	// printf("use ddr freq %d\n", DDR_FREQ);
}
#endif
