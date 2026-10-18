/* SPDX-License-Identifier: BSD-3-Clause */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <lib/mmio.h>

#include "dramc.h"
#include "x_hal_io.h"

#define MIB		0x100000U
#define PROBE_ADDR	0x80080000U

struct cell {
	uintptr_t addr;
	uint32_t value;
};

static struct cell cells[128];
static unsigned int cell_count;
static uint32_t ram_size;
static unsigned int writes;
static unsigned int delayed_us;
static unsigned int calibration_calls;
static int drop_probe_writes;
static int corrupt_base;
static unsigned int reset_writes;

static struct cell *lookup(uintptr_t addr)
{
	unsigned int i;

	if ((addr >= 0x80000000U) && (addr < 0xa0000000U))
		addr = 0x80000000U + ((addr - 0x80000000U) % ram_size);
	for (i = 0; i < cell_count; ++i) {
		if (cells[i].addr == addr)
			return &cells[i];
	}
	assert(cell_count < sizeof(cells) / sizeof(cells[0]));
	cells[cell_count].addr = addr;
	cells[cell_count].value = (uint32_t)addr ^ 0xfedcba98U;
	return &cells[cell_count++];
}

uint32_t mmio_read_32(uintptr_t addr)
{
	if (corrupt_base && (addr == PROBE_ADDR))
		return lookup(addr)->value ^ 0x01000000U;
	return lookup(addr)->value;
}

void mmio_write_32(uintptr_t addr, uint32_t value)
{
	++writes;
	if (drop_probe_writes && (addr == PROBE_ADDR + 32U * MIB) &&
	    (value == ~0x55aa33ccU))
		return;
	if (addr == 0x1fb00040U) {
		assert(value == ((reset_writes == 0U) ? 1U : 0U));
		++reset_writes;
	}
	lookup(addr)->value = value;
}

void udelay(unsigned int usec)
{
	delayed_us += usec;
}

void DPI_SW_main_PCDDR3(void)
{
	assert(reset_writes == 2U);
	assert(pkg_type == 3U);
	assert(xtal_sel == 1U);
	++calibration_calls;
}

static void reset_model(uint32_t capacity)
{
	memset(cells, 0, sizeof(cells));
	cell_count = 0;
	ram_size = capacity;
	writes = 0;
	delayed_us = 0;
	calibration_calls = 0;
	drop_probe_writes = 0;
	corrupt_base = 0;
	reset_writes = 0;
	pkg_type = 0U;
	xtal_sel = 0U;
}

static void test_registers(void)
{
	static const uint32_t bases[] = {
		0x1fb22000U, 0x1fb24000U, 0x1fb28000U, 0x1fb26000U
	};
	uint32_t addr, bank, width, shift, field, expected;
	unsigned int before;

	reset_model(128U * MIB);
	/* Check every encoded address, including the unused alias bits. */
	for (addr = 0x20000U; addr < 0x60000U; ++addr) {
		bank = (addr - 0x20000U) >> 16;
		assert(u4RegBaseAddrTraslate(addr) == bases[bank] + (addr & 0x1fffU));
	}
	assert(u4RegBaseAddrTraslate(0x1ffffU) == 0x1ffffU);
	assert(u4RegBaseAddrTraslate(0x60000U) == 0x60000U);
	assert(u4RegBaseAddrTraslate(0x1fb28004U) == 0x1fb28004U);
	assert(u4RegBaseAddrTraslate(UINT32_MAX) == UINT32_MAX);

	/* Exhaust all valid field shapes, including 32-bit fields. */
	for (width = 1U; width <= 32U; ++width) {
		for (shift = 0U; shift + width <= 32U; ++shift) {
			field = Fld(width, shift, AC_MSKDW);
			expected = (uint32_t)(((UINT64_C(1) << width) - 1U) << shift);
			assert(Fld2Msk32(field) == expected);
			lookup(0x1fb24010U)->value = 0xa55aa55aU;
			vIO32WriteFldAlign(0x30010U, UINT32_MAX, field);
			assert(mmio_read_32(0x1fb24010U) == (0xa55aa55aU | expected));
			assert(u4IO32ReadFldAlign(0x30010U, field) == (expected >> shift));
		}
	}

	lookup(0x1fb24010U)->value = 0xffff0000U;
	vIO32WriteFldMulti(0x30010U, P_Fld(5U, Fld(4U, 4U, AC_MSKDW)) |
				   P_Fld(2U, Fld(2U, 0U, AC_MSKDW)));
	assert(mmio_read_32(0x1fb24010U) == 0xffff0052U);
	vIO32WriteFldMulti(0x30010U, P_Fld(0x12345678U, Fld(32U, 0U, AC_FULLDW)));
	assert(mmio_read_32(0x1fb24010U) == 0x12345678U);
	before = writes;
	vIO32WriteFldMulti(0x30010U, 0U);
	assert(writes == before);

	lookup(0x1fb28008U)->value = 0x11223344U;
	lookup(0x1fb26008U)->value = 0x88776655U;
	vIO32Write4BMsk_All(0x50008U, 0x0000ab00U, 0x0000ff00U);
	assert(mmio_read_32(0x1fb28008U) == 0x1122ab44U);
	assert(mmio_read_32(0x1fb26008U) == 0x8877ab55U);
	vIO32WriteFldMulti_All(0x40008U, P_Fld(0xfU, Fld(4U, 0U, AC_MSKDW)));
	assert(mmio_read_32(0x1fb28008U) == 0x1122ab4fU);
	assert(mmio_read_32(0x1fb26008U) == 0x8877ab5fU);
	vIO32Write4B_All(0x40008U, 0xdeadbeefU);
	assert(mmio_read_32(0x1fb28008U) == 0xdeadbeefU);
	assert(mmio_read_32(0x1fb26008U) == 0xdeadbeefU);

	before = writes;
	vIO32Write4B_All(0x1fb28008U, 0x01020304U);
	assert(writes == before + 1U);
	assert(mmio_read_32(0x1fb28008U) == 0x01020304U);
	assert(mmio_read_32(0x1fb26008U) == 0xdeadbeefU);
}

static void test_probe(void)
{
	uint32_t capacity, distance;
	uint32_t saved[5];
	unsigned int i;

	for (capacity = 32U * MIB; capacity <= 512U * MIB; capacity <<= 1) {
		reset_model(capacity);
		saved[0] = mmio_read_32(PROBE_ADDR);
		for (i = 1U, distance = 32U * MIB; distance < 512U * MIB;
		     distance <<= 1, ++i)
			saved[i] = mmio_read_32(PROBE_ADDR + distance);
		assert(_calculate_dram_size() == capacity);
		assert(mmio_read_32(PROBE_ADDR) == saved[0]);
		for (i = 1U, distance = 32U * MIB; distance < 512U * MIB;
		     distance <<= 1, ++i)
			assert(mmio_read_32(PROBE_ADDR + distance) == saved[i]);
	}

	reset_model(128U * MIB);
	drop_probe_writes = 1;
	saved[0] = mmio_read_32(PROBE_ADDR);
	saved[1] = mmio_read_32(PROBE_ADDR + 32U * MIB);
	assert(_calculate_dram_size() == 0U);
	assert(delayed_us <= 40U);
	assert(mmio_read_32(PROBE_ADDR) == saved[0]);
	assert(mmio_read_32(PROBE_ADDR + 32U * MIB) == saved[1]);

	reset_model(128U * MIB);
	corrupt_base = 1;
	assert(_calculate_dram_size() == 0U);
}

static void test_boot(void)
{
	reset_model(256U * MIB);
	lookup(0x1fb0009cU)->value = 1U;
	lookup(0x1fa20254U)->value = (3U << 14) | (1U << 19);
	lookup(0x1fb00074U)->value = 0x80000000U;
	assert(dramc_main() == 256U * MIB);
	assert(dram_size == 256U * MIB);
	assert(calibration_calls == 1U);
	assert(mmio_read_32(0x1fb00074U) == 0x80000005U);

	reset_model(64U * MIB);
	lookup(0x1fb0009cU)->value = 0U;
	lookup(0x1fb00074U)->value = 0x90000000U;
	assert(dramc_main() == 64U * MIB);
	assert(calibration_calls == 0U);
	assert(mmio_read_32(0x1fb00074U) == 0x90000000U);
}

int main(void)
{
	test_registers();
	test_probe();
	test_boot();
	puts("EN7523 MMIO, fields, alias probe and boot tests passed");
	return 0;
}
