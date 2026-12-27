/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Airoha AN7552 DRAMC subsystem configuration and global state.
 *
 * Reconstructed directly from Xiaomi BE5000 AN7552 BL22 (AN7552DRAMC V0.5):
 *   - ANA_TOP_FUNCTION_CFG    (0x0800c19c)
 *   - ANA_CLK_DIV_config      (0x0800c1d4)
 *   - DRAMC_SUBSYS_PRE_CONFIG (0x0800c468)
 *   - PC4_DRAM_config         (0x08017526)
 *   - PC3_DRAM_config         (0x08017622)
 */

#include "recovery_abi.h"

extern U32 vGet_DDR_Loop_Mode(void *ctx);

U32 MEM_TYPE = 2U;
U32 DV_p[16];
U8 DUTTopSetGlobal[0x100] __attribute__((aligned(4)));
U8 DUTShufConfigGlobal[0x100] __attribute__((aligned(4)));
U8 HWFUNCEnableGlobal[0x40] __attribute__((aligned(4)));

static U8 ana_top_p[0x20] __attribute__((aligned(4)));
static U8 ANA_option[0x40] __attribute__((aligned(4)));
static U8 PC3_INIT[0x20] __attribute__((aligned(4)));
static U8 PC4_INIT[0x20] __attribute__((aligned(4)));
static U8 DFS_TOP[10][16] __attribute__((aligned(4)));

static U16 ns_to_tck_ru(U32 ns, U16 data_rate)
{
    U32 prod;
    U16 q;

    if (data_rate == 0U)
        return 0xffffU;

    prod = ns * (U32)data_rate;
    q = (U16)(prod / 2000U);
    if (prod > (U32)q * 2000U)
        q++;
    return q;
}

static U8 pc4_get_wr_code(U32 data_rate)
{
    U8 tck = (U8)ns_to_tck_ru(15U, (U16)data_rate);

    if ((U32)(tck - 25U) <= 1U)
        return 8U;
    if ((U32)(tck - 23U) <= 1U)
        return 6U;
    if ((U32)(tck - 21U) <= 1U)
        return 7U;
    if ((U32)(tck - 19U) <= 1U)
        return 5U;
    if ((U32)(tck - 17U) <= 1U)
        return 4U;
    if ((U32)(tck - 15U) <= 1U)
        return 3U;
    if ((U32)(tck - 13U) <= 1U)
        return 2U;
    if ((U32)(tck - 11U) <= 1U)
        return 1U;
    return 0U;
}

static U8 pc4_get_cwl_code(U32 data_rate)
{
    if (data_rate - 2668U <= 532U)
        return 4U;
    if (data_rate - 2401U <= 266U)
        return 3U;
    if (data_rate - 1867U <= 533U)
        return 2U;
    if (data_rate - 1334U <= 532U)
        return 1U;
    return 0U;
}

static U8 pc4_get_rl_code(U32 data_rate)
{
    if (data_rate - 2934U <= 266U)
        return 5U;
    if (data_rate - 2668U < 266U)
        return 7U;
    if (data_rate - 2401U <= 266U)
        return 6U;
    if (data_rate - 2134U <= 266U)
        return 5U;
    if (data_rate - 1867U <= 266U)
        return 4U;
    if (data_rate - 1601U < 266U)
        return 3U;
    return (data_rate <= 1600U) ? 2U : 0xffU;
}

static U8 pc4_get_cl_code(U32 data_rate)
{
    if (data_rate - 2934U <= 266U)
        return 9U;
    if (data_rate - 2668U < 266U)
        return 10U;
    if (data_rate - 2401U <= 266U)
        return 9U;
    if (data_rate - 2134U <= 266U)
        return 8U;
    if (data_rate - 1867U <= 266U)
        return 7U;
    if (data_rate - 1601U < 266U)
        return 5U;
    return (data_rate <= 1600U) ? 3U : 0xffU;
}

void PC4_DRAM_config(U32 data_rate, void *out)
{
    U8 *p = (U8 *)out;

    p[0] = pc4_get_rl_code(data_rate);
    p[1] = 6U;
    p[2] = 0U;
    p[3] = pc4_get_cl_code(data_rate);
    p[4] = 0U;
    p[5] = 0U;
    p[6] = 0U;
    p[7] = pc4_get_wr_code(data_rate);
    p[8] = pc4_get_cwl_code(data_rate);
}

static U8 pc3_get_cl_code(U32 data_rate)
{
    if (data_rate - 2401U <= 266U)
        return 7U;
    if (data_rate - 2134U <= 266U)
        return 6U;
    if (data_rate - 1867U <= 266U)
        return 5U;
    if (data_rate - 1601U < 266U)
        return 4U;
    if (data_rate - 1334U <= 266U)
        return 3U;
    if (data_rate - 1067U <= 266U)
        return 4U;
    if (data_rate - 801U < 266U)
        return 1U;
    return (data_rate <= 800U) ? 0U : 0xffU;
}

static U8 pc3_get_wr_code(U32 data_rate)
{
    if (data_rate - 1867U <= 266U)
        return 5U;
    if (data_rate - 1601U < 266U)
        return 3U;
    if (data_rate - 1334U <= 266U)
        return 14U;
    if (data_rate - 1067U <= 266U)
        return 3U;
    if (data_rate - 801U < 266U)
        return 8U;
    return (data_rate <= 800U) ? 4U : 0xffU;
}

void PC3_DRAM_config(U32 data_rate, void *out)
{
    U8 *p = (U8 *)out;

    p[0] = pc3_get_cl_code(data_rate);
    p[1] = 0U;
    p[2] = 1U;
    p[3] = pc3_get_wr_code(data_rate);
    p[4] = 0U;
    p[5] = 0U;
    p[6] = 0U;
    p[7] = 16U;
}

void ANA_TOP_FUNCTION_CFG(void *tr, U16 data_rate)
{
    U8 *p = (U8 *)tr;
    U8 low_rate = (data_rate <= 1866U) ? 1U : 0U;
    U8 flag = low_rate;

    p[2] = low_rate;
    if ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) == 0U)
        flag = (data_rate <= 2400U) ? 1U : 0U;
    p[6] = flag;
    p[8] = 0U;
}

void ANA_CLK_DIV_config(void *ana_div, void *dfs_cfg)
{
    U8 *out = (U8 *)ana_div;
    U8 *dfs = (U8 *)dfs_cfg;
    void *ctx;
    U32 data_rate = raw_u16(dfs, 0);
    U8 aphy_div = dfs[7];
    U8 dphy_div = dfs[8];
    U32 mck_freq;
    U32 loop_mode;
    U8 is_open_loop;
    U8 is_semi_open;
    U8 is_closed_or_semi;
    U8 ser_mode;
    U8 fbksel;
    U32 half_dr = data_rate >> 1;
    U32 dqs_clk;
    U32 ck_clk = 0U;
    U32 pll_in_clk = 0U;
    U8 div4_en = 0U;
    U8 div2_en = 0U;
    U32 vco_freq;
    U32 mem_type = MEM_TYPE;

    ctx = (void *)(uintptr_t)raw_u32(DUTTopSetGlobal, 0);
    out[1] = aphy_div;
    out[0] = dphy_div;
    raw_set_u32(out, 28, 0U);
    raw_set_u32(out, 32, 0U);
    mck_freq = data_rate / aphy_div;
    ser_mode = (U8)(aphy_div / dphy_div);
    out[2] = ser_mode;

    loop_mode = vGet_DDR_Loop_Mode(ctx);
    is_open_loop = (loop_mode == 1U) ? 1U : 0U;
    is_semi_open = (loop_mode == 2U) ? 1U : 0U;
    is_closed_or_semi = (loop_mode == 3U || loop_mode == 2U) ? 1U : 0U;
    out[3] = is_open_loop;
    out[4] = is_semi_open;
    out[5] = is_closed_or_semi;

    dqs_clk = data_rate / ((U32)dphy_div << 1);
    if (ser_mode == 2U) {
        fbksel = 1U;
    } else if (is_open_loop == 1U) {
        fbksel = (dphy_div > 1U) ? 1U : 0U;
    } else {
        U8 tmp = (U8)((dphy_div >> 1) * is_semi_open * is_closed_or_semi);
        if ((int)dqs_clk < 600)
            tmp = (U8)(tmp + (is_closed_or_semi ^ 1U));
        fbksel = tmp;
    }

    dqs_clk = dqs_clk + (U32)fbksel * dqs_clk;
    out[6] = fbksel;

    if (is_open_loop == 1U) {
        if (data_rate == 2667U && is_semi_open != 1U) {
            div4_en = (U8)((1U - is_semi_open) * (1U - is_open_loop));
            out[7] = div4_en;
            div2_en = 0U;
        } else {
            out[7] = 0U;
            div2_en = 0U;
        }
    } else {
        ck_clk = (1U - is_semi_open) * half_dr;
        if (is_semi_open == 1U) {
            pll_in_clk = half_dr << 1;
            if (data_rate == 2667U) {
                out[7] = 0U;
                div2_en = 0U;
            } else {
                out[7] = 0U;
                if (data_rate == 1200U && is_closed_or_semi != 0U && pll_in_clk < 1200U)
                    div2_en = (U8)(1U - is_open_loop);
            }
        } else {
            if (is_closed_or_semi != 0U)
                pll_in_clk = dqs_clk << 1;
            else
                pll_in_clk = ((int)dqs_clk < 600) ? 0U : dqs_clk;

            if (data_rate == 2667U) {
                div4_en = (ck_clk < 1200U) ? (U8)((1U - is_semi_open) * (1U - is_open_loop)) : 0U;
                out[7] = div4_en;
                div2_en = 0U;
            } else {
                out[7] = 0U;
                if (data_rate == 1200U && is_closed_or_semi != 0U && pll_in_clk < 1200U)
                    div2_en = (U8)(1U - is_open_loop);
            }
        }
    }
    out[8] = div2_en;

    if ((mem_type & ~4U) == 2U) {
        U32 a = (pll_in_clk + (U32)out[8] * pll_in_clk) << 1;
        U32 b = (ck_clk + (U32)out[7] * ck_clk) << 1;
        vco_freq = (a < b) ? b : a;
        raw_set_u32(out, 20, vco_freq);
        out[9] = 0U;
        if (mem_type == 2U) {
            U16 val = (DUTTopSetGlobal[0x75] == 1U) ? 0x0707U : 0x0101U;
            raw_set_u16(out, 10, val);
        } else if (mem_type == 6U) {
            if (DUTTopSetGlobal[0x75] == 1U) {
                raw_set_u16(out, 10, 0x0707U);
            } else {
                U8 v = (out[1] == 8U) ? 6U : 1U;
                out[10] = v;
                out[11] = v;
            }
        }
    } else {
        if (is_open_loop == 1U) {
            vco_freq = half_dr << 3;
            raw_set_u32(out, 20, vco_freq);
            out[9] = 0U;
        } else {
            U32 d = (U32)out[8] + 1U;
            if (is_semi_open == 1U) {
                vco_freq = (data_rate * d) << 1;
            } else {
                U32 a = (d * pll_in_clk) << 1;
                U32 b = (ck_clk + (U32)out[7] * ck_clk) << 1;
                vco_freq = (b < a) ? a : b;
            }
            raw_set_u32(out, 20, vco_freq);
            out[9] = (U8)(((vco_freq / pll_in_clk) >> 1) / ((U32)out[8] + 1U) - 1U);
        }
    }

    {
        U32 max_clk = (half_dr < dqs_clk) ? dqs_clk : half_dr;
        U32 sel = max_clk * ((U32)is_semi_open * is_closed_or_semi) +
                  dqs_clk * ((1U - is_semi_open) * is_closed_or_semi);
        U8 ratio = (U8)(pll_in_clk / mck_freq);

        out[12] = (sel == 0U) ? 0U : ratio;
        out[13] = (is_semi_open != 0U) ? 0U : (U8)(ck_clk / mck_freq);
        out[14] = (is_closed_or_semi != 0U) ? 0U : (U8)(dqs_clk / mck_freq);
        out[15] = ratio;
        out[16] = (data_rate > 4265U) ? 1U : 0U;
        out[24] = 32U;
        out[25] = (fbksel == 1U) ? 64U : 32U;
    }
}

void DRAMC_SUBSYS_PRE_CONFIG(void *ctx, void *dv_p)
{
    U8 *dv = (U8 *)dv_p;
    U32 i;
    U8 *dfs0;
    U8 *dfs1;
    U8 *top = ana_top_p;

    (void)ctx;

    dv[1] = DUTTopSetGlobal[0x8a];
    dv[2] = 1U;
    raw_set_u32(dv, 4, (U32)(uintptr_t)ana_top_p);
    raw_set_u32(dv, 8, (U32)(uintptr_t)ANA_option);
    raw_set_u32(dv, 12, (U32)(uintptr_t)PC3_INIT);
    raw_set_u32(dv, 16, (U32)(uintptr_t)PC4_INIT);

    for (i = 0U; i < 10U; i++)
        raw_set_u32(dv, 20U + i * 4U, (U32)(uintptr_t)DFS_TOP[i]);

    dfs0 = (U8 *)(uintptr_t)raw_u32(dv, 20);
    dfs1 = (U8 *)(uintptr_t)raw_u32(dv, 24);

    if (MEM_TYPE == 2U || MEM_TYPE == 6U) {
        U32 dr = raw_u32(DUTShufConfigGlobal, 0x22);
        U8 aphy_div = DUTShufConfigGlobal[0x21];
        U8 dphy_div = DUTShufConfigGlobal[0x20];
        U8 is_ddr4 = (MEM_TYPE == 6U) ? 1U : 0U;
        U8 byte_mode = DUTTopSetGlobal[0x83];

        raw_set_u32(dfs0, 0, dr);
        dfs0[6] = is_ddr4;
        dfs0[7] = aphy_div;
        dfs0[8] = dphy_div;
        dfs0[9] = 0U;
        dfs0[10] = 0U;
        dfs0[11] = 0U;

        raw_set_u32(dfs1, 0, dr);
        dfs1[6] = is_ddr4;
        dfs1[7] = aphy_div;
        dfs1[8] = dphy_div;
        dfs1[9] = 0U;
        dfs1[10] = 0U;
        dfs1[11] = 0U;

        top[7] = DUTTopSetGlobal[0xab];
        top[5] = ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) == 0U) ? 1U : 0U;
        top[4] = DUTTopSetGlobal[0x9b];
        top[3] = DUTTopSetGlobal[0xa0];
        top[0] = byte_mode;
        top[1] = (byte_mode == 3U) ? 1U : 0U;

        dv[0] = DUTTopSetGlobal[0x87];
        dv[1] = 1U;
        dv[2] = 0U;

        if (MEM_TYPE == 2U)
            PC3_DRAM_config(raw_u32(dfs0, 0), PC3_INIT);
        else
            PC4_DRAM_config(raw_u32(dfs0, 0), PC4_INIT);
    }

    ANA_TOP_FUNCTION_CFG((void *)(uintptr_t)raw_u32(dv, 4),
                         raw_u16((void *)(uintptr_t)raw_u32(dv, 20), 0));
    ANA_CLK_DIV_config((void *)(uintptr_t)raw_u32(dv, 8),
                       (void *)(uintptr_t)raw_u32(dv, 20));
}
