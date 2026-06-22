/*******************************************************************************
 * @file        health_data_flash_cm33ns.c
 * @brief       CM33-NS 健康数据存储模块 v2.1
 * @author      liangxiaohu
 * @version     2.1.0
 * @date        2026-05-21
 *
 * @details     v2.1.0: 手动心率改为按60秒区间存储
 *              - 手动测量：从测试开始起每60秒为一个区间，满60秒保存，不满60秒丢弃
 *              - 例外：整个测试总时长不足60秒时，保存1条
 *              - 自动监测：后台定时测量，保存到SRAM自动监测区（逻辑不变）
 *              - Flash写入由CM55在hibernate时统一处理
 * @note        CM33-NS只负责运行时数据累积和SRAM更新，不操作Flash
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "health_data_flash_cm33ns.h"
#include "../../modules/user_data_storage/user_data_storage.h"
#include "../../modules/user_data_storage/user_data_layout.h"
#include "../../modules/sram_manager/sram_manager.h"
#include "../../modules/sram_manager/history_data_shared.h"
#include "../../modules/sram_manager/utc_time_shared.h"
#include "clock_cm33ns.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "string.h"
#include "stdio.h"
#include <time.h>
#include <cmsis_compiler.h>
#include "log_control_cm33ns.h"

/*******************************************************************************
 * 配置宏
 ******************************************************************************/
#define CM33NS_HEALTH_WRITE_DISABLED    1

/*******************************************************************************
 * 静态变量
 ******************************************************************************/
static SemaphoreHandle_t data_mutex = NULL;
static bool g_is_auto_session = false;
static volatile bool manual_data_dirty = false;
static volatile bool auto_data_dirty = false;

/* 心率会话统计（手动模式按60秒区间存储） */
static struct {
    uint32_t utc_sec;           /* 测试开始UTC时间 */
    uint32_t minute_start_utc;  /* 当前60秒区间的开始UTC时间 */
    uint32_t hr_sum;
    uint8_t min_hr;
    uint8_t max_hr;
    uint16_t sample_count;
    ts_source_t ts_source;
    bool is_active;
} hr_session = {0};

/* 血氧会话统计（记录平均值） */
static struct {
    uint32_t utc_sec;
    uint16_t spo2_sum;
    uint16_t sample_count;
    uint8_t spo2_value;     /* 兼容：最后一次有效值 */
    uint8_t avg_hr;
    ts_source_t ts_source;
    bool is_active;
} spo2_session = {0};

/* Flash读取缓存（全局静态，避免栈溢出） */
static single_history_flash_data_t single_flash_cache = {0};
static auto_hr_flash_data_t auto_hr_flash_cache = {0};
#if ENABLE_AUTO_SPO2_cm55
static auto_spo2_flash_data_t auto_spo2_flash_cache = {0};
#endif

/*******************************************************************************
 * 静态函数原型
 ******************************************************************************/
static uint32_t get_current_utc_sec(void);
uint32_t get_current_utc_sec_with_source(ts_source_t *out_source);
static void start_hr_session(void);
static void start_spo2_session(void);
static cy_rslt_t save_manual_hr_to_sram(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr);
static cy_rslt_t save_manual_hr_to_sram_with_ts(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr,
                                                 uint32_t utc_sec, ts_source_t ts_source);
static cy_rslt_t save_manual_spo2_to_sram(uint8_t spo2_value, uint8_t avg_hr);
static cy_rslt_t save_auto_hr_to_sram(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr);
#if ENABLE_AUTO_SPO2_cm55
static cy_rslt_t save_auto_spo2_to_sram(uint8_t spo2_value);
#endif
static void init_single_sram(void);
static void init_auto_sram(void);

/*******************************************************************************
 * 全局函数实现
 ******************************************************************************/

cy_rslt_t health_data_flash_init(void)
{
    data_mutex = xSemaphoreCreateMutex();
    if (data_mutex == NULL) {
        LOG_ERROR_CM33NS("[HEALTH_FLASH] Failed to create mutex\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    memset(&hr_session, 0, sizeof(hr_session));
    memset(&spo2_session, 0, sizeof(spo2_session));
    g_is_auto_session = false;
    manual_data_dirty = false;
    auto_data_dirty = false;
    
    LOG_INFO_CM33NS("[HEALTH_FLASH] v2.0 init OK (SRAM only, Flash ops on CM55)\r\n");
    return CY_RSLT_SUCCESS;
}

void health_data_flash_set_auto_mode(bool is_auto)
{
    if (data_mutex != NULL && xSemaphoreTake(data_mutex, portMAX_DELAY) == pdTRUE) {
        g_is_auto_session = is_auto;
        xSemaphoreGive(data_mutex);
    }
}

void health_data_flash_discard_session(void)
{
    if (data_mutex != NULL && xSemaphoreTake(data_mutex, portMAX_DELAY) == pdTRUE) {
        /* Bug #26: 自动session不应被手动discard操作清空 */
        if (g_is_auto_session) {
            xSemaphoreGive(data_mutex);
            return;
        }
        memset(&hr_session, 0, sizeof(hr_session));
        memset(&spo2_session, 0, sizeof(spo2_session));
        xSemaphoreGive(data_mutex);
    }
}

void health_data_start_new_measurement(void)
{
    if (data_mutex != NULL && xSemaphoreTake(data_mutex, portMAX_DELAY) == pdTRUE) {
        /* Bug #5: 自动session数据应继续保留，由自动完成时commit_auto处理 */
        if (!g_is_auto_session) {
            /* 结束当前活跃的手动心率会话：直接丢弃旧数据，开始新测量 */
            if (hr_session.is_active) {
                memset(&hr_session, 0, sizeof(hr_session));
            }
            if (spo2_session.is_active && spo2_session.sample_count > 0) {
                uint8_t avg_spo2 = (uint8_t)((spo2_session.spo2_sum + spo2_session.sample_count / 2) / spo2_session.sample_count);
                save_manual_spo2_to_sram(avg_spo2, spo2_session.avg_hr);
                memset(&spo2_session, 0, sizeof(spo2_session));
            }
        }
        /* 重置为手动模式 */
        g_is_auto_session = false;
        xSemaphoreGive(data_mutex);
    }
}

/**
 * @brief 添加心率样本
 * @note  手动模式下按60秒区间存储，每个区间有数据即保存
 */
cy_rslt_t health_data_flash_add_hr(uint8_t hr_value)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    if (!hr_session.is_active) {
        start_hr_session();
    }
    
    /* 手动模式：跨过60秒边界时逐区间提交，防止跳分钟丢数据 */
    ts_source_t current_ts_source;
    uint32_t current_utc = get_current_utc_sec_with_source(&current_ts_source);
    
    while (!g_is_auto_session && current_utc >= hr_session.minute_start_utc + 60) {
        if (hr_session.sample_count > 0) {
            uint8_t avg_hr = (uint8_t)((hr_session.hr_sum + hr_session.sample_count / 2) / hr_session.sample_count);
            save_manual_hr_to_sram_with_ts(avg_hr, hr_session.min_hr, hr_session.max_hr,
                                           hr_session.minute_start_utc, hr_session.ts_source);
        }
        /* 进入下一区间 */
        hr_session.hr_sum = 0;
        hr_session.min_hr = 255;
        hr_session.max_hr = 0;
        hr_session.sample_count = 0;
        hr_session.minute_start_utc += 60;
        hr_session.ts_source = current_ts_source;
    }
    
    if (hr_value > 0 && hr_value <= 300) {
        hr_session.hr_sum += hr_value;
        if (hr_value < hr_session.min_hr) hr_session.min_hr = hr_value;
        if (hr_value > hr_session.max_hr) hr_session.max_hr = hr_value;
        hr_session.sample_count++;
    }
    
    xSemaphoreGive(data_mutex);
    return CY_RSLT_SUCCESS;
}

cy_rslt_t health_data_flash_add_spo2(uint8_t spo2_value)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    if (!spo2_session.is_active) {
        start_spo2_session();
    }
    
    if (spo2_value > 0 && spo2_value <= 100) {
        spo2_session.spo2_sum += spo2_value;
        spo2_session.sample_count++;
        spo2_session.spo2_value = spo2_value; /* 保留最后一次值用于兼容 */
    }
    
    xSemaphoreGive(data_mutex);
    return CY_RSLT_SUCCESS;
}

/**
 * @brief 提交手动测量会话
 * @note  心率：按60秒区间存储，当前区间有数据即保存；血氧：立即提交平均值
 */
cy_rslt_t health_data_flash_commit_manual_session(void)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    cy_rslt_t result = CY_RSLT_SUCCESS;
    
    /* 提交心率会话：当前区间有数据即保存 */
    if (!g_is_auto_session && hr_session.is_active && hr_session.sample_count > 0) {
        uint8_t avg_hr = (uint8_t)((hr_session.hr_sum + hr_session.sample_count / 2) / hr_session.sample_count);
        result = save_manual_hr_to_sram_with_ts(avg_hr, hr_session.min_hr, hr_session.max_hr,
                                                hr_session.minute_start_utc, hr_session.ts_source);
        LOG_INFO_CM33NS("[HEALTH_FLASH] Manual HR committed: avg=%d, min=%d, max=%d\r\n",
               avg_hr, hr_session.min_hr, hr_session.max_hr);
    }
    
    /* 提交血氧会话 */
    if (spo2_session.is_active && spo2_session.sample_count > 0) {
        uint8_t avg_spo2 = (uint8_t)((spo2_session.spo2_sum + spo2_session.sample_count / 2) / spo2_session.sample_count);
        cy_rslt_t spo2_result = save_manual_spo2_to_sram(avg_spo2, spo2_session.avg_hr);
        if (result == CY_RSLT_SUCCESS) result = spo2_result;
        LOG_INFO_CM33NS("[HEALTH_FLASH] Manual SpO2 committed: avg=%d%% samples=%u\r\n", avg_spo2, spo2_session.sample_count);
    }
    
    /* 重置会话 */
    memset(&hr_session, 0, sizeof(hr_session));
    memset(&spo2_session, 0, sizeof(spo2_session));
    
    xSemaphoreGive(data_mutex);
    return result;
}

cy_rslt_t health_data_flash_commit_auto_hr(void)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    cy_rslt_t result = CY_RSLT_SUCCESS;
    
    if (hr_session.is_active && hr_session.sample_count > 0) {
        uint8_t avg_hr = (uint8_t)((hr_session.hr_sum + hr_session.sample_count / 2) / hr_session.sample_count);
        result = save_auto_hr_to_sram(avg_hr, hr_session.min_hr, hr_session.max_hr);
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto HR committed: avg=%d, min=%d, max=%d, samples=%u\r\n",
               avg_hr, hr_session.min_hr, hr_session.max_hr, hr_session.sample_count);
    } else {
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto HR commit skipped (no data)\r\n");
    }
    
    memset(&hr_session, 0, sizeof(hr_session));
    
    xSemaphoreGive(data_mutex);
    return result;
}

#if ENABLE_AUTO_SPO2_cm55
cy_rslt_t health_data_flash_commit_auto_spo2(void)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    cy_rslt_t result = CY_RSLT_SUCCESS;
    
    if (spo2_session.is_active && spo2_session.sample_count > 0) {
        uint8_t avg_spo2 = (uint8_t)((spo2_session.spo2_sum + spo2_session.sample_count / 2) / spo2_session.sample_count);
        result = save_auto_spo2_to_sram(avg_spo2);
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto SpO2 committed: avg=%d%% samples=%u\r\n", avg_spo2, spo2_session.sample_count);
    } else {
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto SpO2 commit skipped (no data)\r\n");
    }
    
    memset(&spo2_session, 0, sizeof(spo2_session));
    
    xSemaphoreGive(data_mutex);
    return result;
}

/**
 * @note 本函数直接写入SRAM自动监测区，绕过spo2_session累积层。
 *       因此通过本函数保存的数据不受 health_data_flash_discard_session() 保护。
 *       调用方应确保在测量完成后再调用本函数，避免pause时产生无法回滚的数据。
 */
cy_rslt_t health_data_flash_save_auto_spo2_direct(uint8_t spo2_value)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    cy_rslt_t result = CY_RSLT_SUCCESS;
    
    if (spo2_value > 0 && spo2_value <= 100) {
        ts_source_t ts_source;
        uint32_t utc_sec = get_current_utc_sec_with_source(&ts_source);
        
        auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
        if (sram != NULL) {
            if (!auto_monitor_data_is_valid(sram)) {
                init_auto_sram();
            }
            
            __DMB();
            
            auto_spo2_entry_t new_entry = {
                .utc_sec = utc_sec,
                .spo2_value = spo2_value,
                .ts_source = ts_source
            };
            LOG_INFO_CM33NS("[HEALTH_FLASH] save_auto_spo2_direct: utc=%lu, ts_source=%d\r\n", (unsigned long)new_entry.utc_sec, new_entry.ts_source);
            
            uint16_t idx = sram->header.spo2_current_idx;
            sram->spo2_entries[idx] = new_entry;
            sram->header.spo2_current_idx = (idx + 1) % AUTO_SPO2_MAX_ENTRIES;
            
            if (sram->header.spo2_entry_count < AUTO_SPO2_MAX_ENTRIES) {
                sram->header.spo2_entry_count++;
            }
            
            auto_data_dirty = true;
            __DMB();
            
            LOG_INFO_CM33NS("[HEALTH_FLASH] Auto SpO2 saved directly: spo2=%d%% utc=%lu\r\n", spo2_value, (unsigned long)utc_sec);
        } else {
            result = CY_RSLT_TYPE_ERROR;
        }
    } else {
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto SpO2 direct save skipped (invalid value=%d)\r\n", spo2_value);
    }
    
    xSemaphoreGive(data_mutex);
    return result;
}
#endif

cy_rslt_t health_data_flash_emergency_save(void)
{
    /* CM33-NS 不再负责 Flash 写入，由 CM55 在 hibernate 时处理 */
    LOG_INFO_CM33NS("[HEALTH_FLASH] Emergency save skipped (CM55 will save on hibernate)\r\n");
    return CY_RSLT_SUCCESS;
}

bool health_data_flash_is_dirty(void)
{
    return (manual_data_dirty || auto_data_dirty);
}

void health_data_load_to_sram(void)
{
    LOG_INFO_CM33NS("\r\n[HEALTH_FLASH] ===== Loading all history to SRAM v2.0 =====\r\n");
    
    /* ===== 1. 初始化并加载单次采集区 ===== */
    init_single_sram();
    history_shared_memory_t *single_sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_SINGLE_HISTORY,
        (uint8_t*)&single_flash_cache,
        sizeof(single_history_flash_data_t)
    );
    
    if (result == CY_RSLT_SUCCESS && single_history_data_is_valid(&single_flash_cache)) {
        uint8_t copy_hr = 0;
        uint8_t copy_spo2 = 0;
        bool is_old_version = (single_flash_cache.version < HEALTH_DATA_VERSION);
        
        /* 按旧→新顺序加载心率 */
        int16_t start_idx = single_flash_cache.hr_current_idx - single_flash_cache.hr_entry_count;
        if (start_idx < 0) start_idx += SINGLE_HR_MAX_ENTRIES;
        for (int i = 0; i < single_flash_cache.hr_entry_count && copy_hr < HISTORY_SRAM_HR_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % SINGLE_HR_MAX_ENTRIES;
            if (single_flash_cache.hr_entries[idx].utc_sec > 0) {
                single_hr_to_sram(&single_flash_cache.hr_entries[idx], &single_sram->hr_entries[copy_hr]);
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    single_sram->hr_entries[copy_hr].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_FLASH] single_hr[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_hr);
                }
                copy_hr++;
            }
        }
        single_sram->header.hr_entry_count = copy_hr;
        
        /* 按旧→新顺序加载血氧 */
        start_idx = single_flash_cache.spo2_current_idx - single_flash_cache.spo2_entry_count;
        if (start_idx < 0) start_idx += SINGLE_SPO2_MAX_ENTRIES;
        for (int i = 0; i < single_flash_cache.spo2_entry_count && copy_spo2 < HISTORY_SRAM_SPO2_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % SINGLE_SPO2_MAX_ENTRIES;
            if (single_flash_cache.spo2_entries[idx].utc_sec > 0) {
                single_spo2_to_sram(&single_flash_cache.spo2_entries[idx], &single_sram->spo2_entries[copy_spo2]);
                copy_spo2++;
            }
        }
        single_sram->header.spo2_entry_count = copy_spo2;
        
        LOG_INFO_CM33NS("[HEALTH_FLASH] Single history loaded: HR=%d, SpO2=%d (ver=0x%04X)\r\n", copy_hr, copy_spo2, single_flash_cache.version);
    } else {
        LOG_INFO_CM33NS("[HEALTH_FLASH] No valid single history in Flash\r\n");
    }
    
    __DMB();
    
    /* ===== 2. 初始化并加载自动监测区 ===== */
    init_auto_sram();
    auto_monitor_shared_memory_t *auto_sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    
    /* 加载自动监测心率 */
    result = user_data_read(
        USER_DATA_OFFSET_AUTO_HR,
        (uint8_t*)&auto_hr_flash_cache,
        sizeof(auto_hr_flash_data_t)
    );
    
    if (result == CY_RSLT_SUCCESS && auto_hr_data_is_valid(&auto_hr_flash_cache)) {
        uint16_t copy_count = 0;
        int16_t start_idx = auto_hr_flash_cache.current_idx - auto_hr_flash_cache.entry_count;
        if (start_idx < 0) start_idx += AUTO_HR_MAX_ENTRIES;
        bool is_old_version = (auto_hr_flash_cache.version < HEALTH_DATA_VERSION);
        
        for (int i = 0; i < auto_hr_flash_cache.entry_count && copy_count < AUTO_HR_MAX_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % AUTO_HR_MAX_ENTRIES;
            if (auto_hr_flash_cache.entries[idx].utc_sec > 0) {
                auto_sram->hr_entries[copy_count] = auto_hr_flash_cache.entries[idx];
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    auto_sram->hr_entries[copy_count].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_FLASH] auto_hr[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_count);
                }
                copy_count++;
            }
        }
        auto_sram->header.hr_entry_count = copy_count;
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto HR loaded: %d entries (ver=0x%04X)\r\n", copy_count, auto_hr_flash_cache.version);
    } else {
        LOG_INFO_CM33NS("[HEALTH_FLASH] No valid auto HR in Flash\r\n");
    }
    
    __DMB();
    
#if ENABLE_AUTO_SPO2_cm55
    /* 加载自动监测血氧 */
    result = user_data_read(
        USER_DATA_OFFSET_AUTO_SPO2,
        (uint8_t*)&auto_spo2_flash_cache,
        sizeof(auto_spo2_flash_data_t)
    );
    
    if (result == CY_RSLT_SUCCESS && auto_spo2_data_is_valid(&auto_spo2_flash_cache)) {
        uint16_t copy_count = 0;
        int16_t start_idx = auto_spo2_flash_cache.current_idx - auto_spo2_flash_cache.entry_count;
        if (start_idx < 0) start_idx += AUTO_SPO2_MAX_ENTRIES;
        bool is_old_version = (auto_spo2_flash_cache.version < HEALTH_DATA_VERSION);
        
        for (int i = 0; i < auto_spo2_flash_cache.entry_count && copy_count < AUTO_SPO2_MAX_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % AUTO_SPO2_MAX_ENTRIES;
            if (auto_spo2_flash_cache.entries[idx].utc_sec > 0) {
                auto_sram->spo2_entries[copy_count] = auto_spo2_flash_cache.entries[idx];
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    auto_sram->spo2_entries[copy_count].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_FLASH] auto_spo2[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_count);
                }
                copy_count++;
            }
        }
        auto_sram->header.spo2_entry_count = copy_count;
        LOG_INFO_CM33NS("[HEALTH_FLASH] Auto SpO2 loaded: %d entries (ver=0x%04X)\r\n", copy_count, auto_spo2_flash_cache.version);
    } else {
        LOG_INFO_CM33NS("[HEALTH_FLASH] No valid auto SpO2 in Flash\r\n");
    }
    __DMB();
#else
    /* 自动血氧已禁用，显式清零 entry_count 防止旧数据混入上报 */
    auto_sram->header.spo2_entry_count = 0;
    auto_sram->header.spo2_current_idx = 0;
    __DMB();
#endif
    
    LOG_INFO_CM33NS("[HEALTH_FLASH] ===== Load complete =====\r\n\r\n");
}

void health_data_flash_print_status(void)
{
    LOG_INFO_CM33NS("\r\n[HEALTH_FLASH] ===== Status v2.0 =====\r\n");
    LOG_INFO_CM33NS("[HEALTH_FLASH] Mode: %s\r\n", g_is_auto_session ? "AUTO" : "MANUAL");
    LOG_INFO_CM33NS("[HEALTH_FLASH] HR session: active=%d, samples=%u\r\n",
           hr_session.is_active, hr_session.sample_count);
    LOG_INFO_CM33NS("[HEALTH_FLASH] SpO2 session: active=%d, value=%d\r\n",
           spo2_session.is_active, spo2_session.spo2_value);
    LOG_INFO_CM33NS("[HEALTH_FLASH] Dirty: manual=%d, auto=%d\r\n",
           manual_data_dirty, auto_data_dirty);
    LOG_INFO_CM33NS("[HEALTH_FLASH] =====================\r\n\r\n");
}

uint16_t health_data_flash_get_manual_hr_count(void)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) return 0;
    return sram->header.hr_entry_count;
}

uint16_t health_data_flash_get_manual_spo2_count(void)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) return 0;
    return sram->header.spo2_entry_count;
}

uint16_t health_data_flash_get_auto_hr_count(void)
{
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    if (!auto_monitor_data_is_valid(sram)) return 0;
    return sram->header.hr_entry_count;
}

uint16_t health_data_flash_get_auto_spo2_count(void)
{
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    if (!auto_monitor_data_is_valid(sram)) return 0;
    return sram->header.spo2_entry_count;
}

/*******************************************************************************
 * 静态函数实现
 ******************************************************************************/

static uint32_t get_current_utc_sec(void)
{
    ts_source_t dummy;
    return get_current_utc_sec_with_source(&dummy);
}

uint32_t get_current_utc_sec_with_source(ts_source_t *out_source)
{
    if (out_source == NULL) return 0;
    
    /* 1. 尝试从 SRAM 读取 CM55 同步的 UTC 时间 */
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    if (utc != NULL && utc_time_is_valid(utc)) {
        *out_source = TS_SOURCE_SRAM_UTC;
        printf("[HEALTH_FLASH] TS source resolved: SRAM_UTC, utc_sec=%lu\r\n", (unsigned long)utc->utc_sec);
        return utc->utc_sec;
    }
    
    /* 2. Fallback: 用 RTC 本地时间计算 epoch */
    cy_stc_rtc_config_t curr_time;
    if (clock_cm33ns_get_time(&curr_time) != CY_RSLT_SUCCESS) {
        LOG_ERROR_CM33NS("[HEALTH_FLASH] clock_cm33ns_get_time failed\r\n");
        *out_source = TS_SOURCE_UNKNOWN;
        return 0;
    }
    
    struct tm timeinfo;
    timeinfo.tm_sec = curr_time.sec;
    timeinfo.tm_min = curr_time.min;
    timeinfo.tm_hour = curr_time.hour;
    timeinfo.tm_mday = curr_time.date;
    timeinfo.tm_mon = curr_time.month - 1;
    timeinfo.tm_year = curr_time.year + 100;
    
    time_t local_epoch = rtc_to_epoch(&timeinfo);
    if (local_epoch <= 0) {
        LOG_ERROR_CM33NS("[HEALTH_FLASH] rtc_to_epoch failed\r\n");
        *out_source = TS_SOURCE_UNKNOWN;
        return 0;
    }
    
    /* 2a. 若 SRAM 中时区偏移仍有效（hibernate 后 utc_sec 被清零但 tz_offset 保留），
     *     用 local_epoch - tz_offset 推算 UTC，避免将本地时间直接当作 UTC */
    if (utc != NULL && utc_time_tz_offset_is_valid(utc)) {
        int16_t tz_offset = utc->timezone_offset_sec;
        time_t estimated_utc = local_epoch - tz_offset;
        *out_source = TS_SOURCE_RTC_FALLBACK;
        printf("[HEALTH_FLASH] SRAM UTC invalid, using RTC fallback with tz_offset=%d, utc_sec=%lu\r\n", (int)tz_offset, (unsigned long)estimated_utc);
        return (uint32_t)estimated_utc;
    }
    
    /* 2b. SRAM 完全无效（magic 也不对），只能返回本地 epoch（无 TZ 信息） */
    *out_source = TS_SOURCE_UNKNOWN;
    printf("[HEALTH_FLASH] SRAM UTC completely invalid, using raw local epoch, utc_sec=%lu\r\n", (unsigned long)local_epoch);
    return (uint32_t)local_epoch;
}

static void start_hr_session(void)
{
    memset(&hr_session, 0, sizeof(hr_session));
    hr_session.utc_sec = get_current_utc_sec_with_source(&hr_session.ts_source);
    hr_session.minute_start_utc = hr_session.utc_sec;  /* 第一个60秒区间开始时刻 */
    hr_session.min_hr = 255;
    hr_session.is_active = true;
}

static void start_spo2_session(void)
{
    memset(&spo2_session, 0, sizeof(spo2_session));
    spo2_session.utc_sec = get_current_utc_sec_with_source(&spo2_session.ts_source);
    spo2_session.is_active = true;
}

static cy_rslt_t save_manual_hr_to_sram_with_ts(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr,
                                                    uint32_t utc_sec, ts_source_t ts_source)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (sram == NULL) return CY_RSLT_TYPE_ERROR;
    
    if (!history_data_is_valid(sram)) {
        init_single_sram();
    }
    
    __DMB();
    
    uint8_t count = sram->header.hr_entry_count;
    sram_hr_entry_t new_entry = {
        .utc_sec = utc_sec,
        .avg_hr = avg_hr,
        .min_hr = min_hr,
        .max_hr = max_hr,
        .ts_source = ts_source
    };
    printf("[HEALTH_FLASH] save_manual_hr_with_ts: utc=%lu, ts_source=%d\r\n",
           (unsigned long)new_entry.utc_sec, new_entry.ts_source);
    
    if (count < HISTORY_SRAM_HR_ENTRIES) {
        sram->hr_entries[count] = new_entry;
        sram->header.hr_entry_count++;
    } else {
        /* 已满，移位覆盖最旧的 */
        for (int i = 0; i < HISTORY_SRAM_HR_ENTRIES - 1; i++) {
            sram->hr_entries[i] = sram->hr_entries[i + 1];
        }
        sram->hr_entries[HISTORY_SRAM_HR_ENTRIES - 1] = new_entry;
    }
    
    manual_data_dirty = true;
    __DMB();
    return CY_RSLT_SUCCESS;
}

static cy_rslt_t save_manual_hr_to_sram(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr)
{
    return save_manual_hr_to_sram_with_ts(avg_hr, min_hr, max_hr,
                                          hr_session.utc_sec, hr_session.ts_source);
}

static cy_rslt_t save_manual_spo2_to_sram(uint8_t spo2_value, uint8_t avg_hr)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (sram == NULL) return CY_RSLT_TYPE_ERROR;
    
    if (!history_data_is_valid(sram)) {
        init_single_sram();
    }
    
    __DMB();
    
    uint8_t count = sram->header.spo2_entry_count;
    sram_spo2_entry_t new_entry = {
        .utc_sec = spo2_session.utc_sec,
        .spo2_value = spo2_value,
        .ts_source = spo2_session.ts_source,
        .reserved = {0, 0}
    };
    printf("[HEALTH_FLASH] save_manual_spo2: utc=%lu, ts_source=%d\r\n", (unsigned long)new_entry.utc_sec, new_entry.ts_source);
    
    if (count < HISTORY_SRAM_SPO2_ENTRIES) {
        sram->spo2_entries[count] = new_entry;
        sram->header.spo2_entry_count++;
    } else {
        for (int i = 0; i < HISTORY_SRAM_SPO2_ENTRIES - 1; i++) {
            sram->spo2_entries[i] = sram->spo2_entries[i + 1];
        }
        sram->spo2_entries[HISTORY_SRAM_SPO2_ENTRIES - 1] = new_entry;
    }
    
    manual_data_dirty = true;
    __DMB();
    return CY_RSLT_SUCCESS;
}

static cy_rslt_t save_auto_hr_to_sram(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr)
{
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    if (sram == NULL) return CY_RSLT_TYPE_ERROR;
    
    if (!auto_monitor_data_is_valid(sram)) {
        init_auto_sram();
    }
    
    __DMB();
    
    auto_hr_entry_t new_entry = {
        .utc_sec = hr_session.utc_sec,
        .avg_hr = avg_hr,
        .min_hr = min_hr,
        .max_hr = max_hr,
        .ts_source = hr_session.ts_source
    };
    printf("[HEALTH_FLASH] save_auto_hr: utc=%lu, ts_source=%d\r\n", (unsigned long)new_entry.utc_sec, new_entry.ts_source);
    
    uint16_t idx = sram->header.hr_current_idx;
    sram->hr_entries[idx] = new_entry;
    sram->header.hr_current_idx = (idx + 1) % AUTO_HR_MAX_ENTRIES;
    
    if (sram->header.hr_entry_count < AUTO_HR_MAX_ENTRIES) {
        sram->header.hr_entry_count++;
    }
    
    auto_data_dirty = true;
    __DMB();
    return CY_RSLT_SUCCESS;
}

/**
 * @brief 直接保存自动心率值到SRAM自动区的底层实现（不获取 mutex）
 * @note 调用方必须已持有 data_mutex
 */
static cy_rslt_t save_auto_hr_to_sram_with_ts_impl(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr,
                                                    uint32_t utc_sec, ts_source_t ts_source)
{
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    if (sram == NULL) return CY_RSLT_TYPE_ERROR;
    
    if (!auto_monitor_data_is_valid(sram)) {
        init_auto_sram();
    }
    
    __DMB();
    
    auto_hr_entry_t new_entry = {
        .utc_sec = utc_sec,
        .avg_hr = avg_hr,
        .min_hr = min_hr,
        .max_hr = max_hr,
        .ts_source = ts_source
    };
    printf("[HEALTH_FLASH] save_auto_hr_with_ts_impl: utc=%lu, ts_source=%d\r\n", (unsigned long)new_entry.utc_sec, new_entry.ts_source);
    
    uint16_t idx = sram->header.hr_current_idx;
    sram->hr_entries[idx] = new_entry;
    sram->header.hr_current_idx = (idx + 1) % AUTO_HR_MAX_ENTRIES;
    
    if (sram->header.hr_entry_count < AUTO_HR_MAX_ENTRIES) {
        sram->header.hr_entry_count++;
    }
    
    auto_data_dirty = true;
    __DMB();
    return CY_RSLT_SUCCESS;
}

/**
 * @brief 直接保存自动心率值到SRAM自动区（公共接口，自动获取 mutex）
 * @note 供外部模块（如 pah831x_drv.c）跨文件调用
 */
cy_rslt_t health_data_flash_save_auto_hr_with_ts(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr,
                                                   uint32_t utc_sec, ts_source_t ts_source)
{
    if (data_mutex == NULL) return CY_RSLT_TYPE_ERROR;
    if (xSemaphoreTake(data_mutex, portMAX_DELAY) != pdTRUE) return CY_RSLT_TYPE_ERROR;
    
    cy_rslt_t result = save_auto_hr_to_sram_with_ts_impl(avg_hr, min_hr, max_hr, utc_sec, ts_source);
    
    xSemaphoreGive(data_mutex);
    return result;
}

static cy_rslt_t save_auto_spo2_to_sram(uint8_t spo2_value)
{
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    if (sram == NULL) return CY_RSLT_TYPE_ERROR;
    
    if (!auto_monitor_data_is_valid(sram)) {
        init_auto_sram();
    }
    
    __DMB();
    
    auto_spo2_entry_t new_entry = {
        .utc_sec = spo2_session.utc_sec,
        .spo2_value = spo2_value,
        .ts_source = spo2_session.ts_source
    };
    printf("[HEALTH_FLASH] save_auto_spo2: utc=%lu, ts_source=%d\r\n", (unsigned long)new_entry.utc_sec, new_entry.ts_source);
    
    uint16_t idx = sram->header.spo2_current_idx;
    sram->spo2_entries[idx] = new_entry;
    sram->header.spo2_current_idx = (idx + 1) % AUTO_SPO2_MAX_ENTRIES;
    
    if (sram->header.spo2_entry_count < AUTO_SPO2_MAX_ENTRIES) {
        sram->header.spo2_entry_count++;
    }
    
    auto_data_dirty = true;
    __DMB();
    return CY_RSLT_SUCCESS;
}

static void init_single_sram(void)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (sram == NULL) return;
    
    volatile uint8_t *p = (volatile uint8_t *)sram;
    for (size_t i = 0; i < sizeof(history_shared_memory_t); i++) {
        p[i] = 0;
    }
    
    sram->header.magic = HISTORY_DATA_MAGIC_VALID;
    sram->header.version = HISTORY_DATA_VERSION;
    sram->header.hr_entry_count = 0;
    sram->header.spo2_entry_count = 0;
    
    __DMB();
}

static void init_auto_sram(void)
{
    auto_monitor_shared_memory_t *sram = (auto_monitor_shared_memory_t *)SRAM_GET_ADDR(SRAM_OFFSET_AUTO_MONITOR);
    if (sram == NULL) return;
    
    volatile uint8_t *p = (volatile uint8_t *)sram;
    for (size_t i = 0; i < sizeof(auto_monitor_shared_memory_t); i++) {
        p[i] = 0;
    }
    
    sram->header.magic = AUTO_MONITOR_MAGIC_VALID;
    sram->header.version = AUTO_MONITOR_VERSION;
    sram->header.hr_entry_count = 0;
    sram->header.spo2_entry_count = 0;
    
    __DMB();
}
