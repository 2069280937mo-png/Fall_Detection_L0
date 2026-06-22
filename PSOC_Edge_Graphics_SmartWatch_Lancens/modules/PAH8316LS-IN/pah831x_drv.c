/**
 * @file        pah831x_drv.c
 * @brief       PAH831X PPG传感器驱动实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-11-04
 *
 * @details     PixArt PAH831X系列心率传感器驱动实现
 * @note        该驱动使用PPG I2C总线与传感器通信，提供PPG数据采集和心率计算功能
 *              使用与CST820驱动类似的底层I2C接口
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-04    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 */

#include "pah831x_drv.h"
#include "pah831x.h"
#include "pah831x_main.h"
#include "pah_reg.h"
#include "pah_plat.h"
#include "pah_ret.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "main.h"

/* 包含PPG I2C接口头文件 */
#include "cycfg_peripherals.h"  // 包含PPG I2C配置
#include "cycfg_pins.h"         // 包含引脚配置
#include "ppg_i2c_adapter.h"    // 包含PPG I2C适配器

/* 包含双核数据交换头文件，用于获取充电状态 */
#include "core_data_exchange_cm33ns.h"

/* 包含健康数据 Flash 存储模块头文件，用于自动心率背景量测数据保存 */
#include "health_data_flash_cm33ns.h"

/* 包含 SRAM 传感器数据写入模块，用于读写 discard 请求标志 */
#include "sensor_data_writer_cm33ns.h"

/* 包含PAH传感器通信头文件，以访问pah831x_get_plat_ptr函数 */
#include "pah831x_comm.h"

/* 包含PAH831X寄存器定义 */
#include "pah831x_reg_default_note_0109_2LED_20250328.h"

/* 包含算法头文件 - 来自 modules\PAH8316LS-IN 目录 */
#include "pah_hrd_alg.h"      /* HRD算法头文件 */
#include "pah_shrd_alg.h"     /* SHRD算法头文件 */
#include "pah_spo2_alg.h"     /* SPO2算法头文件 */
#include "pah_hrv_alg.h"      /* HRV算法头文件 */
#include "pah_ppg_raw.h"      /* PPG RAW算法头文件 */

/* PPG配置头文件 */
#include "ppg_config.h"


/* 包含统一的LOG管控系统 */
#include "log_control_cm33ns.h"
#include "alg_log_control.h"
#include <stdint.h>
#include <string.h>

#define LOG_PRINT LOG_INFO_CM33NS
#define LOG_DEBUG LOG_DEBUG_CM33NS
#if defined(ENABLE_PPG_SENSOR) && defined(USE_VIRTUAL_PPG_DATA)
#include <stdlib.h>
#include <time.h>
#endif


/*******************************************************************************
 * PPG/GSensor 定时与采样配置
 ******************************************************************************/
#define PPG_PROCESS_PERIOD_MS       (1000)   /* PPG process_once 执行周期: 1秒 */
#define ACC_SAMPLE_RATE_HZ          (52)     /* GSensor 采样率: 26Hz */
#define ACC_DEFAULT_SAMPLES         (26)     /* GSensor 默认采样数(1秒) */
#define ACC_MAX_SAMPLES             (52)     /* GSensor 最大采样数(支持约2秒窗口) */
#define ACC_SAMPLE_MARGIN           (2)      /* GSensor 采样 margin，确保 GSensor > PPG */

#if ENABLE_LSM6DS3TR_SENSOR_CM55
#include "lsm6ds3tr_adapter.h"
#endif
#if ENABLE_LSM6DS3TR_SENSOR_cm33ns
#include "lsm6ds3tr_adapter.h"
#endif

/*******************************************************************************
 * 变量声明
 ******************************************************************************/

/* PPG I2C上下文变量 - 在main.c中定义 */
extern cy_stc_scb_i2c_context_t ppg_i2c_context;

/* PPH831X传感器状态结构体 */
static pah831x pah831x_state;

/* PPG数据队列句柄 */
//static QueueHandle_t ppg_data_queue = NULL;

/* PPG任务句柄 */
static TaskHandle_t pah831x_task_handle = NULL;

/* 互斥锁 - 保护I2C通信 */
//static SemaphoreHandle_t i2c_mutex = NULL;

/* 用于UI显示的PPG测量结果 */
volatile uint8_t latest_hr_value = 0;       // 最新心率值 (BPM)
volatile uint8_t latest_spo2_value = 0;     // 最新血氧值 (%)
volatile uint8_t latest_hr_trust_level = 0; // 最新心率信任等级 (0-4)

/* 虚拟数据生成相关变量（仅在启用虚拟数据时） */
#if defined(ENABLE_PPG_SENSOR) && defined(USE_VIRTUAL_PPG_DATA)
static uint8_t virtual_spo2_base = 97;      // 虚拟血氧基础值
static uint8_t virtual_hr_base = 72;        // 虚拟心率基础值
#endif

#if 1//原厂demo搬过来
ppg_data_out _ppg_data_out_alg;
int16_t acc_data[3 * ACC_MAX_SAMPLES];  /* 26Hz采样率，支持最大约2秒窗口 */
uint16_t acc_num = ACC_DEFAULT_SAMPLES;   /* 默认1秒采样数 */
uint8_t ppg_work_status = 0 ;
#endif

/* process_once 动态计时变量（文件作用域，支持跨模式重置） */
static TickType_t s_last_hr_process_tick = 0;
static TickType_t s_last_spo2_process_tick = 0;

/* 自动健康任务 vTaskDelayUntil 基准时间 */
static TickType_t s_auto_hr_last_wake_time = 0;
#if ENABLE_AUTO_SPO2_cm55
static TickType_t s_auto_spo2_last_wake_time = 0;
#endif

/*******************************************************************************
 * 静态函数声明
 ******************************************************************************/
static void pah831x_task_loop(void *pvParameters);
#if PPG_TASK_MODE_HRD_TEST
static void ppg_test_task_loop(void *pvParameters);
#endif
#if 0
static void pah831x_hrd_task_loop(void *pvParameters);
#endif

/*******************************************************************************
 * HR_AUTO 背景量测类型定义（供前向声明使用）
 *******************************************************************************/
#define AUTO_HR_MAX_SAMPLES  60

/**
 * @brief 将算法库原始 Trust Level (0-4) 映射为 PDF 语义 (0-3)
 */
#define TL_RAW_TO_PDF(raw_tl) \
    (((raw_tl) > 4) ? 0 : \
     ((raw_tl) >= 4) ? 3 : \
     ((raw_tl) >= 3) ? 2 : \
     ((raw_tl) >= 2) ? 1 : 0)

typedef struct {
    uint8_t hr;
    uint8_t tl_raw;   /* 算法库原始值 0-4 */
    uint8_t tl_pdf;   /* 映射后 0-3（0=无效） */
} auto_hr_sample_t;

/* 自动健康监测相关静态函数声明 */
static bool is_manual_ppg_task_running(void);
static void auto_health_force_idle(void);
static void hr_task_process_once(uint8_t *hr_out, uint8_t *hr_trust_level_out, uint8_t *ppg_work_status_local, bool save_history);
static void spo2_task_process_once(uint8_t *got_time_out, float *hr_out, float *hr_grader_out, uint8_t *ppg_work_status_local, bool save_history);

/* HR_AUTO 背景量测辅助函数前向声明 */
static uint8_t calc_final_avg(const auto_hr_sample_t *samples, uint8_t count);
static uint8_t determine_auto_hr_quality(void);
static void commit_auto_hr_result(uint8_t avg_hr, uint8_t quality_level);

/* 虚拟数据生成函数（仅在启用虚拟数据时） */
#if defined(ENABLE_PPG_SENSOR) && defined(USE_VIRTUAL_PPG_DATA)
static uint8_t generate_virtual_spo2(uint8_t base_value) {
    // 使用静态变量来跟踪上次更新的值和调用次数
    static uint8_t last_value = 0;        // 上次生成的值
    static uint8_t call_count = 0;        // 调用计数器

    // 每2-3次调用才更新一次值（大约每2-3秒，因为任务循环约每秒执行几次）
    call_count++;

    // 如果调用次数小于2，则返回上次的值而不更新
    if (call_count < 2) {
        return last_value;
    }

    // 生成新的随机值
    int variation = (rand() % 3) - 1;  // -1 到 +1 的变化
    int result = base_value + variation;

    // 确保结果在96%-98%范围内
    if (result < 96) result = 96;
    if (result > 98) result = 98;

    last_value = (uint8_t)result;
    call_count = 0;  // 重置计数器

    return last_value;
}

static uint8_t generate_virtual_hr(uint8_t base_value) {
    // 生成轻微波动的虚拟心率值
    int variation = (rand() % 10) - 5;  // -5 到 +5 的变化
    int result = base_value + variation;

    // 确保结果在合理范围内
    if (result < 60) result = 60;
    if (result > 100) result = 100;

    return (uint8_t)result;
}
#endif

/*******************************************************************************
 * 全局函数定义
 ******************************************************************************/
#define PPG_MODE_ONLY 1//为了测试

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_init(void)
 *******************************************************************************
 * @brief       PAH831X传感器驱动初始化
 * @details     初始化PAH831X传感器驱动，包括I2C通信和传感器配置
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        必须在PPG I2C控制器初始化后调用
 * @see         pah831x_drv_deinit(), pah831x_drv_start()
 ******************************************************************************/
cy_rslt_t pah831x_drv_init(void)
{
    LOG_INFO_CM33NS("PAH831X_DRV: Initializing PAH831X sensor driver\r\n");
#if 0
    // 创建I2C互斥锁
    //LOG_DEBUG("PAH831X_DRV: Creating I2C mutex\r\n");
    i2c_mutex = xSemaphoreCreateMutex();
    if (NULL == i2c_mutex)
    {
        LOG_INFO_CM33NS("PAH831X_DRV: Failed to create I2C mutex\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    //LOG_DEBUG("PAH831X_DRV: I2C mutex created successfully\r\n");

    // 创建PPG数据队列
    //LOG_DEBUG("PAH831X_DRV: Creating PPG data queue\r\n");
    ppg_data_queue = xQueueCreate(PAH831X_PPG_DATA_BUFFER_SIZE, sizeof(pah831x_ppg_data_t));
    if (NULL == ppg_data_queue)
    {
        LOG_INFO_CM33NS("PAH831X_DRV: Failed to create PPG data queue\r\n");
        vSemaphoreDelete(i2c_mutex);
        return CY_RSLT_TYPE_ERROR;
    }
    //LOG_DEBUG("PAH831X_DRV: PPG data queue created successfully\r\n");
#endif
    // 创建PPG I2C适配器
    //LOG_DEBUG("PAH831X_DRV: Initializing PPG I2C adapter\r\n");
    cy_rslt_t result = ppg_i2c_adapter_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_INFO_CM33NS("PAH831X_DRV: Failed to initialize PPG I2C adapter\r\n");
        //vSemaphoreDelete(i2c_mutex);
        //vQueueDelete(ppg_data_queue);
        return CY_RSLT_TYPE_ERROR;
    }
    //LOG_DEBUG("PAH831X_DRV: PPG I2C adapter initialized successfully\r\n");

    // 声明静态平台接口实例，确保在程序生命周期内有效
    //static pah_plat s_plat_instance;

    // 初始化传感器将在各个任务启动时进行，避免重复初始化
    #if 0  // 屏蔽这里的初始化，移到任务启动时
    pah831x_sensor_init();
    #endif

    // 初始化随机数种子（仅在启用虚拟数据时）
    #if defined(ENABLE_PPG_SENSOR) && defined(USE_VIRTUAL_PPG_DATA)
    srand((unsigned int)xTaskGetTickCount());
    #endif

    //LOG_INFO("PAH831X_DRV: PAH831X sensor driver initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_deinit(void)
 *******************************************************************************
 * @brief       PAH831X传感器驱动反初始化
 * @details     释放PAH831X传感器驱动占用的资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 * @see         pah831x_drv_init()
 ******************************************************************************/
cy_rslt_t pah831x_drv_deinit(void)
{
    LOG_INFO_CM33NS("PAH831X_DRV: Deinitializing PAH831X sensor driver\r\n");

    // 如果任务正在运行，先停止任务
    if (pah831x_task_handle != NULL)
    {
        vTaskDelete(pah831x_task_handle);
        pah831x_task_handle = NULL;
    }
#if 0
    // 删除队列
    if (ppg_data_queue != NULL)
    {
        vQueueDelete(ppg_data_queue);
        ppg_data_queue = NULL;
    }

    // 删除互斥锁
    if (i2c_mutex != NULL)
    {
        vSemaphoreDelete(i2c_mutex);
        i2c_mutex = NULL;
    }
#endif
    // 反初始化PPG I2C适配器
    ppg_i2c_adapter_deinit();

    LOG_INFO_CM33NS("PAH831X_DRV: PAH831X sensor driver deinitialized successfully\r\n");
    return CY_RSLT_SUCCESS;
}
#if 0
/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_start(void)
 *******************************************************************************
 * @brief       启动PPG数据采集
 * @details     开始PPG数据采集，启用传感器并开始测量
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 启动成功
 *              - 其他值 : 启动失败
 * @note        需要在初始化完成后再调用
 * @see         pah831x_drv_stop(), pah831x_drv_read_data()
 ******************************************************************************/
cy_rslt_t pah831x_drv_start(void)
{
    pah_ret result;

    LOG_INFO_CM33NS("PAH831X_DRV: Starting PPG data acquisition\r\n");

    // 软复位传感器
    result = pah831x_soft_reset(&pah831x_state);
    if (PAH_RET_SUCCESS != result)
    {
        LOG_PRINT("PAH831X_DRV: Failed to reset PAH831X sensor (may not be present)\r\n");
        // 不返回错误，允许在没有传感器的情况下继续运行
    }
    else
    {
        // 启动PAH831X（可以传入自定义寄存器配置）
        result = pah831x_start(&pah831x_state, NULL); // 使用默认配置
        if (PAH_RET_SUCCESS != result)
        {
            LOG_PRINT("PAH831X_DRV: Failed to start PAH831X sensor (may not be present)\r\n");
            // 不返回错误，允许在没有传感器的情况下继续运行
        }
        else
        {
            LOG_PRINT("PAH831X_DRV: PPG data acquisition started successfully\r\n");
            return CY_RSLT_SUCCESS;
        }
    }

    LOG_PRINT("PAH831X_DRV: PPG data acquisition initialization completed\r\n");

    // 添加调试信息追踪
    LOG_DEBUG("PAH831X_DRV: About to return from pah831x_drv_start with success\r\n");
    return CY_RSLT_SUCCESS;
}
#endif
/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_stop(void)
 *******************************************************************************
 * @brief       停止PPG数据采集
 * @details     土止PPG数据采集，进入待机模式
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 停止成功
 *              - 其他值 : 停止失败
 * @see         pah831x_drv_start()
 ******************************************************************************/
cy_rslt_t pah831x_drv_stop(void)
{
    pah_ret result;

    LOG_PRINT("PAH831X_DRV: Stopping PPG data acquisition\r\n");

    result = pah831x_power_off(&pah831x_state);
    if (PAH_RET_SUCCESS != result)
    {
        LOG_PRINT("PAH831X_DRV: Failed to power off PAH831X sensor\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_PRINT("PAH831X_DRV: PPG data acquisition stopped\r\n");
    return CY_RSLT_SUCCESS;
}
#if 0
/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_read_data(pah831x_ppg_data_t *data)
 *******************************************************************************
 * @brief       读取PPG原始数据
 * @details     从PAH831X传感器读取红光和红外光的原始数据
 * @param[out]  data    PPG数据结构指针
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 读取成功
 *              - 其他值 : 读取失败
 * @note        此函数可由其他任务调用获取PPG数据
 * @see         pah831x_ppg_data_t
 ******************************************************************************/
cy_rslt_t pah831x_drv_read_data(pah831x_ppg_data_t *data)
{
    if (NULL == data)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    // 从队列中读取数据
    if (ppg_data_queue != NULL)
    {
        if (xQueueReceive(ppg_data_queue, data, 0) == pdTRUE)
        {
            return CY_RSLT_SUCCESS;
        }
        else
        {
            // 队列为空，返回错误
            return CY_RSLT_TYPE_ERROR;
        }
    }

    return CY_RSLT_TYPE_ERROR;
}
#endif
/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_get_status(pah831x_status_t *status)
 *******************************************************************************
 * @brief       获取PPG传感器状态
 * @details     获取PAH831X传感器的当前状态信息
 * @param[out]  status  传感器状态结构指针
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 获取成功
 *              - 其他值 : 获取失败
 * @see         pah831x_status_t
 ******************************************************************************/
cy_rslt_t pah831x_drv_get_status(pah831x_status_t *status)
{
    if (NULL == status)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    // 读取产品ID
    pah_ret result = pah831x_verify_product_id(&pah831x_state, &status->product_id);
    if (PAH_RET_SUCCESS != result)
    {
        status->product_id = 0;
    }

    // 获取运行状态
    status->is_started = pah831x_state.is_started;
    status->is_touch_detected = pah831x_state.touch_flag;
    status->touch_value = pah831x_state.touch_value;
    status->ppg_sample_rate = pah831x_get_ppg_sample_rate(&pah831x_state);
    status->ppg_channel_num = pah831x_get_ppg_ch_num(&pah831x_state);

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_verify_product_id(uint16_t *product_id)
 *******************************************************************************
 * @brief       验证产品ID
 * @details     读取并验证PAH831X传感器的产品ID
 * @param[out]  product_id  产品ID输出
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 验证成功
 *              - 其他值 : 验证失败
 ******************************************************************************/
cy_rslt_t pah831x_drv_verify_product_id(uint16_t *product_id)
{
    if (NULL == product_id)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    pah_ret result = pah831x_verify_product_id(&pah831x_state, product_id);
    if (PAH_RET_SUCCESS == result)
    {
        LOG_PRINT("PAH831X_DRV: Product ID verified: 0x%04X\r\n", *product_id);
        return CY_RSLT_SUCCESS;
    }
    else
    {
        LOG_PRINT("PAH831X_DRV: Failed to verify product ID\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
}

/**
 * @fn          uint8_t pah831x_get_latest_hr_value(void)
 * @brief       获取最新的心率值
 * @details     获取由PPG任务计算出的最新心率值
 * @return      uint8_t 最新心率值 (BPM)
 */
uint8_t pah831x_get_latest_hr_value(void)
{
	uint8_t tmp = latest_hr_value;
	// 不清零，保持数据有效直到下次更新
	// latest_hr_value = 0;
    return tmp;
}

/**
 * @fn          uint8_t pah831x_get_latest_spo2_value(void)
 * @brief       获取最新的血氧值
 * @details     获取由PPG任务计算出的最新血氧值
 * @return      uint8_t 最新血氧值 (%)
 */
uint8_t pah831x_get_latest_spo2_value(void)
{
	uint8_t tmp = latest_spo2_value;
	/* 不清零，保持数据有效直到下次算法更新 */
	/* latest_spo2_value = 0; */
    return tmp;
}

/**
 * @fn          int pah831x_get_spo2_opt_flag(void)
 * @brief       获取最新的血氧算法品质标志
 * @details     获取SPO2算法内部Opt_falg值，用于UI精准提示
 * @return      int 品质标志 (0=未出值, 1=好信号, 3=信号弱, 4=运动干扰, 5=不出值, 6=复用前值)
 */
int pah831x_get_spo2_opt_flag(void)
{
    return spo2_algorithm_get_spo2_opt_flag();
}

/**
 * @fn          uint8_t pah831x_get_latest_hr_trust_level(void)
 * @brief       获取最新的心率信任等级
 * @details     获取由PPG任务计算出的最新心率信任等级
 * @return      uint8_t 最新心率信任等级 (0-4)
 */
uint8_t pah831x_get_latest_hr_trust_level(void)
{
    uint8_t tmp = latest_hr_trust_level;
    // 不清零，保持数据有效直到下次更新
    // latest_hr_trust_level = 0;
    return tmp;
}

#if 0
void ppg_hrd_test1201(void);//这个函数是为了做测试，不用调度的情况看能不能正常读取ppg
#endif
/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_start_task(void)
 *******************************************************************************
 * @brief       启动PPG任务
 * @details     创建并启动PPG任务，根据配置启动不同模式的任务：
 *              - PPG_TASK_MODE_RAW_DATA: 创建PPG原始数据采集任务
 *              - PPG_TASK_MODE_HRD_TEST: 创建HRD算法测试任务
 *              - PPG_TASK_MODE_HRD_ALGORITHM: 创建HRD算法心率检测任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该任务优先级为 PAH831X_TASK_PRIORITY，只应启用一种任务模式
 * @see         pah831x_task_loop(), ppg_test_task_loop(), pah831x_hrd_task_loop()
 ******************************************************************************/
cy_rslt_t pah831x_drv_start_task(void)
{
    BaseType_t result;

    if (pah831x_task_handle != NULL)
    {
        LOG_PRINT("PAH831X_DRV: PPG task is already running\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    #if 0
    ppg_hrd_test1201();//这个函数是为了做测试，不用调度的情况看能不能正常读取ppg
    #endif
#if 1
    // 根据配置启动不同的PPG任务模式
#if PPG_TASK_MODE_RAW_DATA
    // 原始实现：创建PPG数据采集任务
    LOG_PRINT("PAH831X_DRV: Starting PPG raw data acquisition task\r\n");
    result = xTaskCreate(
        pah831x_task_loop,           // 任务函数
        "PAH831X_Task",              // 任务名称
        PAH831X_TASK_STACK_SIZE,     // 任务堆栈大小
        NULL,                        // 任务参数
        PAH831X_TASK_PRIORITY,       // 任务优先级
        &pah831x_task_handle         // 任务句柄
    );
#elif PPG_TASK_MODE_HRD_TEST
    // HRD算法测试任务（基于test_library_HRD_v30x009）
    LOG_PRINT("PAH831X_DRV: Starting PPG HRD algorithm test task\r\n");
    result = xTaskCreate(
        ppg_test_task_loop,          // PPG测试任务函数
        "PPG_HRD_Test",              // 任务名称
        PAH831X_TASK_STACK_SIZE,     // 任务堆栈大小
        NULL,                        // 任务参数
        PAH831X_TASK_PRIORITY,       // 任务优先级
        &pah831x_task_handle         // 任务句柄
    );
#elif PPG_TASK_MODE_HRD_ALGORITHM
    // 创建基于厂家示例代码的HRD心率检测任务
    LOG_PRINT("PAH831X_DRV: Starting PPG HRD algorithm heart rate detection task\r\n");
    result = xTaskCreate(
        pah831x_hrd_task_loop,       // HRD心率检测任务函数
        "PAH831X_HRD",               // 任务名称
        PAH831X_TASK_STACK_SIZE,     // 任务堆栈大小
        NULL,                        // 任务参数
        PAH831X_TASK_PRIORITY,       // 任务优先级
        &pah831x_task_handle         // 任务句柄
    );
#else
    // 如果没有启用任何模式，输出错误信息
    LOG_PRINT("PAH831X_DRV: No PPG task mode enabled. Please enable one of: PPG_TASK_MODE_RAW_DATA, PPG_TASK_MODE_HRD_TEST, or PPG_TASK_MODE_HRD_ALGORITHM\r\n");
    return CY_RSLT_TYPE_ERROR;
#endif


    if (pdPASS == result)
    {
        LOG_PRINT("PAH831X_DRV: PPG task created successfully\r\n");
        return CY_RSLT_SUCCESS;
    }
    else
    {
        LOG_PRINT("PAH831X_DRV: Failed to create PPG task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
#endif


}


#if 1//原厂demo搬过来
/*******************************************************************************
 * @fn          static void pah831x_task_loop(void *pvParameters)
 *******************************************************************************
 * @brief       PPG传感器原始数据采集任务函数
 * @details     PPG数据采集任务主循环，定期读取PAH831X传感器的原始PPG数据
 *              从传感器FIFO中读取数据并提取PPG样本，然后将数据放入队列供其他任务使用
 * @param[in]   pvParameters  任务参数
 * @return      无 (任务永不退出)
 * @note        此任务永远不会退出，负责实时PPG原始数据采集
 * @see         ppg_test_task_loop() - HRD算法测试任务
 ******************************************************************************/
static void pah831x_task_loop(void *pvParameters)
{
    pah831x_ppg_data_t ppg_data;
    uint8_t fifo_buffer[256];
    uint16_t data_count;
    uint16_t ppg_sample_num, ecg_sample_num;
    pah831x_ppg_sample ppg_sample;
    uint16_t i;
    #if 1//原厂demo搬过来
    uint8_t hr_out = 0 ;
    uint8_t hr_trust_level_out = 0 ;
    #endif
    LOG_PRINT("PAH831X_DRV: PPG data acquisition task started\r\n");

    // 添加标志来跟踪传感器状态
    uint32_t consecutive_failures = 0;
    const uint32_t MAX_CONSECUTIVE_FAILURES = 10;  // 最大连续失败次数
    //static bool sensor_started = false; // 传感器是否已启动

    #if 0//这部分代码已经在pah831x_drv_init里面实现，
    pah831x_sensor_init();
    #endif
    LOG_PRINT("PAH831X_DRV: Attempting to start PAH831X sensor using official start method\r\n");
    // 使用官方推荐的启动方法
    // 参数说明:
    // work_mode: PAH831X_WORK_POLLING (轮询模式)
    // operate_mode: PAH831X_INIT_ALWAYS_RUN (持续运行模式)
    // ppg_reg_setting: PAH831X_PPG_REG_SETTING_1 (PPG寄存器设置1)
    // ecg_reg_setting: PAH831X_ECG_REG_SETTING_IDLE (ECG禁用)
    // interrupt_report_num: 20 (中断报告数量)
    // sample_period: 50.0f (采样周期)
    #if defined(PPG_MODE_ONLY)
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
        LOG_PRINT("PAH831X_DRV: PAH831X sensor started using PAH831X_INIT_ALWAYS_RUN\r\n");
    #else
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
    #endif

    LOG_PRINT("PAH831X_DRV: PAH831X sensor started using official method\r\n");
    //sensor_started = true;
#if 0//为了做测试，看看能否可以开启led灯20251129
    // 启用IR/R LED灯
    pah831x_state.ir_r_led_switch_enable = true;  // 启用LED切换功能
    pah831x_state.ir_r_led_switch_status = true;  // 设置LED状态为开启
    LOG_PRINT("PAH831X_DRV: Attempting to enable PPG LEDs\r\n");

    // 直接调用LED控制函数确保LED开启
    pah_ret led_result = pah831x_ir_r_led_control(1); // 参数1表示开启LED
    if (led_result == PAH_RET_SUCCESS) {
        LOG_PRINT("PAH831X_DRV: PPG LEDs enabled successfully\r\n");
    } else {
        LOG_PRINT("PAH831X_DRV: Failed to enable PPG LEDs, result: %d\r\n", led_result);
    }
#endif
    hr_algorithm_init();
    LOG_PRINT("PAH831X_DRV: hr_algorithm_init finish\r\n");
     ppg_work_status = get_ppg_enable() ;
    for (;;)
    {
        #if 1//原厂demo搬过来
        pah831x_sensor_task();
        LOG_PRINT("PAH831X_DRV: pah831x_sensor_task finish\r\n");
        if(get_ppg_data_ready())
        {
            LOG_PRINT("PAH831X_DRV: in get_ppg_data_ready\r\n");
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("PAH831X_DRV: Touch_value = %d \n", _ppg_data_out_alg.touch_value);

            report_fifo_data_hr(
                (uint32_t)_ppg_data_out_alg.end_timestamp,
                _ppg_data_out_alg.duration,
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/,
                &hr_out,
                &hr_trust_level_out,
                _ppg_data_out_alg.is_touched,
                1
            );
            LOG_PRINT("PAH831X_DRV: hr_out = %d \n\r", hr_out);
            clear_ppg_data_ready();
        }
        LOG_PRINT("PAH831X_DRV: if(get_ppg_data_ready()) finish\r\n");
        if((get_ppg_enable())!=(ppg_work_status)){
            hr_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        // 延迟一段时间让其他任务运行
        vTaskDelay(pdMS_TO_TICKS(1000));  // 1000ms延迟
        LOG_PRINT("PAH831X_DRV: if(get_ppg_data_ready()) finish2\r\n");
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hr_algorithm_close()
        //pah_sensor_stop();
        //hr_algorithm_close();
        #endif
    }
}
#endif



#if 0//这个函数是为了做测试，不用调度的情况看能不能正常读取ppg
void ppg_hrd_test1201(void)
{
    pah831x_ppg_data_t ppg_data;
    uint8_t fifo_buffer[256];
    uint16_t data_count;
    uint16_t ppg_sample_num, ecg_sample_num;
    pah831x_ppg_sample ppg_sample;
    uint16_t i;
    #if 1//原厂demo搬过来
    uint8_t hr_out = 0 ;
    uint8_t hr_trust_level_out = 0 ;
    #endif
    LOG_PRINT("PAH831X_DRV: PPG data acquisition task started\r\n");

    // 添加标志来跟踪传感器状态
    uint32_t consecutive_failures = 0;
    const uint32_t MAX_CONSECUTIVE_FAILURES = 10;  // 最大连续失败次数
    //static bool sensor_started = false; // 传感器是否已启动

    #if 0//这部分代码已经在pah831x_drv_init里面实现，
    pah831x_sensor_init();
    #endif
    LOG_PRINT("PAH831X_DRV: Attempting to start PAH831X sensor using official start method\r\n");
    // 使用官方推荐的启动方法
    // 参数说明:
    // work_mode: PAH831X_WORK_POLLING (轮询模式)
    // operate_mode: PAH831X_INIT_ALWAYS_RUN (持续运行模式)
    // ppg_reg_setting: PAH831X_PPG_REG_SETTING_1 (PPG寄存器设置1)
    // ecg_reg_setting: PAH831X_ECG_REG_SETTING_IDLE (ECG禁用)
    // interrupt_report_num: 20 (中断报告数量)
    // sample_period: 50.0f (采样周期)
    #if defined(PPG_MODE_ONLY)
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
        PPG_DRV_START_PRINT("[PAH831X_DRV] PAH831X sensor started using PAH831X_INIT_ALWAYS_RUN\r\n");
    #else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
    #endif

    //pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_1,
    //                    PAH831X_ECG_REG_SETTING_IDLE, 20, 50.0f);
    PPG_DRV_START_PRINT("[PAH831X_DRV] PAH831X sensor started using official method\r\n");
    //sensor_started = true;
#if 0//为了做测试，看看能否可以开启led灯20251129
    // 启用IR/R LED灯
    pah831x_state.ir_r_led_switch_enable = true;  // 启用LED切换功能
    pah831x_state.ir_r_led_switch_status = true;  // 设置LED状态为开启
    LOG_INFO("PAH831X_DRV: Attempting to enable PPG LEDs\r\n");

    // 直接调用LED控制函数确保LED开启
    pah_ret led_result = pah831x_ir_r_led_control(1); // 参数1表示开启LED
    if (led_result == PAH_RET_SUCCESS) {
        LOG_INFO("PAH831X_DRV: PPG LEDs enabled successfully\r\n");
    } else {
        LOG_ERROR("PAH831X_DRV: Failed to enable PPG LEDs, result: %d\r\n", led_result);
    }
#endif
    hr_algorithm_init();
    PPG_DRV_TASK_PRINT("[PAH831X_DRV] hr_algorithm_init finish\r\n");
     ppg_work_status = get_ppg_enable() ;
    for (;;)
    {
        //#if 1//原厂demo搬过来
        pah831x_sensor_task();
        PPG_DRV_TASK_PRINT("[PAH831X_DRV] pah831x_sensor_task finish\r\n");
        if(get_ppg_data_ready())
        {
            PPG_DRV_TASK_PRINT("[PAH831X_DRV] in get_ppg_data_ready\r\n");
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);

            report_fifo_data_hr(
                (uint32_t)_ppg_data_out_alg.end_timestamp,
                _ppg_data_out_alg.duration,
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/,
                &hr_out,
                &hr_trust_level_out,
                _ppg_data_out_alg.is_touched,
                1
            );

            clear_ppg_data_ready();
        }
        PPG_DRV_TASK_PRINT("[PAH831X_DRV] if(get_ppg_data_ready()) finish\r\n");
        if((get_ppg_enable())!=(ppg_work_status)){
            hr_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        // 延迟一段时间让其他任务运行
        //vTaskDelay(pdMS_TO_TICKS(1000));  // 1000ms延迟
        Cy_SysLib_Delay(1000);// 1000ms延迟
        PPG_DRV_TASK_PRINT("[PAH831X_DRV] if(get_ppg_data_ready()) finish2\r\n");
    }

}

#endif


#if PPG_TASK_MODE_HRD_TEST
/*******************************************************************************
 * @fn          static void ppg_test_task_loop(void *pvParameters)
 *******************************************************************************
 * @brief       PPG HRD算法测试任务函数
 * @details     运行PAH8151 HRD V307009算法测试任务，基于test_library_HRD_v30x009实现
 *              定期执行心率检测算法验证，使用模拟数据测试算法库功能
 * @param[in]   pvParameters  任务参数
 * @return      无 (任务永不退出)
 * @note        此任务永远不会退出，定期运行HRD算法测试以验证功能
 * @see         pah831x_task_loop() - PPG原始数据采集任务
 ******************************************************************************/
static void ppg_test_task_loop(void *pvParameters)
{
    LOG_INFO("PPG_TEST_TASK: Starting HRD algorithm test task based on test_library_HRD_v30x009\r\n");

    // 运行一次HRD算法测试
    ppg_run_hrd_test();
    #if 0//循环读会导致数据不准，所以要屏蔽
    // 任务主循环
    for (;;)
    {
        // 每隔一段时间运行一次HRD算法测试
        vTaskDelay(pdMS_TO_TICKS(5000));  // 每5秒运行一次测试
        ppg_run_hrd_test();
    }
    #endif
}
#endif
#if 0
/*******************************************************************************
 * @fn          static void pah831x_hrd_task_loop(void *pvParameters)
 *******************************************************************************
 * @brief       PPG HRD心率检测任务函数
 * @details     运行PAH831X HRD算法进行实时心率检测，基于厂家示例代码实现
 *              使用 polling 模式进行PPG数据处理和心率计算
 * @param[in]   pvParameters  任务参数
 * @return      无 (任务永不退出)
 * @note        此任务永远不会退出，持续进行心率检测
 ******************************************************************************/
static void pah831x_hrd_task_loop(void *pvParameters)
{
    uint8_t hr_out = 0;
    uint8_t hr_trust_level_out = 0;
    uint8_t ppg_work_status = 0;
    
    LOG_INFO("PAH831X_HRD_TASK: Starting HRD algorithm heart rate detection task based on vendor example\r\n");

    // 初始化PAH831X传感器 (参考厂家示例中的初始化)
    pah_ret result = pah831x_start(&pah831x_state, NULL); // 使用默认配置
    if (result != PAH_RET_SUCCESS) {
        LOG_ERROR("PAH831X_HRD_TASK: Failed to start PAH831X sensor\r\n");
    } else {
        LOG_INFO("PAH831X_HRD_TASK: PAH831X sensor started successfully\r\n");
    }

    // 初始化HR算法 (参考厂家示例)
    hr_algorithm_init();
    LOG_INFO("PAH831X_HRD_TASK: HR algorithm initialized, starting main loop\r\n");

    // 任务主循环 (参考厂家示例中的循环结构)
    for (;;)
    {
        // 调用PAH831X主任务函数来处理传感器事件
        pah831x_task(&pah831x_state);

        // 检查PPG数据是否准备就绪 (参考厂家示例逻辑)
        // 由于接口差异，我们使用现有接口模拟厂家示例的逻辑
        pah831x_int_flag int_flag;
        result = pah831x_read_int_flag(&pah831x_state, &int_flag);

        if (result == PAH_RET_SUCCESS && PAH831X_HAS_FIFO_INT(int_flag))
        {
            // 有数据中断，处理PPG数据 (参考厂家示例中的数据处理)
            uint8_t fifo_buffer[256];
            uint16_t data_count;

            // 读取FIFO数据数量
            data_count = pah831x_read_fifo_data_count(&pah831x_state);
            if (data_count > 0)
            {
                // 读取FIFO数据
                result = pah831x_read_fifo(&pah831x_state, fifo_buffer, sizeof(fifo_buffer),
                                          data_count, NULL, NULL);
                if (PAH_RET_SUCCESS == result)
                {
                    // 模拟厂家示例中的 report_fifo_data_hr 调用
                    // 在实际应用中，需要使用从厂家示例中提取的算法接口
                    // 由于厂家示例使用特定接口，我们创建一个简化版本
                    LOG_DEBUG("PAH831X_HRD_TASK: Processing PPG data from FIFO\r\n");

                    // 模拟使用加速度计数据 (示例中用到)
                    int16_t acc_data[3*55] = {0}; // 模拟加速度计数据
                    uint16_t acc_num = 50;

                    // 这里应该调用实际的HR算法处理函数
                    // 由于接口差异，暂时打印调试信息
                    LOG_DEBUG("PAH831X_HRD_TASK: Processed PPG FIFO data, count: %d\r\n", data_count);
                }
            }
        }

        // 检查PPG使能状态变化 (参考厂家示例)
        uint8_t current_ppg_enable = pah831x_state.is_started; // 获取当前PPG使能状态
        if(current_ppg_enable != ppg_work_status) {
            // 如果使能状态变化，关闭算法
            hr_algorithm_close();
            ppg_work_status = current_ppg_enable;
            LOG_INFO("PAH831X_HRD_TASK: PPG enable status changed, algorithm closed\r\n");
        }

        // 延迟一段时间让其他任务运行 (参考厂家示例的延迟时间)
        vTaskDelay(pdMS_TO_TICKS(200));  // 200ms延迟，与厂家示例相似
    }
}
#endif

#if 0//为了做测试，看看能否可以开启led灯20251129
/**
 * @brief 启用PPG LED灯
 * @details 启用PAH831X传感器的IR/R LED灯
 * @return cy_rslt_t - CY_RSLT_SUCCESS: LED开启成功，其他值: LED开启失败
 */
cy_rslt_t pah831x_enable_leds(void)
{
    LOG_INFO("PAH831X_DRV: Enabling PPG LEDs\r\n");

    // 设置LED开关使能和状态
    pah831x_state.ir_r_led_switch_enable = true;  // 启用LED切换功能
    pah831x_state.ir_r_led_switch_status = true;  // 设置LED状态为开启

    // 调用LED控制函数开启LED
    pah_ret result = pah831x_ir_r_led_control(1); // 参数1表示开启LED

    if (result == PAH_RET_SUCCESS) {
        LOG_INFO("PAH831X_DRV: PPG LEDs enabled successfully\r\n");
        return CY_RSLT_SUCCESS;
    } else {
        LOG_ERROR("PAH831X_DRV: Failed to enable PPG LEDs, result: %d\r\n", result);
        return CY_RSLT_TYPE_ERROR;
    }
}

/**
 * @brief 获取PPG LED状态
 * @details 获取PAH831X传感器的LED当前状态
 * @return bool - true: LED已启用，false: LED未启用
 */
bool pah831x_get_led_status(void)
{
    // 返回LED切换是否已启用的状态
    bool led_enabled = pah831x_state.ir_r_led_switch_enable && pah831x_state.ir_r_led_switch_status;
    LOG_INFO("PAH831X_DRV: Current LED status: %s\r\n", led_enabled ? "ENABLED" : "DISABLED");
    return led_enabled;
}
#endif


//轮询检测触摸
//========= IR TOUCH POLLING===========//
#ifdef 	demo_ppg_Touch_polling_en_831x
void demo_pah831x_Touch_polling(void)
{


    uint8_t i = 0 ;
    uint8_t j= 0 ;
    uint32_t ir_touch_value[30]={0};
    //SENSOR_ENABLE

        pah831x_sensor_init();
    #if defined(PPG_MODE_ONLY)    
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_TOUCH_ONLY,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
    #else
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_TOUCH_ONLY,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
    #endif

    

    while (true)
    {
        pah831x_sensor_task();

        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
           LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);

            
            if(_ppg_data_out_alg.ch_num==1)
            {
                LOG_PRINT("Touch_value , %d ",_ppg_data_out_alg.sample_num_per_ch);
                uint32_t *ppg_data = (uint32_t*)_ppg_data_out_alg.ppg_raw_data;
                
                for(i= 0 ; i <_ppg_data_out_alg.sample_num_per_ch;i++)
                {
                    ir_touch_value[i]=(ppg_data[i])>>6;
                    LOG_PRINT(" %d, ", ir_touch_value[i]);
                }
                 LOG_PRINT("\n");

            }

            clear_ppg_data_ready();
        }
 

        pxi_nrf_delay_ms(900);
        

        //SENSOR_DISABLE
        /****** If user want to stop ppg flow ,Please call pah_sensor_stop()******/
        //pah_sensor_stop()
        //ppg_work_setting = PAH831X_PPG_REG_SETTING_IDLE ;

    }
}
#endif

//中断方式检测心率
//========= HRD-DRI===========//
#ifdef 	demo_ppg_HRD_dri_en_831x
void demo_ppg_HRD_dri_831x(void)
{
    uint8_t hr_out             = 0 ;
    uint8_t hr_trust_level_out = 0 ;
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#endif
    hr_algorithm_init(); 
     ppg_work_status = get_ppg_enable() ;
        
    while (true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            report_fifo_data_hr(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_trust_level_out,
                _ppg_data_out_alg.is_touched,
                1  
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            hr_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hr_algorithm_close()
        //pah_sensor_stop();
        //hr_algorithm_close();
    }
}
#endif

//轮询方式检查心率
//========== HRD-Polling========//
#ifdef 	demo_ppg_HRD_polling_en_831x
void demo_ppg_HRD_polling_831x(void)
{
    uint8_t hr_out             = 0 ;
    uint8_t hr_trust_level_out = 0 ;
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#endif
    hr_algorithm_init();  
     ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
            
            report_fifo_data_hr(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_trust_level_out,
                _ppg_data_out_alg.is_touched ,
                1                
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            hr_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        pxi_nrf_delay_ms(200);
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hr_algorithm_close()
        //pah_sensor_stop();
        //hr_algorithm_close();
    }
}
#endif

//中断方式检查静态心率
//========= SHRD-DRI===========//
#ifdef 	demo_ppg_SHRD_dri_en_831x
void demo_ppg_SHRD_dri_831x(void)
{
    float hr_out        = 0 ;
    float hr_grader_out = 0 ;
    

    
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_init();
    ppg_work_status = get_ppg_enable() ;    
    while (true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched,
                1  
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & shrd_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
    }
}
#endif

//轮询方式检查静态心率
//========== SHRD-Polling========//
#ifdef 	demo_ppg_SHRD_polling_en_831x
void demo_ppg_SHRD_polling_831x(void)
{
    float hr_out        = 0 ;
    float hr_grader_out = 0 ;
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_init(); 
    ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
            
            report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched ,
                1                
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        pxi_nrf_delay_ms(200);
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & shrd_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
    }
}
#endif

//中断方式检测血氧
//====== SpO2-Dri======  //
#ifdef demo_ppg_SPO2_dri_en_831x
void demo_ppg_SPO2_dri_831x(void)
{
    uint8_t got_time_out              = 0    ; 
    float hr_out = 0 ;
    float hr_grader_out = 0 ;
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_close();
    spo2_algorithm_close(); 
     ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        pah831x_sensor_task();
 
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            
             report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched,
                0
                
            );
    
            report_fifo_data_spo2(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &got_time_out,
                _ppg_data_out_alg.is_touched,  
                hr_out,
                1
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            spo2_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }

        // If user want to stop ppg flow ,Please call pah_sensor_stop() & spo2_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
        //spo2_algorithm_close();

    }
}
#endif

//轮询方式检测血氧
//=======SpO2 Polling========= //
#ifdef 	demo_ppg_SPO2_polling_en_831x
void demo_ppg_SPO2_polling_831x(void)
{
    uint8_t got_time_out              = 0    ; 
    float hr_out = 0 ;
    float hr_grader_out = 0 ;    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_close();
    spo2_algorithm_close();
	ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        
		pxi_nrf_delay_ms(200);
		pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched,
                0
                
            );
    
            report_fifo_data_spo2(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &got_time_out,
                _ppg_data_out_alg.is_touched,  
                hr_out,
                1
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            spo2_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }

        
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & spo2_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
        //spo2_algorithm_close();

    }
}
#endif

//中断方式检测HRV
//========= HRV-DRI=========//
#ifdef demo_ppg_HRV_dri_en_831x
void demo_ppg_HRV_dri_831x(void)
{
    float   HRV_out                = 0.0f ;
    uint8_t HRV_withHR             = 0.0f ;
    float   HRV_singal_quality     = 0.0f ;
    uint8_t got_HRV                = 0    ;
    uint8_t HRV_Anomaly            = 0    ;
    uint8_t got_hrv                = 0    ;
    uint8_t got_time_out              = 0    ;
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );
#endif    
    
    hrv_algorithm_close(); 
     ppg_work_status = get_ppg_enable() ; 
    while(true)
    {
        pah831x_sensor_task();   
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;

              report_fifo_data_hrv(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*acc_num*/, 
                &HRV_out,               
                &HRV_withHR,                 
                &HRV_singal_quality,
                &HRV_Anomaly,    
                &got_hrv,
                &got_time_out,
                _ppg_data_out_alg.is_touched  ,
                LOG_DATA_ENABLE,
				25
            );
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
            hrv_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        if(got_hrv==1 || got_time_out==1)
        {
            pah_sensor_stop();
            hrv_algorithm_close();
            got_hrv=0;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();


    }
}
#endif

//轮询方式检测HRV
//======== HRV-Polling=======//
#ifdef demo_ppg_HRV_polling_en_831x
void demo_ppg_HRV_polling_831x(void)
{
    
    float   HRV_out                = 0.0f ;
    uint8_t HRV_withHR             = 0.0f ;
    float   HRV_singal_quality     = 0.0f ;
    uint8_t got_HRV                = 0    ;
    uint8_t HRV_Anomaly            = 0    ;
    uint8_t got_hrv                = 0    ;
    uint8_t got_time_out              = 0    ; 
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );

#endif

    hrv_algorithm_close(); 
    ppg_work_status = get_ppg_enable() ;
    while(true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {

            _ppg_data_out_alg = get_ppg_data_out() ;
          
             report_fifo_data_hrv(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*acc_num*/, 
                &HRV_out,               
                &HRV_withHR,                 
                &HRV_singal_quality,
                &HRV_Anomaly,    
                &got_hrv,
                &got_time_out,
                _ppg_data_out_alg.is_touched  ,
                LOG_DATA_ENABLE,
				25
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
                hrv_algorithm_close();
                ppg_work_status = get_ppg_enable() ;
        }
         pxi_nrf_delay_ms(800);
        if(got_hrv==1 || got_time_out==1)
        {
                pah_sensor_stop();
                hrv_algorithm_close();
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();
        
    }
}
#endif

//中断方式检测STRESS
//========= STRESS-DRI=========//
#ifdef demo_ppg_STRESS_dri_en_831x
void demo_ppg_STRESS_dri_831x(void)
{
    
    float       Stress_out                = 0.0f ;
    uint8_t     Stress_withHR             = 0.0f ;
    float       Stress_singal_quality     = 0.0f ;
    uint8_t     got_stress                = 0    ;
    uint8_t     Stress_Anomaly            = 0    ;
    uint8_t     Stress_Enable             = 0    ;
    int32_t     score                     = 50   ;           
    
    
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );
#endif    
    
    stress_algorithm_close(); 
    ppg_work_status = get_ppg_enable() ;
    while(true)
    {
        pah831x_sensor_task();   
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;

             
            report_fifo_data_stress(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                _ppg_data_out_alg.sample_num_per_ch/*acc_num*/, 
                &Stress_out,               
                &Stress_withHR,                 
                &Stress_singal_quality,
                &Stress_Anomaly,  
                &got_stress,
                _ppg_data_out_alg.is_touched ,
                score  ,         
                1
            );
            
            
            
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
            stress_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        if(got_stress==1 )
        {
            pah_sensor_stop();
            stress_algorithm_close();
            got_stress=0;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();


    }
}
#endif

//轮询方式检测STRESS
//======== STRESS-Polling=======//
#ifdef demo_ppg_STRESS_polling_en_831x
void demo_ppg_STRESS_polling_831x(void)
{
    
    float       Stress_out                = 0.0f ;
    uint8_t     Stress_withHR             = 0.0f ;
    float       Stress_singal_quality     = 0.0f ;
    uint8_t     got_stress                = 0    ;
    uint8_t     Stress_Anomaly            = 0    ;
    uint8_t     Stress_Enable             = 0    ;
    int32_t     score                     = 50   ;           
    
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );

#endif

    stress_algorithm_close();
    ppg_work_status = get_ppg_enable() ;
    while(true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {

            _ppg_data_out_alg = get_ppg_data_out() ;
          
            report_fifo_data_stress(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                _ppg_data_out_alg.sample_num_per_ch/*acc_num*/, 
                &Stress_out,               
                &Stress_withHR,                 
                &Stress_singal_quality,
                &Stress_Anomaly,  
                &got_stress,
                _ppg_data_out_alg.is_touched ,
                score  ,         
                1
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
            stress_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
         pxi_nrf_delay_ms(800);
        if(got_stress==1 )
        {
            pah_sensor_stop();
            stress_algorithm_close();
            got_stress = 0 ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();
        
    }
}
#endif


//中断方式检测RAW
#ifdef 	demo_ppg_RAW_dri_en_831x
void demo_ppg_RAW_dri_831x(void)
{
    uint8_t ppg_count             = 0 ;
    //uint8_t ppg_work_flag= 0;
    pah831x_sensor_init();
    //SENSOR_ENABLE

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,128,3.91f);
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,128,3.91f );
#endif


    raw_ppg_init();   

    while (true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);

            report_ppg_fifo_data(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                _ppg_data_out_alg.is_touched  
            );

            clear_ppg_data_ready();
           
            
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            ppg_work_status = get_ppg_enable() ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & raw_algorithm_close()
        //pah_sensor_stop();
        //raw_ppg_close();
    }
}
#endif

//轮询方式检测RAW
#ifdef 	demo_ppg_RAW_polling_en_831x
void demo_ppg_RAW_polling_831x(void)
{
    uint8_t ppg_count             = 0 ;
    pah831x_sensor_init();
    

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,256,3.91f );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,256,3.91f );
#endif

    raw_ppg_init();  
    //ppg_alg_flag |= pah_alg_mode_HR;
    while (true)
    {
        pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
            
            report_ppg_fifo_data(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                _ppg_data_out_alg.is_touched  
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
            

            
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            ppg_work_status = get_ppg_enable() ;
        }
        pxi_nrf_delay_ms(500);

        // If user want to stop ppg flow ,Please call pah_sensor_stop() & raw_algorithm_close()
        //pah_sensor_stop();
        //raw_ppg_close();
    }
}
#endif

/*******************************************************************************
 * @fn          static TaskHandle_t current_ppg_task_handle
 *******************************************************************************
 * @brief       当前PPG任务句柄
 * @details     用于跟踪当前运行的PPG任务，以便停止时能正确删除任务
 *******************************************************************************/
/* 定义ppg_mode_t枚举 */
typedef enum {
    PPG_MODE_OFF = 0,
    PPG_MODE_HR,      /* 心率模式 */
    PPG_MODE_SPO2,    /* 血氧模式 */
    PPG_MODE_COUNT    /* 模式总数，用于循环 */
} ppg_mode_t;

static TaskHandle_t current_ppg_task_handle = NULL;

/* PPG任务退出请求标志 */
static volatile bool g_ppg_task_should_exit = false;

/* 当前PPG任务模式 */
static ppg_mode_t current_drv_ppg_mode = PPG_MODE_OFF;

/* 被挂起的PPG任务模式（用于恢复被挂起的任务时识别其类型）*/
static ppg_mode_t suspended_drv_ppg_mode = PPG_MODE_OFF;

/*******************************************************************************
 * Automatic health monitoring definitions
 *******************************************************************************/
typedef enum {
    AUTO_HEALTH_STATE_IDLE = 0,
    AUTO_HEALTH_STATE_HR_AUTO,
    AUTO_HEALTH_STATE_SPO2_AUTO,
} auto_health_state_t;

static TaskHandle_t auto_health_task_handle = NULL;
static auto_health_state_t auto_health_state = AUTO_HEALTH_STATE_IDLE;
static volatile uint32_t auto_hr_idle_counter = 0;
static volatile uint32_t auto_hr_measure_counter = 0;
#if ENABLE_AUTO_SPO2_cm55
static volatile uint32_t auto_spo2_idle_counter = 0;
static volatile uint32_t auto_spo2_measure_counter = 0;
#endif
static volatile bool auto_health_paused = false;

/*******************************************************************************
 * HR_AUTO 背景量测样本缓冲区（按原厂 PDF 背景量测建议实现）
 *******************************************************************************/
static auto_hr_sample_t s_auto_hr_samples[AUTO_HR_MAX_SAMPLES];
static uint8_t s_auto_hr_sample_count = 0;

static uint8_t s_tl3_count = 0;   /* PDF TL=3 (raw=4) */
static uint8_t s_tl2_count = 0;   /* PDF TL=2 (raw=3) */
static uint8_t s_tl1_count = 0;   /* PDF TL=1 (raw=2) */

static uint32_t s_auto_hr_start_utc = 0;
static ts_source_t s_auto_hr_ts_source = TS_SOURCE_UNKNOWN;
static uint8_t s_last_auto_hr_min = 255;
static uint8_t s_last_auto_hr_max = 0;

/* 连续未佩戴检测阈值：自动测量时连续N秒未检测到佩戴则提前退出 */
#define AUTO_NO_TOUCH_EXIT_THRESHOLD_S  (5)
#define AUTO_NO_TOUCH_VALUE_THRESHOLD   (PPG_TOUCH_VALUE_THRESHOLD) /* touch_value < 此值认为未佩戴，统一使用 main.h 中的阈值 */
static uint8_t auto_hr_no_touch_counter = 0;
static uint8_t auto_hr_startup_grace_counter = 0;   /* 启动宽限期：前N秒不累计touch lost */
#if ENABLE_AUTO_SPO2_cm55
static uint8_t auto_spo2_no_touch_counter = 0;
static uint8_t auto_spo2_startup_grace_counter = 0; /* 启动宽限期：前N秒不累计touch lost */

/* 自动SPO2平均值收集状态（等首值+倒计时模式） */
static bool auto_spo2_avg_collecting = false;
static uint8_t auto_spo2_avg_values[AUTO_SPO2_MAX_SAMPLES] = {0};
static uint8_t auto_spo2_avg_count = 0;
static uint8_t auto_spo2_avg_countdown = 0;
static uint8_t auto_spo2_wait_timeout = 0;
#endif

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_stop_task(void)
 *******************************************************************************
 * @brief       停止PPG测量任务
 * @details     停止当前运行的PPG测量任务，并关闭传感器和算法
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务停止成功
 *              - 其他值 : 任务停止失败
 *******************************************************************************/
cy_rslt_t pah831x_drv_stop_task(void)
{
    LOG_PRINT("PAH831X_DRV: Stopping current PPG task\r\n");

    if (current_ppg_task_handle != NULL) {
        // 在停止任务前，保存手动测量会话到SRAM
        extern cy_rslt_t health_data_flash_commit_manual_session(void);
        health_data_flash_commit_manual_session();

        // 通知任务自行退出，等待到达安全点后再删除
        g_ppg_task_should_exit = true;
        vTaskDelay(pdMS_TO_TICKS(200));
        if (current_ppg_task_handle != NULL) {
            vTaskDelete(current_ppg_task_handle);
        }
        g_ppg_task_should_exit = false;
        current_ppg_task_handle = NULL;
        current_drv_ppg_mode = PPG_MODE_OFF;  // 重置当前模式
        suspended_drv_ppg_mode = PPG_MODE_OFF;  // 重置被挂起的任务模式

        // 根据原厂示例，停止传感器
        // 调用pah_sensor_stop停止传感器底层
        extern void pah_sensor_stop(void);
        pah_sensor_stop();

        // 注意：算法关闭将由调用者（例如main.c中的stop_ppg_task）负责
        // 因为算法关闭取决于运行的模式（HR、SPO2等）

        LOG_PRINT("PAH831X_DRV: PPG task stopped successfully\r\n");
        return CY_RSLT_SUCCESS;
    }

    LOG_PRINT("PAH831X_DRV: No running PPG task to stop\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_suspend_task(void)
 *******************************************************************************
 * @brief       挂起PPG测量任务
 * @details     挂起当前运行的PPG测量任务（不删除任务，仅暂停）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务挂起成功
 *              - 其他值 : 任务挂起失败
 *******************************************************************************/
cy_rslt_t pah831x_drv_suspend_task(void)
{
    LOG_PRINT("PAH831X_DRV: Suspending current PPG task\r\n");

    if (current_ppg_task_handle != NULL) {
        // 记录被挂起的任务类型
        suspended_drv_ppg_mode = current_drv_ppg_mode;

        /* 只有手动测量才检查 discard 请求，避免影响自动监测 */
        if (is_manual_ppg_task_running()) {
            uint8_t discard_req = sensor_data_get_ppg_manual_discard_request();
            /* 模式匹配：CM55 请求丢弃的模式必须与当前正在运行的模式一致 */
            if (discard_req != 0 && discard_req == current_drv_ppg_mode) {
                extern void health_data_flash_discard_session(void);
                health_data_flash_discard_session();
                sensor_data_set_ppg_manual_discard_request(0);
                LOG_PRINT("PAH831X_DRV: Manual session discarded (mode=%d)\r\n", current_drv_ppg_mode);
            } else {
                extern cy_rslt_t health_data_flash_commit_manual_session(void);
                health_data_flash_commit_manual_session();
            }
        } else {
            /* Bug #5: 自动监测路径应提交自动会话，而非手动会话 */
            if (current_drv_ppg_mode == PPG_MODE_HR) {
                extern cy_rslt_t health_data_flash_commit_auto_hr(void);
                health_data_flash_commit_auto_hr();
            } else if (current_drv_ppg_mode == PPG_MODE_SPO2) {
#if ENABLE_AUTO_SPO2_cm55
                extern cy_rslt_t health_data_flash_commit_auto_spo2(void);
                health_data_flash_commit_auto_spo2();
#endif
            }
        }

        // 通知任务到达安全点后挂起
        g_ppg_task_should_exit = true;
        vTaskDelay(pdMS_TO_TICKS(200));
        // 任务可能在延时期间已自行退出并清零句柄
        // 必须二次检查，避免 vTaskSuspend(NULL) 挂起调用者自身
        if (current_ppg_task_handle != NULL) {
            // 挂起当前任务（不删除，仅暂停）
            vTaskSuspend(current_ppg_task_handle);
        }
        g_ppg_task_should_exit = false;

        // 根据原厂示例，停止传感器
        // 调用pah_sensor_stop停止传感器底层
        extern void pah_sensor_stop(void);
        pah_sensor_stop();

        LOG_PRINT("PAH831X_DRV: PPG task suspended successfully\r\n");
        return CY_RSLT_SUCCESS;
    }

    LOG_PRINT("PAH831X_DRV: No running PPG task to suspend\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          static void pah831x_hr_task_loop(void *pvParameters)
 *******************************************************************************
 * @brief       PPG心率测量任务函数
 * @details     运行PAH831X HRD算法进行实时心率检测，基于厂家demo_ppg_HRD_polling_831x实现
 * @param[in]   pvParameters  任务参数
 * @return      无 (任务永不退出)
 *******************************************************************************/
static void pah831x_hr_task_loop(void *pvParameters)
{
    uint8_t hr_out = 0;
    uint8_t hr_trust_level_out = 0;
    uint8_t ppg_work_status_local = 0;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    LOG_PRINT("PAH831X_HR_TASK: Starting HR algorithm heart rate detection task\r\n");

    // 初始化PAH831X传感器 (现在在这里进行初始化，避免在pah831x_drv_init中重复初始化)
    pah831x_sensor_init();

    // 使用心率模式启动传感器 (PAH831X_INIT_ALWAYS_RUN, PPG_REG_SETTING_1)
    #if defined(PPG_MODE_ONLY)
        pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_1, PAH831X_ECG_REG_SETTING_IDLE, 20, 50);
    #else
        pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_AUTO_MODE, PAH831X_PPG_REG_SETTING_1, PAH831X_ECG_REG_SETTING_IDLE, 20, 50);
    #endif

    // 初始化HR算法 (参考厂家示例)
    hr_algorithm_init();
    LOG_PRINT("PAH831X_HR_TASK: HR algorithm initialized, starting main loop\r\n");

    ppg_work_status_local = get_ppg_enable();

    // 任务主循环 - 使用vTaskDelayUntil确保精确的1秒周期，补偿process_once执行时间
    for (;;)
    {
        if (g_ppg_task_should_exit) {
            extern void pah_sensor_stop(void);
            pah_sensor_stop();
            current_ppg_task_handle = NULL;
            break;
        }
        hr_task_process_once(&hr_out, &hr_trust_level_out, &ppg_work_status_local, true);
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(PPG_PROCESS_PERIOD_MS));
    }
    vTaskDelete(NULL);
}

/*******************************************************************************
 * @fn          static void hr_task_process_once
 *******************************************************************************
 * @brief       心率任务单次处理（供手动和自动任务复用）
 *******************************************************************************/
static void hr_task_process_once(uint8_t *hr_out, uint8_t *hr_trust_level_out, uint8_t *ppg_work_status_local, bool save_history)
{
    TickType_t current_tick = xTaskGetTickCount();
    uint16_t dynamic_acc_num = ACC_DEFAULT_SAMPLES;

    /* 动态计算本次应采集的GSensor样本数:
     * 根据从上一次执行到本次的实际时间间隔，按26Hz采样率计算所需样本数，
     * 并增加margin确保 GSensor数据量 > PPG数据量。
     * 首次调用时使用默认值ACC_DEFAULT_SAMPLES。
     */
    if (s_last_hr_process_tick != 0) {
        uint32_t elapsed_ms = (current_tick - s_last_hr_process_tick) * portTICK_PERIOD_MS;
        dynamic_acc_num = (uint16_t)((elapsed_ms * ACC_SAMPLE_RATE_HZ + 999) / 1000);
        dynamic_acc_num += ACC_SAMPLE_MARGIN;
        if (dynamic_acc_num > ACC_MAX_SAMPLES) {
            dynamic_acc_num = ACC_MAX_SAMPLES;
        }
    }
    s_last_hr_process_tick = current_tick;

    pah831x_sensor_task();

    if(get_ppg_data_ready())
    {
        _ppg_data_out_alg = get_ppg_data_out();
        LOG_PRINT("PAH831X_HR_TASK: Touch_value = %lu, ACC samples needed=%d\n", 
                 _ppg_data_out_alg.touch_value, (int)dynamic_acc_num);

#if ENABLE_LSM6DS3TR_SENSOR_CM55
        int32_t samples_collected = lsm6ds3tr_request_acc_data(acc_data, dynamic_acc_num, 2000);
        if (samples_collected <= 0) {
            LOG_PRINT("PAH831X_HR_TASK: Failed to get ACC data, using zeros\r\n");
            memset(acc_data, 0, dynamic_acc_num * 3 * sizeof(int16_t));
        } else if ((uint32_t)samples_collected < dynamic_acc_num) {
            LOG_PRINT("PAH831X_HR_TASK: Got partial ACC data: %d/%d samples\r\n", 
                     (int)samples_collected, (int)dynamic_acc_num);
        } else {
            LOG_PRINT("PAH831X_HR_TASK: Got full ACC data: %d samples\r\n", (int)samples_collected);
        }
#elif ENABLE_LSM6DS3TR_SENSOR_cm33ns
        int32_t samples_collected = lsm6ds3tr_acc_buffer_read_latest(acc_data, dynamic_acc_num);
        if (samples_collected <= 0) {
            LOG_PRINT("PAH831X_HR_TASK: No ACC data in buffer, using zeros\r\n");
            memset(acc_data, 0, dynamic_acc_num * 3 * sizeof(int16_t));
        } else if ((uint32_t)samples_collected < dynamic_acc_num) {
            LOG_PRINT("PAH831X_HR_TASK: Got partial ACC data from buffer: %d/%d samples\r\n", 
                     (int)samples_collected, (int)dynamic_acc_num);
        } else {
            LOG_PRINT("PAH831X_HR_TASK: Got full ACC data from buffer: %d samples\r\n", (int)samples_collected);
        }
#endif

        report_fifo_data_hr(
            (uint32_t)_ppg_data_out_alg.end_timestamp,
            _ppg_data_out_alg.duration,
            (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
            _ppg_data_out_alg.ppg_dac_data,
            _ppg_data_out_alg.sample_num_per_ch,
            _ppg_data_out_alg.ch_num,
            acc_data,
            dynamic_acc_num,
            hr_out,
            hr_trust_level_out,
            _ppg_data_out_alg.is_touched,
            1
        );

        ALG_LOG_RESULT("PAH831X_HR_TASK: HR = %d, Trust Level = %d\r\n", *hr_out, *hr_trust_level_out);

        latest_hr_value = *hr_out;
        latest_hr_trust_level = *hr_trust_level_out;

        /* 历史数据保存策略 v2.0:
         *  - 手动/自动模式都调用 health_data_flash_add_hr()
         *  - 该函数内部根据 auto_mode 标志自动分发到手动会话或自动会话
         */
        if (*hr_out > 0 && *hr_out <= 300) {
            extern cy_rslt_t health_data_flash_add_hr(uint8_t hr_value);
            cy_rslt_t flash_result = health_data_flash_add_hr(*hr_out);
            LOG_PRINT("PAH831X_HR_TASK: Added HR=%d mode=%s result=%d\r\n",
                     *hr_out, save_history ? "manual" : "auto", flash_result);
        }

        clear_ppg_data_ready();
    }

    if((get_ppg_enable()) != (*ppg_work_status_local)) {
        hr_algorithm_close();
        *ppg_work_status_local = get_ppg_enable();
        LOG_PRINT("PAH831X_HR_TASK: PPG enable status changed, algorithm closed\r\n");
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_start_hr_task(void)
 *******************************************************************************
 * @brief       启动PPG心率测量任务
 * @details     创建并启动PPG心率测量任务，该任务使用心率算法进行数据处理
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 *******************************************************************************/
cy_rslt_t pah831x_drv_start_hr_task(void)
{
    BaseType_t result;

    LOG_PRINT("PAH831X_DRV: Starting PPG HR measurement task\r\n");

    // 强制停止自动健康监测任务（如果有）
    auto_health_force_idle();

    /* 延时确保传感器硬件从 deinit 状态完全稳定后再重新初始化 */
    vTaskDelay(pdMS_TO_TICKS(200));

    // 检查任务句柄是否存在，如果是挂起状态且为相同模式则恢复，否则停止已有任务
    if (current_ppg_task_handle != NULL) {
        eTaskState task_state = eTaskGetState(current_ppg_task_handle);
        if (task_state == eSuspended && suspended_drv_ppg_mode == PPG_MODE_HR) {
            // HR任务被挂起，恢复HR任务
            vTaskResume(current_ppg_task_handle);
            LOG_PRINT("PAH831X_DRV: HR measurement task resumed from suspended state\r\n");

            // 重新初始化PAH831X传感器和HR算法
            pah831x_sensor_init();
            #if defined(PPG_MODE_ONLY)
                pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_1, PAH831X_ECG_REG_SETTING_IDLE, 20, 50);
            #else
                pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_AUTO_MODE, PAH831X_PPG_REG_SETTING_1, PAH831X_ECG_REG_SETTING_IDLE, 20, 50);
            #endif
            spo2_algorithm_close();
            shrd_algorithm_close();
            hr_algorithm_init();

            /* 重置HR动态计时，确保resume后首次采集使用默认样本数 */
            s_last_hr_process_tick = 0;

            current_drv_ppg_mode = PPG_MODE_HR;  // 更新当前模式

            return CY_RSLT_SUCCESS;
        } else {
            // 任务在运行或为其他模式，需要先停止
            pah831x_drv_stop_task();
            vTaskDelay(pdMS_TO_TICKS(50)); // 确保任务完全停止
        }
    }

    // 在启动HR任务之前，先关闭可能正在运行的其他算法
    spo2_algorithm_close();
    shrd_algorithm_close();

    // 创建HR任务
    result = xTaskCreate(
        pah831x_hr_task_loop,          // HR任务函数
        "PAH831X_HR",                  // 任务名称
        PAH831X_TASK_STACK_SIZE,       // 任务堆栈大小
        NULL,                          // 任务参数
        PAH831X_TASK_PRIORITY,         // 任务优先级
        &current_ppg_task_handle       // 任务句柄
    );

    if (pdPASS == result) {
        LOG_PRINT("PAH831X_DRV: HR measurement task created successfully\r\n");
        current_drv_ppg_mode = PPG_MODE_HR;  // 更新当前模式
        return CY_RSLT_SUCCESS;
    } else {
        LOG_PRINT("PAH831X_DRV: Failed to create HR measurement task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
}

/*******************************************************************************
 * @fn          static void pah831x_spo2_task_loop(void *pvParameters)
 *******************************************************************************
 * @brief       PPG血氧测量任务函数
 * @details     运行PAH831X SPO2算法进行实时血氧检测，基于厂家demo_ppg_SPO2_polling_831x实现
 * @param[in]   pvParameters  任务参数
 * @return      无 (任务永不退出)
 *******************************************************************************/
static void pah831x_spo2_task_loop(void *pvParameters)
{
    uint8_t got_time_out = 0;
    float hr_out = 0;
    float hr_grader_out = 0;
    uint8_t ppg_work_status_local = 0;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    LOG_PRINT("PAH831X_SPO2_TASK: Starting SPO2 algorithm measurement task\r\n");

    // 初始化PAH831X传感器 (现在在这里进行初始化，避免在pah831x_drv_init中重复初始化)
    pah831x_sensor_init();

    // 使用血氧模式启动传感器 (PAH831X_INIT_ALWAYS_RUN, PPG_REG_SETTING_2)
    #if defined(PPG_MODE_ONLY)
        pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_2, PAH831X_ECG_REG_SETTING_IDLE, 25, 40);
    #else
        pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_AUTO_MODE, PAH831X_PPG_REG_SETTING_2, PAH831X_ECG_REG_SETTING_IDLE, 25, 40);
    #endif

    shrd_algorithm_close();
    spo2_algorithm_close();

    ppg_work_status_local = get_ppg_enable();

    LOG_PRINT("PAH831X_SPO2_TASK: SPO2 algorithm initialized, starting main loop\r\n");

    // 任务主循环 - 使用vTaskDelayUntil确保精确的1秒周期，补偿process_once执行时间
    for (;;)
    {
        if (g_ppg_task_should_exit) {
            extern void pah_sensor_stop(void);
            pah_sensor_stop();
            current_ppg_task_handle = NULL;
            break;
        }
        spo2_task_process_once(&got_time_out, &hr_out, &hr_grader_out, &ppg_work_status_local, true);
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(PPG_PROCESS_PERIOD_MS));
    }
    vTaskDelete(NULL);
}

/*******************************************************************************
 * @fn          static void spo2_task_process_once
 *******************************************************************************
 * @brief       血氧任务单次处理（供手动和自动任务复用）
 *******************************************************************************/
static void spo2_task_process_once(uint8_t *got_time_out, float *hr_out, float *hr_grader_out, uint8_t *ppg_work_status_local, bool save_history)
{
    TickType_t current_tick = xTaskGetTickCount();
    uint16_t dynamic_acc_num = ACC_DEFAULT_SAMPLES;

    /* 动态计算本次应采集的GSensor样本数:
     * 根据从上一次执行到本次的实际时间间隔，按26Hz采样率计算所需样本数，
     * 并增加margin确保 GSensor数据量 > PPG数据量。
     * 首次调用时使用默认值ACC_DEFAULT_SAMPLES。
     */
    if (s_last_spo2_process_tick != 0) {
        uint32_t elapsed_ms = (current_tick - s_last_spo2_process_tick) * portTICK_PERIOD_MS;
        dynamic_acc_num = (uint16_t)((elapsed_ms * ACC_SAMPLE_RATE_HZ + 999) / 1000);
        dynamic_acc_num += ACC_SAMPLE_MARGIN;
        if (dynamic_acc_num > ACC_MAX_SAMPLES) {
            dynamic_acc_num = ACC_MAX_SAMPLES;
        }
    }
    s_last_spo2_process_tick = current_tick;

    pah831x_sensor_task();

    if(get_ppg_data_ready())
    {
        _ppg_data_out_alg = get_ppg_data_out();
        LOG_PRINT("PAH831X_SPO2_TASK: Touch_value = %lu, ACC samples needed=%d\r\n", 
                 _ppg_data_out_alg.touch_value, (int)dynamic_acc_num);

#if ENABLE_LSM6DS3TR_SENSOR_CM55
        int32_t samples_collected = lsm6ds3tr_request_acc_data(acc_data, dynamic_acc_num, 2000);
        if (samples_collected <= 0) {
            LOG_PRINT("PAH831X_SPO2_TASK: Failed to get ACC data, using zeros\r\n");
            memset(acc_data, 0, dynamic_acc_num * 3 * sizeof(int16_t));
        } else if ((uint32_t)samples_collected < dynamic_acc_num) {
            LOG_PRINT("PAH831X_SPO2_TASK: Got partial ACC data: %d/%d samples\r\n", 
                     (int)samples_collected, (int)dynamic_acc_num);
        } else {
            LOG_PRINT("PAH831X_SPO2_TASK: Got full ACC data: %d samples\r\n", (int)samples_collected);
        }
#elif ENABLE_LSM6DS3TR_SENSOR_cm33ns
        int32_t samples_collected = lsm6ds3tr_acc_buffer_read_latest(acc_data, dynamic_acc_num);
        if (samples_collected <= 0) {
            LOG_PRINT("PAH831X_SPO2_TASK: No ACC data in buffer, using zeros\r\n");
            memset(acc_data, 0, dynamic_acc_num * 3 * sizeof(int16_t));
        } else if ((uint32_t)samples_collected < dynamic_acc_num) {
            LOG_PRINT("PAH831X_SPO2_TASK: Got partial ACC data from buffer: %d/%d samples\r\n", 
                     (int)samples_collected, (int)dynamic_acc_num);
        } else {
            LOG_PRINT("PAH831X_SPO2_TASK: Got full ACC data from buffer: %d samples\r\n", (int)samples_collected);
        }
#endif

        report_fifo_data_shrd(
            (uint32_t)_ppg_data_out_alg.end_timestamp,
            _ppg_data_out_alg.duration,
            (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
            _ppg_data_out_alg.ppg_dac_data,
            _ppg_data_out_alg.sample_num_per_ch,
            _ppg_data_out_alg.ch_num,
            acc_data,
            dynamic_acc_num,
            hr_out,
            hr_grader_out,
            _ppg_data_out_alg.is_touched,
            0
        );

        report_fifo_data_spo2(
            (uint32_t)_ppg_data_out_alg.end_timestamp,
            _ppg_data_out_alg.duration,
            (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
            _ppg_data_out_alg.ppg_dac_data,
            _ppg_data_out_alg.sample_num_per_ch,
            _ppg_data_out_alg.ch_num,
            acc_data,
            dynamic_acc_num,
            got_time_out,
            _ppg_data_out_alg.is_touched,
            *hr_out,
            1
        );

        float spo2_optimal = spo2_algorithm_get_spo2_value();
        ALG_LOG_RESULT("PAH831X_SPO2_TASK: HR = %.2f, SpO2 = %.2f\r\n", 
                 *hr_out, spo2_optimal);

        latest_spo2_value = (spo2_optimal > 0) ? (uint8_t)spo2_optimal : 0;
        latest_hr_value = (uint8_t)(*hr_grader_out);

        /* 历史数据保存策略 v2.0:
         *  - save_history=true (手动模式): 每次有效值都保存
         *  - save_history=false (自动模式): 由上层统一保存最终平均值
         */
        uint8_t valid_spo2 = 0;
        if (spo2_optimal > 0 && spo2_optimal <= 100) {
            valid_spo2 = (uint8_t)spo2_optimal;
        }
        if (valid_spo2 > 0 && save_history) {
            extern cy_rslt_t health_data_flash_add_spo2(uint8_t spo2_value);
            cy_rslt_t spo2_flash_result = health_data_flash_add_spo2(valid_spo2);
            LOG_PRINT("PAH831X_SPO2_TASK: Added SpO2=%d mode=%s result=%d\r\n",
                     valid_spo2, save_history ? "manual" : "auto", spo2_flash_result);
        } else if (valid_spo2 > 0) {
            LOG_PRINT("PAH831X_SPO2_TASK: SpO2=%d calculated (auto mode, not saved yet)\r\n", valid_spo2);
        } else {
            LOG_PRINT("PAH831X_SPO2_TASK: Skipping save, valid_spo2=%d\r\n", valid_spo2);
        }

        clear_ppg_data_ready();
    }

    if((get_ppg_enable()) != (*ppg_work_status_local)) {
        shrd_algorithm_close();
        spo2_algorithm_close();
        *ppg_work_status_local = get_ppg_enable();
        LOG_PRINT("PAH831X_SPO2_TASK: PPG enable status changed, algorithms closed\r\n");
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_drv_start_spo2_task(void)
 *******************************************************************************
 * @brief       启动PPG血氧测量任务
 * @details     创建并启动PPG血氧测量任务，该任务使用血氧算法进行数据处理
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 *******************************************************************************/
cy_rslt_t pah831x_drv_start_spo2_task(void)
{
    BaseType_t result;

    LOG_PRINT("PAH831X_DRV: Starting PPG SPO2 measurement task\r\n");

    // 强制停止自动健康监测任务（如果有）
    auto_health_force_idle();

    /* 延时确保传感器硬件从 deinit 状态完全稳定后再重新初始化 */
    vTaskDelay(pdMS_TO_TICKS(200));

    // 检查任务句柄是否存在，如果是挂起状态且为相同模式则恢复，否则停止已有任务
    if (current_ppg_task_handle != NULL) {
        eTaskState task_state = eTaskGetState(current_ppg_task_handle);
        if (task_state == eSuspended && suspended_drv_ppg_mode == PPG_MODE_SPO2) {
            // SPO2任务被挂起，恢复SPO2任务
            vTaskResume(current_ppg_task_handle);
            LOG_PRINT("PAH831X_DRV: SPO2 measurement task resumed from suspended state\r\n");

            // 重新初始化PAH831X传感器和SPO2算法
            pah831x_sensor_init();
            #if defined(PPG_MODE_ONLY)
                pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_2, PAH831X_ECG_REG_SETTING_IDLE, 25, 40);
            #else
                pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_AUTO_MODE, PAH831X_PPG_REG_SETTING_2, PAH831X_ECG_REG_SETTING_IDLE, 25, 40);
            #endif
            hr_algorithm_close();
            shrd_algorithm_close();
            spo2_algorithm_close();

            /* 重置SPO2动态计时，确保resume后首次采集使用默认样本数 */
            s_last_spo2_process_tick = 0;

            current_drv_ppg_mode = PPG_MODE_SPO2;  // 更新当前模式

            return CY_RSLT_SUCCESS;
        } else {
            // 任务在运行或为其他模式，需要先停止
            pah831x_drv_stop_task();
            vTaskDelay(pdMS_TO_TICKS(50)); // 确保任务完全停止
        }
    }

    // 在启动SPO2任务之前，先关闭可能正在运行的其他算法
    hr_algorithm_close();

    // 创建SPO2任务
    result = xTaskCreate(
        pah831x_spo2_task_loop,        // SPO2任务函数
        "PAH831X_SPO2",                // 任务名称
        PAH831X_TASK_STACK_SIZE,       // 任务堆栈大小
        NULL,                          // 任务参数
        PAH831X_TASK_PRIORITY,         // 任务优先级
        &current_ppg_task_handle       // 任务句柄
    );

    if (pdPASS == result) {
        LOG_PRINT("PAH831X_DRV: SPO2 measurement task created successfully\r\n");
        current_drv_ppg_mode = PPG_MODE_SPO2;  // 更新当前模式
        return CY_RSLT_SUCCESS;
    } else {
        LOG_PRINT("PAH831X_DRV: Failed to create SPO2 measurement task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
}






/*******************************************************************************

 * Automatic health monitoring task

 *******************************************************************************/

static bool is_manual_ppg_task_running(void)

{

    if (current_ppg_task_handle == NULL) {

        return false;

    }

    eTaskState state = eTaskGetState(current_ppg_task_handle);

    return (state == eRunning || state == eReady || state == eBlocked);

}



static void auto_health_force_idle(void)

{

    if (auto_health_state == AUTO_HEALTH_STATE_HR_AUTO) {

        extern void health_data_flash_set_auto_mode(bool is_auto);
        extern void health_data_flash_discard_session(void);

        /* 先关闭auto标志，使 discard_session() 不受 g_is_auto_session 拦截 */
        health_data_flash_set_auto_mode(false);

        /* 从样本缓冲区按 PDF 规则筛选并计算平均值 */
        taskENTER_CRITICAL();
        uint8_t avg = calc_final_avg(s_auto_hr_samples, s_auto_hr_sample_count);
        uint8_t quality = determine_auto_hr_quality();
        taskEXIT_CRITICAL();
        commit_auto_hr_result(avg, quality);

        health_data_flash_discard_session();

        pah_sensor_stop();

        hr_algorithm_close();

        auto_health_state = AUTO_HEALTH_STATE_IDLE;

        auto_hr_idle_counter = 0;

        auto_hr_measure_counter = 0;

        /* 清空样本缓冲区 */
        taskENTER_CRITICAL();
        s_auto_hr_sample_count = 0;
        s_tl3_count = 0;
        s_tl2_count = 0;
        s_tl1_count = 0;
        memset(s_auto_hr_samples, 0, sizeof(s_auto_hr_samples));
        s_last_auto_hr_min = 255;
        s_last_auto_hr_max = 0;
        taskEXIT_CRITICAL();

        printf("AUTO_HEALTH: Force exit HR auto mode\r\n");

    }
#if ENABLE_AUTO_SPO2_cm55
    else if (auto_health_state == AUTO_HEALTH_STATE_SPO2_AUTO) {

        extern cy_rslt_t health_data_flash_commit_auto_spo2(void);
        extern void health_data_flash_set_auto_mode(bool is_auto);

        health_data_flash_commit_auto_spo2();
        health_data_flash_set_auto_mode(false);

        pah_sensor_stop();

        shrd_algorithm_close();

        spo2_algorithm_close();

        auto_health_state = AUTO_HEALTH_STATE_IDLE;

        auto_spo2_idle_counter = 0;

        auto_spo2_measure_counter = 0;
        auto_spo2_avg_collecting = false;
        auto_spo2_avg_count = 0;
        auto_spo2_avg_countdown = 0;
        auto_spo2_wait_timeout = 0;

        printf("AUTO_HEALTH: Force exit SPO2 auto mode\r\n");

    }
#endif

}

/**
 * @brief 按最低 TL 要求计算筛选后样本的平均值
 * @param samples 样本数组
 * @param count 样本总数
 * @param min_tl_pdf 最低 TL 要求（PDF 语义）
 * @return 平均值，无有效样本返回 0
 * @note 同时更新 s_last_auto_hr_min 和 s_last_auto_hr_max
 */
static uint8_t calc_avg_by_min_tl(const auto_hr_sample_t *samples,
                                   uint8_t count, uint8_t min_tl_pdf)
{
    uint16_t sum = 0;
    uint8_t  valid_count = 0;
    uint8_t  min_hr = 255;
    uint8_t  max_hr = 0;

    for (uint8_t i = 0; i < count; i++) {
        if (samples[i].tl_pdf >= min_tl_pdf) {
            sum += samples[i].hr;
            valid_count++;
            if (samples[i].hr < min_hr) min_hr = samples[i].hr;
            if (samples[i].hr > max_hr) max_hr = samples[i].hr;
        }
    }

    if (valid_count == 0) {
        s_last_auto_hr_min = 0;
        s_last_auto_hr_max = 0;
        return 0;
    }

    uint8_t avg = (uint8_t)((sum + valid_count / 2) / valid_count);

    s_last_auto_hr_min = min_hr;
    s_last_auto_hr_max = max_hr;

    return avg;
}

/**
 * @brief 60秒兜底：按最高可用 TL 等级计算平均值
 * @param samples 样本数组
 * @param count 样本总数
 * @return 平均值，无有效样本返回 0
 * @note 优先级：TL=3 → TL≥2 → TL≥1
 */
static uint8_t calc_final_avg(const auto_hr_sample_t *samples, uint8_t count)
{
    if (s_tl3_count >= 1) {
        return calc_avg_by_min_tl(samples, count, 3);
    }
    if ((s_tl3_count + s_tl2_count) >= 1) {
        return calc_avg_by_min_tl(samples, count, 2);
    }
    if ((s_tl3_count + s_tl2_count + s_tl1_count) >= 1) {
        return calc_avg_by_min_tl(samples, count, 1);
    }
    return 0;
}

/**
 * @brief 根据 TL 计数确定输出质量等级
 * @return 质量等级（3=高信任, 2=降级, 1=低信任, 0=无效）
 */
static uint8_t determine_auto_hr_quality(void)
{
    if (s_tl3_count >= 9) return 3;
    if (s_tl3_count + s_tl2_count >= 21) return 2;
    if (s_tl3_count + s_tl2_count + s_tl1_count >= 1) return 1;
    return 0;
}

/**
 * @brief 提交自动心率结果（绕过 hr_session 累加器）
 * @param avg_hr 平均心率值
 * @param quality_level 质量等级（3=高信任, 2=降级, 1=低信任, 0=无效）
 */
static void commit_auto_hr_result(uint8_t avg_hr, uint8_t quality_level)
{
    if (avg_hr == 0 || s_last_auto_hr_min == 255) {
        printf("AUTO_HEALTH: Auto HR no valid samples, skip save\r\n");
        return;
    }

    cy_rslt_t result = health_data_flash_save_auto_hr_with_ts(avg_hr, s_last_auto_hr_min, s_last_auto_hr_max,
                                                               s_auto_hr_start_utc, s_auto_hr_ts_source);

    printf("AUTO_HEALTH: Auto HR saved: avg=%d min=%d max=%d quality=%d result=%lu\r\n",
           avg_hr, s_last_auto_hr_min, s_last_auto_hr_max, quality_level, (unsigned long)result);
}



static void auto_health_enter_hr(void)

{

    pah831x_sensor_init();

    #if defined(PPG_MODE_ONLY)

    pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_1, PAH831X_ECG_REG_SETTING_IDLE, 20, 50);

    #else

    pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_AUTO_MODE, PAH831X_PPG_REG_SETTING_1, PAH831X_ECG_REG_SETTING_IDLE, 20, 50);

    #endif

    hr_algorithm_init();

    auto_health_state = AUTO_HEALTH_STATE_HR_AUTO;

    auto_hr_measure_counter = 0;
    auto_hr_no_touch_counter = 0;
    auto_hr_startup_grace_counter = 2;   /* 启动后前2秒给PPG初始化留宽限期 */

    /* 重置计时基准，确保自动HR模式从零开始计时 */
    s_last_hr_process_tick = 0;
    s_auto_hr_last_wake_time = xTaskGetTickCount();

    /* 新增：清零样本缓冲区和 TL 计数器 */
    s_auto_hr_sample_count = 0;
    s_tl3_count = 0;
    s_tl2_count = 0;
    s_tl1_count = 0;
    memset(s_auto_hr_samples, 0, sizeof(s_auto_hr_samples));
    s_last_auto_hr_min = 255;
    s_last_auto_hr_max = 0;

    /* 新增：记录测量开始时间戳 */
    s_auto_hr_start_utc = get_current_utc_sec_with_source(&s_auto_hr_ts_source);

    extern void health_data_flash_set_auto_mode(bool is_auto);
    health_data_flash_set_auto_mode(true);

    printf("AUTO_HEALTH: Enter HR auto mode, utc=%lu, ts_source=%d\r\n",
           (unsigned long)s_auto_hr_start_utc, s_auto_hr_ts_source);

}



static void auto_health_exit_hr(void)

{

    extern void health_data_flash_set_auto_mode(bool is_auto);
    extern void health_data_flash_discard_session(void);

    /* 先关闭auto标志，使 discard_session() 不受 g_is_auto_session 拦截 */
    health_data_flash_set_auto_mode(false);

    if (auto_health_paused) {
        /* 因 pause 退出：HR_AUTO 数据保存/丢弃已在 pause_auto_health() 中处理，
           此处 discard_session() 仅清零内存中的 session 结构体，防止泄漏到下一次测量 */
        health_data_flash_discard_session();
        printf("AUTO_HEALTH: HR auto mode interrupted by pause, session discarded\r\n");
    } else {
        /* 从样本缓冲区按 PDF 规则筛选并计算平均值 */
        if (s_auto_hr_sample_count > 0) {
            taskENTER_CRITICAL();
            uint8_t avg = calc_final_avg(s_auto_hr_samples, s_auto_hr_sample_count);
            uint8_t quality = determine_auto_hr_quality();
            taskEXIT_CRITICAL();
            commit_auto_hr_result(avg, quality);
        }
        /* 同时清空旧的 hr_session，避免数据泄漏到下一次测量 */
        health_data_flash_discard_session();
    }

    pah_sensor_stop();

    hr_algorithm_close();

    auto_health_state = AUTO_HEALTH_STATE_IDLE;

    auto_hr_idle_counter = 0;

    auto_hr_measure_counter = 0;
    auto_hr_no_touch_counter = 0;

    /* 清空样本缓冲区 */
    taskENTER_CRITICAL();
    s_auto_hr_sample_count = 0;
    s_tl3_count = 0;
    s_tl2_count = 0;
    s_tl1_count = 0;
    memset(s_auto_hr_samples, 0, sizeof(s_auto_hr_samples));
    s_last_auto_hr_min = 255;
    s_last_auto_hr_max = 0;
    taskEXIT_CRITICAL();

    printf("AUTO_HEALTH: Exit HR auto mode\r\n");

}



#if ENABLE_AUTO_SPO2_cm55
static void auto_health_enter_spo2(void)

{

    pah831x_sensor_init();

    #if defined(PPG_MODE_ONLY)

    pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_ALWAYS_RUN, PAH831X_PPG_REG_SETTING_2, PAH831X_ECG_REG_SETTING_IDLE, 25, 40);

    #else

    pah831x_sensor_start(PAH831X_WORK_POLLING, PAH831X_INIT_AUTO_MODE, PAH831X_PPG_REG_SETTING_2, PAH831X_ECG_REG_SETTING_IDLE, 25, 40);

    #endif

    shrd_algorithm_close();

    spo2_algorithm_close();

    auto_health_state = AUTO_HEALTH_STATE_SPO2_AUTO;

    auto_spo2_measure_counter = 0;
    auto_spo2_no_touch_counter = 0;
    auto_spo2_startup_grace_counter = 2; /* 启动后前2秒给PPG初始化留宽限期 */
    auto_spo2_avg_collecting = false;
    auto_spo2_avg_count = 0;
    auto_spo2_avg_countdown = 0;
    auto_spo2_wait_timeout = AUTO_SPO2_TIMEOUT_S;
    memset(auto_spo2_avg_values, 0, sizeof(auto_spo2_avg_values));

    /* 重置计时基准，确保自动SPO2模式从零开始计时 */
    s_last_spo2_process_tick = 0;
    s_auto_spo2_last_wake_time = xTaskGetTickCount();

    extern void health_data_flash_set_auto_mode(bool is_auto);
    health_data_flash_set_auto_mode(true);

    printf("AUTO_HEALTH: Enter SPO2 auto mode\r\n");

}



static void auto_health_exit_spo2(void)
{
    extern void health_data_flash_set_auto_mode(bool is_auto);
    extern void health_data_flash_discard_session(void);

    /* 先关闭auto标志，使 discard_session() 不受 g_is_auto_session 拦截 */
    health_data_flash_set_auto_mode(false);

    if (auto_health_paused) {
        /* 因 pause 退出：SPO2_AUTO 场景暂未区分 pause 原因，此处丢弃当前 session 数据 */
        health_data_flash_discard_session();
        printf("AUTO_HEALTH: SPO2 auto mode interrupted by pause, session discarded\r\n");
    } else {
#if ENABLE_AUTO_SPO2_cm55
        extern cy_rslt_t health_data_flash_commit_auto_spo2(void);
        health_data_flash_commit_auto_spo2();
#endif
    }
    pah_sensor_stop();
    shrd_algorithm_close();
    spo2_algorithm_close();
    auto_health_state = AUTO_HEALTH_STATE_IDLE;
    auto_spo2_idle_counter = 0;
    auto_spo2_measure_counter = 0;
    auto_spo2_no_touch_counter = 0;
    auto_spo2_avg_collecting = false;
    auto_spo2_avg_count = 0;
    auto_spo2_avg_countdown = 0;
    auto_spo2_wait_timeout = 0;
    printf("AUTO_HEALTH: Exit SPO2 auto mode\r\n");
}
#endif



static void pah831x_auto_health_task_loop(void *pvParameters)
{
    uint8_t hr_out = 0;
    uint8_t hr_trust_level_out = 0;
    uint8_t got_time_out = 0;
    float hr_out_f = 0;
    float hr_grader_out = 0;
    uint8_t ppg_work_status_local = 0;
    (void)pvParameters;
    printf("AUTO_HEALTH: Auto health monitoring task started\r\n");
    auto_health_state = AUTO_HEALTH_STATE_IDLE;
    auto_hr_idle_counter = 0;
    auto_hr_measure_counter = 0;
#if ENABLE_AUTO_SPO2_cm55
    auto_spo2_idle_counter = 0;
    auto_spo2_measure_counter = 0;
#endif
    for (;;)
{
        if (auto_health_state == AUTO_HEALTH_STATE_IDLE)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));

            /* OTA 等场景暂停自动健康监测 */
            if (auto_health_paused) {
                continue;
            }

            if (is_manual_ppg_task_running()) {
                continue;
            }

            auto_hr_idle_counter++;
#if ENABLE_AUTO_SPO2_cm55
            auto_spo2_idle_counter++;
            if (auto_spo2_idle_counter >= AUTO_SPO2_INTERVAL_S) {
                auto_health_enter_spo2();
            } else
#endif
            if (auto_hr_idle_counter >= AUTO_HR_INTERVAL_S) {
                auto_health_enter_hr();
            }

        }

        else if (auto_health_state == AUTO_HEALTH_STATE_HR_AUTO)
        {

            /* OTA 等场景暂停，优雅退出当前测量 */
            if (auto_health_paused) {
                printf("AUTO_HEALTH: Paused, exit HR auto mode\r\n");
                auto_health_exit_hr();
                continue;
            }

            if (is_manual_ppg_task_running()) {
                auto_health_exit_hr();
                continue;
            }

            hr_task_process_once(&hr_out, &hr_trust_level_out, &ppg_work_status_local, false);

            /* ===== 存储样本（过滤无效值）===== */
            taskENTER_CRITICAL();
            if (hr_out > 0 && hr_out <= 300 && s_auto_hr_sample_count < AUTO_HR_MAX_SAMPLES) {
                uint8_t idx = s_auto_hr_sample_count;
                s_auto_hr_samples[idx].hr = hr_out;
                s_auto_hr_samples[idx].tl_raw = hr_trust_level_out;
                s_auto_hr_samples[idx].tl_pdf = TL_RAW_TO_PDF(hr_trust_level_out);
                s_auto_hr_sample_count++;

                /* 分类计数 */
                if (s_auto_hr_samples[idx].tl_pdf == 3) s_tl3_count++;
                else if (s_auto_hr_samples[idx].tl_pdf == 2) s_tl2_count++;
                else if (s_auto_hr_samples[idx].tl_pdf == 1) s_tl1_count++;
            }
            taskEXIT_CRITICAL();

            /* ===== 阈值检查（提前结束）===== */
            if (s_tl3_count >= 9) {
                uint8_t avg = calc_avg_by_min_tl(s_auto_hr_samples, s_auto_hr_sample_count, 3);
                commit_auto_hr_result(avg, 3);
                s_auto_hr_sample_count = 0;  /* 防止 auto_health_exit_hr 重复提交 */
                auto_health_exit_hr();
                continue;
            }

            uint8_t tl2_plus_count = s_tl3_count + s_tl2_count;
            if (tl2_plus_count >= 21) {
                uint8_t avg = calc_avg_by_min_tl(s_auto_hr_samples, s_auto_hr_sample_count, 2);
                commit_auto_hr_result(avg, 2);
                s_auto_hr_sample_count = 0;  /* 防止 auto_health_exit_hr 重复提交 */
                auto_health_exit_hr();
                continue;
            }

            uint8_t touch_flag_hr = _ppg_data_out_alg.is_touched;
            uint16_t touch_value_hr = _ppg_data_out_alg.touch_value;
            printf("AUTO_HEALTH: HR loop touch_flag=%d, touch_value=%d, sec=%lu/%d, samples=%d, tl3=%d, tl2=%d, tl1=%d\r\n",
                      touch_flag_hr, touch_value_hr, (unsigned long)auto_hr_measure_counter, AUTO_HR_DURATION_S,
                      s_auto_hr_sample_count, s_tl3_count, s_tl2_count, s_tl1_count);

            /* 使用vTaskDelayUntil确保自动HR模式下process_once以精确1秒间隔执行 */
            vTaskDelayUntil(&s_auto_hr_last_wake_time, pdMS_TO_TICKS(PPG_PROCESS_PERIOD_MS));
            auto_hr_measure_counter++;

            /* 佩戴检测：用硬件touch_flag二值判断，连续N秒未检测到佩戴则提前退出 */
            if (touch_flag_hr != 1) {
                if (auto_hr_startup_grace_counter > 0) {
                    /* 启动宽限期内：PPG初始化需要时间，不累计touch lost */
                    auto_hr_startup_grace_counter--;
                    printf("AUTO_HEALTH: HR grace period, remaining=%ds, touch=%d, skip check\r\n",
                           auto_hr_startup_grace_counter, touch_flag_hr);
                } else {
                    auto_hr_no_touch_counter++;
                    printf("AUTO_HEALTH: HR no touch cnt=%d/%d\r\n",
                           auto_hr_no_touch_counter, AUTO_NO_TOUCH_EXIT_THRESHOLD_S);
                    if (auto_hr_no_touch_counter >= AUTO_NO_TOUCH_EXIT_THRESHOLD_S) {
                        printf("AUTO_HEALTH: No touch for %ds, early exit HR auto mode\r\n", AUTO_NO_TOUCH_EXIT_THRESHOLD_S);
                        auto_health_exit_hr();
                        continue;
                    }
                }
            } else {
                if (auto_hr_no_touch_counter > 0) {
                    printf("AUTO_HEALTH: HR touch restored, cnt reset\r\n");
                }
                auto_hr_no_touch_counter = 0;
            }

            if (auto_hr_measure_counter >= AUTO_HR_DURATION_S) {
                printf("AUTO_HEALTH: HR duration reached %ds, exit\r\n", AUTO_HR_DURATION_S);
                auto_health_exit_hr();
            }

        }

#if ENABLE_AUTO_SPO2_cm55
        else if (auto_health_state == AUTO_HEALTH_STATE_SPO2_AUTO)
        {

            /* OTA 等场景暂停，优雅退出当前测量 */
            if (auto_health_paused) {
                printf("AUTO_HEALTH: Paused, exit SPO2 auto mode\r\n");
                auto_health_exit_spo2();
                continue;
            }

            if (is_manual_ppg_task_running()) {
                auto_health_exit_spo2();
                continue;
            }

            /* 充电中若正在自动测血氧，立即退出 */
            if (core_data_exchange_cm33ns_is_charging()) {
                printf("AUTO_HEALTH: Charging detected, exit SPO2 auto mode\r\n");
                auto_health_exit_spo2();
                continue;
            }

            spo2_task_process_once(&got_time_out, &hr_out_f, &hr_grader_out, &ppg_work_status_local, false);
            uint8_t touch_flag_spo2 = _ppg_data_out_alg.is_touched;

            /* 使用vTaskDelayUntil确保自动SPO2模式下process_once以精确1秒间隔执行 */
            vTaskDelayUntil(&s_auto_spo2_last_wake_time, pdMS_TO_TICKS(PPG_PROCESS_PERIOD_MS));

            /* 佩戴检测：用硬件touch_flag二值判断，连续N秒未检测到佩戴则提前退出 */
            if (touch_flag_spo2 != 1) {
                if (auto_spo2_startup_grace_counter > 0) {
                    /* 启动宽限期内：PPG初始化需要时间，不累计touch lost */
                    auto_spo2_startup_grace_counter--;
                    printf("AUTO_HEALTH: SPO2 grace period, remaining=%ds, touch=%d, skip check\r\n",
                           auto_spo2_startup_grace_counter, touch_flag_spo2);
                } else {
                    auto_spo2_no_touch_counter++;
                    printf("AUTO_HEALTH: SPO2 no touch cnt=%d/%d\r\n",
                           auto_spo2_no_touch_counter, AUTO_NO_TOUCH_EXIT_THRESHOLD_S);
                    if (auto_spo2_no_touch_counter >= AUTO_NO_TOUCH_EXIT_THRESHOLD_S) {
                        printf("AUTO_HEALTH: No touch for %ds, early exit SPO2 auto mode\r\n", AUTO_NO_TOUCH_EXIT_THRESHOLD_S);
                        auto_health_exit_spo2();
                        continue;
                    }
                }
            } else {
                if (auto_spo2_no_touch_counter > 0) {
                    printf("AUTO_HEALTH: SPO2 touch restored, cnt reset\r\n");
                }
                auto_spo2_no_touch_counter = 0;
            }

            /* ===== 自动SPO2：等首值 + 倒计时收集 ===== */
            if (!auto_spo2_avg_collecting) {
                /* 等首值阶段 */
                if (latest_spo2_value > 0) {
                    /* 检测到首值，开始收集 */
                    auto_spo2_avg_collecting = true;
                    auto_spo2_avg_count = 0;
                    auto_spo2_avg_countdown = AUTO_SPO2_COLLECTION_S;
                    memset(auto_spo2_avg_values, 0, sizeof(auto_spo2_avg_values));
                    if (auto_spo2_avg_count < AUTO_SPO2_MAX_SAMPLES) {
                        auto_spo2_avg_values[auto_spo2_avg_count++] = latest_spo2_value;
                    }
                    printf("AUTO_HEALTH: First valid SpO2=%d, start %ds collection\r\n",
                           latest_spo2_value, AUTO_SPO2_COLLECTION_S);
                } else {
                    /* 首值未出，检查超时 */
                    if (auto_spo2_wait_timeout > 0) {
                        auto_spo2_wait_timeout--;
                    }
                    if (auto_spo2_wait_timeout == 0) {
                        printf("AUTO_HEALTH: SPO2 wait timeout (%ds), exit\r\n", AUTO_SPO2_TIMEOUT_S);
                        auto_health_exit_spo2();
                    } else {
                        printf("AUTO_HEALTH: SPO2 waiting for first value, timeout=%d\r\n", auto_spo2_wait_timeout);
                    }
                }
            } else {
                /* 收集阶段 */
                if (latest_spo2_value > 0 && auto_spo2_avg_count < AUTO_SPO2_MAX_SAMPLES) {
                    auto_spo2_avg_values[auto_spo2_avg_count++] = latest_spo2_value;
                }
                auto_spo2_avg_countdown--;
                printf("AUTO_HEALTH: SPO2 collecting[%d]=%d, countdown=%d\r\n",
                       auto_spo2_avg_count - 1, latest_spo2_value, auto_spo2_avg_countdown);

                if (auto_spo2_avg_countdown == 0) {
                    /* 收集结束，计算平均值并保存 */
                    uint32_t sum = 0;
                    uint8_t valid_count = 0;
                    for (int i = 0; i < auto_spo2_avg_count; i++) {
                        if (auto_spo2_avg_values[i] > 0) {
                            sum += auto_spo2_avg_values[i];
                            valid_count++;
                        }
                    }
                    uint8_t final_avg = 0;
                    if (valid_count > 0) {
                        final_avg = (uint8_t)((sum + valid_count / 2) / valid_count);
                    }
                    printf("AUTO_HEALTH: SPO2 %ds complete, avg=%d (samples=%d), saving final value\r\n",
                           AUTO_SPO2_COLLECTION_S, final_avg, valid_count);

                    if (final_avg > 0) {
#if ENABLE_AUTO_SPO2_cm55
                        extern cy_rslt_t health_data_flash_save_auto_spo2_direct(uint8_t spo2_value);
                        health_data_flash_save_auto_spo2_direct(final_avg);
#endif
                    }
                    auto_health_exit_spo2();
                }
            }

        }
#endif

    }

}



cy_rslt_t pah831x_drv_init_auto_health(void)
{
    if (auto_health_task_handle != NULL) {
        printf("AUTO_HEALTH: Already initialized\r\n");
        return CY_RSLT_SUCCESS;

    }

    BaseType_t result = xTaskCreate(
        pah831x_auto_health_task_loop,
        "PAH831X_AutoHealth",
        PAH831X_TASK_STACK_SIZE,
        NULL,
        PAH831X_TASK_PRIORITY - 1,
        &auto_health_task_handle
    );
    if (pdPASS == result) {
        printf("AUTO_HEALTH: Auto health monitoring task created successfully\r\n");
        return CY_RSLT_SUCCESS;

    } else {
        printf("AUTO_HEALTH: Failed to create auto health monitoring task\r\n");
        return CY_RSLT_TYPE_ERROR;

    }

}

/*******************************************************************************
 * @fn          void pah831x_drv_pause_auto_health(pause_reason_t reason)
 *******************************************************************************
 * @brief       暂停自动健康监测
 * @details     通过 IPC 由 CM55 调用，OTA 或充电场景下暂停自动心率/血氧后台测量
 *              若当前正在测量中，按场景决定保存或丢弃 HR_AUTO 数据后优雅退出
 * @param[in]   reason  暂停原因（OTA 无条件保存；充电时 TL2+ ≥ 21 才保存）
 *******************************************************************************/
void pah831x_drv_pause_auto_health(pause_reason_t reason)
{
    extern void health_data_flash_discard_session(void);

    taskENTER_CRITICAL();
    if (auto_health_paused) {
        taskEXIT_CRITICAL();
        printf("AUTO_HEALTH: Already paused, ignore\r\n");
        return;
    }
    auto_health_paused = true;
    taskEXIT_CRITICAL();

    /* 按场景处理 HR_AUTO 数据 */
    if (auto_health_state == AUTO_HEALTH_STATE_HR_AUTO) {
        if (reason == PAUSE_REASON_CHARGING) {
            uint8_t tl2_plus = s_tl3_count + s_tl2_count;
            if (tl2_plus >= 21 && s_auto_hr_sample_count > 0) {
                uint8_t avg = calc_final_avg(s_auto_hr_samples, s_auto_hr_sample_count);
                uint8_t quality = determine_auto_hr_quality();
                commit_auto_hr_result(avg, quality);
                printf("AUTO_HEALTH: Saved before charging pause, avg=%d quality=%d\r\n",
                       avg, quality);
            } else {
                /* 先关闭auto标志，使 discard_session() 能正常清空 session */
                extern void health_data_flash_set_auto_mode(bool is_auto);
                health_data_flash_set_auto_mode(false);
                health_data_flash_discard_session();
                printf("AUTO_HEALTH: Discarded before charging pause (tl2_plus=%d, samples=%d)\r\n",
                       tl2_plus, s_auto_hr_sample_count);
            }
        } else { /* PAUSE_REASON_OTA */
            if (s_auto_hr_sample_count > 0) {
                uint8_t avg = calc_final_avg(s_auto_hr_samples, s_auto_hr_sample_count);
                uint8_t quality = determine_auto_hr_quality();
                commit_auto_hr_result(avg, quality);
                printf("AUTO_HEALTH: Saved before OTA pause, avg=%d quality=%d\r\n",
                       avg, quality);
            } else {
                printf("AUTO_HEALTH: No samples to save before OTA pause\r\n");
            }
        }
    }

    /* 若当前正在测量中，强制优雅退出 */
    if (auto_health_state == AUTO_HEALTH_STATE_HR_AUTO) {
        auto_health_exit_hr();
    }
#if ENABLE_AUTO_SPO2_cm55
    else if (auto_health_state == AUTO_HEALTH_STATE_SPO2_AUTO) {
        auto_health_exit_spo2();
    }
#endif

    printf("AUTO_HEALTH: Paused (%s)\r\n",
           (reason == PAUSE_REASON_CHARGING) ? "charging" : "OTA");
}

/*******************************************************************************
 * @fn          void pah831x_drv_resume_auto_health(void)
 *******************************************************************************
 * @brief       恢复自动健康监测
 * @details     通过 IPC 由 CM55 调用，恢复自动心率/血氧后台测量
 *              恢复后计数器清零，按正常间隔重新计时
 *******************************************************************************/
void pah831x_drv_resume_auto_health(void)
{
    taskENTER_CRITICAL();
    if (!auto_health_paused) {
        taskEXIT_CRITICAL();
        printf("AUTO_HEALTH: Not paused, ignore\r\n");
        return;
    }
    auto_health_paused = false;
    taskEXIT_CRITICAL();
    auto_hr_idle_counter = 0;
#if ENABLE_AUTO_SPO2_cm55
    auto_spo2_idle_counter = 0;
#endif

    printf("AUTO_HEALTH: Resumed, counters reset\r\n");
}

/*******************************************************************************
 * @fn          bool pah831x_drv_is_auto_health_paused(void)
 *******************************************************************************
 * @brief       检查自动健康监测是否已暂停
 * @return      bool true=已暂停, false=正常运行
 *******************************************************************************/
bool pah831x_drv_is_auto_health_paused(void)
{
    return auto_health_paused;
}

