/*******************************************************************************
 * @file        health_data_writer_cm55.c
 * @brief       CM55 健康数据写入模块 v2.0
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-21
 *
 * @details     v2.0.0: 支持新的分区结构
 *              - 单次采集数据保存到 USER_DATA_OFFSET_SINGLE_HISTORY
 *              - 自动监测心率保存到 USER_DATA_OFFSET_AUTO_HR
 *              - 自动监测血氧保存到 USER_DATA_OFFSET_AUTO_SPO2
 * @note        CM55 在 hibernate/关机前直接写入 Flash，避免 IPC 卡顿问题
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "main.h"
#include "health_data_writer_cm55.h"
#include "user_data_storage.h"
#include "user_data_layout.h"
#include "health_data_flash_types.h"
#include "history_data_shared.h"
#include "sram_manager.h"
#include "utc_time_shared.h"
#include "step_history_reader_cm55.h"
#include "string.h"
#include "stdio.h"
#include "cy_rtc.h"
#include "FreeRTOS.h"
#include "task.h"
#include "log_control.h"

/*******************************************************************************
 * Static Functions
 ******************************************************************************/

/* Flash写入缓存（放到SOCMEM_RAM，避免占用DTCM和栈） */
static single_history_flash_data_t s_flash_single_data CY_SECTION(".cy_socmem_data");
static auto_hr_flash_data_t s_flash_hr_data CY_SECTION(".cy_socmem_data");
#if ENABLE_AUTO_SPO2_cm55
static auto_spo2_flash_data_t s_flash_spo2_data CY_SECTION(".cy_socmem_data");
#endif

static uint32_t calc_checksum(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t checksum = 0;
    for (size_t i = 0; i < size; i++) {
        checksum += bytes[i];
    }
    return checksum;
}

static cy_rslt_t rtc_backup_save_to_flash(void)
{
    cy_stc_rtc_config_t rtc_time;
    Cy_RTC_GetDateAndTime(&rtc_time);
    cy_rslt_t result = user_data_write(
        USER_DATA_OFFSET_CM55_RTC_BACKUP,
        (uint8_t *)&rtc_time,
        sizeof(cy_stc_rtc_config_t)
    );
    if (result == CY_RSLT_SUCCESS) {
        /* 同时保存时区偏移，hibernate 后恢复 */
        sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
        int16_t tz_offset = (utc != NULL) ? utc->timezone_offset_sec : 0;
        result = user_data_write(
            USER_DATA_OFFSET_CM55_RTC_BACKUP + 0x40,
            (uint8_t *)&tz_offset,
            sizeof(tz_offset)
        );
    }
    return result;
}

/*******************************************************************************
 * 单次采集数据保存
 ******************************************************************************/

cy_rslt_t health_data_save_single_to_flash(void)
{
    cy_rslt_t result;
    memset(&s_flash_single_data, 0, sizeof(s_flash_single_data));
    
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) {
        LOG_ERROR("[HEALTH_WRITER] Single SRAM invalid\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    s_flash_single_data.magic = SINGLE_HISTORY_MAGIC;
    s_flash_single_data.version = HEALTH_DATA_VERSION;
    
    /* 复制心率数据 */
    uint16_t copy_count = 0;
    for (int i = 0; i < sram->header.hr_entry_count && copy_count < SINGLE_HR_MAX_ENTRIES; i++) {
        if (sram->hr_entries[i].utc_sec > 0) {
            sram_to_single_hr(&sram->hr_entries[i], &s_flash_single_data.hr_entries[copy_count]);
            copy_count++;
        }
    }
    s_flash_single_data.hr_entry_count = copy_count;
    s_flash_single_data.hr_current_idx = copy_count % SINGLE_HR_MAX_ENTRIES;
    
    /* 复制血氧数据 */
    copy_count = 0;
    for (int i = 0; i < sram->header.spo2_entry_count && copy_count < SINGLE_SPO2_MAX_ENTRIES; i++) {
        if (sram->spo2_entries[i].utc_sec > 0) {
            sram_to_single_spo2(&sram->spo2_entries[i], &s_flash_single_data.spo2_entries[copy_count]);
            copy_count++;
        }
    }
    s_flash_single_data.spo2_entry_count = copy_count;
    s_flash_single_data.spo2_current_idx = copy_count % SINGLE_SPO2_MAX_ENTRIES;
    
    LOG_INFO("[HEALTH_WRITER] Saving single history: HR=%d, SpO2=%d\r\n",
           s_flash_single_data.hr_entry_count, s_flash_single_data.spo2_entry_count);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
    for (uint16_t i = 0; i < s_flash_single_data.hr_entry_count; i++) {
        printf("[HEALTH_WRITER] Single HR[%u]: utc=%lu avg=%u min=%u max=%u ts=%u\r\n",
                 i, (unsigned long)s_flash_single_data.hr_entries[i].utc_sec,
                 (unsigned)s_flash_single_data.hr_entries[i].avg_hr,
                 (unsigned)s_flash_single_data.hr_entries[i].min_hr,
                 (unsigned)s_flash_single_data.hr_entries[i].max_hr,
                 (unsigned)s_flash_single_data.hr_entries[i].ts_source);
    }
    for (uint16_t i = 0; i < s_flash_single_data.spo2_entry_count; i++) {
        printf("[HEALTH_WRITER] Single SpO2[%u]: utc=%lu value=%u ts=%u\r\n",
                 i, (unsigned long)s_flash_single_data.spo2_entries[i].utc_sec,
                 (unsigned)s_flash_single_data.spo2_entries[i].spo2_value,
                 (unsigned)s_flash_single_data.spo2_entries[i].ts_source);
    }
#endif
    s_flash_single_data.checksum = calc_checksum(&s_flash_single_data, sizeof(s_flash_single_data) - sizeof(s_flash_single_data.checksum));
    
    result = user_data_write(USER_DATA_OFFSET_SINGLE_HISTORY,
                             (uint8_t *)&s_flash_single_data,
                             sizeof(s_flash_single_data));
    if (result == CY_RSLT_SUCCESS) {
        LOG_INFO("[HEALTH_WRITER] Single history saved OK\r\n");
    } else {
        LOG_ERROR("[HEALTH_WRITER] Single history save failed: 0x%08lX\r\n", (unsigned long)result);
    }
    return result;
}

/*******************************************************************************
 * 自动监测心率保存
 ******************************************************************************/

cy_rslt_t health_data_save_hr_to_flash(void)
{
    cy_rslt_t result;
    memset(&s_flash_hr_data, 0, sizeof(s_flash_hr_data));
    
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)sram_manager_get_auto_monitor_addr();
    if (!auto_monitor_data_is_valid(sram)) {
        LOG_ERROR("[HEALTH_WRITER] Auto monitor SRAM invalid\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    s_flash_hr_data.magic = AUTO_HR_MAGIC;
    s_flash_hr_data.version = HEALTH_DATA_VERSION;
    
    /* 复制自动监测心率数据（SRAM环形缓冲区 → Flash线性数组） */
    uint16_t copy_count = 0;
    uint16_t sram_count = sram->header.hr_entry_count;
    uint16_t sram_idx = sram->header.hr_current_idx;
    
    /* 计算最旧数据的起始索引 */
    int16_t start_idx = (int16_t)sram_idx - (int16_t)sram_count;
    if (start_idx < 0) start_idx += AUTO_HR_MAX_ENTRIES;
    
    for (int i = 0; i < sram_count && copy_count < AUTO_HR_MAX_ENTRIES; i++) {
        int16_t idx = (start_idx + i) % AUTO_HR_MAX_ENTRIES;
        if (sram->hr_entries[idx].utc_sec > 0) {
            s_flash_hr_data.entries[copy_count] = sram->hr_entries[idx];
            copy_count++;
        }
    }
    s_flash_hr_data.entry_count = copy_count;
    s_flash_hr_data.current_idx = copy_count % AUTO_HR_MAX_ENTRIES;
    
    LOG_INFO("[HEALTH_WRITER] Saving auto HR: %d entries\r\n", s_flash_hr_data.entry_count);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
    for (uint16_t i = 0; i < s_flash_hr_data.entry_count; i++) {
        printf("[HEALTH_WRITER] Auto HR[%u]: utc=%lu avg=%u min=%u max=%u ts=%u\r\n",
                 i, (unsigned long)s_flash_hr_data.entries[i].utc_sec,
                 (unsigned)s_flash_hr_data.entries[i].avg_hr,
                 (unsigned)s_flash_hr_data.entries[i].min_hr,
                 (unsigned)s_flash_hr_data.entries[i].max_hr,
                 (unsigned)s_flash_hr_data.entries[i].ts_source);
    }
#endif
    s_flash_hr_data.checksum = calc_checksum(&s_flash_hr_data, sizeof(s_flash_hr_data) - sizeof(s_flash_hr_data.checksum));
    
    result = user_data_write(USER_DATA_OFFSET_AUTO_HR,
                             (uint8_t *)&s_flash_hr_data,
                             sizeof(s_flash_hr_data));
    if (result == CY_RSLT_SUCCESS) {
        LOG_INFO("[HEALTH_WRITER] Auto HR saved OK\r\n");
    } else {
        LOG_ERROR("[HEALTH_WRITER] Auto HR save failed: 0x%08lX\r\n", (unsigned long)result);
    }
    return result;
}

/*******************************************************************************
 * 自动监测血氧保存
 ******************************************************************************/
#if ENABLE_AUTO_SPO2_cm55
cy_rslt_t health_data_save_spo2_to_flash(void)
{
    cy_rslt_t result;
    memset(&s_flash_spo2_data, 0, sizeof(s_flash_spo2_data));
    
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)sram_manager_get_auto_monitor_addr();
    if (!auto_monitor_data_is_valid(sram)) {
        LOG_ERROR("[HEALTH_WRITER] Auto monitor SRAM invalid\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    s_flash_spo2_data.magic = AUTO_SPO2_MAGIC;
    s_flash_spo2_data.version = HEALTH_DATA_VERSION;
    
    /* 复制自动监测血氧数据（SRAM环形缓冲区 → Flash线性数组） */
    uint16_t copy_count = 0;
    uint16_t sram_count = sram->header.spo2_entry_count;
    uint16_t sram_idx = sram->header.spo2_current_idx;
    
    /* 计算最旧数据的起始索引 */
    int16_t start_idx = (int16_t)sram_idx - (int16_t)sram_count;
    if (start_idx < 0) start_idx += AUTO_SPO2_MAX_ENTRIES;
    
    for (int i = 0; i < sram_count && copy_count < AUTO_SPO2_MAX_ENTRIES; i++) {
        int16_t idx = (start_idx + i) % AUTO_SPO2_MAX_ENTRIES;
        if (sram->spo2_entries[idx].utc_sec > 0) {
            s_flash_spo2_data.entries[copy_count] = sram->spo2_entries[idx];
            copy_count++;
        }
    }
    s_flash_spo2_data.entry_count = copy_count;
    s_flash_spo2_data.current_idx = copy_count % AUTO_SPO2_MAX_ENTRIES;
    
    LOG_INFO("[HEALTH_WRITER] Saving auto SpO2: %d entries\r\n", s_flash_spo2_data.entry_count);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
    for (uint16_t i = 0; i < s_flash_spo2_data.entry_count; i++) {
        printf("[HEALTH_WRITER] Auto SpO2[%u]: utc=%lu value=%u ts=%u\r\n",
                 i, (unsigned long)s_flash_spo2_data.entries[i].utc_sec,
                 (unsigned)s_flash_spo2_data.entries[i].spo2_value,
                 (unsigned)s_flash_spo2_data.entries[i].ts_source);
    }
#endif
    s_flash_spo2_data.checksum = calc_checksum(&s_flash_spo2_data, sizeof(s_flash_spo2_data) - sizeof(s_flash_spo2_data.checksum));
    
    result = user_data_write(USER_DATA_OFFSET_AUTO_SPO2,
                             (uint8_t *)&s_flash_spo2_data,
                             sizeof(s_flash_spo2_data));
    if (result == CY_RSLT_SUCCESS) {
        LOG_INFO("[HEALTH_WRITER] Auto SpO2 saved OK\r\n");
    } else {
        LOG_ERROR("[HEALTH_WRITER] Auto SpO2 save failed: 0x%08lX\r\n", (unsigned long)result);
    }
    return result;
}
#endif

/*******************************************************************************
 * 计步数据保存
 ******************************************************************************/

cy_rslt_t health_data_save_steps_to_flash(void)
{
    return step_history_save_to_flash();
}

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

cy_rslt_t health_data_save_to_flash_from_sram(void)
{
    cy_rslt_t result;
    int retry_count = 0;
    bool single_success = false;
    bool hr_success = false;
#if ENABLE_AUTO_SPO2_cm55
    bool spo2_success = false;
#endif
    bool steps_success = false;
    
    LOG_INFO("\r\n[HEALTH_WRITER] ===== Saving health data to Flash v2.0 =====\r\n");
    
    extern bool flash_manager_is_initialized(void);
    if (!flash_manager_is_initialized()) {
        LOG_ERROR("[HEALTH_WRITER] Flash manager not initialized!\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    /* ===== 保存单次采集数据 ===== */
    for (retry_count = 0; retry_count < HEALTH_DATA_WRITE_RETRY_COUNT; retry_count++) {
        if (retry_count > 0) {
            LOG_INFO("[HEALTH_WRITER] Single retry %d/%d...\r\n", retry_count, HEALTH_DATA_WRITE_RETRY_COUNT);
        }
        result = health_data_save_single_to_flash();
        if (result == CY_RSLT_SUCCESS) {
            single_success = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    /* ===== 保存自动监测心率 ===== */
    for (retry_count = 0; retry_count < HEALTH_DATA_WRITE_RETRY_COUNT; retry_count++) {
        if (retry_count > 0) {
            LOG_INFO("[HEALTH_WRITER] Auto HR retry %d/%d...\r\n", retry_count, HEALTH_DATA_WRITE_RETRY_COUNT);
        }
        result = health_data_save_hr_to_flash();
        if (result == CY_RSLT_SUCCESS) {
            hr_success = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
#if ENABLE_AUTO_SPO2_cm55
    /* ===== 保存自动监测血氧 ===== */
    for (retry_count = 0; retry_count < HEALTH_DATA_WRITE_RETRY_COUNT; retry_count++) {
        if (retry_count > 0) {
            LOG_INFO("[HEALTH_WRITER] Auto SpO2 retry %d/%d...\r\n", retry_count, HEALTH_DATA_WRITE_RETRY_COUNT);
        }
        result = health_data_save_spo2_to_flash();
        if (result == CY_RSLT_SUCCESS) {
            spo2_success = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
#endif
    
    /* ===== 保存计步数据 ===== */
    result = health_data_save_steps_to_flash();
    steps_success = (result == CY_RSLT_SUCCESS);
    
    LOG_INFO("[HEALTH_WRITER] ===== Save complete =====\r\n");
    LOG_INFO("[HEALTH_WRITER] Single: %s\r\n", single_success ? "SUCCESS" : "FAILED");
    LOG_INFO("[HEALTH_WRITER] Auto HR:   %s\r\n", hr_success ? "SUCCESS" : "FAILED");
    LOG_INFO("[HEALTH_WRITER] Auto SpO2: %s\r\n",
#if ENABLE_AUTO_SPO2_cm55
             spo2_success ? "SUCCESS" : "FAILED"
#else
             "DISABLED"
#endif
             );
    LOG_INFO("[HEALTH_WRITER] Steps:     %s\r\n", steps_success ? "SUCCESS" : "SKIPPED");
    LOG_INFO("[HEALTH_WRITER] =====================================\r\n\r\n");
    
    rtc_backup_save_to_flash();
    
    if (single_success || hr_success
#if ENABLE_AUTO_SPO2_cm55
        || spo2_success
#endif
        ) {
        return CY_RSLT_SUCCESS;
    }
    return CY_RSLT_TYPE_ERROR;
}
