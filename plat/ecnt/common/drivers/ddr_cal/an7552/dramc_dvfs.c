/*
 * AN7552 dramc_dvfs.c -- reconstructed from Xiaomi BE5000 BL22 (0x8017d54).
 */
#include "recovery_abi.h"

extern void DDRPhyFreqSel(void *ctx, U32 freq_sel);

void vSetDFSTable(void *ctx, void *pFreqTable)
{
	raw_set_u32(ctx, 0x90U, (U32)(uintptr_t)pFreqTable);
}

void vSetDFSFreqSelByTable(void *ctx, void *pFreqTable)
{
	raw_set_u32(ctx, 0x90U, (U32)(uintptr_t)pFreqTable);
	DDRPhyFreqSel(ctx, raw_u32(pFreqTable, 0U));
}

void DVFSSettings(void *ctx)
{
	(void)ctx;
}
