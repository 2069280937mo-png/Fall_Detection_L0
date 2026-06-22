/*******************************************************************************
 * @file        mtb_ctp_cst820.c
 * @brief       CST820电容触摸屏驱动实现
 * @author      liangxiaohu
 * @version     1.0.2
 * @date        2025-10-31
 *
 * @details     PSOC Edge E84的CST820电容触摸屏驱动实现，包括：
 *              - 低级I²C通信API（基于Cy_SCB_I2C_Master*系列函数）
 *              - 芯片初始化和复位序列
 *              - 触摸数据读取和解析
 *              - GPIO中断配置和处理（中断处理函数定义在lv_port_indev.c中）
 *              - 休眠/唤醒模式控制
 *              - 运行时诊断和统计
 * @note        使用低级I²C API确保通信可靠性，避免高级API的阻塞问题
 * @note        中断处理函数mtb_ctp_cst820_interrupt_handler定义在lv_port_indev.c中，
 *              以支持LVGL的输入设备处理
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-09-19    liangxiaohu     1.0.0     初始创建，基于低级API实现
 *  2025-10-17    liangxiaohu     1.0.1     更新文件头和函数注释格式
 *  2025-10-31    AI Assistant    1.0.2     添加中断处理函数外部声明，修正中断注册函数调用
 * @endverbatim
 ******************************************************************************/

#include "mtb_ctp_cst820.h"
//#include "touch_handler.h"
#include "cy_syslib.h"
#include "cy_scb_i2c.h"
#include "cy_gpio.h"
#include <stdio.h>
#include <string.h>  // ✅ 添加string.h，提供memset等函数
#include "cycfg_pins.h"
#include "lv_conf.h"  /* For LV_ATTRIBUTE_FAST_MEM */
#include "log_control.h"

/** 全局驱动配置指针 */
static mtb_ctp_cst820_config_t* g_cst820_config = NULL;

/** 外部中断处理函数声明（在lv_port_indev.c中实现） */
extern void mtb_ctp_cst820_interrupt_handler(void);

/** 内部函数声明 */
static cy_en_scb_i2c_status_t cst820_i2c_write_reg(uint8_t reg_addr, uint8_t value);
static cy_en_scb_i2c_status_t cst820_i2c_read_reg(uint8_t reg_addr, uint8_t* value);
static cy_en_scb_i2c_status_t cst820_i2c_read_buffer(uint8_t reg_addr, uint8_t* buffer, uint8_t length);

/** 正常工程的I²C操作函数（完全基于低级API） */
static uint32_t CST820_Sensor_I2C_Write(uint8_t i2c_addr, uint8_t reg,
                          uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    if (NULL == g_cst820_config) {
        return CY_SCB_I2C_BAD_PARAM;
    }

    // ST + ADDR/W + reg + DATA + sp
    status = Cy_SCB_I2C_MasterSendStart(g_cst820_config->scb_inst,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        g_cst820_config->i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        // 写寄存器地址
        status = Cy_SCB_I2C_MasterWriteByte(g_cst820_config->scb_inst, reg,
                          timeoutMs, g_cst820_config->i2c_context);

        // 写数据
        while (size > 0 && CY_SCB_I2C_SUCCESS == status)
        {
            status = Cy_SCB_I2C_MasterWriteByte(g_cst820_config->scb_inst, *bufp,
                     timeoutMs, g_cst820_config->i2c_context);
            --size;
            ++bufp;
        }
    }

    // 发送STOP
    Cy_SCB_I2C_MasterSendStop(g_cst820_config->scb_inst, timeoutMs,
            g_cst820_config->i2c_context);

    return status;
}

static uint32_t CST820_Sensor_I2C_Read(uint8_t i2c_addr, uint8_t reg,
                    uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_ACK;
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    if (NULL == g_cst820_config || NULL == bufp || size == 0) {
        return CY_SCB_I2C_BAD_PARAM;
    }

    // ST + ADDR/W + reg + restart + ADDR/R + DATA + sp
    status = Cy_SCB_I2C_MasterSendStart(g_cst820_config->scb_inst,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        g_cst820_config->i2c_context);

    if (CY_SCB_I2C_SUCCESS != status) {
        goto sensor_i2c_error;
    }

    status = Cy_SCB_I2C_MasterWriteByte(g_cst820_config->scb_inst, reg,
            timeoutMs, g_cst820_config->i2c_context);

    status = Cy_SCB_I2C_MasterSendReStart(g_cst820_config->scb_inst,
        i2c_addr, CY_SCB_I2C_READ_XFER, timeoutMs,
        g_cst820_config->i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        while (size > 0)
        {
            if (1 == size)
            {
                ack = CY_SCB_I2C_NAK;
            }
            status = Cy_SCB_I2C_MasterReadByte(g_cst820_config->scb_inst,
                    ack, (uint8_t *)bufp, timeoutMs,
                    g_cst820_config->i2c_context);

            if (CY_SCB_I2C_SUCCESS != status)
            {
                break;
            }
            --size;
            ++bufp;
        }
    }

sensor_i2c_error:
    // 发送STOP
    Cy_SCB_I2C_MasterSendStop(g_cst820_config->scb_inst, timeoutMs,
                             g_cst820_config->i2c_context);

    return status;
}

/*******************************************************************************
 * @fn          static cy_en_scb_i2c_status_t cst820_i2c_write_reg(uint8_t reg_addr, uint8_t value)
 *******************************************************************************
 * @brief       I²C写寄存器
 * @details     向CST820的指定寄存器写入单个字节数据，
 *              内部调用CST820_Sensor_I2C_Write()低级API实现
 * @param[in]   reg_addr  寄存器地址
 * @param[in]   value     写入值
 * @return      cy_en_scb_i2c_status_t  I²C操作状态
 *              - CY_SCB_I2C_SUCCESS: 写入成功
 *              - 其他: I²C通信错误
 * @note        函数内部包含调试日志输出，当前保留供未来sleep功能使用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
__attribute__((unused)) static cy_en_scb_i2c_status_t cst820_i2c_write_reg(uint8_t reg_addr, uint8_t value)
{
    uint32_t status;

    CST820_DEBUG("I2C Write: Reg=0x%02X, Val=0x%02X", reg_addr, value);

    // 使用正常工程的I²C写入方式
    status = CST820_Sensor_I2C_Write(MTB_CTP_CST820_I2C_SLAVE_ADDR, reg_addr, &value, 1, 1000);

    if (CY_SCB_I2C_SUCCESS == status) {
        CST820_DEBUG("I2C Write success: Reg=0x%02X, Val=0x%02X", reg_addr, value);
    } else {
        CST820_ERROR("I2C Write failed: Reg=0x%02X, Status=0x%02lX", reg_addr, status);
    }

    return (cy_en_scb_i2c_status_t)status;
}

/*******************************************************************************
 * @fn          static cy_en_scb_i2c_status_t cst820_i2c_read_reg(uint8_t reg_addr, uint8_t* value)
 *******************************************************************************
 * @brief       I²C读寄存器
 * @details     从CST820的指定寄存器读取单个字节数据，
 *              内部调用CST820_Sensor_I2C_Read()低级API实现
 * @param[in]   reg_addr  寄存器地址
 * @param[out]  value     读取值指针
 * @return      cy_en_scb_i2c_status_t  I²C操作状态
 *              - CY_SCB_I2C_SUCCESS: 读取成功
 *              - CY_SCB_I2C_BAD_PARAM: 参数错误
 *              - 其他: I²C通信错误
 * @note        函数内部包含调试日志输出
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_en_scb_i2c_status_t cst820_i2c_read_reg(uint8_t reg_addr, uint8_t* value)
{
    uint32_t status;

    CST820_DEBUG("I2C Read: Reg=0x%02X", reg_addr);

    if (NULL == value) {
        CST820_ERROR("I2C Read failed: value is NULL");
        return CY_SCB_I2C_BAD_PARAM;
    }

    // 使用正常工程的I²C读取方式
    status = CST820_Sensor_I2C_Read(MTB_CTP_CST820_I2C_SLAVE_ADDR, reg_addr, value, 1, 1000);

    if (CY_SCB_I2C_SUCCESS == status) {
        CST820_DEBUG("I2C Read success: Reg=0x%02X, Val=0x%02X", reg_addr, *value);
    } else {
        CST820_ERROR("I2C Read failed: Reg=0x%02X, Status=0x%02lX", reg_addr, status);
    }

    return (cy_en_scb_i2c_status_t)status;
}

/*******************************************************************************
 * @fn          static cy_en_scb_i2c_status_t cst820_i2c_read_buffer(uint8_t reg_addr, uint8_t* buffer, uint8_t length)
 *******************************************************************************
 * @brief       I²C读取缓冲区
 * @details     从CST820的指定寄存器开始连续读取多个字节数据，
 *              内部调用CST820_Sensor_I2C_Read()低级API实现
 * @param[in]   reg_addr  起始寄存器地址
 * @param[out]  buffer    数据缓冲区指针
 * @param[in]   length    读取长度（字节数）
 * @return      cy_en_scb_i2c_status_t  I²C操作状态
 *              - CY_SCB_I2C_SUCCESS: 读取成功
 *              - CY_SCB_I2C_BAD_PARAM: 参数错误
 *              - 其他: I²C通信错误
 * @note        常用于读取触摸数据（6字节连续寄存器）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_en_scb_i2c_status_t cst820_i2c_read_buffer(uint8_t reg_addr, uint8_t* buffer, uint8_t length)
{
    uint32_t status;

    //CST820_DEBUG("I2C Read Buffer: Reg=0x%02X, Len=%d", reg_addr, length);

    if (NULL == buffer || 0 == length) {
        return CY_SCB_I2C_BAD_PARAM;
    }

    // 使用正常工程的I²C读取方式
    status = CST820_Sensor_I2C_Read(MTB_CTP_CST820_I2C_SLAVE_ADDR, reg_addr, buffer, length, 1000);

    if (CY_SCB_I2C_SUCCESS == status) {
        //CST820_DEBUG("I2C Read Buffer success: %d bytes", length);
    } else {
        CST820_ERROR("I2C Read Buffer failed: Status=0x%02lX", status);
    }

    return (cy_en_scb_i2c_status_t)status;
}



//extern cy_stc_scb_i2c_context_t tp_i2c_context;  // CST820专用I²C上下文
/*
mtb_ctp_cst820_config_t ctp_cst820_cfg =
{
    .scb_inst    = CYBSP_TP_I2C_CONTROL_HW,
    .i2c_context = &tp_i2c_context,          // 使用专用I²C上下文
    .rst_port    = GPIO_PRT21,               // P21[1] - RST引脚
    .int_port    = GPIO_PRT21,               // P21[2] - INT引脚
    .rst_pin     = 1U,                       // P21[1]
    .int_pin     = 2U,                       // P21[2]
    .int_num     = ioss_interrupts_gpio_21_IRQn,   // P21[2] 中断
    .touch_event = false
};*/
//extern mtb_ctp_cst820_config_t ctp_cst820_cfg;
#if 0
void LV_ATTRIBUTE_FAST_MEM mtb_ctp_cst820_interrupt_handler(void)
{
    static uint32_t interrupt_count = 0;

    // 🔥 立即清除GPIO中断标志（关键修复）
    if (g_cst820_config != NULL) {
        Cy_GPIO_ClearInterrupt(g_cst820_config->int_port, g_cst820_config->int_pin);
        interrupt_count++;
        CST820_INFO("*** CST820中断 #%lu ***", (unsigned long)interrupt_count);

        // 设置触摸事件标志，供主循环处理
        g_cst820_config->touch_event = true;
    } else {
        CST820_ERROR("中断处理: g_cst820_config 未初始化");
    }
}
#endif

/*
const cy_stc_gpio_pin_config_t int_pin_cfg =
{
    .outVal    = 0,
    .driveMode = CY_GPIO_DM_PULLUP,
    .hsiom     = HSIOM_SEL_GPIO,
    .intEdge   = CY_GPIO_INTR_FALLING,
    .intMask   = 1,
    .vtrip     = CY_GPIO_VTRIP_CMOS,
    .slewRate  = CY_GPIO_SLEW_FAST,
    .driveSel  = CY_GPIO_DRIVE_1_2,
    .vregEn    = 0,
    .ibufMode  = 0,
    .vtripSel  = 0,
    .vrefSel   = 0,
    .vohSel    = 0,
    .pullUpRes = CY_GPIO_PULLUP_RES_1100,
    .nonSec    = 1,
};*/




#if 1

/*******************************************************************************
 * @fn          cy_rslt_t cst820_init(mtb_ctp_cst820_config_t* config)
 *******************************************************************************
 * @brief       CST820触控芯片初始化
 * @details     执行以下初始化操作：
 *              1. 保存配置参数到全局变量
 *              2. 初始化并复位CST820芯片（10ms低电平，50ms恢复）
 *              3. 配置中断引脚为上拉输入，下降沿触发
 *              4. 注册NVIC中断处理函数（优先级7）
 *              5. 使能GPIO和NVIC中断
 *              6. 验证芯片通信（读取Chip ID）
 * @param[in]   config  驱动配置结构体指针，包含I²C、GPIO等硬件配置
 * @return      cy_rslt_t  初始化结果
 *              - CY_RSLT_SUCCESS: 初始化成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或配置失败
 * @note        需要在I²C初始化完成后调用，复位延时约60ms
 * @warning     复位期间会阻塞，不适合在中断中调用
 * @par         示例
 * @code
 *              mtb_ctp_cst820_config_t cst820_cfg = {
 *                  .scb_inst = SCB3,
 *                  .i2c_context = &i2c_context,
 *                  .rst_port = GPIO_PRT21,
 *                  .int_port = GPIO_PRT21,
 *                  .rst_pin = 1U,
 *                  .int_pin = 2U,
 *                  .int_num = ioss_interrupts_gpio_21_IRQn
 *              };
 *              cy_rslt_t result = cst820_init(&cst820_cfg);
 * @endcode
 * @see         cst820_read_chip_id(), cst820_get_touch_data()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_init(mtb_ctp_cst820_config_t* config)
{
    CST820_INFO("==================== CST820 精简初始化开始 ====================");

    if (NULL == config) {
        CST820_ERROR("初始化失败: 配置参数为空");
        return CY_RSLT_TYPE_ERROR;
    }

    g_cst820_config = config;
    g_cst820_config->touch_event = false;

    // 初始化复位引脚并执行复位
    CST820_INFO("初始化复位引脚并执行复位...");
    Cy_GPIO_Pin_FastInit(g_cst820_config->rst_port, g_cst820_config->rst_pin,
                         CY_GPIO_DM_STRONG, 1, HSIOM_SEL_GPIO);

    // 执行简单复位序列
    Cy_GPIO_Write(g_cst820_config->rst_port, g_cst820_config->rst_pin, 0);
    //Cy_SysLib_Delay(10);  // 复位保持10ms
    vTaskDelay(pdMS_TO_TICKS(10));
    Cy_GPIO_Write(g_cst820_config->rst_port, g_cst820_config->rst_pin, 1);
    //Cy_SysLib_Delay(50);  // 等待复位完成
    vTaskDelay(pdMS_TO_TICKS(50));

#if 0

    // 配置触摸中断引脚为输入模式
    LOG_INFO("Configuring touch interrupt pin...\r\n");
	#if 1
    //Cy_GPIO_Pin_FastInit(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, CY_GPIO_DM_PULLUP, 1, HSIOM_SEL_GPIO);

    // 配置GPIO中断 - 下降沿触发
    cy_stc_sysint_t tp_int_cfg = {
        .intrSrc = CYBSP_TP_INT_IRQ,
        .intrPriority = 3
    };
	#endif

    /* Initialize interrupt pin gpio */
    Cy_GPIO_Pin_Init(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, &int_pin_cfg);
    Cy_SysInt_Init(&tp_int_cfg, &mtb_ctp_cst820_interrupt_handler);





    // 注册中断服务函数
    //Cy_SysInt_Init(&intCfg, mtb_ctp_cst820_interrupt_handler);
    NVIC_EnableIRQ(CYBSP_TP_INT_IRQ);

    // 使能GPIO中断 - 下降沿触发
    Cy_GPIO_SetInterruptEdge(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, CY_GPIO_INTR_FALLING);
    Cy_GPIO_SetInterruptMask(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, 1);

    /* Enable global interrupts */
    __enable_irq();
#endif

#if 0//这是正常的配置
// 配置触摸中断引脚为输入模式
LOG_INFO("Configuring touch interrupt pin...\r\n");
Cy_GPIO_Pin_FastInit(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, CY_GPIO_DM_PULLUP, 1, HSIOM_SEL_GPIO);

// 配置GPIO中断 - 下降沿触发
cy_stc_sysint_t intCfg = {
	.intrSrc = CYBSP_TP_INT_IRQ,
	.intrPriority = 3
};

// 注册中断服务函数
Cy_SysInt_Init(&intCfg, mtb_ctp_cst820_interrupt_handler);
NVIC_EnableIRQ(CYBSP_TP_INT_IRQ);

// 使能GPIO中断 - 下降沿触发
Cy_GPIO_SetInterruptEdge(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, CY_GPIO_INTR_FALLING);
Cy_GPIO_SetInterruptMask(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN, 1);
#endif

#if 1
    // 初始化中断引脚 - 关键修复：使用上拉模式而不是高阻态
    CST820_INFO("初始化中断引脚...");
    Cy_GPIO_Pin_FastInit(g_cst820_config->int_port, g_cst820_config->int_pin,
                         CY_GPIO_DM_PULLUP, 1, HSIOM_SEL_GPIO);

    // 🔥 关键修复：确保GPIO中断配置在设置中断触发方式之前清除所有状态
    Cy_GPIO_ClearInterrupt(g_cst820_config->int_port, g_cst820_config->int_pin);

    // 设置中断触发方式 - 下降沿触发
    Cy_GPIO_SetInterruptEdge(g_cst820_config->int_port, g_cst820_config->int_pin, CY_GPIO_INTR_FALLING);

    // 暂时不启用GPIO中断，等系统中断注册完成后再启用
    Cy_GPIO_SetInterruptMask(g_cst820_config->int_port, g_cst820_config->int_pin, 0);

    // 注册并启用中断
    CST820_INFO("配置系统中断处理...");
    CST820_INFO("中断配置信息:");
    CST820_INFO("  端口: GPIO_PRT%d", (int)((uint32_t)g_cst820_config->int_port - (uint32_t)GPIO_PRT0) / sizeof(GPIO_PRT_Type));
    CST820_INFO("  引脚: %lu", g_cst820_config->int_pin);
    CST820_INFO("  中断号: %d", (int)g_cst820_config->int_num);

    cy_stc_sysint_t tp_int_cfg = {
        .intrSrc = g_cst820_config->int_num,
        .intrPriority = 3  // 🔥 优先级3：支持DeepSleep唤醒的最高可用优先级
    };

    CST820_INFO("注册中断处理函数...");
    cy_rslt_t sysint_result = Cy_SysInt_Init(&tp_int_cfg, mtb_ctp_cst820_interrupt_handler);
    CST820_INFO("Cy_SysInt_Init result: 0x%08X", (unsigned int)sysint_result);

    // 🔥 关键修复：先禁用，再启用，确保清理状态
    NVIC_DisableIRQ((IRQn_Type)tp_int_cfg.intrSrc);
    NVIC_ClearPendingIRQ((IRQn_Type)tp_int_cfg.intrSrc);
    NVIC_EnableIRQ((IRQn_Type)tp_int_cfg.intrSrc);
    CST820_INFO("✓ NVIC中断已启用");

    // 🔥 关键修复：NVIC启用后，再次清除GPIO中断状态并启用GPIO中断
    Cy_GPIO_ClearInterrupt(g_cst820_config->int_port, g_cst820_config->int_pin);
    Cy_GPIO_SetInterruptMask(g_cst820_config->int_port, g_cst820_config->int_pin, 1);
    CST820_INFO("✓ GPIO中断已启用");

    CST820_INFO("✓ 中断配置完成，等待触摸事件...");

    // 调试信息：打印中断配置状态
    uint32_t interrupt_mask = Cy_GPIO_GetInterruptMask(g_cst820_config->int_port, g_cst820_config->int_pin);
    CST820_INFO("中断屏蔽状态: %lu (1=启用)", interrupt_mask);

    uint32_t current_pin_state = Cy_GPIO_Read(g_cst820_config->int_port, g_cst820_config->int_pin);
    CST820_INFO("当前INT引脚状态: %lu", current_pin_state);
#endif

    CST820_INFO("等待芯片完全就绪...");
    vTaskDelay(pdMS_TO_TICKS(10));  // 增加10ms延时，确保芯片I2C通信完全准备好

    // 验证芯片通信是否正常
    uint8_t chip_id = 0;
    if (CY_RSLT_SUCCESS == cst820_read_chip_id(&chip_id)) {
        CST820_INFO("✓ 芯片通信验证成功");
    } else {
        CST820_WARN("⚠️ 芯片通信验证失败，但中断仍可正常工作");
    }

    CST820_INFO("==================== CST820 精简初始化成功 ====================");

    return CY_RSLT_SUCCESS;
}

#else
/**
 * @brief CST820驱动初始化
 */
cy_rslt_t cst820_init(mtb_ctp_cst820_config_t* config)
{
    CST820_INFO("==================== CST820 精简初始化开始 ====================");

    if (NULL == config) {
        CST820_ERROR("初始化失败: 配置参数为空");
        return CY_RSLT_TYPE_ERROR;
    }

    g_cst820_config = config;
    g_cst820_config->touch_event = false;

    // 初始化复位引脚并执行复位
    CST820_INFO("初始化复位引脚并执行复位...");
    Cy_GPIO_Pin_FastInit(g_cst820_config->rst_port, g_cst820_config->rst_pin,
                         CY_GPIO_DM_STRONG, 1, HSIOM_SEL_GPIO);

    // 执行简单复位序列
    Cy_GPIO_Write(g_cst820_config->rst_port, g_cst820_config->rst_pin, 0);
    Cy_SysLib_Delay(10);  // 复位保持10ms
    Cy_GPIO_Write(g_cst820_config->rst_port, g_cst820_config->rst_pin, 1);
    Cy_SysLib_Delay(50);  // 等待复位完成

    // 初始化中断引脚 - 关键修复：使用上拉模式而不是高阻态
    CST820_INFO("初始化中断引脚...");
    Cy_GPIO_Pin_FastInit(g_cst820_config->int_port, g_cst820_config->int_pin,
                         CY_GPIO_DM_PULLUP, 1, HSIOM_SEL_GPIO);

    // 🔥 关键修复：确保GPIO中断配置在设置中断触发方式之前清除所有状态
    Cy_GPIO_ClearInterrupt(g_cst820_config->int_port, g_cst820_config->int_pin);

    // 设置中断触发方式 - 下降沿触发
    Cy_GPIO_SetInterruptEdge(g_cst820_config->int_port, g_cst820_config->int_pin, CY_GPIO_INTR_FALLING);

    // 暂时不启用GPIO中断，等系统中断注册完成后再启用
    Cy_GPIO_SetInterruptMask(g_cst820_config->int_port, g_cst820_config->int_pin, 0);

    // 注册并启用中断
    CST820_INFO("配置系统中断处理...");
    CST820_INFO("中断配置信息:");
    CST820_INFO("  端口: GPIO_PRT%d", (int)((uint32_t)g_cst820_config->int_port - (uint32_t)GPIO_PRT0) / sizeof(GPIO_PRT_Type));
    CST820_INFO("  引脚: %lu", g_cst820_config->int_pin);
    CST820_INFO("  中断号: %d", (int)g_cst820_config->int_num);

    cy_stc_sysint_t tp_int_cfg = {
        .intrSrc = g_cst820_config->int_num,
        .intrPriority = 7  // 🔥 关键修复：降低优先级确保能被处理
    };

    CST820_INFO("注册中断处理函数...");
    cy_rslt_t sysint_result = Cy_SysInt_Init(&tp_int_cfg, mtb_ctp_cst820_interrupt_handler);
    CST820_INFO("Cy_SysInt_Init result: 0x%08X", (unsigned int)sysint_result);

    // 🔥 关键修复：先禁用，再启用，确保清理状态
    NVIC_DisableIRQ((IRQn_Type)tp_int_cfg.intrSrc);
    NVIC_ClearPendingIRQ((IRQn_Type)tp_int_cfg.intrSrc);
    NVIC_EnableIRQ((IRQn_Type)tp_int_cfg.intrSrc);
    CST820_INFO("✓ NVIC中断已启用");

    // 🔥 关键修复：NVIC启用后，再次清除GPIO中断状态并启用GPIO中断
    Cy_GPIO_ClearInterrupt(g_cst820_config->int_port, g_cst820_config->int_pin);
    Cy_GPIO_SetInterruptMask(g_cst820_config->int_port, g_cst820_config->int_pin, 1);
    CST820_INFO("✓ GPIO中断已启用");

    CST820_INFO("✓ 中断配置完成，等待触摸事件...");

    // 调试信息：打印中断配置状态
    uint32_t interrupt_mask = Cy_GPIO_GetInterruptMask(g_cst820_config->int_port, g_cst820_config->int_pin);
    CST820_INFO("中断屏蔽状态: %lu (1=启用)", interrupt_mask);

    uint32_t current_pin_state = Cy_GPIO_Read(g_cst820_config->int_port, g_cst820_config->int_pin);
    CST820_INFO("当前INT引脚状态: %lu", current_pin_state);

    // 验证芯片通信是否正常
    uint8_t chip_id = 0;
    if (CY_RSLT_SUCCESS == cst820_read_chip_id(&chip_id)) {
        CST820_INFO("✓ 芯片通信验证成功");
    } else {
        CST820_WARN("⚠️ 芯片通信验证失败，但中断仍可正常工作");
    }

    CST820_INFO("==================== CST820 精简初始化成功 ====================");

    return CY_RSLT_SUCCESS;
}
#endif
/*******************************************************************************
 * @fn          cy_rslt_t cst820_read_chip_id(uint8_t* chip_id)
 *******************************************************************************
 * @brief       读取CST820芯片ID
 * @details     从寄存器0xA7读取芯片型号ID，用于验证芯片通信是否正常。
 *              CST820的有效ID为：0xB7、0xB5、0xB4
 * @param[out]  chip_id  芯片ID输出指针
 * @return      cy_rslt_t  读取结果
 *              - CY_RSLT_SUCCESS: 读取成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或I²C通信失败
 * @note        可用于验证芯片是否正常工作
 * @par         示例
 * @code
 *              uint8_t chip_id = 0;
 *              if (CY_RSLT_SUCCESS == cst820_read_chip_id(&chip_id)) {
 *                  LOG_INFO("CST820 Chip ID: 0x%02X\n", chip_id);
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_read_chip_id(uint8_t* chip_id)
{
    cy_en_scb_i2c_status_t i2c_status;

    if (NULL == chip_id) {
        CST820_ERROR("读取芯片ID失败: 参数为空");
        return CY_RSLT_TYPE_ERROR;
    }

    CST820_INFO("读取CST820芯片ID...");
    i2c_status = cst820_i2c_read_reg(CST820_REG_CHIP_ID, chip_id);

    if (CY_SCB_I2C_SUCCESS == i2c_status) {
        CST820_INFO("✓ 芯片ID读取成功: 0x%02X", *chip_id);

        // 验证芯片ID是否为已知的CST820 ID
        if (*chip_id == 0xB7 || *chip_id == 0xB5 || *chip_id == 0xB4) {
            CST820_INFO("✓ CST820芯片验证成功! (已知ID: 0x%02X)", *chip_id);
        } else {
            CST820_WARN("⚠️ 芯片ID异常: 0x%02X (期望: 0xB7/0xB5/0xB4)", *chip_id);
        }

        return CY_RSLT_SUCCESS;
    } else {
        CST820_ERROR("✗ 芯片ID读取失败! I2C状态: 0x%02X", i2c_status);
        return CY_RSLT_TYPE_ERROR;
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t cst820_read_xy(int* touch_x, int* touch_y)
 *******************************************************************************
 * @brief       读取触摸坐标数据
 * @details     读取当前触摸点的X和Y坐标，内部调用cst820_get_touch_data()
 *              获取完整触摸数据后提取坐标信息
 * @param[out]  touch_x  X坐标输出指针，范围：0~368
 * @param[out]  touch_y  Y坐标输出指针，范围：0~448
 * @return      cy_rslt_t  读取结果
 *              - CY_RSLT_SUCCESS: 读取成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或通信失败
 * @note        调用此函数会清除INT引脚的低电平状态
 * @see         cst820_get_touch_data()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_read_xy(int* touch_x, int* touch_y)
{
    cst820_touch_data_t touch_data;
    cy_rslt_t result;

    //CST820_DEBUG("=== cst820_read_xy 被调用 ===");

    if ((NULL == touch_x) || (NULL == touch_y)) {
        CST820_ERROR("read_xy参数错误: 坐标指针为空");
        return CY_RSLT_TYPE_ERROR;
    }

   result = cst820_get_touch_data(&touch_data);


    if (CY_RSLT_SUCCESS == result) {
        *touch_x = touch_data.x;
        *touch_y = touch_data.y;
        //CST820_INFO(">>> 坐标返回: X=%d, Y=%d <<<", *touch_x, *touch_y);
        return CY_RSLT_SUCCESS;
    } else {
        CST820_DEBUG("获取触摸数据失败");
        return result;
    }
}

#if 1  /* 休眠功能暂未使用 */
/*******************************************************************************
 * @fn          cy_rslt_t cst820_sleep_in(void)
 *******************************************************************************
 * @brief       进入睡眠模式
 * @details     向寄存器0xE5写入0x03，使CST820进入低功耗休眠状态
 * @param       无
 * @return      cy_rslt_t  操作结果
 *              - CY_RSLT_SUCCESS: 进入休眠成功
 *              - CY_RSLT_TYPE_ERROR: I²C通信失败
 * @note        休眠后触摸功能将停止工作，需调用cst820_sleep_out()唤醒
 * @see         cst820_sleep_out()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_sleep_in(void)
{
    cy_en_scb_i2c_status_t i2c_status;

    CST820_INFO("CST820进入休眠模式...");
    i2c_status = cst820_i2c_write_reg(CST820_REG_SLEEP_MODE, 0x03);

    if (CY_SCB_I2C_SUCCESS == i2c_status) {
        CST820_INFO("✓ CST820已进入休眠模式");
        return CY_RSLT_SUCCESS;
    } else {
        CST820_ERROR("✗ CST820休眠失败! I2C状态: 0x%02X", i2c_status);
        return CY_RSLT_TYPE_ERROR;
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t cst820_sleep_out(void)
 *******************************************************************************
 * @brief       退出睡眠模式
 * @details     向寄存器0xE5写入0x00，使CST820从休眠状态恢复正常工作
 * @param       无
 * @return      cy_rslt_t  操作结果
 *              - CY_RSLT_SUCCESS: 退出休眠成功
 *              - CY_RSLT_TYPE_ERROR: I²C通信失败
 * @note        也可通过复位引脚唤醒芯片
 * @see         cst820_sleep_in()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_sleep_out(void)
{
    cy_en_scb_i2c_status_t i2c_status;

    CST820_INFO("CST820退出休眠模式...");
    // 通过写0x00退出休眠
    i2c_status = cst820_i2c_write_reg(CST820_REG_SLEEP_MODE, 0x00);

    if (CY_SCB_I2C_SUCCESS == i2c_status) {
        CST820_INFO("✓ CST820已退出休眠模式");
        return CY_RSLT_SUCCESS;
    } else {
        CST820_ERROR("✗ CST820唤醒失败! I2C状态: 0x%02X", i2c_status);
        return CY_RSLT_TYPE_ERROR;
    }
}
#endif  /* 休眠功能 */

/*******************************************************************************
 * @fn          cy_rslt_t cst820_get_touch_data(cst820_touch_data_t* touch_data)
 *******************************************************************************
 * @brief       读取触摸详细数据
 * @details     从寄存器0x01~0x06读取6字节数据，包含：
 *              - 手势ID（0x01）
 *              - 触摸点数（0x02）
 *              - X坐标高低字节（0x03~0x04）
 *              - Y坐标高低字节（0x05~0x06）
 *              读取操作会自动清除INT引脚的低电平状态
 * @param[out]  touch_data  触摸数据结构体指针
 * @return      cy_rslt_t  读取结果
 *              - CY_RSLT_SUCCESS: 读取成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或通信失败
 * @note        所有数据为0表示无效触摸或释放事件
 * @see         cst820_read_xy()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_get_touch_data(cst820_touch_data_t* touch_data)
{
    uint8_t read_buffer[6];
    cy_en_scb_i2c_status_t i2c_status;

    if (NULL == touch_data) {
        CST820_ERROR("获取触摸数据失败: 参数为空");
        return CY_RSLT_TYPE_ERROR;
    }

    //CST820_DEBUG("读取触摸数据寄存器...");

    // 🔥 关键修复：读取CST820触摸数据，这会自动清除INT引脚的低电平状态
    i2c_status = cst820_i2c_read_buffer(CST820_REG_GESTURE_ID, read_buffer, 6);

    if (CY_SCB_I2C_SUCCESS != i2c_status) {
        printf("[CST820-ERROR] 读取触摸数据失败! I2C状态: 0x%02X\r\n", i2c_status);
        return CY_RSLT_TYPE_ERROR;
    }

    // 立即打印原始数据，便于调试
    //CST820_INFO("原始触摸数据: [0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X]",
    //            read_buffer[0], read_buffer[1], read_buffer[2],
    //            read_buffer[3], read_buffer[4], read_buffer[5]);

    // 解析数据
    touch_data->gesture = read_buffer[0];
    touch_data->finger_num = read_buffer[1];
    touch_data->x = ((read_buffer[2] & 0x0F) << 8) | read_buffer[3];
    touch_data->y = ((read_buffer[4] & 0x0F) << 8) | read_buffer[5];
    touch_data->event = (read_buffer[2] >> 6) & 0x03;

    // 检查是否有有效触摸
    bool all_zero = (read_buffer[0] == 0 && read_buffer[1] == 0 &&
                     read_buffer[2] == 0 && read_buffer[3] == 0 &&
                     read_buffer[4] == 0 && read_buffer[5] == 0);

    if (!all_zero) {
        //CST820_INFO("========== 触摸数据解析 ==========");
        //CST820_INFO("  坐标: (%d, %d)", touch_data->x, touch_data->y);
        //CST820_INFO("  事件: %d", touch_data->event);
        //CST820_INFO("  手势: 0x%02X", touch_data->gesture);
        //CST820_INFO("  触摸点数: %d", touch_data->finger_num);
        //CST820_INFO("================================");
    } else {
        CST820_DEBUG("触摸数据全为0，可能是误触发或释放事件");
    }

    return CY_RSLT_SUCCESS;
}
#ifdef __cplusplus
}
#endif
