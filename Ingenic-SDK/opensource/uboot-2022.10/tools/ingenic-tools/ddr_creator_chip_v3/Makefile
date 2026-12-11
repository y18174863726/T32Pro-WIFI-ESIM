
dir := tools/ingenic-tools/ddr_creator_chip_v3
obj := $(objtree)/$(dir)
src := $(srctree)/$(dir)


ddr-type-y = ddr_params_creator.o
ddr-type-y += ddrp_params_wrap.o
ddr-type-y += supported_ddr_chips.o
ddr-type-y += dump_ddr_params.o
ddr-type-$(CONFIG_DDR_TYPE_DDR2) += ddr2_params.o
ddr-type-$(CONFIG_DDR_TYPE_DDR3) += ddr3_params.o
ddr-type-$(CONFIG_DDR_TYPE_LPDDR3) += lpddr3_params.o
src_file := $(ddr-type-y)

hostprogs-y := support_ddr_chip_creator ddr_params_creator
support_ddr_chip_creator-objs := support_ddr_chip_creator.o
ddr_params_creator-objs := $(src_file)

HOST_EXTRACFLAGS += -I$(srctree)/include/ingenic/	\
		    -I$(srctree)/arch/$(ARCH)/include/	\
		    -I$(objtree)/include/generated/	\
		    -idirafter $(objtree)/include/	\
		    -idirafter $(srctree)/include/	\
		    -include $(srctree)/include/configs/$(CONFIG_SYS_CONFIG_NAME).h

always := $(hostprogs-y) support_ddr_chip.h ddr_reg_values.h

$(obj)/support_ddr_chip.h: $(obj)/support_ddr_chip_creator FORCE
	@tmp="$(objtree)/include/generated/.support_ddr_chip.h.tmp"; \
	$(obj)/support_ddr_chip_creator \
		$(srctree)/include/ingenic/ddr/chips-v3 ddr/chips-v3 > $$tmp && \
	mv $$tmp $(objtree)/include/generated/support_ddr_chip.h
	@touch $@

$(addprefix $(obj)/,$(ddr-type-y)): $(obj)/support_ddr_chip.h

$(obj)/ddr_reg_values.h: $(obj)/ddr_params_creator
	@tmp="$(objtree)/include/generated/.ddr_reg_values.h.tmp"; \
	$(obj)/ddr_params_creator > $$tmp && \
	mv $$tmp $(objtree)/include/generated/ddr_reg_values.h
	@touch $@
