/* SPDX-License-Identifier: BSD-3-Clause */

#include <lib/mmio.h>

#include "dramc_pi_api.h"
#include "x_hal_io.h"

/* The compiled EN7523 interface implements one rank and real MMIO only. */
#if DUAL_RANK_ENABLE || FOR_DV_SIMULATION
#error "EN7523 register access supports single-rank hardware only"
#endif

#define DRAMC_TOKEN_FIRST	0x20000U
#define DRAMC_TOKEN_END		0x60000U
#define DRAMC_TOKEN_SHIFT	16U
#define DRAMC_TOKEN_OFFSET	0x1fffU
#define DDRPHY_TOKEN_FIRST	0x40000U
#define DDRPHY_TOKEN_SECOND	0x50000U

const uint32_t arRegBaseAddrList[4] = {
	0x1fb22000U,
	0x1fb24000U,
	0x1fb28000U,
	0x1fb26000U,
};

DRAMC_CTX_T *pgCurrDramCtx;

void SaveCurrDramCtx(DRAMC_CTX_T *ctx)
{
	pgCurrDramCtx = ctx;
}

uint32_t u4RegBaseAddrTraslate(uint32_t addr)
{
	uint32_t bank;

	if ((addr < DRAMC_TOKEN_FIRST) || (addr >= DRAMC_TOKEN_END))
		return addr;

	bank = (addr - DRAMC_TOKEN_FIRST) >> DRAMC_TOKEN_SHIFT;
	return arRegBaseAddrList[bank] + (addr & DRAMC_TOKEN_OFFSET);
}

uint32_t u4Dram_Register_Read(uint32_t addr)
{
	return mmio_read_32(u4RegBaseAddrTraslate(addr));
}

uint8_t ucDram_Register_Write(uint32_t addr, uint32_t value)
{
	mmio_write_32(u4RegBaseAddrTraslate(addr), value);
	return 0U;
}

void vIO32Write4BMsk(uint32_t addr, uint32_t value, uint32_t mask)
{
	mmio_clrsetbits_32(u4RegBaseAddrTraslate(addr), mask, value & mask);
}

/* Only virtual PHY tokens request broadcast. Physical addresses stay literal. */
static void dramc_write_all(uint32_t addr, uint32_t value, uint32_t mask,
			    int masked)
{
	uint32_t first = addr;
	uint32_t last = addr;

	if ((addr >= DDRPHY_TOKEN_FIRST) && (addr < DRAMC_TOKEN_END)) {
		first = DDRPHY_TOKEN_FIRST | (addr & 0xffffU);
		last = DDRPHY_TOKEN_SECOND | (addr & 0xffffU);
	}

	for (addr = first; ; addr += 1U << DRAMC_TOKEN_SHIFT) {
		if (masked != 0) {
			/* Preserve the legacy raw OR semantics of the _All API. */
			mmio_clrsetbits_32(u4RegBaseAddrTraslate(addr), mask, value);
		} else {
			mmio_write_32(u4RegBaseAddrTraslate(addr), value);
		}
		if (addr == last)
			break;
	}
}

void vIO32Write4B_All(uint32_t addr, uint32_t value)
{
	dramc_write_all(addr, value, 0U, 0);
}

void vIO32Write4BMsk_All(uint32_t addr, uint32_t value, uint32_t mask)
{
	dramc_write_all(addr, value, mask, 1);
}
