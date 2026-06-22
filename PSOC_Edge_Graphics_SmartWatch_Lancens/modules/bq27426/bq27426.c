/*******************************************************************************
 * @file        bq27426_driver.c
 * @brief       BQ27426 电量计驱动实现，提供电池状态监控
 * @author      liangxiaohu
 * @version     2.5.0
 * @date        2026-01-22
 *
 * @details     TI BQ27426 电量计驱动，通过 I2C 接口实现电池状态监控。
 *              - I2C 地址：0x55
 *              - I2C 总线：SCB5 (CYBSP_TP_I2C_CONTROL_HW)
 *              - 共享总线：与 CST820 触摸共用 I2C 总线
 *              - 中断引脚：P21[7] (CYBSP_BQ27426_I2C_INT1) - 暂未启用
 *              - 支持功能：SOC、电压、电流、温度、电池健康度、学习算法监控
 *              - 电池型号：M442430/LF432427 (362mAh, 4.4V, 钴酸锂)
 * @note        本驱动为智能手表项目提供电池电量管理功能
 *              需在 smartwatch_app_init() 后调用 bq27426_init()
 *              配置调试开关：BQ27426_DEBUG_CONFIG (0=关闭, 1=开启)
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-09-27    liangxiaohu     1.0.0     初始创建
 *  2025-10-03    liangxiaohu     2.0.0     移植到 modules，使用 CYBSP_TP_I2C_CONTROL
 *  2025-10-07    liangxiaohu     2.1.0     更新电池参数为 M442430 (362mAh)
 *                                          添加配置函数调试输出
 *  2025-10-07    liangxiaohu     2.2.0     优化配置流程：一次进入配置模式完成所有设置
 *                                          修复多次进入配置模式导致的超时问题
 *                                          添加 BQ27426_DEBUG_CONFIG 调试开关
 *  2026-03-26    liangxiaohu     2.6.0     移除 BQ27426_DEBUG_CONFIG 宏
 *                                          所有打印改用 log_control 统一管控
 *  2025-10-07    liangxiaohu     2.3.0     修复 Terminate Voltage 重复更新问题
 *                                          增加软复位后 500ms 延时确保配置生效
 *                                          重新选择 subclass/block 避免读取缓存数据
 *                                          实现 bq27426_print_learning_status() 完整输出
 *  2025-10-07    liangxiaohu     2.4.0     修复 Chemistry ID 配置方法
 *                                          改为写入 Data Flash (State subclass offset 4)
 *                                          而非发送控制命令，确保配置生效
 *  2026-01-22    liangxiaohu     2.5.0     增强初始化函数容错性
 *                                          改进错误处理和设备恢复机制
 * @endverbatim
 ******************************************************************************/

#include <stdio.h>
#include "main.h"
#include "bq27426.h"
#include "cy_syslib.h"
#include "cy_scb_i2c.h"
#include "cycfg_pins.h"
#include "cycfg.h"

/* FreeRTOS headers for learning monitor */
#include "FreeRTOS.h"
#include "task.h"
#include "log_control.h"
/*******************************************************************************
 * 调试开关（设置为 0 可禁用所有配置调试输出，避免卡死）
 ******************************************************************************/
#define BQ27426_DEBUG_CONFIG    1

/*===========================================================================*/
/* 全局变量与宏定义                                                          */
/*===========================================================================*/

/* 引用全局 I2C 上下文（在 smartwatch_app.c 中初始化） */
extern cy_stc_scb_i2c_context_t i2c_context;

/* 错误状态记录 */
static volatile bq27426_error_t g_bq27426_last_error = BQ27426_ERR_NONE;

/* 学习监控状态 */
static bq27426_learning_monitor_t g_learning_monitor = {
    .cycle_count = 0,
    .target_cycles = 3,
    .progress_percent = 0,
    .is_learning = false,
    .learning_start_tick = 0,
    .last_fail_reason = BQ27426_LEARN_OK
};

/* 学习周期检测状态 */
static struct {
    bool in_cycle;
    uint16_t start_soc;
    uint16_t min_voltage;
    uint16_t max_voltage;
    uint32_t cycle_start_tick;
    uint16_t last_soc;
    uint32_t last_update_tick;
} g_cycle_state = {
    .in_cycle = false,
    .start_soc = 0,
    .min_voltage = 0xFFFF,
    .max_voltage = 0,
    .cycle_start_tick = 0,
    .last_soc = 100,
    .last_update_tick = 0
};

/*===========================================================================*/
/* SOC 缓存机制 - 定时读取，避免 I2C 冲突                                      */
/*===========================================================================*/

/* SOC 缓存变量 */
static uint16_t g_cached_soc = 0;               /* 缓存的电量值 */
static uint32_t g_soc_cache_tick = 0;           /* 上次更新时间 */
static bool g_soc_cache_valid = false;          /* 缓存是否有效 */

#define SOC_CACHE_UPDATE_INTERVAL_MS    5000    /* 缓存更新间隔：5秒 */
#define SOC_VALID_RANGE_MIN             0       /* 有效范围最小值 */
#define SOC_VALID_RANGE_MAX             100     /* 有效范围最大值 */

#define BQ27426_I2C_ADDRESS             0x55
#define BQ27426_I2C_TIMEOUT_MS          1000

/* 标准命令 */
#define BQ27426_COMMAND_CONTROL         0x00
#define BQ27426_COMMAND_TEMP            0x02
#define BQ27426_COMMAND_VOLTAGE         0x04
#define BQ27426_COMMAND_FLAGS           0x06
#define BQ27426_COMMAND_NOM_CAPACITY    0x08
#define BQ27426_COMMAND_FULL_CAPACITY   0x0A
#define BQ27426_COMMAND_REM_CAPACITY    0x0C
#define BQ27426_COMMAND_AVG_CURRENT     0x10
// #define BQ27426_COMMAND_STDBY_CURRENT   0x10
#define BQ27426_COMMAND_MAX_CURRENT     0x12
#define BQ27426_COMMAND_AVG_POWER       0x18
#define BQ27426_COMMAND_SOC             0x1C
#define BQ27426_COMMAND_SOH             0x20
#define BQ27426_COMMAND_OPCONFIG        0x3A
#define BQ27426_COMMAND_DESIGN_CAPACITY 0x3C

// 扩展数据命令地址
#define BQ27426_EXTENDED_DATACLASS              0x3E
#define BQ27426_EXTENDED_DATABLOCK              0x3F
#define BQ27426_EXTENDED_BLOCKDATA_START        0x40
#define BQ27426_EXTENDED_BLOCKDATA_CHECKSUM     0x60
#define BQ27426_EXTENDED_BLOCKDATA_CONTROL      0x61
#define BQ27426_SUBCLASS_ID_STATE       0x52 // 82
#define BQ27426_SUBCLASS_ID_IT_CFG      0x50 // 80

/* Control() 子命令 */
#define BQ27426_CONTROL_STATUS          0x0000
#define BQ27426_CONTROL_DEVICE_TYPE     0x0001
#define BQ27426_CONTROL_FW_VERSION      0x0002
#define BQ27426_CONTROL_CHEM_ID         0x0008
#define BQ27426_CONTROL_SEALED          0x0020
#define BQ27426_CONTROL_SET_CFGUPDATE   0x0013
#define BQ27426_CONTROL_CHEM_A          0x0030      // 3230 4.35V (default)
#define BQ27426_CONTROL_CHEM_B          0x0031      // 1202 4.2V
#define BQ27426_CONTROL_CHEM_C          0x0032      // 3142 4.4V
#define BQ27426_CONTROL_RESET           0x0041
#define BQ27426_CONTROL_SOFT_RESET      0x0042
#define BQ27426_UNSEAL_KEY_1            0x8000
#define BQ27426_UNSEAL_KEY_2            0x8000

/* Flags() 位定义 */
#define BQ27426_FLAG_DISCHARGING        (1 << 0)
#define BQ27426_FLAG_SOC1               (1 << 2) // SOC < SOC1 Threshold
#define BQ27426_FLAG_SOCF               (1 << 3) // SOC < Final Termination Voltage
#define BQ27426_FLAG_OTD                (1 << 4) // Overtemperature for Discharge
#define BQ27426_FLAG_OTC                (1 << 5) // Overtemperature for Charge
#define BQ27426_FLAG_CFGUPMODE          (1 << 4) // In CONFIG UPDATE mode

#define BQ27426_DEVICE_ID               0x0426

#define BQ27426_OFFSET_DESIGN_CAPACITY  0x46 // 0x4a // DesignCapacity 在 State Subclass 中的偏移量
#define BQ27426_OFFSET_TERMINATE_VOLTAGE 10 // TerminateVoltage 在 State Subclass 中的偏移量
#define BQ27426_OFFSET_DESIGN_ENERGY    9    // DesignEnergy 在 State Subclass 中的偏移量 (可能需要根据实际配置调整)

// BQ27426学习算法相关寄存器和常量
#define BQ27426_COMMAND_SOH             0x20    // State of Health
#define BQ27426_COMMAND_OPCONFIG        0x3A    // Operation Configuration
#define BQ27426_CONTROL_UPDATE_STATUS   0x0009  // Update Status子命令
#define BQ27426_DEFAULT_QMAX            16384   // 默认Qmax值，表示未学习状态

#define BQ27426_DATA_MEMORY_BLOCK_SIZE 32   // 数据内存块大小

const uint16_t bq27426_full_voltage_arr[BQ27426_FULL_VOLTAGE_NUMBER] = {
    BQ27426_CONTROL_CHEM_A, BQ27426_CONTROL_CHEM_B, BQ27426_CONTROL_CHEM_C,
};

// 根据电池规格书(M442430/LF432427, 4.4V充电限制电压)，推荐使用Chem C配置
const uint16_t BQ27426_DEFAULT_CHEM_ID = BQ27426_CONTROL_CHEM_C;  // 4.4V配置

/*===========================================================================*/
/* 内部 I2C 通信函数                                                         */
/*===========================================================================*/

/*******************************************************************************
 * @fn          static uint32_t BQ27426_Sensor_I2C_Write(uint8_t, uint8_t, uint8_t*, uint16_t, uint16_t)
 *******************************************************************************
 * @brief       通过 I2C 向 BQ27426 写入数据
 * @details     使用全局 i2c_context 通过 CYBSP_TP_I2C_CONTROL_HW 进行 I2C 写操作
 * @param[in]   i2c_addr    I2C 从设备地址
 * @param[in]   reg         寄存器地址
 * @param[in]   bufp        待写入数据的指针
 * @param[in]   size        数据长度（字节）
 * @param[in]   timeoutMs   超时时间（毫秒）
 * @return      CY_SCB_I2C_SUCCESS    写入成功
 *              其他值                I2C 错误码
 * @note        需确保 i2c_context 已在 smartwatch_app_init() 中初始化
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static uint32_t BQ27426_Sensor_I2C_Write(uint8_t i2c_addr, uint8_t reg,
                          uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    /* 发送 I2C START 条件和设备地址 */
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_TP_I2C_CONTROL_HW,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        /* 写入寄存器地址 */
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, reg,
                          timeoutMs, &i2c_context);

        /* 逐字节写入数据 */
        while (size > 0 && CY_SCB_I2C_SUCCESS == status)
        {
            status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, *bufp,
                              timeoutMs, &i2c_context);
            bufp++;
            size--;
        }
    }

    /* 发送 I2C STOP 条件 */
    Cy_SCB_I2C_MasterSendStop(CYBSP_TP_I2C_CONTROL_HW, timeoutMs, &i2c_context);
    return (uint32_t)status;
}

/*******************************************************************************
 * @fn          static uint32_t BQ27426_Sensor_I2C_Read(uint8_t, uint8_t, uint8_t*, uint16_t, uint16_t)
 *******************************************************************************
 * @brief       通过 I2C 从 BQ27426 读取数据
 * @details     使用全局 i2c_context 通过 CYBSP_TP_I2C_CONTROL_HW 进行 I2C 读操作
 * @param[in]   i2c_addr    I2C 从设备地址
 * @param[in]   reg         寄存器地址
 * @param[out]  bufp        读取数据存放的指针
 * @param[in]   size        数据长度（字节）
 * @param[in]   timeoutMs   超时时间（毫秒）
 * @return      CY_SCB_I2C_SUCCESS    读取成功
 *              其他值                I2C 错误码
 * @note        需确保 i2c_context 已在 smartwatch_app_init() 中初始化
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static uint32_t BQ27426_Sensor_I2C_Read(uint8_t i2c_addr, uint8_t reg,
                    uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    /* 发送 I2C START 条件和设备地址（写模式） */
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_TP_I2C_CONTROL_HW,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        /* 写入寄存器地址 */
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, reg,
                          timeoutMs, &i2c_context);
    }

    if (CY_SCB_I2C_SUCCESS == status)
    {
        /* 发送 I2C RESTART 条件切换到读模式 */
        status = Cy_SCB_I2C_MasterSendReStart(CYBSP_TP_I2C_CONTROL_HW,
            i2c_addr, CY_SCB_I2C_READ_XFER, timeoutMs,
            &i2c_context);
    }

    if (CY_SCB_I2C_SUCCESS == status)
    {
        /* 读取多字节数据（最后一个字节发送 NAK） */
        while (size > 1 && CY_SCB_I2C_SUCCESS == status)
        {
            status = Cy_SCB_I2C_MasterReadByte(CYBSP_TP_I2C_CONTROL_HW,
                              CY_SCB_I2C_ACK, bufp, timeoutMs,
                              &i2c_context);
            bufp++;
            size--;
        }

        /* 读取最后一个字节并发送 NAK */
        if (size == 1)
        {
            status = Cy_SCB_I2C_MasterReadByte(CYBSP_TP_I2C_CONTROL_HW,
                              CY_SCB_I2C_NAK, bufp, timeoutMs,
                              &i2c_context);
        }
    }

    /* 发送 I2C STOP 条件 */
    Cy_SCB_I2C_MasterSendStop(CYBSP_TP_I2C_CONTROL_HW, timeoutMs, &i2c_context);
    return (uint32_t)status;
}



/*===========================================================================*/
/* 内部辅助函数                                                              */
/*===========================================================================*/

/**
 * @brief 设置错误码
 */
static void set_error(bq27426_error_t error)
{
    g_bq27426_last_error = error;
}

/**
 * @brief 清除错误码（在成功操作时调用）
 */
static void clear_error(void)
{
    g_bq27426_last_error = BQ27426_ERR_NONE;
}

static int32_t read_word(uint8_t command, uint16_t *data) {
    uint8_t buf[2];
    int32_t ret = BQ27426_Sensor_I2C_Read(BQ27426_I2C_ADDRESS, command, buf, 2, 1000);
    if (ret == 0) {
        *data = (uint16_t)buf[1] << 8 | buf[0];
        clear_error();
    } else {
        set_error(BQ27426_ERR_I2C_READ);
    }
    return ret;
}

static int32_t read_i2c_data(uint8_t reg, uint8_t *data, uint16_t length)
{
    int32_t ret = BQ27426_Sensor_I2C_Read(BQ27426_I2C_ADDRESS, reg, data, length, 1000);
    if (ret == 0) {
        clear_error();
    } else {
        set_error(BQ27426_ERR_I2C_READ);
    }
    return ret;
}

static int32_t write_word(uint8_t command, uint16_t data) {
    uint8_t buf[2];
    buf[0] = data & 0xFF;
    buf[1] = (data >> 8) & 0xFF;
    return BQ27426_Sensor_I2C_Write(BQ27426_I2C_ADDRESS, command, buf, 2, 1000);
}

static int32_t write_i2c_data(uint8_t reg, uint8_t *data, uint16_t length)
{
    int32_t ret = BQ27426_Sensor_I2C_Write(BQ27426_I2C_ADDRESS, reg, data, length, 1000);
    if (ret == 0) {
        clear_error();
    } else {
        set_error(BQ27426_ERR_I2C_WRITE);
    }
    return ret;
}

void bq27426_delay_ms(uint32_t ms)
{
    Cy_SysLib_Delay(ms);
}

static int32_t execute_control_command(uint16_t subcommand) {
    return write_word(BQ27426_COMMAND_CONTROL, subcommand);
}

static bool unseal(void) {
    LOG_DEBUG("[BQ27426] Unsealing device...\r\n");
    if (execute_control_command(BQ27426_UNSEAL_KEY_1) != 0) {
        LOG_DEBUG("[BQ27426] ERROR: Failed to send unseal key 1\r\n");
        return false;
    }
    bq27426_delay_ms(1);
    if (execute_control_command(BQ27426_UNSEAL_KEY_2) != 0) {
        LOG_DEBUG("[BQ27426] ERROR: Failed to send unseal key 2\r\n");
        return false;
    }
    bq27426_delay_ms(1);
    LOG_DEBUG("[BQ27426] Device unsealed successfully\r\n");
    return true;
}

static bool seal(void) {
    return execute_control_command(BQ27426_CONTROL_SEALED) == 0;
}

static bool enter_config_update_mode(void) {
    LOG_DEBUG("[BQ27426] Entering CONFIG UPDATE mode...\r\n");

    if (!unseal()) {
        LOG_DEBUG("[BQ27426] ERROR: Failed to unseal device\r\n");
        return false;
    }

    LOG_DEBUG("[BQ27426] Sending SET_CFGUPDATE command...\r\n");
    if (execute_control_command(BQ27426_CONTROL_SET_CFGUPDATE) != 0) {
        LOG_DEBUG("[BQ27426] ERROR: Failed to send SET_CFGUPDATE command\r\n");
        return false;
    }

    // 等待CFGUPMODE位置1
    LOG_DEBUG("[BQ27426] Waiting for CFGUPMODE flag...\r\n");
    uint16_t flags = 0;
    for (int i = 0; i < 100; i++) {
        bq27426_delay_ms(50);
        if (read_word(BQ27426_COMMAND_FLAGS, &flags) == 0) {
            if (flags & BQ27426_FLAG_CFGUPMODE) {
                LOG_DEBUG("[BQ27426] CONFIG UPDATE mode entered (flags=0x%04X)\r\n", flags);
                return true;
            }
        }
    }
    LOG_DEBUG("[BQ27426] ERROR: Timeout waiting for CFGUPMODE (flags=0x%04X)\r\n", flags);
    return false;
}

static bool exit_config_update_mode(void) {
    // 软复位以退出配置模式
    if (execute_control_command(BQ27426_CONTROL_SOFT_RESET) != 0) return false;

    // 等待CFGUPMODE位清0
    uint16_t flags = 0;
    for (int i = 0; i < 100; i++) {
        bq27426_delay_ms(50);
        if (read_word(BQ27426_COMMAND_FLAGS, &flags) == 0) {
            if (!(flags & BQ27426_FLAG_CFGUPMODE)) {
                // 额外延时，确保软复位完全完成
                bq27426_delay_ms(500);
                return true;
            }
        }
    }
    return false;
}

// 计算简单校验和 (示例，实际可能需要根据 TI 规范)
uint8_t bq27426_calculate_checksum(const uint8_t *data, uint8_t length) {
    uint8_t sum = 0;
    for (int i = 0; i < length; i++) {
        sum += data[i];
    }
    return 255 - sum; // 二补数校验和?
}

/*===========================================================================*/
/* SOC 缓存更新函数                                                          */
/*===========================================================================*/

/*******************************************************************************
 * @fn          void bq27426_update_soc_cache(void)
 *******************************************************************************
 * @brief       更新 SOC 缓存值
 * @details     从 BQ27426 读取电量并更新缓存，只在值有效时更新
 *              建议每 5 秒调用一次
 * @since       v2.8.0
 * @author      liangxiaohu
 * @date        2026-04-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_update_soc_cache(void)
{
    uint16_t soc = 0xFFFF;
    
#if ENABLE_BQ27426_BATTERY
    /* 直接读取硬件寄存器 */
    if (read_word(BQ27426_COMMAND_SOC, &soc) == 0) {
        /* 检查值是否在有效范围 0-100 */
        if (soc <= SOC_VALID_RANGE_MAX) {
            g_cached_soc = soc;
            g_soc_cache_valid = true;
            g_soc_cache_tick = xTaskGetTickCount();
        } else {
            /* 无效值，保留旧缓存 */
            LOG_DEBUG("[BQ27426] Invalid SOC read: %d, keep cached: %d\r\n", 
                      soc, g_cached_soc);
        }
    } else {
        /* 读取失败，保留旧缓存 */
        LOG_DEBUG("[BQ27426] SOC read failed, keep cached: %d\r\n", g_cached_soc);
    }
#else
    (void)soc;
#endif
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_cached_soc(void)
 *******************************************************************************
 * @brief       获取缓存的 SOC 值
 * @details     返回最近一次成功读取的缓存值，不会触发 I2C 读取
 * @return      缓存的 SOC 值 (0-100%)，如果从未成功读取则返回 0xFFFF
 * @since       v2.8.0
 * @author      liangxiaohu
 * @date        2026-04-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_cached_soc(void)
{
    if (g_soc_cache_valid) {
        return g_cached_soc;
    }
    return 0;
}

/*===========================================================================*/
/* API 函数实现                                                              */
/*===========================================================================*/

/*******************************************************************************
 * @fn          bool bq27426_init(void)
 *******************************************************************************
 * @brief       初始化 BQ27426 电量计
 * @details     执行以下初始化步骤：
 *              1. 通过 I2C 读取设备类型寄存器
 *              2. 确认设备 ID 为 0x0426
 *              3. 如果通信失败，尝试软复位设备后重试
 *              4. 按标准流程获取设备ID并验证
 * @return      true    初始化成功，设备 ID 验证通过
 *              false   初始化失败（I2C 通信失败或设备 ID 不匹配）
 * @note        需在 smartwatch_app_init() 之后调用，确保 I2C 总线已初始化
 *              本函数增强了容错性，支持设备软复位恢复
 * @warning     本函数不进行电池参数配置，需单独调用 bq27426_init_battery_config()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

bool bq27426_init(void) {
    uint16_t device_type = 0;

    // 尝试读取设备类型，如果失败则进行额外的诊断
    if(read_word(BQ27426_COMMAND_CONTROL, &device_type) != 0) {
        LOG_WARNING("[BQ27426] Initial read_word failed. Checking I2C bus and device presence...\r\n");

        // 尝试软复位设备
        LOG_INFO("[BQ27426] Attempting soft reset...\r\n");
        if(execute_control_command(BQ27426_CONTROL_SOFT_RESET) == 0) {
            bq27426_delay_ms(500); // 等待复位完成

            // 再次尝试读取
            if(read_word(BQ27426_COMMAND_CONTROL, &device_type) == 0) {
                LOG_INFO("[BQ27426] Soft reset successful, device responded\r\n");
            } else {
                LOG_ERROR("[BQ27426] Device still not responding after soft reset\r\n");
                return false;
            }
        } else {
            LOG_WARNING("[BQ27426] Soft reset command failed\r\n");

            // 再次尝试读取设备类型，可能是设备已经处于某种状态
            if(read_word(BQ27426_COMMAND_CONTROL, &device_type) != 0) {
                LOG_ERROR("[BQ27426]bq27426_init read_word(BQ27426_COMMAND_CONTROL, &device_type) !=0\r\n");
                return false;
            }
        }
    }
    bq27426_init_battery_config();
    
    uint16_t full_capacity = bq27426_get_full_charge_capacity();
    printf("  Full Capacity: %d mAh\r\n", full_capacity);

    // 验证设备类型
    if(device_type != BQ27426_DEVICE_ID) {
        // 尝试获取设备类型的不同方式
        if(execute_control_command(BQ27426_CONTROL_DEVICE_TYPE) != 0) {
            LOG_ERROR("[BQ27426]bq27426_init execute_control_command(BQ27426_CONTROL_DEVICE_TYPE) !=0\r\n");
            return false;
        }
        bq27426_delay_ms(1);
        if(read_word(BQ27426_COMMAND_CONTROL, &device_type) != 0) {
            LOG_ERROR("[BQ27426]bq27426_init read_word(BQ27426_COMMAND_CONTROL, &device_type) !=0\r\n");
            return false;
        }
        if(device_type != BQ27426_DEVICE_ID) {
            LOG_ERROR("[BQ27426]bq27426_init device_type=0x%04X, expected 0x%04X\r\n", device_type, BQ27426_DEVICE_ID);
            return false; // 确认设备类型
        }
    }
    
    unseal();
    uint16_t current_chemID = bq27426_read_chemID();
    LOG_INFO("[BQ27426] current_chemID=0x%04X\r\n", current_chemID);
    
    if (current_chemID != 0x3142)
    {
    
	    enter_config_update_mode();
	    bq27426_set_chemID(0);
    }

    LOG_INFO("[BQ27426] Device initialized successfully, device_type=0x%04X\r\n", device_type);
    return true;
}
bool bq27426_set_design_capacity(uint16_t design_capacity)
{
    // 1. 进入 CONFIG UPDATE 模式
    if (enter_config_update_mode() != true) {
        return false;
    }

    // enable block data
    uint8_t read_data[2] = {0x00, 0x52};
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);

    // opconfig
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);

    bq27426_delay_ms(1);

    read_i2c_data(BQ27426_OFFSET_DESIGN_CAPACITY, read_data, 2);

    uint8_t old_sum = 0;
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);

    uint16_t old_capacity = read_data[1] | (read_data[0] << 8);

    if (old_capacity != design_capacity) {
        uint8_t temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        uint8_t new_sum = 0xFF - ((temp + (design_capacity & 0xFF) + (design_capacity >> 8)) & 0xFF);

        // 设置设计容量
        read_data[0] = design_capacity >> 8;
        read_data[1] = design_capacity & 0xFF;
        write_i2c_data(BQ27426_OFFSET_DESIGN_CAPACITY, read_data, 2);

        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);

        read_i2c_data(BQ27426_OFFSET_DESIGN_CAPACITY, read_data, 2);
    }

    // exit CONFIG UPDATE 模式
    if (!exit_config_update_mode()) {
        return false;
    }

    seal();
    return true;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_voltage(void)
 *******************************************************************************
 * @brief       读取电池电压
 * @details     通过 I2C 读取 BQ27426 的电压寄存器，返回当前电池电压值
 * @return      电池电压值 (mV)，如果读取失败则返回 0xFFFF，可通过 bq27426_get_last_error() 检查错误
 * @note        电压单位为毫伏(mV)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_voltage(void) {
    #if ENABLE_BQ27426_BATTERY
    uint16_t data;
    if (read_word(BQ27426_COMMAND_VOLTAGE, &data) == 0) {
        return data;
    }
    #endif
    return 0xFFFF;  /* I2C错误时返回特殊值，可通过 bq27426_get_last_error() 检查 */
}

/*******************************************************************************
 * @fn          int16_t bq27426_get_average_current(void)
 *******************************************************************************
 * @brief       读取平均电流
 * @details     通过 I2C 读取 BQ27426 的平均电流寄存器
 * @return      平均电流值 (mA)，正值表示充电，负值表示放电，读取失败返回 0x7FFF，可通过 bq27426_get_last_error() 检查错误
 * @note        电流单位为毫安(mA)，正数表示充电，负数表示放电
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int16_t bq27426_get_average_current(void) {
    #if ENABLE_BQ27426_BATTERY
    uint16_t data;
    if (read_word(BQ27426_COMMAND_AVG_CURRENT, &data) == 0) {
        return (int16_t)data;
    }
    #endif
    return 0x7FFF;  /* I2C错误时返回特殊值，可通过 bq27426_get_last_error() 检查 */
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_soc(void)
 *******************************************************************************
 * @brief       读取电池荷电状态(SOC)
 * @details     通过 I2C 读取 BQ27426 的 SOC 寄存器，返回当前电池剩余电量百分比
 * @return      SOC百分比值 (0-100%)，读取失败返回 0xFFFF，可通过 bq27426_get_last_error() 检查错误
 * @note        SOC (State of Charge) 表示电池剩余电量百分比
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_soc(void) {
#if ENABLE_BQ27426_BATTERY
    /* 使用缓存值，避免即时 I2C 读取导致的冲突 */
    if (g_soc_cache_valid) {
        return g_cached_soc;
    }
#endif
    return 0;  /* 缓存无效时返回0 */
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_remaining_capacity(void)
 *******************************************************************************
 * @brief       读取电池剩余容量
 * @details     通过 I2C 读取 BQ27426 的剩余容量寄存器
 * @return      剩余容量值 (mAh)，读取失败返回 0xFFFF，可通过 bq27426_get_last_error() 检查错误
 * @note        容量单位为毫安时(mAh)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_remaining_capacity(void) {
    #if ENABLE_BQ27426_BATTERY
    uint16_t data;
    if (read_word(BQ27426_COMMAND_REM_CAPACITY, &data) == 0) {
        return data;
    }
    #endif
    return 0xFFFF;  /* I2C错误时返回特殊值，可通过 bq27426_get_last_error() 检查 */
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_full_charge_capacity(void)
 *******************************************************************************
 * @brief       读取电池满充容量
 * @details     通过 I2C 读取 BQ27426 的满充容量寄存器
 * @return      满充容量值 (mAh)，读取失败返回 0xFFFF，可通过 bq27426_get_last_error() 检查错误
 * @note        容量单位为毫安时(mAh)，表示电池完全充满时的容量
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_full_charge_capacity(void) {
    #if ENABLE_BQ27426_BATTERY
    uint16_t data;
    if (read_word(BQ27426_COMMAND_FULL_CAPACITY, &data) == 0) {
        return data;
    }
    #endif
    return 0xFFFF;  /* I2C错误时返回特殊值，可通过 bq27426_get_last_error() 检查 */
}

/*******************************************************************************
 * @fn          float bq27426_get_temperature(void)
 *******************************************************************************
 * @brief       读取电池温度
 * @details     通过 I2C 读取 BQ27426 的温度寄存器，并转换为摄氏度
 * @return      电池温度值 (°C)，读取失败返回 -999.0f，可通过 bq27426_get_last_error() 检查错误
 * @note        温度单位为摄氏度(°C)，基于绝对温度转换
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
float bq27426_get_temperature(void) {
    #if ENABLE_BQ27426_BATTERY
    uint16_t data;
    if (read_word(BQ27426_COMMAND_TEMP, &data) == 0) {
        return ((float)data * 0.1f) - 273.15f; // 转换为摄氏度
    }
    #endif
    return -999.0f;  /* I2C错误时返回特殊值，可通过 bq27426_get_last_error() 检查 */
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_device_type(void)
 *******************************************************************************
 * @brief       读取设备类型ID
 * @details     通过控制命令获取 BQ27426 的设备类型ID
 * @return      设备类型ID，对于BQ27426应为 0x0426，读取失败返回 0
 * @note        需先发送设备类型子命令，然后读取返回值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_device_type(void) {
    uint16_t data;
    if (execute_control_command(BQ27426_CONTROL_DEVICE_TYPE) != 0) return 0;
    bq27426_delay_ms(1);
    if (read_word(BQ27426_COMMAND_CONTROL, &data) == 0) {
        return data;
    }
    return 0;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_fw_version(void)
 *******************************************************************************
 * @brief       读取固件版本
 * @details     通过控制命令获取 BQ27426 的固件版本信息
 * @return      固件版本号，读取失败返回 0
 * @note        需先发送固件版本子命令，然后读取返回值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_fw_version(void) {
    uint16_t data;
    if (execute_control_command(BQ27426_CONTROL_FW_VERSION) != 0) return 0;
    bq27426_delay_ms(1);
    if (read_word(BQ27426_COMMAND_CONTROL, &data) == 0) {
        return data;
    }
    return 0;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_flags(void)
 *******************************************************************************
 * @brief       读取状态标志位
 * @details     通过 I2C 读取 BQ27426 的状态标志寄存器
 * @return      状态标志位组合值，读取失败返回 0
 * @note        标志位包含充放电状态、SOC阈值状态等信息
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_flags(void) {
    uint16_t data;
    if (read_word(BQ27426_COMMAND_FLAGS, &data) == 0) {
        return data;
    }
    return 0;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_read_chemID(void)
 *******************************************************************************
 * @brief       读取当前化学配置ID
 * @details     通过控制命令读取 BQ27426 当前使用的化学配置ID
 * @return      化学配置ID (如 0x3230, 0x1202, 0x3142)，读取失败返回 0
 * @note        化学配置决定了电池的充电电压等参数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_read_chemID(void)
{
    uint16_t ret = 0;

    execute_control_command(BQ27426_CONTROL_CHEM_ID);
    read_word(0x00, &ret);

    return ret;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_set_chemID(uint8_t)
 *******************************************************************************
 * @brief       设置化学配置ID
 * @details     进入配置更新模式，设置BQ27426的化学配置ID
 * @param[in]   chemID_index  化学配置索引 (0=4.35V, 1=4.2V, 2=4.4V)
 * @return      0 设置成功，非0 设置失败
 * @note        本操作会进入配置模式并修改Flash数据，完成后会密封设备
 * @warning     频繁修改会影响Flash寿命
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_set_chemID(uint8_t chemID_index)
{
    uint16_t ret = 0;
    printf("------------------------bq27426_set_chemID----\n" );

    if (chemID_index >= BQ27426_FULL_VOLTAGE_NUMBER) {
        chemID_index = BQ27426_FULL_VOLTAGE_4_35V;
    }

    chemID_index += BQ27426_CONTROL_CHEM_A;

    // 1. 进入 CONFIG UPDATE 模式
    if (enter_config_update_mode() != true) {
        return 1;
    }

    // 2. set CHEMID
    execute_control_command(BQ27426_CONTROL_CHEM_C);
    //execute_control_command(BQ27426_CONTROL_CHEM_ID);
    //execute_control_command(chemID_index);
    
    execute_control_command(BQ27426_CONTROL_SOFT_RESET);

    // 3. 退出 CONFIG UPDATE 模式
    if (!exit_config_update_mode()) {
        return 1;
    }
    
	uint16_t current_chemID = bq27426_read_chemID();
    LOG_INFO("[BQ27426] current_chemID=0x%04X\r\n", current_chemID);
    
    seal();
    return ret;
}
bool bq27426_set_terminate_voltage(uint16_t terminate_voltage_mv)
{
    // 1. 进入 CONFIG UPDATE 模式
    if (enter_config_update_mode() != true) {
        return false;
    }

    // enable block data
    uint8_t read_data[2] = {0x00, 0x52};
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);

    // State subclass
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);

    bq27426_delay_ms(1);

    read_i2c_data(BQ27426_OFFSET_TERMINATE_VOLTAGE, read_data, 2);

    uint8_t old_sum = 0;
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);

    uint16_t old_voltage = read_data[1] | (read_data[0] << 8);

    if (old_voltage != terminate_voltage_mv) {
        uint8_t temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        uint8_t new_sum = 0xFF - ((temp + (terminate_voltage_mv & 0xFF) + (terminate_voltage_mv >> 8)) & 0xFF);

        // 设置终止电压
        read_data[0] = terminate_voltage_mv >> 8;
        read_data[1] = terminate_voltage_mv & 0xFF;
        write_i2c_data(BQ27426_OFFSET_TERMINATE_VOLTAGE, read_data, 2);

        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);

        read_i2c_data(BQ27426_OFFSET_TERMINATE_VOLTAGE, read_data, 2);
    }

    // exit CONFIG UPDATE 模式
    if (!exit_config_update_mode()) {
        return false;
    }

    seal();
    return true;
}

bool bq27426_init_battery_config(void) {
    LOG_DEBUG("[BQ27426] Starting battery configuration...\r\n");

    uint8_t read_data[2];
    uint8_t old_sum = 0;
    uint8_t new_sum = 0;
    uint8_t temp = 0;

    // ========== 步骤1：进入配置模式 ==========
    LOG_DEBUG("[BQ27426] Step 1: Entering CONFIG UPDATE mode...\r\n");
    if (!enter_config_update_mode()) {
        LOG_DEBUG("[BQ27426] ERROR: Failed to enter config mode\r\n");
        return false;
    }

    // ========== 步骤2：配置 Design Capacity (同一个 subclass 0x52) ==========
    LOG_DEBUG("[BQ27426] Step 2: Setting design capacity to %d mAh...\r\n", BQ27426_TYPICAL_CAPACITY);

    // 启用 block data 并选择 subclass 0x52, block 0
    read_data[0] = 0x00;
    read_data[1] = 0x52;
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);
    bq27426_delay_ms(1);

    // 读取当前 design capacity
    read_i2c_data(BQ27426_OFFSET_DESIGN_CAPACITY, read_data, 2);
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);
    uint16_t old_capacity = (read_data[0] << 8) | read_data[1];

    if (old_capacity != BQ27426_TYPICAL_CAPACITY) {
        // 计算新校验和
        temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        new_sum = 0xFF - ((temp + (BQ27426_TYPICAL_CAPACITY >> 8) + (BQ27426_TYPICAL_CAPACITY & 0xFF)) & 0xFF);

        // 写入新容量
        read_data[0] = BQ27426_TYPICAL_CAPACITY >> 8;
        read_data[1] = BQ27426_TYPICAL_CAPACITY & 0xFF;
        write_i2c_data(BQ27426_OFFSET_DESIGN_CAPACITY, read_data, 2);
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);
        LOG_DEBUG("[BQ27426] Design capacity updated: %d -> %d mAh\r\n", old_capacity, BQ27426_TYPICAL_CAPACITY);
    } else {
        LOG_DEBUG("[BQ27426] Design capacity already set to %d mAh\r\n", old_capacity);
    }

    // ========== 步骤3：配置 Terminate Voltage (同一个 subclass 0x52) ==========
    LOG_DEBUG("[BQ27426] Step 3: Setting terminate voltage to %d mV...\r\n", BQ27426_TERMINATE_VOLTAGE);

    // 注意：因为步骤2修改了 Design Capacity，校验和已改变
    // 必须重新选择 subclass 和 block，否则会读取到缓存的旧数据
    read_data[0] = 0x00;
    read_data[1] = 0x52;
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);
    bq27426_delay_ms(1);

    // 读取当前 terminate voltage
    read_i2c_data(BQ27426_OFFSET_TERMINATE_VOLTAGE, read_data, 2);
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);
    uint16_t old_voltage = (read_data[0] << 8) | read_data[1];

    if (old_voltage != BQ27426_TERMINATE_VOLTAGE) {
        // 计算新校验和
        temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        new_sum = 0xFF - ((temp + (BQ27426_TERMINATE_VOLTAGE >> 8) + (BQ27426_TERMINATE_VOLTAGE & 0xFF)) & 0xFF);

        // 写入新电压
        read_data[0] = BQ27426_TERMINATE_VOLTAGE >> 8;
        read_data[1] = BQ27426_TERMINATE_VOLTAGE & 0xFF;
        write_i2c_data(BQ27426_OFFSET_TERMINATE_VOLTAGE, read_data, 2);
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);
        LOG_DEBUG("[BQ27426] Terminate voltage updated: %d -> %d mV\r\n", old_voltage, BQ27426_TERMINATE_VOLTAGE);
    } else {
        LOG_DEBUG("[BQ27426] Terminate voltage already set to %d mV\r\n", old_voltage);
    }

    // ========== 步骤4：配置 Design Energy (重要!) ==========
    // 根据 TI SLUUBN3 文档，Design Energy 是四个必须参数之一
    // Design Energy = Design Capacity × Nominal Voltage = 362 × 3.85 = 1394 mWh
    // 存储在 State subclass (0x52) 偏移 14-15
    LOG_DEBUG("[BQ27426] Step 4: Setting design energy to %d mWh...\r\n", BQ27426_DESIGN_ENERGY);

    // 重新选择 subclass 0x52, block 0
    read_data[0] = 0x00;
    read_data[1] = 0x52;
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);
    bq27426_delay_ms(1);

    // 读取 Design Energy (偏移 14-15)
    uint8_t energy_offset = 14;
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_START + energy_offset, read_data, 2);
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);
    uint16_t old_energy = (read_data[0] << 8) | read_data[1];

    if (old_energy != BQ27426_DESIGN_ENERGY) {
        // 计算新校验和
        temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        new_sum = 0xFF - ((temp + (BQ27426_DESIGN_ENERGY >> 8) + (BQ27426_DESIGN_ENERGY & 0xFF)) & 0xFF);

        // 写入新 Design Energy
        read_data[0] = BQ27426_DESIGN_ENERGY >> 8;
        read_data[1] = BQ27426_DESIGN_ENERGY & 0xFF;
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_START + energy_offset, read_data, 2);
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);
        LOG_DEBUG("[BQ27426] Design energy updated: %d -> %d mWh\r\n", old_energy, BQ27426_DESIGN_ENERGY);
    } else {
        LOG_DEBUG("[BQ27426] Design energy already set to %d mWh\r\n", old_energy);
    }

    // ========== 步骤5：配置 Taper Rate (关键!) ==========
    // Taper Rate 是检测电池充满的关键参数
    // Taper Rate = Design Capacity / (0.1 × Taper Current)
    // 我们的终止电流 = 15mA (BQ25188: 5% of 300mA)
    // Taper Rate = 362 / (0.1 × 15) = 362 / 1.5 = 241
    // 存储在 State subclass (0x52) 偏移 16-17
    LOG_DEBUG("[BQ27426] Step 5: Setting taper rate to %d (for 15mA taper current)...\r\n", BQ27426_TAPER_RATE);

    // 重新选择 subclass 0x52, block 0
    read_data[0] = 0x00;
    read_data[1] = 0x52;
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);
    bq27426_delay_ms(1);

    // 读取 Taper Rate (偏移 16-17)
    uint8_t taper_offset = 16;
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_START + taper_offset, read_data, 2);
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);
    uint16_t old_taper = (read_data[0] << 8) | read_data[1];

    if (old_taper != BQ27426_TAPER_RATE) {
        // 计算新校验和
        temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        new_sum = 0xFF - ((temp + (BQ27426_TAPER_RATE >> 8) + (BQ27426_TAPER_RATE & 0xFF)) & 0xFF);

        // 写入新 Taper Rate
        read_data[0] = BQ27426_TAPER_RATE >> 8;
        read_data[1] = BQ27426_TAPER_RATE & 0xFF;
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_START + taper_offset, read_data, 2);
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);
        LOG_DEBUG("[BQ27426] Taper rate updated: %d -> %d (for 15mA taper)\r\n", old_taper, BQ27426_TAPER_RATE);
    } else {
        LOG_DEBUG("[BQ27426] Taper rate already set to %d\r\n", old_taper);
    }

    // ========== 步骤6：配置 Chemistry ID ==========
    // 注意：Chemistry ID 存储在 State subclass (0x52) 偏移 4 的位置
    LOG_DEBUG("[BQ27426] Step 6: Setting chemistry ID to %d (4.4V)...\r\n", BQ27426_FULL_VOLTAGE_4_4V);

    // 重新选择 subclass 0x52, block 0
    read_data[0] = 0x00;
    read_data[1] = 0x52;
    write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CONTROL, read_data, 1);
    write_i2c_data(BQ27426_EXTENDED_DATACLASS, &read_data[1], 1);
    write_i2c_data(BQ27426_EXTENDED_DATABLOCK, &read_data[0], 1);
    bq27426_delay_ms(1);

    // 读取 Chemistry ID (偏移 4-5)
    uint8_t chemid_offset = 4;
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_START + chemid_offset, read_data, 2);
    read_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &old_sum, 1);
    uint16_t old_chemid = (read_data[0] << 8) | read_data[1];

    // Chemistry ID 值映射
    uint16_t new_chemid = 0x3142;  // 4.4V 对应的 ID
    if (BQ27426_FULL_VOLTAGE_4_4V == 0) {
        new_chemid = 0x3230;  // 4.35V
    } else if (BQ27426_FULL_VOLTAGE_4_4V == 1) {
        new_chemid = 0x1202;  // 4.2V
    } else if (BQ27426_FULL_VOLTAGE_4_4V == 2) {
        new_chemid = 0x3142;  // 4.4V
    }

    if (old_chemid != new_chemid) {
        // 计算新校验和
        temp = 0xFF - ((old_sum + read_data[0] + read_data[1]) & 0xFF);
        new_sum = 0xFF - ((temp + (new_chemid >> 8) + (new_chemid & 0xFF)) & 0xFF);

        // 写入新 Chemistry ID
        read_data[0] = new_chemid >> 8;
        read_data[1] = new_chemid & 0xFF;
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_START + chemid_offset, read_data, 2);
        write_i2c_data(BQ27426_EXTENDED_BLOCKDATA_CHECKSUM, &new_sum, 1);
        LOG_DEBUG("[BQ27426] Chemistry ID updated: 0x%04X -> 0x%04X\r\n", old_chemid, new_chemid);
    } else {
        LOG_DEBUG("[BQ27426] Chemistry ID already set to 0x%04X\r\n", old_chemid);
    }

    // ========== 步骤7：退出配置模式 ==========
    LOG_DEBUG("[BQ27426] Step 7: Exiting CONFIG UPDATE mode...\r\n");

    if (!exit_config_update_mode()) {
        LOG_DEBUG("[BQ27426] ERROR: Failed to exit config mode\r\n");
        return false;
    }

    // ========== 步骤8：封印设备 ==========
    seal();

    LOG_DEBUG("[BQ27426] Battery configuration completed successfully\r\n");
    return true;
}

/*===========================================================================*/
/* BQ27426学习算法功能实现                                                   */
/*===========================================================================*/

/*******************************************************************************
 * @fn          uint16_t bq27426_get_update_status(void)
 *******************************************************************************
 * @brief       读取更新状态寄存器
 * @details     通过控制命令获取 BQ27426 的更新状态信息
 * @return      更新状态值，0表示学习完成，其他值表示不同状态，读取失败返回 0
 * @note        用于监控电池学习算法的进度
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_update_status(void) {
    uint16_t data;
    if (execute_control_command(BQ27426_CONTROL_UPDATE_STATUS) != 0) return 0;
    bq27426_delay_ms(1);
    if (read_word(BQ27426_COMMAND_CONTROL, &data) == 0) {
        return data;
    }
    return 0;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_qmax(void)
 *******************************************************************************
 * @brief       获取当前Qmax值
 * @details     读取 BQ27426 的满充容量寄存器作为当前Qmax值
 * @return      Qmax值 (mAh)，表示当前学习到的电池最大容量，读取失败返回 0
 * @note        Qmax是电池学习算法的核心参数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_qmax(void) {
    uint16_t data;
    if (read_word(BQ27426_COMMAND_FULL_CAPACITY, &data) == 0) {
        return data;
    }
    return 0;
}

/*******************************************************************************
 * @fn          bool bq27426_is_qmax_learned(void)
 *******************************************************************************
 * @brief       检查Qmax是否已学习完成
 * @details     通过比较当前Qmax值与默认值以及更新状态来判断学习是否完成
 * @return      true Qmax已学习完成，false Qmax尚未学习或学习未完成
 * @note        Qmax学习是电池容量准确计量的关键过程
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_is_qmax_learned(void) {
    uint16_t qmax = bq27426_get_qmax();
    uint16_t update_status = bq27426_get_update_status();

    // 检查Qmax是否已从默认值更新
    bool qmax_updated = (qmax != BQ27426_DEFAULT_QMAX) && (qmax > 0);

    // 检查更新状态寄存器
    bool update_complete = (update_status == 0);

    return qmax_updated && update_complete;
}

/*******************************************************************************
 * @fn          bool bq27426_check_learning_cycle(void)
 *******************************************************************************
 * @brief       检查学习周期状态
 * @details     检查当前电池状态是否满足Qmax学习条件
 * @return      true 满足学习条件，false 不满足学习条件
 * @note        BQ27426需要在放电状态下且SOC变化超过35%才能进行Qmax学习
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_check_learning_cycle(void) {
    uint16_t flags = bq27426_get_flags();
    uint16_t soc = bq27426_get_soc();
    uint16_t voltage = bq27426_get_voltage();
    int16_t current = bq27426_get_average_current();

    // 检查是否处于放电状态
    bool is_discharging = (flags & BQ27426_FLAG_DISCHARGING) != 0;

    // 检查电池是否经历了足够的DOD变化 (模拟检测)
    static uint16_t last_soc = 100;
    uint16_t soc_change = (last_soc > soc) ? (last_soc - soc) : (soc - last_soc);
    last_soc = soc;

    // BQ27426需要DOD变化>35%才能进行Qmax学习
    bool sufficient_soc_change = (soc_change > 35);

    return is_discharging && sufficient_soc_change;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_battery_health(void)
 *******************************************************************************
 * @brief       获取电池健康度
 * @details     读取 BQ27426 的 SOH (State of Health) 寄存器
 * @return      电池健康度百分比 (0-100%)，表示电池相对于新电池的健康状况，读取失败返回 0
 * @note        SOH是评估电池老化程度的重要指标
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_battery_health(void) {
    uint16_t soh = 0;
    if (read_word(BQ27426_COMMAND_SOH, &soh) == 0) {
        return soh;
    }
    return 0;
}

/*******************************************************************************
 * @fn          bool bq27426_monitor_aging_compensation(void)
 *******************************************************************************
 * @brief       监控电池老化补偿状态
 * @details     通过比较SOH和容量保持率来评估电池老化程度
 * @return      true 电池状态良好无需补偿，false 电池老化严重需要关注
 * @note        当SOH或容量保持率低于80%时认为电池老化严重
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_monitor_aging_compensation(void) {
    uint16_t soh = bq27426_get_battery_health();
    uint16_t full_capacity = bq27426_get_full_charge_capacity();
    uint16_t design_capacity = BQ27426_TYPICAL_CAPACITY;

    // 计算容量保持率
    uint16_t capacity_retention = (full_capacity * 100) / design_capacity;

    // 检查电池是否老化严重
    bool aging_detected = (soh < 80) || (capacity_retention < 80);

    return !aging_detected;
}

/*******************************************************************************
 * @fn          void bq27426_print_learning_status(void)
 *******************************************************************************
 * @brief       打印完整的电池学习状态报告
 * @details     输出电池的所有关键参数和学习状态信息
 * @return      无
 * @note        该函数主要用于调试和监控电池状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_print_learning_status(void) {
    printf("=== BQ27426 Complete Status ===\r\n");

    // 基础电池信息
    uint16_t voltage = bq27426_get_voltage();
    int16_t current = bq27426_get_average_current();
    uint16_t soc = bq27426_get_soc();
    uint16_t remaining_capacity = bq27426_get_remaining_capacity();
    uint16_t full_capacity = bq27426_get_full_charge_capacity();
    float temperature = bq27426_get_temperature();
    uint16_t flags = bq27426_get_flags();

    printf("Battery Info:\r\n");
    printf("  Voltage: %d mV\r\n", voltage);
    printf("  Current: %d mA\r\n", current);
    printf("  SOC: %d%%\r\n", soc);
    printf("  Remaining: %d mAh\r\n", remaining_capacity);
    printf("  Full Capacity: %d mAh\r\n", full_capacity);
    printf("  Temperature: %.1f C\r\n", temperature);
    printf("  Flags: 0x%04X\r\n", flags);

    // 配置信息
    uint16_t actual_chemid = bq27426_read_chemID();
    printf("\r\nConfiguration:\r\n");
    printf("  Design Capacity: %d mAh\r\n", BQ27426_TYPICAL_CAPACITY);
    printf("  Design Energy: %d mWh (calculated: %d × %d)\r\n", 
           BQ27426_DESIGN_ENERGY, BQ27426_TYPICAL_CAPACITY, BQ27426_NOMINAL_VOLTAGE / 1000);
    printf("  Nominal Voltage: %d mV\r\n", BQ27426_NOMINAL_VOLTAGE);
    printf("  Charge Voltage: %d mV\r\n", BQ27426_CHARGE_VOLTAGE);
    printf("  Terminate Voltage: %d mV\r\n", BQ27426_TERMINATE_VOLTAGE);
    printf("  Taper Rate: %d (for %dmA taper current)\r\n", 
           BQ27426_TAPER_RATE, (BQ27426_TYPICAL_CAPACITY * 10) / BQ27426_TAPER_RATE);
    printf("  Chemistry ID: 0x%04X ", actual_chemid);
    if (actual_chemid == 0x3142) {
        printf("(4.4V) [OK]\r\n");
    } else if (actual_chemid == 0x3230) {
        printf("(4.35V) [WARN: expected 4.4V]\r\n");
    } else if (actual_chemid == 0x1202) {
        printf("(4.2V) [WARN: expected 4.4V]\r\n");
    } else {
        printf("(Unknown)\r\n");
    }

    // Qmax 学习状态
    uint16_t qmax = bq27426_get_qmax();
    bool qmax_learned = bq27426_is_qmax_learned();
    printf("\r\nQmax Learning:\r\n");
    printf("  Qmax: %d mAh\r\n", qmax);
    printf("  Qmax Learned: %s\r\n", qmax_learned ? "YES" : "NO");

    // 学习周期状态
    bool learning_active = bq27426_check_learning_cycle();
    printf("\r\nLearning Cycle:\r\n");
    printf("  Status: %s\r\n", learning_active ? "ACTIVE" : "IDLE");

    // 电池健康度
    uint16_t soh = bq27426_get_battery_health();
    printf("\r\nBattery Health:\r\n");
    printf("  State of Health (SOH): %d%%\r\n", soh);

    // 更新状态
    uint16_t update_status = bq27426_get_update_status();
    printf("\r\nUpdate Status:\r\n");
    printf("  Status Register: 0x%04X\r\n", update_status);
    if (update_status & 0x0001) printf("    - Bit 0: Ready for data\r\n");
    if (update_status & 0x0002) printf("    - Bit 1: Cell balancing\r\n");
    if (update_status & 0x0004) printf("    - Bit 2: Qmax update\r\n");
    if (update_status & 0x0008) printf("    - Bit 3: Ra update\r\n");
    if (update_status == 0) printf("    - All updates complete\r\n");

    printf("================================\r\n");
}

/*===========================================================================*/
/* BQ27426 错误检查 API 实现                                                 */
/*===========================================================================*/

/*******************************************************************************
 * @fn          bq27426_error_t bq27426_get_last_error(void)
 *******************************************************************************
 * @brief       获取最后一次操作的错误码
 * @return      bq27426_error_t 错误码枚举值
 *              - BQ27426_ERR_NONE: 无错误
 *              - BQ27426_ERR_I2C_READ: I2C读取失败
 *              - BQ27426_ERR_I2C_WRITE: I2C写入失败
 * @note        调用此函数后错误状态不会自动清除，需调用 bq27426_clear_error()
 * @since       v2.6.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq27426_error_t bq27426_get_last_error(void)
{
    return g_bq27426_last_error;
}

/*******************************************************************************
 * @fn          void bq27426_clear_error(void)
 *******************************************************************************
 * @brief       清除错误状态
 * @note        在确认错误已处理后调用，将错误状态重置为 BQ27426_ERR_NONE
 * @since       v2.6.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_clear_error(void)
{
    g_bq27426_last_error = BQ27426_ERR_NONE;
}

/*===========================================================================*/
/* BQ27426 学习监控增强功能实现                                              */
/*===========================================================================*/

/*******************************************************************************
 * @fn          bool bq27426_check_learning_conditions(void)
 *******************************************************************************
 * @brief       检查完整学习条件（增强版）
 * @details     检查以下条件：
 *              1. 温度在15-35°C范围内
 *              2. 处于放电状态
 *              3. SOC在有效范围（5%-95%）
 *              4. I2C通信正常
 * @return      true 满足所有学习条件，false 不满足
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_check_learning_conditions(void)
{
    // 读取必要参数
    float temp = bq27426_get_temperature();
    uint16_t soc = bq27426_get_soc();
    uint16_t flags = bq27426_get_flags();
    
    // 检查I2C通信是否正常
    if (bq27426_get_last_error() != BQ27426_ERR_NONE) {
        g_learning_monitor.last_fail_reason = BQ27426_LEARN_FAIL_I2C_ERROR;
        return false;
    }
    
    // 检查温度范围（15-35°C为最佳学习温度）
    if (temp < 15.0f) {
        g_learning_monitor.last_fail_reason = BQ27426_LEARN_FAIL_TEMP_LOW;
        return false;
    }
    if (temp > 35.0f) {
        g_learning_monitor.last_fail_reason = BQ27426_LEARN_FAIL_TEMP_HIGH;
        return false;
    }
    
    // 检查SOC范围（避免在过低或过高SOC下学习）
    if (soc < 5 || soc > 95) {
        g_learning_monitor.last_fail_reason = BQ27426_LEARN_FAIL_SOC_CHANGE_LOW;
        return false;
    }
    
    // 检查是否处于放电状态
    bool is_discharging = (flags & BQ27426_FLAG_DISCHARGING) != 0;
    if (!is_discharging) {
        g_learning_monitor.last_fail_reason = BQ27426_LEARN_FAIL_NO_DISCHARGE;
        return false;
    }
    
    g_learning_monitor.last_fail_reason = BQ27426_LEARN_OK;
    return true;
}

/*******************************************************************************
 * @fn          const bq27426_learning_monitor_t* bq27426_get_learning_monitor(void)
 *******************************************************************************
 * @brief       获取学习监控状态
 * @return      指向学习监控结构的指针
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const bq27426_learning_monitor_t* bq27426_get_learning_monitor(void)
{
    return &g_learning_monitor;
}

/*******************************************************************************
 * @fn          uint16_t bq27426_get_learning_progress(void)
 *******************************************************************************
 * @brief       获取学习进度百分比
 * @details     根据已完成周期数和目标周期数计算进度
 *              同时考虑Qmax是否已学习完成
 * @return      0-100 表示进度，0xFFFF表示错误
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_get_learning_progress(void)
{
    if (g_learning_monitor.target_cycles == 0) {
        return 0xFFFF;  // 错误
    }
    
    // 基础进度 = 完成周期 / 目标周期
    uint16_t base_progress = (g_learning_monitor.cycle_count * 100) / g_learning_monitor.target_cycles;
    
    // 如果Qmax已学习完成，确保至少90%
    if (bq27426_is_qmax_learned() && base_progress < 90) {
        base_progress = 90;
    }
    
    // 限制最大100%
    if (base_progress > 100) {
        base_progress = 100;
    }
    
    g_learning_monitor.progress_percent = base_progress;
    return base_progress;
}

/*******************************************************************************
 * @fn          bq27426_learn_fail_reason_t bq27426_get_last_fail_reason(void)
 *******************************************************************************
 * @brief       获取上次学习失败原因
 * @return      失败原因枚举值
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq27426_learn_fail_reason_t bq27426_get_last_fail_reason(void)
{
    return g_learning_monitor.last_fail_reason;
}

/*******************************************************************************
 * @fn          bq27426_learn_fail_reason_t bq27426_diagnose_learning_failure(void)
 *******************************************************************************
 * @brief       诊断学习失败原因
 * @details     自动分析当前电池状态，返回最可能的失败原因
 * @return      诊断结果
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq27426_learn_fail_reason_t bq27426_diagnose_learning_failure(void)
{
    // 首先检查I2C通信
    if (bq27426_get_last_error() != BQ27426_ERR_NONE) {
        return BQ27426_LEARN_FAIL_I2C_ERROR;
    }
    
    float temp = bq27426_get_temperature();
    uint16_t flags = bq27426_get_flags();
    uint16_t update_status = bq27426_get_update_status();
    
    // 检查温度
    if (temp < 10.0f) {
        return BQ27426_LEARN_FAIL_TEMP_LOW;
    }
    if (temp > 45.0f) {
        return BQ27426_LEARN_FAIL_TEMP_HIGH;
    }
    
    // 检查是否在放电
    bool is_discharging = (flags & BQ27426_FLAG_DISCHARGING) != 0;
    if (!is_discharging) {
        return BQ27426_LEARN_FAIL_NO_DISCHARGE;
    }
    
    // 检查更新状态
    if (update_status != 0) {
        // 学习进行中但可能卡住了
        uint32_t elapsed = xTaskGetTickCount() - g_learning_monitor.learning_start_tick;
        if (elapsed > pdMS_TO_TICKS(3600000)) {  // 超过1小时
            return BQ27426_LEARN_FAIL_TIMEOUT;
        }
    }
    
    return BQ27426_LEARN_FAIL_UNKNOWN;
}

/*******************************************************************************
 * @fn          const bq27426_learning_cycle_t* bq27426_get_learning_cycle(uint8_t)
 *******************************************************************************
 * @brief       获取学习周期历史
 * @param[in]   index 周期索引（0-4，0为最近）
 * @return      指向周期记录的指针，NULL表示无效索引
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const bq27426_learning_cycle_t* bq27426_get_learning_cycle(uint8_t index)
{
    if (index >= 5) {
        return NULL;
    }
    
    // 计算实际索引（环形缓冲区）
    uint8_t actual_index = (g_learning_monitor.cycle_count + 4 - index) % 5;
    return &g_learning_monitor.cycles[actual_index];
}

/*******************************************************************************
 * @fn          void bq27426_print_learning_diagnosis(void)
 *******************************************************************************
 * @brief       打印学习诊断报告
 * @details     输出详细的学习状态、失败原因和建议
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_print_learning_diagnosis(void)
{
    printf("\r\n========== BQ27426 Learning Diagnosis ==========\r\n");
    
    // 基础信息
    uint16_t qmax = bq27426_get_qmax();
    uint16_t soc = bq27426_get_soc();
    float temp = bq27426_get_temperature();
    uint16_t progress = bq27426_get_learning_progress();
    
    printf("[Basic Status]\r\n");
    printf("  Current SOC: %d%%\r\n", soc);
    printf("  Current Qmax: %d mAh\r\n", qmax);
    printf("  Temperature: %.1f C\r\n", temp);
    printf("  Learning Progress: %d%%\r\n", progress);
    printf("  Cycles: %d / %d\r\n", g_learning_monitor.cycle_count, g_learning_monitor.target_cycles);
    
    // Qmax学习状态
    printf("\r\n[Qmax Learning Status]\r\n");
    if (bq27426_is_qmax_learned()) {
        printf("  Status: [OK] Completed\r\n");
        printf("  Qmax after learning: %d mAh\r\n", qmax);
    } else {
        printf("  Status: [ING] Learning\r\n");
        printf("  Default Qmax: %d\r\n", BQ27426_DEFAULT_QMAX);
        printf("  Current Qmax: %d\r\n", qmax);
    }
    
    // 失败原因
    printf("\r\n[Diagnosis Result]\r\n");
    bq27426_learn_fail_reason_t reason = bq27426_diagnose_learning_failure();
    switch (reason) {
        case BQ27426_LEARN_OK:
            printf("  Result: [OK] All conditions met\r\n");
            break;
        case BQ27426_LEARN_FAIL_TEMP_LOW:
            printf("  Result: [FAIL] Temperature too low (current: %.1fC, need >15C)\r\n", temp);
            printf("  Suggestion: Use device in warmer environment\r\n");
            break;
        case BQ27426_LEARN_FAIL_TEMP_HIGH:
            printf("  Result: [FAIL] Temperature too high (current: %.1fC, need <35C)\r\n", temp);
            printf("  Suggestion: Wait for device to cool down\r\n");
            break;
        case BQ27426_LEARN_FAIL_NO_DISCHARGE:
            printf("  Result: [FAIL] Not in discharge state\r\n");
            printf("  Suggestion: Disconnect charger, use battery power\r\n");
            break;
        case BQ27426_LEARN_FAIL_SOC_CHANGE_LOW:
            printf("  Result: [FAIL] SOC change insufficient\r\n");
            printf("  Suggestion: Continue using device to consume power\r\n");
            break;
        case BQ27426_LEARN_FAIL_I2C_ERROR:
            printf("  Result: [FAIL] I2C communication error\r\n");
            printf("  Suggestion: Check hardware connection\r\n");
            break;
        case BQ27426_LEARN_FAIL_TIMEOUT:
            printf("  Result: [TIMEOUT] Learning timeout\r\n");
            printf("  Suggestion: Reinitialize fuel gauge\r\n");
            break;
        default:
            printf("  Result: [?] Unknown issue\r\n");
            break;
    }
    
    // 历史记录
    printf("\r\n[Recent Learning Cycles]\r\n");
    if (g_learning_monitor.cycle_count == 0) {
        printf("  No records\r\n");
    } else {
        for (int i = 0; i < 5 && i < g_learning_monitor.cycle_count; i++) {
            const bq27426_learning_cycle_t* cycle = bq27426_get_learning_cycle(i);
            if (cycle && cycle->completed) {
                printf("  Cycle%d: %d%%->%d%%, %dmin, %s\r\n", 
                       i+1,
                       cycle->start_soc,
                       cycle->end_soc,
                       cycle->duration_sec / 60,
                       cycle->completed ? "Completed" : "Incomplete");
            }
        }
    }
    
    // 操作建议
    printf("\r\n[Suggestions]\r\n");
    if (!bq27426_is_qmax_learned()) {
        printf("  1. Ensure battery level is between 20%%-80%%\r\n");
        printf("  2. Use device at room temperature (20-30C)\r\n");
        printf("  3. Complete 3-5 full charge/discharge cycles\r\n");
        printf("  4. Consume at least 30%% power each time\r\n");
    } else {
        printf("  [OK] Qmax learning completed, fuel gauge working normally\r\n");
        printf("  Recommend checking battery health every 3 months\r\n");
    }
    
    printf("================================================\r\n");
}

/*******************************************************************************
 * @fn          void bq27426_reset_learning_monitor(void)
 *******************************************************************************
 * @brief       复位学习监控数据
 * @details     清除周期计数和历史记录，用于重新开始学习
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_reset_learning_monitor(void)
{
    g_learning_monitor.cycle_count = 0;
    g_learning_monitor.progress_percent = 0;
    g_learning_monitor.is_learning = false;
    g_learning_monitor.learning_start_tick = 0;
    g_learning_monitor.last_fail_reason = BQ27426_LEARN_OK;
    
    memset(g_learning_monitor.cycles, 0, sizeof(g_learning_monitor.cycles));
    
    g_cycle_state.in_cycle = false;
    g_cycle_state.min_voltage = 0xFFFF;
    g_cycle_state.max_voltage = 0;
}

/*******************************************************************************
 * @fn          bool bq27426_set_target_learning_cycles(uint8_t)
 *******************************************************************************
 * @brief       设置目标学习周期数
 * @param[in]   cycles 目标周期数（1-10，推荐3-5）
 * @return      true 设置成功，false 参数无效
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_set_target_learning_cycles(uint8_t cycles)
{
    if (cycles < 1 || cycles > 10) {
        return false;
    }
    g_learning_monitor.target_cycles = cycles;
    return true;
}

/*******************************************************************************
 * @fn          void bq27426_learning_monitor_update(void)
 *******************************************************************************
 * @brief       更新学习监控状态
 * @details     需在任务中定期调用（建议每1秒），用于：
 *              1. 检测学习周期开始/结束
 *              2. 记录周期内数据
 *              3. 更新学习进度
 * @since       v2.7.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_learning_monitor_update(void)
{
    uint32_t current_tick = xTaskGetTickCount();
    
    // 限制更新频率（至少1秒间隔）
    if ((current_tick - g_cycle_state.last_update_tick) < pdMS_TO_TICKS(1000)) {
        return;
    }
    g_cycle_state.last_update_tick = current_tick;
    
    // 读取当前状态
    uint16_t soc = bq27426_get_soc();
    uint16_t voltage = bq27426_get_voltage();
    uint16_t flags = bq27426_get_flags();
    bool is_discharging = (flags & BQ27426_FLAG_DISCHARGING) != 0;
    
    // 检测学习周期
    if (!g_cycle_state.in_cycle) {
        // 开始学习周期的条件：放电状态且SOC>50%
        if (is_discharging && soc > 50) {
            g_cycle_state.in_cycle = true;
            g_cycle_state.start_soc = soc;
            g_cycle_state.min_voltage = voltage;
            g_cycle_state.max_voltage = voltage;
            g_cycle_state.cycle_start_tick = current_tick;
            g_learning_monitor.is_learning = true;
            
            if (g_learning_monitor.learning_start_tick == 0) {
                g_learning_monitor.learning_start_tick = current_tick;
            }
        }
    } else {
        // 记录周期内数据
        if (voltage < g_cycle_state.min_voltage) {
            g_cycle_state.min_voltage = voltage;
        }
        if (voltage > g_cycle_state.max_voltage) {
            g_cycle_state.max_voltage = voltage;
        }
        
        // 检测周期结束：充电状态或SOC变化超过40%
        uint16_t soc_change = (g_cycle_state.start_soc > soc) ? 
                              (g_cycle_state.start_soc - soc) : (soc - g_cycle_state.start_soc);
        
        if (!is_discharging || soc_change >= 40) {
            // 周期结束，保存记录
            uint8_t cycle_idx = g_learning_monitor.cycle_count % 5;
            bq27426_learning_cycle_t* cycle = &g_learning_monitor.cycles[cycle_idx];
            
            cycle->start_soc = g_cycle_state.start_soc;
            cycle->end_soc = soc;
            cycle->min_voltage = g_cycle_state.min_voltage;
            cycle->max_voltage = g_cycle_state.max_voltage;
            cycle->duration_sec = (current_tick - g_cycle_state.cycle_start_tick) / configTICK_RATE_HZ;
            cycle->completed = (soc_change >= 35);  // SOC变化>35%视为有效周期
            
            if (cycle->completed) {
                g_learning_monitor.cycle_count++;
            }
            
            // 重置周期状态
            g_cycle_state.in_cycle = false;
            g_cycle_state.min_voltage = 0xFFFF;
            g_cycle_state.max_voltage = 0;
        }
    }
    
    // 更新学习进度
    bq27426_get_learning_progress();
    
    // 检测学习完成
    if (bq27426_is_qmax_learned() && 
        g_learning_monitor.cycle_count >= g_learning_monitor.target_cycles) {
        g_learning_monitor.is_learning = false;
    }
}

/*===========================================================================*/
/* BQ27426 GPC 数据记录功能实现                                              */
/*===========================================================================*/

static volatile bool g_bq27426_log_enabled = false;
static uint32_t g_bq27426_log_elapsed_sec = 0;

/*******************************************************************************
 * @fn          void bq27426_start_data_log(bool enable)
 *******************************************************************************
 * @brief       启动或停止 GPC 数据记录
 * @details     控制 BQ27426 放电数据 CSV 输出开关
 * @param[in]   enable true=开始记录, false=停止记录
 * @since       v2.8.0
 * @author      AI Assistant
 * @date        2026-04-02
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_start_data_log(bool enable)
{
    g_bq27426_log_enabled = enable;
    g_bq27426_log_elapsed_sec = 0;
    if (enable) {
        LOG_INFO("=== BQ27426 GPC DATA LOG START ===\r\n");
    } else {
        LOG_INFO("=== BQ27426 GPC DATA LOG STOP ===\r\n");
    }
}

/*******************************************************************************
 * @fn          bool bq27426_is_data_log_running(void)
 *******************************************************************************
 * @brief       查询数据记录是否正在运行
 * @return      true 正在记录, false 已停止
 * @since       v2.8.0
 ******************************************************************************/
bool bq27426_is_data_log_running(void)
{
    return g_bq27426_log_enabled;
}

/*******************************************************************************
 * @fn          void bq27426_data_log_update(void)
 *******************************************************************************
 * @brief       更新并输出一条 GPC 数据记录
 * @details     需在 bq27426_task 中按固定周期调用（建议 5~10 秒）
 *              输出格式：elapsed_time,voltage,temperature,current
 *              纯数字 CSV，无表头，可直接用于 GPCCEDV 上传
 * @since       v2.8.0
 ******************************************************************************/
void bq27426_data_log_update(void)
{
    if (!g_bq27426_log_enabled) {
        return;
    }

    uint16_t voltage = bq27426_get_voltage();
    int16_t current = bq27426_get_average_current();
    float temp = bq27426_get_temperature();

    /* 输出 CSV 格式：时间(秒), 电压(mV), 温度(°C), 电流(mA, 放电为负) */
    printf("%u,%d,%.1f,%d\r\n",
           g_bq27426_log_elapsed_sec,
           voltage,
           temp,
           current);

    g_bq27426_log_elapsed_sec += 10; /* 与 bq27426_task 的 10s 周期对齐 */
}

/*******************************************************************************
 * @fn          bool bq27426_is_fully_charged(void)
 *******************************************************************************
 * @brief       检查电池是否已充满（100%）
 * @details     结合 SOC、电压和电流判断电池是否真正充满
 *              - SOC >= 99%
 *              - 电压 >= 4350mV (接近 4.4V)
 *              - 电流 < 20mA (充电电流很小)
 * @return      true 已充满，false 未充满
 * @note        用于解决充电到 99% 停止的问题
 * @since       v2.9.0
 * @author      liangxiaohu
 * @date        2026-04-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_is_fully_charged(void)
{
    uint16_t soc = bq27426_get_soc();
    uint16_t voltage = bq27426_get_voltage();
    int16_t current = bq27426_get_average_current();
    
    /* 检查参数有效性 */
    if (soc == 0xFFFF || voltage == 0xFFFF) {
        return false;
    }
    
    /* 充满判断条件：
     * 1. SOC >= 99%
     * 2. 电压 >= 4350mV (接近 4.4V 充电限制电压)
     * 3. 充电电流 < 20mA (进入涓流或停止)
     */
    bool soc_full = (soc >= 99);
    bool voltage_full = (voltage >= 4350);
    bool current_low = (current >= 0 && current < 20);  /* 正电流且小于 20mA */
    
    return soc_full && voltage_full && current_low;
}

/*******************************************************************************
 * @fn          void bq27426_get_charge_status_str(char* buf, uint8_t len)
 *******************************************************************************
 * @brief       获取充电状态建议字符串
 * @details     分析当前充电状态，给出优化建议
 * @param[in]   buf 输出缓冲区
 * @param[in]   len 缓冲区长度
 * @since       v2.9.0
 * @author      liangxiaohu
 * @date        2026-04-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_get_charge_status_str(char* buf, uint8_t len)
{
    if (buf == NULL || len < 10) {
        return;
    }
    
    uint16_t soc = bq27426_get_soc();
    uint16_t voltage = bq27426_get_voltage();
    int16_t current = bq27426_get_average_current();
    uint16_t flags = bq27426_get_flags();
    
    bool is_charging = !(flags & BQ27426_FLAG_DISCHARGING);
    
    if (soc == 0xFFFF) {
        snprintf(buf, len, "Error: I2C");
        return;
    }
    
    if (bq27426_is_fully_charged()) {
        snprintf(buf, len, "Full(100%%)");
    } else if (soc >= 99 && is_charging) {
        /* 99% 但还在充电，可能是终止电流问题 */
        snprintf(buf, len, "Charging(99%%) V=%dmV I=%dmA", voltage, current);
    } else if (is_charging) {
        snprintf(buf, len, "Charging(%d%%)", soc);
    } else {
        snprintf(buf, len, "Discharging(%d%%)", soc);
    }
}
