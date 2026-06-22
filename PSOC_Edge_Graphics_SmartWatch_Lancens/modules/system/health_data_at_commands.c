/*******************************************************************************
 * @file        health_data_at_commands.c
 * @brief       健康数据AT指令实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-04-24
 *
 * @details     实现健康数据查询AT指令：
 *              - AT+HEALTHSRAM  : 打印SRAM中所有健康数据
 *              - AT+HEALTHFLASH : 打印Flash中所有健康数据
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "health_data_at_commands.h"
#include "at_core.h"
#include "sram_manager.h"
#include "user_data_storage.h"
#include "health_data_flash_types.h"
#include "history_data_shared.h"
#include "step_history_shared.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/*******************************************************************************
 * 本地辅助函数
 ******************************************************************************/

/**
 * @brief 将UTC时间戳转换为可读字符串
 */
static void utc_to_str(uint32_t utc_sec, char *buf, size_t buf_size)
{
    if (utc_sec == 0) {
        snprintf(buf, buf_size, "1970-01-01 00:00:00");
        return;
    }
    time_t t = (time_t)utc_sec;
    struct tm tm_buf;
    struct tm *tm_info = gmtime_r(&t, &tm_buf);
    if (tm_info) {
        strftime(buf, buf_size, "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        snprintf(buf, buf_size, "invalid");
    }
}

/*******************************************************************************
 * SRAM 数据打印
 ******************************************************************************/

static void print_sram_single_history(void)
{
    history_shared_memory_t *single = (history_shared_memory_t *)sram_manager_get_history_data_addr();

    printf("\r\n========== SRAM Single History ==========\r\n");
    if (!history_data_is_valid(single)) {
        printf("  [Invalid] magic=0x%04X version=0x%04X\r\n",
               single ? single->header.magic : 0,
               single ? single->header.version : 0);
        return;
    }

    printf("  Header: magic=0x%04X version=0x%04X hr_count=%u spo2_count=%u\r\n",
           single->header.magic, single->header.version,
           single->header.hr_entry_count, single->header.spo2_entry_count);

    char time_str[32];
    uint8_t hr_count = single->header.hr_entry_count;
    if (hr_count > HISTORY_SRAM_HR_ENTRIES) hr_count = HISTORY_SRAM_HR_ENTRIES;
    for (int i = 0; i < hr_count; i++) {
        utc_to_str(single->hr_entries[i].utc_sec, time_str, sizeof(time_str));
        printf("  HR[%02d]: utc=%lu (%s) avg=%u min=%u max=%u\r\n",
               i, (unsigned long)single->hr_entries[i].utc_sec, time_str,
               single->hr_entries[i].avg_hr,
               single->hr_entries[i].min_hr,
               single->hr_entries[i].max_hr);
    }

    uint8_t spo2_count = single->header.spo2_entry_count;
    if (spo2_count > HISTORY_SRAM_SPO2_ENTRIES) spo2_count = HISTORY_SRAM_SPO2_ENTRIES;
    for (int i = 0; i < spo2_count; i++) {
        utc_to_str(single->spo2_entries[i].utc_sec, time_str, sizeof(time_str));
        printf("  SpO2[%02d]: utc=%lu (%s) value=%u\r\n",
               i, (unsigned long)single->spo2_entries[i].utc_sec, time_str,
               single->spo2_entries[i].spo2_value);
    }
}

static void print_sram_auto_monitor(void)
{
    auto_monitor_shared_memory_t *auto_mon = (auto_monitor_shared_memory_t *)sram_manager_get_auto_monitor_addr();

    printf("\r\n========== SRAM Auto Monitor ==========\r\n");
    if (!auto_monitor_data_is_valid(auto_mon)) {
        printf("  [Invalid] magic=0x%04X version=0x%04X\r\n",
               auto_mon ? auto_mon->header.magic : 0,
               auto_mon ? auto_mon->header.version : 0);
        return;
    }

    printf("  Header: magic=0x%04X version=0x%04X\r\n",
           auto_mon->header.magic, auto_mon->header.version);
    printf("  HR: count=%u current_idx=%u\r\n",
           auto_mon->header.hr_entry_count, auto_mon->header.hr_current_idx);

    /* Auto HR 打印 —— 始终执行，不受 Auto SpO2 开关影响 */
    char time_str[32];
    uint16_t hr_count = auto_mon->header.hr_entry_count;
    if (hr_count > AUTO_HR_MAX_ENTRIES) hr_count = AUTO_HR_MAX_ENTRIES;
    int16_t hr_start = (int16_t)auto_mon->header.hr_current_idx - (int16_t)hr_count;
    if (hr_start < 0) hr_start += AUTO_HR_MAX_ENTRIES;
    for (int i = 0; i < hr_count; i++) {
        uint16_t idx = (hr_start + i) % AUTO_HR_MAX_ENTRIES;
        utc_to_str(auto_mon->hr_entries[idx].utc_sec, time_str, sizeof(time_str));
        printf("  AutoHR[%04d]: utc=%lu (%s) avg=%u min=%u max=%u\r\n",
               i, (unsigned long)auto_mon->hr_entries[idx].utc_sec, time_str,
               auto_mon->hr_entries[idx].avg_hr,
               auto_mon->hr_entries[idx].min_hr,
               auto_mon->hr_entries[idx].max_hr);
    }

#if ENABLE_AUTO_SPO2_cm55
    printf("  SpO2: count=%u current_idx=%u\r\n",
           auto_mon->header.spo2_entry_count, auto_mon->header.spo2_current_idx);

    uint16_t spo2_count = auto_mon->header.spo2_entry_count;
    if (spo2_count > AUTO_SPO2_MAX_ENTRIES) spo2_count = AUTO_SPO2_MAX_ENTRIES;
    int16_t spo2_start = (int16_t)auto_mon->header.spo2_current_idx - (int16_t)spo2_count;
    if (spo2_start < 0) spo2_start += AUTO_SPO2_MAX_ENTRIES;
    for (int i = 0; i < spo2_count; i++) {
        uint16_t idx = (spo2_start + i) % AUTO_SPO2_MAX_ENTRIES;
        utc_to_str(auto_mon->spo2_entries[idx].utc_sec, time_str, sizeof(time_str));
        printf("  AutoSpO2[%03d]: utc=%lu (%s) value=%u\r\n",
               i, (unsigned long)auto_mon->spo2_entries[idx].utc_sec, time_str,
               auto_mon->spo2_entries[idx].spo2_value);
    }
#else
    printf("  SpO2: [DISABLED by config]\r\n");
#endif
}

static void print_sram_step_history(void)
{
    step_history_sram_t *step = (step_history_sram_t *)sram_manager_get_step_history_addr();

    printf("\r\n========== SRAM Step History ==========\r\n");
    if (!step_history_is_valid(step)) {
        printf("  [Invalid] magic=0x%04X version=0x%04X\r\n",
               step ? step->header.magic : 0,
               step ? step->header.version : 0);
        return;
    }

    printf("  Header: magic=0x%04X version=0x%04X current_hour=%u entry_count=%u\r\n",
           step->header.magic, step->header.version,
           step->header.current_hour, step->header.entry_count);

    uint16_t step_count = step->header.entry_count;
    if (step_count > STEP_HISTORY_MAX_ENTRIES) step_count = STEP_HISTORY_MAX_ENTRIES;

    printf("  Hourly Entries (last 48 or all):\r\n");
    int print_start = (int)step_count - 48;
    if (print_start < 0) print_start = 0;
    for (int i = print_start; i < (int)step_count; i++) {
        if (hourly_step_entry_is_valid(&step->entries[i])) {
            char time_str[32];
            utc_to_str(step->entries[i].start_time_sec, time_str, sizeof(time_str));
            printf("    [%03d] ts=%lu (%s) steps=%u dist_m=%u cal=%u flags=0x%02X\r\n",
                   i, (unsigned long)step->entries[i].start_time_sec, time_str,
                   step->entries[i].steps,
                   step->entries[i].distance_m,
                   step->entries[i].calories,
                   step->entries[i].flags);
        }
    }
}

/*******************************************************************************
 * Flash 数据打印
 ******************************************************************************/

static void print_flash_single_history(void)
{
    single_history_flash_data_t data;
    cy_rslt_t result = user_data_read(USER_DATA_OFFSET_SINGLE_HISTORY, (uint8_t *)&data, sizeof(data));

    printf("\r\n========== Flash Single History ==========\r\n");
    if (result != CY_RSLT_SUCCESS) {
        printf("  [Read Failed] result=0x%08lX\r\n", (unsigned long)result);
        return;
    }
    if (!single_history_data_is_valid(&data)) {
        printf("  [Invalid] magic=0x%08lX version=0x%04X\r\n",
               (unsigned long)data.magic, data.version);
        return;
    }

    printf("  Header: magic=0x%08lX version=0x%04X\r\n",
           (unsigned long)data.magic, data.version);
    printf("  HR: count=%u current_idx=%u\r\n",
           data.hr_entry_count, data.hr_current_idx);
    printf("  SpO2: count=%u current_idx=%u\r\n",
           data.spo2_entry_count, data.spo2_current_idx);

    char time_str[32];
    for (int i = 0; i < data.hr_entry_count && i < SINGLE_HR_MAX_ENTRIES; i++) {
        utc_to_str(data.hr_entries[i].utc_sec, time_str, sizeof(time_str));
        printf("  HR[%02d]: utc=%lu (%s) avg=%u min=%u max=%u\r\n",
               i, (unsigned long)data.hr_entries[i].utc_sec, time_str,
               data.hr_entries[i].avg_hr,
               data.hr_entries[i].min_hr,
               data.hr_entries[i].max_hr);
    }

    for (int i = 0; i < data.spo2_entry_count && i < SINGLE_SPO2_MAX_ENTRIES; i++) {
        utc_to_str(data.spo2_entries[i].utc_sec, time_str, sizeof(time_str));
        printf("  SpO2[%02d]: utc=%lu (%s) value=%u\r\n",
               i, (unsigned long)data.spo2_entries[i].utc_sec, time_str,
               data.spo2_entries[i].spo2_value);
    }
}

static void print_flash_auto_hr(void)
{
    static auto_hr_flash_data_t data;
    cy_rslt_t result = user_data_read(USER_DATA_OFFSET_AUTO_HR, (uint8_t *)&data, sizeof(data));

    printf("\r\n========== Flash Auto HR ==========\r\n");
    if (result != CY_RSLT_SUCCESS) {
        printf("  [Read Failed] result=0x%08lX\r\n", (unsigned long)result);
        return;
    }
    if (!auto_hr_data_is_valid(&data)) {
        printf("  [Invalid] magic=0x%08lX version=0x%04X\r\n",
               (unsigned long)data.magic, data.version);
        return;
    }

    printf("  Header: magic=0x%08lX version=0x%04X count=%u current_idx=%u\r\n",
           (unsigned long)data.magic, data.version,
           data.entry_count, data.current_idx);

    char time_str[32];
    for (int i = 0; i < data.entry_count && i < AUTO_HR_MAX_ENTRIES; i++) {
        utc_to_str(data.entries[i].utc_sec, time_str, sizeof(time_str));
        printf("  AutoHR[%04d]: utc=%lu (%s) avg=%u min=%u max=%u\r\n",
               i, (unsigned long)data.entries[i].utc_sec, time_str,
               data.entries[i].avg_hr,
               data.entries[i].min_hr,
               data.entries[i].max_hr);
    }
}

#if ENABLE_AUTO_SPO2_cm55
static void print_flash_auto_spo2(void)
{
    auto_spo2_flash_data_t data;
    cy_rslt_t result = user_data_read(USER_DATA_OFFSET_AUTO_SPO2, (uint8_t *)&data, sizeof(data));

    printf("\r\n========== Flash Auto SpO2 ==========\r\n");
    if (result != CY_RSLT_SUCCESS) {
        printf("  [Read Failed] result=0x%08lX\r\n", (unsigned long)result);
        return;
    }
    if (!auto_spo2_data_is_valid(&data)) {
        printf("  [Invalid] magic=0x%08lX version=0x%04X\r\n",
               (unsigned long)data.magic, data.version);
        return;
    }

    printf("  Header: magic=0x%08lX version=0x%04X count=%u current_idx=%u\r\n",
           (unsigned long)data.magic, data.version,
           data.entry_count, data.current_idx);

    char time_str[32];
    for (int i = 0; i < data.entry_count && i < AUTO_SPO2_MAX_ENTRIES; i++) {
        utc_to_str(data.entries[i].utc_sec, time_str, sizeof(time_str));
        printf("  AutoSpO2[%03d]: utc=%lu (%s) value=%u\r\n",
               i, (unsigned long)data.entries[i].utc_sec, time_str,
               data.entries[i].spo2_value);
    }
}
#endif

static void print_flash_steps(void)
{
    steps_flash_data_t data;
    cy_rslt_t result = user_data_read(USER_DATA_OFFSET_CM33NS_STEPS, (uint8_t *)&data, sizeof(data));

    printf("\r\n========== Flash Steps ==========\r\n");
    if (result != CY_RSLT_SUCCESS) {
        printf("  [Read Failed] result=0x%08lX\r\n", (unsigned long)result);
        return;
    }
    if (!steps_data_is_valid(&data)) {
        printf("  [Invalid] magic=0x%08lX version=0x%04X\r\n",
               (unsigned long)data.magic, data.version);
        return;
    }

    printf("  Header: magic=0x%08lX version=0x%04X entry_count=%u current_idx=%u\r\n",
           (unsigned long)data.magic, data.version,
           data.entry_count, data.current_idx);

    printf("  Hourly Entries:\r\n");
    for (int i = 0; i < STEPS_HOURLY_ENTRIES; i++) {
        if (data.entries[i].steps > 0) {
            char time_str[32];
            utc_to_str(data.entries[i].start_time_sec, time_str, sizeof(time_str));
            printf("    [%03d] Hour=%02d ts=%lu (%s) steps=%u cal_10x=%u dist_km_10x=%u\r\n",
                   i, (int)((data.entries[i].start_time_sec % 86400U) / 3600U),
                   (unsigned long)data.entries[i].start_time_sec, time_str,
                   data.entries[i].steps,
                   data.entries[i].calories_10x,
                   data.entries[i].distance_km_10x);
        }
    }
}

/*******************************************************************************
 * AT 指令处理函数
 ******************************************************************************/

static int at_cmd_health_data_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY:
        {
            printf("\r\n+HEALTHSRAM: SRAM Health Data Dump\r\n");
            print_sram_single_history();
            print_sram_auto_monitor();
            print_sram_step_history();
            printf("\r\n+HEALTHSRAM: End of SRAM dump\r\n");
            printf("OK\r\n");
            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_TEST:
        {
            printf("+HEALTHSRAM: Dump all health data from SRAM\r\n");
            printf("  Usage: AT+HEALTHSRAM  or  AT+HEALTHSRAM?\r\n");
#if ENABLE_AUTO_SPO2_cm55
            printf("  Prints: Single HR/SpO2, Auto HR/SpO2, Step history\r\n");
#else
            printf("  Prints: Single HR/SpO2, Auto HR, Step history (Auto SpO2 disabled)\r\n");
#endif
            printf("OK\r\n");
            return AT_ERROR_OK;
        }

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
}

static int at_cmd_health_flash_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY:
        {
            printf("\r\n+HEALTHFLASH: Flash Health Data Dump\r\n");
            print_flash_single_history();
            print_flash_auto_hr();
#if ENABLE_AUTO_SPO2_cm55
            print_flash_auto_spo2();
#endif
            print_flash_steps();
            printf("\r\n+HEALTHFLASH: End of Flash dump\r\n");
            printf("OK\r\n");
            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_TEST:
        {
            printf("+HEALTHFLASH: Dump all health data from Flash\r\n");
            printf("  Usage: AT+HEALTHFLASH  or  AT+HEALTHFLASH?\r\n");
#if ENABLE_AUTO_SPO2_cm55
            printf("  Prints: Single HR/SpO2, Auto HR/SpO2, Steps\r\n");
#else
            printf("  Prints: Single HR/SpO2, Auto HR, Steps (Auto SpO2 disabled)\r\n");
#endif
            printf("OK\r\n");
            return AT_ERROR_OK;
        }

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
}

/*******************************************************************************
 * 指令表定义
 ******************************************************************************/

static const at_command_t health_data_commands[] = {
#if ENABLE_AUTO_SPO2_cm55
    {"HEALTHSRAM", at_cmd_health_data_handler, "Dump all health data from SRAM (single/auto HR/SpO2, steps)"},
    {"HEALTHFLASH", at_cmd_health_flash_handler, "Dump all health data from Flash (single/auto HR/SpO2, steps)"},
#else
    {"HEALTHSRAM", at_cmd_health_data_handler, "Dump all health data from SRAM (single HR/SpO2, Auto HR, steps; Auto SpO2 disabled)"},
    {"HEALTHFLASH", at_cmd_health_flash_handler, "Dump all health data from Flash (single HR/SpO2, Auto HR, steps; Auto SpO2 disabled)"},
#endif
};

/*******************************************************************************
 * 公共函数实现
 ******************************************************************************/

bool health_data_at_commands_register(void)
{
    int count = sizeof(health_data_commands) / sizeof(health_data_commands[0]);

    if (at_core_register_commands(health_data_commands, count)) {
        printf("[HealthData AT] Registered %d health data AT commands\r\n", count);
        return true;
    }

    printf("[HealthData AT] Failed to register health data AT commands\r\n");
    return false;
}
