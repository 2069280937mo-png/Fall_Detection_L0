/*******************************************************************************
 * @file        i2c_controller.c
 * @brief       I2C控制器实现 (CM33-NS 专用版，包含PPG I2C)
 * @author      liangxiaohu
 * @version     1.1.0
 * @date        2026-03-12
 *
 * @details     该文件实现I2C控制器功能，用于以下外设通信：
 *              - LSM6DS3TR 六轴传感器 (CYBSP_I2C_CONTROLLER_HW)
 *              - PPG心率传感器 (PPG_I2C_CONTROLLER_HW)
 * @note        该I2C总线被多个外设共享
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15  liangxiaohu     1.0.0     初始创建，从 main.c 分离
 *  2026-03-12  liangxiaohu     1.1.0     添加PPG I2C硬件初始化支持
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 * Header Files
 ******************************************************************************/
#include <stdio.h>
#include "main.h"
#include "i2c_controller_cm33ns.h"
#include "log_control_cm33ns.h"
#include "cybsp.h"
#include "cycfg_peripherals.h"
#include "cycfg_pins.h"
#include "cycfg_routing.h"

/*******************************************************************************
 * Global Variables
 ******************************************************************************/
/* I2C 上下文变量 - 用于显示屏、LSM6DS3TR、MMC5603NJ等设备 */
cy_stc_scb_i2c_context_t disp_sensor_i2c_context;

/* PPG I2C 上下文变量 - 用于心率传感器 */
cy_stc_scb_i2c_context_t ppg_i2c_context;

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/
/* I2C中断回调函数声明 */
static void disp_sensor_i2c_interrupt_callback(void);

#if ENABLE_PPG_SENSOR_cm33ns
/* PPG I2C中断回调函数声明 */
static void ppg_i2c_interrupt_callback(void);
#endif

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/**
 * @fn          void disp_sensor_i2c_interrupt_callback(void)
 *******************************************************************************
 * @brief       I2C中断回调函数
 * @details     调用I2C硬件中断处理函数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
static void disp_sensor_i2c_interrupt_callback(void)
{
    /* 调用I2C硬件中断处理函数 */
    Cy_SCB_I2C_Interrupt(CYBSP_I2C_CONTROLLER_HW, &disp_sensor_i2c_context);
}

/**
 * @fn          cy_rslt_t init_i2c_controller(void)
 *******************************************************************************
 * @brief       初始化I2C总线控制器 (CM33-NS 专用版，包含PPG I2C)
 * @details     初始化PSOC I2C硬件模块，用于以下外设通信：
 *              - CYBSP_I2C_CONTROLLER_HW: LSM6DS3TR 六轴传感器
 *              - PPG_I2C_CONTROLLER_HW: PPG心率传感器 (新增)
 *              配置流程：
 *              1. 调用 Cy_SCB_I2C_Init() 初始化I2C硬件为I2C主模式
 *              2. 配置I2C中断优先级为3
 *              3. 注册中断回调函数
 *              4. 使能I2C模块
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_I2C_PERIPHERALS_cm33ns=1 时执行
 *              使用共享上下文 disp_sensor_i2c_context 和 ppg_i2c_context
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-03-12
 *******************************************************************************/
cy_rslt_t init_i2c_controller(void)
{
#if ENABLE_I2C_PERIPHERALS_cm33ns
    cy_rslt_t result;

    LOG_INFO_CM33NS("[CM33-NS] Initializing I2C controllers...\r\n");

    /*===========================================================================================*/
#if ENABLE_LSM6DS3TR_SENSOR_cm33ns || ENABLE_I2C_FINDER_TASK_cm33ns
    /* Configure I2C pins - set HSIOM to connect to SCB0 I2C */
    LOG_INFO_CM33NS("[CM33-NS] Configuring I2C pins (P8[0]=SCL, P8[1]=SDA)...\r\n");
    /* Set HSIOM to SCB0 I2C mode first (before Pin_Init to override default GPIO mode) */
    Cy_GPIO_SetHSIOM(CYBSP_I2C_SCL_PORT, CYBSP_I2C_SCL_PIN, P8_0_SCB0_I2C_SCL);
    Cy_GPIO_SetHSIOM(CYBSP_I2C_SDA_PORT, CYBSP_I2C_SDA_PIN, P8_1_SCB0_I2C_SDA);
    /* Initialize pins with I2C configuration */
    Cy_GPIO_Pin_Init(CYBSP_I2C_SCL_PORT, CYBSP_I2C_SCL_PIN, &CYBSP_I2C_SCL_config);
    Cy_GPIO_Pin_Init(CYBSP_I2C_SDA_PORT, CYBSP_I2C_SDA_PIN, &CYBSP_I2C_SDA_config);
    LOG_INFO_CM33NS("[CM33-NS] I2C pins configured for SCB0 (P8_0_SCB0_I2C_SCL, P8_1_SCB0_I2C_SDA)\r\n");

    /* 初始化LSM6DS3TR传感器I2C硬件 (用于六轴传感器等设备) */
    result = Cy_SCB_I2C_Init(CYBSP_I2C_CONTROLLER_HW, &CYBSP_I2C_CONTROLLER_config, &disp_sensor_i2c_context);
    if (CY_SCB_I2C_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("[CM33-NS] LSM/Sensor I2C Init failed: 0x%08lX\r\n", result);
        return result;
    }

    /* 配置显示和传感器I2C中断 */
    cy_stc_sysint_t disp_sensor_i2c_irq_cfg = {
        .intrSrc      = CYBSP_I2C_CONTROLLER_IRQ,
        .intrPriority = 3,
    };

    result = Cy_SysInt_Init(&disp_sensor_i2c_irq_cfg, &disp_sensor_i2c_interrupt_callback);
    if (CY_SYSINT_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("[CM33-NS] LSM/Sensor I2C Interrupt Init failed: 0x%08lX\r\n", result);
        return result;
    }

    NVIC_EnableIRQ(disp_sensor_i2c_irq_cfg.intrSrc);

    /* 启用显示和传感器I2C */
    Cy_SCB_I2C_Enable(CYBSP_I2C_CONTROLLER_HW);

    LOG_INFO_CM33NS("[CM33-NS] LSM/Sensor I2C controller initialized successfully\r\n");
#endif
    /*===========================================================================================*/
#if ENABLE_PPG_SENSOR_cm33ns
    /* 初始化PPG I2C硬件 (用于心率传感器) */
    result = Cy_SCB_I2C_Init(PPG_I2C_CONTROLLER_HW, &PPG_I2C_CONTROLLER_config, &ppg_i2c_context);
    if (CY_SCB_I2C_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("[CM33-NS] PPG I2C Init failed: 0x%08lX\r\n", result);
        return result;
    }

    /* 配置PPG I2C中断 */
    cy_stc_sysint_t ppg_i2c_irq_cfg = {
        .intrSrc      = PPG_I2C_CONTROLLER_IRQ,
        .intrPriority = 3,
    };

    result = Cy_SysInt_Init(&ppg_i2c_irq_cfg, &ppg_i2c_interrupt_callback);
    if (CY_SYSINT_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("[CM33-NS] PPG I2C Interrupt Init failed: 0x%08lX\r\n", result);
        return result;
    }

    NVIC_EnableIRQ(ppg_i2c_irq_cfg.intrSrc);

    /* 启用PPG I2C */
    Cy_SCB_I2C_Enable(PPG_I2C_CONTROLLER_HW);

    LOG_INFO_CM33NS("[CM33-NS] PPG I2C controller initialized successfully\r\n");
#endif
    /*===========================================================================================*/

    LOG_INFO_CM33NS("[CM33-NS] I2C controllers initialized successfully\r\n");
    return CY_SCB_I2C_SUCCESS;
#else
    return CY_SCB_I2C_SUCCESS;
#endif
}

#if ENABLE_PPG_SENSOR_cm33ns
/**
 * @fn          void ppg_i2c_interrupt_callback(void)
 *******************************************************************************
 * @brief       PPG I2C中断回调函数
 * @details     调用I2C硬件中断处理函数，处理PPG传感器I2C通信中断
 * @return      无
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-03-12
 *******************************************************************************/
static void ppg_i2c_interrupt_callback(void)
{
    /* 调用I2C硬件中断处理函数 */
    Cy_SCB_I2C_Interrupt(PPG_I2C_CONTROLLER_HW, &ppg_i2c_context);
}
#endif

/* [] END OF FILE */
