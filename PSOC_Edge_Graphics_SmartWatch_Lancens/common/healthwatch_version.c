/*******************************************************************************
* File Name        : healthwatch_version.c
* Author           : liangxiaohu
* Description      : HealthWatch项目版本信息和外设功能管理实现
*                    支持CM33(安全/非安全)和CM55内核
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2023-2025, HealthWatch Project
* SPDX-License-Identifier: Apache-2.0
*******************************************************************************/

#include "healthwatch_version.h"
#include <stdio.h>
#include <string.h>

/*******************************************************************************
* 外设信息映射表
*******************************************************************************/
static const peripheral_info_t peripheral_table[] = {
    {'D', "MIPI Display", "CO5300", FEATURE_DISPLAY_ENABLED, "Display UI interface and information"},
    {'L', "LDO Power", "TPS628438", FEATURE_LDO_ENABLED, "Power management chip"},
    {'T', "Touch Panel", "CST820", FEATURE_TOUCH_ENABLED, "Touch screen interaction"},
    {'K', "Button Keys", "SW1/SW2", FEATURE_BUTTON_ENABLED, "Physical button input with long-press"},
    {'H', "Heart Rate", "ALPS1A", FEATURE_HEART_RATE_ENABLED, "Heart rate monitoring sensor"},
    {'B', "Battery Gauge", "BQ27426", FEATURE_BATTERY_ENABLED, "Battery fuel gauge"},
    {'M', "Magnetometer", "MMC5603NJ", FEATURE_MAGNETOMETER_ENABLED, "3-axis magnetometer sensor"},
    {'I', "IMU 6-Axis", "LSM6DS3TR-C", FEATURE_IMU_ENABLED, "6-axis inertial measurement unit"}
};

/*******************************************************************************
* 内核信息映射表
*******************************************************************************/
static const core_info_t core_table[] = {
    {"CM33-S", CORE_CM33_SECURE_ENABLED, "ARM Cortex-M33 Secure Core"},
    {"CM33-NS", CORE_CM33_NONSECURE_ENABLED, "ARM Cortex-M33 Non-Secure Core"},
    {"CM55", CORE_CM55_ENABLED, "ARM Cortex-M55 AI/ML Core"}
};

/*******************************************************************************
* 项目版本历史日志
* 注意：每次发布新版本时，在这里添加新的日志记录；为了节省空间，需要定期屏蔽旧的日志，因为开机只打印最新的5个日志
*******************************************************************************/
static const version_log_t version_history[] = {
    // 版本格式: {major, minor, build, temp_version, "peripheral_codes", "date", "description", "developer", "test_status"}
    //{1, 0, 1, 0, "DL", "2025-09-14", "Initial version with CO5300 display driver integrated.", "Calvin", "PASS"},
    //{1, 0, 2, 0, "DL", "2025-09-23", "Created a rotating image slideshow effect.", "jiangshangqingfeng", "PASS"},
    //{1, 0, 3, 0, "DLT", "2025-09-24", "Added the CST820 driver and migrated the CM55 to the FreeRTOS framework.", "liangxiaohu", "PASS"},
    {1, 0, 4, 0, "DLTK", "2025-10-03", "Integrated button driver (SW1/SW2), power manager, and TPS628438 LDO. Added sleep/wake functionality.", "liangxiaohu", "IN_PROGRESS"},
    {1, 6, 0, 0, "DLTKBMI", "2025-11-15", "Add Battery charger,Magnetometer,IMU.", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 0, 0, "DLTKHBMI", "2025-12-12", "Add Hibernate,deepsleep mode，NEW LVGL UI", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 1, 0, "DLTKHBI", "2025-12-19", "Optimize the stability of heart rate testing", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 2, 0, "DLTKHBI", "2025-12-24", "Import GSensor data into PPG to participate in the calculation of heart rate and blood oxygen. Replace deep sleep mode with low-power mode, and the screen will wake up when touched.", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 0, "DLTKHBI", "2026-01-07", "bootloader normal version", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 1, "DLTKHBI", "2026-01-07", "wifi add power and band show", "Tina", "IN_PROGRESS"},
    {1, 7, 3, 2, "DLTKHBI", "2026-01-13", "Pilot Production Version for old hardware ", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 3, "DLTKHBI", "2026-01-13", "Pilot Production Version for new hardware ", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 4, "DLTKHBI", "2026-01-13", "modify button driver for new hardware ", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 5, "DLTKHBI", "2026-01-14", "Add the hardware shutdown function ", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 6, "DLTKHBI", "2026-01-19", "Add the BT ", "Tina", "IN_PROGRESS"},
    {1, 7, 3, 7, "DLTKHBI", "2026-01-21", "Add a new UI screen", "liangxiaohu", "IN_PROGRESS"},
    {1, 7, 3, 12,"DLTKHBI", "2026-01-21", "Add right-swiping operation on screen", "Breeze Ji", "IN_PROGRESS"},
    // 后续版本在这里添加...
    // {1, 0, 5, 0, "DLTKB", "2025-10-05", "新增BQ27426电量计支持", "张三", "PLANNED"},
};

#define PERIPHERAL_COUNT (sizeof(peripheral_table) / sizeof(peripheral_info_t))
#define CORE_COUNT (sizeof(core_table) / sizeof(core_info_t))
#define VERSION_HISTORY_COUNT (sizeof(version_history) / sizeof(version_log_t))

/*******************************************************************************
* 函数实现
*******************************************************************************/

/**
 * @brief 打印完整的HealthWatch项目信息
 */
void print_healthwatch_info(void)
{
    char version_str[VERSION_STRING_MAX_LEN] = {0};
    char peripheral_codes[16] = {0};
#if 0
    // 获取版本字符串
    get_version_string(version_str, sizeof(version_str));
    get_peripheral_codes(peripheral_codes, sizeof(peripheral_codes));

    printf("\r\n");
    printf("╔══════════════════════════════════════════════════════════════════════════════════════════╗\r\n");
    printf("║                           🏥 HealthWatch Smart Watch Project 🏥\r\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════════════════╣\r\n");
    printf("║ Project Name: %s\r\n", PROJECT_NAME);
    printf("║ Hardware Platform: %s\r\n", HARDWARE_PLATFORM);
    printf("║ Firmware Version: %s\r\n", version_str);
    printf("║ Peripheral Code: %-10s (%d peripherals enabled)\r\n",
           peripheral_codes, get_enabled_peripheral_count());
    printf("║ Debug Stage: %s\r\n", get_debug_stage_description());
    printf("║ Build Time: %s %s\r\n", __DATE__, __TIME__);
    printf("╠══════════════════════════════════════════════════════════════════════════════════════════╣\r\n");
    printf("║                                  🖥️ Core Configuration\r\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════════════════╣\r\n");

    // 打印内核配置
    for (int i = 0; i < CORE_COUNT; i++) {
        const core_info_t *core = &core_table[i];
        printf("║ %-8s : %s - %s\r\n",
               core->name,
               core->enabled ? "✓ Enabled" : "✗ Disabled",
               core->description);
    }

    printf("╠══════════════════════════════════════════════════════════════════════════════════════════╣\r\n");
    printf("║                                 📱 Peripheral Status\r\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════════════════╣\r\n");

    // 打印外设状态表
    for (int i = 0; i < PERIPHERAL_COUNT; i++) {
        const peripheral_info_t *p = &peripheral_table[i];
        const char* status_icon = p->enabled ? "✅" : "⭕";
        printf("║ [%c] %-15s %-12s %s %s\r\n",
               p->code, p->name, p->model, status_icon, p->enabled ? "Enabled" : "Disabled");
    }

    printf("╚══════════════════════════════════════════════════════════════════════════════════════════╝\r\n");
    printf("\r\n");
#else
    //简化版的版本信息
    get_version_string(version_str, sizeof(version_str));
    printf("╠═════════════════════════════════════╣\r\n");
    printf("Project Name: %s\r\n", PROJECT_NAME);
    printf("Hardware Platform: %s\r\n", HARDWARE_PLATFORM);
    printf("Firmware Version: %s\r\n", version_str);
    printf("Build Time: %s %s\r\n", __DATE__, __TIME__);
    printf("╠═════════════════════════════════════╣\r\n");
#endif
}

/**
 * @brief 获取完整版本字符串
 */
int get_version_string(char* buffer, int size)
{
    char peripheral_codes[16] = {0};
    get_peripheral_codes(peripheral_codes, sizeof(peripheral_codes));

    // 如果临时版本号为0，则不显示在版本字符串中，保持向后兼容
    if (FW_TEMP_VERSION == 0) {
        return snprintf(buffer, size, "%s-v%d.%d.%s-%s",
                       PROJECT_NAME,
                       FW_VERSION_MAJOR,
                       FW_VERSION_MINOR,
                       FW_BUILD_NUMBER,
                       peripheral_codes);
    } else {
        // 如果临时版本号大于0，则包含在版本字符串中
        return snprintf(buffer, size, "%s-v%d.%d.%d.%s-%s",
                       PROJECT_NAME,
                       FW_VERSION_MAJOR,
                       FW_VERSION_MINOR,
                       FW_BUILD_NUMBER,
                       FW_TEMP_VERSION,
                       peripheral_codes);
    }
}

static char version_str_cache[VERSION_STRING_MAX_LEN];

const char* get_version(void)
{
    get_version_string(version_str_cache, sizeof(version_str_cache));
    return version_str_cache;
}

/**
 * @brief 获取外设功能码字符串
 */
int get_peripheral_codes(char* buffer, int size)
{
    int pos = 0;

    for (int i = 0; i < PERIPHERAL_COUNT && pos < (size - 1); i++) {
        if (peripheral_table[i].enabled) {
            buffer[pos++] = peripheral_table[i].code;
        }
    }

    buffer[pos] = '\0';
    return pos;
}

/**
 * @brief 获取启用的外设数量
 */
int get_enabled_peripheral_count(void)
{
    int count = 0;
    for (int i = 0; i < PERIPHERAL_COUNT; i++) {
        if (peripheral_table[i].enabled) {
            count++;
        }
    }
    return count;
}

/**
 * @brief 检查特定外设是否启用
 */
int is_peripheral_enabled(char peripheral_code)
{
    for (int i = 0; i < PERIPHERAL_COUNT; i++) {
        if (peripheral_table[i].code == peripheral_code) {
            return peripheral_table[i].enabled;
        }
    }
    return 0; // 未找到对应外设
}

/**
 * @brief 打印外设列表
 */
void print_peripheral_list(void)
{
    printf("\r\n🔧 HealthWatch Peripheral Details:\r\n");
    printf("┌─────┬────────────────┬─────────────┬──────┬─────────────────────────\r\n");
    printf("│Code │ Peripheral     │ Chip Model  │Status│ Description\r\n");
    printf("├─────┼────────────────┼─────────────┼──────┼─────────────────────────\r\n");

    for (int i = 0; i < PERIPHERAL_COUNT; i++) {
        const peripheral_info_t *p = &peripheral_table[i];
        printf("│  %c  │ %-14s │ %-11s │ %s │ %s\r\n",
               p->code, p->name, p->model,
               p->enabled ? " ✅ " : " ⭕ ",
               p->description);
    }
    printf("└─────┴────────────────┴─────────────┴──────┴─────────────────────────\r\n");
}

/**
 * @brief 打印内核配置信息
 */
void print_core_info(void)
{
    printf("\r\n🧠 HealthWatch Core Configuration:\r\n");
    printf("┌─────────────┬──────┬──────────────────────────────\r\n");
    printf("│ Core Name   │Status│ Description\r\n");
    printf("├─────────────┼──────┼──────────────────────────────\r\n");

    for (int i = 0; i < CORE_COUNT; i++) {
        const core_info_t *core = &core_table[i];
        printf("│ %-11s │ %s │ %s\r\n",
               core->name,
               core->enabled ? " ✅ " : " ⭕ ",
               core->description);
    }
    printf("└─────────────┴──────┴──────────────────────────────\r\n");
}

/**
 * @brief 获取当前调试阶段描述
 */
const char* get_debug_stage_description(void)
{
    int enabled_count = get_enabled_peripheral_count();

    if (enabled_count == 0) {
        return "Initialization";
    } else if (enabled_count <= 2) {
        return "Basic Function Debug";
    } else if (enabled_count <= 4) {
        return "Core Function Integration";
    } else if (enabled_count <= 6) {
        return "Advanced Function Test";
    } else {
        return "Full Function Verification";
    }
}

/*******************************************************************************
* 项目日志相关函数实现
*******************************************************************************/

/**
 * @brief 打印项目版本日志
 */
void print_version_log(int show_all)
{
    int start_index = 0;
    int display_count = VERSION_HISTORY_COUNT;

    if (!show_all && VERSION_HISTORY_COUNT > 5) {
        start_index = VERSION_HISTORY_COUNT - 5;  // 只显示最近5个版本
        display_count = 5;
    }

    printf("\r\n");
    printf("╔══════════════════════════════════════════════════════════════════════════════════════════╗\r\n");
    printf("║                                📋 Project Version History                              ║\r\n");
    printf("╠══════════════════════════════════════════════════════════════════════════════════════════╣\r\n");

    for (int i = start_index; i < VERSION_HISTORY_COUNT; i++) {
        const version_log_t *log = &version_history[i];
        const char* status_icon;

        // 根据测试状态选择图标
        if (strcmp(log->test_status, "PASS") == 0) {
            status_icon = "✅";
        } else if (strcmp(log->test_status, "IN_PROGRESS") == 0) {
            status_icon = "🔄";
        } else if (strcmp(log->test_status, "PLANNED") == 0) {
            status_icon = "📋";
        } else {
            status_icon = "❌";
        }

        // 如果临时版本号大于0，则在版本字符串中显示
        if (log->temp_version > 0) {
            printf("║ %s v%d.%d.%d.%d-%s │ %s │ %s │ %s %s\r\n",
                   PROJECT_NAME,
                   log->major, log->minor, log->build, log->temp_version,
                   log->peripheral_codes,
                   log->date,
                   log->developer,
                   status_icon, log->test_status);
        } else {
            printf("║ %s v%d.%d.%d-%s │ %s │ %s │ %s %s\r\n",
                   PROJECT_NAME,
                   log->major, log->minor, log->build,
                   log->peripheral_codes,
                   log->date,
                   log->developer,
                   status_icon, log->test_status);
        }
        printf("║   📝 %s\r\n", log->description);

        if (i < VERSION_HISTORY_COUNT - 1) {
            printf("╠──────────────────────────────────────────────────────────────────────────────────────────╣\r\n");
        }
    }

    printf("╚══════════════════════════════════════════════════════════════════════════════════════════╝\r\n");
    printf("\r\n💡 Tip: Remember to update version history array in healthwatch_version.c when releasing new version\r\n");
}

/**
 * @brief 获取版本历史记录数量
 */
int get_version_log_count(void)
{
    return VERSION_HISTORY_COUNT;
}

/**
 * @brief 查找特定版本的日志 (主版本号、次版本号、构建号)
 * 注意：此函数不考虑临时版本号，用于查找主要版本
 */
const version_log_t* find_version_log(int major, int minor, int build)
{
    for (int i = 0; i < VERSION_HISTORY_COUNT; i++) {
        const version_log_t *log = &version_history[i];
        if (log->major == major && log->minor == minor && log->build == build) {
            return log;
        }
    }
    return NULL; // 未找到
}

/**
 * @brief 查找特定版本的日志 (包含临时版本号)
 * @param major 主版本号
 * @param minor 次版本号
 * @param build 构建号
 * @param temp_version 临时版本号
 * @return 版本日志指针，未找到返回NULL
 */
const version_log_t* find_version_log_with_temp(int major, int minor, int build, int temp_version)
{
    for (int i = 0; i < VERSION_HISTORY_COUNT; i++) {
        const version_log_t *log = &version_history[i];
        if (log->major == major && log->minor == minor && log->build == build && log->temp_version == temp_version) {
            return log;
        }
    }
    return NULL; // 未找到
}

/* [] END OF FILE */
