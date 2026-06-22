#ifndef __PAH831X_REG_DEFAULT_NOTE_0109_1LED__
#define __PAH831X_REG_DEFAULT_NOTE_0109_1LED__

/**
 * Copyright (c) 2022 PixArt Imaging Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - PixArt Imaging Inc.
 **/
 
 /***
    J_Style 2358 20240930 Add OSA Fuction
 **/
 
#include <stdint.h>
#include "pah831x_config.h"

static const uint8_t PAH831X_REG_INIT[][2] = {
    { 0x7F, 0x05 },//Bank5
    { 0x00, 0x3F },//{R_Mixed_ACC_EnH, Dummy, R_ACC_DAC_F_EnH, R_ACC_DAC_E_EnH, R_ACC_DAC_D_EnH, R_ACC_DAC_C_EnH, R_ACC_DAC_B_EnH, R_ACC_DAC_A_EnH}
    { 0x01, 0x00 },//R_ChA_ADC_target[7:0]
    { 0x02, 0x80 },//R_ChA_ADC_target[15:8] 52224-31744=20480
    { 0x05, 0x00 },//R_ChA_ACC_lock_in[7:0]
    { 0x06, 0x04 },//R_ChA_ACC_lock_in[15:8]
    { 0x07, 0x00 },//R_ChA_ACC_lock_out_UB[7:0]
    { 0x08, 0xD0 },//R_ChA_ACC_lock_out_UB[15:8] 54784-31744=23040
    { 0x09, 0x00 },//R_ChA_ACC_lock_out_LB[7:0]
    { 0x0A, 0x60 },//R_ChA_ACC_lock_out_LB[15:8] 45824-31744=14080
    { 0x0B, 0x17 },//{Dummy, R_ChA_ACC_Count[2:0], Dummy, R_ChA_ACC_step[2:0]}
    { 0x0D, 0x00 },//R_ChB_ADC_target[7:0]
    { 0x0E, 0x80 },//R_ChB_ADC_target[15:8]
    { 0x11, 0x00 },//R_ChB_ACC_lock_in[7:0]
    { 0x12, 0x04 },//R_ChB_ACC_lock_in[15:8]
    { 0x13, 0x00 },//R_ChB_ACC_lock_out_UB[7:0]
    { 0x14, 0xD0 },//R_ChB_ACC_lock_out_UB[15:8]
    { 0x15, 0x00 },//R_ChB_ACC_lock_out_LB[7:0]
    { 0x16, 0x60 },//R_ChB_ACC_lock_out_LB[15:8]
    { 0x17, 0x17 },//{Dummy, R_ChB_ACC_Count[2:0], Dummy, R_ChB_ACC_step[2:0]}
    { 0x19, 0x00 },//R_ChC_ADC_target[7:0]
    { 0x1A, 0x80 },//R_ChC_ADC_target[15:8]
    { 0x1D, 0x00 },//R_ChC_ACC_lock_in[7:0]
    { 0x1E, 0x04 },//R_ChC_ACC_lock_in[15:8]
    { 0x1F, 0x00 },//R_ChC_ACC_lock_out_UB[7:0]
    { 0x20, 0xD0 },//R_ChC_ACC_lock_out_UB[15:8]
    { 0x21, 0x00 },//R_ChC_ACC_lock_out_LB[7:0]
    { 0x22, 0x60 },//R_ChC_ACC_lock_out_LB[15:8]
    { 0x23, 0x17 },//{Dummy, R_ChC_ACC_Count[2:0], Dummy, R_ChC_ACC_step[2:0]}
    { 0x25, 0x00 },//R_ChD_ADC_target[7:0]
    { 0x26, 0x80 },//R_ChD_ADC_target[15:8]
    { 0x29, 0x00 },//R_ChD_ACC_lock_in[7:0]
    { 0x2A, 0x04 },//R_ChD_ACC_lock_in[15:8]
    { 0x2B, 0x00 },//R_ChD_ACC_lock_out_UB[7:0]
    { 0x2C, 0xD0 },//R_ChD_ACC_lock_out_UB[15:8]
    { 0x2D, 0x00 },//R_ChD_ACC_lock_out_LB[7:0]
    { 0x2E, 0x60 },//R_ChD_ACC_lock_out_LB[15:8]
    { 0x2F, 0x17 },//{Dummy, R_ChD_ACC_Count[2:0], Dummy, R_ChD_ACC_step[2:0]}
    { 0x31, 0x00 },//R_ChE_ADC_target[7:0]
    { 0x32, 0x80 },//R_ChE_ADC_target[15:8]
    { 0x35, 0x00 },//R_ChE_ACC_lock_in[7:0]
    { 0x36, 0x04 },//R_ChE_ACC_lock_in[15:8]
    { 0x37, 0x00 },//R_ChE_ACC_lock_out_UB[7:0]
    { 0x38, 0xD0 },//R_ChE_ACC_lock_out_UB[15:8]
    { 0x39, 0x00 },//R_ChE_ACC_lock_out_LB[7:0]
    { 0x3A, 0x60 },//R_ChE_ACC_lock_out_LB[15:8]
    { 0x3B, 0x17 },//{Dummy, R_ChE_ACC_Count[2:0], Dummy, R_ChE_ACC_step[2:0]}
    { 0x3D, 0x00 },//R_ChF_ADC_target[7:0]
    { 0x3E, 0x80 },//R_ChF_ADC_target[15:8]
    { 0x41, 0x00 },//R_ChF_ACC_lock_in[7:0]
    { 0x42, 0x04 },//R_ChF_ACC_lock_in[15:8]
    { 0x43, 0x00 },//R_ChF_ACC_lock_out_UB[7:0]
    { 0x44, 0xD0 },//R_ChF_ACC_lock_out_UB[15:8]
    { 0x45, 0x00 },//R_ChF_ACC_lock_out_LB[7:0]
    { 0x46, 0x60 },//R_ChF_ACC_lock_out_LB[15:8]
    { 0x47, 0x17 },//{Dummy, R_ChF_ACC_Count[2:0], Dummy, R_ChF_ACC_step[2:0]}
    { 0x7F, 0x04 },//Bank4
    { 0x13, 0x09 },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR1+IR2
    { 0x29, 0x09 },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR1+IR2
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x00, 0xB1 },//{B_PPG_ChA_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChA_LEDDAC1_RGE[2:0], B_PPG_ChA_LEDDAC1_RGE_CAL[3:0]}
    { 0x03, 0x91 },//{B_PPG_ChB_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChB_LEDDAC1_RGE[2:0], B_PPG_ChB_LEDDAC1_RGE_CAL[3:0]}
    { 0x06, 0x91 },//{B_PPG_ChC_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChC_LEDDAC1_RGE[2:0], B_PPG_ChC_LEDDAC1_RGE_CAL[3:0]}
    { 0x09, 0xB1 },//{B_PPG_ChD_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChD_LEDDAC1_RGE[2:0], B_PPG_ChD_LEDDAC1_RGE_CAL[3:0]}
    { 0x0C, 0xB1 },//{B_PPG_ChE_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChE_LEDDAC1_RGE[2:0], B_PPG_ChE_LEDDAC1_RGE_CAL[3:0]}
    { 0x0F, 0xB1 },//{B_PPG_ChF_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChF_LEDDAC1_RGE[2:0], B_PPG_ChF_LEDDAC1_RGE_CAL[3:0]}
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}
    { 0x16, 0xB1 },//{B_PPG_ChA_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChA_LEDDAC2_RGE[2:0], B_PPG_ChA_LEDDAC2_RGE_CAL[3:0]}
    { 0x19, 0x91 },//{B_PPG_ChB_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChB_LEDDAC2_RGE[2:0], B_PPG_ChB_LEDDAC2_RGE_CAL[3:0]}
    { 0x1C, 0x91 },//{B_PPG_ChC_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChC_LEDDAC2_RGE[2:0], B_PPG_ChC_LEDDAC2_RGE_CAL[3:0]}
    { 0x1F, 0xB1 },//{B_PPG_ChD_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChD_LEDDAC2_RGE[2:0], B_PPG_ChD_LEDDAC2_RGE_CAL[3:0]}
    { 0x22, 0xB1 },//{B_PPG_ChE_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChE_LEDDAC2_RGE[2:0], B_PPG_ChE_LEDDAC2_RGE_CAL[3:0]}
    { 0x25, 0xB1 },//{B_PPG_ChF_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChF_LEDDAC2_RGE[2:0], B_PPG_ChF_LEDDAC2_RGE_CAL[3:0]}
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}
    { 0x2D, 0x01 },//R_ChA_LED_dac1_min[7:0]
    { 0x2F, 0x01 },//R_ChB_LED_dac1_min[7:0]
    { 0x31, 0x01 },//R_ChC_LED_dac1_min[7:0]
    { 0x33, 0x01 },//R_ChD_LED_dac1_min[7:0]
    { 0x35, 0x01 },//R_ChE_LED_dac1_min[7:0]
    { 0x37, 0x01 },//R_ChF_LED_dac1_min[7:0]
    { 0x01, 0x00 },//B_PPG_ChA_LEDDAC1_CH_SEL[5:0], G1
    { 0x04, 0x00 },//B_PPG_ChB_LEDDAC1_CH_SEL[5:0], G2
    { 0x07, 0x00 },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0], R1
    { 0x0A, 0x00 },//B_PPG_ChD_LEDDAC1_CH_SEL[5:0], IR1
    { 0x0D, 0x00 },//B_PPG_ChE_LEDDAC1_CH_SEL[5:0], R2
    { 0x10, 0x00 },//B_PPG_ChF_LEDDAC1_CH_SEL[5:0], IR2
    { 0x17, 0x00 },//B_PPG_ChA_LEDDAC2_CH_SEL[5:0], G1
    { 0x1A, 0x00 },//B_PPG_ChB_LEDDAC2_CH_SEL[5:0], G2
    { 0x1D, 0x00 },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0], R1
    { 0x20, 0x00 },//B_PPG_ChD_LEDDAC2_CH_SEL[5:0], IR1
    { 0x23, 0x00 },//B_PPG_ChE_LEDDAC2_CH_SEL[5:0], R2
    { 0x26, 0x00 },//B_PPG_ChF_LEDDAC2_CH_SEL[5:0], IR2
    { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },// B_BG_PWRSV_SEL_EnH=0, B_PMU_V2I_PWRSV_SEL_EnH=0, B_OSC_4M_PWRSV_SEL_EnH=0
    { 0x50, 0x22 },//{R_LPO___CLK_manual, R_TG___CLK_manual, R_TEST___CLK_manual, R_Efuse___CLK_manual, R_LPO___CLK_EnH, R_TG___CLK_EnH, R_TEST___CLK_EnH, R_Efuse___CLK_EnH}
    { 0x52, 0x01 },//{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x58, 0x0C },//{Dummy[2:0], R_GPIO_0, R_GPIO_0_IEB, R_GPIO_0_OEB, R_GPIO_0_PULLL_EnH, R_GPIO_0_PULLH_EnH}
    { 0x59, 0x08 },//{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5A, 0x08 },//{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x0B, 0x37 },// B_BG_PWRSV_SEL_EnH=0, B_PMU_V2I_PWRSV_SEL_EnH=0, B_OSC_4M_PWRSV_SEL_EnH=0
    { 0x50, 0x00 },//{R_LPO___CLK_manual, R_TG___CLK_manual, R_TEST___CLK_manual, R_Efuse___CLK_manual, R_LPO___CLK_EnH, R_TG___CLK_EnH, R_TEST___CLK_EnH, R_Efuse___CLK_EnH}
    { 0x70, 0x10 },//{Dummy[1:0], Set_RegBank_SWRstn_Tog, Set_LP_SWRstn_Tog, Set_TEST_SWRstn_Tog, Set_TG_SWRstn_Tog, Set_WD_SWRstn_Tog, Set_Global_SWRstn_Tog}    
    { 0x7F, 0x02 },//Bank2
    { 0x4B, 0x00 },//R_GPIO_1_Sel[5:0]
    { 0x4C, 0x00 },//R_GPIO_2_Sel[5:0]
    { 0x7F, 0x01 },//Bank1
    { 0x00, 0x98 },//{T_BG_CHOPCLK_EnH, T_BG_PADOUT_EnH, T_OSC_4M_CHOP_EnH, B_OSC_32K_EnH, T_POR_EnL, T_V2I_CURRENT_DIV2_EnH, T_TST_TRIM_EnH, T_VPP_SW_EnH}    
    { 0x04, 0x40 },//{T_OSC_32K_RANGE[1:0], T_OSC_4M_EnL, T_PPG1_TIA_EnL, T_PPG1_AMBC_EnL, Dummy, T_PPG1_ADC_EnL, T_PPG2_TIA_EnL}
    { 0x05, 0x00 },//*{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}
    { 0x06, 0x03 },//{T_ECG_FE_LOD_GATE_INACHOP_EnH, T_ECG_FE_I_GATED_INA_EnH, T_ECG_PGA_TEST_EnH, T_ECG_FE_LOD_RLDCMP_EnL, T_ECG_FE_VCMBUF_EnL, T_ECG_FE_INA_HPF_SHORT, T_ECG_POLAR_FLIP_EnH, Dummy}
    { 0x08, 0x00 },//{Dummy[1:0], T_ECG_FE_PGA_EnL, T_ECG_FE_BUF_EnL, Dummy, T_ECG_FE_LOD_I_LVL[2:0]}
    { 0x09, 0x33 },//{T_ECG_FE_LOD_VTH_H_LVL[3:0], T_ECG_FE_LOD_VTH_L_LVL[3:0]
    { 0x0B, 0x00 },//*(enable PPG and ECG)
    { 0x0C, 0xBB },//{B_PPG1_TIA_PWRSV_SEL_EnH, Dummy, B_PPG1_PGA_PWRSV_SEL_EnH, B_PPG1_ADC_PWRSV_SEL_EnH, B_PPG2_TIA_PWRSV_SEL_EnH, Dummy, B_PPG2_PGA_PWRSV_SEL_EnH, B_PPG2_ADC_PWRSV_SEL_EnH}
    { 0x0D, 0xF2 },//*{B_PPG_LEDDAC2_PWRSV_SEL_EnH, B_PPG_LEDDAC1_PWRSV_SEL_EnH, B_ECG_FE_INA_PWRSV_SEL_EnH, B_ECG_ADC_PWRSV_SEL_EnH, B_ECG_FE_LOD_CMP_PWRSV_SEL_EnH, B_ECG_FE_LOD_I_PWRSV_SEL_EnH, B_ECG_FE_RLD_PWRSV_SEL_EnH, B_ECG_FE_LOD_RLDCMP_PWRSV_SEL_EnH}
    { 0x0F, 0x0E },//*{B_ECG_VCMBUF_OFF[3:0], B_ECG_FE_VCMBUF_PWRSV_SEL_EnH, B_ECG_FE_PGA_PWRSV_SEL_EnH, B_ECG_FE_BUF_PWRSV_SEL_EnH, B_ECG_FE_INA_LPF_FAST_SEL_EnH}
    { 0x1A, 0x20 },//*{B_PPG_IP_STL[7:0]}
    { 0x20, 0x07 },//*{T_ECG_FE_LOD_AC_EnH, T_ECG_FE_LOD_FLIP_EnH, Dummy[1:0], T_ECG_FE_RLD_EnL, T_ECG_FE_INA_CHOP_EnH, T_ECG_FE_PGA_CHOP_EN, T_ECG_FE_BUF_CHOP_EN}
    { 0x21, 0x21 },//{B_ECG_FE_LOD_DG[3:0], Dummy[1:0], T_ECG_CHOP_BUF_SEL[1:0]}    
    { 0x23, 0x95 },//*{T_ECG_ADC_META_FLAG_PD, T_ECG_FE_INA_FCHOP_SEL[2:0], T_IB_ECG_ADC_INT1_ADJ[1:0], T_IB_ECG_ADC_INT2_ADJ[1:0]}
    { 0x26, 0x07 },//{T_ECG_RF_PGA_ADJ[2:0], Dummy, T_ECG_PGA_LPF_1M_EN, T_ECG_FE_RLD2VCMBUF_EnH, T_ECG_FE_INA_GAIN[1:0]}
    { 0x76, 0x58 },//*B_ECG_INA_LPF_FAST[7:0]
    { 0x77, 0xA0 },//*B_BLW[7:0]
    { 0x78, 0x0F },//*{Dummy[2:0], B_BLW[12:8]}
    { 0x79, 0xA0 },//*B_ECG_SAT_TIME[7:0]
    { 0x7A, 0x0F },//*{Dummy[2:0], B_ECG_SAT_TIME[12:8]}
    { 0x7B, 0x80 },//*B_HPF_RST_TIME[7:0]
    { 0x7C, 0x3E },//*B_HPF_RST_TIME[15:8]
    { 0x7D, 0x77 },//*{B_VTL_FR[3:0], B_VTH_FR[3:0]}
    { 0x7E, 0x02 },//{Dummy[4:0], B_ECG_FAST_RECOVERY_MODE, B_FAST_RECOVERY_EN, TS_ECG_FAST_RECOVERY_EnH}
    { 0x34, 0x04 },//{Dummy[3:0], B_PPG_PGA_MANUAL, B_PPG_PD_CH_SEL_MANUAL, B_PPG_TIA_MANUAL, B_PPG_AMBC_MANUAL, Dummy}
    { 0x36, 0x0C },//B_PPG1_ChA_TIA_CF_ADJ[6:0]
    { 0x3A, 0x0C },//B_PPG2_ChA_TIA_CF_ADJ[6:0]
    { 0x3E, 0x0C },//B_PPG1_ChB_TIA_CF_ADJ[6:0]
    { 0x42, 0x0C },//B_PPG2_ChB_TIA_CF_ADJ[6:0]
    { 0x46, 0x0C },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x0C },//B_PPG2_ChC_TIA_CF_ADJ[6:0]
    { 0x4E, 0x0C },//B_PPG1_ChD_TIA_CF_ADJ[6:0]
    { 0x52, 0x0C },//B_PPG2_ChD_TIA_CF_ADJ[6:0]
    { 0x56, 0x0C },//B_PPG1_ChE_TIA_CF_ADJ[6:0]
    { 0x5A, 0x0C },//B_PPG2_ChE_TIA_CF_ADJ[6:0]
    { 0x5E, 0x0C },//B_PPG1_ChF_TIA_CF_ADJ[6:0]
    { 0x62, 0x0C },//B_PPG2_ChF_TIA_CF_ADJ[6:0]
    { 0x66, 0x0C },//B_PPG1_ChT_TIA_CF_ADJ[6:0]
    { 0x37, 0x07 },//B_PPG1_ChA_TIA_RF_ADJ[3:0]
    { 0x3B, 0x07 },//B_PPG2_ChA_TIA_RF_ADJ[3:0]
    { 0x3F, 0x07 },//B_PPG1_ChB_TIA_RF_ADJ[3:0]
    { 0x43, 0x07 },//B_PPG2_ChB_TIA_RF_ADJ[3:0]
    { 0x47, 0x07 },//B_PPG1_ChC_TIA_RF_ADJ[3:0]
    { 0x4B, 0x07 },//B_PPG2_ChC_TIA_RF_ADJ[3:0]
    { 0x4F, 0x07 },//B_PPG1_ChD_TIA_RF_ADJ[3:0]
    { 0x53, 0x07 },//B_PPG2_ChD_TIA_RF_ADJ[3:0]
    { 0x57, 0x07 },//B_PPG1_ChE_TIA_RF_ADJ[3:0]
    { 0x5B, 0x07 },//B_PPG2_ChE_TIA_RF_ADJ[3:0]
    { 0x5F, 0x07 },//B_PPG1_ChF_TIA_RF_ADJ[3:0]
    { 0x63, 0x07 },//B_PPG2_ChF_TIA_RF_ADJ[3:0]
    { 0x67, 0x07 },//B_PPG1_ChT_TIA_RF_ADJ[3:0]
    { 0x68, 0x0F },//B_PPG1_ChT_ON_AMBC_ADJ[7:0]
    { 0x6F, 0x0F },//B_PPG1_ChT_OFF_AMBC_ADJ[7:0]
    { 0x65, 0x06 },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}
    { 0x7F, 0x00 },//Bank0
    { 0x29, 0x01 },//*RDB_ECG_report_divider[7:0]
    { 0x2A, 0x00 },//*RDB_ECG_report_divider[15:8]
    { 0x2B, 0x01 },//*RDB_LOD_report_divider[7:0]
    { 0x2C, 0x00 },//*RDB_LOD_report_divider[15:8]
    { 0x27, 0x20 },//RDB_FrameNum_ECG[7:0]
    { 0x28, 0x00 },//RDB_FrameNum_ECG[8]
    { 0x2D, 0x00 },//*{dummy[1:0], R_Master_Channel_Sync_EnH, R_Slave_Channel_Sync_EnH, dummy[1:0], R_Master_Report_sync_EnH, R_Slave_Report_sync_EnH}
    { 0x2E, 0x03 },//{fp_lpf_mask_cnt[3:0], Dummy, fp_lpf_sel[1:0](0:128/1:256/2:512/3:1024Hz), fp_lpf_enh}
    { 0x5F, 0x00 },//*R_ECG_ADC_offset[7:0]
    { 0x60, 0x00 },//*R_ECG_ADC_offset[15:8]
    { 0x46, 0x00 },//*fp_lpf_dc_offset[7:0]
    { 0x47, 0x00 },//*fp_lpf_dc_offset[15:8]
    { 0x48, 0x00 },//*fp_lpf_dc_offset[21:16]
    { 0x35, 0x14 },//*R_FIFO_Size[7:0]
    { 0x36, 0x00 },//*R_FIFO_Size[10:8]
    { 0x37, 0x00 },//*FIFO On and Off 
    { 0x5A, 0x02 },//R_LODDetection_Count_Th[7:0]
    { 0x5B, 0x02 },//R_NoLODDetection_Count_Th[7:0]
    { 0x12, 0x08 },//RDB_FrameNum_A[6:0]
    { 0x13, 0x08 },//RDB_FrameNum_B[6:0]
    { 0x14, 0x08 },//RDB_FrameNum_C[6:0]
    { 0x15, 0x08 },//RDB_FrameNum_D[6:0]
    { 0x16, 0x02 },//RDB_FrameNum_T[6:0]
    { 0x6D, 0x08 },//RDB_FrameNum_E[6:0]
    { 0x6E, 0x08 },//RDB_FrameNum_F[6:0]
    { 0x17, 0x00 },//*{RDB_OnOff_mode_F_EnH, RDB_OnOff_mode_E_EnH, RDB_OnOff_mode_T_EnH, RDB_OnOff_mode_D_EnH, RDB_OnOff_mode_C_EnH, RDB_OnOff_mode_B_EnH, RDB_OnOff_mode_A_EnH};
    { 0x18, 0x7F },//*{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}
    { 0x19, 0x7F },//*{RDB_AVG_mode_F_EnH, RDB_AVG_mode_E_EnH, RDB_AVG_mode_T_EnH, RDB_AVG_mode_D_EnH, RDB_AVG_mode_C_EnH, RDB_AVG_mode_B_EnH, RDB_AVG_mode_A_EnH}
    { 0x49, 0x01 },//[4]:Cmd_Fast_Touch_EnH [0]:RDB_Touch_EnH
    { 0x4A, 0x60 },//R_TouchDetection_Th_Hi[7:0]
    { 0x4B, 0x6D },//R_TouchDetection_Th_Hi[15:8]
    { 0x4C, 0x20 },//R_TouchDetection_Th_Low[7:0]
    { 0x4D, 0x4E },//R_TouchDetection_Th_Low[15:8]
    { 0x4E, 0x01 },//R_TouchDetection_Count_Th[4:0]
    { 0x4F, 0x0C },//R_NoTouchDetection_Count_Th[4:0]  
    { 0x32, 0xFF },//*RDB_Int_1_En[7:0], [4]:Touch_Flag, [3]:FIFO ready [2]:touch_det [1]:overflow [0]notouch_det
    { 0x5C, 0xFF },//*LOD_Int_2_En[7:0]
    { 0x54, 0xFF },//*RDB_Int_1_Mask_EnL[7:0]
    { 0x55, 0xFF },//*RDB_Int_2_Mask_EnL[7:0]
    { 0x50, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
    { 0x51, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_B_EnH, R_AGC_DAC_TIA_B_EnH[1:0], R_AGC_PPG2_B_Sel, R_AGC_PPG1_B_Sel, R_PPG2_B_EnH, R_PPG1_B_EnH};
    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x53, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_D_EnH, R_AGC_DAC_TIA_D_EnH[1:0], R_AGC_PPG2_D_Sel, R_AGC_PPG1_D_Sel, R_PPG2_D_EnH, R_PPG1_D_EnH};
    { 0x70, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_E_EnH, R_AGC_DAC_TIA_E_EnH[1:0], R_AGC_PPG2_E_Sel, R_AGC_PPG1_E_Sel, R_PPG2_E_EnH, R_PPG1_E_EnH};
    { 0x71, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_F_EnH, R_AGC_DAC_TIA_F_EnH[1:0], R_AGC_PPG2_F_Sel, R_AGC_PPG1_F_Sel, R_PPG2_F_EnH, R_PPG1_F_EnH};
    { 0x56, 0x01 },//RDB_Decimation_Num[4:0]
};               
                 
static const uint8_t PAH831X_REG_DEINIT[][2] = {
    { 0x7F, 0x01 }, //Bank1
    { 0x00, 0x98 }, //{T_BG_CHOPCLK_EnH, T_BG_PADOUT_EnH, T_OSC_4M_CHOP_EnH, B_OSC_32K_EnH, T_POR_EnL, T_V2I_CURRENT_DIV2_EnH, T_TST_TRIM_EnH, T_VPP_SW_EnH}
};

static const uint8_t PAH831X_REG_TOUCH[][2] = {
    { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}  
    { 0x7F, 0x00 },//Bank0
    { 0x03, 0x80 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x0C },//Golden report period[15:8], 10Hz
    { 0x4F, 0x04 },//R_NoTouchDetection_Count_Th[4:0]
    { 0x1B, 0x10 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH} 
    { 0x68, 0x00 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH};
};

#define PAH831X_REG_PPG_1_ODR (20)
static const uint8_t PAH831X_REG_PPG_1[][2] = {
    { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x01, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC1_CH_SEL[5:0], G1+G2
    { 0x04, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R
    { 0x07, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR
    { 0x17, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC2_CH_SEL[5:0], G1+G2
    { 0x1A, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R
    { 0x1D, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x36, 0x1A },//B_PPG1_ChA_TIA_CF_ADJ[6:0]
    { 0x3A, 0x1A },//B_PPG2_ChA_TIA_CF_ADJ[6:0]
    { 0x3E, 0x0C },//B_PPG1_ChB_TIA_CF_ADJ[6:0]
    { 0x42, 0x0C },//B_PPG2_ChB_TIA_CF_ADJ[6:0]
    { 0x46, 0x0C },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x0C },//B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                            
    { 0x37, 0x05 },//B_PPG1_ChA_TIA_RF_ADJ[3:0], 75k
    { 0x3B, 0x05 },//B_PPG2_ChA_TIA_RF_ADJ[3:0]. 75k
    { 0x3F, 0x07 },//B_PPG1_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x43, 0x07 },//B_PPG2_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x47, 0x07 },//B_PPG1_ChC_TIA_RF_ADJ[3:0], 150k
    { 0x4B, 0x07 },//B_PPG2_ChC_TIA_RF_ADJ[3:0], 150k                                                                                                                                                                                                                                                        
    { 0x35, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}
    { 0x39, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}
    { 0x3D, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}
    { 0x41, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}
    { 0x45, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x38, 0x1D },//B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    { 0x3C, 0x1D },//B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    { 0x40, 0x0F },//B_PPG1_ChB_ON_AMBC_ADJ[7:0]
    { 0x44, 0x0F },//B_PPG2_ChB_ON_AMBC_ADJ[7:0]
    { 0x48, 0x0F },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x0F },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                        
    { 0x69, 0x1D },//B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    { 0x70, 0x1D },//B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    { 0x6A, 0x0F },//B_PPG1_ChB_OFF_AMBC_ADJ[7:0]
    { 0x71, 0x0F },//B_PPG2_ChB_OFF_AMBC_ADJ[7:0]
    { 0x6B, 0x0F },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x0F },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                          
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x40 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x06 },//Golden report period[15:8], 20Hz
#else    
    //{ 0x03, 0x66 },//Golden report period[7:0] (1T=31.25us)
    { 0x03, 0x66 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x06 },//Golden report period[15:8], 20Hz
#endif
    { 0x4F, 0x09 },//R_NoTouchDetection_Count_Th[4:0]
    { 0x1B, 0x11 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x50, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
    { 0x51, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_B_EnH, R_AGC_DAC_TIA_B_EnH[1:0], R_AGC_PPG2_B_Sel, R_AGC_PPG1_B_Sel, R_PPG2_B_EnH, R_PPG1_B_EnH};
    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x68, 0x00 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH};
};
#define PAH831X_REG_PPG_2_ODR (25)
static const uint8_t PAH831X_REG_PPG_2[][2] = {
    { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x14, 0x10 },//RDB_FrameNum_C[6:0]
    { 0x6D, 0x10 },//RDB_FrameNum_E[6:0]    
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x07, LED_R/*0x02*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0]   R
    { 0x0D, LED_IR/*0x01*/ },//B_PPG_ChE_LEDDAC1_CH_SEL[5:0],  IR
    { 0x1D, LED_R/*0x02*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0]   R
    { 0x23, LED_IR/*0x01*/ },//B_PPG_ChE_LEDDAC2_CH_SEL[5:0],  IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x46, 0x07 },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x07 },//B_PPG2_ChC_TIA_CF_ADJ[6:0]
    { 0x56, 0x07 },//B_PPG1_ChE_TIA_CF_ADJ[6:0]
    { 0x5A, 0x07 },//B_PPG2_ChE_TIA_CF_ADJ[6:0]
    { 0x47, 0x08 },//B_PPG1_ChC_TIA_RF_ADJ[3:0],250K
    { 0x4B, 0x08 },//B_PPG2_ChC_TIA_RF_ADJ[3:0],250K
    { 0x57, 0x08 },//B_PPG1_ChE_TIA_RF_ADJ[3:0],250K
    { 0x5B, 0x08 },//B_PPG2_ChE_TIA_RF_ADJ[3:0],250K                                                                                                                                                                                                                                                      
    { 0x45, PD_1/*0x04*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_4/*0x02*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x55, PD_1/*0x04*/ },//{B_PPG1_ChE_AMBC_INV_EnH, B_PPG1_ChE_AMBC_LSB_ADJ, B_PPG1_ChE_PD_CH_SEL[4:0]}
    { 0x59, PD_4/*0x02*/ },//{B_PPG2_ChE_AMBC_INV_EnH, B_PPG2_ChE_AMBC_LSB_ADJ, B_PPG2_ChE_PD_CH_SEL[4:0]}
    { 0x48, 0x09 },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x09 },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]
    { 0x58, 0x09 },//B_PPG1_ChE_ON_AMBC_ADJ[7:0]
    { 0x5C, 0x09 },//B_PPG2_ChE_ON_AMBC_ADJ[7:0]
    { 0x6B, 0x09 },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x09 },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]
    { 0x6D, 0x09 },//B_PPG1_ChE_OFF_AMBC_ADJ[7:0]
    { 0x74, 0x09 },//B_PPG2_ChE_OFF_AMBC_ADJ[7:0] 
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x00 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#else    
    { 0x03, 0x1E },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#endif
    { 0x1B, 0x14 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x4F, 0x0C },//R_NoTouchDetection_Count_Th[4:0]
    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x70, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_E_EnH, R_AGC_DAC_TIA_E_EnH[1:0], R_AGC_PPG2_E_Sel, R_AGC_PPG1_E_Sel, R_PPG2_E_EnH, R_PPG1_E_EnH};
    { 0x68, 0x01 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH}
};    
#define PAH831X_REG_PPG_3_ODR (25)
static const uint8_t PAH831X_REG_PPG_3[][2] = {
     { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x01, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC1_CH_SEL[5:0], G1+G2
    { 0x04, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R
    { 0x07, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR
    { 0x17, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC2_CH_SEL[5:0], G1+G2
    { 0x1A, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R
    { 0x1D, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x36, 0x1A },//B_PPG1_ChA_TIA_CF_ADJ[6:0]
    { 0x3A, 0x1A },//B_PPG2_ChA_TIA_CF_ADJ[6:0]
    { 0x3E, 0x0C },//B_PPG1_ChB_TIA_CF_ADJ[6:0]
    { 0x42, 0x0C },//B_PPG2_ChB_TIA_CF_ADJ[6:0]
    { 0x46, 0x0C },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x0C },//B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                            
    { 0x37, 0x05 },//B_PPG1_ChA_TIA_RF_ADJ[3:0], 75k
    { 0x3B, 0x05 },//B_PPG2_ChA_TIA_RF_ADJ[3:0]. 75k
    { 0x3F, 0x07 },//B_PPG1_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x43, 0x07 },//B_PPG2_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x47, 0x07 },//B_PPG1_ChC_TIA_RF_ADJ[3:0], 150k
    { 0x4B, 0x07 },//B_PPG2_ChC_TIA_RF_ADJ[3:0], 150k                                                                                                                                                                                                                                                        
    { 0x35,  PD_1+PD_2+PD_3+PD_4/*0x0F*/  },//{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}
    { 0x39, 0x10 },//{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}
    { 0x3D, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}
    { 0x41, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}
    { 0x45, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x38, 0x1D },//B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    { 0x3C, 0x1D },//B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    { 0x40, 0x0F },//B_PPG1_ChB_ON_AMBC_ADJ[7:0]
    { 0x44, 0x0F },//B_PPG2_ChB_ON_AMBC_ADJ[7:0]
    { 0x48, 0x0F },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x0F },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                        
    { 0x69, 0x1D },//B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    { 0x70, 0x1D },//B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    { 0x6A, 0x0F },//B_PPG1_ChB_OFF_AMBC_ADJ[7:0]
    { 0x71, 0x0F },//B_PPG2_ChB_OFF_AMBC_ADJ[7:0]
    { 0x6B, 0x0F },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x0F },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                          
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x00 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#else    
    { 0x03, 0x1E },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#endif
    { 0x4F, 0x09 },//R_NoTouchDetection_Count_Th[4:0]
    { 0x1B, 0x11 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x50, 0x05 },//{1'b0, R_PPG_FIFO_Write_skip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
//    { 0x51, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_B_EnH, R_AGC_DAC_TIA_B_EnH[1:0], R_AGC_PPG2_B_Sel, R_AGC_PPG1_B_Sel, R_PPG2_B_EnH, R_PPG1_B_EnH};
//    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x68, 0x00 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH};
};
#define PAH831X_REG_PPG_4_ODR (25)
static const uint8_t PAH831X_REG_PPG_4[][2] = {
    { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x14, 0x10 },//RDB_FrameNum_C[6:0]
    { 0x6D, 0x10 },//RDB_FrameNum_E[6:0]    
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x07, LED_R/*0x02*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0]   R
    { 0x0D, LED_IR/*0x01*/ },//B_PPG_ChE_LEDDAC1_CH_SEL[5:0],  IR
    { 0x1D, LED_R/*0x02*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0]   R
    { 0x23, LED_IR/*0x01*/ },//B_PPG_ChE_LEDDAC2_CH_SEL[5:0],  IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x46, 0x07 },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x07 },//B_PPG2_ChC_TIA_CF_ADJ[6:0]
    { 0x56, 0x07 },//B_PPG1_ChE_TIA_CF_ADJ[6:0]
    { 0x5A, 0x07 },//B_PPG2_ChE_TIA_CF_ADJ[6:0]
    { 0x47, 0x08 },//B_PPG1_ChC_TIA_RF_ADJ[3:0],250K
    { 0x4B, 0x08 },//B_PPG2_ChC_TIA_RF_ADJ[3:0],250K
    { 0x57, 0x08 },//B_PPG1_ChE_TIA_RF_ADJ[3:0],250K
    { 0x5B, 0x08 },//B_PPG2_ChE_TIA_RF_ADJ[3:0],250K                                                                                                                                                                                                                                                      
    { 0x45, PD_1/*0x04*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_4/*0x02*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x55, PD_1/*0x04*/ },//{B_PPG1_ChE_AMBC_INV_EnH, B_PPG1_ChE_AMBC_LSB_ADJ, B_PPG1_ChE_PD_CH_SEL[4:0]}
    { 0x59, PD_4/*0x02*/ },//{B_PPG2_ChE_AMBC_INV_EnH, B_PPG2_ChE_AMBC_LSB_ADJ, B_PPG2_ChE_PD_CH_SEL[4:0]}
    { 0x48, 0x09 },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x09 },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]
    { 0x58, 0x09 },//B_PPG1_ChE_ON_AMBC_ADJ[7:0]
    { 0x5C, 0x09 },//B_PPG2_ChE_ON_AMBC_ADJ[7:0]
    { 0x6B, 0x09 },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x09 },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]
    { 0x6D, 0x09 },//B_PPG1_ChE_OFF_AMBC_ADJ[7:0]
    { 0x74, 0x09 },//B_PPG2_ChE_OFF_AMBC_ADJ[7:0] 
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x00 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#else    
    { 0x03, 0x1E },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#endif
    { 0x1B, 0x14 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x4F, 0x0C },//R_NoTouchDetection_Count_Th[4:0]
    { 0x52, 0x15 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x70, 0x15 },//{1'b0, R_PPG_FIFO_Write_skip_E_EnH, R_AGC_DAC_TIA_E_EnH[1:0], R_AGC_PPG2_E_Sel, R_AGC_PPG1_E_Sel, R_PPG2_E_EnH, R_PPG1_E_EnH};
    { 0x68, 0x01 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH}
};
#define PAH831X_REG_PPG_5_ODR (50)
static const uint8_t PAH831X_REG_PPG_5[][2] = {
     { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x01, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC1_CH_SEL[5:0], G1+G2
    { 0x04, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R
    { 0x07, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR
    { 0x17, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC2_CH_SEL[5:0], G1+G2
    { 0x1A, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R
    { 0x1D, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x36, 0x1A },//B_PPG1_ChA_TIA_CF_ADJ[6:0]
    { 0x3A, 0x1A },//B_PPG2_ChA_TIA_CF_ADJ[6:0]
    { 0x3E, 0x0C },//B_PPG1_ChB_TIA_CF_ADJ[6:0]
    { 0x42, 0x0C },//B_PPG2_ChB_TIA_CF_ADJ[6:0]
    { 0x46, 0x0C },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x0C },//B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                            
    { 0x37, 0x05 },//B_PPG1_ChA_TIA_RF_ADJ[3:0], 75k
    { 0x3B, 0x05 },//B_PPG2_ChA_TIA_RF_ADJ[3:0]. 75k
    { 0x3F, 0x07 },//B_PPG1_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x43, 0x07 },//B_PPG2_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x47, 0x07 },//B_PPG1_ChC_TIA_RF_ADJ[3:0], 150k
    { 0x4B, 0x07 },//B_PPG2_ChC_TIA_RF_ADJ[3:0], 150k                                                                                                                                                                                                                                                        
    { 0x35,  PD_1+PD_2+PD_3+PD_4/*0x0F*/  },//{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}
    { 0x39, 0x10 },//{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}
    { 0x3D, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}
    { 0x41, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}
    { 0x45, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x38, 0x1D },//B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    { 0x3C, 0x1D },//B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    { 0x40, 0x0F },//B_PPG1_ChB_ON_AMBC_ADJ[7:0]
    { 0x44, 0x0F },//B_PPG2_ChB_ON_AMBC_ADJ[7:0]
    { 0x48, 0x0F },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x0F },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                        
    { 0x69, 0x1D },//B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    { 0x70, 0x1D },//B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    { 0x6A, 0x0F },//B_PPG1_ChB_OFF_AMBC_ADJ[7:0]
    { 0x71, 0x0F },//B_PPG2_ChB_OFF_AMBC_ADJ[7:0]
    { 0x6B, 0x0F },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x0F },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                          
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x80 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x02 },//Golden report period[15:8], 50Hz
#else    
    { 0x03, 0x8F },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x02 },//Golden report period[15:8], 50Hz
#endif
    { 0x4F, 0x09 },//R_NoTouchDetection_Count_Th[4:0]
    { 0x1B, 0x11 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x50, 0x05 },//{1'b0, R_PPG_FIFO_Write_s//50kip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
//    { 0x51, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_B_EnH, R_AGC_DAC_TIA_B_EnH[1:0], R_AGC_PPG2_B_Sel, R_AGC_PPG1_B_Sel, R_PPG2_B_EnH, R_PPG1_B_EnH};
//    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x68, 0x00 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH};
};
#define PAH831X_REG_PPG_6_ODR (100)
static const uint8_t PAH831X_REG_PPG_6[][2] = {
     { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x01, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC1_CH_SEL[5:0], G1+G2
    { 0x04, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R
    { 0x07, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR
    { 0x17, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC2_CH_SEL[5:0], G1+G2
    { 0x1A, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R
    { 0x1D, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x36, 0x1A },//B_PPG1_ChA_TIA_CF_ADJ[6:0]
    { 0x3A, 0x1A },//B_PPG2_ChA_TIA_CF_ADJ[6:0]
    { 0x3E, 0x0C },//B_PPG1_ChB_TIA_CF_ADJ[6:0]
    { 0x42, 0x0C },//B_PPG2_ChB_TIA_CF_ADJ[6:0]
    { 0x46, 0x0C },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x0C },//B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                            
    { 0x37, 0x05 },//B_PPG1_ChA_TIA_RF_ADJ[3:0], 75k
    { 0x3B, 0x05 },//B_PPG2_ChA_TIA_RF_ADJ[3:0]. 75k
    { 0x3F, 0x07 },//B_PPG1_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x43, 0x07 },//B_PPG2_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x47, 0x07 },//B_PPG1_ChC_TIA_RF_ADJ[3:0], 150k
    { 0x4B, 0x07 },//B_PPG2_ChC_TIA_RF_ADJ[3:0], 150k                                                                                                                                                                                                                                                        
    { 0x35,  PD_1+PD_2+PD_3+PD_4/*0x0F*/  },//{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}
    { 0x39, 0x10 },//{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}
    { 0x3D, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}
    { 0x41, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}
    { 0x45, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x38, 0x1D },//B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    { 0x3C, 0x1D },//B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    { 0x40, 0x0F },//B_PPG1_ChB_ON_AMBC_ADJ[7:0]
    { 0x44, 0x0F },//B_PPG2_ChB_ON_AMBC_ADJ[7:0]
    { 0x48, 0x0F },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x0F },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                        
    { 0x69, 0x1D },//B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    { 0x70, 0x1D },//B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    { 0x6A, 0x0F },//B_PPG1_ChB_OFF_AMBC_ADJ[7:0]
    { 0x71, 0x0F },//B_PPG2_ChB_OFF_AMBC_ADJ[7:0]
    { 0x6B, 0x0F },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x0F },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                          
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x00 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x05 },//Golden report period[15:8], 25Hz
#else    
    { 0x03, 0x40 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x01 },//Golden report period[15:8], 100Hz
#endif
    { 0x4F, 0x09 },//R_NoTouchDetection_Count_Th[4:0]
    { 0x1B, 0x11 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x50, 0x05 },//{1'b0, R_PPG_FIFO_Write_skip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
//    { 0x51, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_B_EnH, R_AGC_DAC_TIA_B_EnH[1:0], R_AGC_PPG2_B_Sel, R_AGC_PPG1_B_Sel, R_PPG2_B_EnH, R_PPG1_B_EnH};
//    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x68, 0x00 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH};
};

#define PAH831X_REG_PPG_7_ODR (256)
static const uint8_t PAH831X_REG_PPG_7[][2] = {
     { 0x7F, 0x03 },//Bank3
    { 0x0B, 0x36 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B, 0x37 },//{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}                                                                                                                        
    { 0x7F, 0x04 },//Bank4   
    { 0x12, 0x81 },//{B_PPG_ChT_LEDDAC1_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC1_RGE[2:0], B_PPG_ChT_LEDDAC1_RGE_CAL[3:0]}                             
    { 0x28, 0x81 },//{B_PPG_ChT_LEDDAC2_IOUT_CAL_EnH, B_PPG_ChT_LEDDAC2_RGE[2:0], B_PPG_ChT_LEDDAC2_RGE_CAL[3:0]}   
    { 0x13, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR
    { 0x29, LED_IR/*0x01*/ },//B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR
    { 0x14, 0x20 },//B_PPG_ChT_LEDDAC1_CODE[7:0]
    { 0x2A, 0x20 },//B_PPG_ChT_LEDDAC2_CODE[7:0]
    { 0x7F, 0x00 },//Bank0    
    { 0x4B, 0x0C },//R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D, 0x06 },//R_TouchDetection_Th_Low[15:8]  1568
    { 0x7F, 0x04 },//Bank4                                                                                                                                                           
    { 0x01, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC1_CH_SEL[5:0], G1+G2
    { 0x04, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC1_CH_SEL[5:0], R
    { 0x07, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR
    { 0x17, LED_GREEN_1+LED_GREEN_2/*0x0C*/ },//B_PPG_ChA_LEDDAC2_CH_SEL[5:0], G1+G2
    { 0x1A, LED_R/*0x02*/ },//B_PPG_ChB_LEDDAC2_CH_SEL[5:0], R
    { 0x1D, LED_IR/*0x01*/ },//B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                             
    { 0x7F, 0x01 },//Bank1   
    { 0x65, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x0B, 0x0C },//(enable PPG/ECG BG/PMU block) 
    { 0x36, 0x1A },//B_PPG1_ChA_TIA_CF_ADJ[6:0]
    { 0x3A, 0x1A },//B_PPG2_ChA_TIA_CF_ADJ[6:0]
    { 0x3E, 0x0C },//B_PPG1_ChB_TIA_CF_ADJ[6:0]
    { 0x42, 0x0C },//B_PPG2_ChB_TIA_CF_ADJ[6:0]
    { 0x46, 0x0C },//B_PPG1_ChC_TIA_CF_ADJ[6:0]
    { 0x4A, 0x0C },//B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                            
    { 0x37, 0x05 },//B_PPG1_ChA_TIA_RF_ADJ[3:0], 75k
    { 0x3B, 0x05 },//B_PPG2_ChA_TIA_RF_ADJ[3:0]. 75k
    { 0x3F, 0x07 },//B_PPG1_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x43, 0x07 },//B_PPG2_ChB_TIA_RF_ADJ[3:0], 150k
    { 0x47, 0x07 },//B_PPG1_ChC_TIA_RF_ADJ[3:0], 150k
    { 0x4B, 0x07 },//B_PPG2_ChC_TIA_RF_ADJ[3:0], 150k                                                                                                                                                                                                                                                        
    { 0x35,  PD_1+PD_2+PD_3+PD_4/*0x0F*/  },//{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}
    { 0x39, 0x10 },//{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}
    { 0x3D, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}
    { 0x41, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}
    { 0x45, PD_1+PD_2/*0x0C*/ },//{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}
    { 0x49, PD_3+PD_4/*0x03*/ },//{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}
    { 0x38, 0x1D },//B_PPG1_ChA_ON_AMBC_ADJ[7:0]
    { 0x3C, 0x1D },//B_PPG2_ChA_ON_AMBC_ADJ[7:0]
    { 0x40, 0x0F },//B_PPG1_ChB_ON_AMBC_ADJ[7:0]
    { 0x44, 0x0F },//B_PPG2_ChB_ON_AMBC_ADJ[7:0]
    { 0x48, 0x0F },//B_PPG1_ChC_ON_AMBC_ADJ[7:0]
    { 0x4C, 0x0F },//B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                        
    { 0x69, 0x1D },//B_PPG1_ChA_OFF_AMBC_ADJ[7:0]
    { 0x70, 0x1D },//B_PPG2_ChA_OFF_AMBC_ADJ[7:0]
    { 0x6A, 0x0F },//B_PPG1_ChB_OFF_AMBC_ADJ[7:0]
    { 0x71, 0x0F },//B_PPG2_ChB_OFF_AMBC_ADJ[7:0]
    { 0x6B, 0x0F },//B_PPG1_ChC_OFF_AMBC_ADJ[7:0]
    { 0x72, 0x0F },//B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                          
    { 0x7F, 0x00 },//Bank0                                                                                                                                                                                                                                                                                     
    { 0x18, 0x7F },//{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03, 0x7D },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x00 },//Golden report period[15:8], 256Hz
#else    
    { 0x03, 0x80 },//Golden report period[7:0] (1T=31.25us)
    { 0x04, 0x00 },//Golden report period[15:8], 256Hz
#endif
    { 0x4F, 0x09 },//R_NoTouchDetection_Count_Th[4:0]
    { 0x1B, 0x11 },//{R_sinc_add_first, RDB_LOD_EnH, RDB_ECG_EnH, RDB_ChT_EnH, RDB_ChD_EnH, RDB_ChC_EnH, RDB_ChB_EnH, RDB_ChA_EnH}                       
    { 0x50, 0x05 },//{1'b0, R_PPG_FIFO_Write_skip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
//    { 0x51, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_B_EnH, R_AGC_DAC_TIA_B_EnH[1:0], R_AGC_PPG2_B_Sel, R_AGC_PPG1_B_Sel, R_PPG2_B_EnH, R_PPG1_B_EnH};
//    { 0x52, 0x17 },//{1'b0, R_PPG_FIFO_Write_skip_C_EnH, R_AGC_DAC_TIA_C_EnH[1:0], R_AGC_PPG2_C_Sel, R_AGC_PPG1_C_Sel, R_PPG2_C_EnH, R_PPG1_C_EnH};
    { 0x68, 0x00 },//{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH};
};
#define PAH831X_REG_PPG_8_ODR (50)
static const uint8_t PAH831X_REG_PPG_8[][2] = {
    { 0x7F ,0x03 }, //Bank3
};
#define PAH831X_REG_PPG_9_ODR (50)
static const uint8_t PAH831X_REG_PPG_9[][2] = {
    { 0x7F ,0x03 }, //Bank3
};
#define PAH831X_REG_PPG_10_ODR (50)
static const uint8_t PAH831X_REG_PPG_10[][2] = {
    { 0x7F ,0x03 }, //Bank3
};
#define PAH831X_REG_ECG_1_ODR (256)
static const uint8_t PAH831X_REG_ECG_1[][2] = {
    { 0x7F ,0x03 }, //Bank3
    { 0x0B ,0x36 }, //{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B , 0x37 }, //{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
    { 0x7F , 0x05 }, //Bank5                                                                                                                                                   
    { 0x02 , 0x69 }, //R_ChA_ADC_target[15:8],32768                                                                                                                            
    { 0x08 , 0x73 }, //R_ChA_ACC_lock_out_UB[15:8],53248                                                                                                                       
    { 0x0A , 0x50 }, //R_ChA_ACC_lock_out_LB[15:8],24576                                                                                                                       
    { 0x0E , 0x80 }, //R_ChB_ADC_target[15:8]                                                                                                                                  
    { 0x14 , 0xD0 }, //R_ChB_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x16 , 0x60 }, //R_ChB_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x1A , 0x80 }, //R_ChC_ADC_target[15:8]                                                                                                                                  
    { 0x20 , 0xD0 }, //R_ChC_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x22 , 0x60 }, //R_ChC_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x26 , 0x80 }, //R_ChD_ADC_target[15:8]                                                                                                                                  
    { 0x2C , 0xD0 }, //R_ChD_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x2E , 0x60 }, //R_ChD_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x7F , 0x04 }, //Bank4                                                                                                                                                   
    { 0x13 , LED_IR/*0x01*/ }, //B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR                                                                                                                                                          
    { 0x29 , LED_IR/*0x01*/ }, //B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR                                                                                                                                                          
    { 0x14 , 0x45 }, //B_PPG_ChT_LEDDAC1_CODE[7:0]                                                                                                                                                          
    { 0x2A , 0x45 }, //B_PPG_ChT_LEDDAC2_CODE[7:0]                                                                                                                                                          
    { 0x01 , LED_GREEN_1+LED_GREEN_2/*0x0C*/ }, //B_PPG_ChA_LEDDAC1_CH_SEL[5:0]  2G                                                                                                                       
    { 0x04 , LED_R/*0x02*/ }, //B_PPG_ChB_LEDDAC1_CH_SEL[5:0]  R                                                                                                                        
    { 0x07 , LED_IR/*0x01*/ }, //B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR                                                                                                                       
    { 0x0A , 0x00 }, //B_PPG_ChD_LEDDAC1_CH_SEL[5:0], none                                                                                                                     
    { 0x17 , LED_GREEN_1+LED_GREEN_2/*0x0C*/ }, //B_PPG_ChA_LEDDAC2_CH_SEL[5:0]  2G                                                                                                                       
    { 0x1A , LED_R/*0x02*/ }, //B_PPG_ChB_LEDDAC2_CH_SEL[5:0]  R                                                                                                                        
    { 0x1D , LED_IR/*0x01*/ }, //B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                       
    { 0x20 , 0x00 }, //B_PPG_ChD_LEDDAC2_CH_SEL[5:0], none                                                                                                                     
    { 0x34 , 0x01 }, //R_ChD_LED_dac1_max[7:0]                                                                                                                                 
    { 0x7F , 0x01 }, //Bank1   
    { 0x65 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x04 , 0x40 }, //{T_OSC_32K_RANGE[1:0], T_OSC_4M_EnL, T_PPG1_TIA_EnL, T_PPG1_AMBC_EnL, Dummy, T_PPG1_ADC_EnL, T_PPG2_TIA_EnL}                                            
    { 0x05 , 0x00 }, //{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}                                                                                                                                   
    { 0x36 , 0x00 }, //B_PPG1_ChA_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x3A , 0x00 }, //B_PPG2_ChA_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x3E , 0x05 }, //B_PPG1_ChB_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x42 , 0x05 }, //B_PPG2_ChB_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x46 , 0x05 }, //B_PPG1_ChC_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x4A , 0x05 }, //B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x4E , 0x0C }, //B_PPG1_ChD_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x52 , 0x0C }, //B_PPG2_ChD_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x37 , 0x0F }, //B_PPG1_ChA_TIA_RF_ADJ[3:0],2000k                                                                                                                         
    { 0x3B , 0x0F }, //B_PPG2_ChA_TIA_RF_ADJ[3:0],2000k                                                                                                                         
    { 0x3F , 0x09 }, //B_PPG1_ChB_TIA_RF_ADJ[3:0],350k                                                                                                                               
    { 0x43 , 0x09 }, //B_PPG2_ChB_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x47 , 0x09 }, //B_PPG1_ChC_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x4B , 0x09 }, //B_PPG2_ChC_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x4F , 0x07 }, //B_PPG1_ChD_TIA_RF_ADJ[3:0]                                                                                                                              
    { 0x53 , 0x07 }, //B_PPG2_ChD_TIA_RF_ADJ[3:0]                                                                                                                              
    { 0x35 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}                                                                           
    { 0x39 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}                                                                           
    { 0x3D , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}                                                                           
    { 0x41 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}                                                                           
    { 0x45 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}                                                                           
    { 0x49 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}                                                                           
    { 0x4D , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChD_AMBC_INV_EnH, B_PPG1_ChD_AMBC_LSB_ADJ, B_PPG1_ChD_PD_CH_SEL[4:0]}                                                                           
    { 0x51 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChD_AMBC_INV_EnH, B_PPG2_ChD_AMBC_LSB_ADJ, B_PPG2_ChD_PD_CH_SEL[4:0]}                                                                           
    { 0x38 , 0x01 }, //B_PPG1_ChA_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x3C , 0x01 }, //B_PPG2_ChA_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x40 , 0x05 }, //B_PPG1_ChB_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x44 , 0x05 }, //B_PPG2_ChB_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x48 , 0x05 }, //B_PPG1_ChC_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x4C , 0x05 }, //B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x50 , 0x0F }, //B_PPG1_ChD_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x54 , 0x0F }, //B_PPG2_ChD_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x69 , 0x01 }, //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x70 , 0x01 }, //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6A , 0x05 }, //B_PPG1_ChB_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x71 , 0x05 }, //B_PPG2_ChB_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6B , 0x05 }, //B_PPG1_ChC_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x72 , 0x05 }, //B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6C , 0x0F }, //B_PPG1_ChD_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x73 , 0x0F }, //B_PPG2_ChD_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x7F , 0x00 }, //Bank0                                                                                                                                                   
    { 0x15 , 0x01 }, //RDB_FrameNum_D[6:0]                                                                                                                                     
    { 0x18 , 0x77 }, //{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
    { 0x4B , 0x0C }, //R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D , 0x06 }, //R_TouchDetection_Th_Low[15:8]
    { 0x4F , 0x0C }, //R_NoTouchDetection_Count_Th[4:0] 1568
    { 0x7F , 0x00 }, //Bank0
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03 , 0x7D }, //Golden report period[7:0] (1T=31.25us)(256Hz)
    { 0x04 , 0x00 }, 
#else    
    { 0x03 , 0x80 }, //Golden report period[7:0] (1T=31.25us)(256Hz)
    { 0x04 , 0x00 }, //{Bit[7:0](Golden report period[15:8])}
#endif    
    { 0x27 , 0x20 }, //RDB_FrameNum_ECG[7:0]
    { 0x4F , 0x04 }, //R_NoTouchDetection_Count_Th[4:0]
    { 0x24 , 0x08 }, //RDB_ChT_report_divider[7:0]
    { 0x2E , 0x03 }, //{fp_lpf_mask_cnt[7:4], Reserved[3], fp_lpf_sel[2:1](0:128/1:256/2:512/3:1024Hz), fp_lpf_enh[0]}
    { 0x1B , 0x70 }, //{Reserved[7], RDB_LOD_EnH[6], RDB_ECG_EnH[5], RDB_ChT_EnH[4], RDB_ChD_EnH[3], RDB_ChC_EnH[2], RDB_ChB_EnH[1], RDB_ChA_EnH[0]}
    { 0x68 , 0x00 }, //{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH}; 
    { 0x7F , 0x01 }, //Bank1
    { 0x05 , 0x80 }, //{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}
    { 0x06 , 0x02 }, //{T_ECG_FE_LOD_GATE_INACHOP_EnH, T_ECG_FE_I_GATED_INA_EnH, T_ECG_PGA_TEST_EnH, T_ECG_FE_LOD_RLDCMP_EnL, T_ECG_FE_VCMBUF_EnL, T_ECG_FE_INA_HPF_SHORT, T_ECG_POLAR_FLIP_EnH, Dummy}
    { 0x0B , 0x00 }, //(enable PPG and ECG) 
    { 0x0D , 0xF2 }, //{B_PPG_LEDDAC2_PWRSV_SEL_EnH, B_PPG_LEDDAC1_PWRSV_SEL_EnH, B_ECG_FE_INA_PWRSV_SEL_EnH, B_ECG_ADC_PWRSV_SEL_EnH, B_ECG_FE_LOD_CMP_PWRSV_SEL_EnH, B_ECG_FE_LOD_I_PWRSV_SEL_EnH, B_ECG_FE_RLD_PWRSV_SEL_EnH, B_ECG_FE_LOD_RLDCMP_PWRSV_SEL_EnH} 
    { 0x0F , 0x0E }, //{B_ECG_VCMBUF_OFF[3:0], B_ECG_FE_VCMBUF_PWRSV_SEL_EnH, B_ECG_FE_PGA_PWRSV_SEL_EnH, B_ECG_FE_BUF_PWRSV_SEL_EnH, B_ECG_FE_INA_LPF_FAST_SEL_EnH}
    { 0x26 , 0x07 }, //{T_ECG_RF_PGA_ADJ[2:0], Dummy, T_ECG_PGA_LPF_1M_EN, T_ECG_FE_RLD2VCMBUF_EnH, T_ECG_FE_INA_GAIN[1:0]} 
    { 0x7E , 0x02 }, //{Dummy[4:0], B_ECG_FAST_RECOVERY_MODE, B_FAST_RECOVERY_EN, TS_ECG_FAST_RECOVERY_EnH} 

};       
 #define PAH831X_REG_ECG_2_ODR (300)
static const uint8_t PAH831X_REG_ECG_2[][2] = {
    { 0x7F ,0x03 }, //Bank3
    { 0x0B ,0x36 }, //{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B , 0x37 }, //{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
    { 0x7F , 0x05 }, //Bank5                                                                                                                                                   
    { 0x02 , 0x69 }, //R_ChA_ADC_target[15:8],32768                                                                                                                            
    { 0x08 , 0x73 }, //R_ChA_ACC_lock_out_UB[15:8],53248                                                                                                                       
    { 0x0A , 0x50 }, //R_ChA_ACC_lock_out_LB[15:8],24576                                                                                                                       
    { 0x0E , 0x80 }, //R_ChB_ADC_target[15:8]                                                                                                                                  
    { 0x14 , 0xD0 }, //R_ChB_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x16 , 0x60 }, //R_ChB_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x1A , 0x80 }, //R_ChC_ADC_target[15:8]                                                                                                                                  
    { 0x20 , 0xD0 }, //R_ChC_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x22 , 0x60 }, //R_ChC_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x26 , 0x80 }, //R_ChD_ADC_target[15:8]                                                                                                                                  
    { 0x2C , 0xD0 }, //R_ChD_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x2E , 0x60 }, //R_ChD_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x7F , 0x04 }, //Bank4                                                                                                                                                   
    { 0x13 , 0x00/*0x01*/ }, //B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR                                                                                                                                                          
    { 0x29 , 0x00/*0x01*/ }, //B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR                                                                                                                                                          
    { 0x14 , 0x45 }, //B_PPG_ChT_LEDDAC1_CODE[7:0]                                                                                                                                                          
    { 0x2A , 0x45 }, //B_PPG_ChT_LEDDAC2_CODE[7:0]                                                                                                                                                          
    { 0x01 , LED_GREEN_1/*0x0C*/ }, //B_PPG_ChA_LEDDAC1_CH_SEL[5:0]  2G                                                                                                                       
    { 0x04 , 0x00/*0x02*/ }, //B_PPG_ChB_LEDDAC1_CH_SEL[5:0]  R                                                                                                                        
    { 0x07 , 0x00/*0x01*/ }, //B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR                                                                                                                       
    { 0x0A , 0x00 }, //B_PPG_ChD_LEDDAC1_CH_SEL[5:0], none                                                                                                                     
    { 0x17 , LED_GREEN_1/*0x0C*/ }, //B_PPG_ChA_LEDDAC2_CH_SEL[5:0]  2G                                                                                                                       
    { 0x1A , 0x00/*0x02*/ }, //B_PPG_ChB_LEDDAC2_CH_SEL[5:0]  R                                                                                                                        
    { 0x1D , 0x00/*0x01*/ }, //B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                       
    { 0x20 , 0x00 }, //B_PPG_ChD_LEDDAC2_CH_SEL[5:0], none                                                                                                                     
    { 0x34 , 0x01 }, //R_ChD_LED_dac1_max[7:0]                                                                                                                                 
    { 0x7F , 0x01 }, //Bank1   
    { 0x65 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x04 , 0x40 }, //{T_OSC_32K_RANGE[1:0], T_OSC_4M_EnL, T_PPG1_TIA_EnL, T_PPG1_AMBC_EnL, Dummy, T_PPG1_ADC_EnL, T_PPG2_TIA_EnL}                                            
    { 0x05 , 0x00 }, //{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}                                                                                                                                   
    { 0x36 , 0x0C }, //B_PPG1_ChA_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x3A , 0x0C }, //B_PPG2_ChA_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x3E , 0x05 }, //B_PPG1_ChB_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x42 , 0x05 }, //B_PPG2_ChB_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x46 , 0x05 }, //B_PPG1_ChC_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x4A , 0x05 }, //B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x4E , 0x0C }, //B_PPG1_ChD_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x52 , 0x0C }, //B_PPG2_ChD_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x37 , 0x07 }, //B_PPG1_ChA_TIA_RF_ADJ[3:0],150k                                                                                                                         
    { 0x3B , 0x07 }, //B_PPG2_ChA_TIA_RF_ADJ[3:0],150k                                                                                                                         
    { 0x3F , 0x09 }, //B_PPG1_ChB_TIA_RF_ADJ[3:0],350k                                                                                                                               
    { 0x43 , 0x09 }, //B_PPG2_ChB_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x47 , 0x09 }, //B_PPG1_ChC_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x4B , 0x09 }, //B_PPG2_ChC_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x4F , 0x07 }, //B_PPG1_ChD_TIA_RF_ADJ[3:0]                                                                                                                              
    { 0x53 , 0x07 }, //B_PPG2_ChD_TIA_RF_ADJ[3:0]                                                                                                                              
    { 0x35 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}                                                                           
    { 0x39 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}                                                                           
    { 0x3D , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}                                                                           
    { 0x41 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}                                                                           
    { 0x45 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}                                                                           
    { 0x49 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}                                                                           
    { 0x4D , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChD_AMBC_INV_EnH, B_PPG1_ChD_AMBC_LSB_ADJ, B_PPG1_ChD_PD_CH_SEL[4:0]}                                                                           
    { 0x51 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChD_AMBC_INV_EnH, B_PPG2_ChD_AMBC_LSB_ADJ, B_PPG2_ChD_PD_CH_SEL[4:0]}                                                                           
    { 0x38 , 0x0F }, //B_PPG1_ChA_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x3C , 0x0F }, //B_PPG2_ChA_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x40 , 0x05 }, //B_PPG1_ChB_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x44 , 0x05 }, //B_PPG2_ChB_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x48 , 0x05 }, //B_PPG1_ChC_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x4C , 0x05 }, //B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x50 , 0x0F }, //B_PPG1_ChD_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x54 , 0x0F }, //B_PPG2_ChD_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x69 , 0x0F }, //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x70 , 0x0F }, //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6A , 0x05 }, //B_PPG1_ChB_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x71 , 0x05 }, //B_PPG2_ChB_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6B , 0x05 }, //B_PPG1_ChC_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x72 , 0x05 }, //B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6C , 0x0F }, //B_PPG1_ChD_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x73 , 0x0F }, //B_PPG2_ChD_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x7F , 0x00 }, //Bank0                                                                                                                                                   
    { 0x15 , 0x01 }, //RDB_FrameNum_D[6:0]                                                                                                                                     
    { 0x18 , 0x7F }, //{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
    { 0x4B , 0x0C }, //R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D , 0x06 }, //R_TouchDetection_Th_Low[15:8]
    { 0x4F , 0x0C }, //R_NoTouchDetection_Count_Th[4:0] 1568
    { 0x7F , 0x00 }, //Bank0
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03 , 0x7D }, //Golden report period[7:0] (1T=31.25us)(256Hz)
    { 0x04 , 0x00 }, 
#else    
    { 0x03 , 0x80 }, //Golden report period[7:0] (1T=31.25us)(256Hz)
    { 0x04 , 0x00 }, //{Bit[7:0](Golden report period[15:8])}
#endif    
    { 0x27 , 0x20 }, //RDB_FrameNum_ECG[7:0]
    { 0x4F , 0x04 }, //R_NoTouchDetection_Count_Th[4:0]
    { 0x24 , 0x08 }, //RDB_ChT_report_divider[7:0]
    { 0x2E , 0x03 }, //{fp_lpf_mask_cnt[7:4], Reserved[3], fp_lpf_sel[2:1](0:128/1:256/2:512/3:1024Hz), fp_lpf_enh[0]}
    { 0x1B , 0x21 }, //{Reserved[7], RDB_LOD_EnH[6], RDB_ECG_EnH[5], RDB_ChT_EnH[4], RDB_ChD_EnH[3], RDB_ChC_EnH[2], RDB_ChB_EnH[1], RDB_ChA_EnH[0]}
    { 0x50 , 0x05 },//{1'b0, R_PPG_FIFO_Write_skip_A_EnH, R_AGC_DAC_TIA_A_EnH[1:0], R_AGC_PPG2_A_Sel, R_AGC_PPG1_A_Sel, R_PPG2_A_EnH, R_PPG1_A_EnH};
    { 0x68 , 0x00 }, //{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH}; 
    { 0x7F , 0x01 }, //Bank1
    { 0x05 , 0x80 }, //{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}
    { 0x06 , 0x02 }, //{T_ECG_FE_LOD_GATE_INACHOP_EnH, T_ECG_FE_I_GATED_INA_EnH, T_ECG_PGA_TEST_EnH, T_ECG_FE_LOD_RLDCMP_EnL, T_ECG_FE_VCMBUF_EnL, T_ECG_FE_INA_HPF_SHORT, T_ECG_POLAR_FLIP_EnH, Dummy}
    { 0x0B , 0x00 }, //(enable PPG and ECG) 
    { 0x0D , 0xF2 }, //{B_PPG_LEDDAC2_PWRSV_SEL_EnH, B_PPG_LEDDAC1_PWRSV_SEL_EnH, B_ECG_FE_INA_PWRSV_SEL_EnH, B_ECG_ADC_PWRSV_SEL_EnH, B_ECG_FE_LOD_CMP_PWRSV_SEL_EnH, B_ECG_FE_LOD_I_PWRSV_SEL_EnH, B_ECG_FE_RLD_PWRSV_SEL_EnH, B_ECG_FE_LOD_RLDCMP_PWRSV_SEL_EnH} 
    { 0x0F , 0x0E }, //{B_ECG_VCMBUF_OFF[3:0], B_ECG_FE_VCMBUF_PWRSV_SEL_EnH, B_ECG_FE_PGA_PWRSV_SEL_EnH, B_ECG_FE_BUF_PWRSV_SEL_EnH, B_ECG_FE_INA_LPF_FAST_SEL_EnH}
    { 0x26 , 0x07 }, //{T_ECG_RF_PGA_ADJ[2:0], Dummy, T_ECG_PGA_LPF_1M_EN, T_ECG_FE_RLD2VCMBUF_EnH, T_ECG_FE_INA_GAIN[1:0]} 
    { 0x7E , 0x02 }, //{Dummy[4:0], B_ECG_FAST_RECOVERY_MODE, B_FAST_RECOVERY_EN, TS_ECG_FAST_RECOVERY_EnH} 
};
#define PAH831X_REG_ECG_3_ODR (256)
static const uint8_t PAH831X_REG_ECG_3[][2] = {
    { 0x7F ,0x03 }, //Bank3
    { 0x0B ,0x36 }, //{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
#ifndef Ext_LPO_CLK_FROM_GPIO2   
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
   // { 0x59, 0x08 }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x52 , 0x01 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}  
#else
    { 0x59 , 0x0C }, //{Dummy[2:0], R_GPIO_1, R_GPIO_1_IEB, R_GPIO_1_OEB, R_GPIO_1_PULLL_EnH, R_GPIO_1_PULLH_EnH}
    { 0x5B , 0x08 }, //{Dummy[2:0], R_GPIO_3, R_GPIO_3_IEB, R_GPIO_3_OEB, R_GPIO_3_PULLL_EnH, R_GPIO_3_PULLH_EnH}
    { 0x52 , 0x00 }, //{Dummy[2:0], R_GPIO_2_Open_Drain_EnH, R_GPIO_1_Open_Drain_EnH, R_GPIO_DRV[1:0], R_GPIO_18V_EnL}
    { 0x5A , 0x04 }, //{Dummy[2:0], R_GPIO_2, R_GPIO_2_IEB, R_GPIO_2_OEB, R_GPIO_2_PULLL_EnH, R_GPIO_2_PULLH_EnH}
    { 0x54 , 0x14 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
    { 0x54 , 0x16 }, //{Dummy[3:0], R_Ext_CLK_Sel, R_Ext_32K_CLK_Sel, R_Ext_32K_CLK, R_Ext_CLK}
#endif
    { 0x0B , 0x37 }, //{Dummy[1:0], B_PPG1_AMBC_PWRSV_SEL_EnH, B_PPG2_AMBC_PWRSV_SEL_EnH, Dummy, B_BG_PWRSV_SEL_EnH, B_PMU_V2I_PWRSV_SEL_EnH, B_OSC_4M_PWRSV_SEL_EnH}
    { 0x7F , 0x05 }, //Bank5                                                                                                                                                   
    { 0x02 , 0x69 }, //R_ChA_ADC_target[15:8],32768                                                                                                                            
    { 0x08 , 0x73 }, //R_ChA_ACC_lock_out_UB[15:8],53248                                                                                                                       
    { 0x0A , 0x50 }, //R_ChA_ACC_lock_out_LB[15:8],24576                                                                                                                       
    { 0x0E , 0x80 }, //R_ChB_ADC_target[15:8]                                                                                                                                  
    { 0x14 , 0xD0 }, //R_ChB_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x16 , 0x60 }, //R_ChB_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x1A , 0x80 }, //R_ChC_ADC_target[15:8]                                                                                                                                  
    { 0x20 , 0xD0 }, //R_ChC_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x22 , 0x60 }, //R_ChC_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x26 , 0x80 }, //R_ChD_ADC_target[15:8]                                                                                                                                  
    { 0x2C , 0xD0 }, //R_ChD_ACC_lock_out_UB[15:8]                                                                                                                             
    { 0x2E , 0x60 }, //R_ChD_ACC_lock_out_LB[15:8]                                                                                                                             
    { 0x7F , 0x04 }, //Bank4                                                                                                                                                   
    { 0x13 , LED_IR/*0x01*/ }, //B_PPG_ChT_LEDDAC1_CH_SEL[5:0], IR                                                                                                                                                          
    { 0x29 , LED_IR/*0x01*/ }, //B_PPG_ChT_LEDDAC2_CH_SEL[5:0], IR                                                                                                                                                          
    { 0x14 , 0x45 }, //B_PPG_ChT_LEDDAC1_CODE[7:0]                                                                                                                                                          
    { 0x2A , 0x45 }, //B_PPG_ChT_LEDDAC2_CODE[7:0]                                                                                                                                                          
    { 0x01 , LED_GREEN_1+LED_GREEN_2/*0x0C*/ }, //B_PPG_ChA_LEDDAC1_CH_SEL[5:0]  2G                                                                                                                       
    { 0x04 , LED_R/*0x02*/ }, //B_PPG_ChB_LEDDAC1_CH_SEL[5:0]  R                                                                                                                        
    { 0x07 , LED_IR/*0x01*/ }, //B_PPG_ChC_LEDDAC1_CH_SEL[5:0], IR                                                                                                                       
    { 0x0A , 0x00 }, //B_PPG_ChD_LEDDAC1_CH_SEL[5:0], none                                                                                                                     
    { 0x17 , LED_GREEN_1+LED_GREEN_2/*0x0C*/ }, //B_PPG_ChA_LEDDAC2_CH_SEL[5:0]  2G                                                                                                                       
    { 0x1A , LED_R/*0x02*/ }, //B_PPG_ChB_LEDDAC2_CH_SEL[5:0]  R                                                                                                                        
    { 0x1D , LED_IR/*0x01*/ }, //B_PPG_ChC_LEDDAC2_CH_SEL[5:0], IR                                                                                                                       
    { 0x20 , 0x00 }, //B_PPG_ChD_LEDDAC2_CH_SEL[5:0], none                                                                                                                     
    { 0x34 , 0x01 }, //R_ChD_LED_dac1_max[7:0]                                                                                                                                 
    { 0x7F , 0x01 }, //Bank1   
    { 0x65 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChT_AMBC_INV_EnH, B_PPG1_ChT_AMBC_LSB_ADJ, B_PPG1_ChT_PD_CH_SEL[4:0]}                                                                                                                                                          
    { 0x04 , 0x40 }, //{T_OSC_32K_RANGE[1:0], T_OSC_4M_EnL, T_PPG1_TIA_EnL, T_PPG1_AMBC_EnL, Dummy, T_PPG1_ADC_EnL, T_PPG2_TIA_EnL}                                            
    { 0x05 , 0x00 }, //{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}                                                                                                                                   
    { 0x36 , 0x00 }, //B_PPG1_ChA_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x3A , 0x00 }, //B_PPG2_ChA_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x3E , 0x05 }, //B_PPG1_ChB_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x42 , 0x05 }, //B_PPG2_ChB_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x46 , 0x05 }, //B_PPG1_ChC_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x4A , 0x05 }, //B_PPG2_ChC_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x4E , 0x0C }, //B_PPG1_ChD_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x52 , 0x0C }, //B_PPG2_ChD_TIA_CF_ADJ[6:0]                                                                                                                              
    { 0x37 , 0x0F }, //B_PPG1_ChA_TIA_RF_ADJ[3:0],2000k                                                                                                                         
    { 0x3B , 0x0F }, //B_PPG2_ChA_TIA_RF_ADJ[3:0],2000k                                                                                                                         
    { 0x3F , 0x09 }, //B_PPG1_ChB_TIA_RF_ADJ[3:0],350k                                                                                                                               
    { 0x43 , 0x09 }, //B_PPG2_ChB_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x47 , 0x09 }, //B_PPG1_ChC_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x4B , 0x09 }, //B_PPG2_ChC_TIA_RF_ADJ[3:0],350k                                                                                                                                
    { 0x4F , 0x07 }, //B_PPG1_ChD_TIA_RF_ADJ[3:0]                                                                                                                              
    { 0x53 , 0x07 }, //B_PPG2_ChD_TIA_RF_ADJ[3:0]                                                                                                                              
    { 0x35 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChA_AMBC_INV_EnH, B_PPG1_ChA_AMBC_LSB_ADJ, B_PPG1_ChA_PD_CH_SEL[4:0]}                                                                           
    { 0x39 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChA_AMBC_INV_EnH, B_PPG2_ChA_AMBC_LSB_ADJ, B_PPG2_ChA_PD_CH_SEL[4:0]}                                                                           
    { 0x3D , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChB_AMBC_INV_EnH, B_PPG1_ChB_AMBC_LSB_ADJ, B_PPG1_ChB_PD_CH_SEL[4:0]}                                                                           
    { 0x41 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChB_AMBC_INV_EnH, B_PPG2_ChB_AMBC_LSB_ADJ, B_PPG2_ChB_PD_CH_SEL[4:0]}                                                                           
    { 0x45 , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChC_AMBC_INV_EnH, B_PPG1_ChC_AMBC_LSB_ADJ, B_PPG1_ChC_PD_CH_SEL[4:0]}                                                                           
    { 0x49 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChC_AMBC_INV_EnH, B_PPG2_ChC_AMBC_LSB_ADJ, B_PPG2_ChC_PD_CH_SEL[4:0]}                                                                           
    { 0x4D , PD_1+PD_3/*0x05*/ }, //{B_PPG1_ChD_AMBC_INV_EnH, B_PPG1_ChD_AMBC_LSB_ADJ, B_PPG1_ChD_PD_CH_SEL[4:0]}                                                                           
    { 0x51 , PD_2+PD_4/*0x0A*/ }, //{B_PPG2_ChD_AMBC_INV_EnH, B_PPG2_ChD_AMBC_LSB_ADJ, B_PPG2_ChD_PD_CH_SEL[4:0]}                                                                           
    { 0x38 , 0x01 }, //B_PPG1_ChA_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x3C , 0x01 }, //B_PPG2_ChA_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x40 , 0x05 }, //B_PPG1_ChB_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x44 , 0x05 }, //B_PPG2_ChB_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x48 , 0x05 }, //B_PPG1_ChC_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x4C , 0x05 }, //B_PPG2_ChC_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x50 , 0x0F }, //B_PPG1_ChD_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x54 , 0x0F }, //B_PPG2_ChD_ON_AMBC_ADJ[7:0]                                                                                                                             
    { 0x69 , 0x01 }, //B_PPG1_ChA_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x70 , 0x01 }, //B_PPG2_ChA_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6A , 0x05 }, //B_PPG1_ChB_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x71 , 0x05 }, //B_PPG2_ChB_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6B , 0x05 }, //B_PPG1_ChC_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x72 , 0x05 }, //B_PPG2_ChC_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x6C , 0x0F }, //B_PPG1_ChD_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x73 , 0x0F }, //B_PPG2_ChD_OFF_AMBC_ADJ[7:0]                                                                                                                            
    { 0x7F , 0x00 }, //Bank0                                                                                                                                                   
    { 0x15 , 0x01 }, //RDB_FrameNum_D[6:0]                                                                                                                                     
    { 0x18 , 0x77 }, //{RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_T_EnH, RDB_OffOnOff_F_EnH, RDB_OffOnOff_E_EnH, RDB_OffOnOff_D_EnH, RDB_OffOnOff_C_EnH, RDB_OffOnOff_B_EnH, RDB_OffOnOff_A_EnH}                                                                                                                                    
    { 0x4B , 0x0C }, //R_TouchDetection_Th_Hi[15:8]   3168
    { 0x4D , 0x06 }, //R_TouchDetection_Th_Low[15:8]
    { 0x4F , 0x0C }, //R_NoTouchDetection_Count_Th[4:0] 1568
    { 0x7F , 0x00 }, //Bank0
#ifndef Ext_LPO_CLK_FROM_GPIO2 
    { 0x03 , 0x7D }, //Golden report period[7:0] (1T=31.25us)(256Hz)
    { 0x04 , 0x00 }, 
#else    
    { 0x03 , 0x80 }, //Golden report period[7:0] (1T=31.25us)(256Hz)
    { 0x04 , 0x00 }, //{Bit[7:0](Golden report period[15:8])}
#endif    
    { 0x27 , 0x20 }, //RDB_FrameNum_ECG[7:0]
    { 0x4F , 0x04 }, //R_NoTouchDetection_Count_Th[4:0]
    { 0x24 , 0x08 }, //RDB_ChT_report_divider[7:0]
    { 0x2E , 0x00 }, //{fp_lpf_mask_cnt[7:4], Reserved[3], fp_lpf_sel[2:1](0:128/1:256/2:512/3:1024Hz), fp_lpf_enh[0]}
    { 0x1B , 0x20 }, //{Reserved[7], RDB_LOD_EnH[6], RDB_ECG_EnH[5], RDB_ChT_EnH[4], RDB_ChD_EnH[3], RDB_ChC_EnH[2], RDB_ChB_EnH[1], RDB_ChA_EnH[0]}
    { 0x68 , 0x00 }, //{Dummy[5:0], RDB_ChF_EnH, RDB_ChE_EnH}; 
    { 0x7F , 0x01 }, //Bank1
    { 0x05 , 0x80 }, //{T_PPG2_AMBC_EnL, T_PPG2_ADC_EnL, T_PPG_LEDDAC2_EnL, T_PPG_LEDDAC1_EnL, T_ECG_FE_INA_EnL, T_ECG_ADC_EnL, T_ECG_FE_LOD_CMP_EnL, T_ECG_FE_LOD_I_EnL}
    { 0x06 , 0x02 }, //{T_ECG_FE_LOD_GATE_INACHOP_EnH, T_ECG_FE_I_GATED_INA_EnH, T_ECG_PGA_TEST_EnH, T_ECG_FE_LOD_RLDCMP_EnL, T_ECG_FE_VCMBUF_EnL, T_ECG_FE_INA_HPF_SHORT, T_ECG_POLAR_FLIP_EnH, Dummy}
    { 0x0B , 0x00 }, //(enable PPG and ECG) 
    { 0x0D , 0xF2 }, //{B_PPG_LEDDAC2_PWRSV_SEL_EnH, B_PPG_LEDDAC1_PWRSV_SEL_EnH, B_ECG_FE_INA_PWRSV_SEL_EnH, B_ECG_ADC_PWRSV_SEL_EnH, B_ECG_FE_LOD_CMP_PWRSV_SEL_EnH, B_ECG_FE_LOD_I_PWRSV_SEL_EnH, B_ECG_FE_RLD_PWRSV_SEL_EnH, B_ECG_FE_LOD_RLDCMP_PWRSV_SEL_EnH} 
    { 0x0F , 0x0E }, //{B_ECG_VCMBUF_OFF[3:0], B_ECG_FE_VCMBUF_PWRSV_SEL_EnH, B_ECG_FE_PGA_PWRSV_SEL_EnH, B_ECG_FE_BUF_PWRSV_SEL_EnH, B_ECG_FE_INA_LPF_FAST_SEL_EnH}
    { 0x26 , 0x07 }, //{T_ECG_RF_PGA_ADJ[2:0], Dummy, T_ECG_PGA_LPF_1M_EN, T_ECG_FE_RLD2VCMBUF_EnH, T_ECG_FE_INA_GAIN[1:0]} 
    { 0x7E , 0x02 }, //{Dummy[4:0], B_ECG_FAST_RECOVERY_MODE, B_FAST_RECOVERY_EN, TS_ECG_FAST_RECOVERY_EnH} 
};
#define PAH831X_REG_ECG_4_ODR (300)
static const uint8_t PAH831X_REG_ECG_4[][2] = {
    { 0x7F, 0x01 },//Bank1 
};
#define PAH831X_REG_ECG_5_ODR (300)
static const uint8_t PAH831X_REG_ECG_5[][2] = {
    { 0x7F, 0x01 },//Bank1 
};
         
#endif
