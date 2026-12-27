/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Airoha AN7552 DRAMC non-shuffle static digital configuration.
 *
 * Reconstructed directly from Xiaomi BE5000 AN7552 BL22 (AN7552DRAMC V0.5):
 *   - DIG_PHY_config               (0x08009b48)
 *   - DIG_GATING_config            (0x08009d60)
 *   - DIG_GATING_set               (0x08009da8)
 *   - DIG_NONSHUF_DCM_config       (0x0800a29c)
 *   - DIG_NONSHUF_DCM_misc         (0x0800a768)
 *   - DIG_NONSHUF_MISC_config      (0x0800a790)
 *   - DIG_NONSHUF_PIPE_config      (0x0800b0c0)
 *   - DIG_NONSHUF_DDRPHY_MISC_cfg  (0x0800b1b4)
 *   - DIG_NONSHUF_PCDDR_post       (0x0800b490)
 *   - DIG_STATIC_SETTING           (0x0800b4d8)
 */

#include "recovery_abi.h"

extern U32 MEM_TYPE;
extern U32 DV_p[];
extern U8 DUTTopSetGlobal[];
extern U8 DUTShufConfigGlobal[];

extern void udelay(U32 usec);
extern void DramcBroadcastOnOff(U32 enable);
extern void vSetPHY2ChannelMapping(void *ctx, U8 channel);
extern void vSetRank(void *ctx, U8 rank);
extern void vIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteWriteFldAlign(void *ctx, U32 reg, U32 value, U32 field,
                                  U32 all_channels);
extern void DIG_HW_NONSHUF_CFG(void *ctx);

U8 g_dig_shuf_flag_18ee;
static U8 Gat_p[6] __attribute__((aligned(4)));

static void DIG_PHY_config(void *ctx)
{
    U32 b93 = (U32)(DUTTopSetGlobal[0x93] & 1U);
    const U8 *ana_top;
    U8 top_b3;

    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 0x00600000U, 0x03e00000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 0x3eU, 0x3fU);
    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 0x3fU, 0x3fU);
    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 0x3eU, 0x3fU);
    vPhyByteIO32WriteMsk(ctx, 0x01000674U, 0x2fU, 0x3fU);
    vPhyByteIO32WriteMsk(ctx, 0x010007b8U, 0x38000000U, 0xf8000000U);
    vPhyByteIO32WriteMsk(ctx, 0x010007e0U, 0x100U, 0x100U);
    vPhyByteIO32WriteMsk(ctx, 0x010007acU, 0x01000000U, 0x01000000U);
    vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x80U, 0x80U);
    vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x80U, 0x80U);
    vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x80U, 0x80U);

    if (DUTTopSetGlobal[0x81] == DUTTopSetGlobal[0x80]) {
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, b93, 1U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, b93, 1U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, b93, 1U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    udelay(1U);
    ana_top = (const U8 *)(uintptr_t)DV_p[1];
    top_b3 = ana_top[3];

    if (top_b3 == 0U) {
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x0400U, 0xff40U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x0400U, 0xff40U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x0400U, 0xff40U);
        vPhyByteIO32WriteMsk(ctx, 0x1100051cU, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x1900059cU, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x2100061cU, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x89000498U, 0U, 0x40U);
    } else {
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x0040U, 0xff40U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x0040U, 0xff40U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x0040U, 0xff40U);
        vPhyByteIO32WriteMsk(ctx, 0x1100051cU, 1U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x1900059cU, 1U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x2100061cU, 1U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x89000498U, 0x40U, 0x40U);
    }

    if (ana_top[7] == 1U)
        vPhyByteIO32WriteMsk(ctx, 0x01000690U, 0x34000000U, 0xf4000000U);

    vPhyByteIO32WriteMsk(ctx, 0x010006acU, 0x00000b50U, 0x0001fff0U);
}

static U8 *DIG_GATING_config(U8 *gat)
{
    const U8 *ana = (const U8 *)(uintptr_t)DV_p[2];

    if (ana[4] == 1U)
        gat[0] = 0U;
    else
        gat[0] = (ana[3] != 1U) ? 1U : 0U;

    gat[1] = (MEM_TYPE == 2U) ? 0U : 2U;
    gat[2] = 2U;
    gat[3] = 1U;
    gat[4] = 1U;
    gat[5] = DUTTopSetGlobal[0xa1];
    g_dig_shuf_flag_18ee = gat[0];
    return gat;
}

static void DIG_GATING_set(void *ctx, const U8 *gat)
{
    const U8 *ana_top;
    U32 b3;

    vPhyByteIO32WriteMsk(ctx, 0x01000668U, ((U32)gat[3] << 20) & 0x00100000U,
                         0x00100000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000664U, 1U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000664U, 4U, 4U);

    if (gat[4] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0x80U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0x80U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0x80U, 0x80U);
        vPhyByteIO32WriteMsk(ctx, 0x01000668U, 0x10000U, 0x10000U);
    }

    switch (gat[1]) {
    case 0U:
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0x01201094U, 0U, 0x4000U);
        break;
    case 1U:
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0x4000U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0x4000U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0x4000U, 0xc000U);
        break;
    case 2U:
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0x8000U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0x8000U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0x8000U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0x01000664U, 0x20U, 0x20U);
        break;
    case 3U:
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0x20U, 0x20U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0U, 0xc000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0U, 0xc000U);
        break;
    default:
        break;
    }

    if (gat[2] == 0U) {
        vPhyByteIO32WriteMsk(ctx, 0x01000660U, 0x0c000001U, 0x0c219f11U);
        vPhyByteIO32WriteMsk(ctx, 0x01000664U, 0x00010150U, 0xffff0150U);
        vPhyByteIO32WriteMsk(ctx, 0x010007b8U, 0x0210U, 0x0735U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0x80000000U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0U, 0x00770000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0x80000000U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0U, 0x00770000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0x80000000U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0U, 0x00770000U);
    } else if (gat[2] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x01000660U, 0x00208000U, 0x0c219f11U);
        vPhyByteIO32WriteMsk(ctx, 0x01000664U, 0x00000110U, 0xffff0150U);
        vPhyByteIO32WriteMsk(ctx, 0x010007b8U, 0x0020U, 0x0735U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0x80000000U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, 0U, 0x00770000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0x80000000U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, 0U, 0x00770000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0x80000000U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, 0U, 0x00770000U);
    } else if (gat[2] == 2U) {
        U32 g5 = gat[5];
        U32 v518 = ((g5 << 16) & 0x00070000U) | (((g5 + 1U) << 20) & 0x00700000U);
        vPhyByteIO32WriteMsk(ctx, 0x01000660U, 0x0c000001U, 0x0c219f11U);
        vPhyByteIO32WriteMsk(ctx, 0x01000664U, 0x00010150U, 0xffff0150U);
        vPhyByteIO32WriteMsk(ctx, 0x010007b8U, 0x0021U, 0x0735U);
        vPhyByteIO32WriteMsk(ctx, 0x9100050cU, 0U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0x91000518U, v518, 0x00770000U);
        vPhyByteIO32WriteMsk(ctx, 0x9900058cU, 0U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0x99000598U, v518, 0x00770000U);
        vPhyByteIO32WriteMsk(ctx, 0xa100060cU, 0U, 0x80000000U);
        vPhyByteIO32WriteMsk(ctx, 0xa1000618U, v518, 0x00770000U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x51000524U, 0x10000010U, 0x100000f0U);
    vPhyByteIO32WriteMsk(ctx, 0x590005a4U, 0x10000010U, 0x100000f0U);
    vPhyByteIO32WriteMsk(ctx, 0x61000624U, 0x10000010U, 0x100000f0U);
    vPhyByteIO32WriteMsk(ctx, 0x490004a4U, 0x10U, 0xf0U);
    vPhyByteIO32WriteMsk(ctx, 0x01000660U, 0x90120000U, 0x909a0000U);

    if (DUTTopSetGlobal[0x81] == DUTTopSetGlobal[0x80]) {
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x01000000U, 0x01000000U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x01000000U, 0x01000000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x01000000U, 0x01000000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x01000668U, 0x40000000U, 0xf0000000U);
    vPhyByteIO32WriteMsk(ctx, 0x010007b0U, 1U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x010007b4U, 1U, 1U);

    if (DUTTopSetGlobal[0x76] != 0U &&
        (DUTTopSetGlobal[0x73] | DUTTopSetGlobal[0x74]) == 0U) {
        DramcBroadcastOnOff(0U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007b0U, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007b4U, 0U, 1U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    ana_top = (const U8 *)(uintptr_t)DV_p[1];
    b3 = ana_top[3];
    vPhyByteIO32WriteMsk(ctx, 0x01000668U,
                         ((b3 << 18) & 0x00040000U) |
                             ((b3 << 19) & 0x00080000U) |
                             ((b3 << 20) & 0x00100000U),
                         0x001c0000U);
}

static void DIG_NONSHUF_DCM_config(void *ctx, U32 dcm_en)
{
    U32 inv = (dcm_en == 0U) ? 1U : 0U;
    U32 val;

    val = (dcm_en == 0U) ? 0x060ffe00U : 0x02000000U;
    val |= 0x100U;
    vPhyByteIO32WriteMsk(ctx, 0x0100066cU, val, 0x065fff00U);

    vPhyByteWriteFldAlign(ctx, 0x01000674U,
                          0x00600b2fU | ((dcm_en == 0U) ? 0x40U : 0U) |
                              (((dcm_en << 7) & 0xffU)),
                          0U, 0U);
    vPhyByteWriteFldAlign(ctx, 0x0100067cU, 0x7fffffffU, 0U, 0U);

    val = (dcm_en != 0U) ? 0x70770000U : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x01000680U, val, 0x70770000U);
    vPhyByteIO32WriteMsk(ctx, 0x010007a4U, (dcm_en << 3) & 8U, 8U);

    val = (dcm_en == 0U) ? 0x0c800000U : 0x04800000U;
    if (DUTTopSetGlobal[0x77] != 0U && MEM_TYPE == 6U)
        val |= (dcm_en << 10) & 0x400U;
    vPhyByteIO32WriteMsk(ctx, 0x010007c4U, val, 0x0cff047fU);

    val = (dcm_en != 0U) ? 0x1ffU : 0x100U;
    vPhyByteIO32WriteMsk(ctx, 0x010007c8U, val, 0x1ffU);
    vPhyByteIO32WriteMsk(ctx, 0x010007e8U, (dcm_en << 3) & 8U, 8U);
    vPhyByteIO32WriteMsk(ctx, 0x01000840U, (dcm_en << 9) & 0x200U, 0x200U);
    vPhyByteIO32WriteMsk(ctx, 0x01000854U, (dcm_en == 0U) ? 0x40U : 0U, 0x40U);

    vPhyByteIO32WriteMsk(ctx, 0x01000858U, (dcm_en == 0U) ? 0x000fffffU : 0U,
                         0x000fffffU);
    vPhyByteIO32WriteMsk(ctx, 0x0100085cU, 0U, 0x000fffffU);
    vPhyByteIO32WriteMsk(ctx, 0x00000000U, inv, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x00000110U, 0x01000000U, 0x01000000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000168U, (dcm_en == 0U) ? 0x04001000U : 0U,
                         0x04001000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000190U,
                         1U | ((dcm_en << 2) & 4U) | ((dcm_en << 3) & 8U),
                         0x0dU);

    val = (dcm_en == 0U) ? 0x001f0068U : 0xc0000007U;
    vPhyByteIO32WriteMsk(ctx, 0x000001fcU, val, 0xc01f006fU);
    vPhyByteIO32WriteMsk(ctx, 0x00000200U, (dcm_en == 0U) ? 4U : 0U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x00000208U, (dcm_en == 0U) ? 0x00080000U : 0U,
                         0x00080000U);
    vPhyByteIO32WriteMsk(ctx, 0x0000021cU, (dcm_en == 0U) ? 0x10U : 0U, 0x10U);
    vPhyByteIO32WriteMsk(ctx, 0x0000023cU, (dcm_en == 0U) ? 0x3eU : 0U, 0x3eU);
    vPhyByteIO32WriteMsk(ctx, 0x00000244U, (dcm_en == 0U) ? 0xc0000000U : 0U,
                         0xc0000000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000250U, (dcm_en == 0U) ? 2U : 0U, 2U);

    if (dcm_en == 0U)
        val = 0x08007fffU;
    else if (dcm_en == 1U)
        val = 0U;
    else
        val = 0x00007fffU;
    vPhyByteIO32WriteMsk(ctx, 0x00000260U, val, 0x08007fffU);
    vPhyByteIO32WriteMsk(ctx, 0x00000288U, (dcm_en == 0U) ? 0xc0000000U : 0U,
                         0xc0000000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000340U, (dcm_en == 1U) ? 0U : 0x000fffffU,
                         0x800fffffU);
    vPhyByteIO32WriteMsk(ctx, 0x00000240U, (dcm_en << 5) & 0x20U, 0x20U);
    vPhyByteIO32WriteMsk(ctx, 0x00000310U,
                         (DUTTopSetGlobal[9] == 0U) ? 0x2000U : 0U, 0x2000U);
    vPhyByteWriteFldAlign(ctx, 0x000000fcU, (dcm_en == 1U) ? 3U : 0U, 0U, 0U);
}

static void DIG_NONSHUF_DCM_misc(void *ctx, U32 unused)
{
    (void)unused;
    vPhyByteIO32WriteMsk(ctx, 0x010007c8U, 0x3fU, 0x3fU);
    vPhyByteIO32WriteMsk(ctx, 0x010007c4U, 0U, 0x003f0000U);
}

static void DIG_NONSHUF_MISC_config(void *ctx)
{
    U32 ac = DUTTopSetGlobal[0xac];
    U32 val, tmp;
    U32 top_af;
    const U8 *dv = (const U8 *)(uintptr_t)DV_p;
    const U8 *ana_top = (const U8 *)(uintptr_t)DV_p[1];

    vPhyByteIO32WriteMsk(ctx, 0x0000021cU,
                         ((ac << 25) & 0x02000000U) | ((ac << 27) & 0x08000000U),
                         0x0a000000U);

    val = (((U32)DUTTopSetGlobal[0x9f] << 6) & 0x40U) | 0x100U;
    if (MEM_TYPE == 2U)
        val |= 0x00800000U;
    else if (MEM_TYPE == 6U)
        val |= 0x01000000U;
    vPhyByteIO32WriteMsk(ctx, 0x00000000U, val, 0x01980148U);

    if (DUTTopSetGlobal[0x81] == DUTTopSetGlobal[0x80]) {
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU,
                             ((U32)DUTTopSetGlobal[0x80] << 8) & 0xf00U, 0xf00U);
        vPhyByteIO32WriteMsk(ctx, 0x010007c0U,
                             ((U32)DUTTopSetGlobal[0x81] << 8) & 0xf00U, 0xf00U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU,
                             ((U32)DUTTopSetGlobal[0x81] << 8) & 0xf00U, 0xf00U);
        vPhyByteIO32WriteMsk(ctx, 0x010007c0U,
                             ((U32)DUTTopSetGlobal[0x81] << 8) & 0xf00U, 0xf00U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU,
                             ((U32)DUTTopSetGlobal[0x80] << 8) & 0xf00U, 0xf00U);
        vPhyByteIO32WriteMsk(ctx, 0x010007c0U,
                             ((U32)DUTTopSetGlobal[0x80] << 8) & 0xf00U, 0xf00U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    if ((MEM_TYPE & ~4U) == 2U) {
        U32 b1 = (DUTTopSetGlobal[0x77] == 1U || DUTTopSetGlobal[0x76] == 1U) ? 0x10U : 0U;
        U32 b2 = (DUTTopSetGlobal[0x77] == 1U || DUTTopSetGlobal[0x76] == 1U) ? 0x20U : 0U;
        U32 b3 = (DUTTopSetGlobal[0x77] == 1U || DUTTopSetGlobal[0x76] == 1U) ? 2U : 3U;

        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, b1, 0x30U);
        DramcBroadcastOnOff(0U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007b8U,
                             (DUTTopSetGlobal[0x77] == 1U) ? 0x01000000U : 0U,
                             0x01000000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
        vPhyByteIO32WriteMsk(ctx, 0x190005b8U, b2, 0x30U);
        vPhyByteIO32WriteMsk(ctx, 0x190005b8U, b3, 3U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x00000264U, 0x05013009U, 0x0f03710fU);
    vPhyByteIO32WriteMsk(ctx, 0x00000268U, 0x02000021U, 0x0f00c021U);
    vPhyByteIO32WriteMsk(ctx, 0x0000028cU, 0U, 0xffff0000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000170U, 0U, 0x180U);

    tmp = (DUTTopSetGlobal[0x77] == 1U || DUTTopSetGlobal[0x76] == 1U) ? 0U : 1U;
    vPhyByteIO32WriteMsk(ctx, 0x0000024cU, 0x04082610U | (tmp << 11), 0x04083e1dU);
    vPhyByteIO32WriteMsk(ctx, 0x00000190U, 0x00200041U, 0x01600341U);

    if (DUTTopSetGlobal[0x76] == 0U) {
        val = 0x80U;
    } else if (DUTTopSetGlobal[0x73] != 0U) {
        val = 0x300U;
    } else {
        val = 0x80U;
    }
    vPhyByteIO32WriteMsk(ctx, 0x00000258U, val, 0x3ffU);

    vPhyByteIO32WriteMsk(ctx, 0x00000330U, 1U, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x00000260U, 0x01000000U, 0x01000000U);
    vPhyByteIO32WriteMsk(ctx, 0x000001fcU, 0xc0000003U, 0xc0000243U);
    vPhyByteIO32WriteMsk(ctx, 0x00000228U, 0U, 0x1400U);
    vPhyByteIO32WriteMsk(ctx, 0x00000204U, 0x81504000U, 0x99d06800U);
    vPhyByteIO32WriteMsk(ctx, 0x00000168U, 0x00480680U, 0xe05f2e80U);

    val = (((U32)DUTTopSetGlobal[0xa5] << 1) & 2U) | 0x161U;
    vPhyByteIO32WriteMsk(ctx, 0x0000017cU, val, 0x163U);
    vPhyByteIO32WriteMsk(ctx, 0x00000254U, 0x4f00U, 0x000c4f02U);
    vPhyByteIO32WriteMsk(ctx, 0x00000178U, 0x800U, 0x800U);
    vPhyByteIO32WriteMsk(ctx, 0x000001a0U, 0x0a56U, 0xffffU);
    vPhyByteIO32WriteMsk(ctx, 0x000001c8U, 0x20000U, 0x20000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000174U, 0x0fU, 0x2fU);
    vPhyByteIO32WriteMsk(ctx, 0x00000220U, 4U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x00400500U, 0x00080000U, ~7U);
    vPhyByteIO32WriteMsk(ctx, 0x00000104U, 0x200U, ~0xfU);
    vPhyByteIO32WriteMsk(ctx, 0x00000108U, 0x10010000U, 0x10010080U);
    vPhyByteIO32WriteMsk(ctx, 0x0000010cU, 0x4001110dU, 0x70011f1fU);
    vPhyByteIO32WriteMsk(ctx, 0x0000021cU, 0x100U, 0x700U);
    vPhyByteIO32WriteMsk(ctx, 0x00000250U, 0x81084100U, 0x898acf00U);
    vPhyByteIO32WriteMsk(ctx, 0x00000284U, 3U, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x0000020cU, 0x1aU, 0xffU);
    vPhyByteIO32WriteMsk(ctx, 0x00000210U, 0x10000U, 0x003f0000U);

    if ((MEM_TYPE & ~4U) == 2U) {
        vPhyByteWriteFldAlign(ctx, 0x00000278U, 0x33333333U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x0000027cU, 0x33333333U, 0U, 0U);
    } else {
        vPhyByteWriteFldAlign(ctx, 0x00000278U, 0x22255422U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x0000027cU, 0x22335555U, 0U, 0U);
    }

    val = ((DUTTopSetGlobal[0x75] | DUTTopSetGlobal[0x76]) == 0U) ? 0x1800U : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x00000150U, val | 0x00080000U, 0x007ff800U);

    tmp = ((MEM_TYPE & ~4U) != 2U) ? 1U : 0U;
    vPhyByteIO32WriteMsk(ctx, 0x00000238U, 0x01000000U | (tmp << 22), 0x41400000U);
    if (ana_top[5] == 1U)
        vPhyByteIO32WriteMsk(ctx, 0x00000238U, 0x40U, 0x40U);

    vPhyByteIO32WriteMsk(ctx, 0x00000248U, 0x08001400U, 0x08801f00U);
    vPhyByteIO32WriteMsk(ctx, 0x00000110U, 0x08000000U, 0x08000000U);

    top_af = raw_u32(DUTTopSetGlobal, 0xaf);
    if (DUTTopSetGlobal[0x7e] == DUTTopSetGlobal[0x7f]) {
        U32 r0 = (top_af != 0U) ? (0x20000000U | (((U32)DUTTopSetGlobal[0x7e] << 28) & 0x10000000U)) : 0U;
        U32 r1 = (top_af == 0U) ? 0U :
                 ((top_af == 1U ? 0x20000000U : 0U) | (((U32)DUTTopSetGlobal[0x7f] << 28) & 0x10000000U));
        vPhyByteIO32WriteMsk(ctx, 0x00400590U, r0, 0x30000000U);
        vSetRank(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00400590U, r1, 0x30000000U);
        vSetRank(ctx, 0U);
    } else {
        U32 r0_c0 = (top_af != 0U) ? (0x20000000U | (((U32)DUTTopSetGlobal[0x7f] << 28) & 0x10000000U)) : 0U;
        U32 r1_c0 = (top_af == 0U) ? 0U :
                    ((top_af == 1U ? 0x20000000U : 0U) | (((U32)DUTTopSetGlobal[0x7f] << 28) & 0x10000000U));
        U32 r0_c1 = (top_af != 0U) ? (0x20000000U | (((U32)DUTTopSetGlobal[0x7e] << 28) & 0x10000000U)) : 0U;
        U32 r1_c1 = (top_af == 0U) ? 0U :
                    ((top_af == 1U ? 0x20000000U : 0U) | (((U32)DUTTopSetGlobal[0x7e] << 28) & 0x10000000U));
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x00400590U, r0_c0, 0x30000000U);
        vSetRank(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00400590U, r1_c0, 0x30000000U);
        vSetRank(ctx, 0U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00400590U, r0_c1, 0x30000000U);
        vSetRank(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00400590U, r1_c1, 0x30000000U);
        vSetRank(ctx, 0U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x000001b0U, 0U, 0x8000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000290U, (U32)dv[1] << 31, 0x80000000U);
    vPhyByteIO32WriteMsk(ctx, 0x0000012cU, 0x80000000U, 0x80000000U);

    if (MEM_TYPE == 2U)
        val = 0x5554U;
    else if (MEM_TYPE == 6U)
        val = 0x4444U;
    else
        val = 0x5580U;
    vPhyByteIO32WriteMsk(ctx, 0x000002c0U, val, 0xfff7U);

    vPhyByteIO32WriteMsk(ctx, 0x00000234U, 1U, 3U);
    vPhyByteIO32WriteMsk(ctx, 0x00000240U, 0x1eU, 0x1eU);
    vPhyByteIO32WriteMsk(ctx, 0x00000174U, 0x40U, 0x40U);
    vPhyByteIO32WriteMsk(ctx, 0x01000898U, 0x4000U, 0x0003c000U);
    vPhyByteIO32WriteMsk(ctx, 0x010008e4U, 0x0240U, 0xffffU);
    vIO32WriteMsk(ctx, 0x010007fcU, 0xffffffffU, 0xffffffffU);
    vIO32WriteMsk(ctx, 0x01000808U, 0xffffffffU, 0xffffffffU);
    vIO32WriteMsk(ctx, 0x01000814U, 0xffffffffU, 0xffffffffU);

    if ((DUTTopSetGlobal[0x73] | DUTTopSetGlobal[0x74]) != 0U) {
        vIO32WriteMsk(ctx, 0x00000108U, 0x01000000U, 0x01000000U);
        if (DUTTopSetGlobal[0x74] != 0U && DUTTopSetGlobal[0x73] != 0U)
            return;
    }

    DramcBroadcastOnOff(0U);
    vSetPHY2ChannelMapping(ctx, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x0100083cU, 0U, 1U);
    DramcBroadcastOnOff(1U);
    vSetPHY2ChannelMapping(ctx, 0U);
}

static void DIG_NONSHUF_PIPE_config(void *ctx)
{
    if (DUTTopSetGlobal[0x81] == DUTTopSetGlobal[0x80]) {
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x0cU, 0x0cU);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x0cU, 0x0cU);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x0cU, 0x0cU);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    vPhyByteIO32WriteMsk(ctx, 0x89000490U, 0U, 0xffU);
    vPhyByteIO32WriteMsk(ctx, 0x51000510U, 0U, 0xffU);
    vPhyByteIO32WriteMsk(ctx, 0x99000590U, 0U, 0xffU);
    vPhyByteIO32WriteMsk(ctx, 0x61000610U, 0U, 0xffU);

    if (DUTTopSetGlobal[0x81] == DUTTopSetGlobal[0x80]) {
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x4000U, 0x4000U);
    } else {
        DramcBroadcastOnOff(0U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x4000U, 0x4000U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x010007bcU, 0x4000U, 0x4000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }
}

static void DIG_NONSHUF_DDRPHY_MISC_cfg(void *ctx)
{
    U32 is_pcddr = ((MEM_TYPE & ~4U) == 2U) ? 1U : 0U;
    U32 non_pcddr = is_pcddr ^ 1U;
    U8 shuf_b19 = DUTShufConfigGlobal[19];
    const U8 *ana_top = (const U8 *)(uintptr_t)DV_p[1];
    U32 val;

    vPhyByteIO32WriteMsk(ctx, 0x00000208U, 0x700U, 0x00400700U);
    vPhyByteIO32WriteMsk(ctx, 0x010006b8U, 0U, 0x00100001U);
    vPhyByteIO32WriteMsk(ctx, 0x01000898U, 0U, 0x00040000U);
    vPhyByteIO32WriteMsk(ctx, 0x0100089cU, is_pcddr ? 0x0008ffffU : 0x0001ffffU,
                         0x000fffffU);
    vPhyByteIO32WriteMsk(ctx, 0x01000684U, 0x10000U, 0x10000U);
    vPhyByteIO32WriteMsk(ctx, 0x01000690U, 0x08000000U, 0x08000000U);
    vPhyByteIO32WriteMsk(ctx, 0x00000208U, 0x00100000U, 0x00140000U);

    val = (shuf_b19 != 0U ? 0x200U : 0x700U) | (non_pcddr << 5) |
          (non_pcddr << 7) | (non_pcddr << 12) | 0x10U;
    if (!is_pcddr)
        val |= 0x74000000U;
    vPhyByteIO32WriteMsk(ctx, 0x01000698U, val, 0xffc3fff0U);

    vPhyByteIO32WriteMsk(ctx, 0x010006a0U, 7U, 0x000f0007U);
    vPhyByteIO32WriteMsk(ctx, 0x00000210U, 0x0001000fU, 0x003f00ffU);

    val = (((U32)DUTTopSetGlobal[0xad] << 2) & 4U) | (shuf_b19 & 1U) |
          0x02000670U;
    vPhyByteIO32WriteMsk(ctx, 0x01000694U, val, 0x0f001e75U);
    vPhyByteIO32WriteMsk(ctx, 0x010007d8U, 0x05090909U, 0x0d0d0d0dU);
    vPhyByteIO32WriteMsk(ctx, 0x01000690U, 0x333U, 0xfffU);

    if (ana_top[1] == 0U) {
        DramcBroadcastOnOff(0U);
        vSetPHY2ChannelMapping(ctx, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x01000694U, 0U, 0x1000U);
        vPhyByteIO32WriteMsk(ctx, 0x010007d8U, 0x08000000U, 0x0c000000U);
        vSetPHY2ChannelMapping(ctx, 0U);
        DramcBroadcastOnOff(1U);
    }

    DramcBroadcastOnOff(0U);
    vSetPHY2ChannelMapping(ctx, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000694U,
                         (DUTTopSetGlobal[0xad] == 0U) ? 0x20000000U : 0U,
                         0x20000000U);
    vSetPHY2ChannelMapping(ctx, 0U);
    DramcBroadcastOnOff(1U);

    DramcBroadcastOnOff(0U);
    vSetPHY2ChannelMapping(ctx, 1U);
    vPhyByteIO32WriteMsk(ctx, 0x01000690U, 6U, 0xfU);
    vPhyByteIO32WriteMsk(ctx, 0x01000698U, is_pcddr ? 0U : 0x90000000U,
                         0xf0000000U);
    vSetPHY2ChannelMapping(ctx, 0U);
    DramcBroadcastOnOff(1U);

    vPhyByteIO32WriteMsk(ctx, 0x0100068cU, 2U, 2U);
    vPhyByteIO32WriteMsk(ctx, 0x0100068cU, 0U, 4U);
    vPhyByteIO32WriteMsk(ctx, 0x0100068cU, is_pcddr ? 0x80000000U : 0xa0000000U,
                         0xff000000U);

    if (DUTTopSetGlobal[18] == 1U) {
        vPhyByteIO32WriteMsk(ctx, 0x0100068cU, 8U, 8U);
        vPhyByteIO32WriteMsk(ctx, 0x0100068cU, 0U, 0x00f00000U);
    }

    if (DUTTopSetGlobal[17] != 0U && DUTTopSetGlobal[0x94] == 0U)
        val = (DUTTopSetGlobal[11] == 1U) ? 0x10000U : 0U;
    else
        val = 0U;
    vPhyByteIO32WriteMsk(ctx, 0x00000208U, val, 0x10000U);
}

static void DIG_NONSHUF_PCDDR_post(void *ctx)
{
    if ((MEM_TYPE & ~4U) != 2U)
        return;

    vPhyByteIO32WriteMsk(ctx, 0x010007ccU, 0x01402000U, 0x05603000U);
    vPhyByteIO32WriteMsk(ctx, 0x010007d0U, 0x00000200U, 0x0fffff00U);
}

void DIG_STATIC_SETTING(void *ctx)
{
    U8 *gat;

    DIG_NONSHUF_DCM_config(ctx, 0U);
    DIG_PHY_config(ctx);
    gat = DIG_GATING_config(Gat_p);
    DIG_GATING_set(ctx, gat);
    DIG_NONSHUF_MISC_config(ctx);
    DIG_HW_NONSHUF_CFG(ctx);
    DIG_NONSHUF_DDRPHY_MISC_cfg(ctx);
    DIG_NONSHUF_DCM_misc(ctx, 0U);
    DIG_NONSHUF_PIPE_config(ctx);
    DIG_NONSHUF_PCDDR_post(ctx);
}
