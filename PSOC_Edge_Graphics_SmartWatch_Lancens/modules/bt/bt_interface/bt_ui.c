#include <stdint.h>
#include <stdbool.h>

#include <FreeRTOS.h>
#include <task.h>
#include "hia_log.h"
#include "wiced_bt_dev.h"

#include "app_bt_event_handler.h"
#include "device_info.h"

static volatile int8_t g_bt_rssi_dbm = 0;
static volatile bool g_bt_rssi_valid = false;
static volatile TickType_t g_bt_rssi_last_update_tick = 0;
static volatile bool g_bt_rssi_request_in_flight = false;

static void bt_rssi_read_complete_cb(void *p_data)
{
    const wiced_bt_dev_rssi_result_t *result = (const wiced_bt_dev_rssi_result_t *)p_data;

    g_bt_rssi_request_in_flight = false;

    if (result == NULL)
    {
        g_bt_rssi_valid = false;
        return;
    }

    if (result->status == WICED_BT_SUCCESS)
    {
        g_bt_rssi_dbm = result->rssi;
        g_bt_rssi_last_update_tick = xTaskGetTickCount();
        g_bt_rssi_valid = true;
        return;
    }

    g_bt_rssi_valid = false;
}

bool hia_interface_get_bt_signal_strength(int16_t *rssi)
{
    if (rssi == NULL)
    {
        return false;
    }

    if (!bt_is_connected())
    {
        g_bt_rssi_valid = false;
        return false;
    }

    TickType_t now = xTaskGetTickCount();
    TickType_t age = now - g_bt_rssi_last_update_tick;

    if ((!g_bt_rssi_request_in_flight) &&
        ((!g_bt_rssi_valid) || (age > pdMS_TO_TICKS(1000))))
    {
        g_bt_rssi_request_in_flight = true;

        wiced_result_t rc = wiced_bt_dev_read_rssi(hello_sensor_state.remote_addr,
                                                   BT_TRANSPORT_LE,
                                                   bt_rssi_read_complete_cb);
        if (rc != WICED_BT_PENDING)
        {
            g_bt_rssi_request_in_flight = false;
        }
    }

    if (!g_bt_rssi_valid)
    {
        return false;
    }

    *rssi = (int16_t)g_bt_rssi_dbm;
    return true;
}

void hia_interface_get_bt_mac(char* mac)
{
    // HIA_LOG_DEBUG("hia_interface_get_bt_mac");
    bool ret= bt_get_mac(mac);
    if(ret == false)
    {
        HIA_LOG_ERROR("bt_get_mac failed");
        strcpy(mac, "00:00:00:00:00:00");
    }
}

bool hia_interface_get_bt_is_connected(void)
{
    // HIA_LOG_DEBUG("hia_interface_get_bt_is_connected");
    return bt_is_connected();
}