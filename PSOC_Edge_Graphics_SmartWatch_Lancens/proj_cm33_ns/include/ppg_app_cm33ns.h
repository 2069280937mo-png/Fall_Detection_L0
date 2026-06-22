/*******************************************************************************
 * @file        ppg_app_cm33ns.h
 * @brief       PPG应用层头文件 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该文件提供PPG心率传感器在CM33-NS上的应用层接口
 *              包括PPG初始化、心率/血氧测量任务控制等功能
 *              注：PPG传感器从CM55移植到CM33-NS
 *
 * @note        本文件仅包含核心PPG功能，不包含UI相关代码
 *              UI交互通过IPC或共享内存与CM55通信
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12    liangxiaohu     1.0.0     初始创建，从CM55移植
 * @endverbatim
 ******************************************************************************/

#ifndef PPG_APP_CM33NS_H_
#define PPG_APP_CM33NS_H_

#include "cy_pdl.h"
#include "cy_result.h"
#include <stdint.h>
#include <stdbool.h>

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 *                              宏定义
 ******************************************************************************/

/* PPG任务配置 */
#define PPG_APP_TASK_PRIORITY           (tskIDLE_PRIORITY + 3)
#define PPG_APP_TASK_STACK_SIZE         (2048)    /* 以字为单位 */

/* PPG测量模式 */
typedef enum {
    PPG_APP_MODE_OFF = 0,       /* 关闭模式 */
    PPG_APP_MODE_HR,            /* 心率测量模式 */
    PPG_APP_MODE_SPO2,          /* 血氧测量模式 */
    PPG_APP_MODE_COUNT          /* 模式计数 */
} ppg_app_mode_t;

/*******************************************************************************
 *                          函数声明
 ******************************************************************************/

/**
 * @fn          cy_rslt_t ppg_app_init(void)
 *******************************************************************************
 * @brief       PPG应用层初始化
 * @details     初始化PPG传感器模块和算法库
 *              必须在I2C控制器初始化之后调用
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        对应CM55中的 ppg_init() 函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t ppg_app_init(void);

/**
 * @fn          cy_rslt_t ppg_app_deinit(void)
 *******************************************************************************
 * @brief       PPG应用层反初始化
 * @details     释放PPG传感器模块占用的资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t ppg_app_deinit(void);

/**
 * @fn          cy_rslt_t ppg_app_start_hr(void)
 *******************************************************************************
 * @brief       启动心率测量任务
 * @details     创建并启动PPG心率测量任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 启动成功
 *              - 其他值 : 启动失败
 * @note        对应CM55中的 start_ppg_hr_task() 函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t ppg_app_start_hr(void);

/**
 * @fn          cy_rslt_t ppg_app_start_spo2(void)
 *******************************************************************************
 * @brief       启动血氧测量任务
 * @details     创建并启动PPG血氧测量任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 启动成功
 *              - 其他值 : 启动失败
 * @note        对应CM55中的 start_ppg_spo2_task() 函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t ppg_app_start_spo2(void);

/**
 * @fn          cy_rslt_t ppg_app_stop(void)
 *******************************************************************************
 * @brief       停止PPG测量任务
 * @details     停止当前运行的PPG测量任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 停止成功
 *              - 其他值 : 停止失败
 * @note        对应CM55中的 stop_ppg_task() 函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t ppg_app_stop(void);

/**
 * @fn          void ppg_app_set_mode(uint8_t mode)
 *******************************************************************************
 * @brief       设置PPG工作模式（带参数版本）
 * @details     根据传入的mode参数设置PPG传感器工作模式：
 *              - mode=0 (IDLE): 关闭PPG
 *              - mode=1 (HR Measurement): 设置为心率模式
 *              - mode=2 (SpO2 Measurement): 设置为血氧模式
 * @param[in]   mode  健康监测模式 (0=IDLE, 1=HR, 2=SPO2)
 * @note        对应CM55中的 set_ppg_mode_by_health_monitor_with_param() 函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void ppg_app_set_mode(uint8_t mode);

/**
 * @fn          uint8_t ppg_app_get_hr_value(void)
 *******************************************************************************
 * @brief       获取最新的心率值
 * @details     获取由PPG任务计算出的最新心率值
 * @return      uint8_t 最新心率值 (BPM)，0表示无效
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
uint8_t ppg_app_get_hr_value(void);

/**
 * @fn          uint8_t ppg_app_get_spo2_value(void)
 *******************************************************************************
 * @brief       获取最新的血氧值
 * @details     获取由PPG任务计算出的最新血氧值
 * @return      uint8_t 最新血氧值 (%)，0表示无效
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
uint8_t ppg_app_get_spo2_value(void);

/**
 * @fn          ppg_app_mode_t ppg_app_get_current_mode(void)
 *******************************************************************************
 * @brief       获取当前PPG工作模式
 * @details     获取PPG传感器当前的工作模式
 * @return      ppg_app_mode_t 当前工作模式
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
ppg_app_mode_t ppg_app_get_current_mode(void);

/**
 * @fn          bool ppg_app_is_running(void)
 *******************************************************************************
 * @brief       检查PPG任务是否正在运行
 * @details     检查PPG测量任务是否处于运行状态
 * @return      bool
 *              - true : 任务正在运行
 *              - false : 任务未运行
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool ppg_app_is_running(void);

/*******************************************************************************
 * @fn          cy_rslt_t ppg_app_init_ipc_control(void)
 *******************************************************************************
 * @brief       初始化PPG的IPC远程控制
 * @details     注册IPC回调函数，接收来自CM55的PPG控制命令：
 *              - cmd=0: 停止PPG
 *              - cmd=1: 启动心率测量
 *              - cmd=2: 启动血氧测量
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 注册成功
 *              - CY_RSLT_TYPE_ERROR : 注册失败
 * @note        必须在core_data_exchange_cm33ns_init()之后调用
 *              此功能用于实现CM55 UI对CM33-NS PPG的控制
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t ppg_app_init_ipc_control(void);

/*******************************************************************************
 * @fn          void ppg_app_stop_report_task(void)
 *******************************************************************************
 * @brief       停止PPG数据上报任务
 * @details     用于工厂测试前暂停PPG，防止I2C总线冲突
 * @note        工厂测试完成后需调用 ppg_app_start_report_task() 恢复
 * @since       v1.2.0
 ******************************************************************************/
void ppg_app_stop_report_task(void);

/*******************************************************************************
 * @fn          cy_rslt_t ppg_app_start_report_task(void)
 *******************************************************************************
 * @brief       启动PPG数据上报任务
 * @details     用于工厂测试后恢复PPG数据上报
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 启动成功
 *              - CY_RSLT_TYPE_ERROR : 启动失败
 * @note        工厂测试前需调用 ppg_app_stop_report_task() 暂停
 * @since       v1.2.0
 ******************************************************************************/
cy_rslt_t ppg_app_start_report_task(void);

#if defined(__cplusplus)
}
#endif

#endif /* PPG_APP_CM33NS_H_ */

/* [] END OF FILE */
