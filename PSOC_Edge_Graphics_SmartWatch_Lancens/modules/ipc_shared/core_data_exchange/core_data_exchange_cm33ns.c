/*******************************************************************************
 * @file        core_data_exchange_cm33ns.c
 * @brief       CM33 NS 核心数据交换模块实现
 * @version     1.0.0
 * @date        2026-02-28
 ******************************************************************************/

#include "core_data_exchange_cm33ns.h"
#include "core_data_exchange_types.h"
#include "ipc_communication_cm33ns.h"
#include "cy_ipc_pipe.h"
#include "pah831x_drv.h"
#include "string.h"
#include <stdio.h>
#include <string.h>

/* 包含 main.h 以获取宏开关 */
#include "main.h"

/* PPG 工厂测试头文件 */
#include "pah831x_factory_test_v4.h"

/* 工厂测试结果 SRAM 共享 */
#include "factory_test_shared.h"

/* PPG 应用层控制 */
#include "ppg_app_cm33ns.h"

/* 跌倒检测算法头文件 */
#include "fall_algorithm_app_cm33ns.h"

/* 跌倒检测 SRAM 共享 */
#include "fall_detection_shared.h"

/* 健康数据 Flash 存储模块 */
#if ENABLE_USER_DATA_STORAGE
#include "health_data_flash_cm33ns.h"
#endif

#if ENABLE_IPC_WATCHDOG_cm33ns
#include "ipc_watchdog.h"      /* IPC 看门狗 */
#include "ipc_watchdog_pipe.h" /* IPC 看门狗独立通道 */
#include "watchdog_control.h"  /* 统一看门狗控制 */
#endif

#if ENABLE_WATCHDOG_cm33ns
#include "watchdog.h"          /* 硬件看门狗 */
#endif

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

static volatile bool g_initialized = false;
volatile bool g_connected = false;
static TaskHandle_t g_task_handle = NULL;

/* 接收缓存 */
static volatile uint8_t g_recv_cmd = 0;
static volatile uint32_t g_recv_value = 0;
static volatile bool g_msg_received = false;

/* 待发送 ACK */
static volatile bool g_need_send_ack = false;
static volatile uint8_t g_pending_ack_cmd = 0;
static volatile uint32_t g_pending_ack_data = 0;

/* 功耗状态 */
static volatile core_power_state_t g_power_state = CORE_POWER_STATE_HP;
static volatile bool g_power_state_synced = false;
static core_de_power_state_cb_t g_power_cb = NULL;
static uint16_t g_seq_num = 0;

/* PPG 控制 */
static core_de_ppg_control_cb_t g_ppg_control_cb = NULL;
static volatile bool g_first_hb_received = false;

/* 充电状态 */
static volatile bool g_is_charging = false;

/* 电池数据 */
static volatile uint16_t g_bat_soc = 0xFFFF;      /* 电池电量 (%)，0xFFFF=无效 */
static volatile uint16_t g_bat_voltage = 0xFFFF;  /* 电池电压 (mV)，0xFFFF=无效 */
static volatile bool g_bat_soc_updated = false;
static volatile bool g_bat_voltage_updated = false;

/* 工厂测试并发执行保护 */
static volatile bool factory_test_running = false;

//xiaomo---------------------------------------------------------------------------
/* 跌倒检测回调 */
static volatile bool g_fall_event_pending = false;
static volatile uint32_t g_fall_timestamp_ms = 0;

/*******************************************************************************
 * 跌倒检测回调函数 - 由 fall_algorithm_app_cm33ns 调用
 ******************************************************************************/
static void fall_detection_ipc_callback(fall_event_cm33ns_t event, uint32_t timestamp_ms)
{
    if (event == FALL_EVENT_DETECTED_cm33ns) 
    {
        printf("[IPC-CM33] Fall detected! ts=%lu ms\r\n", timestamp_ms);
        
        /* 调用 Snapshot 模块记录跌倒事件 */
        extern void snapshot_on_fall_detected(uint32_t fall_ts);
        snapshot_on_fall_detected(timestamp_ms);
        
        /* 写入 SRAM 共享数据（仅事件状态） */
        fall_detection_shared_t *sram = FALL_DETECTION_DATA_PTR;
        
        
        g_fall_event_pending = true;
        sram->magic[0] = 0x46; /* 'F' */
        sram->magic[1] = 0x44; /* 'D' */
        sram->version = FALL_DETECTION_VERSION;
        
        /* 写入事件数据 */
        sram->event.event_state = FALL_STATE_DETECTED;
        sram->event.fall_timestamp_ms = timestamp_ms;
        sram->event.detection_timestamp_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
        
        /* 标记数据就绪 */
        __DSB();
        sram->data_ready = 1;
        __DSB();
        
        /* 标记待发送 IPC 消息 */
        g_fall_timestamp_ms = timestamp_ms;
        
        printf("[IPC-CM33] Fall event recorded by Snapshot module, SRAM updated\r\n");
    }
}
//xiaomo---------------------------------------------------------------------------

/*******************************************************************************
 * 工厂测试辅助函数：判定单个值是否在范围内
 ******************************************************************************/
static bool factory_test_check_range(uint16_t value, uint16_t min, uint16_t max)
{
    return (value >= min) && (value <= max);
}

/*******************************************************************************
 * 工厂测试辅助函数：写入灰卡结果到 SRAM
 ******************************************************************************/
static void factory_test_write_grey_card_result(
    uint32_t touch_a, uint16_t *adc_data_a,
    uint32_t touch_b, uint16_t *adc_data_b,
    bool result_a, bool result_b)
{
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
    
    /* 清零灰卡相关字段，防止脏数据 */
    sram->grey_card_completed = 0;
    sram->grey_card_overall_result = 0;
    sram->grey_card_row_result = 0;
    memset((void *)&sram->grey_card_data[0][0], 0, 
           sizeof(sram->grey_card_data));
    
    sram->grey_card_overall_result = (result_a && result_b) ? 0 : 1;
    sram->grey_card_row_result = 0;
    
    /* 第 0 行: Touch (Side A) */
    sram->grey_card_data[GREY_CARD_ROW_TOUCH][0] = (float)touch_a;
    sram->grey_card_data[GREY_CARD_ROW_TOUCH][1] = 0.0f;
    if (!factory_test_check_range((uint16_t)touch_a, 1700, 7800)) {
        FACTORY_TEST_SET_ROW_FAIL(sram->grey_card_row_result, GREY_CARD_ROW_TOUCH);
    }
    
    /* 第 1-6 行: CH_A~C PPG1/2 ON/OFF (Side A) */
    int row = 1;
    for (int ch = 0; ch < 3; ch++) {  /* CH_A, CH_B, CH_C */
        for (int ppg = 0; ppg < 2; ppg++) {
            int idx = ch * 4 + ppg * 2;  /* adc_data 索引 */
            uint16_t on_val  = adc_data_a[idx];
            uint16_t off_val = adc_data_a[idx + 1];
            uint16_t diff_val = (on_val > off_val) ? (on_val - off_val) : 0;
            sram->grey_card_data[row][0] = (float)diff_val;
            sram->grey_card_data[row][1] = (float)off_val;
            if (!factory_test_check_range(diff_val, 7500, 30000) ||
                !factory_test_check_range(off_val, 31000, 32000)) {
                FACTORY_TEST_SET_ROW_FAIL(sram->grey_card_row_result, row);
            }
            row++;
        }
    }
    
    /* 第 7 行: Side A 结果汇总 */
    sram->grey_card_data[7][0] = result_a ? 1.0f : 0.0f;
    sram->grey_card_data[7][1] = 0.0f;
    if (!result_a) {
        FACTORY_TEST_SET_ROW_FAIL(sram->grey_card_row_result, 7);
    }
    
    /* 第 8-13 行: CH_D~F PPG1/2 ON/OFF (Side B)
     * pah831x_factory_test_Check_ADC 按全局通道号填充 adc_data：
     * A=0~3, B=4~7, C=8~11, D=12~15, E=16~19, F=20~23
     * Side B 对应 D~F，idx = ch*4 + ppg*2 才能正确读到 12~23
     */
    row = 8;
    for (int ch = 3; ch < 6; ch++) {  /* CH_D, CH_E, CH_F */
        for (int ppg = 0; ppg < 2; ppg++) {
            int idx = ch * 4 + ppg * 2;  /* D=12,14  E=16,18  F=20,22 */
            uint16_t on_val  = adc_data_b[idx];
            uint16_t off_val = adc_data_b[idx + 1];
            uint16_t diff_val = (on_val > off_val) ? (on_val - off_val) : 0;
            sram->grey_card_data[row][0] = (float)diff_val;
            sram->grey_card_data[row][1] = (float)off_val;
            if (!factory_test_check_range(diff_val, 7500, 30000) ||
                !factory_test_check_range(off_val, 31000, 32000)) {
                FACTORY_TEST_SET_ROW_FAIL(sram->grey_card_row_result, row);
            }
            row++;
        }
    }
    
    /* 第 14 行: Side B 结果汇总 */
    sram->grey_card_data[14][0] = result_b ? 1.0f : 0.0f;
    sram->grey_card_data[14][1] = 0.0f;
    if (!result_b) {
        FACTORY_TEST_SET_ROW_FAIL(sram->grey_card_row_result, 14);
    }
    
    /* 第 15-16 行: 时间戳占位 (CM55 后续填写) */
    sram->grey_card_data[15][0] = 0.0f;
    sram->grey_card_data[15][1] = 0.0f;
    sram->grey_card_data[16][0] = 0.0f;
    sram->grey_card_data[16][1] = 0.0f;
    
    /* 数据全部写入完成后，最后设置 completed 标志，防止 CM55 读到半成品 */
    __DSB();
    sram->grey_card_completed = 1;
    __DSB();
    
    printf("[FACTORY_TEST] Grey card result written to SRAM, overall=%s\r\n",
           (result_a && result_b) ? "PASS" : "FAIL");
}

/*******************************************************************************
 * 工厂测试辅助函数：写入漏光结果到 SRAM
 ******************************************************************************/
static void factory_test_write_leakage_result(
    uint32_t touch, uint16_t *adc_data, bool result)
{
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
    
    /* 清零漏光相关字段，防止脏数据 */
    sram->leakage_completed = 0;
    sram->leakage_overall_result = 0;
    sram->leakage_row_result = 0;
    memset((void *)&sram->leakage_data[0][0], 0, 
           sizeof(sram->leakage_data));
    
    sram->leakage_overall_result = result ? 0 : 1;
    sram->leakage_row_result = 0;
    
    /* 第 13 行: Overall 结果汇总 */
    sram->leakage_data[LEAKAGE_ROW_OVERALL][0] = result ? 1.0f : 0.0f;
    sram->leakage_data[LEAKAGE_ROW_OVERALL][1] = 0.0f;
    if (!result) {
        FACTORY_TEST_SET_ROW_FAIL(sram->leakage_row_result, LEAKAGE_ROW_OVERALL);
    }
    
    /* 第 0 行: Touch */
    sram->leakage_data[LEAKAGE_ROW_TOUCH][0] = (float)touch;
    sram->leakage_data[LEAKAGE_ROW_TOUCH][1] = 0.0f;
    if (!factory_test_check_range((uint16_t)touch, 0, 250)) {
        FACTORY_TEST_SET_ROW_FAIL(sram->leakage_row_result, LEAKAGE_ROW_TOUCH);
    }
    
    /* 第 1-12 行: CH_A~F PPG1/2 Diff/OFF */
    int row = 1;
    for (int ch = 0; ch < 6; ch++) {
        for (int ppg = 0; ppg < 2; ppg++) {
            int idx = ch * 4 + ppg * 2;
            uint16_t on_val  = adc_data[idx];
            uint16_t off_val = adc_data[idx + 1];
            uint16_t diff_val = (on_val > off_val) ? (on_val - off_val) : 0;
            sram->leakage_data[row][0] = (float)diff_val;
            sram->leakage_data[row][1] = (float)off_val;
            if (!factory_test_check_range(diff_val, 0, 400) ||
                !factory_test_check_range(off_val, 31000, 32000)) {
                FACTORY_TEST_SET_ROW_FAIL(sram->leakage_row_result, row);
            }
            row++;
        }
    }
    
    /* 数据全部写入完成后，最后设置 completed 标志 */
    __DSB();
    sram->leakage_completed = 1;
    __DSB();
    
    printf("[FACTORY_TEST] Leakage result written to SRAM, overall=%s\r\n",
           result ? "PASS" : "FAIL");
}

/*******************************************************************************
 * 发送消息（前向声明）
 ******************************************************************************/
static cy_rslt_t send_message(uint8_t msg_type, uint32_t data);

/*******************************************************************************
 * 工厂测试 One-shot 任务
 ******************************************************************************/
static void factory_test_onetime_task(void *pvParameters)
{
    uint8_t test_cmd = (uint8_t)((uint32_t)pvParameters);
    
    printf("[FACTORY_TEST] One-shot task start, cmd=%d\r\n", test_cmd);
    
    /* 暂停 PPG 上报，防止 I2C/PPG 寄存器冲突 */
    printf("[FACTORY_TEST] Pausing PPG report task...\r\n");
    ppg_app_stop_report_task();
    vTaskDelay(pdMS_TO_TICKS(600));  /* 等待 PPG 任务稳定停止 (覆盖 500ms 周期 + 余量) */
    
    if (test_cmd == FACTORY_TEST_CMD_GREY_CARD) {
        uint16_t adc_data_a[25] = {0};
        uint16_t adc_data_b[25] = {0};
        uint32_t touch_a = 0, touch_b = 0;
        
        printf("[PPG_TEST] Executing Gray Card Side A...\r\n");
        bool result_a = pah831x_factory_test_Check_ADC(
            Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED, &touch_a, adc_data_a);
        printf("[PPG_TEST] Gray Card Side A done, result=%s\r\n", result_a ? "PASS" : "FAIL");
        
        /* 调试打印：确认 adc_data_a 的内容和布局 */
        printf("[FACTORY_DEBUG] adc_data_a dump:\r\n");
        for (int i = 0; i < 24; i += 2) {
            printf("  [%02d]=%5u [%02d]=%5u\r\n", i, adc_data_a[i], i+1, adc_data_a[i+1]);
        }
        
        vTaskDelay(pdMS_TO_TICKS(50));  /* 短暂延时，让传感器稳定 */
        
        printf("[PPG_TEST] Executing Gray Card Side B...\r\n");
        bool result_b = pah831x_factory_test_Check_ADC(
            Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED, &touch_b, adc_data_b);
        printf("[PPG_TEST] Gray Card Side B done, result=%s\r\n", result_b ? "PASS" : "FAIL");
        
        /* 调试打印：确认 adc_data_b 的内容和布局 */
        printf("[FACTORY_DEBUG] adc_data_b dump:\r\n");
        for (int i = 0; i < 24; i += 2) {
            printf("  [%02d]=%5u [%02d]=%5u\r\n", i, adc_data_b[i], i+1, adc_data_b[i+1]);
        }
        
        /* 写入 SRAM */
        factory_test_write_grey_card_result(touch_a, adc_data_a, touch_b, adc_data_b, result_a, result_b);
        
    } else if (test_cmd == FACTORY_TEST_CMD_LEAKAGE) {
        uint16_t adc_data[25] = {0};
        uint32_t touch = 0;
        
        printf("[PPG_TEST] Executing Light Leak test...\r\n");
        bool result = pah831x_factory_test_Check_ADC(
            Light_Leak_Test_2_LED, &touch, adc_data);
        printf("[PPG_TEST] Light Leak test done, result=%s\r\n", result ? "PASS" : "FAIL");
        
        /* 写入 SRAM */
        factory_test_write_leakage_result(touch, adc_data, result);
    }
    
    /* 发送 IPC 通知 CM55 测试完成 */
    printf("[FACTORY_TEST] Sending IPC done notification...\r\n");
    send_message(CORE_MSG_FACTORY_TEST_DONE, (uint32_t)test_cmd);
    
    /* 恢复 PPG 上报 */
    printf("[FACTORY_TEST] Resuming PPG report task...\r\n");
    ppg_app_start_report_task();
    
    printf("[FACTORY_TEST] One-shot task done, delete self\r\n");
    factory_test_running = false;
    vTaskDelete(NULL);
}

/*******************************************************************************
 * ISR 回调 - 立即复制数据
 ******************************************************************************/
static void ipc_callback(uint32_t *msgData)
{
    if (msgData == NULL) return;
    
    /* 关键修复：立即复制到本地变量，避免指针失效 */
    uint32_t word0 = msgData[0];
    uint32_t word1 = msgData[1];
    
    /* DEBUG: 打印 msgData[0] 检查 release mask */
    //CORE_DE_LOG_DEBUG("RX 0x%08X 0x%08X", word0, word1);
    
    g_recv_cmd = ipc_unpack_cmd(word1);
    g_recv_value = word1;  /* 使用复制的值 */
    g_msg_received = true;
}

/*******************************************************************************
 * 发送消息
 ******************************************************************************/
static cy_rslt_t send_message(uint8_t msg_type, uint32_t data)
{
    uint32_t msg_buffer[2];
    ipc_pack_msg(msg_buffer, CM55_IPC_CLIENT_ID, CY_IPC_CYPIPE_CHAN_MASK_EP1, msg_type, data);
    
    CORE_DE_LOG_DEBUG("TX cmd=%d", msg_type);
    
    for (int retry = 0; retry < 10; retry++) {
        cy_en_ipc_pipe_status_t status = Cy_IPC_Pipe_SendMessage(
            CM55_IPC_EP_ADDR, CM33_IPC_EP_ADDR, (void *)msg_buffer, NULL);
        
        if (status == CY_IPC_PIPE_SUCCESS) {
            CORE_DE_LOG_DEBUG("TX OK");
            vTaskDelay(pdMS_TO_TICKS(50));  /* 发送成功后延时，让通道完成release */
            return CY_RSLT_SUCCESS;
        }
        
        if (status == CY_IPC_PIPE_ERROR_SEND_BUSY) {
            CORE_DE_LOG_DEBUG("TX BUSY");
            vTaskDelay(pdMS_TO_TICKS(100));
        } else {
            CORE_DE_LOG_ERROR("TX ERR=%d", status);
            return CY_RSLT_TYPE_ERROR;
        }
    }
    
    CORE_DE_LOG_ERROR("TX FAIL");
    return CY_RSLT_TYPE_ERROR;
}

/*******************************************************************************
 * 任务函数
 ******************************************************************************/
static void core_data_exchange_task(void *pvParameters)
{
    uint32_t task_start_tick = xTaskGetTickCount();
    printf("[CORE_DE_CM33] Task start, tick=%lu\r\n", task_start_tick);
    CORE_DE_LOG_INFO("Start");
    
    ipc_communication_cm33ns_init();
    Cy_IPC_Pipe_RegisterCallback(CM33_IPC_EP_ADDR, ipc_callback, CM33_IPC_CLIENT_ID);
    
    CORE_DE_LOG_INFO("Ready");

    for (;;) {
        /* 先处理待发送的 ACK（延迟回复，避免死锁） */
        if (g_need_send_ack) {
            g_need_send_ack = false;
            vTaskDelay(pdMS_TO_TICKS(100));  /* 延迟100ms再回复 */
    CORE_DE_LOG_DEBUG("ACK");
            send_message(g_pending_ack_cmd, g_pending_ack_data);
        }

        /* 处理跌倒事件上报 */
        if (g_fall_event_pending) {
            g_fall_event_pending = false;
            
            /* 打包跌倒事件消息 */
            uint32_t fall_msg_data = core_pack_fall_event(FALL_EVENT_DETECTED, g_fall_timestamp_ms);
            
            printf("[IPC-CM33] Sending FALL_DETECT IPC message\r\n");
            cy_rslt_t result = send_message(CORE_MSG_FALL_DETECT, fall_msg_data);
            
            if (result == CY_RSLT_SUCCESS) {
                printf("[IPC-CM33] FALL_DETECT IPC sent successfully\r\n");
            } else {
                printf("[IPC-CM33] FALL_DETECT IPC send FAILED\r\n");
            }
        }

        /* 处理接收到的消息 */
        if (g_msg_received) {
            g_msg_received = false;
            uint8_t cmd = g_recv_cmd;
            uint32_t value = g_recv_value;
            
            switch (cmd) {
                case CORE_MSG_HEARTBEAT:
                    /* [方案A] 看门狗心跳已迁移到独立 IPC 通道 (CH6/CH14)，
                     * 业务通道的 CORE_MSG_HEARTBEAT 仅保留用于连接检测和 ACK。
                     * ipc_wdog_feed() 已由 ipc_watchdog_pipe_cm33ns.c 的 ISR 处理。
                     */
                    g_connected = true;
                    if (!g_first_hb_received) {
                        g_first_hb_received = true;
                        uint32_t first_hb_tick = xTaskGetTickCount();
                        printf("[CORE_DE_CM33] First HB received, tick=%lu, elapsed_since_task_start=%lu ms\r\n", first_hb_tick, first_hb_tick - task_start_tick);
                    }
                    CORE_DE_LOG_INFO("HB#%lu", ipc_unpack_data(value));
                    /* 标记需要延迟回复 ACK */
                    g_pending_ack_cmd = CORE_MSG_ACK;
                    g_pending_ack_data = ipc_unpack_data(value);
                    g_need_send_ack = true;
                    break;

                case CORE_MSG_ACK:
                    g_connected = true;
                    CORE_DE_LOG_DEBUG("ACK");
                    break;

                case CORE_MSG_POWER_STATE:
                    {
                        core_power_state_t new_state = core_get_power_state_new(value);
                        core_power_state_t old_state = core_get_power_state_old(value);
                        uint8_t uart_divider = core_get_uart_divider_from_value(value);

                        CORE_DE_LOG_INFO("PS %d->%d d=%d", old_state, new_state, uart_divider);

                        g_power_state = new_state;
                        g_power_state_synced = true;

                        if (g_power_cb != NULL) {
                            g_power_cb(new_state, old_state, uart_divider);
                        }

                        /* 标记需要延迟回复 ACK */
                        g_pending_ack_cmd = CORE_MSG_ACK;
                        g_pending_ack_data = ipc_unpack_data(value);
                        g_need_send_ack = true;
                    }
                    break;

                case CORE_MSG_WDOG_PAUSE:
                    CORE_DE_LOG_INFO("WDOG_PAUSE");
#if ENABLE_WATCHDOG_cm33ns && ENABLE_IPC_WATCHDOG_cm33ns
                    /* 使用嵌套计数器暂停硬件 WDT */
                    wdt_pause();
                    CORE_DE_LOG_INFO("HW WDT OFF (depth=%d)", wdt_get_pause_depth());
                    ipc_wdog_pause();
#elif ENABLE_IPC_WATCHDOG_cm33ns
                    ipc_wdog_pause();
#elif ENABLE_WATCHDOG_cm33ns
                    /* 使用嵌套计数器暂停硬件 WDT */
                    wdt_pause();
                    CORE_DE_LOG_INFO("HW WDT OFF (depth=%d)", wdt_get_pause_depth());
#endif
                    break;

                case CORE_MSG_WDOG_RESUME:
                    CORE_DE_LOG_INFO("WDOG_RESUME");
#if ENABLE_WATCHDOG_cm33ns && ENABLE_IPC_WATCHDOG_cm33ns
                    /* 使用嵌套计数器恢复硬件 WDT */
                    wdt_resume();
                    CORE_DE_LOG_INFO("HW WDT ON (depth=%d)", wdt_get_pause_depth());
                    ipc_wdog_resume();
#elif ENABLE_IPC_WATCHDOG_cm33ns
                    ipc_wdog_resume();
#elif ENABLE_WATCHDOG_cm33ns
                    /* 使用嵌套计数器恢复硬件 WDT */
                    wdt_resume();
                    CORE_DE_LOG_INFO("HW WDT ON (depth=%d)", wdt_get_pause_depth());
#endif
                    break;

                case CORE_MSG_BAT_SOC_RSP:
                    g_bat_soc = (uint16_t)ipc_unpack_data(value);
                    g_bat_soc_updated = true;
                    CORE_DE_LOG_INFO("[IPCE33] BAT_SOC=%u%%", g_bat_soc);
                    break;

                case CORE_MSG_BAT_VOLTAGE_RSP:
                    g_bat_voltage = (uint16_t)ipc_unpack_data(value);
                    g_bat_voltage_updated = true;
                    CORE_DE_LOG_INFO("[IPCE33] BAT_V=%umV", g_bat_voltage);
                    break;

                case CORE_MSG_CHARGER_STATUS:
                    {
                        g_is_charging = (ipc_unpack_data(value) != 0);
                        CORE_DE_LOG_INFO("[IPCE33] CHARGER status=%d", (int)g_is_charging);

                        if (factory_test_running) {
                            CORE_DE_LOG_INFO("[IPCE33] Charger status change ignored: factory test running");
                            break;
                        }

                        if (g_is_charging) {
                            pah831x_drv_pause_auto_health(PAUSE_REASON_CHARGING);
                            CORE_DE_LOG_INFO("[IPCE33] Auto health paused (charging)");
                        } else {
                            extern void pah831x_drv_resume_auto_health(void);
                            pah831x_drv_resume_auto_health();
                            CORE_DE_LOG_INFO("[IPCE33] Auto health resumed (charger removed)");
                        }
                    }
                    break;

                case CORE_MSG_PPG_CONTROL:
                    {
                        uint8_t ppg_cmd = core_unpack_ppg_control(value);
                        CORE_DE_LOG_INFO("[PPG-DEBUG] RX value=0x%08X, unpacked ppg_cmd=%d", value, ppg_cmd);

                        if (factory_test_running) {
                            CORE_DE_LOG_INFO("[PPG-DEBUG] PPG control ignored: factory test running");
                            /* 仍回复 ACK，避免 CM55 侧超时等待 */
                            g_pending_ack_cmd = CORE_MSG_PPG_ACK;
                            g_pending_ack_data = ppg_cmd;
                            g_need_send_ack = true;
                            break;
                        }

                        if (g_ppg_control_cb != NULL) {
                            g_ppg_control_cb(ppg_cmd);
                        }

                        /* 回复 ACK */
                        g_pending_ack_cmd = CORE_MSG_PPG_ACK;
                        g_pending_ack_data = ppg_cmd;
                        g_need_send_ack = true;
                    }
                    break;

                case CORE_MSG_AUTO_HEALTH_PAUSE:
                    {
                        printf("[IPC-CM33] RX AUTO_HEALTH_PAUSE command\r\n");
                        if (factory_test_running) {
                            printf("[IPC-CM33] AUTO_HEALTH_PAUSE ignored: factory test running\r\n");
                            break;
                        }
                        pah831x_drv_pause_auto_health(PAUSE_REASON_OTA);
                    }
                    break;

                case CORE_MSG_AUTO_HEALTH_RESUME:
                    {
                        printf("[IPC-CM33] RX AUTO_HEALTH_RESUME command\r\n");
                        if (factory_test_running) {
                            printf("[IPC-CM33] AUTO_HEALTH_RESUME ignored: factory test running\r\n");
                            break;
                        }
                        extern void pah831x_drv_resume_auto_health(void);
                        pah831x_drv_resume_auto_health();
                    }
                    break;

                case CORE_MSG_FACTORY_TEST:
                    {
                        uint8_t test_cmd = (uint8_t)ipc_unpack_data(value);
                        CORE_DE_LOG_INFO("RX FACTORY_TEST cmd=%d", test_cmd);
                        
                        if (factory_test_running) {
                            CORE_DE_LOG_INFO("Factory test already running, ignore duplicate trigger");
                            break;
                        }
                        factory_test_running = true;
                        
                        BaseType_t result = xTaskCreate(
                            factory_test_onetime_task,
                            "FactoryTest",
                            1024,  /* 1024 words = 4KB 栈 */
                            (void *)(uint32_t)test_cmd,
                            tskIDLE_PRIORITY + 1,
                            NULL
                        );
                        
                        if (result != pdPASS) {
                            CORE_DE_LOG_ERROR("Factory test task create FAIL");
                            factory_test_running = false;
                        }
                    }
                    break;

                case CORE_MSG_HEALTH_DATA_SAVE:
                    {
                        printf("[IPC-CM33] RX HEALTH_DATA_SAVE command\r\n");
                        
#if ENABLE_USER_DATA_STORAGE
                        /* 检查是否有未保存的数据 */
                        bool is_dirty = health_data_flash_is_dirty();
                        printf("[IPC-CM33] Health data dirty flag: %d\r\n", is_dirty);
                        
#if ENABLE_IPC_WATCHDOG_cm33ns
                        /* 【关键】暂停 IPC 看门狗，防止 Flash 写入期间超时复位 */
                        printf("[IPC-CM33] Pausing IPC watchdog for flash save...\r\n");
                        ipc_wdog_pause();
#endif
                        
                        /* 执行紧急保存 */
                        cy_rslt_t save_result = health_data_flash_emergency_save();
                        
#if ENABLE_IPC_WATCHDOG_cm33ns
                        /* 【关键】不恢复 IPC 看门狗，防止系统进入 hibernate 前触发复位
                         * 如果是正常保存后恢复，由心跳机制自然恢复
                         * 如果是 hibernate 前的保存，系统即将停止，无需恢复
                         */
                        printf("[IPC-CM33] IPC watchdog stays paused for hibernate/safety\r\n");
                        /* ipc_wdog_resume(); // 注释掉，不在此处恢复 */
#endif
                        
                        /* 回复 ACK，携带保存结果 */
                        g_pending_ack_cmd = CORE_MSG_HEALTH_DATA_ACK;
                        g_pending_ack_data = (save_result == CY_RSLT_SUCCESS) ? 0 : 1;
                        g_need_send_ack = true;
                        
                        printf("[IPC-CM33] Emergency save result=%lu, sending ACK\r\n", save_result);
#else
                        /* 健康数据存储未启用，回复失败 */
                        g_pending_ack_cmd = CORE_MSG_HEALTH_DATA_ACK;
                        g_pending_ack_data = 1;  /* 1 = 失败 */
                        g_need_send_ack = true;
                        
                        printf("[IPC-CM33] User data storage not enabled, send fail ACK\r\n");
#endif
                    }
                    break;
//xiaomo---------------------------------------------------------------------------
                    //用户取消跌倒检测消息
                case CORE_MSG_FALL_CANCEL:
                    {
                        printf("[IPC-CM33] RX FALL_CANCEL command\r\n"); //用户取消跌倒检测
                        
                        /* 调用 Snapshot 模块的取消函数 */
                        extern void snapshot_user_cancel(void);
                        snapshot_user_cancel();
                        
                        /* 调用跌倒检测模块的取消函数 */
                        fall_algorithm_user_cancel();
                        
                        /* 更新 SRAM 状态 */
                        fall_detection_shared_t *sram = FALL_DETECTION_DATA_PTR;
                        if (FALL_DETECTION_IS_VALID(sram)) 
                        {
                            // 更新 SRAM 状态为用户取消
                            sram->event.event_state = FALL_STATE_USER_CANCELLED;
                            __DSB();    // 确保写入完成
                        }
                        
                        /* 回复 ACK */
                        g_pending_ack_cmd = CORE_MSG_FALL_CANCEL_ACK;   // 回复成功
                        g_pending_ack_data = 0;                         // 0 = 成功
                        g_need_send_ack = true;                         // 标记需要发送 ACK 
                        
                        printf("[IPC-CM33] Fall cancelled via Snapshot module, ACK sent\r\n");
                    }
                    break;
                    //用户确认跌倒检测消息
                case CORE_MSG_FALL_CONFIRM:
                    {
                        printf("[IPC-CM33] RX FALL_CONFIRM command\r\n"); //用户确认跌倒检测
                        
                        /* 调用 Snapshot 模块的确认函数 */
                        extern void snapshot_user_confirm(void);
                        snapshot_user_confirm();
                        
                        /* 调用跌倒检测模块的确认函数 */
                        fall_algorithm_user_confirm();
                        
                        /* 更新 SRAM 状态 */
                        fall_detection_shared_t *sram = FALL_DETECTION_DATA_PTR;
                        if (FALL_DETECTION_IS_VALID(sram)) 
                        {
                            // 更新 SRAM 状态为用户确认
                            sram->event.event_state = FALL_STATE_USER_CONFIRMED;
                            __DSB();    // 确保写入完成
                        }
                        
                        /* 回复 ACK */
                        g_pending_ack_cmd = CORE_MSG_FALL_CONFIRM_ACK;   // 回复成功
                        g_pending_ack_data = 0;                         // 0 = 成功
                        g_need_send_ack = true;                         // 标记需要发送 ACK 
                        
                        printf("[IPC-CM33] Fall confirmed via Snapshot module, ACK sent\r\n");
                    }
                    break;
//xiaomo---------------------------------------------------------------------------
                
                default:
                    CORE_DE_LOG_ERROR("Bad cmd=%d", cmd);
                    break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/*******************************************************************************
 * 初始化函数
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm33ns_init(void)
{
    if (g_initialized) {
        return CY_RSLT_SUCCESS;
    }

#if ENABLE_IPC_WATCHDOG_cm33ns
    /* 初始化 IPC 看门狗（超时 15 秒） */
    CORE_DE_LOG_INFO("Init IPCDOG...");
    cy_rslt_t wdog_result = ipc_wdog_init(IPC_WATCHDOG_TIMEOUT_SEC);
    if (wdog_result != CY_RSLT_SUCCESS) {
        CORE_DE_LOG_ERROR("IPCDOG init FAIL");
        /* 看门狗初始化失败不阻塞 IPC 功能，继续初始化 */
    } else {
        CORE_DE_LOG_INFO("IPCDOG init OK");
    }

    /* 初始化 IPC 看门狗独立通道（方案A：CH6/CH14，避免业务通道 BUSY 冲突） */
    CORE_DE_LOG_INFO("Init WDOG Pipe...");
    cy_rslt_t wdog_pipe_result = ipc_watchdog_pipe_cm33_init();
    if (wdog_pipe_result != CY_RSLT_SUCCESS) {
        CORE_DE_LOG_ERROR("WDOG Pipe init FAIL");
    } else {
        CORE_DE_LOG_INFO("WDOG Pipe init OK");
    }
#else
    CORE_DE_LOG_INFO("IPCDOG OFF");
#endif

    BaseType_t result = xTaskCreate(
        core_data_exchange_task,
        CORE_DE_CM33_TASK_NAME,
        CORE_DE_CM33_TASK_STACK_SIZE,
        NULL,
        CORE_DE_CM33_TASK_PRIORITY,
        &g_task_handle
    );

    if (result != pdPASS) {
        return CY_RSLT_TYPE_ERROR;
    }
    
//xiaomo---------------------------------------------------------------------------
    /* 注册跌倒检测回调 */
    bool cb_result = fall_algorithm_register_callback(fall_detection_ipc_callback);
    if (cb_result) {
        CORE_DE_LOG_INFO("Fall detection callback registered");
    } else {
        CORE_DE_LOG_ERROR("Fall detection callback register FAILED");
    }

    g_initialized = true;
    return CY_RSLT_SUCCESS;
}
//xiaomo---------------------------------------------------------------------------

bool core_data_exchange_cm33ns_is_connected(void)
{
    return g_connected;
}

cy_rslt_t core_data_exchange_cm33ns_register_power_cb(core_de_power_state_cb_t cb)
{
    if (cb == NULL) return CY_RSLT_TYPE_ERROR;
    g_power_cb = cb;
    return CY_RSLT_SUCCESS;
}

cy_rslt_t core_data_exchange_cm33ns_register_ppg_control_cb(core_de_ppg_control_cb_t cb)
{
    if (cb == NULL) return CY_RSLT_TYPE_ERROR;
    g_ppg_control_cb = cb;
    return CY_RSLT_SUCCESS;
}

core_power_state_t core_data_exchange_cm33ns_get_power_state(void)
{
    return g_power_state;
}

bool core_data_exchange_cm33ns_is_power_state_synced(void)
{
    return g_power_state_synced;
}

cy_rslt_t core_data_exchange_cm33ns_request_power_state(void)
{
    return send_message(CORE_MSG_POWER_REQ, 0);
}

/*******************************************************************************
 * 电池信息接口实现
 * 
 * 使用流程（以获取电量为例）：
 *   1. 调用 core_data_exchange_cm33ns_request_bat_soc() 发送请求
 *   2. 等待 CM55 响应（通常几ms到几十ms）
 *   3. 调用 core_data_exchange_cm33ns_is_bat_soc_updated() 检查是否收到
 *   4. 调用 core_data_exchange_cm33ns_get_bat_soc() 获取数值
 * 
 * 示例代码：
 *   // 请求电量
 *   core_data_exchange_cm33ns_request_bat_soc();
 *   
 *   // 等待响应（轮询方式）
 *   for (int i = 0; i < 100; i++) {
 *       if (core_data_exchange_cm33ns_is_bat_soc_updated()) {
 *           uint16_t soc = core_data_exchange_cm33ns_get_bat_soc();
 *           printf("Battery: %u%%\n", soc);
 *           break;
 *       }
 *       vTaskDelay(pdMS_TO_TICKS(10));
 *   }
 ******************************************************************************/

/* 请求电池电量，发送后清除更新标志 */
cy_rslt_t core_data_exchange_cm33ns_request_bat_soc(void)
{
    g_bat_soc_updated = false;
    return send_message(CORE_MSG_BAT_SOC_REQ, 0);
}

/* 请求电池电压，发送后清除更新标志 */
cy_rslt_t core_data_exchange_cm33ns_request_bat_voltage(void)
{
    g_bat_voltage_updated = false;
    return send_message(CORE_MSG_BAT_VOLTAGE_REQ, 0);
}

/* 获取最新电池电量 (%), 0xFFFF=无效 */
uint16_t core_data_exchange_cm33ns_get_bat_soc(void)
{
    return g_bat_soc;
}

/* 获取最新电池电压 (mV), 0xFFFF=无效 */
uint16_t core_data_exchange_cm33ns_get_bat_voltage(void)
{
    return g_bat_voltage;
}

/* 检查电量是否更新，读取后自动清除标志 */
bool core_data_exchange_cm33ns_is_bat_soc_updated(void)
{
    bool updated = g_bat_soc_updated;
    g_bat_soc_updated = false;
    return updated;
}

/* 检查电压是否更新，读取后自动清除标志 */
bool core_data_exchange_cm33ns_is_bat_voltage_updated(void)
{
    bool updated = g_bat_voltage_updated;
    g_bat_voltage_updated = false;
    return updated;
}

/* 获取当前充电状态 */
bool core_data_exchange_cm33ns_is_charging(void)
{
    return g_is_charging;
}
