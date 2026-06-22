/*******************************************************************************
* File Name        : healthwatch_version.h
* Author           : liangxiaohu
* Description      : HealthWatch项目版本信息和外设功能管理 (多核心共享)
*                    支持CM33(安全/非安全)和CM55内核
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2023-2025, HealthWatch Project
* SPDX-License-Identifier: Apache-2.0
*******************************************************************************/

#ifndef HEALTHWATCH_VERSION_H
#define HEALTHWATCH_VERSION_H

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
* 项目基本信息
*******************************************************************************/
#define PROJECT_NAME                "HealthWatch"
#define HARDWARE_PLATFORM           "Infineon PSoC Edge E84"

/*******************************************************************************
* 版本号定义 (所有内核共享)
*******************************************************************************/
#define FW_VERSION_MAJOR            1       // 主版本号
#define FW_VERSION_MINOR            7       // 次版本号
#define FW_BUILD_NUMBER             3       // 构建号(调试版本号)


#define FW_TEMP_VERSION             "33L0"       // 临时版本号(用于频繁调试版本)




/*******************************************************************************
* 外设功能开关 (1=启用, 0=禁用)
* 注意：根据当前调试进度调整这些开关
*******************************************************************************/
#define FEATURE_DISPLAY_ENABLED     1       // D: MIPI屏幕(CO5300)
#define FEATURE_LDO_ENABLED         1       // L: LDO电源(TPS628438)
#define FEATURE_TOUCH_ENABLED       1       // T: 触控(CST820)
#define FEATURE_BUTTON_ENABLED      1       // K: 按键(SW1/SW2) - 新增
#define FEATURE_HEART_RATE_ENABLED  1       // H: 心率(ALPS1A)
#define FEATURE_BATTERY_ENABLED     1       // B: 电量计(BQ27426)
#define FEATURE_MAGNETOMETER_ENABLED 1      // M: 地磁(MMC5603NJ)
#define FEATURE_IMU_ENABLED         1       // I: 六轴IMU(LSM6DS3TR-C)

/*******************************************************************************
* 内核配置信息
*******************************************************************************/
#define CORE_CM33_SECURE_ENABLED    1       // CM33安全核
#define CORE_CM33_NONSECURE_ENABLED 1       // CM33非安全核
#define CORE_CM55_ENABLED           1       // CM55核

/*******************************************************************************
* 外设标识码定义
*******************************************************************************/
#define PERIPHERAL_DISPLAY          'D'
#define PERIPHERAL_LDO              'L'
#define PERIPHERAL_TOUCH            'T'
#define PERIPHERAL_BUTTON           'K'     // K = Key/Button
#define PERIPHERAL_HEART_RATE       'H'
#define PERIPHERAL_BATTERY          'B'
#define PERIPHERAL_MAGNETOMETER     'M'
#define PERIPHERAL_IMU              'I'

/*******************************************************************************
* 计算启用的外设数量
*******************************************************************************/
#define ENABLED_PERIPHERAL_COUNT \
    (FEATURE_DISPLAY_ENABLED + \
     FEATURE_LDO_ENABLED + \
     FEATURE_TOUCH_ENABLED + \
     FEATURE_BUTTON_ENABLED + \
     FEATURE_HEART_RATE_ENABLED + \
     FEATURE_BATTERY_ENABLED + \
     FEATURE_MAGNETOMETER_ENABLED + \
     FEATURE_IMU_ENABLED)

/*******************************************************************************
* 版本字符串格式定义
*******************************************************************************/
#define VERSION_STRING_MAX_LEN      80      // 增加长度以支持临时版本号

/*******************************************************************************
* 外设信息结构体
*******************************************************************************/
typedef struct {
    char code;
    const char* name;
    const char* model;
    int enabled;
    const char* description;
} peripheral_info_t;

/*******************************************************************************
* 核心信息结构体
*******************************************************************************/
typedef struct {
    const char* name;
    int enabled;
    const char* description;
} core_info_t;

/*******************************************************************************
* 项目日志结构体
*******************************************************************************/
typedef struct {
    int major;                      // 主版本号
    int minor;                      // 次版本号
    int build;                      // 构建号
    char temp_version;               // 临时版本号
    const char* peripheral_codes;   // 外设代码 (如 "DT", "DTB")
    const char* date;              // 版本日期
    const char* description;        // 变更描述
    const char* developer;          // 开发者
    const char* test_status;        // 测试状态
} version_log_t;

/*******************************************************************************
* 函数声明
*******************************************************************************/

/**
 * @brief 打印完整的HealthWatch项目信息
 * 包括版本、外设状态、内核配置等
 */
void print_healthwatch_info(void);

/**
 * @brief 获取完整版本字符串
 * 格式: HealthWatch-v{major}.{minor}.{build}[.{temp_version}]-{peripheral_codes}
 *       当临时版本号大于0时，会包含临时版本号
 * @param buffer 输出缓冲区
 * @param size 缓冲区大小
 * @return 生成的字符串长度
 */
int get_version_string(char* buffer, int size);

/**
 * @brief 获取外设功能码字符串
 * @param buffer 输出缓冲区
 * @param size 缓冲区大小
 * @return 生成的字符串长度
 */
int get_peripheral_codes(char* buffer, int size);

/**
 * @brief 获取启用的外设数量
 * @return 启用的外设数量
 */
int get_enabled_peripheral_count(void);

/**
 * @brief 检查特定外设是否启用
 * @param peripheral_code 外设代码('D', 'L', 'T', 'K', 'H', 'B', 'M', 'I')
 * @return 1=启用, 0=禁用
 */
int is_peripheral_enabled(char peripheral_code);

/**
 * @brief 打印外设列表
 */
void print_peripheral_list(void);

/**
 * @brief 打印内核配置信息
 */
void print_core_info(void);

/**
 * @brief 获取当前调试阶段描述
 * @return 调试阶段描述字符串
 */
const char* get_debug_stage_description(void);

/**
 * @brief 打印项目版本日志
 * @param show_all 1=显示所有版本, 0=只显示最近5个版本
 */
void print_version_log(int show_all);

/**
 * @brief 获取版本历史记录数量
 * @return 版本历史记录的总数
 */
int get_version_log_count(void);

/**
 * @brief 查找特定版本的日志
 * @param major 主版本号
 * @param minor 次版本号
 * @param build 构建号
 * @return 版本日志指针，未找到返回NULL
 */
const version_log_t* find_version_log(int major, int minor, int build);

/**
 * @brief 查找特定版本的日志 (包含临时版本号)
 * @param major 主版本号
 * @param minor 次版本号
 * @param build 构建号
 * @param temp_version 临时版本号
 * @return 版本日志指针，未找到返回NULL
 */
const version_log_t* find_version_log_with_temp(int major, int minor, int build, int temp_version);

const char* get_version(void);
#ifdef __cplusplus
}
#endif

#endif /* HEALTHWATCH_VERSION_H */

/* [] END OF FILE */
