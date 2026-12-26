/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Airoha AN7552 DRAMC AC timing updater.
 *
 * Reconstructed directly from Xiaomi BE5000 AN7552 BL22 (0x08007804..0x08008848).
 */

#include "recovery_abi.h"

extern const U8 ACTimingTbl_DDR3[2680];
extern const U8 ACTimingTbl_DDR4[8280];
extern U8 DUTTopSetGlobal[];

extern int printf(const char *fmt, ...);
extern U32 is_ddr3_family(void *ctx);
extern U32 is_ddr4_family(void *ctx);
extern U32 vGet_Div_Mode(void *ctx);
extern void vPhyByteIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteWriteFldAlign(void *ctx, U32 reg, U32 value, U32 field,
                                  U32 all_channels);

static inline U32 f16(const U8 *t, U32 off)
{
    return (U32)raw_u16(t, off);
}

static inline U16 sub_if_nz(U16 v, U8 d)
{
    return (v != 0U) ? (U16)(v - d) : 0U;
}

void DdrUpdateACTiming(void *ctx)
{
    U8 idx = 1U;
    U16 freq_grp = raw_u16(ctx, 0x56);
    U32 div_mode;
    U32 i;
    U32 found = 0U;

    printf("[Dramc] PCDDR AC Timing update \r\n");

    if (is_ddr3_family(ctx)) {
        for (i = 0U; i < 10U; i++) {
            const U8 *e = ACTimingTbl_DDR3 + i * 268U;
            if (e[0] == 3U && raw_u16(e, 8) == freq_grp &&
                (U32)e[7] == vGet_Div_Mode(ctx) && e[1] == 0U) {
                idx = (U8)i;
                found = 1U;
                break;
            }
        }
    } else if (is_ddr4_family(ctx)) {
        for (i = 0U; i < 30U; i++) {
            const U8 *e = ACTimingTbl_DDR4 + i * 276U;
            if (e[0] == 4U && raw_u16(e, 8) == freq_grp &&
                (U32)e[7] == vGet_Div_Mode(ctx) && e[1] == 0U) {
                idx = (U8)i;
                found = 1U;
                break;
            }
        }
    }

    if (!found) {
        idx = 1U;
        printf("AC_Timing mismatch. timing_idx = %0d, frequency = %0d\n",
               (int)idx, (int)freq_grp);
    }

    if (is_ddr3_family(ctx)) {
        const U8 *t = ACTimingTbl_DDR3 + (U32)idx * 268U;
        U32 shu_bak = raw_u32(ctx, 0x98);
        U32 val;

        div_mode = (vGet_Div_Mode(ctx) == 2U) ? 4U : 8U;
        raw_set_u32(ctx, 0x98, 0U);

        val = ((f16(t, 0xdc) << 1) & 2U) | (f16(t, 0xde) & 1U) |
              ((f16(t, 0x80) << 12) & 0xf000U) |
              ((f16(t, 0x7e) << 16) & 0x000f0000U) |
              ((f16(t, 0xfc) << 20) & 0x00f00000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201678U, val, 0x03fff003U);

        val = (f16(t, 0x14) & 0x3fU) | ((f16(t, 0x12) << 8) & 0xff00U) |
              ((f16(t, 0x10) << 16) & 0x00070000U) |
              ((f16(t, 0x0e) << 23) & 0x0f800000U) | (f16(t, 0xfe) << 28);
        vPhyByteIO32WriteMsk(ctx, 0x00201644U, val, 0xff87ff3fU);

        val = (f16(t, 0x20) & 0x1fU) | ((f16(t, 0x1e) << 5) & 0x3e0U) |
              ((f16(t, 0x1c) << 10) & 0x7c00U) |
              ((f16(t, 0x1a) << 16) & 0x003f0000U) |
              ((f16(t, 0x18) << 24) & 0x3f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201648U, val, 0x3f3f7fffU);

        val = (f16(t, 0x2c) & 0x0fU) | ((f16(t, 0x2a) << 4) & 0x1f0U) |
              ((f16(t, 0x28) << 12) & 0x7000U) |
              ((f16(t, 0x26) << 16) & 0x003f0000U) |
              ((f16(t, 0x22) << 24) & 0x1f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x0020164cU, val, 0x1f3f71ffU);

        val = (f16(t, 0x30) & 0x1ffU) | (div_mode << 9) |
              ((f16(t, 0x42) << 13) & 0x0001e000U) |
              ((f16(t, 0x2e) << 17) & 0x03fe0000U) | (f16(t, 0x16) << 26);
        vPhyByteWriteFldAlign(ctx, 0x00201650U, val, 0U, 0U);

        val = (f16(t, 0x36) & 0x3ffU) | ((f16(t, 0x46) << 10) & 0xfc00U) |
              ((f16(t, 0x48) << 16) & 0x003f0000U) | (f16(t, 0x32) << 24);
        vPhyByteIO32WriteMsk(ctx, 0x00201654U, val, ~0x00c00000U);

        val = (f16(t, 0x3e) & 0x7fU) | ((f16(t, 0x3c) << 8) & 0x7f00U) |
              ((f16(t, 0x3a) << 16) & 0x00ff0000U) | (f16(t, 0x38) << 28);
        vPhyByteIO32WriteMsk(ctx, 0x00201658U, val, 0xf0ff7f7fU);

        val = (f16(t, 0x4e) & 0x1fU) | ((f16(t, 0x4c) << 8) & 0xf00U) |
              ((f16(t, 0x4a) << 12) & 0xf000U) |
              ((f16(t, 0x44) << 20) & 0x03f00000U) | (f16(t, 0x40) << 26);
        vPhyByteIO32WriteMsk(ctx, 0x0020165cU, val, 0xfff0ff1fU);

        val = (f16(t, 0xa6) & 0x0fU) | ((f16(t, 0xa8) << 4) & 0xf0U);
        vPhyByteIO32WriteMsk(ctx, 0x002016e8U, val, 0xffU);

        val = ((f16(t, 0x92) << 27) & 0x08000000U) |
              ((f16(t, 0x96) << 28) & 0x10000000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016e8U, val, 0x18000000U);

        val = ((f16(t, 0x90) << 10) & 0x0003fc00U) |
              ((f16(t, 0x94) << 18) & 0x00fc0000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016ecU, val, 0x00fffc00U);

        vPhyByteIO32WriteMsk(ctx, 0x002016e0U, (f16(t, 0xaa) << 4) & 0xf0U, 0xf0U);

        val = (f16(t, 0x7c) & 0x3fU) | ((f16(t, 0x5e) << 8) & 0x3f00U) |
              ((f16(t, 0x76) << 16) & 0x001f0000U) |
              ((f16(t, 0x74) << 24) & 0x1f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201660U, val, 0x1f1f3f3fU);

        val = (f16(t, 0x98) & 0x3fU) | ((f16(t, 0xf2) << 7) & 0x80U) |
              ((f16(t, 0x9a) << 8) & 0x3f00U) | ((f16(t, 0xf4) << 15) & 0x8000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016c0U, val, 0xbfbfU);

        val = ((f16(t, 0xb6) << 16) & 0x00070000U) |
              ((f16(t, 0xac) << 24) & 0x1f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201668U, val, 0x1f070000U);

        val = (f16(t, 0xb2) & 0x1fU) | ((f16(t, 0xb0) << 8) & 0x1f00U) |
              ((f16(t, 0xae) << 16) & 0x003f0000U) |
              ((f16(t, 0xb4) << 24) & 0x3f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x0020166cU, val, 0x3f3f1f1fU);

        val = (f16(t, 0x108) & 1U) | ((f16(t, 0x100) << 6) & 0x40U) |
              ((f16(t, 0x104) << 7) & 0x80U) | ((f16(t, 0x106) << 8) & 0x100U) |
              ((f16(t, 0x102) << 9) & 0x200U) | ((f16(t, 0x10a) << 12) & 0x1000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201670U, val, 0x13c1U);

        val = (f16(t, 0xda) & 1U) |
              ((f16(t, 0xd8) << 1) & 2U) |
              ((f16(t, 0xd6) << 2) & 4U) |
              ((f16(t, 0xe6) << 3) & 8U) |
              ((f16(t, 0xd4) << 4) & 0x10U) |
              ((f16(t, 0xd2) << 5) & 0x20U) |
              ((f16(t, 0xd0) << 6) & 0x40U) |
              ((f16(t, 0xce) << 7) & 0x80U) |
              ((f16(t, 0xcc) << 8) & 0x100U) |
              ((f16(t, 0xca) << 9) & 0x200U) |
              ((f16(t, 0xc8) << 10) & 0x400U) |
              ((f16(t, 0xc6) << 12) & 0x1000U) |
              ((f16(t, 0xc4) << 13) & 0x2000U) |
              ((f16(t, 0xc2) << 15) & 0x8000U) |
              ((f16(t, 0xc0) << 16) & 0x00010000U) |
              ((f16(t, 0xe2) << 17) & 0x00020000U) |
              ((f16(t, 0xe0) << 18) & 0x00040000U) |
              ((f16(t, 0xba) << 21) & 0x00200000U) |
              ((f16(t, 0xbe) << 22) & 0x00400000U) |
              ((f16(t, 0xb8) << 23) & 0x00800000U) |
              ((f16(t, 0xf0) << 25) & 0x02000000U) |
              ((f16(t, 0xee) << 26) & 0x04000000U) |
              ((f16(t, 0xec) << 27) & 0x08000000U) |
              ((f16(t, 0xea) << 28) & 0x10000000U) |
              ((f16(t, 0xe8) << 29) & 0x20000000U) |
              ((f16(t, 0xe4) << 30) & 0x40000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201664U, val, 0x7ee7b7ffU);

        vPhyByteIO32WriteMsk(ctx, 0x002016ecU, f16(t, 0x82) & 0x1ffU, 0x1ffU);

        val = ((f16(t, 0x86) << 8) & 0x3f00U) |
              ((f16(t, 0x8a) << 14) & 0x4000U) |
              ((f16(t, 0x8c) << 15) & 0x8000U) |
              ((f16(t, 0x88) << 16) & 0x003f0000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016e8U, val, 0x003fff00U);

        vPhyByteIO32WriteMsk(ctx, 0x00201614U, 0x6400U, 0xff00U);
        vPhyByteIO32WriteMsk(ctx, 0x00201608U, 0x30000000U, 0x30000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201608U, 0x30U, 0x30U);
        vPhyByteIO32WriteMsk(ctx, 0x00201678U, 0x03000000U, 0x03000000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016a4U, 0x00070000U, 0x00070000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201668U, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00201640U, f16(t, 0xa2) << 24, 0xff000000U);

        raw_set_u32(ctx, 0x98, (U8)shu_bak);
    } else if (is_ddr4_family(ctx)) {
        const U8 *t = ACTimingTbl_DDR4 + (U32)idx * 276U;
        U32 shu_bak = raw_u32(ctx, 0x98);
        U8 top_a5 = DUTTopSetGlobal[0xa5];
        U16 f_16 = sub_if_nz((U16)f16(t, 0x16), top_a5);
        U16 f_1c = sub_if_nz((U16)f16(t, 0x1c), top_a5);
        U16 f_1e = sub_if_nz((U16)f16(t, 0x1e), top_a5);
        U16 f_26 = sub_if_nz((U16)f16(t, 0x26), top_a5);
        U16 f_2c = sub_if_nz((U16)f16(t, 0x2c), top_a5);
        U16 f_30 = sub_if_nz((U16)f16(t, 0x30), top_a5);
        U16 f_3c = sub_if_nz((U16)f16(t, 0x3c), top_a5);
        U16 f_3e = sub_if_nz((U16)f16(t, 0x3e), top_a5);
        U16 f_b8 = sub_if_nz((U16)f16(t, 0xb8), top_a5);
        U32 f_2a_or_28 = (raw_u8(ctx, 0x20) == 0U) ? f16(t, 0x28) : f16(t, 0x2a);
        U32 f_c2_or_c0 = (raw_u8(ctx, 0x20) == 0U) ? f16(t, 0xc0) : f16(t, 0xc2);
        U32 val;

        div_mode = (vGet_Div_Mode(ctx) == 2U) ? 4U : 8U;
        raw_set_u32(ctx, 0x98, 0U);

        val = ((f16(t, 0xe4) << 1) & 2U) | (f16(t, 0xe6) & 1U) |
              ((f16(t, 0x84) << 12) & 0xf000U) |
              ((f16(t, 0x82) << 16) & 0x000f0000U) |
              ((f16(t, 0x104) << 20) & 0x00f00000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201678U, val, 0x03fff003U);

        val = (f16(t, 0x18) & 0x3fU) | (((U32)f_16 << 8) & 0xff00U) |
              ((f16(t, 0x10) << 16) & 0x00070000U) |
              ((f16(t, 0x0e) << 23) & 0x0f800000U) | (f16(t, 0x106) << 28);
        vPhyByteIO32WriteMsk(ctx, 0x00201644U, val, 0xff87ff3fU);

        val = (f16(t, 0x24) & 0x1fU) | ((f16(t, 0x22) << 5) & 0x3e0U) |
              ((f16(t, 0x20) << 10) & 0x7c00U) |
              (((U32)f_1e << 16) & 0x003f0000U) |
              (((U32)f_1c << 24) & 0x3f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201648U, val, 0x3f3f7fffU);

        val = ((U32)f_30 & 0x0fU) | ((f16(t, 0x2e) << 4) & 0x1f0U) |
              (((U32)f_2c << 12) & 0x7000U) |
              ((f_2a_or_28 << 16) & 0x003f0000U) |
              (((U32)f_26 << 24) & 0x1f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x0020164cU, val, 0x1f3f71ffU);

        val = (f16(t, 0x34) & 0x1ffU) | (div_mode << 9) |
              ((f16(t, 0x46) << 13) & 0x0001e000U) |
              ((f16(t, 0x32) << 17) & 0x03fe0000U) | (f16(t, 0x1a) << 26);
        vPhyByteWriteFldAlign(ctx, 0x00201650U, val, 0U, 0U);

        val = (f16(t, 0x3a) & 0x3ffU) | ((f16(t, 0x4a) << 10) & 0xfc00U) |
              ((f16(t, 0x4c) << 16) & 0x003f0000U) | (f16(t, 0x36) << 24);
        vPhyByteIO32WriteMsk(ctx, 0x00201654U, val, ~0x00c00000U);

        val = (f16(t, 0x42) & 0x7fU) | ((f16(t, 0x40) << 8) & 0x7f00U) |
              (((U32)f_3e << 16) & 0x00ff0000U) | ((U32)f_3c << 28);
        vPhyByteIO32WriteMsk(ctx, 0x00201658U, val, 0xf0ff7f7fU);

        val = (f16(t, 0x52) & 0x1fU) | ((f16(t, 0x50) << 8) & 0xf00U) |
              ((f16(t, 0x4e) << 12) & 0xf000U) |
              ((f16(t, 0x48) << 20) & 0x03f00000U) | (f16(t, 0x44) << 26);
        vPhyByteIO32WriteMsk(ctx, 0x0020165cU, val, 0xfff0ff1fU);

        val = (f16(t, 0xaa) & 0x0fU) | ((f16(t, 0xac) << 4) & 0xf0U);
        vPhyByteIO32WriteMsk(ctx, 0x002016e8U, val, 0xffU);

        val = ((f16(t, 0x96) << 27) & 0x08000000U) |
              ((f16(t, 0x9a) << 28) & 0x10000000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016e8U, val, 0x18000000U);

        val = ((f16(t, 0x94) << 10) & 0x0003fc00U) |
              ((f16(t, 0x98) << 18) & 0x00fc0000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016ecU, val, 0x00fffc00U);

        val = (f16(t, 0x14) & 0x0fU) | ((f16(t, 0x12) << 4) & 0xf0U) |
              ((f16(t, 0xce) << 15) & 0x8000U) |
              ((f16(t, 0xcc) << 16) & 0x00010000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016f0U, val, 0x000180ffU);

        vPhyByteIO32WriteMsk(ctx, 0x002016e0U, (f16(t, 0xae) << 4) & 0xf0U, 0xf0U);

        val = (f16(t, 0x80) & 0x3fU) | ((f16(t, 0x62) << 8) & 0x3f00U) |
              ((f16(t, 0x7a) << 16) & 0x001f0000U) |
              ((f16(t, 0x78) << 24) & 0x1f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201660U, val, 0x1f1f3f3fU);

        val = (f16(t, 0x9c) & 0x3fU) | ((f16(t, 0xfa) << 7) & 0x80U) |
              ((f16(t, 0x9e) << 8) & 0x3f00U) | ((f16(t, 0xfc) << 15) & 0x8000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016c0U, val, 0xbfbfU);

        val = ((f16(t, 0xba) << 16) & 0x00070000U) |
              ((f16(t, 0xb0) << 24) & 0x1f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201668U, val, 0x1f070000U);

        val = (f16(t, 0xb6) & 0x1fU) | ((f16(t, 0xb4) << 8) & 0x1f00U) |
              ((f16(t, 0xb2) << 16) & 0x003f0000U) |
              (((U32)f_b8 << 24) & 0x3f000000U);
        vPhyByteIO32WriteMsk(ctx, 0x0020166cU, val, 0x3f3f1f1fU);

        val = (f16(t, 0x110) & 1U) | ((f16(t, 0x108) << 6) & 0x40U) |
              ((f16(t, 0x10c) << 7) & 0x80U) | ((f16(t, 0x10e) << 8) & 0x100U) |
              ((f16(t, 0x10a) << 9) & 0x200U) | ((f16(t, 0x112) << 12) & 0x1000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201670U, val, 0x13c1U);

        val = (f16(t, 0xe2) & 1U) |
              ((f16(t, 0xe0) << 1) & 2U) |
              ((f16(t, 0xde) << 2) & 4U) |
              ((f16(t, 0xee) << 3) & 8U) |
              ((f16(t, 0xdc) << 4) & 0x10U) |
              ((f16(t, 0xda) << 5) & 0x20U) |
              ((f16(t, 0xd8) << 6) & 0x40U) |
              ((f16(t, 0xd6) << 7) & 0x80U) |
              ((f16(t, 0xd4) << 8) & 0x100U) |
              ((f16(t, 0xd2) << 9) & 0x200U) |
              ((f16(t, 0xd0) << 10) & 0x400U) |
              ((f16(t, 0xca) << 12) & 0x1000U) |
              ((f16(t, 0xc8) << 13) & 0x2000U) |
              ((f16(t, 0xc6) << 15) & 0x8000U) |
              ((f16(t, 0xc4) << 16) & 0x00010000U) |
              ((f16(t, 0xea) << 17) & 0x00020000U) |
              ((f16(t, 0xe8) << 18) & 0x00040000U) |
              ((f16(t, 0xbe) << 21) & 0x00200000U) |
              ((f_c2_or_c0 << 22) & 0x00400000U) |
              ((f16(t, 0xbc) << 23) & 0x00800000U) |
              ((f16(t, 0xf8) << 25) & 0x02000000U) |
              ((f16(t, 0xf6) << 26) & 0x04000000U) |
              ((f16(t, 0xf4) << 27) & 0x08000000U) |
              ((f16(t, 0xf2) << 28) & 0x10000000U) |
              ((f16(t, 0xf0) << 29) & 0x20000000U) |
              ((f16(t, 0xec) << 30) & 0x40000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201664U, val, 0x7ee7b7ffU);

        vPhyByteIO32WriteMsk(ctx, 0x002016ecU, f16(t, 0x86) & 0x1ffU, 0x1ffU);

        val = ((f16(t, 0x8a) << 8) & 0x3f00U) |
              ((f16(t, 0x8e) << 14) & 0x4000U) |
              ((f16(t, 0x90) << 15) & 0x8000U) |
              ((f16(t, 0x8c) << 16) & 0x003f0000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016e8U, val, 0x003fff00U);

        vPhyByteIO32WriteMsk(ctx, 0x00201614U, 0x6400U, 0xff00U);
        vPhyByteIO32WriteMsk(ctx, 0x00201608U, 0x30000000U, 0x30000000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201608U, 0x30U, 0x30U);
        vPhyByteIO32WriteMsk(ctx, 0x00201678U, 0x03000000U, 0x03000000U);
        vPhyByteIO32WriteMsk(ctx, 0x002016a4U, 0x00070000U, 0x00070000U);
        vPhyByteIO32WriteMsk(ctx, 0x00201668U, 0U, 1U);
        vPhyByteIO32WriteMsk(ctx, 0x00201640U, f16(t, 0xa6) << 24, 0xff000000U);

        raw_set_u32(ctx, 0x98, (U8)shu_bak);
    }
}
