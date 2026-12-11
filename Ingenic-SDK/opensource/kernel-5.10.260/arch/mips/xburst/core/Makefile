# Create symlink for mxu-v2-ex.obj in out-of-tree builds
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj))
$(shell ln -sf $(srctree)/$(src)/mxu-v2-ex.obj $(obj)/mxu-v2-ex.obj)
endif

obj-y += prom.o

obj-y += mxu-v2-ex.obj

obj-$(CONFIG_XBURST_CPU_SCACHE)	+= sc.o
obj-$(CONFIG_SMP)	+= smp.o
obj-$(CONFIG_PMON_DEBUG)       += perf_proc_jz.o perf_event_jz.o

