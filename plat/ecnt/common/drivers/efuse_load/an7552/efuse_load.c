/*
 * AN7552 PHY eFuse loader reconstructed from Xiaomi BE5000 BL23 dump.
 */
#include <stdint.h>
#include <string.h>

#include <common/debug.h>
#include <lib/mmio.h>

extern unsigned char ef_read_byte(unsigned int index);

void ef_read_parse(unsigned int start, unsigned int len, unsigned char *data)
{
	unsigned int bit;

	if (start + len > 0x600U) {
		ERROR("ef_read_parse: range %u+%u exceeds limit\n", start, len);
		return;
	}

	memset(data, 0, (len >> 3) + (((len & 7U) != 0U) ? 1U : 0U));
	for (bit = 0; bit < len; ++bit) {
		unsigned int src = start + bit;
		unsigned int v = (ef_read_byte(src >> 3) >> (src & 7U)) & 1U;
		data[bit >> 3] |= (unsigned char)(v << (bit & 7U));
	}
}

static void _efuse2rg(unsigned int start, uintptr_t reg,
		      unsigned int bits, unsigned int shift)
{
	uint32_t data = 0;
	uint32_t mask = (0xffffffffU >> (32U - bits)) << shift;
	uint32_t value;

	ef_read_parse(start, bits, (unsigned char *)&data);
	value = mmio_read_32(reg);
	value = (value & ~mask) | ((data << shift) & mask);
	mmio_write_32(reg, value);
}

void phy_config_efuse_load(void)
{
	uint32_t enabled = 0;

	NOTICE("phy_config efuse load.\n");

	/* Default PHY bias/trim pre-configuration */
	mmio_clrsetbits_32(0x1fa93910U, 0x1f000000U, 0x8f000000U);
	mmio_clrsetbits_32(0x1fa95910U, 0x1f000000U, 0x8f000000U);
	mmio_clrsetbits_32(0x1fac0910U, 0x1f000000U, 0x8f000000U);
	mmio_clrsetbits_32(0x1faf4638U, 0x001f0000U, 0x000f0000U);

	ef_read_parse(0x15U, 1U, (unsigned char *)&enabled);
	if (enabled == 1U) {
		_efuse2rg(0x70U, 0x1faf4638U, 5U, 16U);
		_efuse2rg(0x75U, 0x1faf4638U, 5U, 24U);
		_efuse2rg(0x7aU, 0x1faf3004U, 6U, 18U);
	}

	enabled = 0;
	ef_read_parse(0x13U, 1U, (unsigned char *)&enabled);
	if (enabled == 1U) {
		_efuse2rg(0x1cU, 0x1fa93910U, 5U, 24U);
		_efuse2rg(0x21U, 0x1fa93914U, 5U, 24U);
		_efuse2rg(0x26U, 0x1fa93b00U, 6U, 10U);
		_efuse2rg(0x35U, 0x1fa95910U, 5U, 24U);
		_efuse2rg(0x3aU, 0x1fa95914U, 5U, 24U);
		_efuse2rg(0x3fU, 0x1fa95b00U, 6U, 10U);
	}

	enabled = 0;
	ef_read_parse(0x14U, 1U, (unsigned char *)&enabled);
	if (enabled == 1U) {
		_efuse2rg(0x53U, 0x1fac0304U, 5U, 19U);
		_efuse2rg(0x4eU, 0x1fac1304U, 5U, 19U);
		_efuse2rg(0x5cU, 0x1fac0910U, 5U, 24U);
		_efuse2rg(0x61U, 0x1fac0914U, 5U, 24U);
		_efuse2rg(0x66U, 0x1fac0b00U, 6U, 10U);
	}

	enabled = 0;
	ef_read_parse(0x17U, 1U, (unsigned char *)&enabled);
	if (enabled == 1U) {
		_efuse2rg(0x2dbU, 0x1efbdf20U, 16U, 0U);
		_efuse2rg(0x2ebU, 0x1efbdf20U, 16U, 16U);
		_efuse2rg(0x30bU, 0x1efbdf24U, 16U, 0U);
		_efuse2rg(0x31bU, 0x1efbdf24U, 16U, 16U);
		_efuse2rg(0x2fbU, 0x1efbdf28U, 16U, 0U);
		_efuse2rg(0x32bU, 0x1efbdf28U, 16U, 16U);
		_efuse2rg(0x33bU, 0x1efbdf2cU, 16U, 0U);
		_efuse2rg(0x34bU, 0x1efbdf2cU, 16U, 16U);
	}

	NOTICE("phy_config efuse load done\n");
}
