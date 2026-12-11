#ifndef __STANDBY_H__
#define __STANDBY_H__

#include "config.h"

#if RISCV_STANDBY_ENABLE
void riscv_standby();
#else
void stop_riscv();
#endif

void err_stop();

#endif
