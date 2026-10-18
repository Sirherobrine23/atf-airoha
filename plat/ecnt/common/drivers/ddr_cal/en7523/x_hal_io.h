/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef EN7523_DRAMC_IO_H
#define EN7523_DRAMC_IO_H

#include <stdint.h>

/* Names and numeric encodings are retained for the existing register ABI. */
#define AC_FULLB0	1U
#define AC_FULLB1	2U
#define AC_FULLB2	3U
#define AC_FULLB3	4U
#define AC_FULLW10	5U
#define AC_FULLW21	6U
#define AC_FULLW32	7U
#define AC_FULLDW	8U
#define AC_MSKB0	11U
#define AC_MSKB1	12U
#define AC_MSKB2	13U
#define AC_MSKB3	14U
#define AC_MSKW10	15U
#define AC_MSKW21	16U
#define AC_MSKW32	17U
#define AC_MSKDW	18U

#define Fld(width, shift, access) \
	(((uint32_t)(width) << 16) | ((uint32_t)(shift) << 8) | (access))
#define Fld_wid(field)	(((uint32_t)(field) >> 16) & 0xffU)
#define Fld_shft(field)	(((uint32_t)(field) >> 8) & 0xffU)
#define Fld_ac(field)	((uint32_t)(field) & 0xffU)

/* Register descriptors require 1 <= width <= 32 and shift + width <= 32. */
#define Fld2Msk32(field) \
	((UINT32_MAX >> (32U - Fld_wid(field))) << Fld_shft(field))

/*
 * Existing register lists use P_Fld(value, field) | P_Fld(value, field).
 * Evaluate the list once for its mask and once for its values. The local
 * selector is deliberately named upk to preserve this source-level interface;
 * no shift by 32 is needed for a full-width descriptor.
 */
#define P_Fld(value, field) \
	((sizeof(upk) > 1U) ? Fld2Msk32(field) : \
	 (((uint32_t)(value) << Fld_shft(field)) & Fld2Msk32(field)))

uint32_t u4RegBaseAddrTraslate(uint32_t addr);
uint32_t u4Dram_Register_Read(uint32_t addr);
uint8_t ucDram_Register_Write(uint32_t addr, uint32_t value);
void vIO32Write4BMsk(uint32_t addr, uint32_t value, uint32_t mask);
void vIO32Write4B_All(uint32_t addr, uint32_t value);
void vIO32Write4BMsk_All(uint32_t addr, uint32_t value, uint32_t mask);

#define u4IO32Read4B(addr)	u4Dram_Register_Read(addr)
#define vIO32Write4B(addr, val)	ucDram_Register_Write(addr, val)
#define vIO32Write4B_All2(addr, val)	vIO32Write4B_All(addr, val)

static inline uint32_t en7523_field_read(uint32_t addr, uint32_t field)
{
	uint32_t value = u4Dram_Register_Read(addr);

	if (Fld_ac(field) == AC_FULLDW)
		return value;
	return (value & Fld2Msk32(field)) >> Fld_shft(field);
}

static inline void en7523_field_write(uint32_t addr, uint32_t value,
				      uint32_t field, int broadcast)
{
	if (Fld_ac(field) == AC_FULLDW) {
		if (broadcast != 0)
			vIO32Write4B_All(addr, value);
		else
			ucDram_Register_Write(addr, value);
		return;
	}

	value <<= Fld_shft(field);
	if (broadcast != 0)
		vIO32Write4BMsk_All(addr, value, Fld2Msk32(field));
	else
		vIO32Write4BMsk(addr, value, Fld2Msk32(field));
}

#define u4IO32ReadFldAlign(addr, field)	en7523_field_read(addr, field)
#define vIO32WriteFldAlign(addr, value, field) \
	en7523_field_write(addr, value, field, 0)
#define vIO32WriteFldAlign_All(addr, value, field) \
	en7523_field_write(addr, value, field, 1)

static inline void en7523_fields_write(uint32_t addr, uint32_t value,
				       uint32_t mask, int broadcast)
{
	if (mask == 0U)
		return;
	if (mask == UINT32_MAX) {
		if (broadcast != 0)
			vIO32Write4B_All(addr, value);
		else
			ucDram_Register_Write(addr, value);
	} else if (broadcast != 0) {
		vIO32Write4BMsk_All(addr, value, mask);
	} else {
		vIO32Write4BMsk(addr, value, mask);
	}
}

#define EN7523_WRITE_FIELDS(addr, list, broadcast) do { \
	uint32_t upk; \
	uint32_t en7523_mask = (uint32_t)(list); \
	(void)sizeof(upk); \
	{ \
		uint8_t upk; \
		(void)sizeof(upk); \
		en7523_fields_write(addr, (uint32_t)(list), \
				    en7523_mask, broadcast); \
	} \
} while (0)

#define vIO32WriteFldMulti(addr, list)	EN7523_WRITE_FIELDS(addr, list, 0)
#define vIO32WriteFldMulti_All(addr, list)	EN7523_WRITE_FIELDS(addr, list, 1)
#define REG_ACCESS_PORTING_DGB	0

#endif /* EN7523_DRAMC_IO_H */
