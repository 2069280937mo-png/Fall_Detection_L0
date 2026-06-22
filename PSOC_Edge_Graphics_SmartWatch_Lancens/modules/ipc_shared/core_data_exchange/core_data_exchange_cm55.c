/*******************************************************************************
 * @file        core_data_exchange_cm55.c
 * @brief       CM55 核心数据交换模块实现
 * @version     1.0.0
 * @date        2026-02-28
 ******************************************************************************/

#include "core_data_exchange_cm55.h"
#include "core_data_exchange_types.h"
#include "ipc_communication_cm55.h"
#include "ipc_watchdog_pipe.h"
#include "cy_ipc_pipe.h"
#include "cy_wdt.h"
#include <stdio.h>
#include <string.h>
#include "semphr.h"

/* 包含 main.h 获取测试宏 */
#include "main.h"

/* 工厂测试结果共享结构 */
#include "factory_test_shared.h"

/* 电池驱动 */
#include "bq27426.h"

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

static volatile bool g_initialized = false;
static volatile bool g_connected = false;
static TaskHandle_t g_task_handle = NULL;

/* 接收缓存 */
static volatile uint8_t g_recv_cmd = 0;
static volatile uint32_t g_recv_value = 0;
static volatile bool g_msg_received = false;

/* 功耗状态 */
static volatile core_power_state_t g_power_state = CORE_POWER_STATE_HP;
static volatile bool g_power_state_ack_received = false;
static uint16_t g_seq_num = 0;

/* 心跳暂停标志 */
static volatile bool g_hb_paused = false;
static SemaphoreHandle_t g_tx_mutex = NULL;
static volatile bool g_first_hb_sent = false;

/*******************************************************************************
 * ISR 回调 - 立即复制数据
 ******************************************************************************/
static void ipc_callback(uint32_t *msgData)
{
    if (msgData == NULL) return;
    
    /* 关键修复：立即复制到本地变量，避免指针失效 */
    uint32_t word0 = msgData[0];
    uint32_t word1 = msgData[1];
    
    uint8_t cmd = ipc_unpack_cmd(word1);
    //CORE_DE_LOG_DEBUG("RX cmd=%d", cmd);
    
    g_recv_cmd = cmd;
    g_recv_value = word1;  /* 使用复制的值 */
    g_msg_received = true;
}

/*******************************************************************************
 * 发送消息
 ******************************************************************************/
static cy_rslt_t send_message(uint8_t msg_type, uint32_t data)
{
    /* 调度器未启动时不发送 IPC，避免 vTaskDelay() 在调度器启动前调用导致 HardFault */
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED) {
        CORE_DE_LOG_DEBUG("send_message skip (scheduler not started)");
        return CY_RSLT_TYPE_ERROR;
    }

    if (g_tx_mutex == NULL)
    {
        g_tx_mutex = xSemaphoreCreateMutex();
        if (g_tx_mutex == NULL)
        {
            return CY_RSLT_TYPE_ERROR;
        }
    }
    if (xSemaphoreTake(g_tx_mutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    {
        CORE_DE_LOG_ERROR("TX LOCK FAIL");
        return CY_RSLT_TYPE_ERROR;
    }

    uint32_t msg_buffer[2];
    ipc_pack_msg(msg_buffer, CM33_IPC_CLIENT_ID, CY_IPC_CYPIPE_CHAN_MASK_EP2, msg_type, data);
    
    CORE_DE_LOG_DEBUG("TX cmd=%d", msg_type);
    
    int max_retry = 10;
    TickType_t busy_delay = pdMS_TO_TICKS(100);
    if (msg_type == CORE_MSG_HEARTBEAT) {
        max_retry = 2;
        busy_delay = pdMS_TO_TICKS(10);
    } else if (msg_type == CORE_MSG_WDOG_PAUSE || msg_type == CORE_MSG_WDOG_RESUME) {
        max_retry = 200;
        busy_delay = pdMS_TO_TICKS(50);
    }

    cy_en_ipc_pipe_status_t last_status = CY_IPC_PIPE_ERROR_SEND_BUSY;
    for (int retry = 0; retry < max_retry; retry++) {
        cy_en_ipc_pipe_status_t status = Cy_IPC_Pipe_SendMessage(
            CM33_IPC_EP_ADDR, CM55_IPC_EP_ADDR, (void *)msg_buffer, NULL);
        last_status = status;
        
        if (status == CY_IPC_PIPE_SUCCESS) {
            CORE_DE_LOG_DEBUG("TX OK");
            //vTaskDelay(pdMS_TO_TICKS(100));  /* 发送成功后延时，让通道完成release */
            xSemaphoreGive(g_tx_mutex);
            return CY_RSLT_SUCCESS;
        }
        
        if (status == CY_IPC_PIPE_ERROR_SEND_BUSY) {
            CORE_DE_LOG_DEBUG("TX BUSY");
            vTaskDelay(busy_delay);
        } else {
            CORE_DE_LOG_ERROR("TX ERR=%d", status);
            xSemaphoreGive(g_tx_mutex);
            return CY_RSLT_TYPE_ERROR;
        }
    }
    
    if (msg_type == CORE_MSG_HEARTBEAT) {
        CORE_DE_LOG_DEBUG("TX DROP cmd=%d", msg_type);
        xSemaphoreGive(g_tx_mutex);
        return CY_RSLT_SUCCESS;
    }

    CORE_DE_LOG_ERROR("TX FAIL cmd=%d last=%d", msg_type, (int)last_status);
    xSemaphoreGive(g_tx_mutex);
    return CY_RSLT_TYPE_ERROR;
}

/*******************************************************************************
 * 任务函数
 ******************************************************************************/
static void core_data_exchange_task(void *pvParameters)
{
    uint32_t timeout_count = 0;
    
    uint32_t task_start_tick = xTaskGetTickCount();
    printf("[CORE_DE_CM55] Task start, tick=%lu\r\n", task_start_tick);
    CORE_DE_LOG_INFO("Start");
    
    /* 初始化 IPC 底层 */
    ipc_communication_cm55_init();
    
    Cy_IPC_Pipe_RegisterCallback(CM55_IPC_EP_ADDR, ipc_callback, CM55_IPC_CLIENT_ID);
    
    CORE_DE_LOG_INFO("Ready");
    
    /* 延时一下，确保 CM33 已经准备好 */
    /* NOTE: 此 delay 已屏蔽。CM33-NS 在系统启动后 ~100ms 即完成 IPC 初始化，
     * 而 CM55 到此处时系统已运行 >3.5s，CM33-NS 早已就绪。
     * 保留 2s delay 反而白白消耗 IPCDOG 15s 超时预算，增加超时风险。
     * 若需兼容瞬态不稳定，可用 100ms 短延时替代。
     */
    // vTaskDelay(pdMS_TO_TICKS(2000));
    
    /* 发送心跳建立连接 */
    uint32_t first_hb_tick = xTaskGetTickCount();
    printf("[CORE_DE_CM55] First HB send, tick=%lu, elapsed_since_task_start=%lu ms\r\n", first_hb_tick, first_hb_tick - task_start_tick);
    CORE_DE_LOG_INFO("SND HB");
    send_message(CORE_MSG_HEARTBEAT, 0);
    g_first_hb_sent = true;
    
    /* 等待 ACK，最多 5 秒 */
    CORE_DE_LOG_INFO("WT ACK");
    for (int i = 0; i < 50 && !g_connected; i++) {
        vTaskDelay(pdMS_TO_TICKS(100));
        if (g_msg_received) {
            g_msg_received = false;
            if (g_recv_cmd == CORE_MSG_ACK) {
                g_connected = true;
                uint32_t ack_tick = xTaskGetTickCount();
                printf("[CORE_DE_CM55] First ACK received, tick=%lu, conn_established=%lu ms after task start\r\n", ack_tick, ack_tick - task_start_tick);
                CORE_DE_LOG_INFO("ACK OK, CONN");
            }
        }
    }
    
    if (!g_connected) {
        CORE_DE_LOG_ERROR("NO ACK");
    }
    
    /* 发送初始功耗状态 */
    if (g_connected) {
        /* 等待 500ms，确保之前的通道 release 完成 */
        vTaskDelay(pdMS_TO_TICKS(500));
        
        core_power_state_t current_state = g_power_state;
        uint8_t uart_divider = core_get_uart_divider(current_state);
        uint32_t value = core_pack_power_state(current_state, current_state, uart_divider);
        
    CORE_DE_LOG_INFO("SND PS");
        g_power_state_ack_received = false;
        send_message(CORE_MSG_POWER_STATE, value);
        
        /* 等待 ACK */
        for (int i = 0; i < 20 && !g_power_state_ack_received; i++) {
            vTaskDelay(pdMS_TO_TICKS(100));
            if (g_msg_received) {
                g_msg_received = false;
                if (g_recv_cmd == CORE_MSG_ACK) {
                    g_power_state_ack_received = true;
                    CORE_DE_LOG_INFO("PS ACK");
                }
            }
        }
        
        if (!g_power_state_ack_received) {
            CORE_DE_LOG_ERROR("NO PS ACK");
        }
    }

    for (;;) {
        /* 处理接收 */
        if (g_msg_received) {
            g_msg_received = false;
            
            switch (g_recv_cmd) {
                case CORE_MSG_HEARTBEAT:
                    g_connected = true;
                    CORE_DE_LOG_INFO("HB");
                    break;

                case CORE_MSG_ACK:
                    g_connected = true;
                    g_power_state_ack_received = true;
                    CORE_DE_LOG_DEBUG("ACK");
                    break;

                case CORE_MSG_POWER_REQ:
                    {
                        core_power_state_t current_state = g_power_state;
                        uint8_t uart_divider = core_get_uart_divider(current_state);
                        uint32_t value = core_pack_power_state(current_state, current_state, uart_divider);
                        CORE_DE_LOG_INFO("SND PS(req)");
                        send_message(CORE_MSG_POWER_STATE, value);
                    }
                    break;

                case CORE_MSG_BAT_SOC_REQ:
                    {
                        uint16_t soc = bq27426_get_soc();
                        CORE_DE_LOG_INFO("BAT_SOC=%u%%", soc);
                        send_message(CORE_MSG_BAT_SOC_RSP, (uint32_t)soc);
                    }
                    break;

                case CORE_MSG_BAT_VOLTAGE_REQ:
                    {
                        uint16_t voltage = bq27426_get_voltage();
                        CORE_DE_LOG_INFO("BAT_V=%umV", voltage);
                        send_message(CORE_MSG_BAT_VOLTAGE_RSP, (uint32_t)voltage);
                    }
                    break;

                case CORE_MSG_FACTORY_TEST_DONE:
                    {
                        uint8_t test_cmd = (uint8_t)ipc_unpack_data(g_recv_value);
                        CORE_DE_LOG_INFO("FACTORY_TEST_DONE cmd=%d", test_cmd);
                        printf("[CORE_DE_CM55] Factory test done, cmd=%d\r\n", test_cmd);
                        
                        /* 填写时间戳 */
#if 0
                        /* 如需填写实际时间，需接入 RTC 模块 */
                        extern uint32_t get_current_timestamp(void);
                        factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
                        if (test_cmd == FACTORY_TEST_CMD_GREY_CARD) {
                            sram->timestamp = get_current_timestamp();
                        } else if (test_cmd == FACTORY_TEST_CMD_LEAKAGE) {
                            sram->timestamp = get_current_timestamp();
                        }
#endif
                    }
                    break;
                case CORE_MSG_FALL_DETECT:
                {
                    fall_event_type_t event_type = core_unpack_fall_event_type(g_recv_value);
                    uint32_t timestamp_ms = core_unpack_fall_timestamp(g_recv_value);

                    printf("[CORE_DE_CM55] FALL DETECTED! event=%d, ts=%lu ms\r\n", event_type, timestamp_ms);
                    CORE_DE_LOG_INFO("FALL_DETECT event=%d, ts=%lu ms", event_type, timestamp_ms);

                    /*触发跌倒UI界面*/
                    extern void trigger_fall_detection_ui(void);
                    trigger_fall_detection_ui();

                    /*回复ACK*/
                    send_message(CORE_MSG_ACK, 0);
                }
                default:
                    break;
            }
        }
        
/* CM55 作为主设备，每 5 秒发送一次心跳 */
#if IPC_WDOG_TEST_MODE_cm55
        /* 测试模式：停止发送心跳，模拟 CM55 卡死 */
        if (timeout_count++ >= 50) {
            timeout_count = 0;
            static int test_counter = 0;
            test_counter++;
            CORE_DE_LOG_INFO("[TEST] NO HB(%d)", test_counter);
            /* 故意不发送心跳，让 CM33NS 超时复位 */
        }
#else
        /* 正常模式：每 5 秒发送一次心跳（除非被暂停） */
        if (!g_hb_paused) {
            if (timeout_count++ >= 50) {  /* 5秒 = 50 * 100ms */
                timeout_count = 0;
                uint32_t hb_tick = xTaskGetTickCount();

                /* 冗余喂狗：作为 CM33 喂狗任务的安全补充 */
                Cy_WDT_Unlock();
                Cy_WDT_ClearWatchdog();
                Cy_WDT_Lock();

                if (g_connected) {
                    printf("[CORE_DE_CM55] SND HB#%u, tick=%lu\r\n", g_seq_num, hb_tick);
                    CORE_DE_LOG_INFO("SND HB#%u", g_seq_num);
                    /* [方案A] 看门狗心跳通过独立 IPC 通道发送 (CH14/INTR7)，
                     * 避免业务通道 BUSY 冲突 */
                    ipc_watchdog_pipe_cm55_send_hb(g_seq_num++);
                } else {
                    printf("[CORE_DE_CM55] RE HB (no conn), tick=%lu\r\n", hb_tick);
                    CORE_DE_LOG_INFO("RE HB");
                    /* 重连时也走独立通道 */
                    ipc_watchdog_pipe_cm55_send_hb(0);
                }
            }
        }
#endif

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/*******************************************************************************
 * 初始化函数
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm55_init(void)
{
    if (g_initialized) {
        return CY_RSLT_SUCCESS;
    }

    if (g_tx_mutex == NULL)
    {
        g_tx_mutex = xSemaphoreCreateMutex();
        if (g_tx_mutex == NULL)
        {
            return CY_RSLT_TYPE_ERROR;
        }
    }

    /* 初始化 IPC 看门狗独立通道（方案A：CH14/INTR7，避免业务通道 BUSY 冲突） */
    printf("[CORE_DE_CM55] Init WDOG Pipe...\r\n");
    cy_rslt_t wdog_pipe_result = ipc_watchdog_pipe_cm55_init();
    if (wdog_pipe_result != CY_RSLT_SUCCESS) {
        printf("[CORE_DE_CM55] WDOG Pipe init FAIL\r\n");
    } else {
        printf("[CORE_DE_CM55] WDOG Pipe init OK\r\n");
    }

    BaseType_t result = xTaskCreate(
        core_data_exchange_task,
        CORE_DE_CM55_TASK_NAME,
        CORE_DE_CM55_TASK_STACK_SIZE,
        NULL,
        CORE_DE_CM55_TASK_PRIORITY,
        &g_task_handle
    );

    if (result != pdPASS) {
        return CY_RSLT_TYPE_ERROR;
    }

    g_initialized = true;
    return CY_RSLT_SUCCESS;
}

bool core_data_exchange_cm55_is_connected(void)
{
    return g_connected;
}

cy_rslt_t core_data_exchange_cm55_send_power_state(core_power_state_t new_state,
                                                    core_power_state_t old_state)
{
    uint8_t uart_divider = core_get_uart_divider(new_state);
    uint32_t value = core_pack_power_state(new_state, old_state, uart_divider);
    return send_message(CORE_MSG_POWER_STATE, value);
}

core_power_state_t core_data_exchange_cm55_get_power_state(void)
{
    return g_power_state;
}

cy_rslt_t core_data_exchange_cm55_send_ppg_control(uint8_t ppg_cmd)
{
    if (ppg_cmd > PPG_CMD_START_SPO2) {
        CORE_DE_LOG_ERROR("PPG invalid cmd=%d", ppg_cmd);
        return CY_RSLT_TYPE_ERROR;
    }
    
    uint32_t value = core_pack_ppg_control(ppg_cmd);
    CORE_DE_LOG_INFO("SND PPG cmd=%d", ppg_cmd);
    return send_message(CORE_MSG_PPG_CONTROL, value);
}

cy_rslt_t core_data_exchange_cm55_send_charger_status(bool is_charging)
{
    uint32_t value = is_charging ? 1U : 0U;
    CORE_DE_LOG_INFO("SND CHARGER status=%d", (int)is_charging);
    return send_message(CORE_MSG_CHARGER_STATUS, value);
}

cy_rslt_t core_data_exchange_cm55_send_cmd(uint8_t cmd, uint32_t data)
{
    return send_message(cmd, data);
}

cy_rslt_t core_data_exchange_cm55_request_wdog_pause(void)
{
    return send_message(CORE_MSG_WDOG_PAUSE, 0);
}

cy_rslt_t core_data_exchange_cm55_request_wdog_resume(void)
{
    return send_message(CORE_MSG_WDOG_RESUME, 0);
}

void core_data_exchange_cm55_pause_hb(void)
{
    if (!g_hb_paused) {
        g_hb_paused = true;
        CORE_DE_LOG_INFO("HB PAUSED");
    }
}

void core_data_exchange_cm55_resume_hb(void)
{
    if (g_hb_paused) {
        g_hb_paused = false;
        CORE_DE_LOG_INFO("HB RESUMED");
    }
}

bool core_data_exchange_cm55_is_hb_paused(void)
{
    return g_hb_paused;
}

/*******************************************************************************
 * @fn          cy_rslt_t core_data_exchange_cm55_send_health_data_save(void)
 *******************************************************************************
 * @brief       发送健康数据保存命令到 CM33-NS
 * @details     请求 CM33-NS 将内存中的健康数据立即写入 Flash
 *              应在以下场景调用：
 *              1. 系统即将进入 hibernate 模式前
 *              2. 检测到电池电压过低即将关机前
 *              3. 用户手动触发数据同步
 * @return      cy_rslt_t 
 *              - CY_RSLT_SUCCESS: 命令发送成功
 *              - CY_RSLT_TYPE_ERROR: 发送失败
 * @note        此函数是同步阻塞的，会等待 IPC 通道可用
 *              保存结果通过 CORE_MSG_HEALTH_DATA_ACK 返回，但本函数不等待 ACK
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-04-08
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm55_send_health_data_save(void)
{
    CORE_DE_LOG_INFO("SND HEALTH_SAVE");
    return send_message(CORE_MSG_HEALTH_DATA_SAVE, 0);
}

/*******************************************************************************
 * @fn          cy_rslt_t core_data_exchange_cm55_send_auto_health_pause(void)
 *******************************************************************************
 * @brief       发送暂停自动健康监测命令到 CM33-NS
 * @details     通知 CM33-NS 暂停自动心率/血氧后台测量
 *              OTA 升级前调用，避免传感器采集干扰升级流程
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS: 命令发送成功
 *              - CY_RSLT_TYPE_ERROR: 发送失败
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm55_send_auto_health_pause(void)
{
    CORE_DE_LOG_INFO("SND AUTO_HEALTH_PAUSE");
    return send_message(CORE_MSG_AUTO_HEALTH_PAUSE, 0);
}

/*******************************************************************************
 * @fn          cy_rslt_t core_data_exchange_cm55_send_auto_health_resume(void)
 *******************************************************************************
 * @brief       发送恢复自动健康监测命令到 CM33-NS
 * @details     通知 CM33-NS 恢复自动心率/血氧后台测量
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS: 命令发送成功
 *              - CY_RSLT_TYPE_ERROR: 发送失败
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm55_send_auto_health_resume(void)
{
    CORE_DE_LOG_INFO("SND AUTO_HEALTH_RESUME");
    return send_message(CORE_MSG_AUTO_HEALTH_RESUME, 0);
}

/*******************************************************************************
 * @fn          cy_rslt_t core_data_exchange_cm55_send_factory_test(uint8_t test_cmd)
 *******************************************************************************
 * @brief       发送工厂测试命令到 CM33-NS
 * @details     通过 IPC 触发 CM33-NS 执行 PPG 工厂测试（灰卡/漏光）
 * @param       test_cmd 测试命令
 *              - FACTORY_TEST_CMD_GREY_CARD (0x01): 灰卡测试
 *              - FACTORY_TEST_CMD_LEAKAGE   (0x02): 漏光测试
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS: 命令发送成功
 *              - CY_RSLT_TYPE_ERROR: 发送失败
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm55_send_factory_test(uint8_t test_cmd)
{
    if (test_cmd != FACTORY_TEST_CMD_GREY_CARD && test_cmd != FACTORY_TEST_CMD_LEAKAGE) {
        CORE_DE_LOG_ERROR("Invalid factory test cmd=%d", test_cmd);
        return CY_RSLT_TYPE_ERROR;
    }
    CORE_DE_LOG_INFO("SND FACTORY_TEST cmd=%d", test_cmd);
    return send_message(CORE_MSG_FACTORY_TEST, (uint32_t)test_cmd);
}
