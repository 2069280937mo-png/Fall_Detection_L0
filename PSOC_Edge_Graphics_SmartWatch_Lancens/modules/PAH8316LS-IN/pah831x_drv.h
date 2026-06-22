/**
 * @file        pah831x_drv.h
 * @brief       PAH831X PPG传感器驱动头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-11-04
 *
 * @details     PixArt PAH831X系列心率传感器驱动头文件
 * @note        该驱动使用PPG I2C总线与传感器通信，提供PPG数据采集和心率计算功能
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-04    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 */

#ifndef PAH831X_DRV_H
#define PAH831X_DRV_H

#include "cy_result.h"
#include "pah831x.h"  // 引入原廠驅動頭文件
#include "ppg.h"      // 用于访问ppg_run_hrd_test函数

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * 宏定義
 ******************************************************************************/

/* PAH831X默認I2C地址 */
#define PAH831X_DEFAULT_ADDR         (0x64U)   /* PAH831X默認I2C地址 */

/* PPG任務配置 */
#define PAH831X_TASK_PRIORITY        (tskIDLE_PRIORITY + 3)
#define PAH831X_TASK_STACK_SIZE      (2048)    /* 以字為單位 */

/* PPG數據緩衝區大小 */
#define PAH831X_PPG_DATA_BUFFER_SIZE (128)

/*******************************************************************************
 * 數據結構
 ******************************************************************************/

/**
 * @brief PPG傳感器採集數據結構
 */
typedef struct
{
    uint32_t red_data;        /**< 紅光數據 */
    uint32_t ir_data;         /**< 紅外光數據 */
    uint8_t dac_red;          /**< 紅光DAC值 */
    uint8_t dac_ir;           /**< 紅外光DAC值 */
    float timestamp;          /**< 時間戳 */
} pah831x_ppg_data_t;

/**
 * @brief PPG傳感器狀態結構
 */
typedef struct
{
    uint16_t product_id;      /**< 產品ID */
    bool is_started;          /**< 是否已啟動 */
    bool is_touch_detected;   /**< 是否檢測到觸摸 */
    uint16_t touch_value;     /**< 觸摸值 */
    float ppg_sample_rate;    /**< PPG採樣率 */
    uint8_t ppg_channel_num;  /**< PPG通道數 */
} pah831x_status_t;

/*******************************************************************************
 * 函數原型
 ******************************************************************************/

/**
 * @fn          cy_rslt_t pah831x_drv_init(void)
 * @brief       PAH831X傳感器驅動初始化
 * @details     初始化PAH831X傳感器驅動，包括I2C通信和傳感器配置
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失敗
 * @note        必須在PPG I2C控制器初始化後調用
 * @see         pah831x_drv_deinit(), pah831x_drv_start()
 */
cy_rslt_t pah831x_drv_init(void);

/**
 * @fn          cy_rslt_t pah831x_drv_deinit(void)
 * @brief       PAH831X傳感器驅動反初始化
 * @details     釋放PAH831X傳感器驅動佔用的資源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失敗
 * @see         pah831x_drv_init()
 */
cy_rslt_t pah831x_drv_deinit(void);

/**
 * @fn          cy_rslt_t pah831x_drv_start(void)
 * @brief       啟動PPG數據採集
 * @details     開始PPG數據採集，啟用傳感器並開始測量
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 啟動成功
 *              - 其他值 : 啟動失敗
 * @note        需要在初始化完成後調用
 * @see         pah831x_drv_stop(), pah831x_drv_read_data()
 */
cy_rslt_t pah831x_drv_start(void);

/**
 * @fn          cy_rslt_t pah831x_drv_stop(void)
 * @brief       停止PPG數據採集
 * @details     停止PPG數據採集，進入待機模式
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 停止成功
 *              - 其他值 : 停止失敗
 * @see         pah831x_drv_start()
 */
cy_rslt_t pah831x_drv_stop(void);

/**
 * @fn          cy_rslt_t pah831x_drv_read_data(pah831x_ppg_data_t *data)
 * @brief       讀取PPG原始數據
 * @details     從PAH831X傳感器讀取紅光和紅外光的原始數據
 * @param[out]  data    PPG數據結構指針
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 讀取成功
 *              - 其他值 : 讀取失敗
 * @note        此函數可由其他任務調用獲取PPG數據
 * @see         pah831x_ppg_data_t
 */
cy_rslt_t pah831x_drv_read_data(pah831x_ppg_data_t *data);

/**
 * @fn          cy_rslt_t pah831x_drv_get_status(pah831x_status_t *status)
 * @brief       獲取PPG傳感器狀態
 * @details     獲取PAH831X傳感器的當前狀態信息
 * @param[out]  status  傳感器狀態結構指針
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 獲取成功
 *              - 其他值 : 獲取失敗
 * @see         pah831x_status_t
 */
cy_rslt_t pah831x_drv_get_status(pah831x_status_t *status);

/**
 * @fn          cy_rslt_t pah831x_drv_verify_product_id(uint16_t *product_id)
 * @brief       驗證產品ID
 * @details     讀取並驗證PAH831X傳感器的產品ID
 * @param[out]  product_id  產品ID輸出
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 驗證成功
 *              - 其他值 : 驗證失敗
 */
cy_rslt_t pah831x_drv_verify_product_id(uint16_t *product_id);

/**
 * @fn          cy_rslt_t pah831x_drv_start_task(void)
 * @brief       啟動PPG數據採集任務
 * @details     創建並啟動PPG數據採集任務，該任務會週期性讀取PPG傳感器數據
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任務啟動成功
 *              - 其他值 : 任務啟動失敗
 * @note        該任務優先級為 PAH831X_TASK_PRIORITY
 * @see         PAH831X_TASK_PRIORITY, PAH831X_TASK_STACK_SIZE
 */
cy_rslt_t pah831x_drv_start_task(void);

#if 0//为了做测试，看看能否可以开启led灯20251129
/**
 * @fn          cy_rslt_t pah831x_enable_leds(void)
 * @brief       啟用PPG LED燈
 * @details     啟用PAH831X傳感器的IR/R LED燈
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : LED開啟成功
 *              - 其他值 : LED開啟失敗
 */
cy_rslt_t pah831x_enable_leds(void);

/**
 * @fn          bool pah831x_get_led_status(void)
 * @brief       獲取PPG LED狀態
 * @details     獲取PAH831X傳感器的LED當前狀態
 * @return      bool
 *              - true : LED已啟用
 *              - false : LED未啟用
 */
bool pah831x_get_led_status(void);
#endif

/**
 * @fn          cy_rslt_t pah831x_drv_start_hr_task(void)
 * @brief       启动PPG心率测量任务
 * @details     创建并启动PPG心率测量任务，该任务使用心率算法进行数据处理
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该任务优先级为 PAH831X_TASK_PRIORITY
 */
cy_rslt_t pah831x_drv_start_hr_task(void);

/**
 * @fn          cy_rslt_t pah831x_drv_start_spo2_task(void)
 * @brief       启动PPG血氧测量任务
 * @details     创建并启动PPG血氧测量任务，该任务使用血氧算法进行数据处理
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该任务优先级为 PAH831X_TASK_PRIORITY
 */
cy_rslt_t pah831x_drv_start_spo2_task(void);

/**
 * @fn          cy_rslt_t pah831x_drv_stop_task(void)
 * @brief       停止PPG测量任务
 * @details     停止当前运行的PPG测量任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务停止成功
 *              - 其他值 : 任务停止失败
 */
cy_rslt_t pah831x_drv_stop_task(void);

/**
 * @fn          uint8_t pah831x_get_latest_hr_value(void)
 * @brief       获取最新的心率值
 * @details     获取由PPG任务计算出的最新心率值
 * @return      uint8_t 最新心率值 (BPM)
 */
uint8_t pah831x_get_latest_hr_value(void);

/**
 * @fn          uint8_t pah831x_get_latest_spo2_value(void)
 * @brief       获取最新的血氧值
 * @details     获取由PPG任务计算出的最新血氧值
 * @return      uint8_t 最新血氧值 (%)
 */
uint8_t pah831x_get_latest_spo2_value(void);

/**
 * @fn          int pah831x_get_spo2_opt_flag(void)
 * @brief       获取最新的血氧算法品质标志
 * @details     获取SPO2算法内部Opt_falg值，用于UI精准提示
 * @return      int 品质标志 (0=未出值, 1=好信号, 3=信号弱, 4=运动干扰, 5=不出值, 6=复用前值)
 */
int pah831x_get_spo2_opt_flag(void);

/**
 * @fn          uint8_t pah831x_get_latest_hr_trust_level(void)
 * @brief       获取最新的心率信任等级
 * @details     获取由PPG任务计算出的最新心率信任等级
 * @return      uint8_t 最新心率信任等级 (0-4)
 */
uint8_t pah831x_get_latest_hr_trust_level(void);

/**
 * @fn          cy_rslt_t pah831x_drv_suspend_task(void)
 * @brief       挂起PPG测量任务
 * @details     挂起当前运行的PPG测量任务（不删除任务，仅暂停）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务挂起成功
 *              - 其他值 : 任务挂起失败
 */
cy_rslt_t pah831x_drv_suspend_task(void);

/*******************************************************************************
 * 自动健康监测接口
 ******************************************************************************/

/* 自动健康监测时间配置（可在 main.h 中覆盖） */
#ifndef AUTO_HR_INTERVAL_S
#define AUTO_HR_INTERVAL_S       (120)   /* 心率自动测量间隔：2分钟 */
#endif
#ifndef AUTO_HR_DURATION_S
#define AUTO_HR_DURATION_S       (60)    /* 心率自动测量时长：1分钟 */
#endif
#ifndef AUTO_SPO2_INTERVAL_S
#define AUTO_SPO2_INTERVAL_S     (1800)  /* 血氧自动测量间隔：30分钟 */
#endif
#ifndef AUTO_SPO2_DURATION_S
#define AUTO_SPO2_DURATION_S     (60)    /* 血氧自动测量时长：1分钟（兼容旧逻辑） */
#endif

/**
 * @fn          cy_rslt_t pah831x_drv_init_auto_health(void)
 * @brief       初始化自动健康监测任务
 * @details     创建常驻后台任务，自动周期性测量心率和血氧
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 */
cy_rslt_t pah831x_drv_init_auto_health(void);

/**
 * @fn          void pah831x_drv_set_manual_running(bool is_running)
 * @brief       设置手动测量运行状态
 * @details     当手动启动/停止PPG任务时调用，通知自动监测任务暂停/恢复计时
 * @param[in]   is_running  true: 手动测量正在运行, false: 手动测量已停止
 */
void pah831x_drv_set_manual_running(bool is_running);

/**
 * @brief 自动健康监测暂停原因
 */
typedef enum {
    PAUSE_REASON_OTA,       /**< OTA 场景 */
    PAUSE_REASON_CHARGING   /**< 充电场景 */
} pause_reason_t;

/**
 * @fn          void pah831x_drv_pause_auto_health(pause_reason_t reason)
 * @brief       暂停自动健康监测
 * @details     通过 IPC 由 CM55 调用，OTA 或充电场景下暂停自动心率/血氧后台测量
 *              若当前正在测量中，会优雅退出并关闭传感器和算法
 * @param[in]   reason  暂停原因（OTA 或充电）
 */
void pah831x_drv_pause_auto_health(pause_reason_t reason);

/**
 * @fn          void pah831x_drv_resume_auto_health(void)
 * @brief       恢复自动健康监测
 * @details     通过 IPC 由 CM55 调用，恢复自动心率/血氧后台测量
 *              恢复后计数器清零，按正常间隔重新计时
 */
void pah831x_drv_resume_auto_health(void);

/**
 * @fn          bool pah831x_drv_is_auto_health_paused(void)
 * @brief       检查自动健康监测是否已暂停
 * @return      bool true=已暂停, false=正常运行
 */
bool pah831x_drv_is_auto_health_paused(void);

#if defined(__cplusplus)
}
#endif

#endif /* PAH831X_DRV_H */