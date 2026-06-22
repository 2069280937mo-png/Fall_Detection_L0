/*******************************************************************************
 * @file        boot_reason_app_cm55.c
 * @brief       CM55 开机原因检测模块
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-17
 *
 * @details     本模块用于检测系统开机/复位原因，主要功能包括：
 *              - 获取并解析系统复位原因
 *              - 区分 Hibernate 唤醒和普通上电启动
 *              - 提供复位原因字符串转换功能
 *
 * @note        复位原因寄存器位定义（来自 cy_syslib.h）：
 *              - CY_SYSLIB_RESET_PORVDDD    (0x40000000U) Bit 30: 上电复位
 *              - CY_SYSLIB_RESET_HIB_WAKEUP (0x80000000U) Bit 31: 休眠唤醒
 *              - CY_SYSLIB_RESET_XRES       (0x00004000U) Bit 14: 外部复位
 *              - CY_SYSLIB_RESET_SOFT       (0x00000010U) Bit 4): 软件复位
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-17    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
#include "cy_syslib.h"
#include "boot_reason_app_cm55.h"
#include "log_control.h"

#include <stdio.h>
#include <stdbool.h>

/*******************************************************************************
* Macros
*******************************************************************************/

/* 模块版本信息 */
#define BOOT_REASON_APP_VERSION_MAJOR   (1U)
#define BOOT_REASON_APP_VERSION_MINOR   (0U)
#define BOOT_REASON_APP_VERSION_PATCH   (0U)

/* 主动复位掩码：软件复位 + 看门狗复位，这些应优先于 HIB_WAKEUP 判断 */
#define RESET_REASON_ACTIVE_MASK  (CY_SYSLIB_RESET_SOFT  | \
                                   CY_SYSLIB_RESET_HWWDT | \
                                   CY_SYSLIB_RESET_SWWDT0)

/*******************************************************************************
* Global Variables
*******************************************************************************/

/**
 * @brief 标记是否从 Hibernate 唤醒
 * @details 供按键任务使用，在 boot_reason_init() 中设置
 */
volatile bool g_boot_from_hibernate = false;
volatile bool g_boot_from_hibernate_plus = false;
volatile bool long_press_sw1 = false;
/*******************************************************************************
* Function Prototypes (Internal)
*******************************************************************************/
static bool is_hibernate_wakeup(uint32_t reset_reason);
static bool is_power_on_reset(uint32_t reset_reason);

/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
 * @fn          boot_reason_t boot_reason_detect(uint32_t *raw_reason)
 *******************************************************************************
 * @brief       检测系统开机原因
 * @details     读取系统复位原因寄存器，解析并返回开机原因类型
 *              同时可通过 raw_reason 参数获取原始寄存器值
 * @param[out]  raw_reason  可选参数，用于接收原始复位原因值（可为 NULL）
 * @return      boot_reason_t
 *              - BOOT_REASON_HIBERNATE_WAKEUP : 从 Hibernate 模式唤醒
 *              - BOOT_REASON_POWER_ON         : 普通上电启动（含外部复位）
 *              - BOOT_REASON_OTHER            : 其他复位原因（软件复位、看门狗等）
 * @note        调用此函数前需要确保系统已经初始化（cybsp_init() 之后）
 * @see         boot_reason_t, Cy_SysLib_GetResetReason()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-17
 ******************************************************************************/
boot_reason_t boot_reason_detect(uint32_t *raw_reason)
{
    uint32_t reset_reason = Cy_SysLib_GetResetReason();

    /* 保存原始值（如果提供了输出参数） */
    if (raw_reason != NULL)
    {
        *raw_reason = reset_reason;
    }

    /* 优先判断主动复位（软件复位、看门狗复位）
     * PSoC 复位原因寄存器是累加的，NVIC_SystemReset() 不会清除之前的
     * HIB_WAKEUP 位，导致软件复位后可能同时带有 SOFT | HIB_WAKEUP。
     * 主动复位应视为 BOOT_REASON_OTHER，跳过 hibernate 唤醒流程。
     */
    if ((reset_reason & RESET_REASON_ACTIVE_MASK) != 0U)
    {
        printf("[BOOT] Active reset detected (SOFT/WDT), raw=0x%08X\r\n", (unsigned int)reset_reason);
        return BOOT_REASON_OTHER;
    }

    /* 再判断 Hibernate 唤醒（HIB_WAKEUP 位被置位，且无主动复位标志） */
    if (is_hibernate_wakeup(reset_reason))
    {
        return BOOT_REASON_HIBERNATE_WAKEUP;
    }

    /* 判断普通上电复位（PORVDDD 位被置位） */
    if (is_power_on_reset(reset_reason))
    {
        return BOOT_REASON_POWER_ON;
    }

    /* 其他复位原因 */
    printf("[BOOT] Unknown reset reason, raw=0x%08X\r\n", (unsigned int)reset_reason);
    return BOOT_REASON_OTHER;
}

/*******************************************************************************
 * @fn          void boot_reason_print_info(uint32_t reset_reason, boot_reason_t reason)
 *******************************************************************************
 * @brief       打印开机原因信息
 * @details     根据复位原因寄存器值和解析后的类型，输出详细的启动信息
 * @param[in]   reset_reason  原始复位原因寄存器值
 * @param[in]   reason        解析后的开机原因类型
 * @return      无
 * @note        输出格式：[BOOT] 类型描述 (reset_reason=0xXXXXXXXX)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-17
 ******************************************************************************/
void boot_reason_print_info(uint32_t reset_reason, boot_reason_t reason)
{
    const char *reason_str = boot_reason_to_string(reason);

    LOG_INFO("[BOOT] %s (reset_reason=0x%08X)\r\n", reason_str, (unsigned int)reset_reason);

    /* 逐位打印复位原因，便于排查 HIB_WAKEUP 误判等问题 */
    if (reset_reason & CY_SYSLIB_RESET_HIB_WAKEUP)
        printf("  [BIT31] HIB_WAKEUP\r\n");
    if (reset_reason & CY_SYSLIB_RESET_PORVDDD)
        printf("  [BIT30] PORVDDD (power-on)\r\n");
    if (reset_reason & CY_SYSLIB_RESET_STRUCT_XRES)
        printf("  [BIT29] STRUCT_XRES\r\n");
    if (reset_reason & CY_SYSLIB_RESET_PXRES)
        printf("  [BIT28] PXRES\r\n");
    if (reset_reason & CY_SYSLIB_RESET_XRES)
        printf("  [BIT14] XRES (external)\r\n");
    if (reset_reason & CY_SYSLIB_RESET_BODVDDD)
        printf("  [BIT15] BODVDDD\r\n");
    if (reset_reason & CY_SYSLIB_RESET_SOFT)
        printf("  [BIT4]  SOFT (NVIC_SystemReset)\r\n");
    if (reset_reason & CY_SYSLIB_RESET_HWWDT)
        printf("  [BIT0]  HWWDT (hardware watchdog)\r\n");
    if (reset_reason & CY_SYSLIB_RESET_SWWDT0)
        printf("  [BIT8]  SWWDT0 (software watchdog)\r\n");
    if (reset_reason & CY_SYSLIB_RESET_DS_OFF_WAKEUP)
        printf("  [BIT13] DS_OFF_WAKEUP\r\n");
}

/*******************************************************************************
 * @fn          const char* boot_reason_to_string(boot_reason_t reason)
 *******************************************************************************
 * @brief       将开机原因枚举转换为可读字符串
 * @param[in]   reason  开机原因枚举值
 * @return      const char* 对应的描述字符串
 * @note        返回的是静态字符串指针，不需要释放
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-17
 ******************************************************************************/
const char* boot_reason_to_string(boot_reason_t reason)
{
    switch (reason)
    {
        case BOOT_REASON_HIBERNATE_WAKEUP:
            return "Hibernate wake-up";

        case BOOT_REASON_POWER_ON:
            return "Power-on reset";

        case BOOT_REASON_OTHER:
            return "Other reset reason";

        default:
            return "Unknown";
    }
}

/*******************************************************************************
 * @fn          bool boot_reason_is_hibernate_wakeup(void)
 *******************************************************************************
 * @brief       判断是否为 Hibernate 唤醒
 * @details     直接读取复位原因寄存器并检查 HIB_WAKEUP 位
 * @return      bool
 *              - true  : 是 Hibernate 唤醒
 *              - false : 不是 Hibernate 唤醒
 * @note        此函数是对 boot_reason_detect() 的便捷封装
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-17
 ******************************************************************************/
bool boot_reason_is_hibernate_wakeup(void)
{
    uint32_t reset_reason = Cy_SysLib_GetResetReason();
    return is_hibernate_wakeup(reset_reason);
}

/*******************************************************************************
* Internal Function Definitions
*******************************************************************************/

/*******************************************************************************
 * @fn          static bool is_hibernate_wakeup(uint32_t reset_reason)
 *******************************************************************************
 * @brief       判断是否为 Hibernate 唤醒
 * @details     检查复位原因寄存器中的 HIB_WAKEUP 位
 * @param[in]   reset_reason  原始复位原因寄存器值
 * @return      bool
 *              - true  : 是 Hibernate 唤醒
 *              - false : 不是 Hibernate 唤醒
 * @note        使用位掩码判断，支持与其他标志位共存的情况
 * @since       v1.0.0
 ******************************************************************************/
static bool is_hibernate_wakeup(uint32_t reset_reason)
{
    return ((reset_reason & CY_SYSLIB_RESET_HIB_WAKEUP) != 0U);
}

/*******************************************************************************
 * @fn          static bool is_power_on_reset(uint32_t reset_reason)
 *******************************************************************************
 * @brief       判断是否为普通上电复位
 * @details     检查复位原因寄存器中的 PORVDDD 位
 * @param[in]   reset_reason  原始复位原因寄存器值
 * @return      bool
 *              - true  : 是上电复位（不含 Hibernate 唤醒）
 *              - false : 不是上电复位
 * @note        调用此函数前应先排除 Hibernate 唤醒的情况
 * @since       v1.0.0
 ******************************************************************************/
static bool is_power_on_reset(uint32_t reset_reason)
{
    return ((reset_reason & CY_SYSLIB_RESET_PORVDDD) != 0U);
}


/*******************************************************************************
 * @fn          void boot_reason_handle_hibernate_check(void)
 *******************************************************************************
 * @brief       处理 Hibernate 唤醒后的按键检测
 * @details     在 Hibernate 唤醒后检测电源按键是否被持续按压超过3秒：
 *              - 如果按键持续按压超过3秒（无需松开），直接继续启动
 *              - 如果按键未按满3秒或没有按下，重新进入 Hibernate 状态
 * @return      无
 * @warning     如果按键检测不通过，此函数可能不会返回（直接进入休眠）
 * @note        【修改记录】2026-02-17:
 *              - 长按时间从1秒改为3秒 (100→300)
 *              - 达到3秒后无需松开按键，直接开机
 *              - 中途松开则进入休眠
 * @see         Cy_GPIO_Read(), Cy_SysPm_SystemEnterHibernate()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-17
 *******************************************************************************/
void boot_reason_handle_hibernate_check(void)
{
    uint32_t count = 0;
    const uint32_t COUNTS_FOR_3_SECONDS = 300; // 300 * 10ms = 3000ms = 3 seconds
    
    /* 检查按键是否按下（新硬件：低电平按下） */
    if (!Cy_GPIO_Read(CYBSP_SW1_PORT, CYBSP_SW1_PIN)) {
        LOG_INFO("[HIB] SW1 pressed, checking 3s duration...\r\n");
        
        /* 持续检测3秒 */
        while (count < COUNTS_FOR_3_SECONDS) {
            Cy_SysLib_Delay(10); // 10ms delay
            count++;
            
            /* 如果中途松开了，进入休眠 */
            if (Cy_GPIO_Read(CYBSP_SW1_PORT, CYBSP_SW1_PIN)) {
                LOG_INFO("[HIB] SW1 released early (%lu ms), entering hibernate\r\n", 
                       count * 10);
                return;
               
                //goto enter_hibernate;
                
            }
        }
        
        /* 达到3秒，直接开机（无需等待松开） */

        printf("[HIB] SW1 held for 3+ seconds, powering on\r\n");
        long_press_sw1 = true;

        return; // 直接返回，继续开机流程
    }
    else {
        /* 按键未按下 */

        //printf("[HIB] SW1 not pressed, entering hibernate\r\n");
        long_press_sw1 = false;
        printf("[HIB] P8.3 is high, go on for charger check...\r\n");
        return;

    }

enter_hibernate:
#if ENABLE_HIBERNATE_SHUTDOWN
    power_enter_hibernate_mode();
#else
    /* 等待 UART 发送完成并进入休眠 */
    while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
    Cy_SCB_UART_DeInit(CYBSP_DEBUG_UART_HW);
    Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);
    Cy_SysPm_SystemEnterHibernate();
#endif
    
    /* 不应该执行到这里 */
    for (;;)
    {
        __WFI();
    }
}

/*******************************************************************************
 * @fn          void boot_reason_init(void)
 *******************************************************************************
 * @brief       开机原因检测与处理（打包函数，供 main.c 直接调用）
 * @details     整合以下操作：
 *              1. 检测开机原因
 *              2. 打印开机原因信息
 *              3. 如果是 Hibernate 唤醒，执行按键检测
 * @return      无
 * @note        此函数是 main.c 中开机原因检测逻辑的封装，简化调用
 * @see         boot_reason_detect(), boot_reason_print_info(), 
 *              boot_reason_handle_hibernate_check()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-17
 *******************************************************************************/
void boot_reason_init(void)
{
    uint32_t reset_reason;
    
    /* 检测开机原因 */
    boot_reason_t boot_reason = boot_reason_detect(&reset_reason);
    
    /* 打印开机原因信息 */
    boot_reason_print_info(reset_reason, boot_reason);

    /* 如果是 Hibernate 唤醒，执行按键检测并设置标记 */
    if (boot_reason == BOOT_REASON_HIBERNATE_WAKEUP)
    {
        boot_reason_handle_hibernate_check();
        g_boot_from_hibernate = true;  /* 设置标记供按键任务使用 */
        g_boot_from_hibernate_plus = true;
    }
    else
    {
        g_boot_from_hibernate = false;
        g_boot_from_hibernate_plus = false;
    }
}

/* [] END OF FILE */
