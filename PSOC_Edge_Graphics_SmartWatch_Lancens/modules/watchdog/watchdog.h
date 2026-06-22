/*******************************************************************************
 * @file        watchdog.h
 * @brief       看门狗管理模块头文件 - 负责WDT初始化、喂狗和复位原因检查
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-23
 *
 * @details     本模块提供WDT（看门狗定时器）的初始化、喂狗和复位原因检测功能
 *              - 支持WDT配置和启用/禁用
 *              - 提供喂狗接口避免系统复位
 *              - 检测WDT复位原因
 * @note        依赖cy_wdt.h和cy_syslib.h
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-23    liangxiaohu     1.0.0     初始创建看门狗模块
 *  2026-02-16    liangxiaohu     1.0.1     优化初始化流程，参考 PSOC Edge WDT 示例代码
 * @endverbatim
 ******************************************************************************/

#ifndef WATCHDOG_H
#define WATCHDOG_H

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_result.h"
#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
* 宏定义
*******************************************************************************/
/* 调试开关 */
#define WATCHDOG_DEBUG_ENABLE    1U

#if WATCHDOG_DEBUG_ENABLE
#define WDT_LOG(fmt, ...)     printf("[WDT] " fmt, ##__VA_ARGS__)
#else
#define WDT_LOG(fmt, ...)     ((void)0)
#endif

/* WDT配置参数
 * 
 * 【重要】WDT匹配值有效范围是 0-65535 (16位)，不能超出此范围！
 * 
 * 复位时间计算：
 * - 单次匹配时间 = MATCH_VALUE / PILO_FREQ_HZ
 * - 总复位时间   = 单次匹配时间 × MATCHES_FOR_RESET (需3次未处理匹配才复位)
 * 
 * 当前配置：单次匹配2秒 → 总复位约6秒
 */
#define WDT_PILO_FREQ_HZ                 (32768u)       /* PILO时钟频率（Hz） */
#define WDT_SINGLE_MATCH_MS              (6667u)        /* 单次匹配时间（毫秒），总复位时间约 20s (6667ms × 3) */
#define WDT_MATCHES_FOR_RESET            (3u)           /* 复位所需匹配次数 */
#define WDT_TOTAL_RESET_MS               (WDT_SINGLE_MATCH_MS * WDT_MATCHES_FOR_RESET)
#define WDT_MATCH_VALUE                  ((WDT_SINGLE_MATCH_MS * WDT_PILO_FREQ_HZ) / 1000u)
#define WDT_MATCH_COUNT                  (((WDT_MATCH_VALUE) > 0xFFFFu) ? 0xFFFFu : (WDT_MATCH_VALUE))
#define WDT_NUM_MATCH_BITS               (16u)          /* 比较位数（0-21有效） */

/*******************************************************************************
* 枚举类型
*******************************************************************************/
/* 看门狗状态枚举 */
typedef enum
{
    WDT_STATUS_DISABLED = 0,          /* WDT已禁用 */
    WDT_STATUS_ENABLED,               /* WDT已启用 */
    WDT_STATUS_ERROR                  /* WDT错误状态 */
} wdt_status_t;

/*******************************************************************************
* 函数原型
*******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t wdt_init(void)
 *******************************************************************************
 * @brief       初始化看门狗定时器
 * @details     配置WDT参数并启用看门狗功能：
 *              1. 解锁WDT寄存器
 *              2. 设置比较位数（19位）
 *              3. 设置匹配值（基于超时时间）
 *              4. 清除中断标志
 *              5. 启用WDT
 *              6. 锁定WDT配置
 * @param       无
 * @return      CY_RSLT_SUCCESS - 初始化成功
 *              其他 - 初始化失败
 * @note        建议在系统初始化早期调用
 * @warning     WDT启用后必须定期喂狗，否则将引发系统复位
 * @par         示例
 * @code
 *              cy_rslt_t result = wdt_init();
 *              if (result == CY_RSLT_SUCCESS) {
 *                  printf("WDT initialized successfully\\n");
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-23
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t wdt_init(void);

/*******************************************************************************
 * @fn          void wdt_deinit(void)
 *******************************************************************************
 * @brief       停用看门狗定时器
 * @details     禁用WDT功能：
 *              1. 解锁WDT寄存器
 *              2. 禁用WDT
 *              3. 锁定WDT配置
 * @param       无
 * @return      无
 * @note        禁用后不会再发生WDT复位
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-23
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void wdt_deinit(void);

/*******************************************************************************
 * @fn          void wdt_feed(void)
 *******************************************************************************
 * @brief       喂狗操作 - 重置WDT计数器
 * @details     重置WDT计数器，防止WDT超时复位
 * @param       无
 * @return      无
 * @note        应在WDT超时前定期调用
 * @par         示例
 * @code
 *              // 在主循环中定期喂狗
 *              while(1) {
 *                  // 执行应用任务
 *                  do_app_tasks();
 *                  // 喂狗
 *                  wdt_feed();
 *                  // 休眠
 *                  vTaskDelay(pdMS_TO_TICKS(1000));
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-23
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void wdt_feed(void);

/*******************************************************************************
 * @fn          wdt_status_t wdt_get_status(void)
 *******************************************************************************
 * @brief       获取当前WDT状态
 * @details     检查WDT是否已启用
 * @param       无
 * @return      WDT_STATUS_DISABLED - WDT未启用
 *              WDT_STATUS_ENABLED - WDT已启用
 *              WDT_STATUS_ERROR - 状态检查错误
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-23
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
wdt_status_t wdt_get_status(void);

/*******************************************************************************
 * @fn          bool wdt_is_reset_reason(void)
 *******************************************************************************
 * @brief       检查复位原因是否为WDT
 * @details     获取系统复位原因，判断是否为WDT复位
 * @param       无
 * @return      true - 复位原因为WDT
 *              false - 复位原因非WDT
 * @note        通常在系统启动时调用以处理WDT复位事件
 * @par         示例
 * @code
 *              if (wdt_is_reset_reason()) {
 *                  printf("System restarted due to WDT reset\\n");
 *                  // 执行WDT复位后的处理逻辑
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-23
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool wdt_is_reset_reason(void);

/*******************************************************************************
 * @fn          void wdt_clear_reset_reason(void)
 *******************************************************************************
 * @brief       清除复位原因寄存器中的WDT标志
 * @details     清除WDT复位标志，避免重复检测
 * @param       无
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-23
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void wdt_clear_reset_reason(void);

/*******************************************************************************
 * @fn          void wdt_pause(void)
 *******************************************************************************
 * @brief       暂停看门狗（带嵌套计数）
 * @details     使用嵌套计数器管理看门狗暂停请求：
 *              - 第一次调用：真正关闭硬件 WDT
 *              - 后续调用：仅增加嵌套计数
 *              - 防止多个模块同时请求暂停时的重复关闭问题
 * @param       无
 * @return      无
 * @note        必须与 wdt_resume() 成对调用
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-04-08
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void wdt_pause(void);

/*******************************************************************************
 * @fn          void wdt_resume(void)
 *******************************************************************************
 * @brief       恢复看门狗（带嵌套计数）
 * @details     使用嵌套计数器管理看门狗恢复请求：
 *              - 嵌套计数归零时：真正开启硬件 WDT
 *              - 嵌套计数未归零：仅减少嵌套计数
 *              - 防止提前恢复其他模块依赖的关闭状态
 * @param       无
 * @return      无
 * @note        必须与 wdt_pause() 成对调用
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-04-08
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void wdt_resume(void);

/*******************************************************************************
 * @fn          int wdt_get_pause_depth(void)
 *******************************************************************************
 * @brief       获取当前看门狗暂停嵌套深度
 * @details     查询当前暂停请求的嵌套计数
 * @param       无
 * @return      嵌套深度值（0 表示未暂停）
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-04-08
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int wdt_get_pause_depth(void);

#ifdef __cplusplus
}
#endif

#endif /* WATCHDOG_H */
