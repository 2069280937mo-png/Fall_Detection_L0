/*******************************************************************************
 * @file        dwt_timestamp.h
 * @brief       DWT CYCCNT 时基服务头文件
 * @details     提供基于 ARM DWT Cycle Counter 的高精度时间戳功能，
 *              供业务代码耗时打点及 FreeRTOS Run-Time Stats 时基使用。
 *              适用于 CM33 和 CM55 双核。
 ******************************************************************************/

#ifndef DWT_TIMESTAMP_H
#define DWT_TIMESTAMP_H

#include <stdint.h>

/* DWT 寄存器定义 */
#define DWT_CTRL_REG    (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT_REG  (*(volatile uint32_t *)0xE0001004)
#define DCB_DEMCR_REG   (*(volatile uint32_t *)0xE000EDFC)
#define DWT_CYCCNTENA   (1UL << 0)
#define DCB_TRCENA      (1UL << 24)

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 确保 DWT CYCCNT 已使能
 */
static inline void dwt_ensure_enabled(void)
{
    if (!(DWT_CTRL_REG & DWT_CYCCNTENA)) {
        DCB_DEMCR_REG |= DCB_TRCENA;
        DWT_CTRL_REG |= DWT_CYCCNTENA;
    }
}

/**
 * @brief 获取当前时间戳（毫秒）
 * @note 首次调用会自动使能 DWT CYCCNT
 */
static inline uint32_t get_timestamp_ms(void)
{
    extern uint32_t SystemCoreClock;
    dwt_ensure_enabled();
    return DWT_CYCCNT_REG / (SystemCoreClock / 1000);
}

/**
 * @brief 获取当前 DWT Cycle Counter 原始值
 * @note 首次调用会自动使能 DWT CYCCNT
 */
static inline uint32_t get_timestamp_cycles(void)
{
    dwt_ensure_enabled();
    return DWT_CYCCNT_REG;
}

#ifdef __cplusplus
}
#endif

#endif /* DWT_TIMESTAMP_H */
