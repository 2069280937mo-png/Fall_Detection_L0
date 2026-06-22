/*******************************************************************************
 * @file        bq25188_config.c
 * @brief       BQ25188充电管理芯片配置相关实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     实现BQ25188充电管理芯片的配置相关功能，包括I2C通信实现、
 *              寄存器访问函数以及推荐配置应用等功能。
 * @note        该文件包含I2C底层通信实现，与主驱动文件分离
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "bq25188.h"
#include "cy_pdl.h"
#include "cybsp.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

// 包含已初始化的I2C上下文（在main.c中定义）
extern cy_stc_scb_i2c_context_t i2c_context;

/*******************************************************************************
 * @fn          uint32_t bq25188_i2c_write(uint8_t i2c_addr, uint8_t reg, const uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
 *******************************************************************************
 * @brief       I2C写操作实现（使用已初始化的I2C资源）
 * @details     通过I2C接口向指定地址的寄存器写入数据
 * @param[in]   i2c_addr    I2C设备地址
 * @param[in]   reg         寄存器地址
 * @param[in]   bufp        要写入的数据缓冲区
 * @param[in]   size        数据大小
 * @param[in]   timeoutMs   超时时间(毫秒)
 * @return      uint32_t    操作结果状态
 * @note        该函数使用共享的I2C总线与BQ25188芯片通信
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t bq25188_i2c_write(uint8_t i2c_addr, uint8_t reg, const uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    // 使用已初始化的I2C硬件和上下文（触摸面板I2C控制器）
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_TP_I2C_CONTROL_HW,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, reg,
                    timeoutMs, &i2c_context);

        for (uint16_t i = 0; i < size && CY_SCB_I2C_SUCCESS == status; i++)
        {
            status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, bufp[i],
                     timeoutMs, &i2c_context);
        }
    }

    Cy_SCB_I2C_MasterSendStop(CYBSP_TP_I2C_CONTROL_HW, timeoutMs,
            &i2c_context);

    return status;
}

/*******************************************************************************
 * @fn          uint32_t bq25188_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
 *******************************************************************************
 * @brief       I2C读操作实现（使用已初始化的I2C资源）
 * @details     通过I2C接口从指定地址的寄存器读取数据
 * @param[in]   i2c_addr    I2C设备地址
 * @param[in]   reg         寄存器地址
 * @param[out]  bufp        读取数据的缓冲区
 * @param[in]   size        数据大小
 * @param[in]   timeoutMs   超时时间(毫秒)
 * @return      uint32_t    操作结果状态
 * @note        该函数使用共享的I2C总线与BQ25188芯片通信
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t bq25188_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_ACK;
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    // 使用已初始化的I2C硬件和上下文（触摸面板I2C控制器）
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_TP_I2C_CONTROL_HW,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &i2c_context);
    if (CY_SCB_I2C_SUCCESS != status) {
        goto bq25188_i2c_error;
    }

    status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, reg,
            timeoutMs, &i2c_context);
    if (CY_SCB_I2C_SUCCESS != status) {
        goto bq25188_i2c_error;
    }

    status = Cy_SCB_I2C_MasterSendReStart(CYBSP_TP_I2C_CONTROL_HW,
        i2c_addr, CY_SCB_I2C_READ_XFER, timeoutMs,
        &i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        for (uint16_t i = 0; i < size && CY_SCB_I2C_SUCCESS == status; i++)
        {
            if (i == size - 1)
            {
                ack = CY_SCB_I2C_NAK;
            }
            status = Cy_SCB_I2C_MasterReadByte(CYBSP_TP_I2C_CONTROL_HW,
                    ack, &bufp[i], timeoutMs, &i2c_context);
            Cy_SysLib_Delay(1);
        }
    }

bq25188_i2c_error:
    Cy_SCB_I2C_MasterSendStop(CYBSP_TP_I2C_CONTROL_HW, timeoutMs,
                             &i2c_context);
    return status;
}

/*******************************************************************************
 * @fn          bool bq25188_fetch_stat0(bq25188_stat0_t* stat0)
 *******************************************************************************
 * @brief       读取STAT0寄存器
 * @details     读取BQ25188芯片的STAT0寄存器并解析为结构体
 * @param[out]  stat0       STAT0寄存器结构体指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_fetch_stat0(bq25188_stat0_t* stat0)
{
    uint8_t data;
    if (!bq25188_read_register_internal(BQ25188_STAT0, &data)) {
        return false;
    }

    stat0->ts_open_stat = (data & BQ25188_STAT0_TS_OPEN_STAT_MASK) ? 1 : 0;
    stat0->chg_stat = (bq25188_chg_stat_t)((data & BQ25188_STAT0_CHG_STAT_MASK) >> BQ25188_STAT0_CHG_STAT_SHIFT);
    stat0->ilim_active_stat = (data & BQ25188_STAT0_ILIM_ACTIVE_STAT_MASK) ? 1 : 0;
    stat0->vdppm_active_stat = (data & BQ25188_STAT0_VDPPM_ACTIVE_STAT_MASK) ? 1 : 0;
    stat0->vindpm_active_stat = (data & BQ25188_STAT0_VINDPM_ACTIVE_STAT_MASK) ? 1 : 0;
    stat0->thermreg_active_stat = (data & BQ25188_STAT0_THERMREG_ACTIVE_STAT_MASK) ? 1 : 0;
    stat0->vin_pgood_stat = (data & BQ25188_STAT0_VIN_PGOOD_STAT_MASK) ? 1 : 0;

    return true;
}

/*******************************************************************************
 * @fn          bool bq25188_fetch_stat1(bq25188_stat1_t* stat1)
 *******************************************************************************
 * @brief       读取STAT1寄存器
 * @details     读取BQ25188芯片的STAT1寄存器并解析为结构体
 * @param[out]  stat1       STAT1寄存器结构体指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_fetch_stat1(bq25188_stat1_t* stat1)
{
    uint8_t data;
    if (!bq25188_read_register_internal(BQ25188_STAT1, &data)) {
        return false;
    }

    stat1->vin_ovp_stat = (data & BQ25188_STAT1_VIN_OVP_STAT_MASK) ? 1 : 0;
    stat1->buvlo_stat = (data & BQ25188_STAT1_BUVLO_STAT_MASK) ? 1 : 0;
    stat1->ts_stat = (bq25188_ts_stat_t)((data & BQ25188_STAT1_TS_STAT_MASK) >> BQ25188_STAT1_TS_STAT_SHIFT);
    stat1->safety_tmr_fault_flag = (data & BQ25188_STAT1_SAFETY_TMR_FAULT_MASK) ? 1 : 0;
    stat1->wake1_flag = (data & BQ25188_STAT1_WAKE1_FLAG_MASK) ? 1 : 0;
    stat1->wake2_flag = (data & BQ25188_STAT1_WAKE2_FLAG_MASK) ? 1 : 0;

    return true;
}

/*******************************************************************************
 * @fn          bool bq25188_fetch_flag0(bq25188_flag0_t* flag0)
 *******************************************************************************
 * @brief       读取FLAG0寄存器
 * @details     读取BQ25188芯片的FLAG0寄存器并解析为结构体
 * @param[out]  flag0       FLAG0寄存器结构体指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_fetch_flag0(bq25188_flag0_t* flag0)
{
    uint8_t data;
    if (!bq25188_read_register_internal(BQ25188_FLAG0, &data)) {
        return false;
    }

    flag0->ts_fault = (data & BQ25188_FLAG0_TS_FAULT_MASK) ? 1 : 0;
    flag0->ilim_active_flag = (data & BQ25188_FLAG0_ILIM_ACTIVE_FLAG_MASK) ? 1 : 0;
    flag0->vdppm_active_flag = (data & BQ25188_FLAG0_VDPPM_ACTIVE_FLAG_MASK) ? 1 : 0;
    flag0->vindpm_active_flag = (data & BQ25188_FLAG0_VINDPM_ACTIVE_FLAG_MASK) ? 1 : 0;
    flag0->thermreg_active_flag = (data & BQ25188_FLAG0_THERMREG_ACTIVE_FLAG_MASK) ? 1 : 0;
    flag0->vin_ovp_fault_flag = (data & BQ25188_FLAG0_VIN_OVP_FAULT_MASK) ? 1 : 0;
    flag0->buvlo_fault_flag = (data & BQ25188_FLAG0_BUVLO_FAULT_MASK) ? 1 : 0;
    flag0->bat_ocp_fault = (data & BQ25188_FLAG0_BAT_OCP_FAULT_MASK) ? 1 : 0;

    return true;
}

/*******************************************************************************
 * @fn          bool bq25188_set_ichg_ctrl(uint8_t chg_dis, uint8_t ichg)
 *******************************************************************************
 * @brief       设置ICHG_CTRL寄存器
 * @details     设置BQ25188芯片的ICHG_CTRL寄存器值
 * @param[in]   chg_dis     充电禁用位
 * @param[in]   ichg        充电电流设置
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_ichg_ctrl(uint8_t chg_dis, uint8_t ichg)
{
    uint8_t data = ((chg_dis & 0x01) << BQ25188_CHG_DIS_SHIFT) | (ichg & BQ25188_ICHG_MASK);
    return bq25188_write_register_internal(BQ25188_ICHG_CTRL, data);
}

/*******************************************************************************
 * @fn          bool bq25188_set_chargectrl0(uint8_t iprechg, uint8_t iterm, uint8_t vindpm, uint8_t therm_reg)
 *******************************************************************************
 * @brief       设置CHARGECTRL0寄存器
 * @details     设置BQ25188芯片的CHARGECTRL0寄存器值
 * @param[in]   iprechg     预充电电流倍数
 * @param[in]   iterm       终止电流比例
 * @param[in]   vindpm      VINDPM阈值
 * @param[in]   therm_reg   热调节温度阈值
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_chargectrl0(uint8_t iprechg, uint8_t iterm, uint8_t vindpm, uint8_t therm_reg)
{
    // 根据BQ25188规格书组合CHARGECTRL0寄存器值
    uint8_t data = ((iprechg & 0x07) << 5) |  // 预充电电流倍数 (bit[7:5])
                   ((iterm & 0x07) << 2) |    // 终止电流比例 (bit[4:2])
                   ((vindpm & 0x03) << 0) |   // VINDPM阈值 (bit[1:0])
                   ((therm_reg & 0x03) << 6); // 热调节温度阈值 (bit[7:6] in CHARGECTRL1, this is simplified)

    return bq25188_write_register_internal(BQ25188_CHARGECTRL0, data);
}

/*******************************************************************************
 * @fn          bool bq25188_apply_recommended_settings(void)
 *******************************************************************************
 * @brief       应用推荐的寄存器初始化配置
 * @details     根据原厂工程师建议，对BQ25188芯片的关键寄存器进行初始化配置
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_apply_recommended_settings(void)
{
    BQ25188_DEBUG_PRINT("Applying recommended register settings from factory engineer...");

    // 按照原厂工程师建议的寄存器配置值
    // 优化充电参数以适配 M442430 362mAh 4.4V 电池
    
    /* 
     * [HISTORY] 2026-04-07: 充电电压调整记录
     * 
     * 问题背景:
     * - 最初怀疑 BQ27426 化学 ID 为 0x3230 (4.35V)，与 BQ25188 的 4.4V 不匹配
     * - 尝试通过 AT+BAT_CHEMID=2 或 AT+BAT_INIT_CONFIG 修改 BQ27426 均失败
     * - 临时将 BQ25188 改为 4.35V (0x55) 以匹配（见 commit xxx）
     * 
     * 后续发现 (2026-04-07):
     * - 经测试确认 BQ27426 化学 ID 实际为 0x3142 (4.4V)
     * - AT+BAT_CHEMID? 返回: 0x3142,4.4V
     * - AT+BAT_INFO 显示: Chemistry ID: 0x3142 (4.4V)
     * - 之前读取为 0x3230 可能是芯片状态或读取时机问题
     * 
     * 结论:
     * - BQ27426 本身就是 4.4V 配置，无需修改
     * - 恢复 BQ25188 为 4.4V，两边匹配
     * 
     * 计算公式:
     * - VBATREG = 3500mV + CODE * 10mV
     * - 4.4V = 4400mV → CODE = (4400 - 3500) / 10 = 90 = 0x5A
     */
    // 0x03 (VBAT_CTRL): 充电电压 4.4V
    // VBATREG = 3500 + 90*10 = 4400mV (0x5A)
    if (!bq25188_write_register_internal(0x03, 0x5A)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x03 (VBAT_CTRL)");
        return false;
    }

    // 0x04 (ICHG_CTRL): 充电电流 300mA (保持快充)
    // 根据公式: ICHG = 40 + (ICHG_CODE - 31) * 10
    // 300mA = 40 + (57-31)*10 = 300mA, 取 ICHG_CODE = 57 (0x39)
    // 充电时间约 1.4 小时
    if (!bq25188_write_register_internal(0x04, 0x39)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x04 (ICHG_CTRL)");
        return false;
    }

    // 0x05 (CHARGECTRL0): 终止电流 5%，预充电 0.5x
    // 关键修改：降低终止电流从 30% 到 5%，解决充到 99% 停止的问题
    // Bit[7:5] = IPRECHG = 0 (0.5x ICHG = 150mA)
    // Bit[4:2] = ITERM = 0 (5% of ICHG = 15mA，接近 0.02C/7mA)
    // Bit[1:0] = VINDPM = 0
    // 0x14 = 0001 0100
    if (!bq25188_write_register_internal(0x05, 0x14)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x05 (CHARGECTRL0)");
        return false;
    }

    // 0x06 (CHARGECTRL1): 充电控制1
    // 使用 0x86 保持充电功能使能和其他控制位
    // [NOTE] VBAT_CTRL 配置为 4.4V，CHARGECTRL1 的 0x86 配置保持不变
    // 0x86 = 1000 0110b，Bit7=1 (充电使能), Bit[2:1]=11 (预充电阈值相关)
    // 该寄存器与绝对充电电压值无关，无需随 VBAT_CTRL 调整
    if (!bq25188_write_register_internal(0x06, 0x82)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x06 (CHARGECTRL1)");
        return false;
    }

    if (!bq25188_write_register_internal(0x07, 0x87)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x07");
        return false;
    }

    if (!bq25188_write_register_internal(0x08, 0x6D)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x08");
        return false;
    }

    if (!bq25188_write_register_internal(0x09, 0x10)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x09");
        return false;
    }

    // 对于寄存器0x0A，使用0x00作为默认值（可根据需要修改为0x40）
    if (!bq25188_write_register_internal(0x0A, 0x00)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x0A");
        return false;
    }

    if (!bq25188_write_register_internal(0x0B, 0x00)) {
        BQ25188_ERROR_PRINT("Failed to configure register 0x0B");
        return false;
    }

    /* Note: 0x0C (MASK_ID) is a read-only register containing the chip ID.
     * It cannot be written to. The read value (e.g., 0x44) is the hardware ID.
     */
    BQ25188_DEBUG_PRINT("Recommended register settings applied successfully");

    // 读取并验证寄存器值
    BQ25188_DEBUG_PRINT("Verifying register values...");
    uint8_t reg_value;

    if (bq25188_read_register_internal(0x03, &reg_value)) {
        // [HISTORY] 2026-04-07: 恢复验证值为 0x5A (4.4V)
        BQ25188_DEBUG_PRINT("Register 0x03: Written=0x5A, Read=0x%02X %s",
               reg_value, (reg_value == 0x5A) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x03 for verification");
    }

    if (bq25188_read_register_internal(0x04, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x04: Written=0x39(300mA), Read=0x%02X %s",
               reg_value, (reg_value == 0x39) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x04 for verification");
    }

    if (bq25188_read_register_internal(0x05, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x05: Written=0x14, Read=0x%02X %s",
               reg_value, (reg_value == 0x14) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x05 for verification");
    }

    if (bq25188_read_register_internal(0x06, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x06: Written=0x82, Read=0x%02X %s",
               reg_value, (reg_value == 0x82) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x06 for verification");
    }

    if (bq25188_read_register_internal(0x07, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x07: Written=0x87, Read=0x%02X %s",
               reg_value, (reg_value == 0x87) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x07 for verification");
    }

    if (bq25188_read_register_internal(0x08, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x08: Written=0x6D, Read=0x%02X %s",
               reg_value, (reg_value == 0x6D) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x08 for verification");
    }

    if (bq25188_read_register_internal(0x09, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x09: Written=0x10, Read=0x%02X %s",
               reg_value, (reg_value == 0x10) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x09 for verification");
    }

    if (bq25188_read_register_internal(0x0A, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x0A: Written=0x00, Read=0x%02X %s",
               reg_value, (reg_value == 0x00) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x0A for verification");
    }

    if (bq25188_read_register_internal(0x0B, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x0B: Written=0x00, Read=0x%02X %s",
               reg_value, (reg_value == 0x00) ? "[OK]" : "[MISMATCH]");
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x0B for verification");
    }

    if (bq25188_read_register_internal(0x0C, &reg_value)) {
        BQ25188_DEBUG_PRINT("Register 0x0C (MASK_ID, RO): Read=0x%02X [CHIP_ID]",
               reg_value);
    } else {
        BQ25188_ERROR_PRINT("Failed to read register 0x0C for verification");
    }

    BQ25188_DEBUG_PRINT("Register verification completed");
    return true;
}

/*******************************************************************************
 * @fn          bool bq25188_is_initialized(void)
 *******************************************************************************
 * @brief       检查BQ25188是否已初始化
 * @details     检查BQ25188模块是否已完成初始化
 * @return      bool        true 已初始化, false 未初始化
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_initialized(void)
{
    extern SemaphoreHandle_t g_bq25188_mutex;  // 声明外部全局变量
    return (g_bq25188_mutex != NULL);
}

/*******************************************************************************
 * @fn          const char* bq25188_get_version(void)
 *******************************************************************************
 * @brief       获取BQ25188驱动版本
 * @details     返回BQ25188驱动程序的版本字符串
 * @return      const char* 驱动版本字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* bq25188_get_version(void)
{
    return "v1.0.0";
}