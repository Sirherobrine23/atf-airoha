/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef TEST_EN7523_MMIO_H
#define TEST_EN7523_MMIO_H

#include <stdint.h>

uint32_t mmio_read_32(uintptr_t addr);
void mmio_write_32(uintptr_t addr, uint32_t value);

static inline void mmio_clrsetbits_32(uintptr_t addr, uint32_t clear,
				    uint32_t set)
{
	mmio_write_32(addr, (mmio_read_32(addr) & ~clear) | set);
}

static inline void mmio_setbits_32(uintptr_t addr, uint32_t set)
{
	mmio_clrsetbits_32(addr, 0U, set);
}

#endif
