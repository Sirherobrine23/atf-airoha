/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Airoha AN7552 DRAMC analog PHY and MPLL initialization.
 *
 * Reconstructed directly from Xiaomi BE5000 AN7552 BL22 (AN7552DRAMC V0.5):
 *   - ana_cfg_pll_div_shuf    (0x0800cbac)
 *   - ana_cfg_dll_nonshuf     (0x0800d34c)
 *   - ana_cfg_dll_shuf        (0x0800d4cc)
 *   - ana_cfg_tx_shuf         (0x0800d810)
 *   - ana_cfg_rx_nonshuf      (0x0800d9bc)
 *   - ana_cfg_rx_shuf         (0x0800e39c)
 *   - ana_cfg_dq_shuf         (0x0800e544)
 *   - ana_cfg_rx_vref_nonshuf (0x0800e798)
 *   - ana_cfg_misc_nonshuf    (0x0800e984)
 *   - ana_cfg_clk_en_nonshuf  (0x0800ea38)
 *   - ana_cfg_io_nonshuf      (0x0800eb24)
 *   - ana_cfg_tx_nonshuf      (0x0800ec54)
 *   - ana_cfg_imp_nonshuf     (0x0800ed14)
 *   - ana_cfg_imp_shuf        (0x0800ed40)
 *   - ana_cfg_ca_nonshuf      (0x0800ed5c)
 *   - ana_cfg_pll_post        (0x0800ed8c)
 *   - ANA_Config_shuffle      (0x0800eef4)
 *   - ana_cfg_pll_enable      (0x0800ef3c)
 *   - ana_cfg_pll_post_div    (0x0800f034)
 *   - ana_cfg_dll_enable      (0x0800f524)
 *   - ana_cfg_pll_pre_reset   (0x0800f74c)
 *   - ANA_init                (0x0800f904)
 *   - MPLL_Config             (0x0800f938)
 */

#include "recovery_abi.h"

extern U32 MEM_TYPE;
extern U32 DV_p[];
extern U8 DUTTopSetGlobal[];
extern U8 DUTShufConfigGlobal[];

extern void udelay(U32 us);
extern int printf(const char *fmt, ...);
extern void DramcBroadcastOnOff(U32 enable);
extern void vSetPHY2ChannelMapping(void *ctx, U8 channel);
extern void vSetRank(void *ctx, U8 rank);
extern void vIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern U32 vPhyByteReadFldAlign(void *ctx, U32 reg, U32 field);
extern void vPhyByteWriteFldAlign(void *ctx, U32 reg, U32 value, U32 field,
                                  U32 all_channels);
extern void DRAMC_SUBSYS_PRE_CONFIG(void *ctx, void *dv_p);
extern void DIG_HW_ATTRIBUTE_INIT(void);

static const U8 pll_div_lut_b5e6[13] = {
    1U, 0U, 0U, 0U, 2U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 3U
};

static const U8 pll_div_lut_b5f3[7] = {
    1U, 0U, 2U, 0U, 0U, 0U, 3U
};

static const U8 pll_div_lut_b5fa[9] = {
    2U, 0U, 1U, 0U, 2U, 0U, 0U, 0U, 3U
};

static const U32 rx_pin_bit_masks[18] = {
    0x00000001U, 0x00000002U, 0x00000004U, 0x00000008U,
    0x00000010U, 0x00000020U, 0x00000040U, 0x00000080U,
    0x00000400U, 0x00010000U, 0x00020000U, 0x00040000U,
    0x00080000U, 0x00100000U, 0x00200000U, 0x00400000U,
    0x00800000U, 0x01000000U
};

/* 0x0800cbac */
static void ana_cfg_pll_div_shuf(void *ctx, const U8 *pll_cfg,
                                 const U8 *ana_cfg, U32 group_id)
{
    const U8 *shuf = &DUTShufConfigGlobal[group_id * 38U];
    U8 shuf_b25 = shuf[25];
    U8 shuf_b4 = shuf[4];
    U8 p1 = pll_cfg[1];
    U8 p1_idx = (U8)(p1 - 4U);
    U32 div_code = (p1_idx <= 12U) ? pll_div_lut_b5e6[p1_idx] : 0U;
    U32 div4_val = (p1 == 4U) ? 0x10U : 0U;
    U32 div_b29 = (div_code << 29) & 0x20000000U;
    U32 div16_val;
    U8 p2, p6_adj, p13_idx, p15;
    U32 p13_val, p15_val, p34_val, p47_val, p16_b6;

    vPhyByteIO32WriteMsk(ctx, 0x51200f38U, div4_val, 0x30U);
    vPhyByteIO32WriteMsk(ctx, 0x99200fb8U, (pll_cfg[1] == 4U) ? 0x10U : 0U,
                         0x30U);
    vPhyByteIO32WriteMsk(ctx, 0x61201038U, div_code << 4, 0x30U);

    vPhyByteIO32WriteMsk(ctx, 0x91200ef0U, div_b29, 0x20000000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f70U, div_b29, 0x20000000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1200ff0U, div_b29, 0x20000000U);

    div16_val = (pll_cfg[1] == 16U) ? 0x30000U : 0x20000U;
    vPhyByteIO32WriteMsk(ctx, 0x49200e80U, div16_val, 0x30000U);
    div16_val = (pll_cfg[1] == 16U) ? 0x30000U : 0x20000U;
    vPhyByteIO32WriteMsk(ctx, 0x51200f00U, div16_val, 0x30000U);
    div16_val = (pll_cfg[1] == 16U) ? 0x30000U : 0x20000U;
    vPhyByteIO32WriteMsk(ctx, 0x59200f80U, div16_val, 0x30000U);
    div16_val = (pll_cfg[1] == 16U) ? 0x30000U : 0x20000U;
    vPhyByteIO32WriteMsk(ctx, 0x61201000U, div16_val, 0x30000U);

    if (shuf_b25 == 1U) {
        U32 shuf4_b3 = ((U32)shuf_b4 << 3) & 8U;

        vPhyByteIO32WriteMsk(ctx, 0x89200e60U, 1U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x91200ee0U, 1U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x99200f60U, 1U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0xa1200fe0U, 1U, 1U);

        vPhyByteIO32WriteMsk(ctx, 0x49200eb8U, 0x80U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f38U, 0x80U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x99200fb8U, 0x80U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x61201038U, 0x80U, 0x80U);

        vPhyByteIO32WriteMsk(ctx, 0x89200e60U, shuf4_b3, 8U);
        vPhyByteIO32WriteMsk(ctx, 0x91200ee0U, shuf4_b3, 8U);
        vPhyByteIO32WriteMsk(ctx, 0x99200f60U, shuf4_b3, 8U);
        vPhyByteIO32WriteMsk(ctx, 0xa1200fe0U, shuf4_b3, 8U);
    } else {
        vPhyByteIO32WriteMsk(ctx, 0x89200e60U, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x91200ee0U, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x99200f60U, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0xa1200fe0U, 0U, 1U);

        vPhyByteIO32WriteMsk(ctx, 0x49200eb8U, 0U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f38U, 0U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x99200fb8U, 0U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x61201038U, 0U, 0x80U);

        vPhyByteIO32WriteMsk(ctx, 0x89200e60U, 0U, 8U);
        vPhyByteIO32WriteMsk(ctx, 0x91200ee0U, 0U, 8U);
        vPhyByteIO32WriteMsk(ctx, 0x99200f60U, 0U, 8U);
        vPhyByteIO32WriteMsk(ctx, 0xa1200fe0U, 0U, 8U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x09200e64U, 0U, 0x30000U);
    vPhyByteIO32WriteMsk(ctx, 0x11200ee4U, 0U, 0x30000U);
    vPhyByteIO32WriteMsk(ctx, 0x19200f64U, 0U, 0x30000U);
    vPhyByteIO32WriteMsk(ctx, 0x21200fe4U, 0U, 0x30000U);

    vPhyByteIO32WriteMsk(ctx, 0x09200e64U, 0U, 0xc0000U);
    vPhyByteIO32WriteMsk(ctx, 0x11200ee4U, 0U, 0xc0000U);
    vPhyByteIO32WriteMsk(ctx, 0x19200f64U, 0U, 0xc0000U);
    vPhyByteIO32WriteMsk(ctx, 0x21200fe4U, 0U, 0xc0000U);

    p2 = pll_cfg[2];
    if (p2 == 4U)
        p6_adj = (U8)(pll_cfg[6] + 1U);
    else if (p2 == 8U)
        p6_adj = (U8)(pll_cfg[6] + 2U);
    else if (p2 == 2U)
        p6_adj = pll_cfg[6];
    else
        p6_adj = 0U;

    vPhyByteIO32WriteMsk(ctx, 0x49200eb8U, (pll_cfg[1] == 4U) ? 0x10U : 0U,
                         0x30U);
    vPhyByteIO32WriteMsk(ctx, 0x89200e70U, ((U32)p6_adj << 29) & 0x20000000U,
                         0x20000000U);

    p13_idx = (U8)(pll_cfg[13] - 2U);
    p13_val = (p13_idx <= 6U) ? ((U32)pll_div_lut_b5f3[p13_idx] << 8) : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p13_val, 0x300U);
    vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p13_val, 0x300U);
    vPhyByteIO32WriteMsk(ctx, 0x61201018U, p13_val, 0x300U);

    p15 = pll_cfg[15];
    p15_val = (p15 <= 8U) ? ((U32)pll_div_lut_b5fa[p15] << 8) : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x49200e98U, p15_val, 0x300U);

    p34_val = (((U32)pll_cfg[3] << 21) & 0x200000U) |
              (((U32)pll_cfg[4] << 20) & 0x100000U);
    vPhyByteIO32WriteMsk(ctx, 0x91200ef0U, p34_val, 0x300000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f70U, p34_val, 0x300000U);
    if (DUTTopSetGlobal[0x76] == 0U)
        vPhyByteIO32WriteMsk(ctx, 0xa1200ff0U, p34_val, 0x300000U);

    p47_val = 0x04000000U |
              (((U32)pll_cfg[11] << 8) & 0x3f00U) |
              ((pll_cfg[4] == 0U && pll_cfg[7] != 0U) ? 4U : 0U) |
              ((pll_cfg[4] == 0U && pll_cfg[7] == 0U) ? 1U : 0U);
    vPhyByteIO32WriteMsk(ctx, 0x91200ef4U, p47_val, 0x04003f05U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f74U, p47_val, 0x04003f05U);
    vPhyByteIO32WriteMsk(ctx, 0xa1200ff4U, p47_val, 0x04003f05U);

    vPhyByteIO32WriteMsk(ctx, 0x89200e70U,
                         (pll_cfg[5] != 0U) ? 0x04100010U : 0U,
                         0x8410003fU);
    vPhyByteIO32WriteMsk(ctx, 0x89200ea8U, 0x28000U, 0x28000U);

    if (ana_cfg[1] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x89200ea8U, 0x80000U, 0x80000U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x89200ea8U, 0x80000U, 0x80000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x89200ea8U, 0U, 0x80000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x89200e70U,
                         (((U32)pll_cfg[3] << 21) & 0x200000U) |
                             ((raw_u32(pll_cfg, 32) < 1600U) ? 0x400000U : 0U),
                         0xe00000U);
    vPhyByteIO32WriteMsk(ctx, 0x89200eb4U, ((U32)pll_cfg[6] << 1) & 2U, 2U);
    vPhyByteIO32WriteMsk(ctx, 0x89200e74U,
                         0x04000000U |
                             (((U32)pll_cfg[10] << 8) & 0x3f00U) |
                             (((U32)pll_cfg[9] << 1) & 2U),
                         0x04003f02U);
    vPhyByteIO32WriteMsk(ctx, 0x89200e74U, ((U32)pll_cfg[9] << 1) & 2U, 2U);

    if (DUTTopSetGlobal[0x76] != 0U) {
        U32 val = (MEM_TYPE != 2U && pll_cfg[1] == 8U) ? 0x48U : 0x88U;

        vPhyByteWriteFldAlign(ctx, 0x09200e8cU, val, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x11200f0cU, val, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x19200f8cU, val, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x2120100cU, val, 0U, 0U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x89200e70U,
                         (pll_cfg[12] == 8U) ? 0x08000000U : 0U,
                         0x08000000U);

    p16_b6 = ((U32)pll_cfg[16] << 6) & 0x40U;
    if (ana_cfg[1] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p16_b6, 0x40U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p16_b6, 0x40U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, 0U, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, 0U, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, 0U, 0x40U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x09200ea4U, 0x800U, 0x800U);
    vPhyByteIO32WriteMsk(ctx, 0x09200ea4U, 0x800U, 0x800U);
}

/* 0x0800d34c */
static void ana_cfg_dll_nonshuf(void *ctx, const U8 *ana_cfg)
{
    if (ana_cfg[4] == 1U) {
        if (ana_cfg[1] == 1U) {
            vPhyByteIO32WriteMsk(ctx, 0x89000478U, 0x60000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0x910004f8U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0x99000578U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0xa10005f8U, 0x70000000U, 0xf0000000U);
        } else {
            DramcBroadcastOnOff(0U);
            vPhyByteIO32WriteMsk(ctx, 0x89000478U, 0x60000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0x910004f8U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0x99000578U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0xa10005f8U, 0x70000000U, 0xf0000000U);
            vSetPHY2ChannelMapping(ctx, 1U);
            vPhyByteIO32WriteMsk(ctx, 0x89000478U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0x910004f8U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0x99000578U, 0x70000000U, 0xf0000000U);
            vPhyByteIO32WriteMsk(ctx, 0xa10005f8U, 0x70000000U, 0xf0000000U);
            vSetPHY2ChannelMapping(ctx, 0U);
            DramcBroadcastOnOff(1U);
        }
    }

    vPhyByteIO32WriteMsk(ctx, 0x89000470U, 0x00200000U, 0x003ba800U);
    vPhyByteIO32WriteMsk(ctx, 0x910004f0U, 0U, 0x003ae800U);
    vPhyByteIO32WriteMsk(ctx, 0x99000570U, 0U, 0x003ae800U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005f0U, 0U, 0x003ae800U);

    vPhyByteIO32WriteMsk(ctx, 0x89000478U, 0U, 0x060001f0U);
    vPhyByteIO32WriteMsk(ctx, 0x910004f8U, 0U, 0x060001f0U);
    vPhyByteIO32WriteMsk(ctx, 0x99000578U, 0U, 0x060001f0U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005f8U, 0U, 0x060001f0U);
}

/* 0x0800d4cc */
static void ana_cfg_dll_shuf(void *ctx, const U8 *pll_cfg, const U8 *ana_cfg)
{
    U8 a2 = ana_cfg[2];
    U32 is_m6_d8 = (MEM_TYPE == 6U && pll_cfg[1] == 8U) ? 0x80000U : 0U;
    U32 val_e94 = (((U32)a2 << 26) & 0x04000000U) |
                  ((a2 == 0U) ? 0x02009000U : 0x00007000U);
    U32 val_e98 = (((U32)a2 << 13) & 0x2000U) |
                  (((U32)a2 << 14) & 0x4000U) |
                  ((a2 == 0U) ? 0x01000000U : 0U) |
                  is_m6_d8 | 0x1c10U;
    U32 p16_b6;

    if (ana_cfg[1] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x49200e94U, val_e94, 0x0ef0f000U);
        vPhyByteIO32WriteMsk(ctx, 0x49200e98U, val_e98, 0x01fc7c10U);
        vPhyByteWriteFldAlign(ctx, 0x49200e9cU,
                              vPhyByteReadFldAlign(ctx, 0x49200e9cU, 0x42000U) | 1U,
                              0x42000U, 0U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x49200e94U, val_e94, 0x0ef0f000U);
        vPhyByteIO32WriteMsk(ctx, 0x49200e98U, val_e98, 0x01fc7c10U);
        vPhyByteWriteFldAlign(ctx, 0x49200e9cU,
                              vPhyByteReadFldAlign(ctx, 0x49200e9cU, 0x42000U) | 1U,
                              0x42000U, 0U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x49200e94U, 0x04007000U, 0x0ef0f000U);
        vPhyByteIO32WriteMsk(ctx, 0x49200e98U, is_m6_d8 | 0x7c10U, 0x01fc7c10U);
        vPhyByteWriteFldAlign(ctx, 0x49200e9cU,
                              vPhyByteReadFldAlign(ctx, 0x49200e9cU, 0x42000U) | 1U,
                              0x42000U, 0U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x51200f14U, 0x04007000U, 0x0ef0f000U);
    vPhyByteIO32WriteMsk(ctx, 0x51200f18U, is_m6_d8 | 0x7c10U, 0x01fc7c10U);
    vPhyByteIO32WriteMsk(ctx, 0x59200f94U, 0x04007000U, 0x0ef0f000U);
    vPhyByteIO32WriteMsk(ctx, 0x59200f98U, is_m6_d8 | 0x7c10U, 0x01fc7c10U);
    vPhyByteIO32WriteMsk(ctx, 0x61201014U, 0x04707000U, 0x0ef0f000U);
    vPhyByteIO32WriteMsk(ctx, 0x61201018U, is_m6_d8 | 0x7c10U, 0x01fc7c10U);

    p16_b6 = ((U32)pll_cfg[16] << 6) & 0x40U;
    if (ana_cfg[1] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p16_b6, 0x40U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p16_b6, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p16_b6, 0x40U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, 0U, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, 0U, 0x40U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, 0U, 0x40U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }
}

/* 0x0800d810 */
static void ana_cfg_tx_shuf(void *ctx, const U8 *ana_cfg)
{
    U32 a3_b19 = ((U32)ana_cfg[3] << 19) & 0x80000U;

    vPhyByteIO32WriteMsk(ctx, 0x89200ea8U, 0x12000U, 0x12800U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f28U, 0x2e800U, 0x2e800U);
    vPhyByteIO32WriteMsk(ctx, 0x51200f28U, a3_b19, 0x80000U);
    vPhyByteIO32WriteMsk(ctx, 0x59200fa8U, 0x2e800U, 0x2e800U);
    vPhyByteIO32WriteMsk(ctx, 0x59200fa8U, a3_b19, 0x80000U);
    vPhyByteIO32WriteMsk(ctx, 0x61201028U, 0x2e800U, 0x2e800U);
    vPhyByteIO32WriteMsk(ctx, 0x61201028U, a3_b19, 0x80000U);

    if ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) != 0U) {
        vPhyByteIO32WriteMsk(ctx, 0x49200e78U, 0x1000U, 0x3071U);
        vPhyByteIO32WriteMsk(ctx, 0x51200ef8U, 0x3000U, 0x3071U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f78U, 0x3000U, 0x3071U);
        vPhyByteIO32WriteMsk(ctx, 0x61200ff8U, 0x3000U, 0x3071U);
    } else {
        vPhyByteIO32WriteMsk(ctx, 0x49200e78U, 0x1071U, 0x3071U);
        vPhyByteIO32WriteMsk(ctx, 0x51200ef8U, 0x3071U, 0x3071U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f78U, 0x3071U, 0x3071U);
        vPhyByteIO32WriteMsk(ctx, 0x61200ff8U, 0x3071U, 0x3071U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x91200f04U, 0U, 0xe0000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f84U, 0U, 0xe0000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1201004U, 0U, 0xe0000U);
    vPhyByteIO32WriteMsk(ctx, 0x09200e84U, 0xa0000U, 0xa0000U);

    vPhyByteIO32WriteMsk(ctx, 0x91200ef4U, 0x80000000U, 0x80000000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f74U, 0x80000000U, 0x80000000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1200ff4U, 0x80000000U, 0x80000000U);
    vPhyByteIO32WriteMsk(ctx, 0x89200e74U, 0x80000000U, 0x80000000U);
}

/* 0x0800d9bc */
static void ana_cfg_rx_nonshuf(void *ctx, const U8 *ana_cfg)
{
    U32 mt = MEM_TYPE;
    U32 val_48c = 0U;
    U32 val_50c, is_pcddr_b25, i;

    if (mt == 2U)
        val_48c = 0x80000U;
    else if (mt == 6U)
        val_48c = 0x20000U;
    if ((mt & ~4U) != 2U)
        val_48c |= 0x200000U;
    vPhyByteIO32WriteMsk(ctx, 0x8900048cU, val_48c, 0x2a0000U);

    if (MEM_TYPE == 2U)
        val_50c = 0x80000U | ((ana_cfg[5] == 0U) ? 0x20000U : 0U);
    else if (MEM_TYPE == 6U)
        val_50c = 0x20000U;
    else
        val_50c = (ana_cfg[5] == 0U) ? 0x20000U : 0U;

    vPhyByteIO32WriteMsk(ctx, 0x9100050cU, val_50c, 0x3a0000U);
    vPhyByteIO32WriteMsk(ctx, 0x9900058cU, val_50c, 0x3a0000U);
    if (DUTTopSetGlobal[0x76] == 0U)
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, val_50c, 0x3a0000U);

    vPhyByteIO32WriteMsk(ctx, 0x8900047cU, 0xc000U, 0xff70c003U);
    vPhyByteIO32WriteMsk(ctx, 0x510004fcU, 0U, 0x00303003U);
    vPhyByteIO32WriteMsk(ctx, 0x5900057cU, 0U, 0x00303003U);
    vPhyByteIO32WriteMsk(ctx, 0x610005fcU, 0U, 0x00303003U);

    vPhyByteIO32WriteMsk(ctx, 0x89000480U, 4U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x91000500U, 4U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x99000580U, 4U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000600U, 4U, 4U);

    if (DUTTopSetGlobal[0x76] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x090004d0U, 0U, 0x01000000U);
        vPhyByteIO32WriteMsk(ctx, 0x11000550U, 0U, 0x01000000U);
        vPhyByteIO32WriteMsk(ctx, 0x190005d0U, 0U, 0x01000000U);
        vPhyByteIO32WriteMsk(ctx, 0x090004d0U, 0U, 0x00100000U);
        vPhyByteIO32WriteMsk(ctx, 0x11000550U, 0U, 0x00100000U);
        vPhyByteIO32WriteMsk(ctx, 0x190005d0U, 0U, 0x00100000U);
        vPhyByteWriteFldAlign(ctx, 0x11000558U, 0x20000U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x190005d8U, 0x20000U, 0U, 0U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x89000480U, 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x91000500U, 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x99000580U, 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000600U, 8U, 8U);

    is_pcddr_b25 = ((MEM_TYPE & ~4U) == 2U) ? 0x02000000U : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x11000534U, is_pcddr_b25, 0x02000000U);
    vPhyByteIO32WriteMsk(ctx, 0x190005b4U, is_pcddr_b25, 0x02000000U);
    vPhyByteIO32WriteMsk(ctx, 0x21000634U, is_pcddr_b25, 0x02000000U);
    vPhyByteIO32WriteMsk(ctx, 0x090004b4U, is_pcddr_b25, 0x02000000U);

    if (DUTTopSetGlobal[0x75] == 1U) {
        if (DUTTopSetGlobal[0x81] == 3U || DUTTopSetGlobal[0x81] == 4U) {
            for (i = 0U; i < 18U; i++)
                vPhyByteIO32WriteMsk(ctx, 0x11000530U, 0U, rx_pin_bit_masks[i]);
            for (i = 0U; i < 18U; i++)
                vPhyByteIO32WriteMsk(ctx, 0x190005b0U, 0U, rx_pin_bit_masks[i]);
        } else {
            U32 is_pc = ((MEM_TYPE & ~4U) == 2U) ? 1U : 0U;
            U32 b0_set = is_pc ? 0x010a00f5U : 0U;
            U32 b1_set = is_pc ? 0x010500faU : 0U;

            for (i = 0U; i < 18U; i++)
                vPhyByteIO32WriteMsk(ctx, 0x11000530U,
                                     b0_set & rx_pin_bit_masks[i],
                                     rx_pin_bit_masks[i]);
            for (i = 0U; i < 18U; i++)
                vPhyByteIO32WriteMsk(ctx, 0x190005b0U,
                                     b1_set & rx_pin_bit_masks[i],
                                     rx_pin_bit_masks[i]);
        }
    } else {
        for (i = 0U; i < 18U; i++)
            vPhyByteIO32WriteMsk(ctx, 0x11000530U, 0U, rx_pin_bit_masks[i]);
    }

    if ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) == 0U) {
        U32 b2_set = ((MEM_TYPE == 6U) ? 0x000f000fU : 0U) |
                     (((MEM_TYPE & ~4U) == 2U) ? 0x01000400U : 0U);

        for (i = 0U; i < 18U; i++)
            vPhyByteIO32WriteMsk(ctx, 0x21000630U,
                                 b2_set & rx_pin_bit_masks[i],
                                 rx_pin_bit_masks[i]);
    }
}

/* 0x0800e39c */
static void ana_cfg_rx_shuf(void *ctx, const U8 *ana_cfg)
{
    U32 a6_val = 0xa0000000U | (ana_cfg[6] & 1U);
    U32 a3_b2 = ((U32)ana_cfg[3] << 2) & 4U;

    vPhyByteIO32WriteMsk(ctx, 0x49200eb8U, 0U, 0x00ff0800U);
    vPhyByteIO32WriteMsk(ctx, 0x89200eb4U, 1U, 0x00010081U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f34U, a6_val, 0xf0078089U);
    vPhyByteIO32WriteMsk(ctx, 0x99200fb4U, a6_val, 0xf0078089U);
    vPhyByteIO32WriteMsk(ctx, 0x61201034U, a6_val, 0xf0078089U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f38U, 0U, 0x800U);
    vPhyByteIO32WriteMsk(ctx, 0x99200fb8U, 0U, 0x800U);
    vPhyByteIO32WriteMsk(ctx, 0x61201038U, 0U, 0x800U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f34U, 0U, 0x3000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200fb4U, 0U, 0x3000U);
    vPhyByteIO32WriteMsk(ctx, 0x61201034U, 0U, 0x3000U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f38U, 0U, 0xff0000U);
    vPhyByteIO32WriteMsk(ctx, 0x51200f44U, 0U, 0xc00000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200fb8U, 0U, 0xff0000U);
    vPhyByteIO32WriteMsk(ctx, 0x59200fc4U, 0U, 0xc00000U);
    vPhyByteIO32WriteMsk(ctx, 0x61201038U, 0U, 0xff0000U);
    vPhyByteIO32WriteMsk(ctx, 0x61201038U, 0U, 0xc00000U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f34U, a3_b2, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x99200fb4U, a3_b2, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x61201034U, a3_b2, 4U);

    vPhyByteIO32WriteMsk(ctx, 0x89200eb4U, 0U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x49200e78U, 0U, 0x30000U);
}

/* 0x0800e544 */
static void ana_cfg_dq_shuf(void *ctx, U32 group_id, U32 flag)
{
    U8 rank_bak = raw_u8(ctx, 0x0c);
    const U8 *ana = (const U8 *)(uintptr_t)DV_p[1];
    const U8 *dfs = (const U8 *)(uintptr_t)DV_p[5U + group_id];
    U8 a3 = ana[3];
    U8 d6 = dfs[6];
    U32 v_fc = 0x8000U | (((U32)d6 << 8) & 0x700U) |
               (((U32)a3 << 3) & 8U) | (((U32)a3 << 2) & 4U);
    U32 v_00 = (((U32)a3 << 1) & 2U) | (a3 & 1U);
    U32 v_f8 = (((U32)a3 << 17) & 0x20000U) | (((U32)a3 << 16) & 0x10000U);
    U32 b5;
    U8 rk;

    vPhyByteIO32WriteMsk(ctx, 0x91200efcU, v_fc, 0x870cU);
    vPhyByteIO32WriteMsk(ctx, 0x51200f00U, v_00, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x51200ef8U, v_f8, 0x30000U);
    vPhyByteIO32WriteMsk(ctx, 0x51200f30U, 0x1e0000U, 0x1e0000U);

    vPhyByteIO32WriteMsk(ctx, 0x99200f7cU, v_fc, 0x870cU);
    vPhyByteIO32WriteMsk(ctx, 0x59200f80U, v_00, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x59200f78U, v_f8, 0x30000U);
    vPhyByteIO32WriteMsk(ctx, 0x59200fb0U, 0x1e0000U, 0x1e0000U);

    vPhyByteIO32WriteMsk(ctx, 0xa1200ffcU, v_fc, 0x870cU);
    vPhyByteIO32WriteMsk(ctx, 0x61201000U, v_00, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x61200ff8U, v_f8, 0x30000U);
    vPhyByteIO32WriteMsk(ctx, 0x61201030U, 0x1e0000U, 0x1e0000U);

    for (rk = 0U; rk < raw_u32(ctx, 0x08); rk++) {
        vSetRank(ctx, rk);
        vPhyByteIO32WriteMsk(ctx, 0x51600a4cU, 0x1000U, 0x1000U);
        vPhyByteIO32WriteMsk(ctx, 0x59600accU, 0x1000U, 0x1000U);
    }
    vSetRank(ctx, rank_bak);

    vPhyByteIO32WriteMsk(ctx, 0x91200eecU, 0U, 0x70000U);
    vPhyByteIO32WriteMsk(ctx, 0x99200f6cU, 0U, 0x70000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1200fecU, 0x30000U, 0x70000U);

    b5 = (flag != 0U && group_id == 0U) ? 0x20U : 0U;
    vPhyByteWriteFldAlign(ctx, 0x51200f1cU,
                          (vPhyByteReadFldAlign(ctx, 0x51200f1cU, 0x42000U) & ~0x60U) | b5,
                          0U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x59200f9cU,
                          (vPhyByteReadFldAlign(ctx, 0x59200f9cU, 0x42000U) & ~0x60U) | b5,
                          0U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x6120101cU,
                          (vPhyByteReadFldAlign(ctx, 0x6120101cU, 0x42000U) & ~0x60U) | b5,
                          0U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x49200e9cU,
                          vPhyByteReadFldAlign(ctx, 0x49200e9cU, 0x42000U) | 0x60U,
                          0U, 0U);
}

/* 0x0800e798 */
static void ana_cfg_rx_vref_nonshuf(void *ctx)
{
    U32 mt = MEM_TYPE;
    U32 v_48c = (mt == 2U) ? 0x40000U : ((mt == 6U) ? 0x10000U : 0U);
    U32 v_50c = ((mt == 2U) ? 0x40000U : 0x10000U) | 0x1040U;

    vPhyByteIO32WriteMsk(ctx, 0x8900048cU, v_48c, 0x5c040U);

    vPhyByteIO32WriteMsk(ctx, 0x9100050cU, v_50c, 0x5d0c0U);
    vPhyByteIO32WriteMsk(ctx, 0x91000500U, 0x402U, 0x402U);
    vPhyByteIO32WriteMsk(ctx, 0x9900058cU, v_50c, 0x5d0c0U);
    vPhyByteIO32WriteMsk(ctx, 0x99000580U, 0x402U, 0x402U);
    vPhyByteIO32WriteMsk(ctx, 0xa100060cU, v_50c, 0x5d0c0U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000600U, 0x402U, 0x402U);

    vPhyByteIO32WriteMsk(ctx, 0x89000498U, 0x11U, 0x11U);
    vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x11U, 0x11U);
    vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x11U, 0x11U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x11U, 0x11U);

    vPhyByteIO32WriteMsk(ctx, 0x89000494U, 0x100U, 0x100U);
    vPhyByteIO32WriteMsk(ctx, 0x91000514U, 0x2000U, 0x2000U);
    vPhyByteIO32WriteMsk(ctx, 0x99000594U, 0x2000U, 0x2000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000614U, 0x2000U, 0x2000U);

    if (MEM_TYPE == 2U || MEM_TYPE == 6U) {
        vPhyByteIO32WriteMsk(ctx, 0x11000508U, 0x10000U, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x19000588U, 0x10000U, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x21000608U, 0x10000U, 0x10000U);
    }
}

/* 0x0800e984 */
static void ana_cfg_misc_nonshuf(void *ctx)
{
    vPhyByteIO32WriteMsk(ctx, 0x090004a0U, 0x00180101U, 0x00181f1fU);

    if (DUTTopSetGlobal[0x81] != DUTTopSetGlobal[0x80]) {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x2000U, 0x2000U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x80000000U, 0x80000000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x2000U, 0x2000U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x80000000U, 0x80000000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    } else {
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x2000U, 0x2000U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x80000000U, 0x80000000U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x090004a0U, 0U, 0x00100000U);
}

/* 0x0800ea38 */
static void ana_cfg_clk_en_nonshuf(void *ctx)
{
    vPhyByteIO32WriteMsk(ctx, 0x010006b4U, 0U, 5U);
    vPhyByteIO32WriteMsk(ctx, 0x910004e0U, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x99000560U, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005e0U, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x89000460U, 0U, 1U);

    if (DUTTopSetGlobal[0x76] == 1U) {
        if (MEM_TYPE == 2U) {
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 1U, 1U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0U, 0x1000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0U, 0x20000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0x600000U, 0x700000U);
        } else {
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 1U, 1U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0x100U, 0x100U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0U, 0x1000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0U, 0x20000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 2U, 6U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0U, 0xe000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000044U, 0x600000U, 0x700000U);
        }
    }
}

/* 0x0800eb24 */
static void ana_cfg_io_nonshuf(void *ctx, const U8 *ana_cfg)
{
    U32 flag_75_76 = (U32)(DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]);
    U32 a7 = ana_cfg[7];
    U32 v_6b4, v_4e0, non_pc, v_460;

    if ((MEM_TYPE & ~4U) == 2U)
        vPhyByteIO32WriteMsk(ctx, 0x89000490U, 0x20U, 0x30U);

    v_6b4 = 0x004007faU |
            ((a7 << 11) & 0x00000800U) |
            ((a7 << 12) & 0x00001000U) |
            ((a7 << 13) & 0x00002000U) |
            ((a7 << 17) & 0x00020000U) |
            ((a7 << 18) & 0x00040000U) |
            ((a7 << 19) & 0x00080000U) |
            ((a7 << 20) & 0x00100000U);
    vPhyByteIO32WriteMsk(ctx, 0x010006b4U, v_6b4, 0x005e3ffaU);

    v_4e0 = (flag_75_76 != 0U) ? 0x1ffe23f0U : 0x1ffe23d0U;
    vPhyByteIO32WriteMsk(ctx, 0x910004e0U, v_4e0, 0x1fff33f0U);
    vPhyByteIO32WriteMsk(ctx, 0x99000560U, v_4e0, 0x1fff33f0U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005e0U, v_4e0, 0x1fff33f0U);

    non_pc = ((MEM_TYPE & ~4U) != 2U) ? 1U : 0U;
    v_460 = 0x1ffe23f0U | (non_pc << 16) | (non_pc << 15) |
            (non_pc << 3) | (non_pc << 2) | (non_pc << 1);
    vPhyByteIO32WriteMsk(ctx, 0x89000460U, v_460, 0x1fffa3feU);
    vPhyByteIO32WriteMsk(ctx, 0x01000688U, 0x00aa2910U, 0x00ffff10U);
}

/* 0x0800ec54 */
static void ana_cfg_tx_nonshuf(void *ctx, const U8 *ana_cfg)
{
    vPhyByteIO32WriteMsk(ctx, 0x910004e0U, 0xe0004000U, 0xe0004000U);
    vPhyByteIO32WriteMsk(ctx, 0x99000560U, 0xe0004000U, 0xe0004000U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005e0U, 0xe0004000U, 0xe0004000U);
    vPhyByteIO32WriteMsk(ctx, 0x89000460U, 0xe0004000U, 0xe0004000U);

    vPhyByteIO32WriteMsk(ctx, 0x010006b4U, 0x1c000U, 0x1c000U);
    vPhyByteIO32WriteMsk(ctx, 0x010007d0U, 2U, 2U);

    if (ana_cfg[1] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x89000460U, 0x1000U, 0x1000U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x89000460U, 0x1000U, 0x1000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x89000460U, 0U, 0x1000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }
}

/* 0x0800ed14 */
static void ana_cfg_imp_nonshuf(void *ctx)
{
    vPhyByteIO32WriteMsk(ctx, 0x01201120U, 0x30000U, 0xf0000U);
    vPhyByteIO32WriteMsk(ctx, 0x010006ccU, 0U, 0x80000U);
}

/* 0x0800ed40 */
static void ana_cfg_imp_shuf(void *ctx)
{
    vPhyByteWriteFldAlign(ctx, 0x01201124U, 0x333f3f00U, 0U, 0U);
}

/* 0x0800ed5c */
static void ana_cfg_ca_nonshuf(void *ctx)
{
    vPhyByteIO32WriteMsk(ctx, 0x010006c0U, 0U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x010006c0U, 4U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x010006c0U, 0U, 0xf0U);
}

/* 0x0800ed8c */
static void ana_cfg_pll_post(void *ctx, const U8 *ana_cfg)
{
    U8 a0 = ana_cfg[0];

    vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0x3003U, 0x3003U);
    vPhyByteIO32WriteMsk(ctx, 0x01000684U, 0x80000000U, 0x80000000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 1U, 1U);

    DramcBroadcastOnOff(0U);
    vPhyByteIO32WriteMsk(ctx, 0x00000208U, 0U, 3U);
    vSetPHY2ChannelMapping(ctx, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x00000208U, 2U, 3U);
    vSetPHY2ChannelMapping(ctx, 0U);

    if (a0 == 0U) {
        vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0x40000U, 0xc0000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0xc0000U, 0xc0000U);
    } else if (a0 == 2U) {
        vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0U, 0xc0000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0x80000U, 0xc0000U);
    } else {
        vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0U, 0xc0000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x0100069cU, 0U, 0xc0000U);
    }

    vSetPHY2ChannelMapping(ctx, 0U);
    DramcBroadcastOnOff(1U);

    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 2U, 0xeU);
    udelay(1U);
    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 0U, 0xeU);
    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 0x11U, 0x31U);
    udelay(1U);
    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 0x20000000U, 0x20000000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000854U, 0x50000000U, 0xd0000000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000854U, 0U, 0x10000000U);
    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 0x80U, 0x80U);
}

/* 0x0800eef4 */
static void ANA_Config_shuffle(void *ctx, const U8 *ana_cfg, U32 group_id)
{
    ana_cfg_tx_shuf(ctx, ana_cfg);
    ana_cfg_rx_shuf(ctx, ana_cfg);
    ana_cfg_dq_shuf(ctx, group_id, 1U);
    ana_cfg_imp_shuf(ctx);
    ana_cfg_pll_div_shuf(ctx, (const U8 *)(uintptr_t)DV_p[2], ana_cfg, group_id);
    ana_cfg_dll_shuf(ctx, (const U8 *)(uintptr_t)DV_p[2], ana_cfg);
}

/* 0x0800ef3c */
static void ana_cfg_pll_enable(void *ctx)
{
    if (DUTTopSetGlobal[0x76] != 0U) {
        if (MEM_TYPE == 2U) {
            vPhyByteIO32WriteMsk(ctx, 0x01200900U, 0U, 0x1c000000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000040U, 2U, 3U);
            vPhyByteIO32WriteMsk(ctx, 0x01000040U, 0x20U, 0xf0U);
        } else {
            vPhyByteIO32WriteMsk(ctx, 0x01200900U, 0x04000000U, 0x1c000000U);
            vPhyByteIO32WriteMsk(ctx, 0x01000040U, 2U, 3U);
            vPhyByteIO32WriteMsk(ctx, 0x01000040U, 0x30U, 0xf0U);
        }
    }

    if (DUTTopSetGlobal[0x76] == 1U)
        vPhyByteIO32WriteMsk(ctx, 0x01200900U, 0x0408U, 0xffffU);
    else
        vPhyByteIO32WriteMsk(ctx, 0x01200900U, 0x0184U, 0xffffU);

    vPhyByteIO32WriteMsk(ctx, 0x01200920U, 0U, 0xffffU);
    vPhyByteIO32WriteMsk(ctx, 0x01000008U, 0x10000U, 0x10000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000004U, 0U, 0x11U);
    vPhyByteIO32WriteMsk(ctx, 0x01000000U, 0x80000000U, 0x80000000U);

    if (DUTTopSetGlobal[0x76] == 1U)
        vPhyByteIO32WriteMsk(ctx, 0x01200900U, 0U, 0xffffU);

    udelay((DUTTopSetGlobal[0x7b] != 0U) ? 2U : 20U);
}

/* 0x0800f034 */
static void ana_cfg_pll_post_div(void *ctx, const U8 *pll_cfg)
{
    U32 non_pc = ((MEM_TYPE & ~4U) != 2U) ? 1U : 0U;
    U8 p8 = pll_cfg[8];
    U32 p74 = ((pll_cfg[7] == 0U) ? 1U : 0U) |
              ((pll_cfg[4] == 0U && pll_cfg[7] != 0U) ? 2U : 0U);
    U32 v_534, p4_b10;

    vPhyByteIO32WriteMsk(ctx, 0x010007c4U, 0U, 0x00100010U);
    vPhyByteIO32WriteMsk(ctx, 0x11200f24U, 0x20400U, 0x20400U);
    vPhyByteIO32WriteMsk(ctx, 0x19200fa4U, 0x20400U, 0x20400U);
    vPhyByteIO32WriteMsk(ctx, 0x21201024U, 0x20400U, 0x20400U);
    vPhyByteIO32WriteMsk(ctx, 0x09200ea4U, 0x20400U, 0x20400U);

    vPhyByteIO32WriteMsk(ctx, 0x11200f24U, 0x880aec00U, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x19200fa4U, 0x880aec00U, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x21201024U, 0x880aec00U, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x09200ea4U,
                         0x880a0c00U | (non_pc << 16) | (non_pc << 15) |
                             (non_pc << 13),
                         0x880bac00U);

    vPhyByteIO32WriteMsk(ctx, 0x01200940U, 3U, 0xffffU);
    vPhyByteIO32WriteMsk(ctx, 0x01200948U, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000008U, 0U, 0x600000U);

    vPhyByteIO32WriteMsk(ctx, 0x89200e74U,
                         (((U32)p8 << 2) & 4U) | ((p8 == 0U) ? 1U : 0U), 5U);
    vPhyByteIO32WriteMsk(ctx, 0x89200e74U, ((U32)pll_cfg[9] << 1) & 2U, 2U);

    vPhyByteIO32WriteMsk(ctx, 0x51200f3cU, p74, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x59200fbcU, p74, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x6120103cU, p74, 3U);

    vPhyByteIO32WriteMsk(ctx, 0x49200ebcU,
                         (((U32)p8 << 1) & 2U) | ((p8 == 0U) ? 1U : 0U), 3U);

    if ((MEM_TYPE & ~4U) == 2U) {
        vPhyByteWriteFldAlign(ctx, 0x51200f1cU, 3U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x59200f9cU, 3U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x6120101cU, 3U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x49200e9cU, 3U, 0U, 0U);

        if (DUTTopSetGlobal[0x76] == 0U) {
            vPhyByteWriteFldAlign(ctx, 0x09200e8cU, 8U, 0U, 0U);
            vPhyByteWriteFldAlign(ctx, 0x11200f0cU, 8U, 0U, 0U);
            vPhyByteWriteFldAlign(ctx, 0x19200f8cU, 8U, 0U, 0U);
            vPhyByteWriteFldAlign(ctx, 0x2120100cU, 8U, 0U, 0U);
        } else {
            if (pll_cfg[1] == 4U) {
                vPhyByteWriteFldAlign(ctx, 0x09200e8cU, 0x88U, 0U, 0U);
                vPhyByteWriteFldAlign(ctx, 0x11200f0cU, 0x88U, 0U, 0U);
                vPhyByteWriteFldAlign(ctx, 0x19200f8cU, 0x88U, 0U, 0U);
                vPhyByteWriteFldAlign(ctx, 0x2120100cU, 0x88U, 0U, 0U);
            }
            if (pll_cfg[1] == 8U) {
                vPhyByteWriteFldAlign(ctx, 0x09200e8cU, 0x48U, 0U, 0U);
                vPhyByteWriteFldAlign(ctx, 0x11200f0cU, 0x48U, 0U, 0U);
                vPhyByteWriteFldAlign(ctx, 0x19200f8cU, 0x48U, 0U, 0U);
                vPhyByteWriteFldAlign(ctx, 0x2120100cU, 0x48U, 0U, 0U);
            }
        }

        vPhyByteIO32WriteMsk(ctx, 0x51200f4cU, 0x20000U, 0x20000U);
        vPhyByteIO32WriteMsk(ctx, 0x99200fccU, 0x20000U, 0x20000U);
        vPhyByteIO32WriteMsk(ctx, 0x6120104cU, 0x20000U, 0x20000U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x8900046cU, 0U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x910004ecU, 0U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x9900056cU, 0U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005ecU, 0U, 8U);

    vPhyByteIO32WriteMsk(ctx, 0x8900046cU, 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x910004ecU, 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x9900056cU, 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0xa10005ecU, 8U, 8U);

    vPhyByteIO32WriteMsk(ctx, 0x01200948U, 1U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000008U, 0x600000U, 0x600000U);

    v_534 = ((MEM_TYPE == 2U) ? 0x20000000U : 0U) | 0x00200000U;
    vPhyByteIO32WriteMsk(ctx, 0x11000534U, v_534, 0x20600000U);
    vPhyByteIO32WriteMsk(ctx, 0x190005b4U, v_534, 0x20600000U);
    vPhyByteIO32WriteMsk(ctx, 0x21000634U, v_534, 0x20600000U);
    vPhyByteIO32WriteMsk(ctx, 0x090004b4U, v_534, 0x20600000U);

    if ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) != 0U) {
        vPhyByteIO32WriteMsk(ctx, 0x02047038U, 0x0c000000U, 0x0c000000U);
        vPhyByteIO32WriteMsk(ctx, 0x910004e0U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x99000560U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x02047020U, 0x10000000U, 0x10000000U);
    }

    p4_b10 = ((U32)pll_cfg[4] << 10) & 0x400U;
    vPhyByteIO32WriteMsk(ctx, 0x11200f24U, p4_b10, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x19200fa4U, p4_b10, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x21201024U, p4_b10, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x09200ea4U, 0U, 0x880bac00U);
}

/* 0x0800f524 */
static void ana_cfg_dll_enable(void *ctx, const U8 *pll_cfg, const U8 *ana_cfg)
{
    U8 a2 = ana_cfg[2];
    U8 a1 = ana_cfg[1];
    U32 p34_b16 = (pll_cfg[3] == 0U && pll_cfg[4] == 0U) ? 0x10000U : 0U;

    vPhyByteIO32WriteMsk(ctx, 0x89000494U, 0x200U, 0x200U);
    vPhyByteIO32WriteMsk(ctx, 0x91000514U, 0x8000U, 0x8000U);
    vPhyByteIO32WriteMsk(ctx, 0x99000594U, 0x8000U, 0x8000U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000614U, 0x8000U, 0x8000U);

    if (a2 == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x49200e98U,
                             (pll_cfg[3] == 0U) ? 0x10000U : 0U, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p34_b16, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p34_b16, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p34_b16, 0x10000U);
    } else {
        if (a1 == 1U) {
            vPhyByteIO32WriteMsk(ctx, 0x49200e98U, 0x10000U, 0x10000U);
            udelay(1U);
        } else {
            DramcBroadcastOnOff(0U);
            vPhyByteIO32WriteMsk(ctx, 0x49200e98U, 0x10000U, 0x10000U);
            udelay(1U);
            vSetPHY2ChannelMapping(ctx, 1U);
            vPhyByteIO32WriteMsk(ctx, 0x49200e98U, 0x10000U, 0x10000U);
            vSetPHY2ChannelMapping(ctx, 0U);
            DramcBroadcastOnOff(1U);
        }

        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p34_b16, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p34_b16, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p34_b16, 0x10000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x51200f18U, p34_b16, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x59200f98U, p34_b16, 0x10000U);
        vPhyByteIO32WriteMsk(ctx, 0x61201018U, p34_b16, 0x10000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    udelay(1U);
    vPhyByteIO32WriteMsk(ctx, 0x010007c4U, 0x00100010U, 0x00100010U);
}

/* 0x0800f74c */
static void ana_cfg_pll_pre_reset(void *ctx, const U8 *pll_cfg)
{
    U32 no_75_76 = ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) == 0U) ? 1U : 0U;
    U32 v_f24 = 0x80000400U | (no_75_76 ? 0x080ae800U : 0U);
    U32 non_pc = ((MEM_TYPE & ~4U) != 2U) ? 1U : 0U;

    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, 1U, 0x31U);
    udelay(1U);
    vIO32WriteMsk(ctx, 0x0100066cU, 0U, 1U);

    if (pll_cfg[3] == 0U) {
        vIO32WriteMsk(ctx, 0x0100066cU, 0U, 0xeU);
        vIO32WriteMsk(ctx, 0x0100066cU, 2U, 0xeU);
        udelay(1U);
        vIO32WriteMsk(ctx, 0x0100066cU, 0U, 0xeU);
    }

    vPhyByteWriteFldAlign(ctx, 0x51200f18U, 0U, 0x40110U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x59200f98U, 0U, 0x40110U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x61201018U, 0U, 0x40110U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x49200e98U, 0U, 0x40110U, 0U);

    vPhyByteIO32WriteMsk(ctx, 0x11200f24U, v_f24, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x19200fa4U, v_f24, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x21201024U, 0x880aec00U, 0x880aec00U);
    vPhyByteIO32WriteMsk(ctx, 0x09200ea4U,
                         0x880a0c00U | (non_pc << 16) | (non_pc << 15) |
                             (non_pc << 13),
                         0x880bac00U);

    vIO32WriteMsk(ctx, 0x01200948U, 0U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000008U, 0U, 0x600000U);
    vIO32WriteMsk(ctx, 0x01000000U, 0U, 0x80000000U);
    vIO32WriteMsk(ctx, 0x01000008U, 0U, 0x10000U);
}

/* 0x08017724 */
static void ana_cfg_nonshuf_all(void *ctx, const U8 *ana_cfg)
{
    ana_cfg_misc_nonshuf(ctx);
    ana_cfg_clk_en_nonshuf(ctx);
    ana_cfg_io_nonshuf(ctx, ana_cfg);
    ana_cfg_tx_nonshuf(ctx, ana_cfg);
    ana_cfg_rx_nonshuf(ctx, ana_cfg);
    ana_cfg_rx_vref_nonshuf(ctx);
    ana_cfg_imp_nonshuf(ctx);
    ana_cfg_ca_nonshuf(ctx);
    ana_cfg_dll_nonshuf(ctx, ana_cfg);
}

/* 0x0801776a */
static void ana_cfg_init_and_shuf(void *ctx, const U8 *ana_cfg)
{
    ana_cfg_nonshuf_all(ctx, ana_cfg);
    ANA_Config_shuffle(ctx, ana_cfg, 0U);
}

/* 0x08017782 */
static void ana_cfg_post_init(void *ctx, const U8 *pll_cfg, const U8 *ana_cfg)
{
    ana_cfg_pll_enable(ctx);
    ana_cfg_pll_post_div(ctx, pll_cfg);
    ana_cfg_pll_post(ctx, ana_cfg);
    ana_cfg_dll_enable(ctx, pll_cfg, ana_cfg);
}

/* 0x0800f904 */
void ANA_init(void *ctx)
{
    DRAMC_SUBSYS_PRE_CONFIG(ctx, DV_p);
    DIG_HW_ATTRIBUTE_INIT();
    ana_cfg_pll_pre_reset(ctx, (const U8 *)(uintptr_t)DV_p[2]);
    ana_cfg_init_and_shuf(ctx, (const U8 *)(uintptr_t)DV_p[1]);
    ana_cfg_post_init(ctx, (const U8 *)(uintptr_t)DV_p[2],
                      (const U8 *)(uintptr_t)DV_p[1]);
}

/* 0x0800f938 */
void MPLL_Config(void *ctx)
{
    const uintptr_t base = 0x1fcac000U;
    U32 dram_type = raw_u32(ctx, 0x18);
    U32 freq_sel = raw_u32(ctx, 0x10);

    *mmio32(base + 0x18U) = 1U;
    *mmio32(base + 0x18U) = 0U;

    if (raw_u8(ctx, 0xbc) == 1U) {
        printf("SSC Enable !!!\n");
        if (dram_type == 3U) {
            if (freq_sel == 11U) {
                *mmio32(base + 0x04U) = 0x001bb72dU;
                *mmio32(base + 0x08U) = 0x040fU;
                *mmio32(base + 0x0cU) = 0x11U;
            } else if (freq_sel == 10U) {
                *mmio32(base + 0x04U) = 0x00183f08U;
                *mmio32(base + 0x08U) = 0x04a4U;
                *mmio32(base + 0x0cU) = 0x0dU;
            }
        } else if (dram_type == 4U) {
            if (freq_sel == 4U) {
                *mmio32(base + 0x04U) = 0x00245e8cU;
                *mmio32(base + 0x08U) = 0x0318U;
                *mmio32(base + 0x0cU) = 0x1eU;
            } else if (freq_sel == 2U) {
                *mmio32(base + 0x04U) = 0x001d1923U;
                *mmio32(base + 0x08U) = 0x03deU;
                *mmio32(base + 0x0cU) = 0x13U;
            }
        }
        *mmio32(base + 0x14U) = 1U;
        *mmio32(base + 0x1cU) = 1U;
    } else {
        if (dram_type == 3U) {
            switch (freq_sel) {
            case 15U: *mmio32(base + 0x04U) = 0x00400000U; break;
            case 14U: *mmio32(base + 0x04U) = 0x003007afU; break;
            case 13U: *mmio32(base + 0x04U) = 0x002668dcU; break;
            case 12U: *mmio32(base + 0x04U) = 0x00200000U; break;
            case 11U: *mmio32(base + 0x04U) = 0x001b7039U; break;
            case 10U: *mmio32(base + 0x04U) = 0x001800f6U; break;
            default: break;
            }
        } else if (dram_type == 4U) {
            switch (freq_sel) {
            case 6U: *mmio32(base + 0x04U) = 0x00300000U; break;
            case 5U: *mmio32(base + 0x04U) = 0x00292856U; break;
            case 4U: *mmio32(base + 0x04U) = 0x00240170U; break;
            case 3U: *mmio32(base + 0x04U) = 0x00200000U; break;
            case 2U: *mmio32(base + 0x04U) = 0x001ccea4U; break;
            case 1U: *mmio32(base + 0x04U) = 0x001a2f4fU; break;
            case 0U: *mmio32(base + 0x04U) = 0x00180000U; break;
            default: break;
            }
        }
    }

    *mmio32(base + 0x00U) = 1U;
    udelay(2U);
    printf("MPLL setting done !!!\n");
}
