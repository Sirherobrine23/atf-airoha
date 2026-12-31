/*
 * AN7552 dramc.c -- reconstructed from Xiaomi BE5000 BL22
 * (0x0801565c..0x08015c28, 0x08017de4..0x08017e28).
 */
#include "recovery_abi.h"

extern int printf(const char *fmt, ...);
extern void udelay(U32 usec);
extern U32 is_asic(void);
extern U32 is_ddr3_family(void *ctx);
extern U32 is_ddr4_family(void *ctx);
extern U32 vGet_Div_Mode(void *ctx);
extern void vSetDFSFreqSelByTable(void *ctx, void *table);
extern void vIO32Write4B(void *ctx, U32 reg, U32 val);
extern void vIO32WriteFldAlign(void *ctx, U32 reg, U32 val, U32 fld);
extern U32 u4IO32ReadFldAlign(void *ctx, U32 reg, U32 fld);
extern void vIO32WriteMsk(void *ctx, U32 reg, U32 val, U32 mask);
extern void Init_DRAM(U32 dram_type, U32 a1, U32 a2, U32 a3);

#define SCU_BASE        0x1fb00000U
#define RBUS_REG        (SCU_BASE + 0x74U)
#define STRAP_REG       (SCU_BASE + 0x8cU)
#define BOOT_REG        (SCU_BASE + 0x9cU)
#define PWR_SAVE_REG    (SCU_BASE + 0x240U)
#define RBUS_EN_REG     (SCU_BASE + 0x974U)
#define DRAM_BASE       0x80000000U

U64 dram_size;
U32 gpio_31;
U32 gpio_32;
U32 ddr_strap_b7;
U32 pkg_type;
U32 ddr_type = 1;
U32 dramc_saved_strap;

/* Exact .data initializers from AN7552 BL22 (0x1e810048..0x1e810268) */
U8 DramContext[0xc0] __attribute__((aligned(4))) = {
	[0x00] = 0x01,
	[0x08] = 0x01,
	[0x18] = 0x04,
	[0x44] = 0x10,
	[0x4b] = 0x55,
	[0x4d] = 0x01,
	[0x4f] = 0xaa,
	[0x50] = 0x03,
	[0x58] = 0x88,
	[0x5a] = 0x01,
	[0x5b] = 0x95,
	[0x72] = 0x0e,
	[0x73] = 0x01,
};

void *psCurrDramCtx = DramContext;

/* Exact 24-byte DFS frequency table entries from AN7552 BL22 .data */
U32 gFreqTbl_DDR3[2][6] = {
	{ 0x0bU, 2U, 0U, 0U, 1U, 4U }, /* 0x1e810108 */
	{ 0x0aU, 2U, 0U, 0U, 1U, 4U }, /* 0x1e810120 */
};

U32 gFreqTbl_DDR4[2][6] = {
	{ 0x04U, 2U, 0U, 0U, 1U, 4U }, /* 0x1e8101b0 */
	{ 0x02U, 1U, 0U, 0U, 1U, 4U }, /* 0x1e8101c8 */
};

U32 *gFreqTbl;
U32 gFreqTblSize;

extern U32 MEM_TYPE;

/* 0x0801565c: Init_Dram_Ctx_By_Type */
void Init_Dram_Ctx_By_Type(void *ctx, U32 type)
{
	U8 pwr_save = (U8)((*mmio32(PWR_SAVE_REG) >> 1) & 1U);

	MEM_TYPE = (type == 4U) ? 6U : 2U;
	raw_set_u32(ctx, 0x18U, type);
	raw_set_u8(ctx, 0xbdU, pwr_save);

	if (is_ddr3_family(ctx)) {
		gFreqTblSize = 2U;
		gFreqTbl = (ddr_strap_b7 == 1U) ? gFreqTbl_DDR3[1] : gFreqTbl_DDR3[0];
		if (raw_u8(ctx, 0xbdU) == 1U) {
			printf("Set ddr-1333 for power saving\n");
			gFreqTbl[0] = 13U;
			gFreqTbl[1] = 2U;
		}
		return;
	}

	if (is_ddr4_family(ctx)) {
		gFreqTblSize = 6U;
		gFreqTbl = (ddr_strap_b7 == 1U) ? gFreqTbl_DDR4[1] : gFreqTbl_DDR4[0];
		if (raw_u8(ctx, 0xbdU) == 1U) {
			printf("Set ddr-1600 for power saving\n");
			gFreqTbl[0] = 6U;
			gFreqTbl[1] = 1U;
		}
	}
}

/* 0x08015704: print_dram_type_info */
void print_dram_type_info(void *ctx)
{
	U32 type = raw_u32(ctx, 0x18U);
	U8 pwr_save = raw_u8(ctx, 0xbdU);
	U32 rate;

	if (type == 3U) {
		if (pwr_save == 1U) {
			rate = 1333U;
		} else {
			U16 freq = raw_u16(ctx, 0x54U);
			rate = (freq == 1066U) ? 2133U : ((U32)freq << 1);
		}
		printf("dram_type = PCDDR3, data_rate = %d\n", rate);
	} else {
		if (pwr_save == 1U) {
			rate = 1600U;
		} else {
			U16 freq = raw_u16(ctx, 0x54U);
			rate = (freq == 1066U) ? 2133U : ((U32)freq << 1);
		}
		printf("dram_type = PCDDR4, data_rate = %d\n", rate);
	}
	printf("DIV mode = %d\n", vGet_Div_Mode(ctx));
}

/* 0x08015a08: program tRFC cycles into DDRPHY_MISC / DDRPHY_MISC2 */
void TRFC_SET(U32 trfc_ns)
{
	U32 div = (vGet_Div_Mode(DramContext) == 2U) ? 2000U : 4000U;
	U32 prod = (U32)raw_u16(DramContext, 0x54U) * trfc_ns;
	U32 q = prod / div;
	U32 r = prod % div;
	U32 half_bit = (r != 0U && r < (div >> 1)) ? 1U : 0U;
	U32 val = (q - 11U) + ((r << 1) / div);

	vIO32WriteMsk(DramContext, 0x00201650U, (val << 17) & 0x03fe0000U, 0x03fe0000U);
	vIO32WriteMsk(DramContext, 0x00201664U, half_bit << 2, 0x00000004U);
}

/* 0x08017de4: map detected DRAM size in MiB to tRFC (ns) */
void TRFC_CAL(U32 size_mb)
{
	U32 trfc;

	switch (size_mb) {
	case 64U:   trfc = 90U;  break;
	case 128U:  trfc = 110U; break;
	case 256U:  trfc = 160U; break;
	case 512U:  trfc = 260U; break;
	case 1024U: trfc = 350U; break;
	case 2048U: trfc = 550U; break;
	default:    return;
	}
	TRFC_SET(trfc);
}

/* 0x08015a80: alias-based DRAM capacity probe (32..512 MiB) */
static U32 dramc_probe_size(void)
{
	volatile U32 *base = mmio32(DRAM_BASE + 0x10U);
	U32 size = 0x02000000U; /* 32 MiB */
	U32 i;

	for (i = 5U; i != 0U; i--) {
		volatile U32 *probe = mmio32(DRAM_BASE + size + 0x10U);
		U32 v_probe, v_base;

		*base = 0x12345678U;
		*probe = 0x87654321U;
		v_probe = *probe;
		v_base = *base;

		if (v_probe != 0x87654321U) {
			*probe = 0x87654321U;
			v_probe = *probe;
			v_base = *base;
		}
		if (v_base != 0x12345678U) {
			if (size <= 0x02000000U) {
				printf("DRAMC probe: size=0x%x base=0x%x probe=0x%x strap=0x%x rbus=0x%x fail=0x%x done=0x%x\n",
				       size, v_base, v_probe, dramc_saved_strap,
				       *mmio32(RBUS_REG), raw_u32(DramContext, 0x74U),
				       raw_u32(DramContext, 0x7cU));
			}
			if (v_base == v_probe)
				break;
			return 0U;
		}
		size <<= 1;
	}

	if (is_asic() == 1U)
		TRFC_CAL(size >> 20);

	return size;
}

U64 get_dram_size(void)
{
	return dram_size;
}

/* 0x08015ad8: main AN7552 BL22 DRAMC entrypoint */
U64 dramc_main(void)
{
	U32 strap;

	dramc_saved_strap = *mmio32(STRAP_REG);
	strap = dramc_saved_strap;
	printf("\r\nAN7552DRAMC V0.5\r\n");

	*mmio32(SCU_BASE + 0x40U) = 1U;
	*mmio32(SCU_BASE + 0x40U) = 0U;

	if (is_asic() == 0U) {
#if defined(__arm__) || defined(__thumb__)
		__asm__ volatile("dsb sy" ::: "memory");
#else
		__asm__ volatile("" ::: "memory");
#endif
		udelay(100000U);
		printf("FPGA delay\n");
	}

	if ((*mmio32(BOOT_REG) & 1U) != 0U) {
		gpio_31 = (strap >> 5) & 1U;
		ddr_type = gpio_31;
		gpio_32 = (strap >> 6) & 1U;
		ddr_strap_b7 = (strap >> 7) & 1U;

		if (gpio_31 == 0U) {
			Init_DRAM(3U, 0U, 0U, 1U);
			if (gpio_32 == 0U) {
				*mmio32(RBUS_REG) = (*mmio32(RBUS_REG) & 0x7ffd43f8U) | 0x80001004U;
				*mmio32(RBUS_EN_REG) = 1U;
			} else if (gpio_32 == 1U) {
				*mmio32(RBUS_REG) = (*mmio32(RBUS_REG) & 0x7ffd43f8U) | 0x80001805U;
				*mmio32(RBUS_EN_REG) = 0U;
			}
		} else {
			Init_DRAM(4U, 0U, 0U, 1U);
			if (gpio_32 == 0U) {
				*mmio32(RBUS_REG) = (*mmio32(RBUS_REG) & 0x7ffd43f8U) | 0x80000404U;
				*mmio32(RBUS_EN_REG) = 1U;
			} else if (gpio_32 == 1U) {
				*mmio32(RBUS_REG) = (*mmio32(RBUS_REG) & 0x7ffd43f8U) | 0x8000b005U;
				*mmio32(RBUS_EN_REG) = 0U;
			}
		}
	}

	dram_size = (U64)dramc_probe_size();
	printf("DRAM FLOW DONE!!! size=%u MiB\n", (unsigned int)(dram_size >> 20));
	return dram_size;
}
