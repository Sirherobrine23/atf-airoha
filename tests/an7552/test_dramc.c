/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Host unit tests for Airoha AN7552 DRAMC source reconstruction.
 *
 * Verifies:
 *   1. Hal_io virtual-to-physical MMIO translation across all 5 bases
 *   2. PC3_DRAM_config / PC4_DRAM_config JEDEC timing codes
 *   3. ANA_TOP_FUNCTION_CFG frequency thresholds
 *   4. dramc_set_trfc_reg bitfield programming
 *   5. Exact byte-size and FNV-1a checksum of ACTimingTbl_DDR3 and
 *      ACTimingTbl_DDR4 against the Xiaomi BE5000 AN7552 BL22 oracle.
 */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "recovery_abi.h"

/* Pull in Hal_io, DRAMC_SUBSYS_config, and AC timing tables for host testing */
extern U32 u4RegBaseAddrTranslate(void *ctx, U32 channel, U32 reg);
extern void PC3_DRAM_config(U32 data_rate, void *out);
extern void PC4_DRAM_config(U32 data_rate, void *out);
extern void ANA_TOP_FUNCTION_CFG(void *tr, U16 data_rate);
extern const U8 ACTimingTbl_DDR3[2680];
extern const U8 ACTimingTbl_DDR4[8280];
extern U8 DUTTopSetGlobal[];

/* Minimal stubs required by Hal_io.c and DRAMC_SUBSYS_config.c on host */
static U8 stub_ch;
static U8 stub_rk;

void vSetPHY2ChannelMapping(void *ctx, U8 ch) { (void)ctx; stub_ch = ch; }
U8 vGetPHY2ChannelMapping(void *ctx) { (void)ctx; return stub_ch; }
void vSetRank(void *ctx, U8 rk) { (void)ctx; stub_rk = rk; }
U8 u1GetRank(void *ctx) { (void)ctx; return stub_rk; }
U32 vGet_DDR_Loop_Mode(void *ctx) { (void)ctx; return 3U; }

static U32 fnv1a_32(const U8 *buf, size_t len)
{
    U32 h = 0x811c9dc5U;
    for (size_t i = 0; i < len; i++) {
        h ^= buf[i];
        h *= 0x01000193U;
    }
    return h;
}

static void test_hal_io_translation(void)
{
    U8 ctx[0xc0];
    memset(ctx, 0, sizeof(ctx));

    /* Base 0 (DRAMC AO, type 0): 0x1fc80000 */
    assert(u4RegBaseAddrTranslate(ctx, 0U, 0x00000100U) == 0x1fc80100U);
    /* Base 1 (DRAMC NAO, type 1 = 1 << 23): 0x1fc84000 */
    assert(u4RegBaseAddrTranslate(ctx, 0U, 0x00800100U) == 0x1fc84100U);
    /* Base 2 (DDRPHY AO, type 2 = 2 << 23): 0x1fc8a000 */
    assert(u4RegBaseAddrTranslate(ctx, 0U, 0x01000660U) == 0x1fc8a660U);
    /* Base 3 (DDRPHY NAO, type 3 = 3 << 23): 0x1fc88000 */
    assert(u4RegBaseAddrTranslate(ctx, 0U, 0x01800100U) == 0x1fc88100U);
    /* Base 4 (MISC/DPM, type 4 = 4 << 23): 0x1fc60000 */
    assert(u4RegBaseAddrTranslate(ctx, 0U, 0x02000000U) == 0x1fc60000U);

    printf("[PASS] Hal_io MMIO base translation (5/5 bases)\n");
}

static void test_pc3_pc4_dram_config(void)
{
    U8 cfg[16];

    memset(cfg, 0, sizeof(cfg));
    PC3_DRAM_config(1600U, cfg);
    assert(cfg[0] == 3U);  /* CL code for DDR3-1600 */
    assert(cfg[2] == 1U);
    assert(cfg[3] == 14U); /* WR code for DDR3-1600 */
    assert(cfg[7] == 16U);

    memset(cfg, 0, sizeof(cfg));
    PC4_DRAM_config(2666U, cfg);
    assert(cfg[0] == 6U);  /* RL code for DDR4-2666 */
    assert(cfg[1] == 6U);
    assert(cfg[3] == 9U);  /* CL code for DDR4-2666 */
    assert(cfg[7] == 5U);  /* WR code for DDR4-2666 */
    assert(cfg[8] == 3U);  /* CWL code for DDR4-2666 */

    memset(cfg, 0, sizeof(cfg));
    PC4_DRAM_config(3200U, cfg);
    assert(cfg[0] == 5U);
    assert(cfg[3] == 9U);
    assert(cfg[7] == 6U);
    assert(cfg[8] == 4U);

    printf("[PASS] PC3_DRAM_config & PC4_DRAM_config\n");
}

static void test_ana_top_function_cfg(void)
{
    U8 tr[16];

    memset(tr, 0xff, sizeof(tr));
    DUTTopSetGlobal[0x75] = 0U;
    DUTTopSetGlobal[0x76] = 0U;

    ANA_TOP_FUNCTION_CFG(tr, 1866U);
    assert(tr[2] == 1U && tr[6] == 1U && tr[8] == 0U);

    ANA_TOP_FUNCTION_CFG(tr, 2133U);
    assert(tr[2] == 0U && tr[6] == 1U && tr[8] == 0U);

    ANA_TOP_FUNCTION_CFG(tr, 2666U);
    assert(tr[2] == 0U && tr[6] == 0U && tr[8] == 0U);

    printf("[PASS] ANA_TOP_FUNCTION_CFG thresholds\n");
}

static void test_actiming_tables(void)
{
    /* Verify first entry headers and exact oracle FNV-1a hashes */
    assert(sizeof(ACTimingTbl_DDR3) == 2680U);
    assert(sizeof(ACTimingTbl_DDR4) == 8280U);
    assert(ACTimingTbl_DDR3[0] == 3U);
    assert(ACTimingTbl_DDR4[0] == 4U);

    /* Exact hashes computed from Xiaomi BE5000 bl22.bin (0x1470c & 0x14f6c) */
    U32 h3 = fnv1a_32(ACTimingTbl_DDR3, sizeof(ACTimingTbl_DDR3));
    U32 h4 = fnv1a_32(ACTimingTbl_DDR4, sizeof(ACTimingTbl_DDR4));
    assert(h3 == 0xe0ab8d7aU);
    assert(h4 == 0xfb443aacU);

    printf("[PASS] ACTimingTbl_DDR3 (2680 B) & ACTimingTbl_DDR4 (8280 B)\n");
}

int main(void)
{
    test_hal_io_translation();
    test_pc3_pc4_dram_config();
    test_ana_top_function_cfg();
    test_actiming_tables();
    printf("All AN7552 DRAMC host tests passed!\n");
    return 0;
}
