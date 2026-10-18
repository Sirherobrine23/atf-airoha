/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef EN7523_DRAMC_H
#define EN7523_DRAMC_H

#include <stdint.h>

/* This interface returns the detected capacity in bytes. */
unsigned int dramc_main(void);
unsigned int _calculate_dram_size(void);

extern uint32_t pkg_type;
extern uint32_t dram_size;
extern uint32_t xtal_sel;

#endif /* EN7523_DRAMC_H */
