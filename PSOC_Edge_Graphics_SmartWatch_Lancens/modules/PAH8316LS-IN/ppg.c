/**
 * @file        ppg.c
 * @brief       PPG（光电容积脉搏波）传感器模块主实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-11-04
 *
 * @details     提供PPG传感器（心率传感器）的初始化和数据采集接口
 * @note        该模块使用PAH831X传感器及PPG I2C总线与传感器通信
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-04    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 */

#include "ppg.h"
#include "pah831x_drv.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>

/* 包含算法库头文件 */
#include "pah_hrd_alg.h"
#include "pah_shrd_alg.h"
#include "pah_spo2_alg.h"
#include "pah_hrv_alg.h"
#include "pah_ppg_raw.h"

/* 算法库头文件 */
#include "pah8series_api_c.h"

/* PAH8151心率检测算法库头文件 */
#if (PPG_ALG_HRD_CURRENT_VERSION == PPG_ALG_HRD_VERSION_307009_12)
    #include "V307009_12/pxialg.h"
#elif (PPG_ALG_HRD_CURRENT_VERSION == PPG_ALG_HRD_VERSION_307009_11)
    #include "V307009_11/pxialg.h"
#endif

/* PPG配置头文件 */
#include "ppg_config.h"

/* 包含统一的LOG管控系统 */
#include "log_control_cm33ns.h"
#include "alg_log_control.h"

/* 为了使用LOG_PRINT宏 */
#include "pah831x_comm.h"

#undef LOG_PRINT
#define LOG_PRINT LOG_INFO_CM33NS

/* HRD测试库相关类型定义 */
#pragma pack(1)
typedef struct raw_data_13bytes_t
{
    uint8_t loss;
    uint32_t rawData;
    uint8_t non_zero1;
    uint8_t non_zero2;
    uint8_t non_zero3;
    uint8_t frame_count;
    uint8_t time;
    uint8_t rsv;
    uint8_t touch;
    uint8_t rsv2;
} sRaw_Data_13Bytes;

typedef struct {
    float                 MEMS_Data[3] ;
    //pah_800x_touch_data touch_data;
} ppg_mems_data_t;
#pragma pack()

/*******************************************************************************
 * 变量声明
 ******************************************************************************/

/* 模块初始化标志 */
static bool s_ppg_module_initialized = false;

/* PPG数据缓冲区 */
static pah831x_ppg_data_t s_ppg_last_data = {0};

/* 互斥锁 - 保护共享数据 */
//static SemaphoreHandle_t s_ppg_data_mutex = NULL;

/* HRD测试库相关宏定义 */
// #ifndef LOG_PRINT
// #define LOG_PRINT printf
// #endif
#if 0//test_library_HRD_v30x009这个暂时不测试了，屏蔽起来
/* HRD算法库变量 (支持 PAH8151 HRD V307009 算法) */
static void* s_pxi_alg_buffer = NULL;
static bool s_algorithm_initialized = false;
static float s_last_heart_rate = 0.0f;
static float s_signal_grade = 0.0f;

static SemaphoreHandle_t s_hrd_mutex = NULL;
#endif
/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

/*******************************************************************************
 * 函数定义
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t ppg_init(void)
 *******************************************************************************
 * @brief       PPG传感器模块初始化
 * @details     初始化PPG传感器模块，包括I2C通信和传感器配置
 *              同时初始化PAH8151 HRD V307009心率检测算法库 (hrd_alg/)
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        必须在I2C控制器初始化后调用
 * @see         ppg_deinit(), ppg_start_task()
 ******************************************************************************/
cy_rslt_t ppg_init(void)
{
    LOG_INFO_CM33NS("PPG: Initializing PPG sensor module with PAH8151 HRD V307009 algorithm\r\n");

    if (s_ppg_module_initialized)
    {
        LOG_INFO_CM33NS("PPG: Module already initialized\r\n");
        return CY_RSLT_SUCCESS;
    }
#if 0
    // 创建互斥锁
    s_ppg_data_mutex = xSemaphoreCreateMutex();
    if (NULL == s_ppg_data_mutex)
    {
        LOG_INFO_CM33NS("PPG: Failed to create PPG data mutex\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
#endif
#if 0
    // 创建HRD算法互斥锁 (支持 hrd_alg/ 目录下的PAH8151 HRD V307009算法)
    s_hrd_mutex = xSemaphoreCreateMutex();
    if (NULL == s_hrd_mutex)
    {
        LOG_INFO_CM33NS("PPG: Failed to create HRD algorithm mutex\r\n");
        vSemaphoreDelete(s_ppg_data_mutex);
        s_ppg_data_mutex = NULL;
        return CY_RSLT_TYPE_ERROR;
    }
#endif
    // 初始化PAH831X驱动
    cy_rslt_t result = pah831x_drv_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_INFO_CM33NS("PPG: Failed to initialize PAH831X driver: 0x%08lX\r\n", result);
        //vSemaphoreDelete(s_ppg_data_mutex);
        //s_ppg_data_mutex = NULL;
        //vSemaphoreDelete(s_hrd_mutex);
        //s_hrd_mutex = NULL;
        return result;
    }

    // 验证产品ID
#if 1
    uint16_t product_id = 0;
    result = pah831x_drv_verify_product_id(&product_id);
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_INFO_CM33NS("PPG: Failed to verify PAH831X product ID, may not present or not connected\r\n");
        // 不返回错误，继续初始化，以便在没有传感器的情况下系统仍可运行
    }
    else
    {
        LOG_INFO_CM33NS("PPG: PAH831X Product ID: 0x%04X\r\n", product_id);
        #if 0//读写寄存器测试20251127
        // 在成功读取产品ID后，运行寄存器测试
        LOG_INFO_CM33NS("PPG: Running register test after successful product ID verification...\r\n");
        cy_rslt_t test_result = ppg_register_test();
        if (test_result == CY_RSLT_SUCCESS) {
            LOG_INFO_CM33NS("PPG: Register test passed successfully\r\n");
        } else {
            LOG_INFO_CM33NS("PPG: Register test failed\r\n");
        }
        #endif
    }
    LOG_INFO_CM33NS("PPG: Product ID verification completed\r\n");
#else
    LOG_INFO_CM33NS("PPG: Skipping pah831x_drv_verify_product_id to prevent blocking on sensor-less systems\r\n");
#endif


#if 0
    // 初始化HRD算法库 (PAH8151 HRD V307009) - 支持 hrd_alg/ 目录中的算法
    uint32_t alg_mem_size = PxiAlg_Query_Mem_Size();
    LOG_INFO_CM33NS("PPG: HRD Algorithm memory size required: %lu bytes\r\n", alg_mem_size);

    s_pxi_alg_buffer = malloc(alg_mem_size);
    if (NULL == s_pxi_alg_buffer)
    {
        LOG_INFO_CM33NS("PPG: Failed to allocate HRD algorithm memory: %lu bytes\r\n", alg_mem_size);
        vSemaphoreDelete(s_ppg_data_mutex);
        s_ppg_data_mutex = NULL;
        vSemaphoreDelete(s_hrd_mutex);
        s_hrd_mutex = NULL;
        return CY_RSLT_TYPE_ERROR;
    }

    uint8_t alg_open_result = PxiAlg_Open_Mem(s_pxi_alg_buffer);
    if (alg_open_result != 1)
    {
        LOG_INFO_CM33NS("PPG: Failed to initialize HRD algorithm library\r\n");
        free(s_pxi_alg_buffer);
        s_pxi_alg_buffer = NULL;
        vSemaphoreDelete(s_ppg_data_mutex);
        s_ppg_data_mutex = NULL;
        vSemaphoreDelete(s_hrd_mutex);
        s_hrd_mutex = NULL;
        return CY_RSLT_TYPE_ERROR;
    }
#endif

#if 0//这段已经在test_library_HRD_v30x009里面进行初始化
    // 配置HRD算法参数 (支持 hrd_alg/ 目录中的PAH8151 HRD V307009算法)
    uint8_t alg_param_result = 0;

    alg_param_result = PxiAlg_SetQualityThreshold(0.35f);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm QualityThreshold parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm QualityThreshold parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetHRSmoothWeight(0.9f);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm HRSmoothWeight parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm HRSmoothWeight parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetProcWindow(5.0f, 5.0f);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm ProcWindow parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm ProcWindow parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetTimeoutLength(30.0f);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm TimeoutLength parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm TimeoutLength parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetSkipSampleNum(10);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm SkipSampleNum parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm SkipSampleNum parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetMemsScaleBase(1, 0);  // MEMS 2/4/8/16G : 0/1/2/3
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm MemsScaleBase parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm MemsScaleBase parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetForceOutputLink(10, 90, 60, 1, 0.9f);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm ForceOutputLink parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm ForceOutputLink parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetNormalOutput(200, 40, 1);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm NormalOutput parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm NormalOutput parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetForceRipple(3, 1);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm ForceRipple parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm ForceRipple parameter set successfully\r\n");
    }

    alg_param_result = PxiAlg_SetPackage(0, 1);
    if (!alg_param_result) {
        LOG_ERROR("PPG: Failed to set HRD algorithm Package parameter\r\n");
    } else {
        LOG_INFO("PPG: HRD algorithm Package parameter set successfully\r\n");
    }
#endif

#if 0//test_library_HRD_v30x009这个暂时不测试了，屏蔽起来
    s_algorithm_initialized = true;
    s_ppg_module_initialized = true;
    LOG_INFO("PPG: PPG sensor module with HRD algorithm initialized successfully\r\n");
#endif
    // 添加调试信息以跟踪系统行为
    LOG_INFO_CM33NS("PPG: About to return from ppg_init with success\r\n");
    s_ppg_module_initialized = true;
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t ppg_deinit(void)
 *******************************************************************************
 * @brief       PPG传感器模块反初始化
 * @details     释放PPG传感器模块占用的资源，包括PAH8151 HRD V307009算法库资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 复初始化成功
 *              - 其他值 : 复初始化失败
 * @see         ppg_init()
 ******************************************************************************/
cy_rslt_t ppg_deinit(void)
{
    LOG_INFO_CM33NS("PPG: Deinitializing PPG sensor module with PAH8151 HRD V307009 algorithm\r\n");

    if (!s_ppg_module_initialized)
    {
        LOG_INFO_CM33NS("PPG: Module not initialized, nothing to deinit\r\n");
        return CY_RSLT_SUCCESS;
    }
#if 0
    // 关闭HRD算法库 (支持 hrd_alg/ 目录中的PAH8151 HRD V307009算法)
    if (s_algorithm_initialized)
    {
        PxiAlg_Close();
        if (s_pxi_alg_buffer != NULL)
        {
            free(s_pxi_alg_buffer);
            s_pxi_alg_buffer = NULL;
        }
        s_algorithm_initialized = false;
    }
#endif
    // 反初始化驱动
    pah831x_drv_deinit();
#if 0
    // 删除互斥锁
    if (s_ppg_data_mutex != NULL)
    {
        vSemaphoreDelete(s_ppg_data_mutex);
        s_ppg_data_mutex = NULL;
    }
#endif
#if 0
    // 删除HRD算法互斥锁
    if (s_hrd_mutex != NULL)
    {
        vSemaphoreDelete(s_hrd_mutex);
        s_hrd_mutex = NULL;
    }
#endif
    s_ppg_module_initialized = false;
    LOG_INFO_CM33NS("PPG: PPG sensor module with HRD algorithm deinitialized successfully\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t ppg_start_task(void)
 *******************************************************************************
 * @brief       启动PPG数据采集任务
 * @details     创建并启动PPG数据采集任务，该任务会周期性读取PPG传感器数据
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该任务优先级为 PPG_TASK_PRIORITY
 * @see         PPG_TASK_PRIORITY, PPG_TASK_STACK_SIZE
 ******************************************************************************/
cy_rslt_t ppg_start_task(void)
{
    if (!s_ppg_module_initialized)
    {
        LOG_INFO_CM33NS("PPG: Module not initialized, call ppg_init() first\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    //LOG_INFO("PPG: Starting PPG data acquisition task\r\n");
    LOG_DEBUG_CM33NS("PPG: About to call pah831x_drv_start_task\r\n");

    cy_rslt_t result = pah831x_drv_start_task();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_INFO_CM33NS("PPG: Failed to start PPG data acquisition task: 0x%08lX\r\n", result);
        return result;
    }
    else
    {
        LOG_INFO_CM33NS("PPG: PPG data acquisition task created successfully\r\n");
    }

    // 启动PPG数据采集 (跳过传感器启动以避免阻塞问题)
    // 在传感器不存在的系统中，pah831x_drv_start()可能会导致阻塞
    //LOG_DEBUG("PPG: Skipping pah831x_drv_start() to prevent blocking on sensor-less systems\r\n");
    // 不调用 pah831x_drv_start()，因为这可能导致在传感器不存在时阻塞
    //LOG_INFO("PPG: PPG data acquisition task started successfully\r\n");

    // 添加调试信息以跟踪系统行为
    LOG_INFO_CM33NS("PPG: About to return from ppg_start_task with success\r\n");
    return CY_RSLT_SUCCESS;
}

#if 0
/*******************************************************************************
 * @fn          cy_rslt_t ppg_read_raw_data(uint32_t *red_data, uint32_t *ir_data)
 *******************************************************************************
 * @brief       读取PPG原始数据
 * @details     从PPG传感器读取红光和红外光的原始数据
 * @param[out]  red_data    红光通道数据
 * @param[out]  ir_data     红外光通道数据
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 读取成功
 *              - 其他值 : 读取失败
 * @note        此函数可由其他任务调用获取PPG数据
 ******************************************************************************/
cy_rslt_t ppg_read_raw_data(uint32_t *red_data, uint32_t *ir_data)
{
    if (!s_ppg_module_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    if ((NULL == red_data) || (NULL == ir_data))
    {
        return CY_RSLT_TYPE_ERROR;
    }

    pah831x_ppg_data_t data;

    // 读取最新的PPG数据
    cy_rslt_t result = pah831x_drv_read_data(&data);
    if (CY_RSLT_SUCCESS == result)
    {
        *red_data = data.red_data;
        *ir_data = data.ir_data;

        // 更新本地缓冲区
        if (s_ppg_data_mutex != NULL)
        {
            if (xSemaphoreTake(s_ppg_data_mutex, portMAX_DELAY) == pdTRUE)
            {
                s_ppg_last_data = data;
                xSemaphoreGive(s_ppg_data_mutex);
            }
        }

        return CY_RSLT_SUCCESS;
    }

    // 如果队列中没有数据，返回上次的数据（如果可用）
    if (s_ppg_data_mutex != NULL)
    {
        if (xSemaphoreTake(s_ppg_data_mutex, 0) == pdTRUE)  // 不阻塞获取
        {
            *red_data = s_ppg_last_data.red_data;
            *ir_data = s_ppg_last_data.ir_data;
            xSemaphoreGive(s_ppg_data_mutex);
            return CY_RSLT_SUCCESS; // 返回上次有效数据
        }
    }

    return CY_RSLT_TYPE_ERROR;
}
#endif

#if PPG_TASK_MODE_HRD_TEST
/*******************************************************************************
 * @fn          void test_library_HRD_v30x009(void)
 *******************************************************************************
 * @brief       运行原始的HRD V307009算法测试
 * @details     执行原始的test_library_HRD_v30x009测试，使用预定义数据验证算法库
 *              直接复制自 hrd_alg/test_library_HRD_V307009.c 并进行适配
 * @return      无
 ******************************************************************************/
cy_rslt_t test_library_HRD_v30x009(void)
{
    if (!s_ppg_module_initialized || !s_algorithm_initialized)
    {
        LOG_INFO_CM33NS("PPG: Module or algorithm not initialized\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
#if 1//本来是放在ppg_init里面的，王工建议移进来
    // 初始化HRD算法库 (PAH8151 HRD V307009) - 支持 hrd_alg/ 目录中的算法
    uint32_t alg_mem_size = PxiAlg_Query_Mem_Size();
    LOG_INFO_CM33NS("PPG: HRD Algorithm memory size required: %lu bytes\r\n", alg_mem_size);

    s_pxi_alg_buffer = malloc(alg_mem_size);
    if (NULL == s_pxi_alg_buffer)
    {
        LOG_INFO_CM33NS("PPG: Failed to allocate HRD algorithm memory: %lu bytes\r\n", alg_mem_size);
        vSemaphoreDelete(s_ppg_data_mutex);
        s_ppg_data_mutex = NULL;
        vSemaphoreDelete(s_hrd_mutex);
        s_hrd_mutex = NULL;
        return CY_RSLT_TYPE_ERROR;
    }

    uint8_t alg_open_result = PxiAlg_Open_Mem(s_pxi_alg_buffer);
    if (alg_open_result != 1)
    {
        LOG_INFO_CM33NS("PPG: Failed to initialize HRD algorithm library\r\n");
        free(s_pxi_alg_buffer);
        s_pxi_alg_buffer = NULL;
        vSemaphoreDelete(s_ppg_data_mutex);
        s_ppg_data_mutex = NULL;
        vSemaphoreDelete(s_hrd_mutex);
        s_hrd_mutex = NULL;
        return CY_RSLT_TYPE_ERROR;
    }
#endif
    // 检查算法互斥锁
    if (s_hrd_mutex != NULL)
    {
        if (xSemaphoreTake(s_hrd_mutex, portMAX_DELAY) == pdTRUE)
        {
            int i               = 0;
            int32_t version     = 0;

            static ppg_mems_data_t ppg_mems_data_alg;

            sRaw_Data_13Bytes hr_data;

            /// static  Hr
            version = PxiAlg_Version();
            LOG_INFO_CM33NS("PPG: HR_Version = %ld \r\n", version);

            uint32_t Query_Mem_Size = PxiAlg_Query_Mem_Size();
            LOG_INFO_CM33NS("PPG: HR_Mem_Size = %lu \r\n", Query_Mem_Size);

            // 设置算法参数（与原测试库中相同的参数）
            PxiAlg_SetQualityThreshold(0.35f);
            PxiAlg_SetHRSmoothWeight(0.9f);
            PxiAlg_SetProcWindow(5.0f, 5.0f);
            PxiAlg_SetTimeoutLength(30.0f);
             //PxiAlg_SetMemsScale(1);          //MEMS 2/4/8/16G : 0/1/2/3
            PxiAlg_SetSkipSampleNum(10);
            PxiAlg_SetMemsScaleBase(1, 0);  //MEMS 2/4/8/16G : 0/1/2/3
            PxiAlg_SetForceOutputLink(10, 90, 60, 1, 0.9f);
            PxiAlg_SetNormalOutput(200, 40, 1);
            PxiAlg_SetForceRipple(3, 1);
            //PxiAlg_SetForceOutput(30, 120, 45);
            //PxiAlg_SetForceOutputTime(10);
            PxiAlg_SetPackage(0, 1);

            #if (PPG_ALG_HRD_CURRENT_VERSION == PPG_ALG_HRD_VERSION_307009_12)
                #include "V307009_12/pah8151_testpattern_STATIC_HRD.h"
            #elif (PPG_ALG_HRD_CURRENT_VERSION == PPG_ALG_HRD_VERSION_307009_11)
                #include "V307009_11/pah8151_testpattern_STATIC_HRD.h"
            #endif
            #define array_size(arr) (sizeof(arr) / sizeof(arr[0]))
            int data_count = array_size(PAH8009_rawdata_HRD);
            LOG_INFO_CM33NS("PPG: ARRAY_SIZE = %d\n", data_count);
//******************************************************************

            float   hr         = 0.0f;

            float   hr_grader  = 0.0f;

//*******************************************************************

            for( i = 0 ; i < data_count ; i ++)
            {

                memset(&hr_data, 0, sizeof(hr_data));
                hr_data.loss        = 1;
                hr_data.rawData     = (uint32_t)PAH8009_rawdata_HRD[i][1] ;
                //PPG_VERBOSE("rawData = %d \n ", hr_data.rawData);
                hr_data.non_zero1   = 1;
                hr_data.non_zero2   = 2;
                hr_data.non_zero3   = 3;
                hr_data.frame_count = frame_HRD[i];
                //PPG_VERBOSE("frame_count = %d  ", hr_data.frame_count);
                hr_data.time        = duration_HRD[i];
                //PPG_VERBOSE("time = %d  ", hr_data.time);
                hr_data.rsv         = 0;
                hr_data.touch       = touch_HRD[i] > 0 ? 0x80 : 0x00;
                //PPG_VERBOSE("touch = %d  ", hr_data.touch);
                hr_data.rsv2        = 0;

                int exposure_time      = Expo_time[i][1];
                //PPG_VERBOSE("exposure_time = %d  \n",exposure_time);
                ppg_mems_data_alg.MEMS_Data[0]=PAH8009_mems_HRD[i][0];
                ppg_mems_data_alg.MEMS_Data[1]=PAH8009_mems_HRD[i][1];
                ppg_mems_data_alg.MEMS_Data[2]=PAH8009_mems_HRD[i][2];
                int32_t ret = PxiAlg_Process_Expo((uint8_t*)&hr_data, ppg_mems_data_alg.MEMS_Data, exposure_time);

                //PPG_VERBOSE("ret_HR %d  \n",ret);

                PxiAlg_HrGet(&hr);
                PxiAlg_GetSigGrade(&hr_grader);

                ALG_LOG_RESULT("PPG: hr = %f ,  hr_grade = %f  \n", hr,hr_grader);

                // 每处理几个数据点后稍微延迟，避免输出过快
                if (i % 50 == 49) {
                    vTaskDelay(pdMS_TO_TICKS(5));
                }
            }

            // 更新内部状态变量
            s_last_heart_rate = hr;
            s_signal_grade = hr_grader;

            // 释放互斥锁
            xSemaphoreGive(s_hrd_mutex);

            ALG_LOG_RESULT("PPG: HRD algorithm test completed. Final HR: %.2f, Grade: %.2f\r\n", hr, hr_grader);
            return CY_RSLT_SUCCESS;
        }
    }
    // 如果无法获取互斥锁
    LOG_PRINT("PPG: HRD algorithm test failed: Could not acquire mutex\r\n");
    return CY_RSLT_TYPE_ERROR;
}
#endif

#if PPG_TASK_MODE_HRD_TEST
/*******************************************************************************
 * @fn          void ppg_run_hrd_test(void)
 *******************************************************************************
 * @brief       运行PAH8151 HRD V307009算法测试（已屏蔽，使用test_library_HRD_v30x009替代）
 * @details     原来的测试函数，现已屏蔽，请使用test_library_HRD_v30x009函数
 * @return      无
 ******************************************************************************/
void ppg_run_hrd_test(void)
{
    LOG_PRINT("PPG: This function is now disabled. Use test_library_HRD_v30x009() instead.\r\n");
    cy_rslt_t result = test_library_HRD_v30x009(); // 调用新的函数并处理返回值
    if (result != CY_RSLT_SUCCESS) {
        LOG_PRINT("PPG: HRD algorithm test failed with error: 0x%08lX\r\n", result);
    } else {
        LOG_PRINT("PPG: HRD algorithm test completed successfully\r\n");
    }
}
#endif

#if 0
/*******************************************************************************
 * @fn          cy_rslt_t ppg_calculate_heart_rate(uint32_t *heart_rate)
 *******************************************************************************
 * @brief       计算心率
 * @details     基于PPG原始数据和MEMS数据计算心率值
 *              使用PAH8151 HRD V307009算法库 (hrd_alg/ 目录)
 * @param[out]  heart_rate  计算出的心率值（BPM）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 计算成功
 *              - 其他值 : 计算失败
 ******************************************************************************/
cy_rslt_t ppg_calculate_heart_rate(uint32_t *heart_rate)
{
    if (!s_ppg_module_initialized || !s_algorithm_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    if (NULL == heart_rate)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    // 获取当前PPG数据
    uint32_t red_data = 0, ir_data = 0;
    cy_rslt_t result = ppg_read_raw_data(&red_data, &ir_data);
    if (CY_RSLT_SUCCESS != result)
    {
        *heart_rate = 0;
        return result;
    }

    // 对于PAH8151 HRD V307009算法库，需要PPG数据和MEMS数据（加速度计数据）
    // 以下代码展示如何使用算法库，但需要真实的MEMS数据才能获得准确结果

    // 检查算法互斥锁
    if (s_hrd_mutex != NULL)
    {
        if (xSemaphoreTake(s_hrd_mutex, portMAX_DELAY) == pdTRUE)
        {
            // 准备HRD数据结构（模拟，实际应从传感器获取）
            // HRD数据格式：loss(1) + rawData(4) + non_zero1(1) + non_zero2(1) + non_zero3(1) + frame_count(1) + time(1) + rsv(1) + touch(1) + rsv2(1) = 13 bytes
            unsigned char hrd_data[13];
            hrd_data[0] = 1;  // loss
            hrd_data[1] = (red_data >> 0) & 0xFF;
            hrd_data[2] = (red_data >> 8) & 0xFF;
            hrd_data[3] = (red_data >> 16) & 0xFF;
            hrd_data[4] = (red_data >> 24) & 0xFF;
            hrd_data[5] = 1;  // non_zero1
            hrd_data[6] = 2;  // non_zero2
            hrd_data[7] = 3;  // non_zero3
            hrd_data[8] = 0;  // frame_count
            hrd_data[9] = 0;  // time
            hrd_data[10] = 0; // rsv
            hrd_data[11] = (ir_data > 8000) ? 0x80 : 0x00; // touch flag
            hrd_data[12] = 0; // rsv2

            // 模拟MEMS数据（X, Y, Z轴加速度，实际应从LSM6DS3TR-C获取）
            // 注意：这里使用模拟数据，实际应用中需要从六轴传感器获取真实数据
            float mems_data[3] = {0.0f, 0.0f, 0.0f};  // 模拟静止状态

            // 执行算法处理（使用PAH8151 HRD V307009算法库 - hrd_alg/目录）
            int32_t alg_result = PxiAlg_Process_Expo(hrd_data, mems_data, 100); // 100为模拟曝光时间

            // 获取心率结果
            float calculated_hr;
            PxiAlg_HrGet(&calculated_hr);
            s_last_heart_rate = calculated_hr;

            // 获取信号质量
            PxiAlg_GetSigGrade(&s_signal_grade);

            // 释放互斥锁
            xSemaphoreGive(s_hrd_mutex);

            LOG_DEBUG("PPG: Raw data - Red: %lu, IR: %lu\r\n", red_data, ir_data);
            LOG_DEBUG("PPG: HRD Algorithm result: %ld, Heart Rate: %.2f BPM, Signal Grade: %.2f\r\n",
                   alg_result, calculated_hr, s_signal_grade);

            *heart_rate = (uint32_t)calculated_hr;

            return CY_RSLT_SUCCESS;
        }
    }

    // 如果无法获取互斥锁，返回之前的计算结果
    if (s_hrd_mutex != NULL) {
        *heart_rate = (uint32_t)s_last_heart_rate;
    } else {
        *heart_rate = 0;
    }

    return CY_RSLT_SUCCESS;
}
#endif
#if 0
/*******************************************************************************
 * @fn          cy_rslt_t ppg_get_status_info(char *info_str, uint32_t max_len)
 *******************************************************************************
 * @brief       获取PPG传感器状态信息
 * @details     获取PAH831X传感器的状态信息字符串
 * @param[out]  info_str    状态信息字符串输出缓冲区
 * @param[in]   max_len     输出缓冲区最大长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 获取成功
 *              - 其他值 : 获取失败
 ******************************************************************************/
cy_rslt_t ppg_get_status_info(char *info_str, uint32_t max_len)
{
    if (!s_ppg_module_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    if ((NULL == info_str) || (max_len == 0))
    {
        return CY_RSLT_TYPE_ERROR;
    }

    pah831x_status_t status;
    cy_rslt_t result = pah831x_drv_get_status(&status);
    if (CY_RSLT_SUCCESS != result)
    {
        snprintf(info_str, max_len, "Failed to get status: error=0x%08lX", result);
        return result;
    }

    snprintf(info_str, max_len,
             "PPG Sensor Status - PID:0x%04X, Started:%s, Touch:%s, Value:%u, SampleRate:%.2fHz, Channels:%u",
             status.product_id,
             status.is_started ? "YES" : "NO",
             status.is_touch_detected ? "YES" : "NO",
             status.touch_value,
             status.ppg_sample_rate,
             status.ppg_channel_num);

    return CY_RSLT_SUCCESS;
}
#endif

#if 0
/*******************************************************************************
 * @fn          cy_rslt_t ppg_register_test(void)
 *******************************************************************************
 * @brief       PPG传感器寄存器读写测试
 * @details     测试PPG传感器寄存器的读写功能
 *              使用pah831x_comm.h中的接口实现burst read verification功能
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 测试成功
 *              - 其他值 : 测试失败
 ******************************************************************************/
cy_rslt_t ppg_register_test(void)
{
    LOG_INFO("PPG: Starting PPG sensor register read/write test\r\n");
#if 0
    // 获取平台接口指针
    pah_plat* plat = pah831x_get_plat_ptr();
    if (plat == NULL || plat->comm.write == NULL || plat->comm.read == NULL) {
        LOG_ERROR("PPG: Platform interface not available\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
#endif
    // 使用平台接口指针中的通信函数进行寄存器读写测试
    uint8_t test_data[4];    // 切换到Bank 0 - 写入寄存器0x7F值为0x00
    pah_ret write_ret = pah_comm_i2c_write(0x7F, (const uint8_t[]){0x00}, 1);
    if (write_ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PPG: Failed to switch to Bank 0\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    LOG_DEBUG("PPG: Switched to Bank 0\r\n");
    LOG_DEBUG("PPG: 11\r\n");
    // 写入测试数据到寄存器
    pah_comm_i2c_write(0x4A, (const uint8_t[]){0xAB}, 1);  // write 0xAB to register 0x4A
    LOG_DEBUG("PPG: 22\r\n");
        // 然后读取4个字节的数据
    // pah_ret read_ret = pah_comm_i2c_read(0x4A, test_data, 1); // 读取4个字节的数据到test_data
    // if (read_ret != PAH_RET_SUCCESS) {
    //     LOG_ERROR("PPG: Failed to read register data\r\n");
    //     return CY_RSLT_TYPE_ERROR;
    // }
    // LOG_DEBUG("PPG: Register burst read:0x%02X\r\n",test_data[0]);
    pah_comm_i2c_write(0x4B, (const uint8_t[]){0xCD}, 1);  // write 0xCD to register 0x4B
    LOG_DEBUG("PPG: 33\r\n");
    // read_ret = pah_comm_i2c_read(0x4B, test_data, 1); // 读取4个字节的数据到test_data
    // if (read_ret != PAH_RET_SUCCESS) {
    //     LOG_ERROR("PPG: Failed to read register data\r\n");
    //     return CY_RSLT_TYPE_ERROR;
    // }
    // LOG_DEBUG("PPG: Register burst read:0x%02X\r\n",test_data[0]);
    pah_comm_i2c_write(0x4C, (const uint8_t[]){0x89}, 1);  // write 0x89 to register 0x4C
    LOG_DEBUG("PPG: 44\r\n");
    // read_ret = pah_comm_i2c_read(0x4C, test_data, 1); // 读取4个字节的数据到test_data
    // if (read_ret != PAH_RET_SUCCESS) {
    //     LOG_ERROR("PPG: Failed to read register data\r\n");
    //     return CY_RSLT_TYPE_ERROR;
    // }
    // LOG_DEBUG("PPG: Register burst read:0x%02X\r\n",test_data[0]);
    pah_comm_i2c_write(0x4D, (const uint8_t[]){0x67}, 1);  // write 0x67 to register 0x4D
    LOG_DEBUG("PPG: 55\r\n");

    // read_ret = pah_comm_i2c_read(0x4D, test_data, 1); // 读取4个字节的数据到test_data
    // if (read_ret != PAH_RET_SUCCESS) {
    //     LOG_ERROR("PPG: Failed to read register data\r\n");
    //     return CY_RSLT_TYPE_ERROR;
    // }
    // LOG_DEBUG("PPG: Register burst read:0x%02X\r\n",test_data[0]);
    Cy_SysLib_Delay(10);
    LOG_DEBUG("PPG: Written test data to registers 0x4A-0x4D\r\n");
    //set_update_flag(plat);
    // 延时
    //pah_delay_ms(1);
    Cy_SysLib_Delay(10);
    LOG_DEBUG("PPG: pah_delay_ms(1);\r\n");

    // 读取4个连续寄存器的值 (从0x4A开始)
    // 按照原厂comm_read实现的模式：先写入寄存器地址，再读取数据
    // pah_ret write_ret_for_read = pah_comm_i2c_write(0x00, (const uint8_t[]){0x4A}, 1); // 设置读取起始寄存器地址为0x4A
    // if (write_ret_for_read != PAH_RET_SUCCESS) {
    //     LOG_ERROR("PPG: Failed to set register address for reading\r\n");
    //     return CY_RSLT_TYPE_ERROR;
    // }

    // 然后读取4个字节的数据
    pah_ret read_ret = pah_comm_i2c_read(0x4A, test_data, 4); // 读取4个字节的数据到test_data
    if (read_ret != PAH_RET_SUCCESS) {
        LOG_ERROR("PPG: Failed to read register data\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_DEBUG("PPG: Register burst read: 0x4A:0x%02X, 0x4B:0x%02X, 0x4C:0x%02X, 0x4D:0x%02X\r\n",
           test_data[0], test_data[1], test_data[2], test_data[3]);

    /* 检查读取的数据是否与写入的数据相同 */
    bool data_match = (test_data[0] == 0xAB) && (test_data[1] == 0xCD) &&
                      (test_data[2] == 0x89) && (test_data[3] == 0x67);

    if (data_match) {
        LOG_INFO("PPG: SUCCESS: Register read/write test passed - data matches\r\n");
        return CY_RSLT_SUCCESS;
    } else {
        LOG_ERROR("PPG: FAILED: Register read/write test - data mismatch\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
}
#endif
