# Create symlink for mxu-v2-ex.obj in out-of-tree builds
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj))
$(shell ln -sf $(srctree)/$(src)/mxu-v2-ex.obj $(obj)/mxu-v2-ex.obj)
endif

obj-y += prom.o mxu-v2-ex.obj

obj-$(CONFIG_JZ_CPU_SCACHE)	+= sc-jz.o
obj-$(CONFIG_TRAPS_USE_TCSM) += tcsm.o
obj-$(CONFIG_SMP)	+= smp.o smp_secondary.o ltimer.o
obj-$(CONFIG_PMON_DEBUG)	+= perf_proc_jz.o perf_event_jz.o
