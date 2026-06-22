/*******************************************************************************
* File Name        : app_state_manager.c
*
* Description      : This file implements functions to handle application state
*                    change, application state manager task, input activity 
*                    timer callback and PLL configuration.
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"

#include "main.h"
#include "app_state_manager.h"
#include "smartwatch_app.h"
#include "lsm6ds3tr_adapter.h"
#include "mmc5603nj.h"
#if ENABLE_PPG_SENSOR
#include "pah831x_drv.h"
#endif
#include "cy_gpio.h"
#include "lv_port_disp.h"
#include "mtb_ctp_cst820.h"
#include "ui.h"
// #include "lvgl_support.h"
#include "lv_draw_sw.h"
#include "lv_port_disp.h"
#include "lv_api_map_v8.h"

// #if defined(MTB_DISPLAY_CO5300)
#include "mtb_display_co5300.h"
// #elif defined(W4P3INCH_DISP)
// #include "mtb_disp_dsi_waveshare_4p3.h"
// #endif

#include "app_logger.h"
#include "log_control.h"
#include "rtos.h" /* 添加FreeRTOS头文件以使用TaskHandle_t */


#if ENABLE_MOTOR_VIBRATOR
#include "motor_vibrator.h" /* 电机震动模块 */
#endif

#if ENABLE_CORE_DATA_EXCHANGE_cm55
#include "core_data_exchange_cm55.h"
#include "power.h"
#endif

/* 添加UI屏幕创建函数的头文件 */
#include "screens/main_screens.h"
#include "screens/fall_screen.h"


/*******************************************************************************
* Macros
*******************************************************************************/
/* IHO frequency = 50 MHz */
#define DPLL_IHO_INPUT_FREQ_HZ           (50000000U)//内部晶振
/* ECO frequency = 17.2032 MHz */
#define DPLL_ECO_INPUT_FREQ_HZ           (17203200U)//外部晶振

/* DPLL LP frequency:
 * In HP mode  = 400 MHz
 * In LP mode  = 140 MHz
 * In ULP mode = 50 MHz
 */
//#define DPLL_LP_OUTPUT_FREQ_HP_HZ        (400000000U)
//#define DPLL_LP_OUTPUT_FREQ_LP_HZ        (140000000U)
#define DPLL_LP0_OUTPUT_FREQ_HP_HZ       (400000000U)
#define DPLL_LP1_OUTPUT_FREQ_HP_HZ       (300000000U)
#define DPLL_LP0_OUTPUT_FREQ_LP_HZ       (140000000U)
#define DPLL_LP1_OUTPUT_FREQ_LP_HZ       (110000000U)
#define DPLL_LP_OUTPUT_FREQ_ULP_HZ       (50000000U)
#if 0//这路时钟关闭了，好像用不上
/* DPLL HP frequency:
 * In HP mode  = 200 MHz (typical for CLK_HF0 in HP mode)
 * This is used as source for CLK_HF0 for CM33 in some configurations
 */
#define DPLL_HP_OUTPUT_FREQ_HP_HZ        (200000000U)
#define DPLL_HP_OUTPUT_FREQ_LP_HZ        (100000000U)
#define DPLL_HP_OUTPUT_FREQ_ULP_HZ       (50000000U)
#endif
#define DPLL_ENABLE_TIMEOUT_MS           (10000U)
#if ENABLE_LONG_TIME_TO_SLEEP_FUNCTION
#define SCREEN_TIMEOUT_MS                (3000000U)  // 3000秒超时，
#else
#define SCREEN_TIMEOUT_MS                (30000U)  // 30秒超时，与参考代码一致
#endif
/* Clock divider configurations for Debug UART per core frequency */
#define DEBUG_UART_DIVIDER_NUM           (1U)
//#define DEBUG_UART_HP_DIVIDER_VAL        (87U)

#if defined(W4P3INCH_DISP)
#define DEBOUNCE_TIME_MS                 (2U)
#define DEBUG_UART_LP_DIVIDER_VAL        (29U)
#elif defined(MTB_DISPLAY_CO5300)
#define DEBUG_UART_ULP_DIVIDER_VAL       (10U)
#endif /* W4P3INCH_DISP */

// #define UART_HP_DIV                      (87U)
// #define UART_LP_DIV                      (30U)
// #define UART_ULP_DIV                     (10U)
#define SET_VALUE                        (1U)
#define RESET_VALUE                      (0U)


/*******************************************************************************
* Macros
*******************************************************************************/
/* 从power switch完整搬过来的，用来参考它的功耗切换方式 */
/* Sleep test mode macros */
#define GPIO_INTERRUPT_PRIORITY       (7U)
#define PORT_INTR_MASK                (0x00000001UL << 8U)
#define MASKED_TRUE                   (1U)
#define USER_BTN_PRESS_DELAY_MS       (50U)
#define DPLL_ENABLE_TIMEOUT_MS        (10000U)
#define DPLL_INPUT_FREQ_HZ            (50000000U)  /* 50 MHz */
#define DPLL_HP_FINAL_FREQ_HZ         (400000000U) /* 400 MHz */
#define DPLL_LP_INITIAL_FREQ_HZ       (75000000U)  /* 75 MHz */
#define DPLL_LP_FINAL_FREQ_HZ         (140000000U) /* 140 MHz */
#define DPLL_ULP_INITIAL_FREQ_HZ      (41000000U)  /* 41 MHz */
#define DPLL_ULP_FINAL_FREQ_HZ        (50000000U)  /* 50 MHz */
#define UART_HP_DIV                   (62U)// HP模式下使用，保持1.613MHz时钟
#define UART_LP_DIV                   (22U)// LP模式下使用，接近1.613MHz时钟
#define UART_ULP_DIV                  (8U)// ULP模式下使用，接近1.613MHz时钟
#if 0
#define UART_HP_DIV                   (87U)
#define UART_LP_DIV                   (30U)
#define UART_ULP_DIV                  (10U)
#endif
#define CYBSP_SW1_ISR_MIN_GAP_MS      (500U)//sw1按键防抖


/*******************************************************************************
* Global Variables
*******************************************************************************/
/* Variable to track application state */
volatile application_states_t active_state = HIGH_PERFORMANCE_STATE;
/* Variable to track application state change */
volatile bool state_change_complete = false;
volatile bool is_no_response_touch = false;//不知道啥用
volatile bool gpu_enable = true;
#if defined(MTB_DISPLAY_CO5300)
TimerHandle_t input_inactivity_timer = NULL;
TimerHandle_t lp_to_ulp_timer = NULL;  // 新增定时器，用于LP模式10秒后进入ULP模式
volatile bool display_active_timeout = false;
#endif /* MTB_DISPLAY_CO5300 */
#if 0  /* display_is_on 暂时无用，如需使用请改为 #if 1 */
volatile bool display_is_on = false;
#endif
#if defined(POWER_MODE_HP_SCREEN_OFF)
volatile bool screen_off_only = false;  /* HP_SCREEN_OFF模式：仅屏幕关闭标志 */
#else
volatile bool screen_off_only = false;  /* 保留变量定义供 turn_off_screen() 等通用接口使用 */
#endif /* POWER_MODE_HP_SCREEN_OFF */
 extern lv_indev_t* indev_touchpad;   
/*******************************************************************************
* Function Name: dpll_lp0_set_freq
********************************************************************************
* Summary:
*  Configure and update LP-DPLL0 (Low Power DPLL0) frequency.
*
* Parameters:
*  freq: Output frequency
*
* Return:
*  void
*
*******************************************************************************/
void dpll_lp0_set_freq(uint32_t freq)
{
    cy_stc_pll_config_t dpll_lp;

    #if ENABLE_CLOCK_MODE
    dpll_lp.inputFreq  = DPLL_ECO_INPUT_FREQ_HZ;//外部时钟
    #else
    dpll_lp.inputFreq  = DPLL_IHO_INPUT_FREQ_HZ;//内部时钟
    #endif
    dpll_lp.outputMode = CY_SYSCLK_FLLPLL_OUTPUT_AUTO;
    dpll_lp.outputFreq = freq;

    Cy_SysClk_PllDisable(SRSS_DPLL_LP_0_PATH_NUM);

    if (CY_SYSCLK_SUCCESS !=
        Cy_SysClk_PllConfigure(SRSS_DPLL_LP_0_PATH_NUM, &dpll_lp))
    {
        CY_ASSERT(0);
    }

    if (CY_SYSCLK_SUCCESS !=
        Cy_SysClk_PllEnable(SRSS_DPLL_LP_0_PATH_NUM, DPLL_ENABLE_TIMEOUT_MS))
    {
        CY_ASSERT(0);
    }
}

/*******************************************************************************
* Function Name: dpll_lp1_set_freq
********************************************************************************
* Summary:
*  Configure and update LP-DPLL1 (Low Power DPLL1) frequency.
*
* Parameters:
*  freq: Output frequency
*
* Return:
*  void
*
*******************************************************************************/
void dpll_lp1_set_freq(uint32_t freq)
{
    cy_stc_pll_config_t dpll_lp1;

    #if ENABLE_CLOCK_MODE
    dpll_lp1.inputFreq  = DPLL_ECO_INPUT_FREQ_HZ;//外部时钟
    #else
    dpll_lp1.inputFreq  = DPLL_IHO_INPUT_FREQ_HZ;//内部时钟
    #endif
    dpll_lp1.outputMode = CY_SYSCLK_FLLPLL_OUTPUT_AUTO;
    dpll_lp1.outputFreq = freq;

    Cy_SysClk_PllDisable(SRSS_DPLL_LP_1_PATH_NUM);

    if (CY_SYSCLK_SUCCESS !=
        Cy_SysClk_PllConfigure(SRSS_DPLL_LP_1_PATH_NUM, &dpll_lp1))
    {
        CY_ASSERT(0);
    }

    if (CY_SYSCLK_SUCCESS !=
        Cy_SysClk_PllEnable(SRSS_DPLL_LP_1_PATH_NUM, DPLL_ENABLE_TIMEOUT_MS))
    {
        CY_ASSERT(0);
    }
}
#if 0//这路时钟关闭了，没用了
/*******************************************************************************
* Function Name: dpll_hp_set_freq
********************************************************************************
* Summary:
*  Configure and update HP-DPLL (High Performance DPLL) frequency.
*
* Parameters:
*  freq: Output frequency
*
* Return:
*  void
*
*******************************************************************************/
void dpll_hp_set_freq(uint32_t freq)
{
    cy_stc_pll_config_t dpll_hp;

    dpll_hp.inputFreq  = DPLL_IHO_INPUT_FREQ_HZ;  // HP DPLL typically uses IHO (Internal High-speed Oscillator) as input
    dpll_hp.outputMode = CY_SYSCLK_FLLPLL_OUTPUT_AUTO;
    dpll_hp.outputFreq = freq;

    // Use the correct path number for DPLL_HP_0, based on system configuration
    // From cycfg_clocks.c, we can see that HP DPLL is referenced as SRSS_DPLL_HP_0_PATH_NUM
    Cy_SysClk_PllDisable(SRSS_DPLL_HP_0_PATH_NUM);

    if (CY_SYSCLK_SUCCESS !=
        Cy_SysClk_PllConfigure(SRSS_DPLL_HP_0_PATH_NUM, &dpll_hp))
    {
        CY_ASSERT(0);
    }

    if (CY_SYSCLK_SUCCESS !=
        Cy_SysClk_PllEnable(SRSS_DPLL_HP_0_PATH_NUM, DPLL_ENABLE_TIMEOUT_MS))
    {
        CY_ASSERT(0);
    }
}
#endif
/******************************************************************************
* Function Name: handle_app_error
********************************************************************************
* Summary:
* Error handler for application - halts CPU in infinite loop on error
*
* Parameters:
* void
*
* Return:
* void
*
******************************************************************************/
static void handle_app_error(void)
{
    /* Disable all interrupts */
    __disable_irq();

    /* Infinite loop */
    while(1);
}
#if 1
/*****************************************************************************
 * Function Name: dpll_lp_set_freq
 ******************************************************************************
 * Summary:
 *  Configures the DPLL-LP (Low Power DPLL) frequency.
 *
 * Parameters:
 *  uint32_t frequency
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void dpll_lp_set_freq(uint32_t freq)
{
    /* Define a PLL configuration structure */
    cy_stc_pll_config_t dpll_lp;

    /* Set the input frequency of the PLL */
    dpll_lp.inputFreq = DPLL_IHO_INPUT_FREQ_HZ;

    /* Set the output mode of the PLL to auto */
    dpll_lp.outputMode = CY_SYSCLK_FLLPLL_OUTPUT_AUTO;

    /* Set the desired output frequency of the PLL */
    dpll_lp.outputFreq = freq;

    /* Disable the DPLL */
    Cy_SysClk_PllDisable(SRSS_DPLL_LP_0_PATH_NUM);

    /* Configure the DPLL with the specified settings */
    if (CY_SYSCLK_SUCCESS !=
            Cy_SysClk_PllConfigure(SRSS_DPLL_LP_0_PATH_NUM, &dpll_lp))
    {
        /* Handle error if PLL configuration fails */
         handle_app_error();
    }

    /* Enable the DPLL path with a timeout */
    if (CY_SYSCLK_SUCCESS !=
            Cy_SysClk_PllEnable(SRSS_DPLL_LP_0_PATH_NUM, DPLL_ENABLE_TIMEOUT_MS))
    {
        /* Handle error if DPLL enable fails */
         handle_app_error();
    }
}
#endif

/*******************************************************************************
* Function Name: deep_sleep_preparation
********************************************************************************
* Summary:
*  Prepares the system for deep sleep by powering down sensors and disabling IOs
*  This function should be called before entering DEEP_SLEEP_STATE
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void deep_sleep_preparation(void)
{
    // Power down sensors and disable unnecessary IOs
    // This function contains calls to:
    // - Power down sensors (e.g., MMC5603NJ magnetometer, PPG sensor, etc.)
    // - Disable unnecessary IOs
    // - Configure GPIOs for low power
    // - Turn off peripherals not needed during deep sleep

   // printf("[DEEP_SLEEP] Preparing for deep sleep - powering down sensors and disabling IOs\r\n");

    // Power down MMC5603NJ magnetometer
    #if ENABLE_MMC5603NJ_SENSOR
    if (mmc5603nj_powerDown()) {
       // printf("[DEEP_SLEEP] MMC5603NJ magnetometer powered down successfully\r\n");
    } else {
       // printf("[DEEP_SLEEP] Failed to power down MMC5603NJ magnetometer\r\n");
    }
    #else
    //printf("[DEEP_SLEEP] MMC5603NJ magnetometer not enabled\r\n");
    #endif

    // Power down LSM6DS3TR six-axis sensor
    #if ENABLE_LSM6DS3TR_SENSOR_CM55
    if (lsm6ds3tr_sleep() == 0) {
      //  printf("[DEEP_SLEEP] LSM6DS3TR six-axis sensor powered down successfully\r\n");
    } else {
      //  printf("[DEEP_SLEEP] Failed to power down LSM6DS3TR six-axis sensor\r\n");
    }
    #endif

    // BQ27426 电池监测芯片通常保持运行，但可挂起任务
    #if ENABLE_BQ27426_BATTERY
    // BQ27426 is battery monitor chip, normally keeps running
    // For system power saving, consider suspending bq27426_task instead
  //  printf("[DEEP_SLEEP] BQ27426 battery monitor preparation completed\r\n");
    #else
  //  printf("[DEEP_SLEEP] BQ27426 battery monitor not enabled\r\n");
    #endif

    // Power down PAH831X PPG sensor
    #if ENABLE_PPG_SENSOR
    //pah_sensor_stop();
    #endif

    /* ============================================================
     *  GPIO 配置 —— 为 deep sleep 优化引脚状态以降低漏电流
     *  原则：
     *  1. 只操作 CM55 直接控制的外设 GPIO，不触碰 CM33NS 外设电源。
     *  2. 不关闭 3V3_EN（P5.0），保证 deep sleep 唤醒后显示正常。
     *  3. 严禁操作 WATCH_POWER_CTRL（P16.6），保持初始化时的 Output Low。
     *  4. WiFi/BT 模块可先关闭电源（WL_REG_ON/BT_REG_ON 拉低）。
     *  5. 每个配置必须附带原理图依据和理由注释。
     * ============================================================ */

    /* ----------------------------------------------------------
     *  VDDIO_SMIF0 域
     * ---------------------------------------------------------- */

    /* P3.0, P3.1: SMIF0 数据引脚（当前未使用，无外部 Flash 连接）
     * 原理图：主控 PSE845GPS4 QSPIDSIUSB 接口模块U6D.md
     * 配置为 Hi-Z，避免未使用引脚浮空产生漏电流。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT3, 0U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT3, 1U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO0 域
     * ---------------------------------------------------------- */

    /* P6.4~P6.7: BT UART（H1_BT_UART_TXD/RXD/CTS/RTS）
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 蓝牙模块电源将关闭（BT_REG_ON 拉低），UART 无需保持。
     * 配置为 Hi-Z 释放引脚，降低 UART 收发器漏电流。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 4U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 5U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 6U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 7U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P7.0~P7.7: NC（未连接）
     * 配置为 Hi-Z，防止浮空引脚受噪声耦合产生不确定状态，增加功耗。 */
    for (uint8_t pin = 0; pin <= 7; pin++) {
        Cy_GPIO_Pin_FastInit(GPIO_PRT7, pin,
                             CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    }

    /* ----------------------------------------------------------
     *  VDDIO1 域
     * ---------------------------------------------------------- */

    /* P8.0, P8.1: 主 I2C（SCL/SDA）
     * 原理图：LSM6DS3 六轴传感器电路.md
     * 连接 LSM6DS3TR(IMU)、BQ27426(电量计)、BQ25188(充电) 等。
     * CM33NS 已 DeInit I2C 控制器，CM55 侧释放引脚为 Hi-Z，
     * 避免总线上拉电阻在传感器断电后形成不必要的电流路径。 */
    Cy_GPIO_Pin_FastInit(CYBSP_I2C_SCL_PORT, CYBSP_I2C_SCL_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_I2C_SDA_PORT, CYBSP_I2C_SDA_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P8.2: VIB_EN（振动马达使能）
     * 原理图：振动马达驱动电路.md
     * 马达由 NPN 三极管（Q1 2N3904）低边驱动，VDD_3V3 经 R23(10Ω)
     * 限流后供到马达正极，负极由三极管控制通断。
     * 拉低 VIB_EN 使三极管截止，马达彻底断电。
     * 马达为感性负载，断电时反向电动势由 D3(1N4148) 续流二极管吸收。 */
#ifdef CYBSP_MOTOR_CTL_GPIO_0_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_MOTOR_CTL_GPIO_0_PORT, CYBSP_MOTOR_CTL_GPIO_0_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT8, 2U, CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#endif

    /* P8.3, P8.4: SW1/SW2（按键唤醒源）
     * 原理图：按键输入分压电路.md
     * 保留为输入 Hi-Z，用户按下按键时产生低电平唤醒系统。
     * deep sleep 期间需保持唤醒能力，不可配置为输出。 */
    Cy_GPIO_Pin_FastInit(CYBSP_SW1_PORT, CYBSP_SW1_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_SW2_PORT, CYBSP_SW2_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO2 域 —— CM33NS 外设（PPG/IMU），CM55 仅释放引脚
     * ---------------------------------------------------------- */

    /* P9.0: PPG_INT（PAH831X 心率中断）
     * P9.1: IMU_INT（LSM6DS3TR 中断）
     * P9.2, P9.3: PPG_I2C_SDA/SCL
     * 原理图：PPG 小板转接器接口模块.md、LSM6DS3 六轴传感器电路.md
     * 这些传感器由 CM33NS 控制（ENABLE_PPG_SENSOR_cm33ns=1）。
     * CM33NS 已通过 IPC 关闭传感器，CM55 侧将引脚释放为 Hi-Z，
     * 避免中断引脚或 I2C 开漏输出在断电后产生漏电流。
     * 注意：CM55 不直接操作 PPG/IMU 电源，仅释放引脚。 */
    Cy_GPIO_Pin_FastInit(PPG_INT_PORT, PPG_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(LSM6DS3TR_I2C_INT2_PORT, LSM6DS3TR_I2C_INT2_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(PPG_I2C_SDA_PORT, PPG_I2C_SDA_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(PPG_I2C_SCL_PORT, PPG_I2C_SCL_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO4 域 —— SDIO / 触控 / 充电 / 电量计
     * ---------------------------------------------------------- */

    /* P12.0~P12.2, P12.4~P12.5, P21.0: WLAN SDIO（CLK/D0/D1/D2/D3/CMD）
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * Wi-Fi 模块将断电（WL_REG_ON 拉低），SDIO 总线无需保持。
     * SDIO 数据线上有 10kΩ 上拉至 VDD_1V8，释放为 Hi-Z 后
     * 由上拉电阻保持空闲高电平，避免总线浮空。 */
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_SDIO_CLK_PORT, CYBSP_WIFI_SDIO_CLK_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_SDIO_D0_PORT, CYBSP_WIFI_SDIO_D0_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_SDIO_D1_PORT, CYBSP_WIFI_SDIO_D1_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_SDIO_D2_PORT, CYBSP_WIFI_SDIO_D2_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_SDIO_D3_PORT, CYBSP_WIFI_SDIO_D3_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_SDIO_CMD_PORT, CYBSP_WIFI_SDIO_CMD_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P12.3: NC（未使用的 SDIO 引脚）
     * 配置为 Hi-Z。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT12, 3U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P21.1: TP_RST（触控屏复位）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P21.1 为触控屏复位信号。deep sleep 期间触控屏控制器应进入复位状态，
     * 以防止睡眠期间产生异常中断或漏电流。
     * 拉低保持复位。 */
    Cy_GPIO_Pin_FastInit(CYBSP_TP_RST_PORT, CYBSP_TP_RST_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* P21.2: TP_INT（触控屏中断唤醒）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 触控屏事件通知引脚，保留为输入。用户触摸屏幕时触发中断唤醒。 */
    Cy_GPIO_Pin_FastInit(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P21.3: CH_INT（充电芯片状态指示）
     * 原理图：bq25188.md
     * BQ25188 充电管理芯片中断输出，经 R68(100KΩ) 外部上拉至 VDD_1V8。
     * 保留为输入，插入充电器时低电平有效唤醒系统，显示充电界面。 */
    Cy_GPIO_Pin_FastInit(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P21.7: BQ27426_INT（库仑计中断）
     * 原理图：bq27426.md
     * BQ27426 电量计 GPOUT 中断输出，经外部上拉。
     * 保留为输入，低电量或电量状态变化时唤醒系统提示用户。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BQ27426_I2C_INT1_PORT, CYBSP_BQ27426_I2C_INT1_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO7 域 —— CTB 模拟 / 蓝牙唤醒控制 / 麦克风
     * ---------------------------------------------------------- */

    /* P13.0~P13.3: CTB 模拟接口
     * 这些引脚未在 cycfg_pins.h 中定义，未用于当前硬件设计。
     * 配置为 Hi-Z，保持禁用状态，避免模拟输入浮空产生漏电流。 */
    for (uint8_t pin = 0; pin <= 3; pin++) {
        Cy_GPIO_Pin_FastInit(GPIO_PRT13, pin,
                             CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    }

    /* P13.4: BT_DEVICE_WAKE（蓝牙设备唤醒）
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 蓝牙设备唤醒信号。deep sleep 期间蓝牙模块将断电，
     * 保持输出高电平可维持蓝牙芯片的休眠唤醒状态（若支持手机找手表）。
     * 若蓝牙已断电，此信号实际不影响模块，保持确定状态避免浮空。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BT_DEVICE_WAKE_PORT, CYBSP_BT_DEVICE_WAKE_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 1U, HSIOM_SEL_GPIO);

    /* P13.5: NC（未使用）
     * cycfg_pins.h 中未定义此引脚，硬件上无连接。
     * 注意：历史代码曾误将 BT_REG_ON 配置放在此处，经复核 BT_REG_ON
     * 实际为 P15.2（见下方 VDDIO8 域），以原理图和硬件连接为准。
     * 配置为 Hi-Z，避免未使用引脚浮空产生漏电流。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT13, 5U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P14.3: VMIC（麦克风电源使能）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 麦克风电源使能信号。deep sleep 期间麦克风无需工作，
     * 拉低关闭麦克风供电，消除音频前端静态功耗。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT14, 3U,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* P14.4: NC（备用引脚，未使用）
     * 配置为 Hi-Z。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT14, 4U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO8 域 —— 调试串口 / 蓝牙电源 / 音频功放
     * ---------------------------------------------------------- */

    /* P15.0, P15.1: RX_LOG1/TX_LOG1（调试日志串口）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * deep sleep 下无需通信，释放为 Hi-Z 降低 UART 收发器漏电流。 */
    Cy_GPIO_Pin_FastInit(CYBSP_DEBUG_UART_RX_PORT, CYBSP_DEBUG_UART_RX_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_DEBUG_UART_TX_PORT, CYBSP_DEBUG_UART_TX_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P15.2: BT_REG_ON（蓝牙模块电源使能）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P15.2 为蓝牙模块电源使能（BT_REG_ON），经 R57(10kΩ) 上拉至 VDD_1V8。
     * 拉低切断蓝牙模块电源，降低 deep sleep 功耗。
     * 注意：cycfg_pins.h 中 CYBSP_BT_POWER 宏定义为 P15.2，
     * 历史代码注释曾误写为 P13.5，以原理图和硬件连接为准。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* P15.3: SPK_EN（音频功放使能）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 扬声器功放（XA7191DB D类功放）使能信号。
     * 拉低关闭音频功放，避免功放在无信号输入时的静态电流。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT15, 3U,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO6 域 —— Wi-Fi / 显示控制 / 系统电源（关键安全域）
     * ---------------------------------------------------------- */

    /* P16.0: BT_HOST_WAKE（蓝牙主机唤醒）
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 经外部上拉至 VDD_1V8（47KΩ）。保留为输入。
     * 若手机通过蓝牙唤醒手表，此引脚产生中断。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BT_HOST_WAKE_PORT, CYBSP_BT_HOST_WAKE_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P16.1: WL_REG_ON（Wi-Fi 模块电源使能）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P16.1 为 Wi-Fi 模块电源使能（WL_REG_ON），经 R58(10kΩ) 上拉至 VDD_1V8。
     * 拉低切断 Wi-Fi 模块电源，降低 deep sleep 功耗。 */
#ifdef CYBSP_WIFI_WL_REG_ON_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 1U, CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#endif

    /* P16.2: WL_DEV_WAKE（Wi-Fi 设备唤醒）
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * Wi-Fi 模块将断电（WL_REG_ON 拉低），配为 Hi-Z 即可，
     * 无需保持驱动状态，避免漏电流。
     * 注意：若 CYBSP_WIFI_DEVICE_WAKE 未在 cycfg_pins.h 中定义，
     * 则使用 GPIO_PRT16 直接操作作为 fallback。 */
#ifdef CYBSP_WIFI_DEVICE_WAKE_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_DEVICE_WAKE_PORT, CYBSP_WIFI_DEVICE_WAKE_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 2U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
#endif

    /* P16.3: WL_HOST_WAKE（Wi-Fi 主机唤醒）
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 经外部上拉至 VDD_1V8。保留为输入。
     * 注意：Wi-Fi 模块已断电，此唤醒源实际无效，保留仅为兼容设计。
     * 若 CYBSP_WIFI_HOST_WAKE 未在 cycfg_pins.h 中定义，
     * 则使用 GPIO_PRT16 直接操作作为 fallback。 */
#ifdef CYBSP_WIFI_HOST_WAKE_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_HOST_WAKE_PORT, CYBSP_WIFI_HOST_WAKE_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 3U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
#endif

    /* P16.4: NC（备用引脚，未使用）
     * 配置为 Hi-Z。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 4U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P16.5: DSI_LCD_RST（显示屏复位）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P16.5 为 CO5300 AMOLED 显示屏复位信号（CYBSP_DISP_RST）。
     * deep sleep 时 VCI_EN (P16.7) 已拉低关闭显示电源，LCD 控制器
     * 应处于复位状态以防止控制器在显示电源关闭后产生异常操作或漏电流。
     * 拉低保持复位。 */
    Cy_GPIO_Pin_FastInit(CYBSP_DISP_RST_PORT, CYBSP_DISP_RST_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  ⚠️ CRITICAL：严禁操作 WATCH_POWER_CTRL (P16.6)
     *  原理：P16.6 控制 GLF76321 PMIC 的硬关机输入（OFF 引脚）。
     *  该引脚在初始化时（main.c）已被配置为 Output Low。
     *  若在 deep sleep 中将其改为 Hi-Z，引脚可能因外部噪声耦合
     *  或内部漏电流被拉高；持续拉高超过 7 秒将触发 GLF76321 硬关机，
     *  系统彻底断电，无法通过 deep sleep 唤醒恢复。
     *  deep sleep 是保留唤醒逻辑的休眠模式，不是硬关机。
     *  因此此引脚必须保持原有的 Output Low，任何操作都不可接受。
     * ============================================================ */
    /* WATCH_POWER_CTRL (P16.6) —— 严禁触碰，保持初始化时的 Output Low */

    /* P16.7: VCI_EN / POWER_OFF（显示电源使能）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 此信号控制 CO5300 AMOLED 显示屏的 VCI 供电使能。
     * 拉低关闭显示电源，避免显示屏控制器在 deep sleep 期间产生漏电流。
     * 注意：此引脚在原理图中同时标注为 POWER_OFF，但在 deep sleep
     * 模式下不能用于切断整机电源（整机断电由 GLF76321 的 WATCH_POWER_CTRL
     * 控制，而 deep sleep 需要保留唤醒能力）。 */
    Cy_GPIO_Pin_FastInit(CYBSP_DISP_VCI_EN_PORT, CYBSP_DISP_VCI_EN_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* ----------------------------------------------------------
     *  VDDIO6 域 —— 触控 I2C / TDM 音频
     * ---------------------------------------------------------- */

    /* P17.0, P17.1: 触控 I2C（TP_I2C_SCL/SDA）
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 触控屏 I2C 总线。deep sleep 期间触控屏控制器已复位（TP_RST 拉低），
     * 释放引脚为 Hi-Z，避免 I2C 总线上拉电阻产生漏电流。 */
    Cy_GPIO_Pin_FastInit(CYBSP_TP_I2C_CONTROL_SCL_PORT, CYBSP_TP_I2C_CONTROL_SCL_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_TP_I2C_CONTROL_SDA_PORT, CYBSP_TP_I2C_CONTROL_SDA_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P17.2~P17.5: TDM 数字音频接口
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P17.2~P17.5 为 TDM2 接口（TDM2_SCK/DI/WS/DO）。
     * 音频功放已关闭（SPK_EN 拉低），释放为 Hi-Z，
     * 避免音频接口在 deep sleep 期间产生数字噪声或漏电流。 */
    for (uint8_t pin = 2; pin <= 5; pin++) {
        Cy_GPIO_Pin_FastInit(GPIO_PRT17, pin,
                             CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    }

   // printf("[DEEP_SLEEP] GPIO configuration completed\r\n");
   // printf("[DEEP_SLEEP] Preparation complete\r\n");
}
/*******************************************************************************
* Function Name: app_state_update
********************************************************************************
* Summary:
*  Configures and manages clock settings, graphics subsystem, display brightness 
*  and screen/UI change in the corresponding application state for optimal 
*  system performance and power consumption.
*
* Parameters:
*  state: Application state 
*
* Return:
*  void
*
*******************************************************************************/
extern volatile bool touch_activity;
extern mtb_ctp_cst820_config_t ctp_cst820_cfg;
static void app_state_update(application_states_t state)
{
    cy_en_gfx_status_t result;
    vg_lite_error_t stat;
    lv_display_t *cur = NULL;
    
    
#if defined(MTB_DISPLAY_CO5300)
    cy_en_syspm_status_t status;
#endif /*defined(MTB_DISPLAY_CO5300)*/

    if (pdTRUE == xSemaphoreTake(lvgl_mutex, portMAX_DELAY))
    {
        /* Pauses increment of internal tick counter used by LVGL */
        s_lvgl_initialized = false;
        Cy_GFXSS_Interrupt(base, &gfx_context);
#if defined(MTB_DISPLAY_CO5300)
        stop_and_reset_timer();
#endif /*defined(MTB_DISPLAY_CO5300)*/

#if defined(USE_PERFORMANCE_MONITOR) && ( configGENERATE_RUN_TIME_STATS == 1 )
        setup_run_time_stats_timer();
#endif /*defined(USE_PERFORMANCE_MONITOR) && ( configGENERATE_RUN_TIME_STATS == 1 )*/
        switch (state)
        {
            /* High performance graphics powered by GPU in HP mode. CM55 @400 MHz */
            case HIGH_PERFORMANCE_STATE:
               // printf("Ready in HIGH_PERFORMANCE_STATE;\n");
                /* Turn on power supplies before entering hibernation */
                /* Turn on CYBSP_3V3_EN (P5[0]) */
                //Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 1U);
                /* Prevent CPU to go to DeepSleep
                 * to achieve high refresh rate and in that case 
                 * CPU has to handover the framebuffer to DC at every 16 ms                
                 */
                mtb_hal_syspm_lock_deepsleep();
                /* System Domain Idle Power Mode Configuration */
                Cy_SysPm_SetDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP_NONE);
                /* System SRAM (SoCMEM) Idle Power Mode Configuration */
                Cy_SysPm_SetSOCMEMDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP_NONE);
                /* Exit MIPI DSI ULPM */
                Cy_MIPIDSI_ExitULPM(&base->GFXSS_MIPIDSI);

                result = Cy_GFXSS_DeInit(base, &gfx_context);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Gfxss deinitialization failed. STOP.");
                }

                /* Set HP as System Active Power Profile */
                Cy_SysPm_SystemEnterHp();
                /** Check if the system successfully entered HP mode. */
                if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_HP)
                {
                    /** Set the RRAM to HP voltage mode*/
                    Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_HP);
                    Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_DIVIDE_BY_2);
                    dpll_lp0_set_freq(DPLL_LP0_OUTPUT_FREQ_HP_HZ);
                    dpll_lp1_set_freq(DPLL_LP1_OUTPUT_FREQ_HP_HZ);
                    /** Set the peripheral clock divider for the debug UART */
                    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM, UART_HP_DIV);
                }

                SystemCoreClockUpdate();
                Cy_SysTick_Disable();
                Cy_SysTick_SetReload((configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - SET_VALUE);
                Cy_SysTick_Clear();
                Cy_SysTick_Enable();

                /* Update CLK divider for Debug UART as per core frequency */
                Cy_SysClk_PeriPclkDisableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM);
                Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM, UART_HP_DIV);
                Cy_SysClk_PeriPclkEnableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM);

                /* Re-initialize the graphics subsystem as per updated clock */
                GFXSS_config.clockHz = Cy_SysClk_ClkHfGetFrequency(CY_CFG_SYSCLK_CLKHF1);
                GFXSS_config.gpu_cfg->enable = true;

                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.
                 */
                reset_frame_buffer();//清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）
                result = Cy_GFXSS_Init(base, &GFXSS_config, &gfx_context);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Gfxss re-initialization failed. STOP.");
                }
                /* Enable GPU interrupt */
                Cy_GFXSS_Enable_GPU_Interrupt(base);
                /* Enable GPU interrupt in NVIC */
                NVIC_EnableIRQ(GFXSS_GPU_IRQ);
#if 0//这段是跳过VGLite重新初始化；使用CPU显示
                /* skip VG Lite re-init entirely; use CPU display */
                {
                    lv_display_t *cpu_disp = disp_cpu ? disp_cpu : lv_display_get_default();
                    if (cpu_disp) 
                    {
                        lv_display_set_default(cpu_disp);
                    }
                    extern lv_indev_t* indev_touchpad;
                    if (indev_touchpad && cpu_disp) 
                    {
                        lv_indev_set_display(indev_touchpad, cpu_disp);
                    }
                    cur = lv_display_get_default();
                    if (cur) {
                        lv_timer_t * anim_timer_cpu_fb = lv_anim_get_timer();
                        lv_timer_set_period(anim_timer_cpu_fb, LV_DISP_DEF_REFR_PERIOD);
                        lv_timer_t * refr_timer_cpu_fb = lv_display_get_refr_timer(cur);
                        if (refr_timer_cpu_fb) {
                            lv_timer_set_period(refr_timer_cpu_fb, LV_DISP_DEF_REFR_PERIOD);
                        }
                    }
                }
                /* Re-bind input device to the current active display (CPU path) */
                extern lv_indev_t* indev_touchpad;
                if (indev_touchpad) 
                { 
                    lv_indev_set_display(indev_touchpad, lv_display_get_default());
                }
                
                /* Get the current (new) default, then set timer */
                cur = lv_display_get_default();
                if (cur) 
                {
                    lv_timer_t * anim_timer_cpu2 = lv_anim_get_timer();
                    lv_timer_set_period(anim_timer_cpu2, LV_DISP_DEF_REFR_PERIOD);
                    lv_timer_t * refr_timer_cpu2 = lv_display_get_refr_timer(cur);
                    if (refr_timer_cpu2)
                    {
                        lv_timer_set_period(refr_timer_cpu2, LV_DISP_DEF_REFR_PERIOD);
                    }
                }
#else//这段是从mtb-example-psoc-edge-gfx-lvgl-smartwatch-hibernate-wakeup里面搬过来的
                /* Enable vglite to use GPU 启用VGLite使用GPU*/
                if (!gpu_enable)
                {
                    stat = vg_lite_init(DEFAULT_VG_LITE_TW_WIDTH, DEFAULT_VG_LITE_TW_HEIGHT);
                    if (VG_LITE_SUCCESS != stat)
                    {
                        vg_lite_close();
                        process_error((cy_rslt_t)stat, "VGLite re-initialization failed. STOP.");
                    }
                    gpu_enable = true;
                }
                
               
                /* Get the current (new) default, then set timer */             
                cur = lv_display_get_default();
                if (cur) 
                {
                    lv_indev_set_display(indev_touchpad, cur);
                    lv_timer_t * anim_timer_cpu_fb = lv_anim_get_timer();
                    lv_timer_set_period(anim_timer_cpu_fb, LV_DEF_REFR_PERIOD);
                    lv_timer_t * refr_timer_cpu_fb = lv_display_get_refr_timer(cur);
                    if (refr_timer_cpu_fb) 
                    {
                        lv_timer_set_period(refr_timer_cpu_fb, LV_DEF_REFR_PERIOD);
                    }
                }
                //printf("Power Mode: lv_display_get_default.\r\n");
                if (xSemaphoreTake(lvgl_mutex, 0) == pdTRUE)  // 立即获取互斥锁，不等待
                {
                    lv_timer_handler();  // 执行LVGL定时器处理以刷新屏幕
                    xSemaphoreGive(lvgl_mutex);
                }
#endif
                //refresh_screen();
                /* Display ui_DigitalScreen */
                //brightness = MAX_BRIGHTNESS_PERCENT;
#if 0
                /* 安全检查 UI 对象 */
                if (ui_DigitalScreen != NULL && lv_obj_is_valid(ui_DigitalScreen)) {
                    _ui_screen
                    _change(&ui_DigitalScreen, LV_SCR_LOAD_ANIM_FADE_ON, RESET_VALUE, RESET_VALUE, &ui_DigitalScreen_screen_init);
                } else {
                    printf("[WARN] "); printf("Warning: ui_DigitalScreen is NULL or invalid, skipping screen change\r\n");
                }
                //printf("Power Mode: _ui_screen_change.\r\n");
#endif

#if 1
                // 确保LVGL系统已初始化后再访问UI对象
                if (lv_is_initialized()) {
                    if (ui_DigiScreenStepsArc != NULL && lv_obj_is_valid(ui_DigiScreenStepsArc)) {
                        lv_arc_set_value(ui_DigiScreenStepsArc, brightness);// 设置弧形控件的当前值为亮度值
                        lv_obj_send_event(ui_DigiScreenStepsArc, LV_EVENT_VALUE_CHANGED, NULL);// 手动触发值变更事件
                    } else {
                       // printf("ui_DigiScreenStepsArc is NULL or invalid\n");
                    }
                } else {
                   // printf("LVGL is not initialized\n");
                }
#endif

                /* Resume increment of internal tick counter used by LVGL */
                s_lvgl_initialized = true;

                //检查触摸屏是否已初始化，如果是，则重新创建UI界面
                #ifdef ENABLE_UI_SCREEN_RECREATE_ON_HP_STATE
                extern int touchpad_init_ok;
                if(touchpad_init_ok == 1)
                {
                    // 重新创建UI界面
                    create_home_screens();
                    create_fall_screens();
                }
                #endif

                vTaskResume(clock_task_handle);
                // vTaskResume(rtos_step_count_task_handle); // Step count task is disabled to avoid duplication

                mtb_display_co5300_sleep_out(&base->GFXSS_MIPIDSI);  // 先退出睡眠模式
                Cy_SysLib_Delay(120);  // 等待睡眠模式完全退出
                mtb_display_co5300_on(&base->GFXSS_MIPIDSI);  // 再开启显示
                /* display_is_on = true; */  /* 暂时无用 */
                ctp_cst820_cfg.touch_event = false;
                touch_activity = false;///////brz20260123
                lv_indev_enable(indev_touchpad, true);///////brz
                //handle_screen_refresh();
                brightness = DEFAULT_BRIGHTNESS_LEVEL;//默认亮度
                mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(brightness));
              //  printf("In HIGH_PERFORMANCE_STATE;\n");

#if defined(POWER_MODE_HP_SCREEN_OFF)
                /* ========================================================
                 * HP_SCREEN_OFF 模式：检查是否需要关闭屏幕
                 * 当 screen_off_only = true 时，仅关闭屏幕，CPU保持HP
                 * ======================================================== */
                if (screen_off_only) {
                    printf("[INFO] "); printf("[SCREEN_OFF] Closing screen in HP mode (CPU remains 400MHz)\n");
                    
                    // 关闭显示
                    mtb_display_co5300_off(&base->GFXSS_MIPIDSI);
                    /* display_is_on = false; */  /* 暂时无用 */
                    Cy_SysLib_Delay(120);
                    mtb_display_co5300_sleep_in(&base->GFXSS_MIPIDSI);
                    
                    // 禁用触摸设备（但保持中断使能以便唤醒）
                    // lv_indev_enable(indev_touchpad, false);
                    
                    printf("[INFO] "); printf("[SCREEN_OFF] Screen closed, touch to wake up\n");
                    
                    /* 屏幕关闭后停止定时器，避免重复触发 */
                    xTimerStop(input_inactivity_timer, RESET_VALUE);
                } else {
                    /* 屏幕亮着时才需要重启定时器 */
                    xTimerStart(input_inactivity_timer, RESET_VALUE);
                }
#else /* POWER_MODE_HP_SCREEN_OFF */
                /* 非 HP_SCREEN_OFF 模式：始终重启定时器 */
                xTimerStart(input_inactivity_timer, RESET_VALUE);

#if defined(POWER_MODE_HP_LP_ULP)
                /* 模式1: 停止LP->ULP定时器（刚从LP/ULP切回来） */
                xTimerStop(lp_to_ulp_timer, RESET_VALUE);
#endif

                // // 在高性能模式下重新启用触摸中断
                // Cy_GPIO_ClearInterrupt(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN);
                // NVIC_ClearPendingIRQ(CYBSP_TP_INT_IRQ);

                // // 重新启用触摸输入设备
                // extern lv_indev_t* indev_touchpad;
                // if(indev_touchpad != NULL) {
                //     lv_indev_enable(indev_touchpad, true);
                //     printf("[DEBUG] Touch input device enabled in HIGH_PERFORMANCE_STATE\n");
                // }
                // Cy_GPIO_SetInterruptMask(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, CY_GPIO_INTR_RISING);
                // NVIC_EnableIRQ(CYBSP_TP_INT_IRQ);
                //printf("[DEBUG] Touch interrupt enabled in HIGH_PERFORMANCE_STATE\n");
#endif /* POWER_MODE_HP_SCREEN_OFF */

                //按顺序恢复所有任务
#if ENABLE_DEEPSLEEP_TASK_SUSPEND
                /* ========================================================
                 * 从深度睡眠唤醒后恢复之前挂起的任务
                 * 通过 main.h 中的宏控制具体恢复哪些任务
                 * ======================================================== */
                
#if DEEPSLEEP_SUSPEND_BQ27426 && ENABLE_BQ27426_BATTERY
                /* 恢复 BQ27426 电量计任务 */
                extern TaskHandle_t bq27426_task_handle;
                if(bq27426_task_handle != NULL) {
                    vTaskResume(bq27426_task_handle);
                    //printf("[DEBUG] BQ27426 task resumed in HIGH_PERFORMANCE_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_LSM6DS3TR && ENABLE_LSM6DS3TR_SENSOR_CM55
                /* 恢复 LSM6DS3TR 六轴传感器任务 */
                extern TaskHandle_t lsm6ds3tr_task_handle;
                if(lsm6ds3tr_task_handle != NULL) {
                    vTaskResume(lsm6ds3tr_task_handle);
                    //printf("[DEBUG] LSM6DS3TR task resumed in HIGH_PERFORMANCE_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_HEARTBEAT && ENABLE_HEARTBEAT_TASK
                /* 恢复心跳调试任务 */
                extern TaskHandle_t heartbeat_task_handle;
                if(heartbeat_task_handle != NULL) {
                    vTaskResume(heartbeat_task_handle);
                    //printf("[DEBUG] Heartbeat task resumed in HIGH_PERFORMANCE_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_STEP_COUNT
                /* 恢复步数统计任务 */
                extern TaskHandle_t rtos_step_count_task_handle;
                if(rtos_step_count_task_handle != NULL) {
                    vTaskResume(rtos_step_count_task_handle);
                    //printf("[DEBUG] Step count task resumed in HIGH_PERFORMANCE_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_PPG && ENABLE_PPG_SENSOR
                /* PPG 任务不需要恢复，因为它是由用户操作(按键)或健康监测触发的 */
                /* 如果需要自动恢复PPG，需要调用 start_ppg_hr_measurement() 或相应函数 */
                // 注意：PPG在停止后不会自动恢复，需要用户重新启动测量
#endif

#if DEEPSLEEP_SUSPEND_AT_UART && ENABLE_AT_COMMAND_SYSTEM
                /* 恢复 AT UART 任务 */
                // extern TaskHandle_t at_uart_task_handle;
                // if(at_uart_task_handle != NULL) {
                //     vTaskResume(at_uart_task_handle);
                //     //printf("[DEBUG] AT UART task resumed in HIGH_PERPERFORMANCE_STATE\n");
                // }
#endif

#else  /* !ENABLE_DEEPSLEEP_TASK_SUSPEND */
                /* 如果没有启用 Deepsleep 任务挂起功能，使用原来的恢复逻辑 */
                #if ENABLE_BQ27426_BATTERY
                // 在高性能模式下恢复BQ27426任务
                extern TaskHandle_t bq27426_task_handle;
                if(bq27426_task_handle != NULL) {
                    vTaskResume(bq27426_task_handle);
                    printf("[DEBUG] "); printf("[DEBUG] BQ27426 task resumed in HIGH_PERFORMANCE_STATE\n");
                }
                #endif
				#if ENABLE_LSM6DS3TR_SENSOR_CM55
                // 在高性能模式下恢复LSM6DS3TR六轴传感器任务
                extern TaskHandle_t lsm6ds3tr_task_handle;
                if(lsm6ds3tr_task_handle != NULL) {
                    vTaskResume(lsm6ds3tr_task_handle);
                    printf("[DEBUG] "); printf("[DEBUG] LSM6DS3TR task resumed in HIGH_PERFORMANCE_STATE\n");
                }
				#endif
#endif /* ENABLE_DEEPSLEEP_TASK_SUSPEND */

                /* 从 DeepSleep 唤醒后，通知 CM33-NS 恢复自动健康监测 */
                core_data_exchange_cm55_send_auto_health_resume();
                break;

            /* Low power always-on graphics powered by CPU in LP/ULP mode. CM55 @140/50 MHz */
            case LOW_POWER_STATE:
                //printf("Ready in LOW_POWER_STATE;\n");
        #if 1//测试关闭对GFXSS的调整，看看是否能降功耗
                stat = vg_lite_close();
                if (VG_LITE_SUCCESS != stat)
                {
                    process_error((cy_rslt_t)stat, "VGLite close failed. STOP.");
                }
                /* Disable GPU interrupt */
                Cy_GFXSS_Disable_GPU_Interrupt(base);
                /* Disable GPU interrupt in NVIC */
                NVIC_DisableIRQ(GFXSS_GPU_IRQ);
                result = Cy_GFXSS_DeInit(base, &gfx_context);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Gfxss deinitialization failed. STOP.");
                }
                gpu_enable = false;
                //printf("after Cy_GFXSS_DeInit;\n");
                vTaskDelay(pdMS_TO_TICKS(30));//
        #endif

                #if 1
                /* Set LP as System Active Power Profile.
                 * Note: On 4.3 inch display with 50 MHz core clock in ULP mode, 
                 * the pixel clock limitation (<= 25 MHz) prevents graphics 
                 * rendering.
                 */
                dpll_lp0_set_freq(DPLL_LP0_OUTPUT_FREQ_LP_HZ);
                dpll_lp1_set_freq(DPLL_LP1_OUTPUT_FREQ_LP_HZ);
                #else
                /* Set the DPLL frequency to the initial frequency */
                dpll_lp_set_freq(DPLL_LP_INITIAL_FREQ_HZ);
                #endif

                result = Cy_SysPm_SystemEnterLp();
                /* Check if entering LP mode was successful */
                if (CY_SYSPM_SUCCESS != status)
                {
                    process_error((cy_rslt_t)result, "Entering Lp mode failed. STOP.");
                }
                #if 0
                /* Set the DPLL frequency to the final frequency after
                    * LP mode is entered.
                    */
                dpll_lp_set_freq(DPLL_LP_FINAL_FREQ_HZ);
                #endif
                /** Check if the system successfully entered LP mode. */
                if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_LP)
                {
                    /** Set the RRAM to LP voltage mode for lower power 
                        * consumption. */
                    Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_LP);
                    Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_DIVIDE_BY_2);
                    /** Set the peripheral clock divider for the debug UART */
                    //Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,CY_SYSCLK_DIV_16_BIT, 1U, UART_LP_DIV);
                    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM, UART_LP_DIV);
                }
                //printf("Power Mode: System Low Power.\r\n");
                //while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
                #if 0
                /* Set ULP as System Active Power Profile */
                // dpll_lp_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);
                dpll_lp0_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);
                //printf("after dpll_lp0_set_freq;\n");
                //vTaskDelay(pdMS_TO_TICKS(30));//

                dpll_lp1_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);
                //printf("after dpll_lp1_set_freq;\n");
                //vTaskDelay(pdMS_TO_TICKS(30));//
                #if 0
                dpll_hp_set_freq(DPLL_HP_OUTPUT_FREQ_ULP_HZ);

               // printf("after dpll_hp_set_freq;\n");
                vTaskDelay(pdMS_TO_TICKS(30));//
                #endif
                status= Cy_SysPm_SystemEnterUlp();
                if (CY_SYSPM_SUCCESS != status)
                {
                    process_error((cy_rslt_t)result, "System enter ULP failed. STOP.");
                }

                /** Check if the system successfully entered ULP mode. */
                if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_ULP)
                {
                    /** Set the RRAM to ULP voltage mode for lower power 
                     * consumption. */
                    Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_ULP);

                    /** Set the high-frequency clock (CLKHF) to no divide */
                    Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_NO_DIVIDE);

                    /** Set the peripheral clock divider for the debug UART */
                    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
                            CY_SYSCLK_DIV_16_BIT, 1U, UART_ULP_DIV);
                }
                #endif

                #if 1
                SystemCoreClockUpdate();
                Cy_SysTick_Disable();
                Cy_SysTick_SetReload((configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - SET_VALUE);
                Cy_SysTick_Clear();
                Cy_SysTick_Enable();
                #endif

                #if 1//似乎关闭这部分后，能跑下去
                /* Update CLK divider for Debug UART as per core frequency */
                Cy_SysClk_PeriPclkDisableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM);
                Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM, UART_LP_DIV);
                Cy_SysClk_PeriPclkEnableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM);
                #endif

                /* Re-initialize the graphics subsystem as per updated clock */
                GFXSS_config.clockHz = Cy_SysClk_ClkHfGetFrequency(CY_CFG_SYSCLK_CLKHF1);
                //printf("Cy_SysClk_ClkHfGetFrequency\r\n");
                GFXSS_config.gpu_cfg->enable = false;
                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.
                 */
                reset_frame_buffer();//清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）
                //printf("reset_frame_buffer\r\n");

                result = Cy_GFXSS_Init(base, &GFXSS_config, &gfx_context);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Gfxss re-initialization failed. STOP.");
                }
                /* Enable GPU interrupt */
                Cy_GFXSS_Enable_GPU_Interrupt(base);
                /* Enable GPU interrupt in NVIC */
                NVIC_EnableIRQ(GFXSS_GPU_IRQ);

                #if 0//lvgl demo都无这部分代码的，不知道哪里来的
                cur = lv_display_get_default();
                if (NULL != cur)
                {
                    /* Switch to CPU display */
                    lv_display_set_default(disp_cpu);
                }
                else
                {
                    CY_ASSERT(0);
                }
                //printf("lv_display_get_default\r\n");
                while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
                #endif
                /* Display ui_LPScreen */
#if 1// LP模式下不灭屏，降低亮度但不是最低亮度, 为10秒后进入ULP做准备
                brightness = LP_MODE_BRIGHTNESS_PERCENT;// 设置为LP模式亮度，适中且节能
                mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(brightness));
                // 注释掉灭屏相关代码，保持屏幕开启
                // mtb_display_co5300_off(&base->GFXSS_MIPIDSI);//灭屏
                /* display_is_on = false; */  /* 暂时无用 */
                // lv_indev_enable(indev_touchpad, false);///////brz
                // Cy_SysLib_Delay(120);  // 短暂延迟，确保显示已关闭
                // mtb_display_co5300_sleep_in(&base->GFXSS_MIPIDSI);  // 再进入睡眠模式，实现最低功耗

                // LP模式下启动10秒定时器，用于切换到ULP模式
#if defined(POWER_MODE_HP_LP_ULP)
                xTimerStart(lp_to_ulp_timer, RESET_VALUE);
#endif
#endif
#if 0//直接关闭WiFi，蓝牙电源，,lowpower后面还要执行到ulp,deepsleep所以暂不关电
                /* Turn off CYBSP_3V3_EN (P5[0]) */
                //Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 0U);//先不关电，怕唤醒后屏不亮
                /* Turn off CYBSP_BT_POWER (P13[5]) */
                //Cy_GPIO_Write(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, 0U);
                /* Configure and turn off CYBSP_BT_POWER (P13[5]) with pull-down resistor */
                //Cy_GPIO_Pin_FastInit(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN,
                //                     CY_GPIO_DM_PULLDOWN, 0U, HSIOM_SEL_GPIO);
                /* Turn off WL_REG_ON (P16[1]) */
                //Cy_GPIO_Write(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN, 0U);
#endif
#if 0  // 屏蔽_ui_screen_change，可能引起卡死
                _ui_screen_change(&ui_LPScreen, LV_SCR_LOAD_ANIM_FADE_ON, RESET_VALUE, RESET_VALUE, &ui_LPScreen_screen_init);
                /* Resume increment of internal tick counter used by LVGL */
                s_lvgl_initialized = true;
                //printf("_ui_screen_change\r\n");
                while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
#endif

                #if 0//英飞凌的代码只更新W4P3INCH_DISP，co5300就是以前残留的，有问题的。
                /* Reset/restart the input_inactivity_timer */
                xTimerStart(input_inactivity_timer, RESET_VALUE);
                /* System Domain Idle Power Mode Configuration */
                Cy_SysPm_SetDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP);
                /* System SRAM (SoCMEM) Idle Power Mode Configuration */
                Cy_SysPm_SetSOCMEMDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP);
                /* Allow CPU to go DeepSleep */
                mtb_hal_syspm_unlock_deepsleep();
                xTimerStart(lp_task_timer, RESET_VALUE);
                #endif
               // printf("In LOW_POWER_STATE;\n");
                break;

            /* System DeepSleep */
            case ULTRA_LOW_POWER_STATE:
               // printf("Ready in ULTRA_LOW_POWER_STATE;\n");
                vTaskSuspend(clock_task_handle);//暂停时钟任务
                // vTaskSuspend(rtos_step_count_task_handle);//步数统计任务 - Disabled to avoid duplication

                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.
                 */
                reset_frame_buffer();//清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）
                dpll_lp0_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);
                dpll_lp1_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);
                #if 0
                /* Set the DPLL frequency to the initial frequency */
                dpll_lp_set_freq(DPLL_ULP_INITIAL_FREQ_HZ);
                #endif
                /* Attempt to enter the ultra-low-power mode (ULP) */
                status = Cy_SysPm_SystemEnterUlp();
                
                /* Check if entering ULP mode was successful */
                if (CY_SYSPM_SUCCESS != status)
                {
                    process_error((cy_rslt_t)result, "Entering ULP mode failed. STOP.");
                }
                #if 0
                /* Set the DPLL frequency to the final frequency after ULP
                    * mode is entered.
                    */
                dpll_lp_set_freq(DPLL_ULP_FINAL_FREQ_HZ);
                #endif

                /* Stop the LP to ULP timer if it's running (timer should have completed its job by now) */
                xTimerStop(lp_to_ulp_timer, RESET_VALUE);

                /* Check if the system successfully entered ULP mode. */
                if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_ULP)
                {
                    /* Set the RRAM to ULP voltage mode for lower power 
                        * consumption.
                        */
                    Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_ULP);

                    /* Set the high-frequency clock (CLKHF) to no divide */
                    Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_NO_DIVIDE);

                    /* Set the peripheral clock divider for the debug UART */
                    //Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
                    //        CY_SYSCLK_DIV_16_BIT, 1U, UART_ULP_DIV);
                    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM, UART_ULP_DIV);
                }

                SystemCoreClockUpdate();
                Cy_SysTick_Disable();
                Cy_SysTick_SetReload((configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - SET_VALUE);
                Cy_SysTick_Clear();
                Cy_SysTick_Enable();

                /* Update CLK divider for Debug UART as per core frequency */
                Cy_SysClk_PeriPclkDisableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM);
                Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM, UART_ULP_DIV);
                Cy_SysClk_PeriPclkEnableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CYBSP_DEBUG_UART_CLK_DIV_HW, CYBSP_DEBUG_UART_CLK_DIV_NUM);

#if 1  // 在ULP模式下执行灭屏和co5300休眠操作
                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）
                 */
                //reset_frame_buffer();//反正都要重启，这个清理要不要都行；
                // printf("[DEBUG] Calling mtb_display_co5300_off then sleep_in\n");
                 mtb_display_co5300_off(&base->GFXSS_MIPIDSI);  // 先关闭显示，提供视觉灭屏效果
                 /* display_is_on = false; */  /* 暂时无用 */
                 Cy_SysLib_Delay(120);  // 短暂延迟，确保显示已关闭
                 mtb_display_co5300_sleep_in(&base->GFXSS_MIPIDSI);  // 再进入睡眠模式，实现最低功耗
                // printf("[DEBUG] Display turned off and slept in, continuing to CPU sleep\n");
                Cy_SysLib_Delay(100);
#endif

               // printf("[DEBUG] About to enter MIPIDSI ULPM mode\n");
                result = (cy_en_gfx_status_t)Cy_MIPIDSI_EnterULPM(&base->GFXSS_MIPIDSI);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Entering ULPS mode failed. STOP.");
                }
              //  printf("[DEBUG] Entered MIPIDSI ULPM mode, CPU may still be running\n");
                //遗留疑问，mipi接口进ulp后，1）屏会灭吗？2）唤醒需要退出mipi的ulp吗？
              //  printf("In ULTRA_LOW_POWER_STATE;\n");
                break;

            /* Low power always-on graphics powered by CPU in LP/ULP mode. CM55 @140/50 MHz */
            case DEEP_SLEEP_STATE:
                printf("[INFO] "); printf("Ready in DEEP_SLEEP_STATE;\n");
#if 1  // 在ULP模式下执行灭屏和co5300休眠操作
                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）
                 */
                //reset_frame_buffer();//反正都要重启，这个清理要不要都行；
                // printf("[DEBUG] Calling mtb_display_co5300_off then sleep_in\n");
                 mtb_display_co5300_off(&base->GFXSS_MIPIDSI);  // 先关闭显示，提供视觉灭屏效果
                 /* display_is_on = false; */  /* 暂时无用 */
                 Cy_SysLib_Delay(120);  // 短暂延迟，确保显示已关闭
                 mtb_display_co5300_sleep_in(&base->GFXSS_MIPIDSI);  // 再进入睡眠模式，实现最低功耗
                // printf("[DEBUG] Display turned off and slept in, continuing to CPU sleep\n");
                Cy_SysLib_Delay(100);
#endif
                // 调用深度睡眠准备函数，关闭传感器和IO
                // deep_sleep_preparation();  // 已屏蔽，由下方单独控制 WiFi/BT 电源

                /* 关闭蓝牙电源（BT_REG_ON / P15.2）
                 * 拉低切断 CYW55512IUBGT 蓝牙模块供电 */
                Cy_GPIO_Pin_FastInit(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN,
                                     CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

                /* 关闭 Wi-Fi 电源（WL_REG_ON / P16.1）
                 * 拉低切断 CYW55512IUBGT Wi-Fi 模块供电 */
#ifdef CYBSP_WIFI_WL_REG_ON_PORT
                Cy_GPIO_Pin_FastInit(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN,
                                     CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#else
                Cy_GPIO_Pin_FastInit(GPIO_PRT16, 1U,
                                     CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#endif
                
#if ENABLE_DEEPSLEEP_TASK_SUSPEND
                /* ========================================================
                 * 进入深度睡眠前挂起非必要任务，降低功耗
                 * 通过 main.h 中的宏控制具体挂起哪些任务
                 * ======================================================== */

                /* 挂起时钟任务（由状态机集中管理，避免 clock_cm55.c 自挂起的时序问题） */
                if(clock_task_handle != NULL) {
                    vTaskSuspend(clock_task_handle);
                }

#if DEEPSLEEP_SUSPEND_BQ27426 && ENABLE_BQ27426_BATTERY
                /* 挂起 BQ27426 电量计任务 */
                extern TaskHandle_t bq27426_task_handle;
                if(bq27426_task_handle != NULL) {
                    vTaskSuspend(bq27426_task_handle);
                    //printf("[DEBUG] BQ27426 task suspended in DEEP_SLEEP_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_LSM6DS3TR && ENABLE_LSM6DS3TR_SENSOR_CM55
                /* 挂起 LSM6DS3TR 六轴传感器任务 */
                extern TaskHandle_t lsm6ds3tr_task_handle;
                if(lsm6ds3tr_task_handle != NULL) {
                    vTaskSuspend(lsm6ds3tr_task_handle);
                    //printf("[DEBUG] LSM6DS3TR task suspended in DEEP_SLEEP_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_HEARTBEAT && ENABLE_HEARTBEAT_TASK
                /* 挂起心跳调试任务 */
                extern TaskHandle_t heartbeat_task_handle;
                if(heartbeat_task_handle != NULL) {
                    vTaskSuspend(heartbeat_task_handle);
                    //printf("[DEBUG] Heartbeat task suspended in DEEP_SLEEP_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_STEP_COUNT
                /* 挂起步数统计任务 */
                extern TaskHandle_t rtos_step_count_task_handle;
                if(rtos_step_count_task_handle != NULL) {
                    vTaskSuspend(rtos_step_count_task_handle);
                    //printf("[DEBUG] Step count task suspended in DEEP_SLEEP_STATE\n");
                }
#endif

#if DEEPSLEEP_SUSPEND_PPG && ENABLE_PPG_SENSOR
                /* 停止 PPG 心率传感器任务 */
                /* 使用 set_ppg_mode_by_health_monitor_with_param(0) 关闭 PPG */
                extern void set_ppg_mode_by_health_monitor_with_param(uint8_t mode);
                set_ppg_mode_by_health_monitor_with_param(0);  // 0 = 关闭PPG
                //printf("[DEBUG] PPG task stopped in DEEP_SLEEP_STATE\n");

                /* 通知 CM33-NS 暂停自动健康监测 */
                core_data_exchange_cm55_send_auto_health_pause();
#endif

#if DEEPSLEEP_SUSPEND_AT_UART && ENABLE_AT_COMMAND_SYSTEM
                /* 挂起 AT UART 任务 (需要添加全局句柄) */
                // extern TaskHandle_t at_uart_task_handle;
                // if(at_uart_task_handle != NULL) {
                //     vTaskSuspend(at_uart_task_handle);
                //     //printf("[DEBUG] AT UART task suspended in DEEP_SLEEP_STATE\n");
                // }
                // 注意：AT UART 任务目前没有全局句柄，如需挂起需要先在 main.c 中添加
#endif

#endif /* ENABLE_DEEPSLEEP_TASK_SUSPEND */
                //在进入深度睡眠前禁用触摸输入设备
                // extern lv_indev_t* indev_touchpad;
                // if(indev_touchpad != NULL) {
                //     lv_indev_enable(indev_touchpad, false);
                //     printf("[DEBUG] Touch input device disabled in DEEP_SLEEP_STATE\n");
                // }
                // // 在进入深度睡眠前禁用触摸中断，防止误唤醒
                // Cy_GPIO_SetInterruptMask(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, 0); // 禁用GPIO中断
                // NVIC_DisableIRQ(CYBSP_TP_INT_IRQ);  // 禁用NVIC中断
                // printf("[DEBUG] Touch interrupt disabled in DEEP_SLEEP_STATE\n");
                //Cy_SysLib_Delay(500);//睡前加的延时，试一试是否能防止卡死问题20251219，加到500us都没效果
                //vTaskDelay(pdMS_TO_TICKS(500));  //睡前加的延时，试一试是否能防止卡死问题20251219，加到500us都没效果

                //清除GPIO端口的中断标志
                //Cy_GPIO_ClearInterrupt(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN);
                //清除NVIC（嵌套向量中断控制器）中的中断挂起标志
                //NVIC_ClearPendingIRQ(CYBSP_TP_INT_IRQ);

#if 1//deepsleep恢复切频率和VGLite关闭操作
                stat = vg_lite_close();
                if (VG_LITE_SUCCESS != stat)
                {
                    process_error((cy_rslt_t)stat, "VGLite close failed. STOP.");
                }
                gpu_enable = false;
                /* Disable GPU interrupt */
                Cy_GFXSS_Disable_GPU_Interrupt(base);
                /* Disable GPU interrupt in NVIC */
                NVIC_DisableIRQ(GFXSS_GPU_IRQ);

                result = Cy_GFXSS_DeInit(base, &gfx_context);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Gfxss deinitialization failed. STOP.");
                }
            #if 1//为了测试deepsleep唤醒失败原因，特意在deepsleep前增加sw1,sw2的中断配置
                /* Make sure the GPIO interrupt is properly configured before entering ULP */
                /* Clear any pending button interrupts */
                Cy_GPIO_ClearInterrupt(CYBSP_SW1_PORT, CYBSP_SW1_PIN);
                Cy_GPIO_ClearInterrupt(CYBSP_SW2_PORT, CYBSP_SW2_PIN);
                NVIC_ClearPendingIRQ(CYBSP_SW1_IRQ);
                NVIC_ClearPendingIRQ(CYBSP_SW2_IRQ);

                /* Ensure button interrupts are enabled before entering ULP mode */
                Cy_GPIO_SetInterruptMask(CYBSP_SW1_PORT, CYBSP_SW1_PIN, CY_GPIO_INTR_RISING);
                Cy_GPIO_SetInterruptMask(CYBSP_SW2_PORT, CYBSP_SW2_PIN, CY_GPIO_INTR_RISING);
                NVIC_EnableIRQ(CYBSP_SW1_IRQ);
            #endif
            #if 1//切换频率到ULP
                /* Set ULP as System Active Power Profile */
                dpll_lp0_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);
                dpll_lp1_set_freq(DPLL_LP_OUTPUT_FREQ_ULP_HZ);

                status= Cy_SysPm_SystemEnterUlp();
                if (CY_SYSPM_SUCCESS != status)
                {
                    process_error((cy_rslt_t)result, "System enter ULP failed. STOP.");
                }

                /** Check if the system successfully entered ULP mode. */
                if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_ULP)
                {
                    /** Set the RRAM to ULP voltage mode for lower power
                     * consumption. */
                    Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_ULP);

                    /** Set the high-frequency clock (CLKHF) to no divide */
                    Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_NO_DIVIDE);

                    /** Set the peripheral clock divider for the debug UART */
                    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,CY_SYSCLK_DIV_16_BIT, 1U, UART_ULP_DIV);
                }
                
                SystemCoreClockUpdate();
                Cy_SysTick_Disable();
                Cy_SysTick_SetReload((configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - SET_VALUE);
                Cy_SysTick_Clear();
                Cy_SysTick_Enable();

                /* Update CLK divider for Debug UART as per core frequency */
                Cy_SysClk_PeriPclkDisableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CY_SYSCLK_DIV_16_BIT, DEBUG_UART_DIVIDER_NUM);
                Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CY_SYSCLK_DIV_16_BIT, DEBUG_UART_DIVIDER_NUM, UART_ULP_DIV);
                Cy_SysClk_PeriPclkEnableDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM, CY_SYSCLK_DIV_16_BIT, DEBUG_UART_DIVIDER_NUM);

                /* Re-initialize the graphics subsystem as per updated clock */
                GFXSS_config.clockHz = Cy_SysClk_ClkHfGetFrequency(CY_CFG_SYSCLK_CLKHF1);
                GFXSS_config.gpu_cfg->enable = false;
            #endif
            #if 1//重启GFXSS
                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.
                 */
                reset_frame_buffer();//清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）

                result = Cy_GFXSS_Init(base, &GFXSS_config, &gfx_context);
                if (CY_GFX_SUCCESS != result)
                {
                    process_error((cy_rslt_t)result, "Gfxss re-initialization failed. STOP.");
                }
                /* Enable GPU interrupt */
                Cy_GFXSS_Enable_GPU_Interrupt(base);
                /* Enable GPU interrupt in NVIC */
                NVIC_EnableIRQ(GFXSS_GPU_IRQ);
            #endif
            #if 0//lvgl demo都无这部分代码的，不知道哪里来的
                cur = lv_display_get_default();
                if (NULL != cur)
                {
                    /* Switch to CPU display */
                    lv_display_set_default(disp_cpu);
                }
                else
                {
                    CY_ASSERT(0);
                }
            #endif
            #if 0//如果只切ulp应该不用灭屏
                /* Display ui_LPScreen */
                brightness = MIN_BRIGHTNESS_PERCENT;
                mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(brightness));
                mtb_display_co5300_off(&base->GFXSS_MIPIDSI);
                /* display_is_on = false; */  /* 暂时无用 */
            #endif
            #if 0//之前只有ulp当作休眠用，所以菜要关wifi关蓝牙电源
                //printf("close 3v3,bt,wifi\r\n");
                /* Turn off CYBSP_3V3_EN (P5[0]) */
                //Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 0U);//先不关电，怕唤醒后屏不亮
                /* Turn off CYBSP_BT_POWER (P13[5]) */
                //Cy_GPIO_Write(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, 0U);
                /* Configure and turn off CYBSP_BT_POWER (P13[5]) with pull-down resistor */
                //Cy_GPIO_Pin_FastInit(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN,
                //                     CY_GPIO_DM_PULLDOWN, 0U, HSIOM_SEL_GPIO);
                /* Turn off WL_REG_ON (P16[1]) */
                Cy_GPIO_Write(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN, 0U);
            #endif
            #if 0  // 屏蔽_ui_screen_change
                /* 安全检查 UI 对象 */
                if (ui_LPScreen != NULL && lv_obj_is_valid(ui_LPScreen)) {
                    _ui_screen_change(&ui_LPScreen, LV_SCR_LOAD_ANIM_FADE_ON, RESET_VALUE, RESET_VALUE, &ui_LPScreen_screen_init);
                } else {
                    //printf("Warning: ui_LPScreen is NULL or invalid, skipping screen change\r\n");
                }
                /* Resume increment of internal tick counter used by LVGL */
                s_lvgl_initialized = true;
            #endif
#endif
                //printf("In DEEP_SLEEP_STATE;\n");
                /* Reset/restart the input_inactivity_timer */
                //xTimerStart(input_inactivity_timer, RESET_VALUE);//屏蔽的话，deepsleep下就算再等30秒都不会进入hibernate
#if defined(POWER_MODE_HP_LP_ULP)
                /* 模式1: 停止LP->ULP定时器（如果从LP跳转过来的） */
                xTimerStop(lp_to_ulp_timer, RESET_VALUE);
#endif
                /* System Domain Idle Power Mode Configuration */
                /* ========================================================
                 * 配置DeepSleep唤醒源
                 * 触摸中断引脚 P21[2] (CYBSP_TP_INT) 配置为唤醒源
                 * ======================================================== */
                // 确保触摸中断已清除并启用
                Cy_GPIO_ClearInterrupt(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN);
                NVIC_ClearPendingIRQ(CYBSP_TP_INT_IRQ);
                NVIC_EnableIRQ(CYBSP_TP_INT_IRQ);
                //printf("[DEEPSLEEP] Touch interrupt enabled as wake source\n");
                
                Cy_SysPm_SetDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP);
                /* System SRAM (SoCMEM) Idle Power Mode Configuration */
                Cy_SysPm_SetSOCMEMDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP);
                /* Allow CPU to go DeepSleep */
                mtb_hal_syspm_unlock_deepsleep();
                xTimerStart(lp_task_timer, RESET_VALUE);//通过定期唤醒，系统可以检查各种状态，如电池电量、传感器数据等
                //在保持低功耗的同时，确保系统不会完全"死机"，仍能响应某些事件
                break;

            /* System DeepSleep */
            case HIBERNATE_STATE:
#if ENABLE_HIBERNATE_SHUTDOWN
                /* 统一收敛到 power.c 的 Hibernate 入口 */
                power_enter_hibernate_mode();
                /* 不应该执行到这里 */
                vTaskSuspend(rtos_app_task_handle);
#else
               // printf("Ready in HIBERNATE_STATE;\n");
               //关闭wifi，BT
                Cy_GPIO_Write(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN, 0U);
                Cy_GPIO_Write(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, 0U);
            #if ENABLE_MOTOR_VIBRATOR
                /* 在进入休眠前震动2秒作为提示 */
                motor_vibrator_result_t vibrator_result = motor_vibrator_vibrate_for_time(500);
                if (MOTOR_VIBRATOR_SUCCESS != vibrator_result)
                {
                    //printf("[APP_STATE] WARNING: Motor vibrator start failed: %d\r\n", vibrator_result);
                }
                Cy_SysLib_Delay(500);//让马达震动完再关机
            #endif
                vTaskSuspend(clock_task_handle);//暂停时钟任务
                // vTaskSuspend(rtos_step_count_task_handle);//步数统计任务 - Disabled to avoid duplication
#if 1
                /* Reset frame buffers before switching to different application
                 * state for smoother UI transition.清空两个显示帧缓冲区（disp_buf1 和disp_buf2）的内容，将它们重置为初始状态（全零）
                 */
                //reset_frame_buffer();//反正都要重启，这个清理要不要都行；
                // printf("[DEBUG] Calling mtb_display_co5300_off then sleep_in\n");
                mtb_display_co5300_off(&base->GFXSS_MIPIDSI);  // 先关闭显示，提供视觉灭屏效果
                /* display_is_on = false; */  /* 暂时无用 */
                lv_indev_enable(indev_touchpad, false);///////brz
                
                Cy_SysLib_Delay(120);  // 短暂延迟，确保显示已关闭
                mtb_display_co5300_sleep_in(&base->GFXSS_MIPIDSI);  // 再进入睡眠模式，实现最低功耗
               // printf("[DEBUG] Display turned off and slept in, continuing to CPU sleep\n");
                Cy_SysLib_Delay(100);
#endif
                /* Disable DC interrupt in NVIC */
                NVIC_DisableIRQ(GFXSS_DC_IRQ);
                /* Disable GPU interrupt */
                Cy_GFXSS_Disable_GPU_Interrupt(base);
                /* Disable GPU interrupt in NVIC */
                NVIC_DisableIRQ(GFXSS_GPU_IRQ);

                //printf("Power Mode: System Hibernate.\r\n");
                //printf("In HIBERNATE_STATE;\n");
                //Cy_SysLib_Delay(100);

                /* Print current time before entering Hibernate */
                cy_stc_rtc_config_t hibernate_time;
                Cy_RTC_GetDateAndTime(&hibernate_time);
                printf("[INFO] "); printf("[HIBERNATE] Time before entering hibernate: 20%02lu-%02lu-%02lu %02lu:%02lu:%02lu\r\n",
                       hibernate_time.year, hibernate_time.month, hibernate_time.date,
                       hibernate_time.hour, hibernate_time.min, hibernate_time.sec);

                /* Ensure all UART transmission is complete before
                 * proceeding.
                 */
                while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
                /* Deinitialize UART for successful wake-up recovery;
                 * leaving it initialized may cause issues.
                 */
                Cy_SysLib_Delay(500);//让打印完成
                Cy_SCB_UART_DeInit(CYBSP_DEBUG_UART_HW);
                /* Configure the wakeup source for Hibernate mode.
                 * In this case, the system will wake up when PIN1 is pulled
                 * low.
                 */
                Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);

                /* Stop the LP to ULP timer if it's running (not needed in HIBERNATE mode) */
                xTimerStop(lp_to_ulp_timer, RESET_VALUE);

                Cy_SysPm_SystemEnterHibernate();
                /*Should never reach here*/
                vTaskSuspend(rtos_app_task_handle);

                // result = (cy_en_gfx_status_t)Cy_MIPIDSI_EnterULPM(&base->GFXSS_MIPIDSI);
                // if (CY_GFX_SUCCESS != result)
                // {
                //     process_error((cy_rslt_t)result, "Entering ULPS mode failed. STOP.");
                // }
#endif
                break;
        }
        display_active_timeout = false;
        state_change_complete = true;
        xSemaphoreGive(lvgl_mutex);
    }
    

#if ENABLE_CORE_DATA_EXCHANGE_cm55
{
core_power_state_t new_state =
    (state == HIGH_PERFORMANCE_STATE) ? CORE_POWER_STATE_HP :
    (state == LOW_POWER_STATE)        ? CORE_POWER_STATE_LP :
    (state == ULTRA_LOW_POWER_STATE)  ? CORE_POWER_STATE_ULP :
    (state == DEEP_SLEEP_STATE)       ? CORE_POWER_STATE_DEEP_SLEEP :
    (state == HIBERNATE_STATE)        ? CORE_POWER_STATE_HIBERNATE :
    CORE_POWER_STATE_HP;
    core_power_state_t old_state = core_data_exchange_cm55_get_power_state();
if (new_state != old_state) {
    printf("[INFO] "); printf("[APP_STATE] Notifying power state change: %d -> %d\r\n",
           old_state, new_state);
    cy_rslt_t result = core_data_exchange_cm55_send_power_state(new_state, old_state);
    if (result != CY_RSLT_SUCCESS) {
        printf("[ERROR] "); printf("[APP_STATE] ERROR: core_data_exchange send failed: 0x%08lX\r\n", result);
    }    
}
}
#endif
}

/*******************************************************************************
* Function Name: input_inactivity_timer_callback
********************************************************************************
* Summary:
*  Timer callback to handle touch inactivity on smartwatch round display.
*
* Parameters:
*  timer: not used
*
* Return:
*  void
*
*******************************************************************************/
void input_inactivity_timer_callback(TimerHandle_t timer)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (current_screen_id == SCREEN_FIRMWARE_UPDATE) return;
    CY_UNUSED_PARAMETER(timer);
    //active_state = (HIGH_PERFORMANCE_STATE == active_state) ? LOW_POWER_STATE : ULTRA_LOW_POWER_STATE;//原来是用这句的
    //active_state = (HIGH_PERFORMANCE_STATE == active_state) ? DEEP_SLEEP_STATE : HIBERNATE_STATE;
    //active_state = (HIGH_PERFORMANCE_STATE == active_state) ? DEEP_SLEEP_STATE : HIGH_PERFORMANCE_STATE;
    //active_state = (HIGH_PERFORMANCE_STATE == active_state) ? LOW_POWER_STATE : HIGH_PERFORMANCE_STATE;
    
#if defined(POWER_MODE_HP_LP_ULP)
    /* 模式1: HP -> LP，其他 -> HP */
    if (HIGH_PERFORMANCE_STATE == active_state) {
        active_state = LOW_POWER_STATE;
    } else {
        // 如果当前不是HP模式，可能是用户手动切换到了其他模式，返回HP模式
        active_state = HIGH_PERFORMANCE_STATE;
    }
#elif defined(POWER_MODE_HP_DEEPSLEEP)
    /* 模式2: HP -> Deepsleep，其他 -> HP */
    if (HIGH_PERFORMANCE_STATE == active_state) {
        active_state = DEEP_SLEEP_STATE;
    } else {
        active_state = HIGH_PERFORMANCE_STATE;
    }
#else /* POWER_MODE_HP_SCREEN_OFF */
    /* 模式3: 仅屏幕休眠，不切换功耗状态 */
    if (HIGH_PERFORMANCE_STATE == active_state) {
        /* 保持HP状态，只关闭屏幕 */
        printf("[SCREEN_OFF] 30秒无操作，关闭屏幕显示\n");
        screen_off_only = true;  /* 设置屏幕关闭标志 */
        /* active_state 保持 HIGH_PERFORMANCE_STATE */
    } else {
        /* 如果当前不是HP，返回HP */
        active_state = HIGH_PERFORMANCE_STATE;
        screen_off_only = false;  /* 清除屏幕关闭标志 */
    }
#endif

  printf("[DEBUG] "); printf("[DEBUG] input_inactivity_timer_callback to enter active_state=%d mode\n\r",active_state);
    display_active_timeout = true;

    //printf("display_active_timeout = true;\n");
    //mtb_display_co5300_off(&base->GFXSS_MIPIDSI);

    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE, eNoAction, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

// 新增：LP模式下10秒后进入ULP模式的定时器回调函数
void lp_to_ulp_timer_callback(TimerHandle_t timer)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    CY_UNUSED_PARAMETER(timer);

    // 当LP模式持续10秒后，切换到ULP模式
    if (LOW_POWER_STATE == active_state) {
        active_state = ULTRA_LOW_POWER_STATE;
    }

    display_active_timeout = true;

    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE, eNoAction, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void turn_off_screen(void)//把库接口co5300 off封装给power使用
{
    mtb_display_co5300_off(&base->GFXSS_MIPIDSI);  // 先关闭显示，提供视觉灭屏效果
    Cy_SysLib_Delay(120);  // 短暂延迟，确保显示已关闭
    mtb_display_co5300_sleep_in(&base->GFXSS_MIPIDSI);  // 再进入睡眠模式，实现最低功耗
    Cy_SysLib_Delay(100);
    screen_off_only = false;
    lv_indev_enable(indev_touchpad, false);///////brz
}

/*******************************************************************************
* Function Name: input_inactivity_timer_start
********************************************************************************
* Summary:
*  Initializes and starts the timer to handle touch inactivity on smartwatch
*  round display.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
BaseType_t input_inactivity_timer_start(void)
{
    BaseType_t result = pdFAIL;

    /* Create timer to track no input activity on display (30秒无操作定时器，两种模式都需要) */
    input_inactivity_timer = xTimerCreate(INPUT_INACTIVITY_TIMER_NAME,
                                          pdMS_TO_TICKS(SCREEN_TIMEOUT_MS),  // 30秒
                                          pdFALSE, NULL,
                                          input_inactivity_timer_callback);

#if defined(POWER_MODE_HP_LP_ULP)
    /* 模式1: 创建LP到ULP的10秒定时器 */
    lp_to_ulp_timer = xTimerCreate("LP to ULP Timer",
                                   pdMS_TO_TICKS(10000),  // 10秒
                                   pdFALSE, NULL,
                                   lp_to_ulp_timer_callback);
#endif

    /* Handle input_inactivity_timer creation error */
#if defined(POWER_MODE_HP_LP_ULP)
    if (NULL != input_inactivity_timer && NULL != lp_to_ulp_timer)
#else
    if (NULL != input_inactivity_timer)
#endif
    {
        /* Start the input inactivity timer */
        result = xTimerStart(input_inactivity_timer, RESET_VALUE);
    }

    return result;
}

/*******************************************************************************
* Function Name: screen_timeout_timer_stop
********************************************************************************
* Summary:
*  停止屏幕关闭倒计时定时器（用于OTA升级等场景）
*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
void screen_timeout_timer_stop(void)
{
    if (input_inactivity_timer != NULL)
    {
        xTimerStop(input_inactivity_timer, RESET_VALUE);
        printf("[INFO] "); printf("[SCREEN_TM] STOP\n");
    }
}

/*******************************************************************************
* Function Name: screen_timeout_timer_start
********************************************************************************
* Summary:
*  恢复屏幕关闭倒计时定时器（OTA完成后调用）
*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
void screen_timeout_timer_start(void)
{
    if (input_inactivity_timer != NULL)
    {
        xTimerStart(input_inactivity_timer, RESET_VALUE);
        printf("[INFO] "); printf("[SCREEN_TM] START\n");
    }
}

//这是按键切换功耗的测试代码
#if ENABLE_BUTTON_HIBERNATE_TEST
//#elif defined(W4P3INCH_DISP)
/*******************************************************************************
* Function Name: user_button_1_interrupt_handler
********************************************************************************
* Summary:
*  User button 1 emulates touch to wake up functionality for the 7-inch RPi 
*  display. The USER BTN1 button cycles through three application states: 
*  high-performance screen, low-power always-on screen, and system deep sleep, 
*  with each press transitioning to the next mode.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void user_button_1_interrupt_handler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    static TickType_t last_isr_time = 0;

    if (Cy_GPIO_GetInterruptStatus(CYBSP_SW1_PORT, CYBSP_SW1_PIN))
    {
        Cy_GPIO_ClearInterrupt(CYBSP_SW1_PORT, CYBSP_SW1_PIN);
        NVIC_ClearPendingIRQ(CYBSP_SW1_IRQ);

        TickType_t now = xTaskGetTickCountFromISR();
        if ((now - last_isr_time) > pdMS_TO_TICKS(CYBSP_SW1_ISR_MIN_GAP_MS))
        {
            last_isr_time = now;
            if ((Cy_GPIO_Read(CYBSP_SW1_PORT, CYBSP_SW1_PIN)))
            {

                switch (active_state)
                {
                    case HIGH_PERFORMANCE_STATE:
                        printf("[INFO] "); printf("user_button_1_interrupt_handler: HIGH_PERFORMANCE_STATE\r\n");
#if defined(POWER_MODE_HP_SCREEN_OFF)
                        /* HP_SCREEN_OFF 模式：检查是否仅屏幕关闭，如果是则先亮屏 */
                        extern volatile bool screen_off_only;
                        if (screen_off_only)
                        {
                            /* 屏幕已关闭，按键唤醒亮屏 */
                            printf("[INFO] "); printf("[BTN_WAKEUP] SW1: Screen OFF -> ON\r\n");
                            screen_off_only = false;
                            
                            /* 重置30秒定时器 */
                            extern TimerHandle_t input_inactivity_timer;
                            if (input_inactivity_timer != NULL) {
                                xTimerResetFromISR(input_inactivity_timer, &xHigherPriorityTaskWoken);
                            }
                            
                            /* 通知状态管理任务亮屏（复用 HIGH_PERFORMANCE_STATE 处理） */
                            break; /* 保持 HIGH_PERFORMANCE_STATE，不切换状态 */
                        }
#endif /* POWER_MODE_HP_SCREEN_OFF */
                        if(active_state!=LOW_POWER_STATE)
                            {
                                active_state = LOW_POWER_STATE;
                                printf("[INFO] "); printf("active_state = LOW_POWER_STATE;\r\n");
                            }
                            
                        break;

                    case LOW_POWER_STATE:
                        printf("[INFO] "); printf("user_button_1_interrupt_handler: LOW_POWER_STATE\r\n");
                        if(active_state!=ULTRA_LOW_POWER_STATE)
                            {
                                active_state = ULTRA_LOW_POWER_STATE;
                                printf("[INFO] "); printf("active_state = ULTRA_LOW_POWER_STATE;\r\n");
                            }

                        break;

                    case ULTRA_LOW_POWER_STATE:
                        printf("[INFO] "); printf("user_button_1_interrupt_handler: ULTRA_LOW_POWER_STATE\r\n");
                        if(active_state!=DEEP_SLEEP_STATE)
                            {
                                active_state = DEEP_SLEEP_STATE;
                                printf("[INFO] "); printf("active_state = DEEP_SLEEP_STATE;\r\n");
                            }
                        break;

                    case DEEP_SLEEP_STATE:
                        printf("[INFO] "); printf("user_button_1_interrupt_handler: DEEP_SLEEP_STATE\r\n");
                        if(active_state!=HIBERNATE_STATE)
                            {
                                active_state = HIBERNATE_STATE;
                                printf("[INFO] "); printf("active_state = HIBERNATE_STATE;\r\n");
                            }
                        break;

                    case HIBERNATE_STATE:
                        printf("[INFO] "); printf("user_button_1_interrupt_handler: HIBERNATE_STATE\r\n");
                            {
                                active_state = HIGH_PERFORMANCE_STATE;
                                printf("[INFO] "); printf("active_state = HIGH_PERFORMANCE_STATE;\r\n");
                            }
                        break;
                }
                xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE,
                        eNoAction, &xHigherPriorityTaskWoken);
            }

        }

        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
#endif


/*******************************************************************************
* Function Name: app_state_manager_task
********************************************************************************
* Summary:
*  This FreeRTOS task manages different application states.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void app_state_manager_task(void *arg)
{
    CY_UNUSED_PARAMETER(arg);

    for (;;)
    {
        // 等待任务通知，当有状态变化时继续执行
        if (pdPASS == xTaskNotifyWait(RESET_VALUE, RESET_VALUE, NULL, portMAX_DELAY))
        {
#if defined(MTB_DISPLAY_CO5300)
            /* Suspend frame transfer task applicable to 1.43 inch
             * command mode display 
             */
            vTaskSuspend(rtos_frame_tx_task_handle);
#endif /* MTB_DISPLAY_CO5300 */
           // printf("[DEBUG] app_state_manager_task to enter active_state=%d mode\n\r",active_state);
            switch (active_state)
            {
                case HIGH_PERFORMANCE_STATE:
                case LOW_POWER_STATE:
                case DEEP_SLEEP_STATE:
                    // 这些状态需要帧传输任务参与
                    app_state_update(active_state);
#if defined(MTB_DISPLAY_CO5300)
                    vTaskResume(rtos_frame_tx_task_handle);
#endif /* MTB_DISPLAY_CO5300 */
                    break;

                case ULTRA_LOW_POWER_STATE:
                    // ULP状态更新系统功耗模式，但不恢复帧传输任务（保持挂起状态以节省功耗）
                    app_state_update(active_state);
                    break;

                case HIBERNATE_STATE:
                    // 休眠状态只需要更新系统状态，不涉及显示相关任务
                    app_state_update(active_state);
                    break;
            }
        }
    }
}

/* [] END OF FILE */
