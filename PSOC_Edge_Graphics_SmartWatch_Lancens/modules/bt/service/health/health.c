#include "health.h"
#include "app_bt_gatt_handler.h"
#include "app_bt_event_handler.h"
//后面cm55将心率血氧的api给过来，调用然后再修改一下这个文件
uint8_t app_bt_get_heart_rate(void)
{
    return 90;
}

void app_bt_report_heart_rate(void)
{
    // 1. 获取心率 (模拟数据或从传感器获取)
    uint8_t heart_rate = app_bt_get_heart_rate();

    // 2. Update local GATT database for Read requests
    gatt_db_lookup_table_t *p_attr = app_bt_find_by_handle(HDLC_CUSTOM_SERVICE_HR_VALUE);
    if (p_attr != NULL)
    {
        if (p_attr->max_len >= sizeof(heart_rate))
        {
            p_attr->cur_len = sizeof(heart_rate);
            memcpy(p_attr->p_data, &heart_rate, sizeof(heart_rate));
        }
    }

    // 3. Send Notification
    wiced_bt_gatt_status_t status = wiced_bt_gatt_server_send_notification(
        hello_sensor_state.conn_id,
        HDLC_CUSTOM_SERVICE_HR_VALUE,
        sizeof(heart_rate),
        &heart_rate,
        NULL);
        
    // printf("Heart Rate Notification Sent: %d bpm, Status: 0x%x\n", heart_rate, status);
}

uint8_t app_bt_get_spo2(void)
{
    return 98; // 模拟血氧值 98%
}

void app_bt_report_spo2(void)
{
    // 1. 获取血氧
    uint8_t spo2 = app_bt_get_spo2();

    // 2. Update local GATT database for Read requests
    gatt_db_lookup_table_t *p_attr = app_bt_find_by_handle(HDLC_CUSTOM_SERVICE_SPO2_VALUE);
    if (p_attr != NULL)
    {
        if (p_attr->max_len >= sizeof(spo2))
        {
            p_attr->cur_len = sizeof(spo2);
            memcpy(p_attr->p_data, &spo2, sizeof(spo2));
        }
    }

    // 3. Send Notification
    wiced_bt_gatt_status_t status = wiced_bt_gatt_server_send_notification(
        hello_sensor_state.conn_id,
        HDLC_CUSTOM_SERVICE_SPO2_VALUE,
        sizeof(spo2),
        &spo2,
        NULL);
        
    // printf("SpO2 Notification Sent: %d%%, Status: 0x%x\n", spo2, status);
}

uint16_t app_bt_get_step_count(void)
{
    static uint16_t steps = 0;
    steps += 10; // 每次调用增加10步
    return steps;
}

void app_bt_report_step_count(void)
{
    // 1. 获取步数
    uint16_t steps = app_bt_get_step_count();

    // 2. Update local GATT database for Read requests
    gatt_db_lookup_table_t *p_attr = app_bt_find_by_handle(HDLC_CUSTOM_SERVICE_STEP_VALUE);
    if (p_attr != NULL)
    {
        if (p_attr->max_len >= sizeof(steps))
        {
            p_attr->cur_len = sizeof(steps);
            memcpy(p_attr->p_data, &steps, sizeof(steps));
        }
    }

    // 3. Send Notification
    wiced_bt_gatt_status_t status = wiced_bt_gatt_server_send_notification(
        hello_sensor_state.conn_id,
        HDLC_CUSTOM_SERVICE_STEP_VALUE,
        sizeof(steps),
        (uint8_t*)&steps,
        NULL);
        
    // printf("Step Count Notification Sent: %d steps, Status: 0x%x\n", steps, status);
}