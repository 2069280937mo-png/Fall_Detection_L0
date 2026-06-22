/*******************************************************************************
 * @file        watchdog_control_cm55.c
 * @brief       统一看门狗控制接口实现 - CM55 侧
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-05
 ******************************************************************************/

#include "watchdog_control.h"
#include "main.h"
#include "core_data_exchange_cm55.h"
#include <stdio.h>

static volatile watchdog_ctrl_state_t s_ctrl_state = WATCHDOG_CTRL_STATE_UNKNOWN;
static volatile bool s_heartbeat_running = false;
static int s_pause_depth = 0;
static bool s_remote_paused = false;

cy_rslt_t watchdog_control_init_cm55(void)
{
    s_heartbeat_running = true;
    s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    printf("[WDOG_CTRL] Init OK (CM55)\n");
    return CY_RSLT_SUCCESS;
}

void watchdog_control_disable_all_cm55(void)
{
    core_data_exchange_cm55_pause_hb();
    s_heartbeat_running = false;
    s_ctrl_state = WATCHDOG_CTRL_STATE_DISABLED;
    printf("[WDOG_CTRL] HB disabled\n");
}

void watchdog_control_enable_all_cm55(void)
{
    core_data_exchange_cm55_resume_hb();
    s_heartbeat_running = true;
    s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    printf("[WDOG_CTRL] HB enabled\n");
}

void watchdog_control_pause_all_cm55(void)
{
    if (s_pause_depth++ > 0)
    {
        printf("[WDOG_CTRL] pause nested depth=%d\n", s_pause_depth);
        return;
    }

    if (!core_data_exchange_cm55_is_connected())
    {
        s_pause_depth = 0;
        printf("[WDOG_CTRL] pause skipped: IPC not connected\n");
        return;
    }

    cy_rslt_t r = core_data_exchange_cm55_request_wdog_pause();
    printf("[WDOG_CTRL] remote pause: 0x%08lx\n", (unsigned long)r);
    if (r != CY_RSLT_SUCCESS)
    {
        s_pause_depth = 0;
        return;
    }
    s_remote_paused = true;

    core_data_exchange_cm55_pause_hb();
    s_heartbeat_running = false;
    s_ctrl_state = WATCHDOG_CTRL_STATE_PAUSED;
    printf("[WDOG_CTRL] HB paused\n");
}

void watchdog_control_resume_all_cm55(void)
{
    if (s_pause_depth <= 0)
    {
        s_pause_depth = 0;
        printf("[WDOG_CTRL] resume ignored (not paused)\n");
        return;
    }
    s_pause_depth--;
    if (s_pause_depth > 0)
    {
        printf("[WDOG_CTRL] resume nested depth=%d\n", s_pause_depth);
        return;
    }

    if (s_remote_paused && core_data_exchange_cm55_is_connected())
    {
        cy_rslt_t r = core_data_exchange_cm55_request_wdog_resume();
        printf("[WDOG_CTRL] remote resume: 0x%08lx\n", (unsigned long)r);
    }
    s_remote_paused = false;

    core_data_exchange_cm55_resume_hb();
    s_heartbeat_running = true;
    s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    printf("[WDOG_CTRL] HB resumed\n");
}

void watchdog_control_feed_hw_cm55(void)
{
    /* CM55 侧没有硬件 WDT */
}

void watchdog_control_feed_ipc_cm55(void)
{
    /* CM55 侧通过发送心跳来喂 IPC WDT */
}

void watchdog_control_cm55_pause_hb(void)
{
    core_data_exchange_cm55_pause_hb();
    s_heartbeat_running = false;
}

void watchdog_control_cm55_resume_hb(void)
{
    core_data_exchange_cm55_resume_hb();
    s_heartbeat_running = true;
}

bool watchdog_control_cm55_is_hb_paused(void)
{
    return core_data_exchange_cm55_is_hb_paused();
}

watchdog_ctrl_state_t watchdog_control_get_state_cm55(void)
{
    s_heartbeat_running = !core_data_exchange_cm55_is_hb_paused();
    
    if (s_heartbeat_running) {
        s_ctrl_state = WATCHDOG_CTRL_STATE_ENABLED;
    } else {
        s_ctrl_state = WATCHDOG_CTRL_STATE_PAUSED;
    }
    return s_ctrl_state;
}

uint32_t watchdog_control_get_status_cm55(void)
{
    s_heartbeat_running = !core_data_exchange_cm55_is_hb_paused();
    
    if (s_heartbeat_running) {
        return WATCHDOG_TYPE_HEARTBEAT;
    }
    return 0;
}
