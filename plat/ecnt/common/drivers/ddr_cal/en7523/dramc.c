/* SPDX-License-Identifier: BSD-3-Clause */

#include <common/debug.h>
#include <drivers/delay_timer.h>
#include <lib/mmio.h>

#include "dramc.h"

#define DRAMC_RESET_REG		0x1fb00040U
#define DRAMC_STATUS_REG		0x1fb0009cU
#define DRAMC_ACCESS_REG		0x1fb00074U
#define DRAMC_STRAP_REG		0x1fa20254U
#define DRAMC_COLD_BOOT		0x1U
#define DRAMC_ACCESS_ENABLE	0x5U
#define DRAMC_PROBE_ADDR		0x80080000U
#define DRAMC_MIN_SIZE		0x02000000U
#define DRAMC_MAX_SIZE		0x20000000U
#define DRAMC_PROBE_RETRIES	16U

/* The legacy calibration entry point is still provided by restricted source. */
void DPI_SW_main_PCDDR3(void);

uint32_t pkg_type;
uint32_t dram_size;
uint32_t xtal_sel = 1U; /* Existing clock-source ABI: 1 selects 25 MHz. */

/*
 * Probe only the pre-boot scratch word and its capacity aliases. Caches must
 * be disabled, as in the existing BL22 flow. Restore both locations, including
 * the alias case, and bound failed write readback instead of looping forever.
 */
static int dramc_probe_alias(uint32_t distance)
{
	const uintptr_t base = DRAMC_PROBE_ADDR;
	const uintptr_t other = base + distance;
	const uint32_t base_pattern = 0x55aa33ccU;
	const uint32_t other_pattern = ~base_pattern;
	uint32_t saved_base = mmio_read_32(base);
	uint32_t saved_other = mmio_read_32(other);
	uint32_t read_base, read_other;
	int result = -1;
	unsigned int attempt;

	mmio_write_32(base, base_pattern);
	udelay(2);
	for (attempt = 0; attempt < DRAMC_PROBE_RETRIES; ++attempt) {
		mmio_write_32(other, other_pattern);
		udelay(2);
		read_other = mmio_read_32(other);
		read_base = mmio_read_32(base);
		if (read_other != other_pattern)
			continue;

		if (read_base == base_pattern)
			result = 0;
		else if (read_base == other_pattern)
			result = 1;
		break;
	}

	/* Restore base last: other may refer to the same physical word. */
	mmio_write_32(other, saved_other);
	mmio_write_32(base, saved_base);
	return result;
}

unsigned int _calculate_dram_size(void)
{
	uint32_t size;
	int alias;

	for (size = DRAMC_MIN_SIZE; size < DRAMC_MAX_SIZE; size <<= 1) {
		alias = dramc_probe_alias(size);
		if (alias < 0) {
			ERROR("EN7523 DRAM probe failed at offset 0x%x\n", size);
			return 0U;
		}
		if (alias != 0)
			break;
	}

	NOTICE("DRAM size=%u MiB\n", size >> 20);
	return size;
}

unsigned int dramc_main(void)
{
	uint32_t strap;

	NOTICE("EN7523 DRAM initialization\n");
	mmio_write_32(DRAMC_RESET_REG, 1U);
	mmio_write_32(DRAMC_RESET_REG, 0U);
	if ((mmio_read_32(DRAMC_STATUS_REG) & DRAMC_COLD_BOOT) != 0U) {
		strap = mmio_read_32(DRAMC_STRAP_REG);
		pkg_type = (strap >> 14) & 3U;
		xtal_sel = (strap >> 19) & 1U;
		DPI_SW_main_PCDDR3();
		mmio_setbits_32(DRAMC_ACCESS_REG, DRAMC_ACCESS_ENABLE);
	}

	dram_size = _calculate_dram_size();
	return dram_size;
}
