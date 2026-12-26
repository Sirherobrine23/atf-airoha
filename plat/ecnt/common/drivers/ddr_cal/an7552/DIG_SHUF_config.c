/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Airoha AN7552 DRAMC shuffle-group digital configuration.
 *
 * Reconstructed directly from Xiaomi BE5000 AN7552 BL22 (AN7552DRAMC V0.5):
 *   - DIG_CONFIG_SHUF_ALG_TXCA    (0x0800b528)
 *   - DIG_CONFIG_SHUF_MISC        (0x0800b6d0)
 *   - DIG_CONFIG_SHUF_DCM         (0x0800bdf4)
 *   - DIG_CONFIG_SHUF_DQ_DQS      (0x0800c044)
 *   - DIG_CONFIG_SHUF_TX_DLINE    (0x0800c0c8)
 *   - DIG_CONFIG_SHUF_DDRPHY_MISC (0x0800c11c)
 *   - DIG_CONFIG_SHUF             (0x080172f2)
 */

#include "recovery_abi.h"

extern U32 MEM_TYPE;
extern U32 DV_p[];
extern U8 DUTTopSetGlobal[];
extern U8 DUTShufConfigGlobal[];
extern U8 g_dig_shuf_flag_18ee;

extern void DramcBroadcastOnOff(U32 enable);
extern void vSetPHY2ChannelMapping(void *ctx, U8 channel);
extern void vSetRank(void *ctx, U8 rank);
extern void vIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern U32 vPhyByteReadFldAlign(void *ctx, U32 reg, U32 field);
extern void vPhyByteWriteFldAlign(void *ctx, U32 reg, U32 value, U32 field,
                                  U32 all_channels);
extern void DIG_HW_SHUF_CFG(void *ctx, U32 channel, U32 shuffle);
extern void RX_PATH_auto_gen_and_set(void *ctx, U32 channel, U32 shuffle);
extern void TX_PATH_auto_gen_and_set(void *ctx, U32 channel, U32 shuffle);

static const U8 shuf_dq_map_lut[7] = { 1, 2, 3, 0, 0, 2, 3 };

static void DIG_CONFIG_SHUF_ALG_TXCA(void *ctx, U32 ch_id, U32 group_id)
{
    U8 ch_bak = raw_u8(ctx, 0x04);
    const U8 *dfs = (const U8 *)(uintptr_t)DV_p[5U + group_id];
    U32 ca_delay = dfs[11];
    U32 non_pcddr = ((MEM_TYPE & ~4U) != 2U) ? 1U : 0U;
    U32 low3, rep8, rep_non_pcddr;

    vSetPHY2ChannelMapping(ctx, (U8)ch_id);
    raw_set_u32(ctx, 0x98, (group_id != 0U) ? 1U : 0U);

    low3 = (ca_delay & 7U) | ((ca_delay & 7U) << 4) | ((ca_delay & 7U) << 8);
    rep8 = low3 | ((ca_delay & 7U) << 12) | ((ca_delay & 7U) << 16) |
           ((ca_delay & 7U) << 20) | ((ca_delay & 7U) << 24) |
           ((ca_delay & 7U) << 28);

    vPhyByteIO32WriteMsk(ctx, 0x00201618U, rep8, 0x77777777U);
    vPhyByteIO32WriteMsk(ctx, 0x0020161cU, low3 | ((ca_delay & 7U) << 24), 0x07000777U);
    vPhyByteIO32WriteMsk(ctx, 0x00201620U, rep8, 0x77777777U);
    vPhyByteIO32WriteMsk(ctx, 0x00201624U, rep8, 0x77777777U);

    rep_non_pcddr = non_pcddr | (non_pcddr << 4) | (non_pcddr << 8);
    vPhyByteIO32WriteMsk(ctx, 0x00201628U,
                         0x10001111U | (non_pcddr << 16) | (non_pcddr << 20) |
                             (non_pcddr << 24),
                         0x77777777U);
    vPhyByteIO32WriteMsk(ctx, 0x0020162cU, rep_non_pcddr | 0x01000000U, 0x07000777U);

    rep_non_pcddr |= (non_pcddr << 12) | (non_pcddr << 16) | (non_pcddr << 20) |
                     (non_pcddr << 24) | (non_pcddr << 28);
    vPhyByteIO32WriteMsk(ctx, 0x00201630U, rep_non_pcddr, 0x77777777U);
    vPhyByteIO32WriteMsk(ctx, 0x00201634U, rep_non_pcddr, 0x77777777U);

    if (DUTTopSetGlobal[0x77] == 1U && MEM_TYPE == 6U) {
        DramcBroadcastOnOff(0U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00201628U, 0x50U, 0x70U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vSetPHY2ChannelMapping(ctx, ch_bak);
    raw_set_u32(ctx, 0x98, 0U);
}

static U32 shuf_get_dr_magic(U32 dr)
{
    switch (dr) {
    case 400U:  return 6002U;
    case 800U:  return 7355U;
    case 1200U: return 8708U;
    case 1600U: return 10061U;
    case 1866U: return 10960U;
    case 2400U: return 12766U;
    case 2667U: return 13669U;
    case 3200U: return 15472U;
    case 3733U: return 17274U;
    case 4100U: return 18515U;
    case 4266U: return 19077U;
    case 4800U: return 20882U;
    case 5500U: return 23250U;
    case 6400U: return 26294U;
    default:    return 0U;
    }
}

static void DIG_CONFIG_SHUF_MISC(void *ctx, U32 ch_id, U32 group_id)
{
    const U8 *dfs = (const U8 *)(uintptr_t)DV_p[5U + group_id];
    const U8 *ana = (const U8 *)(uintptr_t)DV_p[2];
    U32 dr = raw_u32(dfs, 0);
    U8 aphy_div = ana[1];
    U8 shuf_cfg_b5 = DUTShufConfigGlobal[group_id * 38U + 5U];
    U8 shuf_cfg_b22 = DUTShufConfigGlobal[group_id * 38U + 22U];
    U8 shuf_cfg_b25 = DUTShufConfigGlobal[group_id * 38U + 25U];
    U8 dfs_b11 = dfs[11];
    U8 top_9d = (dr > 2666U) ? DUTTopSetGlobal[0x9d] : 0U;
    U8 top_a0 = DUTTopSetGlobal[0xa0];
    U32 top_73_74 = (U32)(DUTTopSetGlobal[0x73] | DUTTopSetGlobal[0x74]);
    U32 top_75_76 = (U32)(DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]);
    U32 is_div4_no_7374 = (aphy_div == 4U && top_73_74 == 0U) ? 1U : 0U;
    U32 rk_val, rk_flag;
    U8 rank_bak = raw_u8(ctx, 0x0c);
    U8 ch_bak = raw_u8(ctx, 0x04);
    U8 bit2_160c;
    U8 lut_val;
    U32 dr_magic;
    U32 val, tmp;
    U32 r;

    if ((MEM_TYPE & ~4U) == 2U) {
        rk_val = 1U;
        rk_flag = 1U;
    } else {
        rk_val = (U8)(shuf_cfg_b25 << 1);
        rk_flag = 0U;
    }

    if (MEM_TYPE == 2U) {
        bit2_160c = (aphy_div != 4U) ? 1U : 0U;
    } else if (MEM_TYPE == 6U) {
        if (aphy_div == 4U)
            bit2_160c = 0U;
        else
            bit2_160c = (DUTTopSetGlobal[0x77] != 1U) ? 1U : 0U;
    } else {
        bit2_160c = 1U;
    }

    {
        U8 idx = (U8)(dfs[6] - 1U);
        lut_val = (idx <= 6U) ? shuf_dq_map_lut[idx] : 0U;
    }
    dr_magic = shuf_get_dr_magic(dr);

    vSetPHY2ChannelMapping(ctx, (U8)ch_id);
    raw_set_u32(ctx, 0x98, (group_id != 0U) ? 1U : 0U);

    vPhyByteIO32WriteMsk(ctx, 0x012010bcU, is_div4_no_7374 << 8, 0x100U);

    {
        U32 b0 = (aphy_div == 8U) ? 1U : 0U;
        U32 b1 = (aphy_div == 4U) ? 2U : 0U;
        U32 b4 = (aphy_div != 4U) ? 1U :
                 ((DUTTopSetGlobal[0x76] != 0U && top_73_74 != 0U) ? 1U : 0U);
        val = b0 | b1 | (b4 << 4) | (((U32)shuf_cfg_b22 << 12) & 0x1000U) |
              0x40000400U;
        vPhyByteIO32WriteMsk(ctx, 0x00201604U, val, 0xffff1413U);
    }

    if (DUTTopSetGlobal[0x76] != 0U && aphy_div == 4U && top_73_74 != 0U) {
        vPhyByteIO32WriteMsk(ctx, 0x012010bcU, 0x10U, 0x10U);
        vPhyByteIO32WriteMsk(ctx, 0x012010bcU, 0x00U, 0x20U);
    }

    if (DUTTopSetGlobal[0x76] != 0U) {
        if (MEM_TYPE == 6U) {
            if (DUTTopSetGlobal[0x73] != 0U) {
                U32 div8 = (aphy_div == 8U) ? 1U : 0U;
                vPhyByteIO32WriteMsk(ctx, 0x00201604U, div8 ? 0x20U : 0U, 0x20U);
                vPhyByteIO32WriteMsk(ctx, 0x00000000U, div8 ? 0x80U : 0U, 0x80U);
                vPhyByteIO32WriteMsk(ctx, 0x00000238U, 0x20U, 0x20U);
            }
        }
        if (DUTTopSetGlobal[0x76] != 0U && MEM_TYPE == 2U && DUTTopSetGlobal[0x74] != 0U) {
            vPhyByteIO32WriteMsk(ctx, 0x00201604U, 0U, 0x20U);
            vPhyByteIO32WriteMsk(ctx, 0x00000000U, 0U, 0x80U);
            vPhyByteIO32WriteMsk(ctx, 0x00000238U, 0x20U, 0x20U);
        }
    }

    vPhyByteIO32WriteMsk(ctx, 0x00201674U, 0x80000036U, 0x8000003fU);
    vPhyByteIO32WriteMsk(ctx, 0x00201610U, 0xa0020000U, 0xa00f0000U);

    val = (((U32)DUTTopSetGlobal[0x9e] << 10) & 0x400U) |
          (((U32)DUTTopSetGlobal[0x95] << 16) & 0xf0000U) | 0x23fU;
    vPhyByteIO32WriteMsk(ctx, 0x002016a0U, val, 0x000ff7ffU);
    vPhyByteIO32WriteMsk(ctx, 0x0020169cU, 0xd8000000U, 0xf8000000U);

    vSetRank(ctx, rank_bak);
    vPhyByteIO32WriteMsk(ctx, 0x00201680U, (U32)shuf_cfg_b5 << 31, 0x80000000U);
    vPhyByteIO32WriteMsk(ctx, 0x00201600U, 2U, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x0020160cU, (U32)bit2_160c << 2, 4U);

    val = (((U32)top_9d << 15) & 0xffffU) | (((U32)dfs_b11 << 16) & 0x000f0000U) |
          ((aphy_div == 4U) ? 0x2000U : 0U);
    if (dr == 1600U && aphy_div == 8U)
        val |= 0x500U;
    else
        val |= 0x200U;
    vPhyByteIO32WriteMsk(ctx, 0x00201688U, val, 0x038fa71fU);

    val = ((dr <= 1600U) ? 0x10000U : 0U) | 0x03009800U;
    vPhyByteIO32WriteMsk(ctx, 0x01201098U, val, 0x03f1f800U);

    if (aphy_div == 8U) {
        vPhyByteIO32WriteMsk(ctx, 0x01201108U, 2U, 3U);
        vPhyByteIO32WriteMsk(ctx, 0x01201108U, top_75_76 ? 0x20U : 0x50U, 0xf0U);
        vPhyByteIO32WriteMsk(ctx, 0x012010bcU, 0U, 7U);
    } else if (aphy_div == 16U) {
        vPhyByteIO32WriteMsk(ctx, 0x01201108U, 3U, 3U);
        vPhyByteIO32WriteMsk(ctx, 0x01201108U, 0xa0U, 0xf0U);
        vPhyByteIO32WriteMsk(ctx, 0x012010bcU, 0U, 7U);
    } else if (aphy_div == 4U) {
        vPhyByteIO32WriteMsk(ctx, 0x01201108U, 1U, 3U);
        vPhyByteIO32WriteMsk(ctx, 0x01201108U, top_75_76 ? 0x10U : 0U, 0xf0U);
        vPhyByteIO32WriteMsk(ctx, 0x012010bcU, 3U, 7U);
    }

    val = (((U32)g_dig_shuf_flag_18ee << 16) & 0x10000U) |
          (((U32)g_dig_shuf_flag_18ee << 17) & 0x20000U) |
          ((U32)lut_val << 12);
    vPhyByteIO32WriteMsk(ctx, 0x01201094U, val, 0x00033000U);

    if (top_a0 == 0U)
        val = 1U << 16;
    else
        val = ((MEM_TYPE == 2U) ? 1U : 0U) << 16;
    vPhyByteIO32WriteMsk(ctx, 0x0120110cU, val, 0x10000U);

    tmp = (g_dig_shuf_flag_18ee != 0U && dr > 1865U) ? 2U : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x01201094U, tmp | 0x310U, 0x37fU);
    vPhyByteIO32WriteMsk(ctx, 0x012010a0U, 0x8000U, 0x8000U);
    vPhyByteIO32WriteMsk(ctx, 0x002016a4U, 1U, 0xfU);

    for (r = 0U; r < raw_u32(ctx, 0x08); r++) {
        vSetRank(ctx, (U8)r);
        vPhyByteIO32WriteMsk(ctx, 0x01600b64U, (rk_val << 4) & 0x70U, 0x77U);
        vPhyByteIO32WriteMsk(ctx, 0x00601260U, 0U, 0xffU);
    }
    vSetRank(ctx, rank_bak);

    vPhyByteIO32WriteMsk(ctx, 0x002016d8U, 1U, 1U);

    if (top_75_76 == 0U) {
        if (aphy_div == 4U)
            val = 0x000a0900U;
        else if (aphy_div == 8U)
            val = 0x000d0400U;
        else if (aphy_div == 16U)
            val = 0x000f0000U;
        else
            val = 0x000a0000U;
    } else if (MEM_TYPE == 6U) {
        if (aphy_div == 4U)
            val = 0x00060900U;
        else if (aphy_div == 8U)
            val = 0x00080a00U;
        else if (aphy_div == 16U)
            val = 0x000f0000U;
        else
            val = 0x00060000U;
    } else {
        if (aphy_div == 4U)
            val = 0x00060900U;
        else if (aphy_div == 8U)
            val = 0x000d0400U;
        else if (aphy_div == 16U)
            val = 0x000f0000U;
        else
            val = 0x00060000U;
    }
    vPhyByteIO32WriteMsk(ctx, 0x012010acU, val | 0x19U, ~0xe4U);
    vPhyByteIO32WriteMsk(ctx, 0x012010a8U, 0U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x012010b0U, rk_flag << 6, 0xf0U);

    if ((MEM_TYPE & ~4U) == 2U) {
        val = 1U;
    } else {
        val = (ana[4] == 1U || ana[3] == 1U) ? 1U : 0U;
    }
    vPhyByteIO32WriteMsk(ctx, 0x01201128U, val, 1U);
    vPhyByteWriteFldAlign(ctx, 0x00201700U, dr_magic, 0U, 0U);

    vSetPHY2ChannelMapping(ctx, ch_bak);
    raw_set_u32(ctx, 0x98, 0U);
}

static void DIG_CONFIG_SHUF_DCM(void *ctx, U8 ch_id, U8 group_id, U32 dcm_en)
{
    U32 cur_1124;
    U32 top_bits;
    U32 dq_bits;

    (void)ch_id;
    raw_set_u32(ctx, 0x98, (group_id != 0U) ? 1U : 0U);
    cur_1124 = vPhyByteReadFldAlign(ctx, 0x01201124U, 0U);

    if (dcm_en == 1U) {
        U32 val = (((U32)DUTTopSetGlobal[0x98] << 16) & 0x000f0000U) |
                  (((U32)DUTTopSetGlobal[0x97] << 20) & 0x00f00000U) | 7U;
        vPhyByteIO32WriteMsk(ctx, 0x01201120U, val, 0x00ff0007U);
    } else {
        U32 t96 = DUTTopSetGlobal[0x96];
        U32 val = ((t96 << 28) & 0x30000000U) | ((t96 << 24) & 0x03000000U) |
                  ((cur_1124 << 14) & 0xffffU) | (cur_1124 << 30) |
                  ((cur_1124 << 26) & 0x0c000000U) | 0x00400000U;
        vPhyByteIO32WriteMsk(ctx, 0x01201120U, 0x00430000U, 0x00ff0007U);
        vIO32WriteMsk(ctx, 0x01201124U, val, 0xffffffffU);
    }

    vPhyByteIO32WriteMsk(ctx, 0x91200f04U, 0U, 0x000e0000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f84U, 0U, 0x000e0000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1201004U, 0U, 0x000e0000U);

    top_bits = (dcm_en == 0U) ? 0xfd000000U : 0U;
    dq_bits = top_bits | ((dcm_en == 0U) ? 0x00f80000U : 0U);
    vPhyByteIO32WriteMsk(ctx, 0x11200f08U, dq_bits, 0xfdf80000U);
    vPhyByteIO32WriteMsk(ctx, 0x19200f88U, dq_bits, 0xfdf80000U);
    vPhyByteIO32WriteMsk(ctx, 0x21201008U, dq_bits, 0xfdf80000U);

    vPhyByteIO32WriteMsk(ctx, 0x91200efcU, 2U, 2U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f7cU, 2U, 2U);
    vPhyByteIO32WriteMsk(ctx, 0xa1200ffcU, 2U, 2U);
    vPhyByteIO32WriteMsk(ctx, 0x89200e7cU, 2U, 2U);

    vPhyByteIO32WriteMsk(ctx, 0x09200e88U, top_bits | 0x00200000U, 0xfd200000U);
    vPhyByteIO32WriteMsk(ctx, 0x012010a8U, 0U, 2U);
    vPhyByteIO32WriteMsk(ctx, 0x01201120U, (dcm_en << 5) & 0x20U, 0x30U);

    if (dcm_en == 1U) {
        vPhyByteWriteFldAlign(ctx, 0x01201124U, 0x334f3000U, 0U, 0U);
    } else {
        vPhyByteWriteFldAlign(ctx, 0x01201124U, 0x11400000U, 0U, 0U);
        if (dcm_en == 0U)
            vPhyByteIO32WriteMsk(ctx, 0x0020168cU, 0x3fU, 0x3fU);
    }

    vPhyByteIO32WriteMsk(ctx, 0x002016acU, dcm_en << 31, 0x80000000U);
    raw_set_u32(ctx, 0x98, 0U);
}

static void DIG_CONFIG_SHUF_DQ_DQS(void *ctx, U32 ch_id, U32 group_id)
{
    U8 ch_bak = raw_u8(ctx, 0x04);
    U32 non_pcddr = ((MEM_TYPE & ~4U) != 2U) ? 1U : 0U;
    U32 bits67 = (non_pcddr << 6) | (non_pcddr << 7);

    vSetPHY2ChannelMapping(ctx, (U8)ch_id);
    raw_set_u32(ctx, 0x98, (group_id != 0U) ? 1U : 0U);

    vPhyByteIO32WriteMsk(ctx, 0x91200f04U, bits67, 0xc0U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f84U, bits67, 0xc0U);
    vPhyByteIO32WriteMsk(ctx, 0xa1201004U, bits67, 0xc0U);
    vPhyByteIO32WriteMsk(ctx, 0x00201688U, non_pcddr << 12, 0x1000U);

    vSetPHY2ChannelMapping(ctx, ch_bak);
    raw_set_u32(ctx, 0x98, 0U);
}

static void DIG_CONFIG_SHUF_TX_DLINE(void *ctx, U32 ch_id, U32 group_id)
{
    U8 ch_bak = raw_u8(ctx, 0x04);

    (void)ch_id;
    raw_set_u32(ctx, 0x98, (group_id != 0U) ? 1U : 0U);
    vPhyByteIO32WriteMsk(ctx, 0x0020163cU, 0U, 0x00ff0000U);
    vPhyByteIO32WriteMsk(ctx, 0x00201640U, 0U, 0x00ff0000U);
    vPhyByteIO32WriteMsk(ctx, 0x00201638U, 0U, 0x00ff0000U);
    vSetPHY2ChannelMapping(ctx, ch_bak);
    raw_set_u32(ctx, 0x98, 0U);
}

static void DIG_CONFIG_SHUF_DDRPHY_MISC(void *ctx, U32 ch_id, U32 group_id)
{
    const U8 *dfs = (const U8 *)(uintptr_t)DV_p[5U + group_id];
    U32 dr = raw_u32(dfs, 0);
    U8 aphy_div = dfs[7];
    U32 val;

    DIG_CONFIG_SHUF_TX_DLINE(ctx, ch_id, group_id);
    raw_set_u32(ctx, 0x98, (group_id != 0U) ? 1U : 0U);

    val = (aphy_div == 16U) ? (0x004d0000U | 0x370U) : (0x00430000U | 0x3c0U);
    if (dr <= 1866U)
        val |= 1U;
    if (dr <= 400U)
        val |= 2U;
    vPhyByteIO32WriteMsk(ctx, 0x0120109cU, val, 0x007f07f3U);
    raw_set_u32(ctx, 0x98, 0U);
}

void DIG_CONFIG_SHUF(void *ctx, U32 ch_id, U32 group_id)
{
    raw_set_u32(ctx, 0x98, 0U);
    DIG_CONFIG_SHUF_DCM(ctx, (U8)ch_id, (U8)group_id, 0U);
    DIG_CONFIG_SHUF_ALG_TXCA(ctx, ch_id, group_id);
    DIG_HW_SHUF_CFG(ctx, (U8)ch_id, (U8)group_id);

    DramcBroadcastOnOff(0U);
    RX_PATH_auto_gen_and_set(ctx, 0U, group_id);
    RX_PATH_auto_gen_and_set(ctx, 1U, group_id);
    TX_PATH_auto_gen_and_set(ctx, 0U, group_id);
    TX_PATH_auto_gen_and_set(ctx, 1U, group_id);
    vSetPHY2ChannelMapping(ctx, 0U);
    DramcBroadcastOnOff(1U);

    DIG_CONFIG_SHUF_MISC(ctx, ch_id, group_id);
    DIG_CONFIG_SHUF_DQ_DQS(ctx, ch_id, group_id);
    vSetPHY2ChannelMapping(ctx, (U8)ch_id);
    raw_set_u32(ctx, 0x98, 0U);
    DIG_CONFIG_SHUF_DDRPHY_MISC(ctx, ch_id, group_id);
}
