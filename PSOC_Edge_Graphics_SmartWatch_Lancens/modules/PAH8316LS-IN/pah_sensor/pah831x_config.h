#pragma once
/**
 * Copyright (c) 2022 PixArt Imaging Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - PixArt Imaging Inc.
 **/

//============================================================================
// Option
//============================================================================
#define PAH831X_ENABLE_PRINT (1)

#define PAH831X_DEFAULT_BATCH_PERIOD_MS (200)

#define REQ_BATCH_PERIOD (1000)

#define PAH831X_DEFAULT_BATCH_PERIOD_MS (200)

#define PPG_WATERMARK_HRV 25

#define PPG_WATERMARK_RR 25

#define PPG_WATERMARK_SS 25

#define PPG_WATERMARK_OSA 25

#define PPG_WATERMARK_RRI 100

//#define Ext_LPO_CLK_FROM_GPIO2
#ifdef Ext_LPO_CLK_FROM_GPIO2
    #define LPO_CLK_FREQ 32768.0f
#else
    #define LPO_CLK_FREQ 32000.0f
#endif
#define LED_DAC_CHECK_TIME 2000

//#define PPG_MODE_ONLY

#define PPG_IR_CH_NUM 0
#define ALG_GSENSOR_MODE 1

#define PPG_DATA_NORMALIZE
        
#define ENABLE_PAH831X_ECG_FUNCTION

//============================================================================
// DEMO
//============================================================================
        
/* (1) HRD mode*/
//#define demo_ppg_HRD_dri_en_831x
//#define demo_ppg_HRD_polling_en_831x
//#define demo_ppg_HRD_testpattern_en_831x
#define ENABLE_PXI_ALG_HRD

/****** (1) SHRD mode *****/
#define demo_ppg_SHRD_dri_en_831x
//#define demo_ppg_SHRD_polling_en_831x

#define ENABLE_PXI_ALG_SHRD

        
/* (2) SPO2 mode*/
//#define demo_ppg_SPO2_dri_en_831x
//#define demo_ppg_SPO2_polling_en_831x
//#define demo_ppg_SPO2_testpattern_en_831x
#define ENABLE_PXI_ALG_SPO2

//#define Optimize_SPO2_flow
#define PPG_BUF_MAX_SPO2 30
        
/* (3) HRV mode*/
//#define demo_ppg_HRV_dri_en_831x
//#define demo_ppg_HRV_polling_en_831x
//#define demo_HRV_testpattern_en      
#define ENABLE_PXI_ALG_HRV

/* (4) STRESS mode*/
//#define demo_ppg_STRESS_dri_en_831x
//#define demo_ppg_STRESS_polling_en_831x
#define ENABLE_PXI_ALG_STRESS

/* (5)  PPG RAW */
//#define demo_ppg_RAW_dri_en_831x
//#define demo_ppg_RAW_polling_en_831x

/* (11) Factory mode*/
//#define demo_factory_test_en_831x


//#define PAH8311_1LED_TYPE 
#define PAH8311_2LED_TYPE 


#define LED_CH_0 0x01
#define LED_CH_1 0x02
#define LED_CH_2 0x04
#define LED_CH_3 0x08
#define LED_CH_4 0x10
#define LED_CH_5 0x20

#define PD_CH_0 0x01
#define PD_CH_1 0x02
#define PD_CH_2 0x04
#define PD_CH_3 0x08

#ifdef PAH8311_1LED_TYPE

///////////////////////////
//------------1LED---------
//          PD_1
//          PD_2
//  LED_GREEN_1 LED_IR
//  LED_R       LED_GREEN_2
//          PD_3
//          PD_4
///////////////////////////////
//------------1LED---------
#define LED_GREEN_1 LED_CH_2
#define LED_GREEN_2 0x00
#define LED_IR      LED_CH_0
#define LED_R       LED_CH_1

#define PD_1  PD_CH_3//PD_CH_2
#define PD_2  PD_CH_0//PD_CH_3
#define PD_3  PD_CH_1//PD_CH_0
#define PD_4  PD_CH_2//PD_CH_1

#endif


#ifdef PAH8311_2LED_TYPE
//------------2LED---------
//    PD_1            PD_2
//  LED_GREEN_1    LED_IR1
//  LED_R1          LED_GREEN_1
//  LED_GREEN_2    LED_IR2
//  LED_R2          LED_GREEN_2
//    PD_3           PD_4
///////////////////////////////


//------------2LED---------
#define LED_GREEN_1 LED_CH_2
#define LED_GREEN_2 LED_CH_5
#define LED_IR1     LED_CH_0
#define LED_R1      LED_CH_1
#define LED_IR2     LED_CH_3
#define LED_R2      LED_CH_4

#define PD_1  PD_CH_2//PD_CH_3
#define PD_2  PD_CH_3//PD_CH_0
#define PD_3  PD_CH_1//PD_CH_2
#define PD_4  PD_CH_0//PD_CH_1


#endif

