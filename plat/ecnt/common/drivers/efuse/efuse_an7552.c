/*
 * AN7552 28nm eFuse driver reconstructed from Xiaomi BE5000 BL23 dump.
 *
 * Uses Page 1 only at 0x1fbf8200 with 38 non-secure words (152 bytes,
 * 0x00..0x97) and 13 secure words (52 bytes, words 38..50 OR-merged with
 * redundant words 51..63, readable via ef_read_byte(0x98..0xff)).
 */
#include <stdint.h>
#include <string.h>

#include <common/debug.h>
#include <lib/mmio.h>

extern void fill_secure_data(uint8_t *data, uint8_t offset, size_t len);
extern void dyn_disable_auth(void);
extern void SET_PACKAGE_ID(unsigned int id);

#define SCU_BASE                0x1fb00000U
#define SCU_ASIC_REG            (SCU_BASE + 0x9cU)
#define EFUSE_BASE              0x1fbf8200U
#define EFUSE_READY             1U
#define EFUSE_TIMEOUT           0x10000000U
#define EFUSE_UNLOCK0           0xde7502bcU
#define EFUSE_UNLOCK1           0x78d39bf1U

#define NS_EFUSE_WORDS          38U
#define NS_EFUSE_SIZE           (NS_EFUSE_WORDS * 4U) /* 152 bytes (0x00..0x97) */
#define S_EFUSE_WORDS           13U
#define S_EFUSE_SIZE            104U                  /* 0x98..0xff */

uint8_t ns_efuse_data[NS_EFUSE_SIZE];
uint8_t s_efuse_data[S_EFUSE_SIZE];

static int efuse_read_data_from_efuse(unsigned int index, uint32_t *data,
				      unsigned int merge)
{
	uint32_t timeout;
	uint32_t value;

	if ((mmio_read_32(SCU_ASIC_REG) & 1U) == 0U)
		return 0;

	mmio_write_32(EFUSE_BASE + 0x34U, EFUSE_UNLOCK0);
	mmio_write_32(EFUSE_BASE + 0x8cU, EFUSE_UNLOCK1);
	mmio_write_32(EFUSE_BASE + 0x04U, index);
	mmio_write_32(EFUSE_BASE + 0x00U, 1U);
	mmio_write_32(EFUSE_BASE + 0x34U, 0U);
	mmio_write_32(EFUSE_BASE + 0x8cU, 0U);

	timeout = EFUSE_TIMEOUT;
	while (mmio_read_32(EFUSE_BASE + 0x08U) != EFUSE_READY) {
		if (--timeout == 0U)
			break;
	}

	if (mmio_read_32(EFUSE_BASE + 0x08U) != EFUSE_READY) {
		ERROR("efuse_read_data_from_efuse timeout\n");
		return 4;
	}

	value = mmio_read_32(EFUSE_BASE + 0x14U);
	if (merge != 0U)
		*data |= value;
	else
		*data = value;

	return 0;
}

unsigned char ef_read_byte(unsigned int index)
{
	if (index < NS_EFUSE_SIZE)
		return ns_efuse_data[index];
	if (index < (NS_EFUSE_SIZE + S_EFUSE_SIZE))
		return s_efuse_data[index - NS_EFUSE_SIZE];

	ERROR("ef_read_byte: index 0x%x out of range\n", index);
	return 1;
}

uint8_t read_iddq(void)
{
	return ef_read_byte(0xbbU);
}

int efuse_init(void)
{
	unsigned int i;
	uint32_t word = 0;

	for (i = 0U; i < NS_EFUSE_WORDS; i++) {
		if (efuse_read_data_from_efuse(i, &word, 0U) != 0)
			return 1;
		memcpy(&ns_efuse_data[i * 4U], &word, sizeof(word));
	}

	for (i = NS_EFUSE_WORDS; i < (NS_EFUSE_WORDS + S_EFUSE_WORDS); i++) {
		if (efuse_read_data_from_efuse(i, &word, 0U) != 0)
			return 1;
		if (efuse_read_data_from_efuse(i + S_EFUSE_WORDS, &word, 1U) != 0)
			return 1;

		fill_secure_data((uint8_t *)&word,
				 (uint8_t)((i - NS_EFUSE_WORDS) * 4U),
				 sizeof(word));

		if (i == NS_EFUSE_WORDS) {
			NOTICE("SECURE_AREA : %x\n", word);
			if ((word & 1U) != 0U) {
				NOTICE("SECURE_VAILD\n");
			} else {
				NOTICE("SECURE_INVAILD\n");
				dyn_disable_auth();
			}
		}
	}

	return 0;
}

void en7523_packageID_init(void)
{
	uint16_t raw = (uint16_t)ef_read_byte(0) |
		       ((uint16_t)ef_read_byte(1) << 8);
	unsigned int id = ((raw & 0x40U) != 0U) ? ((raw >> 11) & 0x0fU)
						: ((raw >> 7) & 0x0fU);

	SET_PACKAGE_ID(id);
}
