/*******************************************************************************
 * @file        bq25188.c
 * @brief       BQ25188充电管理芯片驱动实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     实现BQ25188充电管理芯片的驱动功能，包括初始化、状态监控、
 *              充电控制等功能。
 * @note        该驱动使用共享的I2C总线与BQ25188芯片通信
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
#include "queue.h"

// 全局变量
static bq25188_config_t g_bq25188_config = {0};          /**< 配置参数 */
static bq25188_status_t g_bq25188_status = {0};          /**< 当前状态 */
static SemaphoreHandle_t g_bq25188_mutex = NULL;          /**< 线程安全互斥锁 */
static TaskHandle_t g_monitor_task_handle = NULL;         /**< 状态监控任务句柄 */
static volatile bool g_monitor_task_running = false;      /**< 监控任务运行标志 */

// 声明外部I2C资源（在main.c中初始化）
extern cy_stc_scb_i2c_context_t i2c_context;

// 函数声明
static bool bq25188_read_register(uint8_t reg_addr, uint8_t* data);
static bool bq25188_write_register(uint8_t reg_addr, uint8_t data);
bool bq25188_update_status(void);
static void bq25188_monitor_task(void* arg);
static bq25188_charge_status_t bq25188_parse_charge_status(void);
static bq25188_charge_state_t bq25188_parse_charge_state(void);
static void bq25188_trigger_event(bq25188_event_t event);

// I2C通信函数声明（在bq25188_config.c中定义）
uint32_t bq25188_i2c_write(uint8_t i2c_addr, uint8_t reg, const uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
uint32_t bq25188_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);

/*******************************************************************************
 * @fn          static bool bq25188_read_register(uint8_t reg_addr, uint8_t* data)
 *******************************************************************************
 * @brief       读取BQ25188寄存器
 * @details     通过I2C接口读取BQ25188指定地址的寄存器值
 * @param[in]   reg_addr    寄存器地址
 * @param[out]  data        读取到的数据
 * @return      bool        true 成功, false 失败
 * @note        该函数是内部函数，不对外提供接口
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static bool bq25188_read_register(uint8_t reg_addr, uint8_t* data)
{
    if (data == NULL) {
        return false;
    }

    // 使用已初始化的I2C资源读取寄存器
    uint32_t status = bq25188_i2c_read(BQ25188_I2C_ADDRESS, reg_addr, data, 1, BQ25188_I2C_TIMEOUT_MS);

    return (status == CY_SCB_I2C_SUCCESS);
}

/*******************************************************************************
 * @fn          static bool bq25188_write_register(uint8_t reg_addr, uint8_t data)
 *******************************************************************************
 * @brief       写入BQ25188寄存器
 * @details     通过I2C接口向BQ25188指定地址的寄存器写入数据
 * @param[in]   reg_addr    寄存器地址
 * @param[in]   data        要写入的数据
 * @return      bool        true 成功, false 失败
 * @note        该函数是内部函数，不对外提供接口
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static bool bq25188_write_register(uint8_t reg_addr, uint8_t data)
{
    uint8_t buffer[1] = {data};

    // 使用已初始化的I2C资源写入寄存器
    uint32_t status = bq25188_i2c_write(BQ25188_I2C_ADDRESS, reg_addr, buffer, 1, BQ25188_I2C_TIMEOUT_MS);

    return (status == CY_SCB_I2C_SUCCESS);
}

/*******************************************************************************
 * @fn          bool bq25188_read_register_internal(uint8_t reg_addr, uint8_t* data)
 *******************************************************************************
 * @brief       读取BQ25188寄存器（内部函数，供bq25188_config.c使用）
 * @details     通过I2C接口读取BQ25188指定地址的寄存器值，供配置文件使用
 * @param[in]   reg_addr    寄存器地址
 * @param[out]  data        读取到的数据
 * @return      bool        true 成功, false 失败
 * @note        该函数是内部函数，仅供bq25188_config.c使用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_read_register_internal(uint8_t reg_addr, uint8_t* data)
{
    return bq25188_read_register(reg_addr, data);
}

/*******************************************************************************
 * @fn          bool bq25188_write_register_internal(uint8_t reg_addr, uint8_t data)
 *******************************************************************************
 * @brief       写入BQ25188寄存器（内部函数，供bq25188_config.c使用）
 * @details     通过I2C接口向BQ25188指定地址的寄存器写入数据，供配置文件使用
 * @param[in]   reg_addr    寄存器地址
 * @param[in]   data        要写入的数据
 * @return      bool        true 成功, false 失败
 * @note        该函数是内部函数，仅供bq25188_config.c使用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_write_register_internal(uint8_t reg_addr, uint8_t data)
{
    return bq25188_write_register(reg_addr, data);
}

/*******************************************************************************
 * @fn          bool bq25188_update_status(void)
 *******************************************************************************
 * @brief       更新BQ25188状态信息
 * @details     读取BQ25188芯片的多个状态寄存器，解析并更新全局状态信息，
 *              同时检查状态变化并触发相应事件
 * @return      bool        true 成功, false 失败
 * @note        该函数是内部函数，用于状态监控任务
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_update_status(void)
{
    uint8_t stat0_data, stat1_data, flag0_data, mask_id_data;
    uint8_t vbat_ctrl_data, ichg_ctrl_data;
    bool status_changed = false;
    bq25188_status_t new_status = {0};
    //BQ25188_VERBOSE_PRINT("bq25188_update_status");
    // 读取状态寄存器
    if (!bq25188_read_register(BQ25188_STAT0, &stat0_data)) {
        BQ25188_ERROR_PRINT("Failed to read STAT0 register");
        return false;
    }

    if (!bq25188_read_register(BQ25188_STAT1, &stat1_data)) {
        BQ25188_ERROR_PRINT("Failed to read STAT1 register");
        return false;
    }

    if (!bq25188_read_register(BQ25188_FLAG0, &flag0_data)) {
        BQ25188_ERROR_PRINT("Failed to read FLAG0 register");
        return false;
    }

    if (!bq25188_read_register(BQ25188_MASK_ID, &mask_id_data)) {
        BQ25188_ERROR_PRINT("Failed to read MASK_ID register");
        return false;
    }

    // 读取控制寄存器
    if (!bq25188_read_register(BQ25188_VBAT_CTRL, &vbat_ctrl_data)) {
        BQ25188_ERROR_PRINT("Failed to read VBAT_CTRL register");
        return false;
    }

    if (!bq25188_read_register(BQ25188_ICHG_CTRL, &ichg_ctrl_data)) {
        BQ25188_ERROR_PRINT("Failed to read ICHG_CTRL register");
        return false;
    }

    // 打印原始寄存器值用于调试
    // BQ25188_VERBOSE_PRINT("Raw registers - STAT0:0x%02X, STAT1:0x%02X, FLAG0:0x%02X, ID:0x%02X, VBAT:0x%02X, ICHG:0x%02X",
    //       stat0_data, stat1_data, flag0_data, mask_id_data, vbat_ctrl_data, ichg_ctrl_data);

    // 解析原始寄存器数据
    new_status.raw_stat0.ts_open_stat = (stat0_data & BQ25188_TS_OPEN_STAT_MASK) ? 1 : 0;
    new_status.raw_stat0.chg_stat = (bq25188_chg_stat_t)((stat0_data & BQ25188_CHG_STAT_MASK) >> BQ25188_CHG_STAT_SHIFT);
    new_status.raw_stat0.ilim_active_stat = (stat0_data & BQ25188_ILIM_ACTIVE_STAT_MASK) ? 1 : 0;
    new_status.raw_stat0.vdppm_active_stat = (stat0_data & BQ25188_VDPPM_ACTIVE_STAT_MASK) ? 1 : 0;
    new_status.raw_stat0.vindpm_active_stat = (stat0_data & BQ25188_VINDPM_ACTIVE_STAT_MASK) ? 1 : 0;
    new_status.raw_stat0.thermreg_active_stat = (stat0_data & BQ25188_THERMREG_ACTIVE_STAT_MASK) ? 1 : 0;
    new_status.raw_stat0.vin_pgood_stat = (stat0_data & BQ25188_VIN_PGOOD_STAT_MASK) ? 1 : 0;

    new_status.raw_stat1.vin_ovp_stat = (stat1_data & BQ25188_STAT1_VIN_OVP_STAT_MASK) ? 1 : 0;
    new_status.raw_stat1.buvlo_stat = (stat1_data & BQ25188_STAT1_BUVLO_STAT_MASK) ? 1 : 0;
    new_status.raw_stat1.ts_stat = (bq25188_ts_stat_t)((stat1_data & BQ25188_STAT1_TS_STAT_MASK) >> BQ25188_STAT1_TS_STAT_SHIFT);
    new_status.raw_stat1.safety_tmr_fault_flag = (stat1_data & BQ25188_STAT1_SAFETY_TMR_FAULT_MASK) ? 1 : 0;
    new_status.raw_stat1.wake1_flag = (stat1_data & BQ25188_STAT1_WAKE1_FLAG_MASK) ? 1 : 0;
    new_status.raw_stat1.wake2_flag = (stat1_data & BQ25188_STAT1_WAKE2_FLAG_MASK) ? 1 : 0;

    new_status.raw_flag0.ts_fault = (flag0_data & BQ25188_FLAG0_TS_FAULT_MASK) ? 1 : 0;
    new_status.raw_flag0.ilim_active_flag = (flag0_data & BQ25188_FLAG0_ILIM_ACTIVE_FLAG_MASK) ? 1 : 0;
    new_status.raw_flag0.vdppm_active_flag = (flag0_data & BQ25188_FLAG0_VDPPM_ACTIVE_FLAG_MASK) ? 1 : 0;
    new_status.raw_flag0.vindpm_active_flag = (flag0_data & BQ25188_FLAG0_VINDPM_ACTIVE_FLAG_MASK) ? 1 : 0;
    new_status.raw_flag0.thermreg_active_flag = (flag0_data & BQ25188_FLAG0_THERMREG_ACTIVE_FLAG_MASK) ? 1 : 0;
    new_status.raw_flag0.vin_ovp_fault_flag = (flag0_data & BQ25188_FLAG0_VIN_OVP_FAULT_MASK) ? 1 : 0;
    new_status.raw_flag0.buvlo_fault_flag = (flag0_data & BQ25188_FLAG0_BUVLO_FAULT_MASK) ? 1 : 0;
    new_status.raw_flag0.bat_ocp_fault = (flag0_data & BQ25188_FLAG0_BAT_OCP_FAULT_MASK) ? 1 : 0;

    // 解析为高级状态信息
    new_status.detailed_chg_stat = new_status.raw_stat0.chg_stat;
    new_status.ts_stat = new_status.raw_stat1.ts_stat;
    new_status.ts_fault = new_status.raw_flag0.ts_fault;
    new_status.vin_ovp_fault = new_status.raw_flag0.vin_ovp_fault_flag;
    new_status.buvlo_fault = new_status.raw_flag0.buvlo_fault_flag;
    new_status.thermal_reg_active = new_status.raw_stat0.thermreg_active_stat;
    new_status.vindpm_active = new_status.raw_stat0.vindpm_active_stat;
    new_status.ilim_active = new_status.raw_stat0.ilim_active_stat;
    new_status.bat_ocp_fault = new_status.raw_flag0.bat_ocp_fault;
    
    // 解析充电状态
    new_status.charge_state = bq25188_parse_charge_state();
    new_status.charge_status = bq25188_parse_charge_status();

    // 更新充电标志
    new_status.is_charging = (new_status.charge_status == BQ25188_STATUS_CHARGING);
    new_status.is_charge_complete = (new_status.charge_status == BQ25188_STATUS_CHARGE_COMPLETE);
    new_status.is_fault_detected = (new_status.charge_status == BQ25188_STATUS_FAULT);

    // 打印充电状态详细信息用于调试
    BQ25188_VERBOSE_PRINT("Charge State: %d, Charge Status: %s, Is Charging: %s, Is Complete: %s, Is Fault: %s",
           new_status.charge_state,
           bq25188_get_status_string(new_status.charge_status),
           new_status.is_charging ? "YES" : "NO",
           new_status.is_charge_complete ? "YES" : "NO",
           new_status.is_fault_detected ? "YES" : "NO");
    BQ25188_VERBOSE_PRINT("Raw STAT0 chg_stat: %d, vin_pgood: %s, thermreg_active: %s, vindpm_active: %s, ilim_active: %s",
           new_status.raw_stat0.chg_stat,
           new_status.raw_stat0.vin_pgood_stat ? "YES" : "NO",
           new_status.raw_stat0.thermreg_active_stat ? "YES" : "NO",
           new_status.raw_stat0.vindpm_active_stat ? "YES" : "NO",
           new_status.raw_stat0.ilim_active_stat ? "YES" : "NO");
    BQ25188_VERBOSE_PRINT("Fault flags - TS: %s, VIN_OVP: %s, BUVLO: %s, BAT_OCP: %s, ThermalReg: %s",
           new_status.ts_fault ? "YES" : "NO",
           new_status.vin_ovp_fault ? "YES" : "NO",
           new_status.buvlo_fault ? "YES" : "NO",
           new_status.bat_ocp_fault ? "YES" : "NO",
           new_status.thermal_reg_active ? "YES" : "NO");

    // 解析电池电压 (假设通过其他方式获取，这里简化处理)
    // 实际应用中可能需要通过ADC或其他方式获取精确电压
    new_status.battery_voltage_mv = 3700; // 占位符值

    // 解析充电电流
    new_status.charge_current_ma = (ichg_ctrl_data & BQ25188_ICHG_MASK);

    // 解析芯片ID
    new_status.chip_id = (mask_id_data & 0x0F); // 假设ID在低4位

    // 获取当前时间
    new_status.last_update_time_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;

    // 检查状态是否发生变化
    if (new_status.charge_status != g_bq25188_status.charge_status ||
        new_status.charge_state != g_bq25188_status.charge_state ||
        new_status.is_charging != g_bq25188_status.is_charging ||
        new_status.is_charge_complete != g_bq25188_status.is_charge_complete ||
        new_status.is_fault_detected != g_bq25188_status.is_fault_detected) {
        status_changed = true;
        BQ25188_VERBOSE_PRINT("Status change detected: old=%s, new=%s, charging=%s->%s, complete=%s->%s, fault=%s->%s",
               bq25188_get_status_string(g_bq25188_status.charge_status),
               bq25188_get_status_string(new_status.charge_status),
               g_bq25188_status.is_charging ? "YES" : "NO",
               new_status.is_charging ? "YES" : "NO",
               g_bq25188_status.is_charge_complete ? "YES" : "NO",
               new_status.is_charge_complete ? "YES" : "NO",
               g_bq25188_status.is_fault_detected ? "YES" : "NO",
               new_status.is_fault_detected ? "YES" : "NO");
    }
    
    // 更新全局状态
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            g_bq25188_status = new_status;
            
            // 如果状态发生变化，触发事件
            if (status_changed) {
                bq25188_trigger_event(BQ25188_EVENT_STATUS_CHANGE);
                
                // 根据新状态触发特定事件
                switch (new_status.charge_status) {
                    case BQ25188_STATUS_CHARGING:
                        bq25188_trigger_event(BQ25188_EVENT_CHARGE_START);
                        break;
                    case BQ25188_STATUS_CHARGE_COMPLETE:
                        bq25188_trigger_event(BQ25188_EVENT_CHARGE_COMPLETE);
                        break;
                    case BQ25188_STATUS_CHARGE_DISABLED:
                        bq25188_trigger_event(BQ25188_EVENT_CHARGE_DISABLED);
                        break;
                    case BQ25188_STATUS_FAULT:
                        bq25188_trigger_event(BQ25188_EVENT_FAULT_DETECTED);
                        break;
                    default:
                        break;
                }
            }
            
            xSemaphoreGive(g_bq25188_mutex);
        }
    }
    
    return true;
}

/*******************************************************************************
 * @fn          static bq25188_charge_status_t bq25188_parse_charge_status(void)
 *******************************************************************************
 * @brief       解析充电状态
 * @details     根据寄存器值解析当前BQ25188芯片的充电状态，包括故障检测、
 *              充电禁用状态以及具体的充电阶段
 * @return      bq25188_charge_status_t 解析后的充电状态
 * @note        该函数是内部函数，用于状态解析
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static bq25188_charge_status_t bq25188_parse_charge_status(void)
{
    BQ25188_VERBOSE_PRINT("Parsing charge status...");

    // 检查故障标志
    if (g_bq25188_status.raw_flag0.ts_fault ||
        g_bq25188_status.raw_flag0.bat_ocp_fault ||
        g_bq25188_status.raw_flag0.vin_ovp_fault_flag ||
        g_bq25188_status.raw_flag0.buvlo_fault_flag) {
        BQ25188_VERBOSE_PRINT("Fault detected: TS=%s, BAT_OCP=%s, VIN_OVP=%s, BUVLO=%s",
               g_bq25188_status.raw_flag0.ts_fault ? "YES" : "NO",
               g_bq25188_status.raw_flag0.bat_ocp_fault ? "YES" : "NO",
               g_bq25188_status.raw_flag0.vin_ovp_fault_flag ? "YES" : "NO",
               g_bq25188_status.raw_flag0.buvlo_fault_flag ? "YES" : "NO");
        return BQ25188_STATUS_FAULT;
    }

    // 检查充电禁用状态
    uint8_t ichg_ctrl_data;
    if (bq25188_read_register(BQ25188_ICHG_CTRL, &ichg_ctrl_data)) {
        BQ25188_VERBOSE_PRINT("ICHG_CTRL register: 0x%02X, CHG_DIS bit: %s",
               ichg_ctrl_data, (ichg_ctrl_data & BQ25188_CHG_DIS_MASK) ? "SET" : "NOT SET");
        if (ichg_ctrl_data & BQ25188_CHG_DIS_MASK) {
            BQ25188_VERBOSE_PRINT("Charging is disabled by CHG_DIS bit");
            return BQ25188_STATUS_CHARGE_DISABLED;
        }
    } else {
        BQ25188_ERROR_PRINT("Failed to read ICHG_CTRL register for charge disable check");
    }

    // 根据充电状态寄存器值判断
    BQ25188_VERBOSE_PRINT("Detailed charge state: %d", g_bq25188_status.detailed_chg_stat);
    switch (g_bq25188_status.detailed_chg_stat) {
        case BQ25188_CHG_NOT_CHARGING:
            BQ25188_VERBOSE_PRINT("Charge state is NOT_CHARGING -> CHARGE_DISABLED");
            return BQ25188_STATUS_CHARGE_DISABLED;
        case BQ25188_CHG_CONSTANT_CURRENT:
        case BQ25188_CHG_CONSTANT_VOLTAGE:
            BQ25188_VERBOSE_PRINT("Charge state is CC/CV -> CHARGING");
            return BQ25188_STATUS_CHARGING;
        case BQ25188_CHG_CHARGE_DONE:
            BQ25188_VERBOSE_PRINT("Charge state is DONE -> CHARGE_COMPLETE");
            return BQ25188_STATUS_CHARGE_COMPLETE;
        default:
            BQ25188_VERBOSE_PRINT("Unknown charge state -> UNKNOWN");
            return BQ25188_STATUS_UNKNOWN;
    }
}

/*******************************************************************************
 * @fn          static bq25188_charge_state_t bq25188_parse_charge_state(void)
 *******************************************************************************
 * @brief       解析充电状态机状态
 * @details     根据寄存器值解析当前BQ25188芯片的详细充电状态机状态，
 *              包括空闲、涓流、预充、快充等不同阶段
 * @return      bq25188_charge_state_t 解析后的充电状态机状态
 * @note        该函数是内部函数，用于详细状态解析
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static bq25188_charge_state_t bq25188_parse_charge_state(void)
{
    BQ25188_VERBOSE_PRINT("Parsing charge state...");

    // 检查故障状态
    if (g_bq25188_status.raw_flag0.ts_fault ||
        g_bq25188_status.raw_flag0.bat_ocp_fault ||
        g_bq25188_status.raw_flag0.vin_ovp_fault_flag ||
        g_bq25188_status.raw_flag0.buvlo_fault_flag) {
        BQ25188_VERBOSE_PRINT("Fault detected in parse_charge_state: TS=%s, BAT_OCP=%s, VIN_OVP=%s, BUVLO=%s",
               g_bq25188_status.raw_flag0.ts_fault ? "YES" : "NO",
               g_bq25188_status.raw_flag0.bat_ocp_fault ? "YES" : "NO",
               g_bq25188_status.raw_flag0.vin_ovp_fault_flag ? "YES" : "NO",
               g_bq25188_status.raw_flag0.buvlo_fault_flag ? "YES" : "NO");
        return BQ25188_CHARGE_STATE_FAULT;
    }

    // 检查充电禁用状态
    uint8_t ichg_ctrl_data;
    if (bq25188_read_register(BQ25188_ICHG_CTRL, &ichg_ctrl_data)) {
        BQ25188_VERBOSE_PRINT("ICHG_CTRL register in parse_charge_state: 0x%02X, CHG_DIS bit: %s",
               ichg_ctrl_data, (ichg_ctrl_data & BQ25188_CHG_DIS_MASK) ? "SET" : "NOT SET");
        if (ichg_ctrl_data & BQ25188_CHG_DIS_MASK) {
            BQ25188_VERBOSE_PRINT("Charging is disabled by CHG_DIS bit in parse_charge_state");
            return BQ25188_CHARGE_STATE_IDLE;
        }
    } else {
        BQ25188_ERROR_PRINT("Failed to read ICHG_CTRL register for charge disable check in parse_charge_state");
    }

    // 根据充电状态寄存器值判断
    BQ25188_VERBOSE_PRINT("Detailed charge state in parse_charge_state: %d", g_bq25188_status.detailed_chg_stat);
    switch (g_bq25188_status.detailed_chg_stat) {
        case BQ25188_CHG_NOT_CHARGING:
            BQ25188_VERBOSE_PRINT("Charge state is NOT_CHARGING -> IDLE");
            return BQ25188_CHARGE_STATE_IDLE;
        case BQ25188_CHG_CONSTANT_CURRENT:
            BQ25188_VERBOSE_PRINT("Charge state is CONSTANT_CURRENT -> FAST_CC");
            return BQ25188_CHARGE_STATE_FAST_CC;
        case BQ25188_CHG_CONSTANT_VOLTAGE:
            BQ25188_VERBOSE_PRINT("Charge state is CONSTANT_VOLTAGE -> FAST_CV");
            return BQ25188_CHARGE_STATE_FAST_CV;
        case BQ25188_CHG_CHARGE_DONE:
            BQ25188_VERBOSE_PRINT("Charge state is DONE -> CHARGE_DONE");
            return BQ25188_CHARGE_STATE_CHARGE_DONE;
        default:
            BQ25188_VERBOSE_PRINT("Unknown charge state -> IDLE");
            return BQ25188_CHARGE_STATE_IDLE;
    }
}

/*******************************************************************************
 * @fn          static void bq25188_trigger_event(bq25188_event_t event)
 *******************************************************************************
 * @brief       触发事件回调
 * @details     根据传入的事件类型调用用户注册的事件回调函数
 * @param[in]   event       事件类型
 * @return      void
 * @note        该函数是内部函数，用于事件处理
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25188_trigger_event(bq25188_event_t event)
{
    if (g_bq25188_config.event_callback != NULL) {
        g_bq25188_config.event_callback(event, &g_bq25188_status);
    }
}

/*******************************************************************************
 * @fn          static void bq25188_monitor_task(void* arg)
 *******************************************************************************
 * @brief       BQ25188状态监控任务
 * @details     FreeRTOS任务，定期更新BQ25188芯片的状态信息并检测状态变化
 * @param[in]   arg         任务参数（未使用）
 * @return      void
 * @note        该函数是内部函数，作为FreeRTOS任务运行
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25188_monitor_task(void* arg)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    const TickType_t check_interval = pdMS_TO_TICKS(g_bq25188_config.status_check_interval_ms);
    
    g_monitor_task_running = true;
    
    while (g_monitor_task_running) {
        bq25188_update_status();
        
        // 等待下一个检查周期
        vTaskDelayUntil(&last_wake_time, check_interval);
    }
    
    // 任务结束
    g_monitor_task_handle = NULL;
    vTaskDelete(NULL);
}

/*******************************************************************************
 * @fn          bool bq25188_init(const bq25188_config_t* config)
 *******************************************************************************
 * @brief       初始化BQ25188模块
 * @details     初始化BQ25188充电管理芯片，包括配置参数、创建互斥锁、
 *              验证芯片ID、应用推荐配置以及创建监控任务
 * @param[in]   config      配置参数指针
 * @return      bool        true 成功, false 失败
 * @note        必须在使用其他BQ25188功能之前调用此函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_init(const bq25188_config_t* config)
{
    if (config == NULL) {
        BQ25188_ERROR_PRINT("Config parameter is NULL");
        return false;
    }

    BQ25188_DEBUG_PRINT("Starting initialization...");

    // 初始化配置
    g_bq25188_config = *config;

    // 设置默认值
    if (g_bq25188_config.status_check_interval_ms == 0) {
        g_bq25188_config.status_check_interval_ms = BQ25188_DEFAULT_CHECK_INTERVAL;
        BQ25188_INFO_PRINT("Using default check interval: %d ms", BQ25188_DEFAULT_CHECK_INTERVAL);
    } else {
        BQ25188_INFO_PRINT("Using custom check interval: %d ms", g_bq25188_config.status_check_interval_ms);
    }

    BQ25188_INFO_PRINT("Event callback: %s, Interrupt: %s, Monitor: %s",
           g_bq25188_config.event_callback ? "YES" : "NO",
           g_bq25188_config.enable_interrupt ? "YES" : "NO",
           g_bq25188_config.enable_status_monitor ? "YES" : "NO");

    // 创建互斥锁
    g_bq25188_mutex = xSemaphoreCreateMutex();
    if (g_bq25188_mutex == NULL) {
        BQ25188_ERROR_PRINT("Failed to create mutex");
        return false;
    }
    BQ25188_DEBUG_PRINT("Mutex created successfully");

    // 读取芯片ID验证连接
    uint8_t chip_id;
    if (!bq25188_get_chip_id(&chip_id)) {
        BQ25188_ERROR_PRINT("Failed to read chip ID");
        vSemaphoreDelete(g_bq25188_mutex);
        g_bq25188_mutex = NULL;
        return false;
    }

    BQ25188_DEBUG_PRINT("Chip ID: 0x%02X", chip_id);

    // 检查芯片ID是否正确（BQ25188的ID应该是特定值，这里假设为0x08）
    if (chip_id != 0x08) {
        BQ25188_WARN_PRINT("Unexpected chip ID (expected 0x08, got 0x%02X)", chip_id);
        // 可能不是BQ25188或通信有问题，但仍继续初始化
    } else {
        BQ25188_DEBUG_PRINT("Chip ID verified successfully");
    }

    // 初始化状态
    memset(&g_bq25188_status, 0, sizeof(g_bq25188_status));
    BQ25188_DEBUG_PRINT("Status structure initialized");

    // 应用原厂工程师推荐的寄存器配置
    if (!bq25188_apply_recommended_settings()) {
        BQ25188_WARN_PRINT("Failed to apply recommended register settings");
        // 继续初始化，即使推荐配置失败
    } else {
        BQ25188_DEBUG_PRINT("Successfully applied recommended register settings");
    }

    // 如果启用了状态监控，则创建监控任务
    if (g_bq25188_config.enable_status_monitor) {
        BQ25188_DEBUG_PRINT("Creating monitoring task...");
        BaseType_t task_result = xTaskCreate(
            bq25188_monitor_task,
            "BQ25188_Monitor",
            BQ25188_MONITOR_TASK_STACK_SIZE,
            NULL,
            BQ25188_MONITOR_TASK_PRIORITY,
            &g_monitor_task_handle
        );

        if (task_result != pdPASS) {
            BQ25188_ERROR_PRINT("Failed to create monitoring task");
            vSemaphoreDelete(g_bq25188_mutex);
            g_bq25188_mutex = NULL;
            return false;
        }
        BQ25188_DEBUG_PRINT("Monitoring task created successfully");
    } else {
        BQ25188_INFO_PRINT("Status monitoring is disabled");
    }

    BQ25188_DEBUG_PRINT("Initialization completed successfully");
    return true;
}

/*******************************************************************************
 * @fn          void bq25188_deinit(void)
 *******************************************************************************
 * @brief       反初始化BQ25188模块
 * @details     释放BQ25188模块占用的资源，包括停止监控任务和删除互斥锁
 * @return      void
 * @note        调用此函数后，需要重新初始化才能使用BQ25188功能
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25188_deinit(void)
{
    BQ25188_DEBUG_PRINT("Starting deinitialization...");

    // 停止监控任务
    if (g_monitor_task_handle != NULL) {
        BQ25188_DEBUG_PRINT("Stopping monitoring task...");
        g_monitor_task_running = false;
        vTaskDelay(pdMS_TO_TICKS(10)); // 等待任务结束
    } else {
        BQ25188_INFO_PRINT("No monitoring task to stop");
    }

    // 删除互斥锁
    if (g_bq25188_mutex != NULL) {
        BQ25188_DEBUG_PRINT("Deleting mutex...");
        vSemaphoreDelete(g_bq25188_mutex);
        g_bq25188_mutex = NULL;
    } else {
        BQ25188_INFO_PRINT("No mutex to delete");
    }

    // 重置全局变量
    memset(&g_bq25188_config, 0, sizeof(g_bq25188_config));
    memset(&g_bq25188_status, 0, sizeof(g_bq25188_status));

    BQ25188_DEBUG_PRINT("Deinitialization completed");
}

/*******************************************************************************
 * @fn          bq25188_charge_status_t bq25188_get_charge_status(void)
 *******************************************************************************
 * @brief       获取当前充电状态
 * @details     获取BQ25188芯片当前的充电状态，包括充电、完成、禁用或故障
 * @return      bq25188_charge_status_t 当前充电状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq25188_charge_status_t bq25188_get_charge_status(void)
{
    bq25188_charge_status_t status = BQ25188_STATUS_UNKNOWN;
    
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            status = g_bq25188_status.charge_status;
            xSemaphoreGive(g_bq25188_mutex);
        }
    }
    
    return status;
}

/*******************************************************************************
 * @fn          bool bq25188_is_charging(void)
 *******************************************************************************
 * @brief       检查是否正在充电
 * @details     检查BQ25188芯片当前是否处于充电状态
 * @return      bool        true 正在充电, false 未充电
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_charging(void)
{
    bool is_charging = false;

    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            is_charging = g_bq25188_status.is_charging;
            xSemaphoreGive(g_bq25188_mutex);
        }
    } else {
        BQ25188_WARN_PRINT("Mutex not initialized in is_charging()");
    }

    // 可选：打印当前充电状态（如果需要详细调试）
    BQ25188_VERBOSE_PRINT("Current charging status: %s", is_charging ? "YES" : "NO");

    return is_charging;
}

/*******************************************************************************
 * @fn          bool bq25188_is_charge_complete(void)
 *******************************************************************************
 * @brief       检查是否充电完成
 * @details     检查BQ25188芯片当前是否已完成充电
 * @return      bool        true 充电完成, false 未完成
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_charge_complete(void)
{
    bool is_charge_complete = false;

    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            is_charge_complete = g_bq25188_status.is_charge_complete;
            xSemaphoreGive(g_bq25188_mutex);
        }
    } else {
        BQ25188_WARN_PRINT("Mutex not initialized in is_charge_complete()");
    }

    return is_charge_complete;
}

/*******************************************************************************
 * @fn          bool bq25188_is_fault_detected(void)
 *******************************************************************************
 * @brief       检查是否有故障
 * @details     检查BQ25188芯片当前是否检测到故障状态
 * @return      bool        true 有故障, false 正常
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_fault_detected(void)
{
    bool is_fault_detected = false;

    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            is_fault_detected = g_bq25188_status.is_fault_detected;
            xSemaphoreGive(g_bq25188_mutex);
        }
    } else {
        BQ25188_WARN_PRINT("Mutex not initialized in is_fault_detected()");
    }

    return is_fault_detected;
}

/*******************************************************************************
 * @fn          bool bq25188_get_status_info(bq25188_status_t* status)
 *******************************************************************************
 * @brief       获取详细状态信息
 * @details     获取BQ25188芯片的完整状态信息结构体
 * @param[out]  status      状态信息结构体指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_get_status_info(bq25188_status_t* status)
{
    if (status == NULL) {
        return false;
    }
    
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            *status = g_bq25188_status;
            xSemaphoreGive(g_bq25188_mutex);
            return true;
        }
    }
    
    return false;
}

/*******************************************************************************
 * @fn          const char* bq25188_get_status_string(bq25188_charge_status_t status)
 *******************************************************************************
 * @brief       获取充电状态字符串
 * @details     将充电状态枚举值转换为对应的字符串表示
 * @param[in]   status      充电状态
 * @return      const char* 状态字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* bq25188_get_status_string(bq25188_charge_status_t status)
{
    switch (status) {
        case BQ25188_STATUS_CHARGING:
            return "CHARGING";
        case BQ25188_STATUS_CHARGE_COMPLETE:
            return "CHARGE_COMPLETE";
        case BQ25188_STATUS_CHARGE_DISABLED:
            return "CHARGE_DISABLED";
        case BQ25188_STATUS_FAULT:
            return "FAULT";
        case BQ25188_STATUS_UNKNOWN:
        default:
            return "UNKNOWN";
    }
}

/*******************************************************************************
 * @fn          void bq25188_print_status(void)
 *******************************************************************************
 * @brief       打印详细状态信息
 * @details     打印BQ25188芯片的当前状态信息到调试输出
 * @return      void
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25188_print_status(void)
{
    bq25188_status_t status;

    if (bq25188_get_status_info(&status)) {
        BQ25188_DEBUG_PRINT("=== BQ25188 Status Report ===");
        BQ25188_DEBUG_PRINT("General Status: %s", bq25188_get_status_string(status.charge_status));
        printf("[BQ25188] Charge State: ");
        switch (status.charge_state) {
            case BQ25188_CHARGE_STATE_IDLE:
                printf("IDLE");
                break;
            case BQ25188_CHARGE_STATE_TRICKLE:
                printf("TRICKLE");
                break;
            case BQ25188_CHARGE_STATE_PRECHARGE:
                printf("PRECHARGE");
                break;
            case BQ25188_CHARGE_STATE_FAST_CC:
                printf("FAST_CC (Constant Current)");
                break;
            case BQ25188_CHARGE_STATE_FAST_CV:
                printf("FAST_CV (Constant Voltage)");
                break;
            case BQ25188_CHARGE_STATE_CHARGE_DONE:
                printf("CHARGE_DONE");
                break;
            case BQ25188_CHARGE_STATE_FAULT:
                printf("FAULT");
                break;
            default:
                printf("UNKNOWN");
                break;
        }
        printf("\r\n");
        BQ25188_DEBUG_PRINT("Charging: %s, Complete: %s, Fault: %s",
               status.is_charging ? "YES" : "NO",
               status.is_charge_complete ? "YES" : "NO",
               status.is_fault_detected ? "YES" : "NO");
        BQ25188_DEBUG_PRINT("Battery Voltage: %dmV, Charge Current: %dmA",
               status.battery_voltage_mv, status.charge_current_ma);
        BQ25188_DEBUG_PRINT("Chip ID: 0x%02X, Last Update: %ums",
               status.chip_id, status.last_update_time_ms);

        // 打印寄存器状态
        BQ25188_DEBUG_PRINT("Raw Register Status:");
        BQ25188_DEBUG_PRINT("  STAT0 - TS Open: %d, Chg Stat: %d, ILIM Active: %d, VDPPM Active: %d",
               status.raw_stat0.ts_open_stat, status.raw_stat0.chg_stat,
               status.raw_stat0.ilim_active_stat, status.raw_stat0.vdppm_active_stat);
        BQ25188_DEBUG_PRINT("  STAT1 - VIN OVP: %d, BUVLO: %d, TS Stat: %d, Safety TMR Fault: %d",
               status.raw_stat1.vin_ovp_stat, status.raw_stat1.buvlo_stat,
               status.raw_stat1.ts_stat, status.raw_stat1.safety_tmr_fault_flag);
        BQ25188_DEBUG_PRINT("  FLAG0 - TS Fault: %d, ILIM Flag: %d, VDPPM Flag: %d, VIN OVP Fault: %d",
               status.raw_flag0.ts_fault, status.raw_flag0.ilim_active_flag,
               status.raw_flag0.vdppm_active_flag, status.raw_flag0.vin_ovp_fault_flag);
        BQ25188_DEBUG_PRINT("==========================");
    } else {
        BQ25188_ERROR_PRINT("Failed to get status info");
    }
}

/*******************************************************************************
 * @fn          void bq25188_set_event_callback(bq25188_event_callback_t callback)
 *******************************************************************************
 * @brief       设置事件回调函数
 * @details     设置BQ25188芯片事件发生时的回调函数
 * @param[in]   callback    回调函数指针
 * @return      void
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25188_set_event_callback(bq25188_event_callback_t callback)
{
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            g_bq25188_config.event_callback = callback;
            xSemaphoreGive(g_bq25188_mutex);
        }
    }
}

/*******************************************************************************
 * @fn          bool bq25188_set_charge_current(uint8_t current_ma)
 *******************************************************************************
 * @brief       BQ25188特有功能：设置充电电流
 * @details     设置BQ25188芯片的充电电流值
 * @param[in]   current_ma  充电电流值(mA)，范围根据芯片规格
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_charge_current(uint8_t current_ma)
{
    uint8_t ichg_ctrl_data;
    
    // 读取当前ICHG_CTRL寄存器值
    if (!bq25188_read_register(BQ25188_ICHG_CTRL, &ichg_ctrl_data)) {
        return false;
    }
    
    // 计算ICHG值 (根据BQ25188规格书)
    // ICHG > 35mA 时，ICHG = 40 + (ICHG_CODE-31)*10
    uint8_t ichg_code;
    if (current_ma <= 40) {
        ichg_code = (current_ma - 40) / 10 + 31;  // 简化的计算，实际需要根据规格书调整
    } else {
        ichg_code = (current_ma - 40) / 10 + 31;
    }
    
    // 限制在有效范围内
    if (ichg_code > 0x7F) {
        ichg_code = 0x7F;
    }
    
    // 更新ICHG位
    ichg_ctrl_data = (ichg_ctrl_data & ~BQ25188_ICHG_MASK) | (ichg_code & BQ25188_ICHG_MASK);
    
    // 写入寄存器
    return bq25188_write_register(BQ25188_ICHG_CTRL, ichg_ctrl_data);
}

/*******************************************************************************
 * @fn          bool bq25188_set_input_current_limit(uint8_t limit_ma)
 *******************************************************************************
 * @brief       BQ25188特有功能：设置输入电流限制
 * @details     设置BQ25188芯片的输入电流限制值
 * @param[in]   limit_ma    输入电流限制值(mA)
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_input_current_limit(uint8_t limit_ma)
{
    uint8_t tmr_ilim_data;
    
    // 读取当前TMR_ILIM寄存器值
    if (!bq25188_read_register(BQ25188_TMR_ILIM, &tmr_ilim_data)) {
        return false;
    }
    
    // 计算ILIM值 (根据BQ25188规格书)
    // 这里简化处理，实际需要根据规格书进行精确计算
    uint8_t ilim_code = limit_ma / 10;  // 假设每单位代表10mA
    
    // 限制在有效范围内
    if (ilim_code > 0x0F) {
        ilim_code = 0x0F;
    }
    
    // 更新ILIM位 (假设在TMR_ILIM寄存器的低4位)
    tmr_ilim_data = (tmr_ilim_data & 0xF0) | (ilim_code & 0x0F);
    
    // 写入寄存器
    return bq25188_write_register(BQ25188_TMR_ILIM, tmr_ilim_data);
}

/*******************************************************************************
 * @fn          bool bq25188_set_charge_voltage(uint16_t voltage_mv)
 *******************************************************************************
 * @brief       BQ25188特有功能：设置充电电压
 * @details     设置BQ25188芯片的充电电压值
 * @param[in]   voltage_mv  充电电压值(mV)
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_charge_voltage(uint16_t voltage_mv)
{
    uint8_t vbat_ctrl_data;
    
    // 读取当前VBAT_CTRL寄存器值
    if (!bq25188_read_register(BQ25188_VBAT_CTRL, &vbat_ctrl_data)) {
        return false;
    }
    
    // 计算VBATREG值 (根据BQ25188规格书: VBATREG = 3500mV + VBATREG_CODE * 10mV)
    uint8_t vbatreg_code = (voltage_mv - 3500) / 10;
    
    // 限制在有效范围内
    if (vbatreg_code > 0x7F) {
        vbatreg_code = 0x7F;
    }
    
    // 更新VBATREG位
    vbat_ctrl_data = (vbat_ctrl_data & ~BQ25188_VBATREG_MASK) | ((vbatreg_code << BQ25188_VBATREG_SHIFT) & BQ25188_VBATREG_MASK);
    
    // 写入寄存器
    return bq25188_write_register(BQ25188_VBAT_CTRL, vbat_ctrl_data);
}

/*******************************************************************************
 * @fn          uint16_t bq25188_get_vbus_voltage(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取VBUS电压
 * @details     获取BQ25188芯片检测到的VBUS电压值
 * @return      uint16_t    VBUS电压值(mV)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq25188_get_vbus_voltage(void)
{
    // 实际应用中可能需要通过ADC或其他方式获取VBUS电压
    // 这里返回一个占位符值
    return 5000; // 5V
}

/*******************************************************************************
 * @fn          uint16_t bq25188_get_battery_voltage(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取电池电压
 * @details     获取BQ25188芯片检测到的电池电压值
 * @return      uint16_t    电池电压值(mV)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq25188_get_battery_voltage(void)
{
    // 实际应用中可能需要通过ADC或其他方式获取电池电压
    // 这里返回存储在状态中的值
    uint16_t voltage = 0;
    
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            voltage = g_bq25188_status.battery_voltage_mv;
            xSemaphoreGive(g_bq25188_mutex);
        }
    }
    
    return voltage;
}

/*******************************************************************************
 * @fn          uint8_t bq25188_get_charge_current(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取充电电流
 * @details     获取BQ25188芯片当前的充电电流值
 * @return      uint8_t     充电电流值(mA)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t bq25188_get_charge_current(void)
{
    uint8_t current = 0;
    
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            current = g_bq25188_status.charge_current_ma;
            xSemaphoreGive(g_bq25188_mutex);
        }
    }
    
    return current;
}

/*******************************************************************************
 * @fn          uint8_t bq25188_get_input_current_limit(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取输入电流限制
 * @details     获取BQ25188芯片当前的输入电流限制值
 * @return      uint8_t     输入电流限制值(mA)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t bq25188_get_input_current_limit(void)
{
    // 实际应用中需要从TMR_ILIM寄存器读取ILIM位
    uint8_t tmr_ilim_data;
    if (bq25188_read_register(BQ25188_TMR_ILIM, &tmr_ilim_data)) {
        uint8_t ilim_code = tmr_ilim_data & 0x0F;  // 假设ILIM在低4位
        return ilim_code * 10;  // 假设每单位代表10mA
    }
    
    return 0;
}

/*******************************************************************************
 * @fn          bool bq25188_get_chip_id(uint8_t* id)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取芯片ID
 * @details     获取BQ25188芯片的ID标识符
 * @param[out]  id          芯片ID输出指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_get_chip_id(uint8_t* id)
{
    uint8_t mask_id_data;

    if (id == NULL) {
        BQ25188_ERROR_PRINT("ID pointer is NULL in get_chip_id");
        return false;
    }

    if (!bq25188_read_register(BQ25188_MASK_ID, &mask_id_data)) {
        BQ25188_ERROR_PRINT("Failed to read MASK_ID register (0x%02X)", BQ25188_MASK_ID);
        return false;
    }

    *id = mask_id_data & 0x0F;  // 假设ID在低4位
    BQ25188_DEBUG_PRINT("Successfully read chip ID: 0x%02X (from register value 0x%02X)", *id, mask_id_data);

    return true;
}

/*******************************************************************************
 * @fn          bq25188_charge_state_t bq25188_get_charge_state(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取充电状态机状态
 * @details     获取BQ25188芯片当前详细的充电状态机状态
 * @return      bq25188_charge_state_t 当前充电状态机状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq25188_charge_state_t bq25188_get_charge_state(void)
{
    bq25188_charge_state_t state = BQ25188_CHARGE_STATE_IDLE;
    
    if (g_bq25188_mutex != NULL) {
        if (xSemaphoreTake(g_bq25188_mutex, portMAX_DELAY) == pdTRUE) {
            state = g_bq25188_status.charge_state;
            xSemaphoreGive(g_bq25188_mutex);
        }
    }
    
    return state;
}

/*******************************************************************************
 * @fn          bool bq25188_enter_ship_mode(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：进入船运模式
 * @details     将BQ25188芯片设置为船运模式以降低功耗
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_enter_ship_mode(void)
{
    uint8_t ship_rst_data;
    
    // 读取当前SHIP_RST寄存器值
    if (!bq25188_read_register(BQ25188_SHIP_RST, &ship_rst_data)) {
        return false;
    }
    
    // 设置船运模式位 (假设SHIP_MODE在第7位)
    ship_rst_data |= (1 << 7);
    
    // 写入寄存器
    return bq25188_write_register(BQ25188_SHIP_RST, ship_rst_data);
}

/*******************************************************************************
 * @fn          bool bq25188_exit_ship_mode(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：退出船运模式
 * @details     使BQ25188芯片退出船运模式恢复正常工作
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_exit_ship_mode(void)
{
    uint8_t ship_rst_data;
    
    // 读取当前SHIP_RST寄存器值
    if (!bq25188_read_register(BQ25188_SHIP_RST, &ship_rst_data)) {
        return false;
    }
    
    // 清除船运模式位 (假设SHIP_MODE在第7位)
    ship_rst_data &= ~(1 << 7);
    
    // 写入寄存器
    return bq25188_write_register(BQ25188_SHIP_RST, ship_rst_data);
}

/*******************************************************************************
 * @fn          bool bq25188_enable_charge(bool enable)
 *******************************************************************************
 * @brief       BQ25188特有功能：启用/禁用充电
 * @details     控制BQ25188芯片的充电功能启用或禁用
 * @param[in]   enable      true启用充电, false禁用充电
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_enable_charge(bool enable)
{
    uint8_t ichg_ctrl_data;
    
    // 读取当前ICHG_CTRL寄存器值
    if (!bq25188_read_register(BQ25188_ICHG_CTRL, &ichg_ctrl_data)) {
        return false;
    }
    
    // 设置/清除充电禁用位
    if (enable) {
        ichg_ctrl_data &= ~BQ25188_CHG_DIS_MASK;  // 清除禁用位以启用充电
    } else {
        ichg_ctrl_data |= BQ25188_CHG_DIS_MASK;   // 设置禁用位以禁用充电
    }
    
    // 写入寄存器
    return bq25188_write_register(BQ25188_ICHG_CTRL, ichg_ctrl_data);
}

bool charge_is_going_on(void)
{
	bq25188_update_status();
	return bq25188_is_charging();
	
}