/*******************************************************************************
 * @file        ipc_watchdog.h
 * @brief       IPC 看门狗模块头文件 - 监控 CM55 心跳状态
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-04
 *
 * @details     本模块提供基于 IPC 心跳的看门狗功能，由 CM33NS 监控 CM55 运行状态：
 *              - 利用现有 IPC 心跳机制（CORE_MSG_HEARTBEAT）
 *              - CM55 每 5 秒发送一次心跳
 *              - 15 秒超时检测，无心跳则触发系统复位
 *              - 通过 FreeRTOS 软件定时器实现监控
 *
 * @note        依赖 FreeRTOS、cy_result.h
 *              需要在 core_data_exchange_cm33ns.c 中集成
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-04    liangxiaohu     1.0.0     初始创建 IPC 看门狗模块
 * @endverbatim
 ******************************************************************************/

#ifndef IPC_WATCHDOG_H
#define IPC_WATCHDOG_H

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
* Header Files
*******************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include "cy_result.h"
#include "FreeRTOS.h"
#include "timers.h"

/*******************************************************************************
* 宏定义 - 打印级别控制（独立管控，不依赖 log control）
*******************************************************************************/

/* 
 * IPC 看门狗打印级别定义：
 * 0 = 静默模式：只打印超时复位等关键错误（最精简）
 * 1 = 正常模式：打印初始化、警告、超时（推荐，默认）
 * 2 = 详细模式：打印所有信息包括每次喂狗（调试使用）
 */
#define IPC_WDOG_LOG_LEVEL              1   /* 默认使用正常模式 */

/* 打印级别分类宏 - 使用短前缀 */
#if IPC_WDOG_LOG_LEVEL >= 0
#include <stdio.h>
#define IPC_WDOG_LOG_ERROR(fmt, ...)    printf("[IPCDOG_E] " fmt "\r\n", ##__VA_ARGS__)
#else
#define IPC_WDOG_LOG_ERROR(fmt, ...)    ((void)0)
#endif

#if IPC_WDOG_LOG_LEVEL >= 1
#define IPC_WDOG_LOG_INFO(fmt, ...)     printf("[IPCDOG] " fmt "\r\n", ##__VA_ARGS__)
#else
#define IPC_WDOG_LOG_INFO(fmt, ...)     ((void)0)
#endif

#if IPC_WDOG_LOG_LEVEL >= 2
#define IPC_WDOG_LOG_DEBUG(fmt, ...)    printf("[IPCDOG_D] " fmt "\r\n", ##__VA_ARGS__)
#else
#define IPC_WDOG_LOG_DEBUG(fmt, ...)    ((void)0)
#endif

/*******************************************************************************
* 宏定义 - 配置参数
*******************************************************************************/

/* 超时时间: 15 秒（3 个心跳周期，保守设置）*/
#define IPC_WDOG_TIMEOUT_SEC            15

/* 心跳间隔: 5 秒（与现有 IPC 一致）*/
#define IPC_WDOG_HEARTBEAT_INTERVAL_MS  5000

/* 检查间隔: 1 秒 */
#define IPC_WDOG_CHECK_INTERVAL_MS      1000

/* 警告阈值: 剩余 5 秒时开始警告 */
#define IPC_WDOG_WARNING_THRESHOLD_SEC  5

/* 调试日志: 保留向后兼容，实际使用 IPC_WDOG_LOG_LEVEL */
#define IPC_WDOG_DEBUG_ENABLE           (IPC_WDOG_LOG_LEVEL >= 2)

#if IPC_WDOG_DEBUG_ENABLE
#define IPC_WDOG_LOG(fmt, ...)          printf("[IPC-WDOG] " fmt "\r\n", ##__VA_ARGS__)
#else
#define IPC_WDOG_LOG(fmt, ...)          ((void)0)
#endif

/*******************************************************************************
* 枚举类型
*******************************************************************************/

typedef enum {
    IPC_WDOG_STATE_UNINIT = 0,      /* 未初始化 */
    IPC_WDOG_STATE_WAIT_FIRST_HB,   /* 等待首次心跳 */
    IPC_WDOG_STATE_MONITORING,      /* 监控中 */
    IPC_WDOG_STATE_TIMEOUT,         /* 已超时 */
    IPC_WDOG_STATE_ERROR            /* 错误状态 */
} ipc_wdog_state_t;

/*******************************************************************************
* 函数原型
*******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t ipc_wdog_init(uint32_t timeout_sec)
 *******************************************************************************
 * @brief       初始化 IPC 看门狗
 * @details     创建监控定时器，开始监控 CM55 心跳：
 *              1. 创建 FreeRTOS 软件定时器
 *              2. 初始化超时计时器
 *              3. 启动监控定时器
 * @param       timeout_sec 超时时间（秒），传入 0 使用默认值 15 秒
 * @return      CY_RSLT_SUCCESS - 初始化成功
 *              CY_RSLT_TYPE_ERROR - 初始化失败（如定时器创建失败）
 * @note        建议在 core_data_exchange_cm33ns_init() 之后调用
 * @warning     初始化后必须确保 CM55 会定期发送心跳，否则将触发复位
 * @par         示例
 * @code
 *              /* 在 main 或 ipc 初始化中 *\
 *              cy_rslt_t result = ipc_wdog_init(15);
 *              if (result != CY_RSLT_SUCCESS) {
 *                  printf("IPC watchdog init failed\n");
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t ipc_wdog_init(uint32_t timeout_sec);

/*******************************************************************************
 * @fn          void ipc_wdog_deinit(void)
 *******************************************************************************
 * @brief       反初始化 IPC 看门狗
 * @details     停止并删除监控定时器，释放资源
 * @param       无
 * @return      无
 * @note        停止后不再监控 CM55 心跳，不会触发复位
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ipc_wdog_deinit(void);

/*******************************************************************************
 * @fn          void ipc_wdog_feed(void)
 *******************************************************************************
 * @brief       喂狗操作 - 重置 IPC 看门狗计数器
 * @details     在收到 CM55 心跳时调用，重置超时计时器
 * @param       无
 * @return      无
 * @note        由 core_data_exchange_cm33ns 在收到 CORE_MSG_HEARTBEAT 时调用
 * @warning     此函数是线程安全的，可在 ISR 或任务中调用
 * @par         示例
 * @code
 *              /* 在 core_data_exchange_cm33ns.c 中 *\
 *              case CORE_MSG_HEARTBEAT:
 *                  g_connected = true;
 *                  ipc_wdog_feed();  // 喂狗
 *                  break;
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ipc_wdog_feed(void);

/*******************************************************************************
 * @fn          bool ipc_wdog_is_alive(void)
 *******************************************************************************
 * @brief       检查 IPC 看门狗状态
 * @details     查询 CM55 是否正常运行（心跳正常）
 * @param       无
 * @return      true  - CM55 正常（心跳正常，未超时）
 *              false - CM55 异常（心跳超时或从未收到心跳）
 * @note        可用于调试或状态显示
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool ipc_wdog_is_alive(void);

/*******************************************************************************
 * @fn          ipc_wdog_state_t ipc_wdog_get_state(void)
 *******************************************************************************
 * @brief       获取 IPC 看门狗当前状态
 * @details     返回更详细的状态信息
 * @param       无
 * @return      IPC_WDOG_STATE_UNINIT      - 未初始化
 *              IPC_WDOG_STATE_WAIT_FIRST_HB - 等待首次心跳
 *              IPC_WDOG_STATE_MONITORING   - 监控中（正常）
 *              IPC_WDOG_STATE_TIMEOUT      - 已超时
 *              IPC_WDOG_STATE_ERROR        - 错误状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
ipc_wdog_state_t ipc_wdog_get_state(void);

/*******************************************************************************
 * @fn          uint32_t ipc_wdog_get_last_feed_time(void)
 *******************************************************************************
 * @brief       获取上次喂狗时间戳
 * @details     返回上次收到心跳时的系统 tick 值
 * @param       无
 * @return      uint32_t 系统 tick 值（xTaskGetTickCount 返回值）
 *              0 表示从未收到心跳
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t ipc_wdog_get_last_feed_time(void);

/*******************************************************************************
 * @fn          int32_t ipc_wdog_get_remaining_sec(void)
 *******************************************************************************
 * @brief       获取距离超时还剩多少秒
 * @details     计算剩余时间，用于调试和警告
 * @param       无
 * @return      int32_t 剩余秒数
 *              >0  - 剩余秒数
 *              0   - 刚好超时
 *              <0  - 已超时（负数表示已超时的秒数）
 *              IPC_WDOG_TIMEOUT_SEC - 从未收到心跳
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t ipc_wdog_get_remaining_sec(void);

/*******************************************************************************
 * @fn          uint32_t ipc_wdog_get_elapsed_sec(void)
 *******************************************************************************
 * @brief       获取距离上次喂狗已过去的秒数
 * @details     计算已过去的时间
 * @param       无
 * @return      uint32_t 已过去秒数
 *              0 - 从未收到心跳
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t ipc_wdog_get_elapsed_sec(void);

/*******************************************************************************
 * @fn          void ipc_wdog_trigger_reset(void)
 *******************************************************************************
 * @brief       触发系统复位（当 CM55 异常时调用）
 * @details     执行 NVIC_SystemReset() 复位整个系统
 * @param       无
 * @return      无
 * @note        通常由内部定时器回调自动调用，也可外部手动调用
 * @warning     调用后将立即复位系统，不会返回！
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ipc_wdog_trigger_reset(void);

/*******************************************************************************
 * @fn          void ipc_wdog_pause(void)
 *******************************************************************************
 * @brief       暂停 IPC 看门狗监控
 * @details     临时暂停看门狗监控，不删除定时器，只是暂停检查
 *              用于需要临时停止喂狗但不希望触发复位的场景
 * @param       无
 * @return      无
 * @note        暂停后不会触发复位，需要调用 ipc_wdog_resume() 恢复
 * @warning     长时间暂停可能导致无法及时发现 CM55 异常
 * @since       v1.0.1
 * @author      liangxiaohu
 * @date        2026-03-05
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ipc_wdog_pause(void);

/*******************************************************************************
 * @fn          void ipc_wdog_resume(void)
 *******************************************************************************
 * @brief       恢复 IPC 看门狗监控
 * @details     恢复之前暂停的看门狗监控，重置计时器重新开始监控
 * @param       无
 * @return      无
 * @note        恢复后会等待新的心跳，超时机制重新生效
 * @since       v1.0.1
 * @author      liangxiaohu
 * @date        2026-03-05
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ipc_wdog_resume(void);

/*******************************************************************************
 * @fn          bool ipc_wdog_is_paused(void)
 *******************************************************************************
 * @brief       检查 IPC 看门狗是否处于暂停状态
 * @details     查询看门狗当前是否被暂停
 * @param       无
 * @return      true  - 已暂停
 *              false - 正常运行中
 * @since       v1.0.1
 * @author      liangxiaohu
 * @date        2026-03-05
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool ipc_wdog_is_paused(void);

#ifdef __cplusplus
}
#endif

#endif /* IPC_WATCHDOG_H */
