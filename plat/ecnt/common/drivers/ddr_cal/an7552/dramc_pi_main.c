/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * AN7552 dramc_pi_main.c -- reconstructed from Xiaomi BE5000 BL22
 * (0x0801147c, 0x08011ee0, 0x08015778, 0x08017938, 0x080179a8).
 */
#include "recovery_abi.h"

extern void *psCurrDramCtx;
extern U32 *gFreqTbl;
extern U32 dramc_saved_strap;
extern U8 u1MaType;

extern void Init_Dram_Ctx_By_Type(void *ctx, U32 type);
extern void print_dram_type_info(void *ctx);
extern void DramcBroadcastOnOff(U32 on);
extern void vAutoRefreshSwitch(void *ctx, U8 option);
extern U32 DramcWriteLeveling(void *ctx);
extern U32 dramc_rx_dqs_gating_cal(void *ctx);
extern U32 DramcRxWindowPerbitCal(void *ctx, U8 mode_sel, const U8 *custom_delay);
extern U32 DramcTxWindowPerbitCal(void *ctx, U8 cal_type, U8 vref_scan_enable);
extern U32 Get_Vref_Calibration_OnOff(void *ctx);
extern U32 DramcRxdatlatCal(void *ctx);
extern void DramcModifiedRefreshMode(void *ctx);
extern void vSetDFSFreqSelByTable(void *ctx, void *pFreqTable);
extern void DVFSSettings(void *ctx);
extern void MPLLInit(void *ctx);
extern void DramcDUTTopSet(void *ctx);
extern void DramcDUTShuSet(void *ctx);
extern void DramcHWFuncSet(void);
extern void MD32_initializaton(void *ctx);
extern void DFSInitForCalibration(void *ctx);
extern void DramcDRVinitSetting(void *ctx);
extern void DramcImpedanceByEfuse(void *ctx);
extern void DramcRunTimeConfig(void *ctx);
extern void TA2_Test_Run_Time_HW(void *ctx);
extern void DramcHWGatingOnOff(void *ctx, U32 enable);
extern void CKEFixOnOff(void *ctx, U8 rank, U8 option, U8 all_channels);
extern void SetCKE2RankIndependent(void *ctx);
extern U32 is_ddr3_family(void *ctx);
extern U32 is_ddr4_family(void *ctx);
extern U8 u1GetRank(void *ctx);
extern void vSetRank(void *ctx, U8 rank);
extern void vIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vIO32WriteMsk_All(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteIO32WriteMsk(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteIO32WriteMsk_All(void *ctx, U32 reg, U32 value, U32 mask);
extern void vPhyByteWriteFldAlign(void *ctx, U32 reg, U32 value,
                                  U32 field, U32 channel_mask);

/* Shared calibration/init globals */
U16 gMRVal[28];
U8 gUpdateHighestFreq;
U8 gFinalRXVrefDQ[4];
U8 gFinalRXVrefDQForSpeedUp[16];
U8 r_filter_count[4];
int16_t s2RxDelayPreCal;
int32_t wrlevel_dqs_final_delay[8];

static U8 g_dramc_init_once;

void vInitGlobalVariablesByCondition(void *ctx)
{
    (void)ctx;
    gUpdateHighestFreq = 1U;
}

/* 0x08017938 */
void vSetCalibrationResult(void *ctx, U8 cal_type, U8 result)
{
    U32 *k_done;
    U32 *k_fail;
    U32 bit = 1U << cal_type;

    if (cal_type == 0U) {
        k_done = (U32 *)((U8 *)ctx + 0x88U);
        k_fail = (U32 *)((U8 *)ctx + 0x84U);
    } else {
        U32 ch = raw_u32(ctx, 0x04U);
        U32 rk = raw_u32(ctx, 0x0cU);
        U32 idx = rk + (ch << 1);
        k_done = (U32 *)((U8 *)ctx + 0x7cU + (idx << 2));
        k_fail = (U32 *)((U8 *)ctx + 0x74U + (idx << 2));
    }

    if (result == 1U) {
        *k_done |= bit;
        *k_fail |= bit;
    } else if (result == 0U) {
        *k_done |= bit;
        *k_fail &= ~bit;
    } else {
        *k_done &= ~bit;
        if (result == 2U)
            *k_fail &= ~bit;
        else
            *k_fail |= bit;
    }
}

/* 0x08011ee0 */
void vResetDelayChainBeforeCalibration(void *ctx)
{
    U8 rank_bak = u1GetRank(ctx);
    U8 rank;

    for (rank = 0U; (U32)rank < raw_u32(ctx, 0x08U); rank++) {
        vSetRank(ctx, rank);
        vPhyByteWriteFldAlign(ctx, 0x19600a60U, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x19600a64U, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x19600a6cU, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x116009e0U, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x116009e4U, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x21600ae0U, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x21600ae4U, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x116009ecU, 0U, 0U, 0U);
        vPhyByteWriteFldAlign(ctx, 0x21600aecU, 0U, 0U, 0U);
    }

    vSetRank(ctx, rank_bak);
}

/* 0x0801147c */
void vBeforeCalibration(void *ctx)
{
    U32 thr;
    U32 low_freq;
    U32 val;
    U8 rank_bak;
    U8 rank;

    DramcHWGatingOnOff(ctx, 0U);
    CKEFixOnOff(ctx, 2U, 1U, 1U);
    SetCKE2RankIndependent(ctx);
    vIO32WriteMsk_All(ctx, 0x00201688U, 0U, 0x00001000U);

    thr = is_ddr4_family(ctx) ? 1066U : 0U;
    if (is_ddr3_family(ctx))
        low_freq = 1U;
    else
        low_freq = (raw_u16(ctx, 0x54U) < thr) ? 1U : 0U;

    val = 0x60777700U | (low_freq << 28) | (low_freq << 6) | (low_freq << 5) |
          (low_freq << 4) | (low_freq << 2) | (low_freq << 1) | low_freq;
    vPhyByteIO32WriteMsk_All(ctx, 0x0120108cU, val, 0x70777777U);

    val = 0x00007700U | (low_freq << 6) | (low_freq << 5) | (low_freq << 4) |
          (low_freq << 2) | (low_freq << 1) | low_freq;
    vPhyByteIO32WriteMsk_All(ctx, 0x01201090U, val, 0x00007777U);

    vIO32WriteMsk_All(ctx, 0x012010c4U, low_freq ? 0U : 0x04000000U,
                      0x0ff00000U);
    vIO32WriteMsk_All(ctx, 0x012010c8U, low_freq << 31, 0x80000000U);
    vIO32WriteMsk_All(ctx, 0x012010c8U, 0x40000000U, 0x40000000U);
    vIO32WriteMsk_All(ctx, 0x012010ccU, 0x80000000U, 0x80000000U);
    vIO32WriteMsk_All(ctx, 0x09200e90U, low_freq << 31, 0x80000000U);

    vPhyByteIO32WriteMsk_All(ctx, 0x010006a0U, 3U, 3U);
    vPhyByteIO32WriteMsk_All(ctx, 0x0020169cU, 0xd80001ffU, 0xf800ffffU);
    vIO32WriteMsk_All(ctx, 0x000001a4U, 0x20U, 0xffU);
    vPhyByteIO32WriteMsk(ctx, 0x000001a0U, 0U, 0x60000000U);

    vPhyByteWriteFldAlign(ctx, 0x51200ef8U, 0U, 0x00040110U, 1U);
    vPhyByteWriteFldAlign(ctx, 0x59200f78U, 0U, 0x00040110U, 1U);
    vPhyByteWriteFldAlign(ctx, 0x61200ff8U, 0U, 0x00040110U, 1U);

    vIO32WriteMsk_All(ctx, 0x00000310U, 0U, 0x00001000U);
    vIO32WriteMsk_All(ctx, 0x00000310U, 0U, 0x00000002U);
    vPhyByteIO32WriteMsk_All(ctx, 0x00000248U, 0x01000000U, 0x01002000U);

    rank_bak = raw_u8(ctx, 0x0cU);
    for (rank = 0U; (U32)rank < raw_u32(ctx, 0x08U); rank++)
        vIO32WriteMsk_All(ctx, 0x0040056cU, 1U, 1U);
    vSetRank(ctx, rank_bak);

    vIO32WriteMsk_All(ctx, 0x00201600U, (U32)u1MaType, 3U);
    vIO32WriteMsk_All(ctx, 0x010007ccU, 0U, 0x00200000U);
}

/* 0x080179a8 */
static void vAfterCalibration(void *ctx)
{
    CKEFixOnOff(ctx, 2U, 2U, 1U);
    vIO32WriteMsk_All(ctx, 0x00000110U, raw_u32(ctx, 0x08U) << 16,
                      0x00030000U);
    vIO32WriteMsk_All(ctx, 0x00000248U, 0U, 0x00000020U);
}

/* 0x08015778: full channel calibration sequence */
void vDramCalibrationAllChannel(void *ctx)
{
    vAutoRefreshSwitch(ctx, 0U);
    DramcWriteLeveling(ctx);
    dramc_rx_dqs_gating_cal(ctx);
    DramcRxWindowPerbitCal(ctx, 0U, (const U8 *)0);
    DramcTxWindowPerbitCal(ctx, 2U, 0U);
    if (Get_Vref_Calibration_OnOff(ctx) == 1U)
        DramcTxWindowPerbitCal(ctx, 0U, 1U);
    DramcTxWindowPerbitCal(ctx, 0U, 0U);
    DramcTxWindowPerbitCal(ctx, 1U, 0U);
    DramcRxdatlatCal(ctx);
    DramcRxWindowPerbitCal(ctx, 1U, 0U);
    DramcModifiedRefreshMode(ctx);
}

/* 0x08015778 */
void Init_DRAM(U32 dram_type, U32 a1, U32 a2, U32 a3)
{
    void *ctx;

    (void)a1;
    (void)a2;
    (void)a3;

    Init_Dram_Ctx_By_Type(psCurrDramCtx, dram_type);
    ctx = psCurrDramCtx;
    DramcBroadcastOnOff(1U);

    if (!g_dramc_init_once) {
        vSetDFSFreqSelByTable(ctx, gFreqTbl);
        MPLLInit(ctx);
        DramcDUTTopSet(ctx);
        MD32_initializaton(ctx);
        g_dramc_init_once = 1U;
    }

    DramcDUTShuSet(ctx);
    DramcHWFuncSet();
    print_dram_type_info(ctx);
    DFSInitForCalibration(ctx);
    DramcDRVinitSetting(ctx);
    DramcImpedanceByEfuse(ctx);

    if (is_ddr4_family(ctx))
        vIO32WriteMsk(ctx, 0x00201684U, 8U, 8U);

    vDramCalibrationAllChannel(ctx);
    vAfterCalibration(ctx);
    DramcRunTimeConfig(ctx);

    if (((dramc_saved_strap >> 8) & 0x1fU) == 23U)
        TA2_Test_Run_Time_HW(ctx);
}
