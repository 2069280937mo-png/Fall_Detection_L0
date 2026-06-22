/**
 * @file        ppg_alg_test_hrd.c
 * @brief       PPG HRD算法测试模块实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-16
 *
 * @details     提供统一的HRD算法测试实现，支持多版本库切换
 *              当前支持的版本：
 *              - V307009_11: hard float, 适用于 CM55
 *              - V307009_12: softfp, 适用于 CM33NS (当前默认)
 *
 * @note        测试代码基于原厂提供的 test_library_HRD_V307009.c 整合
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-16    liangxiaohu     1.0.0     初始创建 - 统一HRD测试接口
 * @endverbatim
 */

#include "ppg_alg_test_hrd.h"

/* 根据当前选择的版本包含对应的头文件 */
#if (PPG_ALG_HRD_CURRENT_VERSION == PPG_ALG_HRD_VERSION_307009_12)
    /* V307009_12 - softfp, CM33NS */
    #include "V307009_12/pxialg.h"
    #include "V307009_12/pah8151_testpattern_STATIC_HRD.h"
    #define PPG_ALG_HRD_VERSION_STRING "V307009_12 (softfp, CM33NS)"
#elif (PPG_ALG_HRD_CURRENT_VERSION == PPG_ALG_HRD_VERSION_307009_11)
    /* V307009_11 - hard float, CM55 */
    #include "V307009_11/pxialg.h"
    #include "V307009_11/pah8151_testpattern_STATIC_HRD.h"
    #define PPG_ALG_HRD_VERSION_STRING "V307009_11 (hard float, CM55)"
#else
    #error "Unsupported PPG_ALG_HRD_CURRENT_VERSION value"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* 包含统一的LOG管控系统 */
#include "log_control.h"

/* 为了使用LOG_PRINT宏 */
#include "pah831x_comm.h"

/* 测试输出使用 printf 确保可见 */
#include <stdio.h>

/*******************************************************************************
 * 本地类型定义
 ******************************************************************************/

#pragma pack(1)

/**
 * @brief HRD原始数据结构（13字节）
 */
typedef struct raw_data_13bytes_t
{
    uint8_t loss;           /**< 数据丢失标志 */
    uint32_t rawData;       /**< PPG原始数据 */
    uint8_t non_zero1;      /**< 非零填充1 */
    uint8_t non_zero2;      /**< 非零填充2 */
    uint8_t non_zero3;      /**< 非零填充3 */
    uint8_t frame_count;    /**< 帧计数 */
    uint8_t time;           /**< 时间戳 */
    uint8_t rsv;            /**< 保留 */
    uint8_t touch;          /**< 触摸标志 */
    uint8_t rsv2;           /**< 保留2 */
} sRaw_Data_13Bytes;

/**
 * @brief MEMS数据结构
 */
typedef struct {
    float MEMS_Data[3];     /**< X, Y, Z轴加速度数据 */
} ppg_mems_data_t;

#pragma pack()

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

static void* s_alg_buffer = NULL;           /**< 算法内存缓冲区 */
static bool s_initialized = false;          /**< 初始化标志 */
static float s_last_hr = 0.0f;              /**< 最后计算的心率 */
static float s_last_grade = 0.0f;           /**< 最后的信号质量 */

/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

static void test_log_print(const char* fmt, ...);

/*******************************************************************************
 * 函数定义
 ******************************************************************************/

/**
 * @brief 初始化HRD算法测试
 */
cy_rslt_t ppg_alg_test_hrd_init(void)
{
    if (s_initialized) {
        LOG_PRINT("[PPG_ALG_TEST_HRD] Already initialized\r\n");
        return CY_RSLT_SUCCESS;
    }

    LOG_PRINT("[PPG_ALG_TEST_HRD] Initializing HRD algorithm test (%s)\r\n", 
              PPG_ALG_HRD_VERSION_STRING);

    /* 查询算法所需内存大小 */
    uint32_t mem_size = PxiAlg_Query_Mem_Size();
    printf("[PPG_ALG_TEST_HRD] Algorithm memory size required: %lu bytes\r\n", mem_size);

    /* 分配内存 */
    s_alg_buffer = malloc(mem_size);
    if (NULL == s_alg_buffer) {
        printf("[PPG_ALG_TEST_HRD] ERROR: Failed to allocate memory (%lu bytes)\r\n", mem_size);
        return CY_RSLT_TYPE_ERROR;
    }

    /* 初始化算法库 */
    uint8_t result = PxiAlg_Open_Mem(s_alg_buffer);
    if (result != 1) {
        printf("[PPG_ALG_TEST_HRD] ERROR: Failed to initialize algorithm library\r\n");
        free(s_alg_buffer);
        s_alg_buffer = NULL;
        return CY_RSLT_TYPE_ERROR;
    }

    /* 配置算法参数 */
    PxiAlg_SetQualityThreshold(0.35f);
    PxiAlg_SetHRSmoothWeight(0.9f);
    PxiAlg_SetProcWindow(5.0f, 5.0f);
    PxiAlg_SetTimeoutLength(30.0f);
    PxiAlg_SetSkipSampleNum(10);
    PxiAlg_SetMemsScaleBase(1, 0);  /* MEMS 2/4/8/16G : 0/1/2/3 */
    PxiAlg_SetForceOutputLink(10, 90, 60, 1, 0.9f);
    PxiAlg_SetNormalOutput(200, 40, 1);
    PxiAlg_SetForceRipple(3, 1);
    PxiAlg_SetPackage(0, 1);

    s_initialized = true;
    printf("[PPG_ALG_TEST_HRD] Initialization successful\r\n");
    
    return CY_RSLT_SUCCESS;
}

/**
 * @brief 运行HRD算法测试
 */
cy_rslt_t ppg_alg_test_hrd_run(void)
{
    if (!s_initialized) {
        LOG_PRINT("[PPG_ALG_TEST_HRD] ERROR: Not initialized, call ppg_alg_test_hrd_init() first\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    printf("[PPG_ALG_TEST_HRD] Starting HRD algorithm test...\r\n");

    /* 获取算法版本 */
    int32_t version = PxiAlg_Version();
    printf("[PPG_ALG_TEST_HRD] Algorithm Version: %ld\r\n", version);

    /* 计算测试数据大小 */
    #define array_size(arr) (sizeof(arr) / sizeof(arr[0]))
    int data_count = array_size(PAH8009_rawdata_HRD);
    printf("[PPG_ALG_TEST_HRD] Test data count: %d\r\n", data_count);
    printf("[PPG_ALG_TEST_HRD] Starting to process test data...\r\n");

    /* 准备数据结构 */
    sRaw_Data_13Bytes hr_data;
    ppg_mems_data_t ppg_mems_data_alg;
    float hr = 0.0f;
    float hr_grader = 0.0f;
    int32_t ret;

    /* 主测试循环 */
    for (int i = 0; i < data_count; i++) {
        /* 清零数据结构 */
        memset(&hr_data, 0, sizeof(hr_data));

        /* 填充数据 */
        hr_data.loss        = 1;
        hr_data.rawData     = (uint32_t)PAH8009_rawdata_HRD[i][1];
        hr_data.non_zero1   = 1;
        hr_data.non_zero2   = 2;
        hr_data.non_zero3   = 3;
        hr_data.frame_count = frame_HRD[i];
        hr_data.time        = duration_HRD[i];
        hr_data.rsv         = 0;
        hr_data.touch       = touch_HRD[i] > 0 ? 0x80 : 0x00;
        hr_data.rsv2        = 0;

        /* 获取曝光时间 */
        int exposure_time = Expo_time[i][1];

        /* 填充MEMS数据 */
        ppg_mems_data_alg.MEMS_Data[0] = PAH8009_mems_HRD[i][0];
        ppg_mems_data_alg.MEMS_Data[1] = PAH8009_mems_HRD[i][1];
        ppg_mems_data_alg.MEMS_Data[2] = PAH8009_mems_HRD[i][2];

        /* 处理数据 */
        ret = PxiAlg_Process_Expo((uint8_t*)&hr_data, ppg_mems_data_alg.MEMS_Data, exposure_time);

        /* 获取结果 */
        PxiAlg_HrGet(&hr);
        PxiAlg_GetSigGrade(&hr_grader);

        /* 打印结果 - 每10个样本打印一次，避免输出过多 */
        if (i % 10 == 0) {
            printf("[PPG_ALG_TEST_HRD] Sample %d: HR=%.2f, Grade=%.2f\r\n", i, hr, hr_grader);
        }
        
        /* 每100个样本输出一次进度 */
        if (i % 100 == 99) {
            printf("[PPG_ALG_TEST_HRD] Progress: %d/%d (%.1f%%)\r\n", 
                      i + 1, data_count, (float)(i + 1) * 100.0f / data_count);
        }
    }

    /* 保存最终结果 */
    s_last_hr = hr;
    s_last_grade = hr_grader;

    printf("[PPG_ALG_TEST_HRD] Test completed!\r\n");
    printf("[PPG_ALG_TEST_HRD] Final HR: %.2f BPM, Signal Grade: %.2f\r\n", hr, hr_grader);

    return CY_RSLT_SUCCESS;
}

/**
 * @brief 反初始化HRD算法测试
 */
cy_rslt_t ppg_alg_test_hrd_deinit(void)
{
    if (!s_initialized) {
        LOG_PRINT("[PPG_ALG_TEST_HRD] Not initialized, nothing to deinit\r\n");
        return CY_RSLT_SUCCESS;
    }

    printf("[PPG_ALG_TEST_HRD] Deinitializing...\r\n");

    /* 关闭算法库 */
    PxiAlg_Close();

    /* 释放内存 */
    if (s_alg_buffer != NULL) {
        free(s_alg_buffer);
        s_alg_buffer = NULL;
    }

    s_initialized = false;
    s_last_hr = 0.0f;
    s_last_grade = 0.0f;

    printf("[PPG_ALG_TEST_HRD] Deinitialization successful\r\n");
    
    return CY_RSLT_SUCCESS;
}

/**
 * @brief 获取算法库版本号
 */
int32_t ppg_alg_test_hrd_get_version(void)
{
    if (!s_initialized) {
        return 0;
    }
    return PxiAlg_Version();
}

/**
 * @brief 获取算法库所需内存大小
 */
uint32_t ppg_alg_test_hrd_get_mem_size(void)
{
    return PxiAlg_Query_Mem_Size();
}

/**
 * @brief 检查是否已初始化
 */
bool ppg_alg_test_hrd_is_initialized(void)
{
    return s_initialized;
}

/**
 * @brief 获取版本字符串
 */
const char* ppg_alg_test_hrd_get_version_string(void)
{
    return PPG_ALG_HRD_VERSION_STRING;
}
