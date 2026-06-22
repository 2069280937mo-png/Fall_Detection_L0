/*******************************************************************************
 * @file        power.c
 * @brief       电源管理模块实现 - 休眠唤醒、电源模式切换
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-17
 *
 * @details     实现PSOC Edge E84的电源管理功能，包括：
 *              - 四种电源模式：HP(400MHz)、LP(140MHz)、ULP(50MHz)、Hibernate
 *              - CPU Sleep休眠功能，支持按键唤醒
 *              - FreeRTOS任务挂起/恢复管理
 *              - TPS628438 LDO电源控制
 *              - DPLL频率动态调整、RRAM电压模式切换
 * @note        需要配合button模块和tps628438模块使用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-10    liangxiaohu     1.0.0     初始创建
 *  2025-10-17    liangxiaohu     1.0.1     更新文件头和函数注释格式
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
#include "power.h"
#include "smartwatch_app.h"
#if 0  /* 暂时未使用 */
#include "tps628438.h"  /* TPS628438 LDO 驱动 */
#endif
#include "cycfg_pins.h"
#if 0  /* 暂时未使用 */
#include <string.h>
#endif
#include "cy_wdt.h"
#include "app_state_manager.h"

/* IPC 通信 - 用于休眠前保存健康数据 */
#if ENABLE_CORE_DATA_EXCHANGE_cm55
#include "core_data_exchange_cm55.h"
#endif

/* CM55 直接写入健康数据到 Flash（关机时调用） */
#include "health_data_writer_cm55.h"

/* Flash 保存后校验读取所需头文件 */
#include "user_data_storage.h"
#include "user_data_layout.h"
#include "health_data_flash_types.h"
#include <time.h>

/* IPC 看门狗 - 保存 Flash 期间需要暂停 */
#if ENABLE_IPC_WATCHDOG_cm33ns
#include "ipc_watchdog.h"
#endif

/* Hibernate 外设关闭所需头文件 */
#if ENABLE_HIBERNATE_SHUTDOWN
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "clock_cm55.h"
#if ENABLE_PPG_SENSOR
#include "pah831x.h"
#include "pah_sensor/pah831x_main.h"
#endif
#if ENABLE_LSM6DS3TR_SENSOR_CM55
#include "lsm6ds3tr_adapter.h"
#endif
#include "motor_vibrator.h"
#endif /* ENABLE_HIBERNATE_SHUTDOWN */

#if 0  /* 暂时未使用 - 外部任务句柄 */
/*******************************************************************************
* 外部任务句柄
*******************************************************************************/
extern TaskHandle_t rtos_frame_tx_task_handle;      /* 帧传输任务 */
extern TaskHandle_t rtos_app_task_handle;           /* 应用主任务 */
extern TaskHandle_t rtos_app_state_manager_task_handle; /* 状态管理任务 */
extern TaskHandle_t heartbeat_task_handle;          /* 心跳调试任务 */
extern TaskHandle_t bq27426_task_handle;

#endif

#if 0  /* 暂时未使用 - 电源相关配置 */
/*******************************************************************************
* 电源相关配置
*******************************************************************************/
#define DPLL_ENABLE_TIMEOUT_MS        (10000U)
#define DPLL_INTPUT_FREQ_HZ           (50000000U)
#define DPLL_FREQ_HP_HZ               (400000000U)
#define DPLL_FREQ_LP_HZ               (140000000U)
#define UART_HP_DIV                   (86U)
#define UART_LP_DIV                   (30U)
#define UART_ULP_DIV                  (10U)
#define WAIT_FOR_TX_COMPLETE()        while (!(Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW)))

#define CY_CFG_SYSCLK_CLKHF0 0UL
#endif

#if 0  /* 暂时未使用 - 静态变量 */
/*******************************************************************************
* 静态变量
*******************************************************************************/
static power_mode_t current_power_mode = POWER_MODE_HP;
static volatile bool sleep_mode = false;
static TickType_t sleep_start_tick = 0;
static volatile uint32_t systick_wakeup_count = 0;
static volatile uint32_t idle_enter_count = 0;
#endif

#if 0  /* 暂时未使用的函数声明 */
/*******************************************************************************
* 静态函数声明
*******************************************************************************/
static void dpll_lp_set_freq(uint32_t freq);
static void power_enter_hp_mode(void);
static void power_enter_lp_mode(void);
static void power_enter_ulp_mode(void);
static void exit_sleep(void);
#endif

#if 0
/*******************************************************************************
 * @fn          cy_rslt_t power_init(void)
 *******************************************************************************
 * @brief       电源管理模块初始化
 * @details     初始化电源管理模块，设置默认电源模式为高性能模式(HP)，
 *              配置SOCMEM为DeepSleep模式，初始化休眠标志
 * @param       无
 * @return      CY_RSLT_SUCCESS - 初始化成功
 * @note        需要在FreeRTOS调度器启动前调用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t power_init(void)
{
    PWR_LOG("Power management module initialized\r\n");

    /* 初始化电源模式为高性能模式 */
    current_power_mode = POWER_MODE_HP;
    sleep_mode = false;

    /* 设置SOCMEM为DeepSleep模式 */
    Cy_SysPm_SetSOCMEMDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP);

    return CY_RSLT_SUCCESS;
}
#endif
#if 0
/*******************************************************************************
 * @fn          static void dpll_lp_set_freq(uint32_t freq)
 *******************************************************************************
 * @brief       DPLL-LP频率设置
 * @details     配置并使能DPLL-LP到指定频率，用于电源模式切换时动态调整CPU频率
 *              1. 禁用DPLL-LP
 *              2. 配置输入频率(50MHz)、输出频率和输出模式
 *              3. 使能DPLL-LP并等待锁定
 * @param[in]   freq  目标输出频率(Hz)，常用值：400MHz(HP模式)、140MHz(LP模式)
 * @return      无
 * @note        配置或使能失败时仅静默处理，不影响后续流程
 * @warning     频率切换时需注意UART等外设的时钟分频同步调整
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void dpll_lp_set_freq(uint32_t freq)
{
    cy_stc_pll_config_t dpll_hp;

    dpll_hp.inputFreq = DPLL_INTPUT_FREQ_HZ;
    dpll_hp.outputMode = CY_SYSCLK_FLLPLL_OUTPUT_AUTO;
    dpll_hp.outputFreq = freq;

    Cy_SysClk_PllDisable(SRSS_DPLL_LP_0_PATH_NUM);

    if (CY_SYSCLK_SUCCESS !=
            Cy_SysClk_PllConfigure(SRSS_DPLL_LP_0_PATH_NUM, &dpll_hp)) {
        /* 处理PLL配置错误 */
    }

    if (CY_SYSCLK_SUCCESS !=
            Cy_SysClk_PllEnable(SRSS_DPLL_LP_0_PATH_NUM, DPLL_ENABLE_TIMEOUT_MS)) {
        /* 处理PLL使能错误 */
    }
}
#endif
#if 0
/*******************************************************************************
 * @fn          static void power_enter_hp_mode(void)
 *******************************************************************************
 * @brief       进入高性能模式 (HP)
 * @details     将系统切换到高性能模式，执行以下操作：
 *              1. 调用Cy_SysPm_SystemEnterHp()进入HP模式
 *              2. 设置RRAM电压为HP模式
 *              3. 设置时钟分频为DIVIDE_BY_2
 *              4. 配置DPLL-LP频率为400MHz
 *              5. 调整UART时钟分频以匹配新频率
 * @param       无
 * @return      无
 * @note        切换失败时会打印错误日志并提前返回
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void power_enter_hp_mode(void)
{
    cy_en_syspm_status_t status;

    status = Cy_SysPm_SystemEnterHp();

    if (CY_SYSPM_SUCCESS != status) {
        PWR_LOG("SystemEnterHp failed, status=0x%08lX\r\n", status);
        return;
    }

    if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_HP) {
        Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_HP);
        Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_DIVIDE_BY_2);
        dpll_lp_set_freq(DPLL_FREQ_HP_HZ);
        Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
                CY_SYSCLK_DIV_16_BIT, 1U, UART_HP_DIV);

        PWR_LOG("Power Mode: System High Performance (400MHz)\r\n");
    }

    WAIT_FOR_TX_COMPLETE();
}
#endif
#if 0  /* LP模式暂时未使用，保留以备后续扩展 */
/*******************************************************************************
 * @fn          static void power_enter_lp_mode(void)
 *******************************************************************************
 * @brief       进入低功耗模式 (LP)
 * @details     将系统切换到低功耗模式，执行以下操作：
 *              1. 预先配置DPLL-LP频率为140MHz
 *              2. 调用Cy_SysPm_SystemEnterLp()进入LP模式
 *              3. 设置RRAM电压为LP模式
 *              4. 设置时钟分频为DIVIDE_BY_2
 *              5. 调整UART时钟分频以匹配新频率
 * @param       无
 * @return      无
 * @note        切换失败时会打印错误日志并提前返回
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void power_enter_lp_mode(void)
{
    cy_en_syspm_status_t status;

    dpll_lp_set_freq(DPLL_FREQ_LP_HZ);

    status = Cy_SysPm_SystemEnterLp();
    if (CY_SYSPM_SUCCESS != status) {
        PWR_LOG("SystemEnterLp failed, status=0x%08lX\r\n", status);
        return;
    }

    if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_LP) {
        Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_LP);
        Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_DIVIDE_BY_2);
        Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
                CY_SYSCLK_DIV_16_BIT, 1U, UART_LP_DIV);

        PWR_LOG("Power Mode: System Low Power (140MHz)\r\n");
    }

    WAIT_FOR_TX_COMPLETE();
}
#endif  /* LP模式 */
#if 0
/*******************************************************************************
 * @fn          static void power_enter_ulp_mode(void)
 *******************************************************************************
 * @brief       进入超低功耗模式 (ULP)
 * @details     将系统切换到超低功耗模式，执行以下操作：
 *              1. 禁用DPLL-LP，切换到IHO时钟源(50MHz)
 *              2. 调用Cy_SysPm_SystemEnterUlp()进入ULP模式
 *              3. 设置RRAM电压为ULP模式
 *              4. 设置时钟分频为NO_DIVIDE(1分频)
 *              5. 调整UART时钟分频以匹配新频率
 * @param       无
 * @return      无
 * @note        ULP模式使用内部振荡器IHO，功耗最低但性能较差
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void power_enter_ulp_mode(void)
{
    cy_en_syspm_status_t status;

    Cy_SysClk_PllDisable(SRSS_DPLL_LP_0_PATH_NUM);

    status = Cy_SysPm_SystemEnterUlp();
    if (CY_SYSPM_SUCCESS != status) {
        PWR_LOG("SystemEnterUlp failed, status=0x%08lX\r\n", status);
        return;
    }

    if (Cy_SysPm_ReadStatus() & CY_SYSPM_STATUS_SYSTEM_ULP) {
        Cy_RRAM_SetVoltageMode(RRAMC0, CY_RRAM_VMODE_ULP);
        Cy_SysClk_ClkHfSetDivider(CY_CFG_SYSCLK_CLKHF0, CY_SYSCLK_CLKHF_NO_DIVIDE);
        Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
                CY_SYSCLK_DIV_16_BIT, 1U, UART_ULP_DIV);

        PWR_LOG("Power Mode: System Ultra Low Power (50MHz IHO)\r\n");
    }

    WAIT_FOR_TX_COMPLETE();
}
#endif
#if 1  /* Hibernate模式暂时未使用，保留以备后续扩展 */

/*******************************************************************************
 * @fn          static void power_verify_flash_after_save(void)
 *******************************************************************************
 * @brief       保存健康数据到 Flash 后，回读校验并打印
 * @details     在 hibernate 关机前确认数据确实写入成功，防止数据丢失
 * @param       无
 * @return      无
 ******************************************************************************/
/* UTC 时间戳转可读字符串 */
static void utc_to_str(uint32_t utc_sec, char *buf, size_t buf_size)
{
    if (utc_sec == 0) {
        snprintf(buf, buf_size, "1970-01-01 00:00:00");
        return;
    }
    time_t t = (time_t)utc_sec;
    struct tm tm_buf;
    struct tm *tm_info = gmtime_r(&t, &tm_buf);
    if (tm_info) {
        strftime(buf, buf_size, "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        snprintf(buf, buf_size, "invalid");
    }
}

static void power_verify_flash_after_save(void)
{
    char time_str[32];

    printf("[HIBERNATE] ---------- Flash 关机校验 ----------\r\n");

    /* 通用小头部（12字节），用于大数据结构只读头部，避免爆栈 */
    typedef struct __attribute__((packed)) {
        uint32_t magic;
        uint16_t version;
        uint16_t entry_count;
        uint16_t current_idx;
        uint8_t  reserved[2];
    } flash_hdr_t;

    /* 校验单次采集数据（~500字节，栈上安全，完整读取） */
    {
        single_history_flash_data_t data;
        cy_rslt_t result = user_data_read(USER_DATA_OFFSET_SINGLE_HISTORY, (uint8_t *)&data, sizeof(data));
        if (result != CY_RSLT_SUCCESS) {
            printf("[HIBERNATE] [单次测量] [读取失败] result=0x%08lX\r\n", (unsigned long)result);
        } else if (!single_history_data_is_valid(&data)) {
            printf("[HIBERNATE] [单次测量] [数据无效] magic=0x%08lX\r\n", (unsigned long)data.magic);
        } else {
            printf("[HIBERNATE] [单次测量] 心率%u条 血氧%u条\r\n",
                   data.hr_entry_count, data.spo2_entry_count);
            for (int i = 0; i < data.hr_entry_count && i < SINGLE_HR_MAX_ENTRIES; i++) {
                utc_to_str(data.hr_entries[i].utc_sec, time_str, sizeof(time_str));
                printf("[HIBERNATE]   HR[%d]: %s  %ubpm (%u~%u)\r\n",
                       i, time_str, data.hr_entries[i].avg_hr,
                       data.hr_entries[i].min_hr, data.hr_entries[i].max_hr);
            }
            for (int i = 0; i < data.spo2_entry_count && i < SINGLE_SPO2_MAX_ENTRIES; i++) {
                utc_to_str(data.spo2_entries[i].utc_sec, time_str, sizeof(time_str));
                printf("[HIBERNATE]   SpO2[%d]: %s  %u%%\r\n",
                       i, time_str, data.spo2_entries[i].spo2_value);
            }
        }
    }

    /* 校验自动监测心率（40KB+，逐条读取，单条8字节，避免爆栈） */
    {
        flash_hdr_t hdr;
        uint32_t checksum = 0;
        cy_rslt_t result = user_data_read(USER_DATA_OFFSET_AUTO_HR, (uint8_t *)&hdr, sizeof(hdr));
        if (result == CY_RSLT_SUCCESS) {
            result = user_data_read(USER_DATA_OFFSET_AUTO_HR + sizeof(auto_hr_flash_data_t) - sizeof(uint32_t),
                                    (uint8_t *)&checksum, sizeof(checksum));
        }
        if (result != CY_RSLT_SUCCESS) {
            printf("[HIBERNATE] [自动心率] [读取失败] result=0x%08lX\r\n", (unsigned long)result);
        } else if (hdr.magic != AUTO_HR_MAGIC) {
            printf("[HIBERNATE] [自动心率] [数据无效] magic=0x%08lX\r\n", (unsigned long)hdr.magic);
        } else {
            printf("[HIBERNATE] [自动心率] %u条\r\n", hdr.entry_count);
            for (uint16_t i = 0; i < hdr.entry_count && i < AUTO_HR_MAX_ENTRIES; i++) {
                auto_hr_entry_t entry;
                uint32_t entry_offset = USER_DATA_OFFSET_AUTO_HR + sizeof(flash_hdr_t)
                                        + i * sizeof(auto_hr_entry_t);
                if (user_data_read(entry_offset, (uint8_t *)&entry, sizeof(entry)) == CY_RSLT_SUCCESS) {
                    utc_to_str(entry.utc_sec, time_str, sizeof(time_str));
                    printf("[HIBERNATE]   HR[%u]: %s  %ubpm (%u~%u)\r\n",
                           i, time_str, entry.avg_hr, entry.min_hr, entry.max_hr);
                }
            }
        }
    }

#if ENABLE_AUTO_SPO2_cm55
    /* 校验自动监测血氧（~2KB，逐条读取，单条6字节） */
    {
        flash_hdr_t hdr;
        uint32_t checksum = 0;
        cy_rslt_t result = user_data_read(USER_DATA_OFFSET_AUTO_SPO2, (uint8_t *)&hdr, sizeof(hdr));
        if (result == CY_RSLT_SUCCESS) {
            result = user_data_read(USER_DATA_OFFSET_AUTO_SPO2 + sizeof(auto_spo2_flash_data_t) - sizeof(uint32_t),
                                    (uint8_t *)&checksum, sizeof(checksum));
        }
        if (result != CY_RSLT_SUCCESS) {
            printf("[HIBERNATE] [自动血氧] [读取失败] result=0x%08lX\r\n", (unsigned long)result);
        } else if (hdr.magic != AUTO_SPO2_MAGIC) {
            printf("[HIBERNATE] [自动血氧] [数据无效] magic=0x%08lX\r\n", (unsigned long)hdr.magic);
        } else {
            printf("[HIBERNATE] [自动血氧] %u条\r\n", hdr.entry_count);
            for (uint16_t i = 0; i < hdr.entry_count && i < AUTO_SPO2_MAX_ENTRIES; i++) {
                auto_spo2_entry_t entry;
                uint32_t entry_offset = USER_DATA_OFFSET_AUTO_SPO2 + sizeof(flash_hdr_t)
                                        + i * sizeof(auto_spo2_entry_t);
                if (user_data_read(entry_offset, (uint8_t *)&entry, sizeof(entry)) == CY_RSLT_SUCCESS) {
                    utc_to_str(entry.utc_sec, time_str, sizeof(time_str));
                    printf("[HIBERNATE]   SpO2[%u]: %s  %u%%\r\n",
                           i, time_str, entry.spo2_value);
                }
            }
        }
    }
#endif

    /* 校验计步数据（~2KB，逐条读取，单条12字节） */
    {
        flash_hdr_t hdr;
        uint32_t checksum = 0;
        cy_rslt_t result = user_data_read(USER_DATA_OFFSET_CM33NS_STEPS, (uint8_t *)&hdr, sizeof(hdr));
        if (result == CY_RSLT_SUCCESS) {
            result = user_data_read(USER_DATA_OFFSET_CM33NS_STEPS + sizeof(steps_flash_data_t) - sizeof(uint32_t),
                                    (uint8_t *)&checksum, sizeof(checksum));
        }
        if (result != CY_RSLT_SUCCESS) {
            printf("[HIBERNATE] [计步] [读取失败] result=0x%08lX\r\n", (unsigned long)result);
        } else if (hdr.magic != STEPS_FLASH_MAGIC) {
            printf("[HIBERNATE] [计步] [数据无效] magic=0x%08lX\r\n", (unsigned long)hdr.magic);
        } else {
            printf("[HIBERNATE] [计步] %u条\r\n", hdr.entry_count);
            for (uint16_t i = 0; i < hdr.entry_count && i < STEPS_HOURLY_ENTRIES; i++) {
                flash_hourly_step_entry_t entry;
                uint32_t entry_offset = USER_DATA_OFFSET_CM33NS_STEPS + sizeof(flash_hdr_t)
                                        + i * sizeof(flash_hourly_step_entry_t);
                if (user_data_read(entry_offset, (uint8_t *)&entry, sizeof(entry)) == CY_RSLT_SUCCESS) {
                    utc_to_str(entry.start_time_sec, time_str, sizeof(time_str));
                    printf("[HIBERNATE]   Step[%u]: %s  %u步  热量%u.%u  距离%u.%u公里\r\n",
                           i, time_str, entry.steps,
                           entry.calories_10x / 10, entry.calories_10x % 10,
                           entry.distance_km_10x / 10, entry.distance_km_10x % 10);
                }
            }
        }
    }

    printf("[HIBERNATE] ---------- Flash 校验完成 ----------\r\n");
}

/*******************************************************************************
* Function Name: hibernate_preparation
********************************************************************************
* Summary:
*  Prepares the system for hibernate mode by configuring GPIOs to low-power state.
*  Unlike deep_sleep_preparation(), this function:
*   - Does NOT operate WATCH_POWER_CTRL (P16_6) to avoid triggering hard shutdown
*   - Only controls GPIOs directly managed by CM55
*   - Keeps necessary wakeup sources intact
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void hibernate_preparation(void)
{
    printf("[HIBERNATE] Configuring GPIOs for hibernate...\r\n");

    /* ============================================================
     *  阶段一：电源轨控制 —— 关闭所有可由 CM55 直接切断的电源
     *  原理：hibernate 是软关机，目标是让系统进入最低功耗状态。
     *  所有 LDO/DC-DC 的使能脚（EN）能关则关，切断后端外设供电。
     *  但严禁操作 WATCH_POWER_CTRL（P16.6），否则 GLF76321
     *  会触发硬关机，导致系统无法通过 hibernate 唤醒恢复。
     * ============================================================ */

    /* 3V3_EN (P5.0) → U3 TPS628438 通道2 EN 脚
     * 原理图：三路 TPS628438 DC-DC 电源模块.md
     * U3 输出 VDD_3V3，供给 WiFi/BT、PPG LDO(U19)、触控 LDO(U9)、
     * 马达驱动、麦克风(VMIC)、音频功放(SPK_EN) 等模块。
     * hibernate 时必须拉低关闭，否则这些外设持续耗电，无法达到目标功耗。
     * 注意：VDD_1V8（U5/U22）的 EN 脚硬件默认上拉，无法软件关闭。 */
    Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 0U);

    /* POWER_OFF/VCI_EN (P16.7)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 此信号控制 CO5300 AMOLED 显示屏的 VCI 供电使能。
     * 拉低关闭显示电源，避免显示屏控制器在休眠期间产生漏电流。
     * 注意：此引脚在原理图中同时标注为 POWER_OFF，但在 hibernate
     * 模式下不能用于切断整机电源（整机断电由 GLF76321 的 WATCH_POWER_CTRL
     * 控制，而 hibernate 是软关机，需要保留唤醒能力）。 */
    Cy_GPIO_Pin_FastInit(CYBSP_DISP_VCI_EN_PORT, CYBSP_DISP_VCI_EN_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* VMIC (P14.3)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 麦克风电源使能信号，控制麦克风供电开关。
     * 拉低关闭麦克风供电，消除音频前端静态功耗。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT14, 3U,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* SPK_EN (P15.3)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 扬声器功放（XA7191DB D类功放）使能信号。
     * 拉低关闭音频功放，避免功放在无信号输入时的静态电流。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT15, 3U,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  阶段二：无线通信模块 —— 关闭 WiFi/BT 电源
     *  原理：CYW55512IUBGT 模块的电源由 WLREG_ON/BTREG_ON 控制。
     *  模块内部有 10kΩ 上拉至 VDD_1V8，若引脚浮空可能意外开启。
     *  必须强拉低，确保模块彻底断电。
     * ============================================================ */

    /* BT_REG_ON (P15.2) / BT_RST
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P15.2 为蓝牙模块电源使能（BT_REG_ON），经 R57(10kΩ) 上拉至 VDD_1V8。
     * 拉低切断蓝牙模块电源。
     * 注意：cycfg_pins.h 中 CYBSP_BT_POWER 宏定义为 P15.2，
     * 但 deep_sleep_preparation() 历史代码注释写为 P13.5。
     * 经复核原理图，P15.2 才是 BT_REG_ON，P13.5 实际为 BT 核心复位。
     * 以原理图和硬件连接为准。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* WL_REG_ON (P16.1)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P16.1 为 Wi-Fi 模块电源使能（WL_REG_ON），经 R58(10kΩ) 上拉至 VDD_1V8。
     * 拉低切断 Wi-Fi 模块电源。 */
#ifdef CYBSP_WIFI_WL_REG_ON_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 1U,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#endif

    /* ============================================================
     *  阶段三：显示与触摸 —— 复位并关闭控制器
     *  原理：显示屏和触控屏控制器若保持运行，会产生持续功耗。
     *  拉低复位脚使其进入复位状态，同时关闭 I2C 通信。
     * ============================================================ */

    /* DSI_LCD_RST (P16.5)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P16.5 为 CO5300 AMOLED 显示屏复位信号（CYBSP_DISP_RST）。
     * 注意：需求文档曾误标为 PPG_RST，实际硬件定义以 cycfg_pins.h 为准。
     * 拉低保持显示屏控制器在复位状态，防止控制器在显示电源关闭前
     * 产生异常操作或漏电流。 */
    Cy_GPIO_Pin_FastInit(CYBSP_DISP_RST_PORT, CYBSP_DISP_RST_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* TP_RST (P21.1)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * P21.1 为触控屏复位信号。拉低关闭触控屏控制器。
     * 触控屏由 VDD_2V8（U9 LDO）供电，而 U9 的输入来自 VDD_3V3，
     * 关闭 3V3_EN 后 U9 也会自动断电。先复位再断电可避免
     * 触控芯片异常中断。 */
    Cy_GPIO_Pin_FastInit(CYBSP_TP_RST_PORT, CYBSP_TP_RST_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  阶段四：振动马达 —— 切断感性负载
     *  原理图：振动马达驱动电路.md
     * 马达由 NPN 三极管（Q1 2N3904）低边驱动，VDD_3V3 经 R23(10Ω)
     * 限流后供到马达正极，负极由三极管控制通断。
     * 拉低 VIB_EN 使三极管截止，马达彻底断电。
     * 马达为感性负载，断电时反向电动势由 D3(1N4148) 续流二极管吸收。
     * ============================================================ */
#ifdef CYBSP_MOTOR_CTL_GPIO_0_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_MOTOR_CTL_GPIO_0_PORT, CYBSP_MOTOR_CTL_GPIO_0_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT8, 2U,
                         CY_GPIO_DM_STRONG_IN_OFF, 0U, HSIOM_SEL_GPIO);
#endif

    /* ============================================================
     *  阶段五：调试串口与 BT UART —— 释放引脚降低漏电流
     *  原理：串口引脚在 hibernate 下无需通信，配置为 Hi-Z（高阻态）
     *  可避免驱动器静态电流，同时防止浮空引脚受噪声干扰。
     * ============================================================ */

    /* RX_LOG1/TX_LOG1 (P15.0/P15.1) — 调试日志串口
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 释放为 Hi-Z，降低 UART 收发器漏电流。 */
    Cy_GPIO_Pin_FastInit(CYBSP_DEBUG_UART_RX_PORT, CYBSP_DEBUG_UART_RX_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_DEBUG_UART_TX_PORT, CYBSP_DEBUG_UART_TX_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* BT UART (P6.4~P6.7) — 蓝牙串口收发与流控
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 蓝牙模块已断电，UART 无需保持，释放为 Hi-Z。 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 4U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 5U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 6U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT6, 7U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  阶段六：I2C 总线 —— 释放为 Hi-Z
     *  原理：PPG/IMU/触控等传感器已由 CM33NS 通过 IPC 关闭。
     *  CM55 侧将 I2C 引脚释放为高阻态，避免总线上拉电阻
     *  在传感器断电后形成不必要的电流路径。
     * ============================================================ */

    /* 主 I2C (P8.0/P8.1) — 通用传感器总线
     * 原理图：LSM6DS3 六轴传感器电路.md
     * 连接 LSM6DS3TR(IMU)、BQ27426(电量计)、BQ25188(充电) 等。
     * CM33NS 已 DeInit I2C 控制器，CM55 侧释放引脚。 */
    Cy_GPIO_Pin_FastInit(CYBSP_I2C_SCL_PORT, CYBSP_I2C_SCL_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_I2C_SDA_PORT, CYBSP_I2C_SDA_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* 触控 I2C (P17.0/P17.1)
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 触控屏 I2C 总线，触控芯片已断电，释放引脚。 */
    Cy_GPIO_Pin_FastInit(CYBSP_TP_I2C_CONTROL_SCL_PORT, CYBSP_TP_I2C_CONTROL_SCL_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(CYBSP_TP_I2C_CONTROL_SDA_PORT, CYBSP_TP_I2C_CONTROL_SDA_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* PPG 专用 I2C (P9.2/P9.3) 与传感器中断 (P9.0/P9.1)
     * 原理图：PPG 小板转接器接口模块.md、LSM6DS3 六轴传感器电路.md
     * P9.0 = PPG_INT（PAH831X 心率中断），P9.1 = IMU_INT（LSM6DS3TR 中断）
     * P9.2/P9.3 = PPG_I2C_SDA/SCL。
     * 这些传感器由 CM33NS 控制（ENABLE_PPG_SENSOR_cm33ns=1）。
     * CM33NS 已通过 IPC 关闭传感器，CM55 侧将引脚释放为 Hi-Z，
     * 避免中断引脚或 I2C 开漏输出在断电后产生漏电流。 */
    Cy_GPIO_Pin_FastInit(PPG_INT_PORT, PPG_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(LSM6DS3TR_I2C_INT2_PORT, LSM6DS3TR_I2C_INT2_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(PPG_I2C_SCL_PORT, PPG_I2C_SCL_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(PPG_I2C_SDA_PORT, PPG_I2C_SDA_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  阶段七：SDIO —— 释放 Wi-Fi 总线
     *  原理：Wi-Fi 模块已断电（WL_REG_ON 拉低），SDIO 总线无需保持。
     *  原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     *  SDIO 数据线上有 10kΩ 上拉至 VDD_1V8，释放为 Hi-Z 后
     *  由上拉电阻保持空闲高电平，避免总线浮空。
     * ============================================================ */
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

    /* ============================================================
     *  阶段八：TDM 数字音频 —— 释放音频总线
     *  原理：音频功放已关闭（SPK_EN 拉低），数字音频接口无需保持。
     *  原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     *  P17.2~P17.5 为 TDM2 接口（TDM2_SCK/DI/WS/DO）。
     *  释放为 Hi-Z，避免音频接口在休眠期间产生数字噪声或漏电流。
     * ============================================================ */
    for (uint8_t pin = 2; pin <= 5; pin++) {
        Cy_GPIO_Pin_FastInit(GPIO_PRT17, pin,
                             CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    }

    /* ============================================================
     *  阶段九：无线唤醒控制信号
     *  原理：BT/WiFi 已断电，但部分唤醒控制信号需保持确定状态，
     *  避免模块内部逻辑异常。
     * ============================================================ */

    /* BT_DEVICE_WAKE (P13.4)
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 蓝牙设备唤醒信号。保持输出高电平，维持蓝牙芯片的休眠唤醒状态。
     * 若产品不支持蓝牙主机唤醒（手机找手表），可考虑拉低进一步降低功耗。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BT_DEVICE_WAKE_PORT, CYBSP_BT_DEVICE_WAKE_PIN,
                         CY_GPIO_DM_STRONG_IN_OFF, 1U, HSIOM_SEL_GPIO);

    /* WL_DEV_WAKE (P16.2)
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * Wi-Fi 设备唤醒信号。Wi-Fi 模块已断电，配为 Hi-Z 即可。 */
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_DEVICE_WAKE_PORT, CYBSP_WIFI_DEVICE_WAKE_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  阶段十：唤醒源保留 —— 保持 Hi-Z 输入，供 hibernate 硬件唤醒
     *  原理：以下引脚需保留为输入，使系统在 hibernate 期间能响应
     *  外部事件并唤醒。这些引脚均配为 Hi-Z（高阻输入），不消耗驱动电流。
     * ============================================================ */

    /* SW1 (P8.3) — 按键唤醒
     * 保留为输入，用户按下按键时产生低电平唤醒系统。 */
    Cy_GPIO_Pin_FastInit(CYBSP_SW1_PORT, CYBSP_SW1_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* TP_INT (P21.2) — 触控屏中断唤醒
     * 原理图：主控 PSE845GPS4 系统控制与外设接口模块U6C.md
     * 触控屏事件通知引脚，保留为输入。用户触摸屏幕时触发中断唤醒。 */
    Cy_GPIO_Pin_FastInit(CYBSP_TP_INT_PORT, CYBSP_TP_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* CH_INT (P21.3) — 充电插入唤醒
     * 原理图：bq25188.md
     * BQ25188 充电管理芯片中断输出，经 R68(100KΩ) 外部上拉至 VDD_1V8。
     * 保留为输入，插入充电器时低电平有效唤醒系统，显示充电界面。 */
    Cy_GPIO_Pin_FastInit(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* BT_HOST_WAKE (P16.0) — 蓝牙主机唤醒
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 经 R??(47KΩ) 外部上拉至 VDD_1V8。保留为输入。
     * 若手机通过蓝牙唤醒手表，此引脚产生中断。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BT_HOST_WAKE_PORT, CYBSP_BT_HOST_WAKE_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* WL_HOST_WAKE (P16.3) — Wi-Fi 主机唤醒
     * 原理图：CYW55512IUBGT Wi-Fi BT 控制与时钟接口.md
     * 经外部上拉至 VDD_1V8。保留为输入。
     * 注意：Wi-Fi 模块已断电，此唤醒源实际无效，保留仅为兼容设计。 */
#ifdef CYBSP_WIFI_WL_HOST_WAKE_PORT
    Cy_GPIO_Pin_FastInit(CYBSP_WIFI_WL_HOST_WAKE_PORT, CYBSP_WIFI_WL_HOST_WAKE_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
#else
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 3U,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
#endif

    /* BQ27426_INT (P21.7) — 电量计中断
     * 原理图：bq27426.md
     * BQ27426 电量计 GPOUT 中断输出，经外部上拉。
     * 保留为输入，低电量或电量状态变化时唤醒系统提示用户。 */
    Cy_GPIO_Pin_FastInit(CYBSP_BQ27426_I2C_INT1_PORT, CYBSP_BQ27426_I2C_INT1_PIN,
                         CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  阶段十一：NC / 未使用引脚 —— 全部配为 Hi-Z
     *  原理：未连接引脚若保持为输出或输入浮空，可能因内部漏电流
     *  或外部噪声耦合产生不确定状态，增加功耗。
     * ============================================================ */

    /* P3.0, P3.1 — SMIF0/Flash 数据引脚（当前未使用） */
    Cy_GPIO_Pin_FastInit(GPIO_PRT3, 0U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    Cy_GPIO_Pin_FastInit(GPIO_PRT3, 1U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P7.0~P7.7 — 未使用引脚 */
    for (uint8_t pin = 0; pin <= 7; pin++) {
        Cy_GPIO_Pin_FastInit(GPIO_PRT7, pin,
                             CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);
    }

    /* P12.3 — 未使用的 SDIO 引脚 */
    Cy_GPIO_Pin_FastInit(GPIO_PRT12, 3U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P14.4 — 备用引脚（未使用） */
    Cy_GPIO_Pin_FastInit(GPIO_PRT14, 4U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* P16.4 — 备用引脚（未使用） */
    Cy_GPIO_Pin_FastInit(GPIO_PRT16, 4U, CY_GPIO_DM_HIGHZ, 1U, HSIOM_SEL_GPIO);

    /* ============================================================
     *  ⚠️ CRITICAL：严禁操作 WATCH_POWER_CTRL (P16.6)
     *  原理：P16.6 控制 GLF76321 PMIC 的硬关机输入。
     *  该引脚在初始化时（main.c）已被配置为 Output Low。
     *  若在 hibernate 中将其改为 Hi-Z，引脚可能因外部噪声耦合
     *  或内部漏电流被拉高；持续拉高 7 秒将触发 GLF76321 硬关机，
     *  系统彻底断电，无法通过 hibernate 唤醒恢复。
     *  hibernate 是"软关机"（保留唤醒逻辑），不是硬关机。
     *  因此此引脚必须保持原有的 Output Low，任何操作都不可接受。
     * ============================================================ */
    /* WATCH_POWER_CTRL (P16.6) —— 严禁触碰，保持初始化时的 Output Low */

    printf("[HIBERNATE] GPIO configuration for hibernate completed\r\n");
}

/*******************************************************************************
 * @fn          static void power_enter_hibernate_mode(void)
 *******************************************************************************
 * @brief       进入休眠模式 (Hibernate)
 * @details     将系统切换到Hibernate深度休眠模式，执行以下操作：
 *              1. 打印进入Hibernate日志并等待UART发送完成
 *              2. 设置唤醒源为PIN1_LOW（GPIO低电平唤醒）
 *              3. 进入Hibernate模式，系统几乎完全关闭
 * @param       无
 * @return      无（正常情况下不会返回，系统进入休眠）
 * @note        Hibernate模式功耗极低，仅保留GPIO唤醒功能，
 *              唤醒后系统会重新启动（类似于复位）
 * @warning     进入Hibernate后所有RAM数据丢失，仅保留部分寄存器状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void power_enter_hibernate_mode(void)
{
    printf("Power Mode: System Hibernate.\r\n");
    
#if ENABLE_HIBERNATE_SHUTDOWN
#if ENABLE_CORE_DATA_EXCHANGE_cm55
    /* 提前 pause IPC WDOG，避免全流程超 15s */
//#if ENABLE_IPC_WATCHDOG_cm33ns
//    printf("[HIBERNATE] Pausing IPC watchdog...\r\n");
//    ipc_wdog_pause();
//    Cy_SysLib_Delay(10);
//#endif

    /* 通知 CM33 进入 Hibernate */
    printf("[HIBERNATE] Notifying CM33-NS to shutdown peripherals...\r\n");
    core_power_state_t old_state = core_data_exchange_cm55_get_power_state();
    cy_rslt_t ipc_result = core_data_exchange_cm55_send_power_state(
                               CORE_POWER_STATE_HIBERNATE, old_state);
    if (ipc_result == CY_RSLT_SUCCESS) {
        printf("[HIBERNATE] IPC send success, proceeding\r\n");
    } else {
        printf("[HIBERNATE] WARNING: IPC send failed, proceeding anyway\r\n");
    }

    /* 通知 CM33 暂停自动健康监测 */
    printf("[HIBERNATE] Sending auto health pause to CM33...\r\n");
    core_data_exchange_cm55_send_auto_health_pause();
#endif
#else
#if ENABLE_CORE_DATA_EXCHANGE_cm55
    /* 
     * 【HIBERNATE数据保存说明】
     * 不在此处发送IPC保存命令，原因：
     * 1. IPC在Flash操作期间可能阻塞导致死锁
     * 2. 健康数据已在SRAM中，CM33开机时会自动加载
     * 3. 如需确保数据持久化，应在关机前手动触发保存
     */
    printf("\r\n[HIBERNATE] ====================================\r\n");
    printf("[HIBERNATE] Preparing to enter hibernate mode\r\n");
    printf("[HIBERNATE] Data in SRAM (skip IPC save), proceeding\r\n");
    printf("[HIBERNATE] ====================================\r\n\r\n");
#endif
#endif
    
    printf("[HIBERNATE] Closing WiFi/BT...\r\n");
    Cy_GPIO_Write(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN, 0U);
    Cy_GPIO_Write(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, 0U);
    
    printf("[HIBERNATE] Disabling WDT...\r\n");
    Cy_WDT_Unlock();
    Cy_WDT_Disable();
    Cy_WDT_Lock();
    
#if ENABLE_HEALTH_DATA_SAVE_CM55
    /* 在关闭看门狗后保存健康数据到 Flash
     * 注意：必须在关狗后执行，Flash 擦写需要 10-15 秒
     */
    printf("[HIBERNATE] Saving health data to Flash (WDT disabled)...\r\n");
    
    /* IPC WDOG 已在上方提前 pause（ENABLE_HIBERNATE_SHUTDOWN 模式），
     * 旧模式下仍在此处 pause */
//#if ENABLE_IPC_WATCHDOG_cm33ns
//#if !ENABLE_HIBERNATE_SHUTDOWN
//    ipc_wdog_pause();
//    Cy_SysLib_Delay(10);  /* 延时确保 pause 生效 */
//#endif
//#endif
    
    cy_rslt_t save_result = health_data_save_to_flash_from_sram();
    
    /* hibernate 后系统完全关闭，无需恢复 IPC 看门狗 */
//#if ENABLE_IPC_WATCHDOG_cm33ns
    /* ipc_wdog_resume(); */
//#endif
    
    if (save_result == CY_RSLT_SUCCESS) {
        printf("[HIBERNATE] Health data saved successfully\r\n");
        Cy_SysLib_Delay(100);  /* 延时等 WiFi/BT 底层错误日志吐完，避免串口混叠 */
        power_verify_flash_after_save();   /* 回读校验，确认数据写入成功 */
    } else {
        printf("[HIBERNATE] WARNING: Health data save failed: 0x%08lX\r\n", (unsigned long)save_result);
    }
#endif

#if ENABLE_HIBERNATE_SHUTDOWN
    /* ========== 新增：关闭 CM55 侧外设 ========== */
    
    /* 4.1 停止 RTOS 任务与定时器 */
    printf("[HIBERNATE] Suspending RTOS tasks...\r\n");
#if DEEPSLEEP_SUSPEND_STEP_COUNT
    extern TaskHandle_t rtos_step_count_task_handle;
#endif
    extern TaskHandle_t bq27426_task_handle;
    extern TimerHandle_t lp_task_timer;
    extern TimerHandle_t input_inactivity_timer;
    extern TimerHandle_t lp_to_ulp_timer;
    if (clock_task_handle != NULL) {
        vTaskSuspend(clock_task_handle);
    }
#if DEEPSLEEP_SUSPEND_STEP_COUNT
    if (rtos_step_count_task_handle != NULL) {
        vTaskSuspend(rtos_step_count_task_handle);
    }
#endif
    if (bq27426_task_handle != NULL) {
        vTaskSuspend(bq27426_task_handle);
    }
    if (lp_task_timer != NULL) {
        xTimerStop(lp_task_timer, 0);
    }
    if (input_inactivity_timer != NULL) {
        xTimerStop(input_inactivity_timer, 0);
    }
    if (lp_to_ulp_timer != NULL) {
        xTimerStop(lp_to_ulp_timer, 0);
    }

    /* 4.2 PPG/IMU 传感器已由 CM33-NS 侧关闭
     * 说明：PPG 和 IMU 的实际硬件控制（I2C 通信）在 CM33-NS 侧完成。
     * CM33-NS 的 hibernate_shutdown_cm33ns.c 中已执行：
     *   - ppg_app_stop_report_task() + ppg_app_deinit()
     *   - vTaskSuspend(lsm6ds3tr_task_handle)
     * CM55 侧调用 safe_stop_ppg_only()/pah_sensor_stop()/lsm6ds3tr_sleep()
     * 无法访问实际硬件，故删除以避免混淆。
     */

    /* TODO: Audio shutdown (HFP_driver_stop + analog_stop) pending ENABLE_AUDIO macro verification */

    /* 4.5 关闭 Motor/Vibrator */
#if ENABLE_MOTOR_VIBRATOR
    printf("[HIBERNATE] Stopping motor vibrator...\r\n");
    motor_vibrator_stop();
#endif

    /* 4.6 关闭 I2C SCB 总线 */
    printf("[HIBERNATE] Deinitializing I2C buses...\r\n");
    Cy_SCB_I2C_DeInit(CYBSP_TP_I2C_CONTROL_HW);
    Cy_SCB_I2C_DeInit(PPG_I2C_CONTROLLER_HW);
    Cy_SCB_I2C_DeInit(CYBSP_I2C_CONTROLLER_HW);

    /* 4.7 关闭其他 NVIC 中断（除唤醒源外） */
    printf("[HIBERNATE] Disabling peripheral interrupts...\r\n");
    NVIC_DisableIRQ(CYBSP_I2C_CONTROLLER_IRQ);
    NVIC_DisableIRQ(PPG_I2C_CONTROLLER_IRQ);
    NVIC_DisableIRQ(CYBSP_TP_I2C_CONTROL_IRQ);
    /* 保留 BUTTON_IRQ 和 CYBSP_TP_INT_IRQ 作为唤醒源 */

    /* ============================================== */
#endif
    
    printf("[HIBERNATE] Turning off screen...\r\n");
    turn_off_screen();
    
    printf("[HIBERNATE] Disabling interrupts...\r\n");
    NVIC_DisableIRQ(GFXSS_DC_IRQ);
    /* Disable GPU interrupt (reviewer major issue fix) */
    Cy_GFXSS_Disable_GPU_Interrupt(base);
    NVIC_DisableIRQ(GFXSS_GPU_IRQ);
    
    printf("[HIBERNATE] Turning off 3V3...\r\n");
    Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 0U);
    Cy_SysLib_Delay(100);
    
    /* 等待 UART 发送完成 */
    while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
    Cy_SCB_UART_DeInit(CYBSP_DEBUG_UART_HW);
    
    /* 4.3 调用 hibernate_preparation() 配置 GPIO 低功耗状态
     * 注意：放在所有外设关闭之后，避免外设 DeInit 过程中重新改变 GPIO 状态
     */
    printf("[HIBERNATE] Calling hibernate_preparation()...\r\n");
    hibernate_preparation();
    
    /* 进入 Hibernate - 此函数不会返回 */
    Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);
    Cy_SysPm_SystemEnterHibernate();
}
#endif  /* Hibernate模式 */
#if 0  /* exit_sleep函数暂时未使用，保留以备后续扩展 */
/*******************************************************************************
 * @fn          static void exit_sleep(void)
 *******************************************************************************
 * @brief       从休眠模式唤醒（内部函数）
 * @details     执行以下操作退出休眠：
 *              1. 计算休眠时长和统计信息（SysTick次数、Idle次数等）
 *              2. 使能TPS628438 LDO，恢复3.3V供电
 *              3. 等待LDO输出稳定（100ms）
 *              4. 恢复所有外设任务
 *              5. 清除休眠标志，恢复到高性能模式
 * @param       无
 * @return      无
 * @note        该函数通常在GPIO中断中被调用，用户不需要手动调用
 * @see         enter_sleep_mode()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void exit_sleep(void)
{
    /* 计算休眠时长 */
    TickType_t wake_tick = xTaskGetTickCount();
    TickType_t sleep_duration = wake_tick - sleep_start_tick;
    uint32_t sleep_ms = sleep_duration * portTICK_PERIOD_MS;

    /* 使能TPS628438 LDO，恢复3.3V输出 */
    TPS628438_Enable();
    Cy_SysLib_Delay(100);  /* 等待LDO输出稳定 */
    PWR_LOG("TPS628438 LDO enabled\r\n");

    PWR_LOG("\r\n[POWER] ===== WAKEUP FROM SLEEP =====\r\n");
    PWR_LOG("[POWER] Sleep duration: %lu ticks (%lu ms)\r\n", sleep_duration, sleep_ms);
    PWR_LOG("[POWER] Sleep start: %lu, Wake: %lu\r\n", sleep_start_tick, wake_tick);
    PWR_LOG("[POWER] SysTick wakeups during sleep: %lu\r\n", systick_wakeup_count);

    if (sleep_duration > 0) {
        uint32_t efficiency = (systick_wakeup_count * 100) / sleep_duration;
        PWR_LOG("[POWER] Sleep efficiency: %lu%%\r\n", efficiency);
    }

    PWR_LOG("[POWER] Idle task entered: %lu times during sleep\r\n", idle_enter_count);
    if (sleep_duration > 0) {
        uint32_t idle_per_tick = idle_enter_count / sleep_duration;
        PWR_LOG("[POWER] Idle frequency: ~%lu times per tick\r\n", idle_per_tick);
    }

    /* 恢复所有外设任务 */
    PWR_LOG("[POWER] Resuming tasks...\r\n");
    if (rtos_frame_tx_task_handle != NULL) {
        vTaskResume(rtos_frame_tx_task_handle);
        //PWR_LOG("   Frame transfer task resumed\r\n");
    }
    if (rtos_app_task_handle != NULL) {
        vTaskResume(rtos_app_task_handle);
        //PWR_LOG("   App task resumed\r\n");
    }
    if (rtos_app_state_manager_task_handle != NULL) {
        vTaskResume(rtos_app_state_manager_task_handle);
        //PWR_LOG("   State manager task resumed\r\n");
    }
    if (heartbeat_task_handle != NULL) {
        vTaskResume(heartbeat_task_handle);
        //PWR_LOG("   Heartbeat task resumed\r\n");
    }
    if (bq27426_task_handle != NULL) {
        vTaskResume(bq27426_task_handle);
        //PWR_LOG("   BQ27426 task resumed\r\n");
    }

    /* 清除休眠模式标志 */
    sleep_mode = false;
    current_power_mode = POWER_MODE_HP;  /* 恢复到高性能模式 */

    PWR_LOG("[POWER] System resumed from sleep mode\r\n");
}
#endif  /* exit_sleep */

#if 0
/*******************************************************************************
 * @fn          void power_switch_mode(power_mode_t mode)
 *******************************************************************************
 * @brief       切换系统电源模式
 * @details     支持以下电源模式切换：
 *              - POWER_MODE_HP: 高性能模式 (400MHz, DPLL-LP)
 *              - POWER_MODE_LP: 低功耗模式 (140MHz, DPLL-LP)
 *              - POWER_MODE_ULP: 超低功耗模式 (50MHz, IHO)
 *              - POWER_MODE_HIBERNATE: 休眠模式 (PIN1_LOW唤醒)
 *              切换时自动调整RRAM电压、时钟分频、UART波特率
 * @param[in]   mode  目标电源模式，取值范围见power_mode_t枚举
 * @return      无
 * @note        切换模式会影响系统性能和功耗，需根据应用场景选择
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void power_switch_mode(power_mode_t mode)
{
    switch (mode) {
        case POWER_MODE_HP:
            power_enter_hp_mode();
            break;
#if 0  /* LP模式暂时未使用 */
        case POWER_MODE_LP:
            power_enter_lp_mode();
            break;
#endif
        case POWER_MODE_ULP:
            power_enter_ulp_mode();
            break;
#if 0  /* Hibernate模式暂时未使用 */
        case POWER_MODE_HIBERNATE:
            power_enter_hibernate_mode();
            break;
#endif
        default:
            PWR_LOG("Unknown power mode: %d\r\n", mode);
            break;
    }

    current_power_mode = mode;
}
#endif

#if 0  /* power_get_current_mode函数暂时未使用，保留以备后续扩展 */
/*******************************************************************************
 * @fn          power_mode_t power_get_current_mode(void)
 *******************************************************************************
 * @brief       获取当前系统电源模式
 * @details     返回当前系统所处的电源模式状态
 * @param       无
 * @return      power_mode_t  当前电源模式
 *              - POWER_MODE_HP: 高性能模式
 *              - POWER_MODE_LP: 低功耗模式
 *              - POWER_MODE_ULP: 超低功耗模式
 *              - POWER_MODE_SLEEP: 休眠模式
 *              - POWER_MODE_HIBERNATE: 休眠模式
 * @note        该函数可用于在切换模式前查询当前状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
power_mode_t power_get_current_mode(void)
{
    return current_power_mode;
}
#endif  /* power_get_current_mode */

#if 0
/*******************************************************************************
 * @fn          void power_handle_button_event(uint8_t btn_id, uint8_t event_type)
 *******************************************************************************
 * @brief       按键事件处理回调函数（由button模块调用）
 * @details     根据按键ID和事件类型执行相应的电源管理操作：
 *              SW2按键（btn_id=1）：
 *                - 短按(event_type=0): 在HP模式下切换到ULP模式，
 *                                     在ULP模式下切换回HP模式
 *                - 长按(event_type=1): 进入休眠模式
 * @param[in]   btn_id      按键ID，取值：0=BTN_SW1, 1=BTN_SW2
 * @param[in]   event_type  事件类型，取值：0=短按, 1=长按
 * @return      无
 * @note        该函数由button模块的中断回调自动调用，用户无需手动调用
 * @see         enter_sleep_mode(), power_switch_mode()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void power_handle_button_event(uint8_t btn_id, uint8_t event_type)
{
    if (btn_id == 1) {  /* BTN_SW2 */
        if (event_type == 0) {  /* 短按 */
            /* 根据当前模式切换 */
            uint32_t current_status = Cy_SysPm_ReadStatus();

            if (current_status & CY_SYSPM_STATUS_SYSTEM_HP) {
                #if 1
                PWR_LOG("SW2: Switching to ULP mode\r\n");
                power_switch_mode(POWER_MODE_ULP);
                #else
                PWR_LOG("SW2: Switching to HIBERNATE mode\r\n");
                power_switch_mode(POWER_MODE_HIBERNATE);
                #endif
            } else if (current_status & CY_SYSPM_STATUS_SYSTEM_ULP) {
                PWR_LOG("SW2: Switching to HP mode\r\n");
                power_switch_mode(POWER_MODE_HP);
            }
        } else if (event_type == 1) {  /* 长按 */
            PWR_LOG("SW2: Long press, entering sleep\r\n");
            /* enter_sleep_mode() 已删除，由 app_state_manager.c 统一管理休眠流程 */
        }
    }
}
#endif

/* [] END OF FILE */
