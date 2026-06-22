/*******************************************************************************
 * @file        ipc_watchdog.c
 * @brief       IPC 看门狗模块实现 - 监控 CM55 心跳状态
 * @author      liangxiaohu
 * @version     1.0.1
 * @date        2026-03-04
 *
 * @details     本模块实现基于 IPC 心跳的看门狗功能：
 *              - 使用 FreeRTOS 软件定时器进行监控
 *              - 每秒检查一次心跳状态
 *              - 超时后触发 NVIC_SystemReset()
 *
 * @note        依赖 ipc_watchdog.h、FreeRTOS、core_cm33.h
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-04    liangxiaohu     1.0.0     初始创建 IPC 看门狗模块
 *  2026-03-04    liangxiaohu     1.0.1     增加详细调试打印
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "ipc_watchdog.h"

/* 包含 main.h 以获取宏开关配置 */
#include "main.h"

#if ENABLE_IPC_WATCHDOG_cm33ns

#include "task.h"
#include "core_cm33.h"  /* For NVIC_SystemReset */
#include <stdio.h>

/*******************************************************************************
* 本地宏定义
*******************************************************************************/

/* 默认超时时间（秒） */
#define IPC_WDOG_DEFAULT_TIMEOUT_SEC    15

/* 定时器周期（毫秒） */
#define IPC_WDOG_TIMER_PERIOD_MS        1000

/* 调试打印周期（秒）- 每 N 秒打印一次正常状态 */
#define IPC_WDOG_PRINT_INTERVAL_SEC     5

/*******************************************************************************
* 本地变量
*******************************************************************************/

/* 看门狗状态 */
static volatile ipc_wdog_state_t s_state = IPC_WDOG_STATE_UNINIT;

/* 超时时间（秒） */
static volatile uint32_t s_timeout_sec = IPC_WDOG_DEFAULT_TIMEOUT_SEC;

/* 上次喂狗时间（tick） */
static volatile uint32_t s_last_feed_tick = 0;

/* 已过去时间（秒） */
static volatile uint32_t s_elapsed_sec = 0;

/* 监控定时器句柄 */
static TimerHandle_t s_wdog_timer = NULL;

/* 是否已收到首次心跳 */
static volatile bool s_first_hb_received = false;

/* 心跳计数 */
static volatile uint32_t s_hb_count = 0;

/* 打印控制计数器 */
static volatile uint32_t s_print_counter = 0;

/* 暂停标志 */
static volatile bool s_paused = false;
static volatile uint32_t s_pause_depth = 0;

/*******************************************************************************
* 静态函数声明
*******************************************************************************/

/* 定时器回调函数 */
static void ipc_wdog_timer_callback(TimerHandle_t xTimer);

/* 检查超时 */
static void ipc_wdog_check_timeout(void);

/* 获取状态字符串 */
static const char* get_state_string(ipc_wdog_state_t state);

/*******************************************************************************
* 函数实现
*******************************************************************************/

/**
 * @brief 获取状态字符串（用于调试）
 */
static const char* get_state_string(ipc_wdog_state_t state)
{
    switch (state) {
        case IPC_WDOG_STATE_UNINIT:         return "UNINIT";
        case IPC_WDOG_STATE_WAIT_FIRST_HB:  return "WAIT_FIRST_HB";
        case IPC_WDOG_STATE_MONITORING:     return "MONITORING";
        case IPC_WDOG_STATE_TIMEOUT:        return "TIMEOUT";
        case IPC_WDOG_STATE_ERROR:          return "ERROR";
        default:                            return "UNKNOWN";
    }
}

/**
 * @brief 定时器回调函数 - 每秒执行一次
 */
static void ipc_wdog_timer_callback(TimerHandle_t xTimer)
{
    (void)xTimer;
    
    /* 检查超时 */
    ipc_wdog_check_timeout();
}

/**
 * @brief 内部超时检查函数
 */
static void ipc_wdog_check_timeout(void)
{
    /* 如果处于暂停状态，不检查超时 */
    if (s_paused) {
        return;
    }
    
    /* 如果没有收到首次心跳，等待中 */
    if (!s_first_hb_received) {
        s_print_counter++;
        /* 每 3 秒打印一次等待信息 */
        if (s_print_counter % 3 == 0) {
            IPC_WDOG_LOG_DEBUG("WT 1st HB (%lus)", s_print_counter);
        }
        return;
    }
    
    /* 增加已过去时间 */
    s_elapsed_sec++;
    s_print_counter++;
    
    /* 计算剩余时间 */
    int32_t remaining = (int32_t)s_timeout_sec - (int32_t)s_elapsed_sec;
    
    /* 周期性打印正常状态（每 IPC_WDOG_PRINT_INTERVAL_SEC 秒） */
    if (s_print_counter % IPC_WDOG_PRINT_INTERVAL_SEC == 0) {
        IPC_WDOG_LOG_DEBUG("ST=%s,HB=%lu,ELAP=%lu,REM=%ld",
                           get_state_string(s_state), s_hb_count, s_elapsed_sec, remaining);
    }
    
    /* 检查是否超时 */
    if (s_elapsed_sec >= s_timeout_sec) {
        /* 超时！ */
        s_state = IPC_WDOG_STATE_TIMEOUT;
        
        IPC_WDOG_LOG_ERROR("======== IPCDOG TIMEOUT! ========");
        IPC_WDOG_LOG_ERROR("CM55 no rsp %lus, HB=%lu", s_elapsed_sec, s_hb_count);
        IPC_WDOG_LOG_ERROR("Reset now...");
        IPC_WDOG_LOG_ERROR("=================================");
        
        /* 短暂延迟，确保日志输出 */
        //vTaskDelay(pdMS_TO_TICKS(100));
        
        /* 触发复位 */
        ipc_wdog_trigger_reset();
        
        /* 不会执行到这里 */
        return;
    }
    
    /* 警告输出 */
    if (remaining <= IPC_WDOG_WARNING_THRESHOLD_SEC && remaining > 0) {
        IPC_WDOG_LOG_INFO("WARN: no HB %lus, %lds to RST", s_elapsed_sec, remaining);
    }
}

cy_rslt_t ipc_wdog_init(uint32_t timeout_sec)
{
    /* 如果已初始化，先反初始化 */
    if (s_state != IPC_WDOG_STATE_UNINIT) {
        IPC_WDOG_LOG_DEBUG("Reinit (was %s)", get_state_string(s_state));
        ipc_wdog_deinit();
    }
    
    /* 设置超时时间 */
    if (timeout_sec == 0) {
        s_timeout_sec = IPC_WDOG_DEFAULT_TIMEOUT_SEC;
    } else {
        s_timeout_sec = timeout_sec;
    }
    
    /* 初始化变量 */
    s_last_feed_tick = 0;
    s_elapsed_sec = 0;
    s_first_hb_received = false;
    s_hb_count = 0;
    s_print_counter = 0;
    s_state = IPC_WDOG_STATE_WAIT_FIRST_HB;
    
    /* 初始化信息使用 INFO 级别 */
    IPC_WDOG_LOG_INFO("====== IPCDOG Init ======");
    IPC_WDOG_LOG_INFO("TMO=%lus, CHK=%dms", s_timeout_sec, IPC_WDOG_TIMER_PERIOD_MS);
    
    /* 创建监控定时器 */
    s_wdog_timer = xTimerCreate(
        "IPC_WDOG",                     /* 定时器名称 */
        pdMS_TO_TICKS(IPC_WDOG_TIMER_PERIOD_MS), /* 周期 1 秒 */
        pdTRUE,                         /* 自动重载 */
        NULL,                           /* 定时器 ID */
        ipc_wdog_timer_callback         /* 回调函数 */
    );
    
    if (s_wdog_timer == NULL) {
        IPC_WDOG_LOG_ERROR("Init ERR: create timer fail");
        s_state = IPC_WDOG_STATE_ERROR;
        return CY_RSLT_TYPE_ERROR;
    }
    
    /* 启动定时器 */
    if (xTimerStart(s_wdog_timer, 0) != pdPASS) {
        IPC_WDOG_LOG_ERROR("Init ERR: start timer fail");
        /* 删除定时器 */
        xTimerDelete(s_wdog_timer, 0);
        s_wdog_timer = NULL;
        s_state = IPC_WDOG_STATE_ERROR;
        return CY_RSLT_TYPE_ERROR;
    }
    
    IPC_WDOG_LOG_INFO("Init OK");
    IPC_WDOG_LOG_INFO("=========================");
    
    return CY_RSLT_SUCCESS;
}

void ipc_wdog_deinit(void)
{
    IPC_WDOG_LOG_DEBUG("Deinit...");
    
    /* 停止并删除定时器 */
    if (s_wdog_timer != NULL) {
        xTimerStop(s_wdog_timer, 0);
        xTimerDelete(s_wdog_timer, 0);
        s_wdog_timer = NULL;
        IPC_WDOG_LOG_DEBUG("Timer stop/del");
    }
    
    /* 重置状态 */
    s_state = IPC_WDOG_STATE_UNINIT;
    s_last_feed_tick = 0;
    s_elapsed_sec = 0;
    s_first_hb_received = false;
    s_hb_count = 0;
    s_print_counter = 0;
    
    IPC_WDOG_LOG_DEBUG("Deinit done");
}

void ipc_wdog_feed(void)
{
    /* 获取当前 tick */
    uint32_t current_tick = xTaskGetTickCount();
    
    /* 更新上次喂狗时间 */
    s_last_feed_tick = current_tick;
    
    /* 重置已过去时间 */
    s_elapsed_sec = 0;
    
    /* 增加心跳计数 */
    s_hb_count++;
    
    /* 如果是首次心跳 */
    if (!s_first_hb_received) {
        s_first_hb_received = true;
        s_state = IPC_WDOG_STATE_MONITORING;
        s_print_counter = 0;  /* 重置打印计数器 */
        /* 首次心跳使用 INFO 级别（重要） */
        IPC_WDOG_LOG_INFO("====== 1st HB OK ======");
        IPC_WDOG_LOG_INFO("MONITOR start");
        IPC_WDOG_LOG_INFO("=======================");
    } else {
        /* 正常喂狗 - 详细模式下每 5 次心跳打印一次 */
        if (s_hb_count % 5 == 0) {
            IPC_WDOG_LOG_DEBUG("HB#%lu", s_hb_count);
        }
    }
}

bool ipc_wdog_is_alive(void)
{
    /* 未初始化或等待首次心跳，视为不正常 */
    if (s_state == IPC_WDOG_STATE_UNINIT || 
        s_state == IPC_WDOG_STATE_WAIT_FIRST_HB) {
        return false;
    }
    
    /* 超时状态 */
    if (s_state == IPC_WDOG_STATE_TIMEOUT ||
        s_state == IPC_WDOG_STATE_ERROR) {
        return false;
    }
    
    /* 监控中，检查是否已超时 */
    return (s_elapsed_sec < s_timeout_sec);
}

ipc_wdog_state_t ipc_wdog_get_state(void)
{
    return s_state;
}

uint32_t ipc_wdog_get_last_feed_time(void)
{
    return s_last_feed_tick;
}

int32_t ipc_wdog_get_remaining_sec(void)
{
    /* 从未收到心跳 */
    if (!s_first_hb_received) {
        return (int32_t)s_timeout_sec;
    }
    
    /* 计算剩余时间 */
    int32_t remaining = (int32_t)s_timeout_sec - (int32_t)s_elapsed_sec;
    return remaining;
}

uint32_t ipc_wdog_get_elapsed_sec(void)
{
    return s_elapsed_sec;
}

void ipc_wdog_trigger_reset(void)
{
    IPC_WDOG_LOG_ERROR("NVIC_SysReset...");
    
    /* 确保日志输出 */
    fflush(stdout);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    /* 执行系统复位 */
    NVIC_SystemReset();
    
    /* 不会执行到这里 */
    while (1) {
        __NOP();
    }
}

void ipc_wdog_pause(void)
{
    s_pause_depth++;
    if (s_pause_depth == 1)
    {
        s_paused = true;
        IPC_WDOG_LOG_INFO("PAUSED");
    }
}

void ipc_wdog_resume(void)
{
    if (s_pause_depth == 0)
    {
        return;
    }
    s_pause_depth--;
    if (s_pause_depth == 0)
    {
        s_paused = false;
        s_elapsed_sec = 0;
        s_print_counter = 0;
        IPC_WDOG_LOG_INFO("RESUMED, wait HB");
    }
}

bool ipc_wdog_is_paused(void)
{
    return s_pause_depth != 0;
}

#endif /* ENABLE_IPC_WATCHDOG_cm33ns */

/* [] END OF FILE */
