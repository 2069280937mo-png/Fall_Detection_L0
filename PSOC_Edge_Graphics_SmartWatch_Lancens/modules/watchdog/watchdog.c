/*******************************************************************************
 * @file        watchdog.c
 * @brief       看门狗管理模块实现 - 负责 WDT 初始化、喂狗和复位原因检查
 * @author      liangxiaohu
 * @version     1.0.1
 * @date        2025-10-23
 *
 * @details     本模块提供 WDT（看门狗定时器）的初始化、喂狗和复位原因检测功能：
 *              1. WDT 初始化：配置 WDT 参数并启用定时器
 *              2. 喂狗操作：重置 WDT 计数器防止复位
 *              3. 复位检测：检查系统复位原因是否为 WDT 复位
 *              4. 状态管理：提供 WDT 启用/禁用状态查询
 *
 * @note        依赖 cy_wdt.h 和 cy_syslib.h
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-23    liangxiaohu     1.0.0     初始创建看门狗模块
 *  2026-02-16    liangxiaohu     1.0.1     优化初始化流程，参考 PSOC Edge WDT 示例代码
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "watchdog.h"
#include "cy_wdt.h"
#include "cy_syslib.h"
#include <stdio.h>

/*******************************************************************************
* 全局变量
*******************************************************************************/
/* WDT 状态标志 */
static bool s_wdt_enabled = false;

/* 看门狗暂停嵌套计数器 - 防止重复关闭/开启 */
static volatile int s_wdt_pause_depth = 0;

/*******************************************************************************
* 函数实现
*******************************************************************************/

cy_rslt_t wdt_init(void)
{
    uint32_t actual_match;
    uint32_t match_bits;
    
    WDT_LOG("Initializing WDT...\r\n");
    
    /* 打印配置参数 */
    printf("[WDT_DEBUG] WDT_MATCH_VALUE calc: %lu\r\n", (uint32_t)WDT_MATCH_VALUE);
    printf("[WDT_CONFIG] Target timeout: %d ms (%d sec)\r\n", WDT_TOTAL_RESET_MS, WDT_TOTAL_RESET_MS/1000);
    printf("[WDT_CONFIG] PILO frequency: %d Hz\r\n", WDT_PILO_FREQ_HZ);
    printf("[WDT_CONFIG] Match count: %u (0x%X)\r\n", WDT_MATCH_COUNT, WDT_MATCH_COUNT);
    printf("[WDT_CONFIG] Match bits: %d\r\n", WDT_NUM_MATCH_BITS);

    /* Step 1- 解锁 WDT 寄存器 */
    Cy_WDT_Unlock();

    /* Step 2- 禁用 WDT（确保配置时 WDT 不运行） */
    Cy_WDT_Disable();
    
    /* Step 3- 设置 WDT 时钟源为 PILO */
    Cy_WDT_SetClkSource(CY_WDT_CLK_SOURCE_PILO);

    /* Step 4- 设置比较位数 */
    Cy_WDT_SetMatchBits(WDT_NUM_MATCH_BITS);

    /* Step 5- 设置匹配值 */
    Cy_WDT_SetMatch(WDT_MATCH_COUNT);

    /* Step 5- 清除匹配事件中断标志（如果有） */
    Cy_WDT_ClearInterrupt();

    /* Step 6- 启用 WDT */
    Cy_WDT_Enable();

    /* Step 7- 锁定 WDT 配置 */
    Cy_WDT_Lock();

    s_wdt_enabled = true;
    
    /* 读取实际配置 */
    actual_match = Cy_WDT_GetMatch();
    match_bits = Cy_WDT_GetMatchBits();
    
    /* 读取时钟源 */
    cy_en_wdt_clk_sources_t clk_src = Cy_WDT_GetClkSource();
    const char* clk_src_str = "Unknown";
    uint32_t clk_freq = 0;
    switch(clk_src)
    {
        case CY_WDT_CLK_SOURCE_PILO:
            clk_src_str = "PILO";
            clk_freq = 32768;
            break;
#if defined(CY_IP_MXS40SSRSS)
        case CY_WDT_CLK_SOURCE_ILO:
            clk_src_str = "ILO";
            clk_freq = 32768;
            break;
#endif
        case CY_WDT_CLK_SOURCE_BAK:
            clk_src_str = "BAK";
            clk_freq = 0; /* Unknown */
            break;
        default:
            clk_src_str = "Unknown";
            clk_freq = 0;
            break;
    }
    
    /* 计算实际超时时间 */
    uint32_t effective_match = actual_match & ((1UL << match_bits) - 1);
    uint32_t actual_timeout_ms = (clk_freq > 0) ? ((effective_match * 1000) / clk_freq) : 0;

    printf("[WDT_CONFIG] Actual match register: %u (0x%X)\r\n", actual_match, actual_match);
    printf("[WDT_CONFIG] Actual match bits: %lu\r\n", match_bits);
    printf("[WDT_CONFIG] Effective match value: %u (0x%X)\r\n", effective_match, effective_match);
    printf("[WDT_CONFIG] Clock source: %s (%d)\r\n", clk_src_str, clk_src);
    printf("[WDT_CONFIG] Clock frequency: %lu Hz\r\n", clk_freq);
    printf("[WDT_CONFIG] Actual timeout: %lu ms (%lu sec)\r\n", actual_timeout_ms, actual_timeout_ms/1000);
    printf("[WDT_CONFIG] NOTE: In CPU Active mode, WDT needs 3 matches = ~%lu sec\r\n", (actual_timeout_ms * 3) / 1000);
    printf("[WDT_CONFIG] WDT CTL: 0x%08lX\r\n", SRSS_WDT_CTL);
    printf("[WDT_CONFIG] WDT MATCH: 0x%08lX\r\n", SRSS_WDT_MATCH);
    printf("[WDT_CONFIG] WDT MATCH2: 0x%08lX\r\n", SRSS_WDT_MATCH2);
    printf("[WDT_CONFIG] WDT CNT: 0x%08lX (%lu)\r\n", SRSS_WDT_CNT, SRSS_WDT_CNT);

    WDT_LOG("WDT initialized successfully\r\n");
    WDT_LOG("WDT IsEnabled: %d\r\n", Cy_WDT_IsEnabled());
    
    /* 打印 WDT 寄存器值用于调试 */
    WDT_LOG("WDT CTL register: 0x%08lX\r\n", SRSS_WDT_CTL);

    return CY_RSLT_SUCCESS;
}

void wdt_deinit(void)
{
    WDT_LOG("Disabling WDT...\r\n");

    /* 解锁 WDT 寄存器 */
    Cy_WDT_Unlock();

    /* 禁用 WDT */
    Cy_WDT_Disable();

    /* 锁定 WDT 配置 */
    Cy_WDT_Lock();

    s_wdt_enabled = false;

    WDT_LOG("WDT disabled\r\n");
}

void wdt_feed(void)
{
    /* 重置 WDT 计数器，防止超时复位 */
    /* 注意：喂狗需要在 WDT 超时前至少 4 个 ILO 周期进行 */
    #if 0
    /* 读取喂狗前的 WDT 状态 */
    uint32_t cnt_before = Cy_WDT_GetCount();
    uint32_t match = Cy_WDT_GetMatch();
    uint32_t match_bits = Cy_WDT_GetMatchBits();
    cy_en_wdt_clk_sources_t clk_src = Cy_WDT_GetClkSource();
    
    /* 读取关键寄存器 */
    uint32_t wdt_ctl = SRSS_WDT_CTL;
    uint32_t pilo_config = SRSS_CLK_PILO_CONFIG;
    #endif
    Cy_WDT_ClearWatchdog();
    #if 0
    /* 读取喂狗后的 WDT 状态 */
    uint32_t cnt_after = Cy_WDT_GetCount();
    
    /* 计算与匹配值的距离 */
    uint32_t effective_match = match & ((1UL << match_bits) - 1);
    uint32_t effective_cnt_before = cnt_before & ((1UL << match_bits) - 1);
    int32_t diff_to_match = (int32_t)(effective_match - effective_cnt_before);
    
    printf("[WDT_FEED] CNT: %lu -> %lu, MATCH: %lu, CLK: %s, ToMatch: %ld\r\n",
           cnt_before, cnt_after,
           effective_match,
           (clk_src == CY_WDT_CLK_SOURCE_PILO) ? "PILO" : "OTHER",
           diff_to_match);
    printf("[WDT_REG] WDT_CTL: 0x%08lX (EN:%lu, LOCK:%lu), PILO_CFG: 0x%08lX\r\n",
           wdt_ctl, (wdt_ctl >> 0) & 1, (wdt_ctl >> 30) & 3, pilo_config);
    #endif
    //WDT_LOG("WDT wdt_feed\r\n");
}

wdt_status_t wdt_get_status(void)
{
    /* 检查 WDT 是否启用 */
    if (s_wdt_enabled)
    {
        return WDT_STATUS_ENABLED;
    }
    else
    {
        return WDT_STATUS_DISABLED;
    }
}

bool wdt_is_reset_reason(void)
{
    /* 检查复位原因是否包含 WDT 复位 */
    uint32_t reset_reason = Cy_SysLib_GetResetReason();
    bool is_wdt_reset = (reset_reason & CY_SYSLIB_RESET_HWWDT) != 0;

    if (is_wdt_reset)
    {
        WDT_LOG("WDT reset detected! (Reset reason: 0x%08lX)\r\n", reset_reason);
    }

    return is_wdt_reset;
}

void wdt_clear_reset_reason(void)
{
    /* 获取当前复位原因 */
    uint32_t reset_reason = Cy_SysLib_GetResetReason();

    /* 清除 WDT 相关的复位标志 */
    if (reset_reason & CY_SYSLIB_RESET_HWWDT)
    {
        WDT_LOG("Clearing WDT reset flag\r\n");
        Cy_SysLib_ClearResetReason();
    }
}

void wdt_pause(void)
{
    /* 增加嵌套计数 */
    s_wdt_pause_depth++;
    
    /* 第一次暂停：真正关闭硬件 WDT */
    if (s_wdt_pause_depth == 1)
    {
        WDT_LOG("Pausing WDT (depth=%d)\r\n", s_wdt_pause_depth);
        
        /* 解锁 WDT 寄存器 */
        Cy_WDT_Unlock();
        
        /* 禁用 WDT */
        Cy_WDT_Disable();
        
        /* 锁定 WDT 配置 */
        Cy_WDT_Lock();
        
        s_wdt_enabled = false;
        
        printf("[WDT] Hardware WDT disabled (pause depth=%d)\r\n", s_wdt_pause_depth);
    }
    else
    {
        /* 嵌套暂停：仅增加计数，不操作硬件 */
        printf("[WDT] Nested pause (depth=%d)\r\n", s_wdt_pause_depth);
    }
}

void wdt_resume(void)
    {
    /* 检查是否已暂停 */
    if (s_wdt_pause_depth <= 0)
    {
        printf("[WDT] Resume ignored (not paused)\r\n");
        s_wdt_pause_depth = 0;
        return;
    }
    
    /* 减少嵌套计数 */
    s_wdt_pause_depth--;
    
    /* 最后一次恢复：真正开启硬件 WDT */
    if (s_wdt_pause_depth == 0)
    {
        WDT_LOG("Resuming WDT (depth=%d)\r\n", s_wdt_pause_depth);
        
        /* 解锁 WDT 寄存器 */
        Cy_WDT_Unlock();
        
        /* 清除中断标志 */
        Cy_WDT_ClearInterrupt();
        
        /* 清除看门狗计数 */
        Cy_WDT_ClearWatchdog();
        
        /* 启用 WDT */
        Cy_WDT_Enable();
        
        /* 锁定 WDT 配置 */
        Cy_WDT_Lock();
        
        s_wdt_enabled = true;
        
        printf("[WDT] Hardware WDT enabled (pause depth=%d)\r\n", s_wdt_pause_depth);
    }
    else
    {
        /* 嵌套恢复：仅减少计数，不操作硬件 */
        printf("[WDT] Nested resume (depth=%d)\r\n", s_wdt_pause_depth);
    }
}

int wdt_get_pause_depth(void)
{
    return s_wdt_pause_depth;
}

/* [] END OF FILE */
