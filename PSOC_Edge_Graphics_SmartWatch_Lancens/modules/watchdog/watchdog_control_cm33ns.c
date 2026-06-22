/*******************************************************************************
 * @file        watchdog_control_cm33ns.c
 * @brief       统一看门狗控制接口实现 - CM33NS 侧
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-05
 ******************************************************************************/

#include "watchdog_control.h"
#include "main.h"
#include "watchdog.h"
#include "ipc_watchdog.h"
#include <stdio.h>

static volatile watchdog_ctrl_state_t s_ctrl_state = WATCHDOG_CTRL_STATE_UNKNOWN;
static volatile bool s_hw_wdt_running = false;
static volatile bool s_ipc_wdt_running = false;

static void update_state(void)
{
    s_hw_wdt_running = (wdt_get_status() == WDT_STATUS_ENABLED);
#if ENABLE_IPC_WATCHDOG_cm33ns
    s_ipc_wdt_running = !ipc_wdog_is_paused();
#endif
    
    if (s_hw_wdt_running && s_ipc_wdt_running) {
        s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    } else if (!s_hw_wdt_running && !s_ipc_wdt_running) {
        s_ctrl_state = WATCHDOG_CTRL_STATE_DISABLED;
    } else {
        s_ctrl_state = WATCHDOG_CTRL_STATE_PAUSED;
    }
}

cy_rslt_t watchdog_control_init_cm33ns(void)
{
    cy_rslt_t result;
    
    result = wdt_init();
    if (result != CY_RSLT_SUCCESS) {
        printf("[WDOG_CTRL] HW WDT init failed\n");
        s_ctrl_state = WATCHDOG_CTRL_STATE_ERROR;
        return result;
    }
    s_hw_wdt_running = true;
    
#if ENABLE_IPC_WATCHDOG_cm33ns
    s_ipc_wdt_running = true;
#endif
    
    s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    printf("[WDOG_CTRL] Init OK (CM33NS)\n");
    return CY_RSLT_SUCCESS;
}

void watchdog_control_disable_all_cm33ns(void)
{
    wdt_deinit();
    s_hw_wdt_running = false;
    
#if ENABLE_IPC_WATCHDOG_cm33ns
    ipc_wdog_deinit();
    s_ipc_wdt_running = false;
#endif
    
    s_ctrl_state = WATCHDOG_CTRL_STATE_DISABLED;
    printf("[WDOG_CTRL] All disabled\n");
}

void watchdog_control_enable_all_cm33ns(void)
{
    wdt_init();
    s_hw_wdt_running = true;
    
#if ENABLE_IPC_WATCHDOG_cm33ns
    ipc_wdog_init(0);
    s_ipc_wdt_running = true;
#endif
    
    s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    printf("[WDOG_CTRL] All enabled\n");
}

void watchdog_control_pause_all_cm33ns(void)
{
    /* 先喂狗防止暂停过程中触发复位 */
    wdt_feed();
    
    /* 使用嵌套计数器暂停硬件看门狗 */
#if ENABLE_WATCHDOG_cm33ns && ENABLE_IPC_WATCHDOG_cm33ns
    wdt_pause();
    s_hw_wdt_running = (wdt_get_pause_depth() == 0);  // 只有完全恢复时才认为是运行状态
    ipc_wdog_pause();
    s_ipc_wdt_running = false;
#elif ENABLE_WATCHDOG_cm33ns
    wdt_pause();
    s_hw_wdt_running = (wdt_get_pause_depth() == 0);  // 只有完全恢复时才认为是运行状态
#elif ENABLE_IPC_WATCHDOG_cm33ns
    ipc_wdog_pause();
    s_ipc_wdt_running = false;
#endif
    
    s_ctrl_state = WATCHDOG_CTRL_STATE_PAUSED;
    printf("[WDOG_CTRL] All paused (HW depth=%d)\n", wdt_get_pause_depth());
}

void watchdog_control_resume_all_cm33ns(void)
{
    /* 使用嵌套计数器恢复硬件看门狗 */
#if ENABLE_WATCHDOG_cm33ns && ENABLE_IPC_WATCHDOG_cm33ns
    wdt_resume();
    s_hw_wdt_running = (wdt_get_pause_depth() == 0);
    ipc_wdog_resume();
    s_ipc_wdt_running = true;
#elif ENABLE_WATCHDOG_cm33ns
    wdt_resume();
    s_hw_wdt_running = (wdt_get_pause_depth() == 0);
#elif ENABLE_IPC_WATCHDOG_cm33ns
    ipc_wdog_resume();
    s_ipc_wdt_running = true;
#endif
    
    s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    printf("[WDOG_CTRL] All resumed (HW depth=%d)\n", wdt_get_pause_depth());
}

void watchdog_control_feed_hw_cm33ns(void)
{
    wdt_feed();
}

void watchdog_control_feed_ipc_cm33ns(void)
{
#if ENABLE_IPC_WATCHDOG_cm33ns
    ipc_wdog_feed();
#endif
}

watchdog_ctrl_state_t watchdog_control_get_state_cm33ns(void)
{
    update_state();
    return s_ctrl_state;
}

uint32_t watchdog_control_get_status_cm33ns(void)
{
    uint32_t status = 0;
    update_state();
    
    if (s_hw_wdt_running) {
        status |= WATCHDOG_TYPE_HW;
    }
    if (s_ipc_wdt_running) {
        status |= WATCHDOG_TYPE_IPC;
    }
    
    return status;
}
