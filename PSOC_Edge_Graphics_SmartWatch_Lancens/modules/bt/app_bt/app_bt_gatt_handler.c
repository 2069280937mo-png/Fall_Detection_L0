/*******************************************************************************
* File Name: app_bt_gatt_handler.c
*
* Description: This file contains the task that handles GATT events.
*
* Related Document: See README.md
*
********************************************************************************
* (c) 2023-2025, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is owned by
* Infineon Technologies AG or one of its affiliates ("Infineon") and is protected
* by and subject to worldwide patent protection, worldwide copyright laws, and
* international treaty provisions. Therefore, you may use this Software only as
* provided in the license agreement accompanying the software package from which
* you obtained this Software. If no license agreement applies, then any use,
* reproduction, modification, translation, or compilation of this Software is
* prohibited without the express written permission of Infineon.
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING,
* BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND
* IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR
* MERCHANTABILITY. Infineon reserves the right to make changes to the Software
* without notice. You are responsible for properly designing, programming, and
* testing the functionality and safety of your intended application of the
* Software, as well as complying with any legal requirements related to its
* use. Infineon does not guarantee that the Software will be free from intrusion,
* data theft or loss, or other breaches ("Security Breaches"), and Infineon
* shall have no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any application
* where a failure of the Product or any consequences of the use thereof can
* reasonably be expected to result in personal injury.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "inttypes.h"
#include <FreeRTOS.h>
#include <task.h>
#include <timers.h>
#include "wiced_memory.h"
#include "wiced_bt_stack.h"
#include "wiced_bt_dev.h"
#include "wiced_bt_ble.h"
#include "app_bt_bonding.h"
#include "cycfg_gap.h"
#include "app_bt_utils.h"
#include "app_bt_event_handler.h"
#include "app_bt_gatt_handler.h"
#include "app_hw_device.h"
#include "wifi_prov.h"

#ifdef ENABLE_BT_SPY_LOG
#include "cybt_debug_uart.h"
#endif
#include "device_info.h"
#include "hia_log.h"
#include "log_control.h"
// #include "wifi_interface.h" //将连接状态同步到共享内存中
/*******************************************************************************
* Macros
*******************************************************************************/
#define CCCD_INDEX_NOTIFY   (0U)
#define NOTIFY_NOT_ENABLED  (0U)
#define STARTING_VAL        ('0')
#define ENDING_VAL          ('9')
#define MINIMUM_LENGTH      (1U)
#define BLINK_INDEX         (0U)
#define ATTR_INDEX          (0U)
#define BLINK_INIT_VAL      (0U)
#define DOUBLE_DIGIT_VAL    (10U)
#define VALID_ATTR_LEN      (2U)
#define ATTR_TABLE_INIT_VAL (0U)
#define ATTR_INDEX_1        (1U)
#define LEFT_SHIFT_VAL      (8U)
#define RESET_VAL           (0U)
#define NOT_FILLED          (0U)
#define NOT_USED            (0U)

/*******************************************************************************
* Variable Definitions
*******************************************************************************/
pfn_free_buffer_t pfn_free;
static bool g_ready_sent = false;

static void app_bt_send_ready_if_enabled(void)
{
    if (g_ready_sent)
    {
        return;
    }

    if (hello_sensor_state.conn_id == RESET_VAL)
    {
        return;
    }

    if ((app_hello_sensor_notify_client_char_config[CCCD_INDEX_NOTIFY] &
         (GATT_CLIENT_CONFIG_NOTIFICATION | GATT_CLIENT_CONFIG_INDICATION)) == 0)
    {
        return;
    }

    static const uint8_t ready_payload[] = {'R', 'E', 'A', 'D', 'Y'};
    if (wiced_bt_gatt_server_send_notification(hello_sensor_state.conn_id,
                                               HDLC_HELLO_SENSOR_NOTIFY_VALUE,
                                               (uint16_t)sizeof(ready_payload),
                                               (uint8_t *)ready_payload,
                                               NULL) == WICED_BT_GATT_SUCCESS)
    {
        g_ready_sent = true;
    }
}

/*******************************************************************************
* Function Definitions
*******************************************************************************/
/*******************************************************************************
* Function Name: app_bt_gatt_event_callback
********************************************************************************
* Summary:
*  This function handles GATT events from the BT stack.
*
* Parameters:
*  wiced_bt_gatt_evt_t event                : LE GATT event code of one
*                                             byte length
*  wiced_bt_gatt_event_data_t *p_event_data : Pointer to LE GATT event
*                                             structures
*
* Return:
*  wiced_bt_gatt_status_t                   : See possible status
*                                             codes in wiced_bt_gatt_status_e
*                                             in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t app_bt_gatt_callback(wiced_bt_gatt_evt_t event,
                            wiced_bt_gatt_event_data_t *p_event_data)
{
    wiced_bt_gatt_status_t gatt_status = WICED_BT_SUCCESS;
    uint16_t error_handle = RESET_VAL;
    wiced_bt_gatt_attribute_request_t *p_attr_req = &p_event_data
            ->attribute_request;

    /* Call the appropriate callback function based on the GATT event type,
     * and pass the relevant event parameters to the callback function */
    switch (event)
    {
        case GATT_CONNECTION_STATUS_EVT:
            gatt_status = app_bt_gatt_conn_status_cb( &p_event_data
                          ->connection_status );
            break;

        case GATT_ATTRIBUTE_REQUEST_EVT:
            gatt_status = app_bt_gatt_req_cb(p_attr_req, &error_handle);

            if(gatt_status!=WICED_BT_GATT_SUCCESS)
            {
               wiced_bt_gatt_server_send_error_rsp(p_attr_req->conn_id, 
                     p_attr_req->opcode,error_handle,gatt_status);
            }

            break; 

        case GATT_GET_RESPONSE_BUFFER_EVT:
            p_event_data->buffer_request.buffer.p_app_rsp_buffer =
            app_bt_alloc_buffer(p_event_data->buffer_request.len_requested);
            p_event_data->buffer_request.buffer.p_app_ctxt =
                    (void *)app_bt_free_buffer;
            gatt_status = WICED_BT_GATT_SUCCESS;
            break;

            /* GATT buffer transmitted event,
             * check \ref wiced_bt_gatt_buffer_transmitted_t*/
        case GATT_APP_BUFFER_TRANSMITTED_EVT:
            pfn_free = \
            (pfn_free_buffer_t)p_event_data->buffer_xmitted.p_app_ctxt;

            /* If the buffer is dynamic, the context will point to a function
             * to free it. */
            if (pfn_free)
                pfn_free(p_event_data->buffer_xmitted.p_app_data);
            gatt_status = WICED_BT_GATT_SUCCESS;
            break;

        default:
            gatt_status = WICED_BT_GATT_ERROR;
            break;
    }
    return gatt_status;
}

/*******************************************************************************
* Function Name: app_bt_gatt_req_cb
********************************************************************************
* Summary:
*  This function handles GATT server events from the BT stack.
*
* Parameters:
*  p_attr_req             : Pointer to LE GATT connection status
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in
*                          wiced_bt_gatt_status_e in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t app_bt_gatt_req_cb (wiced_bt_gatt_attribute_request_t
        *p_attr_req, uint16_t *p_error_handle)
{
    wiced_bt_gatt_status_t gatt_status = WICED_BT_SUCCESS;

    switch ( p_attr_req->opcode )
    {
        case GATT_REQ_READ:
        case GATT_REQ_READ_BLOB:
             /* Attribute read request */
            gatt_status = app_bt_gatt_req_read_handler(p_attr_req->conn_id,
                          p_attr_req->opcode, &p_attr_req->data.read_req,
                          p_attr_req->len_requested, p_error_handle);
             break;

        case GATT_REQ_WRITE:
        case GATT_CMD_WRITE:
             /* Attribute write request */
             gatt_status =
             app_bt_gatt_req_write_handler(p_attr_req->conn_id, 
                        p_attr_req->opcode, &p_attr_req->data.write_req,
                        p_attr_req->len_requested, p_error_handle);

             if ((GATT_REQ_WRITE == p_attr_req->opcode) &&
                 (WICED_BT_GATT_SUCCESS == gatt_status))
             {
                 wiced_bt_gatt_write_req_t *p_write_request = &p_attr_req->
                         data.write_req;
                 wiced_bt_gatt_server_send_write_rsp(p_attr_req->conn_id,
                                                     p_attr_req->opcode,
                                                     p_write_request->handle);
             }

             break;

        case GATT_REQ_MTU:
            gatt_status = wiced_bt_gatt_server_send_mtu_rsp(p_attr_req->conn_id,
                             p_attr_req->data.remote_mtu,CY_BT_RX_PDU_SIZE);
             break;

        case GATT_HANDLE_VALUE_NOTIF:
            //  printf("Notification send complete\n");
             break;

        case GATT_REQ_READ_BY_TYPE:
            gatt_status =app_bt_gatt_req_read_by_type_handler
                           (p_attr_req->conn_id,p_attr_req->opcode,
                           &p_attr_req->data.read_by_type,
                            p_attr_req->len_requested, p_error_handle);
            break;

        case GATT_HANDLE_VALUE_CONF:
            HIA_LOG_INFO("Indication Confirmation received \n");
            hello_sensor_state.flag_indication_sent = FALSE;
            break;

        default:
            HIA_LOG_INFO("ERROR: Unhandled GATT Connection Request case: %d\n",
                   p_attr_req->opcode);
            gatt_status = WICED_BT_GATT_ERROR;
            break;
    }

    return gatt_status;
}

/*******************************************************************************
* Function Name: app_bt_gatt_conn_status_cb
********************************************************************************
* Summary:
*  This callback function handles connection status changes.
*
* Parameters:
*  wiced_bt_gatt_connection_status_t *p_conn_status : Pointer to data that
*                                                     has connection details
*
* Return:
*  wiced_bt_gatt_status_t   : See possible status codes in
*                             wiced_bt_gatt_status_e in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t app_bt_gatt_conn_status_cb
                       (wiced_bt_gatt_connection_status_t *p_conn_status)
{
    wiced_bt_gatt_status_t result;

    if (p_conn_status->connected)
    {
        result= app_bt_gatt_connection_up(p_conn_status);
    }
    else
    {
        result= app_bt_gatt_connection_down(p_conn_status);
    }

    return result;
}

/*******************************************************************************
* Function Name: app_bt_gatt_req_read_handler
********************************************************************************
* Summary:
*  This function handles Read Requests received from the client device
*
* Parameters:
*  conn_id               : Connection ID
*  opcode                : LE GATT request type opcode
*  p_read_req            : Pointer to read request containing the handle to read
*  len_req               : length of data requested
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in
*                                 wiced_bt_gatt_status_e in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t
app_bt_gatt_req_read_handler(uint16_t conn_id, 
                             wiced_bt_gatt_opcode_t opcode, 
                             wiced_bt_gatt_read_t *p_read_req, 
                             uint16_t len_req, 
                             uint16_t *p_error_handle)
{
    gatt_db_lookup_table_t  *puAttribute;
    int attr_len_to_copy;
    uint8_t *from;
    int to_send;
    *p_error_handle = p_read_req->handle;
    wiced_bt_gatt_status_t result;
    puAttribute = app_bt_find_by_handle(p_read_req->handle);
//电池电量
HIA_LOG_INFO("app_bt_gatt_req_read_handler: conn_id:%d Handle:%x offset:%d len:%d\n ",
                conn_id, p_read_req->handle, p_read_req->offset,
                len_req);
if (p_read_req->handle == HDLC_BAS_BATTERY_LEVEL_VALUE) 
    {
         HIA_LOG_INFO("Battery Service: Handling battery level read request\n"); 
        uint8_t battery_level = app_bt_get_battery_level(); 

        // 更新全局电池电量数组，以便下次读取时返回最新值 
        app_bas_battery_level[0] = battery_level; 
HIA_LOG_INFO("Battery level: %d%%\n", battery_level);
HIA_LOG_INFO("app_bas_battery_level[0]: %d%%\n", app_bas_battery_level[0]);

        result = wiced_bt_gatt_server_send_read_handle_rsp(conn_id, 
                                opcode, 1, &battery_level, NULL); 
        return result; 
    }
    else if (p_read_req->handle == HDLC_DIS_FIRMWARE_REVISION_STRING_VALUE)
    {
         HIA_LOG_INFO("Device Info Service: Handling firmware revision read request\n");
         uint8_t version_buffer[64];
         uint8_t version_len = sizeof(version_buffer);
         
         app_bt_get_version_value(version_buffer, &version_len);
         
         HIA_LOG_INFO("Firmware Version: %.*s\n", version_len, version_buffer);
         
         result = wiced_bt_gatt_server_send_read_handle_rsp(conn_id, 
                                 opcode, version_len, version_buffer, NULL); 
         return result;
    }
    else if (p_read_req->handle == HDLC_CUSTOM_SERVICE_UID_VALUE)
    {
         HIA_LOG_INFO("Custom Service: Handling UID read request\n");
         uint8_t uid_buffer[39];
         uint8_t uid_len = sizeof(uid_buffer);
         
         app_bt_get_uid_value(uid_buffer, &uid_len);
         
         HIA_LOG_INFO("UID: %.*s\n", uid_len, uid_buffer);
         //BLE 的 MTU 限制：最大长度（22 字节），需要分包传
         if (p_read_req->offset < uid_len)
         {
             int to_send = MIN(len_req, uid_len - p_read_req->offset);
             uint8_t *from = uid_buffer + p_read_req->offset;
             result = wiced_bt_gatt_server_send_read_handle_rsp(conn_id, 
                                     opcode, to_send, from, NULL); 
         }
         else
         {
             result = WICED_BT_GATT_INVALID_OFFSET;
         }
         return result;
    }
    //心率
    /* 移除 Heart Rate Read 处理，改为 Notify 方式
    */
    else if (NULL != puAttribute)
    {
        attr_len_to_copy = puAttribute->cur_len;
        HIA_LOG_INFO("read_handler: conn_id:%d Handle:%x offset:%d len:%d\n ",
                conn_id, p_read_req->handle, p_read_req->offset,
                attr_len_to_copy);
        if (p_read_req->offset < puAttribute->cur_len)
        {
            to_send = MIN(len_req, attr_len_to_copy - p_read_req->offset);
            from = ((uint8_t *)puAttribute->p_data) + p_read_req->offset;
            result = wiced_bt_gatt_server_send_read_handle_rsp(conn_id,opcode,
                                to_send,from,NULL);
        }
        else
        {
            result = WICED_BT_GATT_INVALID_OFFSET;
        }
    }
    else
    {
        result = WICED_BT_GATT_INVALID_HANDLE;
    }

    return result;
}

/*******************************************************************************
* Function Name: app_bt_gatt_req_write_handler
********************************************************************************
* Summary:
*  This function handles Write Requests received from the client device
*
* Parameters:
*  conn_id               : Connection ID
*  opcode                : LE GATT request type opcode
*  p_write_req           : Pointer to LE GATT write request
*  len_req               : length of data requested
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in
*                          wiced_bt_gatt_status_e in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t
app_bt_gatt_req_write_handler(uint16_t conn_id, 
                              wiced_bt_gatt_opcode_t opcode, 
                              wiced_bt_gatt_write_req_t *p_write_req, 
                              uint16_t len_req, 
                              uint16_t *p_error_handle)
{
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_INVALID_HANDLE;
    *p_error_handle = p_write_req->handle;

    HIA_LOG_INFO("write_handler: conn_id:%d Handle:0x%x offset:%d len:%d\n ",
           conn_id, p_write_req->handle, p_write_req->offset,
           p_write_req->val_len );

    /* Attempt to perform the Write Request */
    gatt_status = app_bt_set_value(p_write_req->handle,p_write_req->p_val,
                                   p_write_req->val_len);
    if(WICED_BT_GATT_SUCCESS != gatt_status)
    {
        HIA_LOG_INFO("WARNING: GATT set attr status 0x%x\n", gatt_status);
    }

    return (gatt_status);
}

/*******************************************************************************
* Function Name : app_bt_gatt_req_read_by_type_handler
********************************************************************************
* Summary:
*  Process read-by-type request from peer device
*
* Parameters:
*  uint16_t conn_id                       : Connection ID
*  wiced_bt_gatt_opcode_t opcode          : LE GATT request type opcode
*  wiced_bt_gatt_read_by_type_t p_read_req: Pointer to read request
*                                           containing the handle to read
*  uint16_t len_requested                 : Length of data requested
*
* Return:
*  wiced_bt_gatt_status_t                 : LE GATT status
*******************************************************************************/
wiced_bt_gatt_status_t
app_bt_gatt_req_read_by_type_handler(uint16_t conn_id, 
                                     wiced_bt_gatt_opcode_t opcode, 
                                     wiced_bt_gatt_read_by_type_t *p_read_req, 
                                     uint16_t len_requested, 
                                     uint16_t *p_error_handle)
{
    gatt_db_lookup_table_t *puAttribute;
    uint16_t last_handle = RESET_VAL;
    uint16_t attr_handle = p_read_req->s_handle;
    uint8_t *p_rsp = app_bt_alloc_buffer(len_requested);
    uint8_t pair_len = RESET_VAL;
    int used_len = RESET_VAL;
    wiced_bt_gatt_status_t status = WICED_BT_GATT_SUCCESS;

    if (NULL == p_rsp)
    {
        HIA_LOG_INFO("No memory, len_requested: %d!!\n",len_requested);
        status = WICED_BT_GATT_INSUF_RESOURCE;
    }
    else
    {
        /* Read by type returns all attributes of the specified type,
         * between the start and end handles */
        while (WICED_TRUE)
        {
            *p_error_handle = attr_handle;
            last_handle = attr_handle;
            attr_handle = wiced_bt_gatt_find_handle_by_type(attr_handle,
                                                            p_read_req->e_handle,
                                                            &p_read_req->uuid);
            if (RESET_VAL == attr_handle)
                break;

            if ( NULL == (puAttribute = app_bt_find_by_handle(attr_handle)))
            {
                HIA_LOG_INFO("found type but no attribute for %d \n",last_handle);
                status = WICED_BT_GATT_INVALID_HANDLE;
                break;
            }

            int filled =
            wiced_bt_gatt_put_read_by_type_rsp_in_stream(p_rsp + used_len,
                    len_requested - used_len, &pair_len, attr_handle,
                    puAttribute->cur_len, puAttribute->p_data);

            if (NOT_FILLED == filled)
            {
                break;
            }

            used_len += filled;

            /* Increment starting handle for next search to one past current */
            attr_handle++;
        }

        if (NOT_USED == used_len)
        {
            HIA_LOG_INFO("attr not found  start_handle: 0x%04x"
                   "end_handle: 0x%04x  Type: 0x%04x\n", p_read_req->s_handle,
                   p_read_req->e_handle,p_read_req->uuid.uu.uuid16);
            status = WICED_BT_GATT_INVALID_HANDLE;
        }
        else
        {
            /* Send the response */
            status = wiced_bt_gatt_server_send_read_by_type_rsp(conn_id,opcode,
                    pair_len, used_len, p_rsp,(void *)app_bt_free_buffer);
        }
    }

    if (p_rsp != NULL)
    {
        app_bt_free_buffer(p_rsp);
    }

    return status;
}

/*******************************************************************************
* Function Name: app_bt_gatt_connection_up
********************************************************************************
* Summary:
*  This function is invoked when connection is established
*
* Parameters:
*  wiced_bt_gatt_connection_status_t *p_status : Pointer to data that has
*                                                connection details
*
* Return:
*  wiced_bt_gatt_status_t : See possible status codes in
*                           wiced_bt_gatt_status_e in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t
app_bt_gatt_connection_up( wiced_bt_gatt_connection_status_t *p_status )
{
    HIA_LOG_INFO("Connected to peer device: ");
    print_bd_address(p_status->bd_addr);
    HIA_LOG_INFO("Connection ID '%d' \n", p_status->conn_id);
    //更新蓝牙连接状态
    //wifi_interface_set_bt_status(true); 
    /* Update the connection handler.  Save address of the connected device. */
    hello_sensor_state.conn_id = p_status->conn_id;
    memcpy(hello_sensor_state.remote_addr, p_status->bd_addr,
           sizeof(wiced_bt_device_address_t));
    app_bt_add_devices_to_address_resolution_db();
    pairing_mode = FALSE;
    g_ready_sent = false;

    /* Update the adv/conn state */
    
    /* Start Heart Rate Timer */
    if (hello_sensor_state.heart_rate_timer != NULL)
    {
        HIA_LOG_INFO("Connection Up: Starting Heart Rate Timer with interval %d s\n", hello_sensor_state.heart_rate_interval);
        xTimerStart(hello_sensor_state.heart_rate_timer, 0);
    }

    /* Start SpO2 Timer */
    if (hello_sensor_state.spo2_timer != NULL)
    {
        HIA_LOG_INFO("Connection Up: Starting SpO2 Timer with interval %d s\n", hello_sensor_state.spo2_interval);
        xTimerStart(hello_sensor_state.spo2_timer, 0);
    }

    /* Start Step Count Timer */
    if (hello_sensor_state.step_count_timer != NULL)
    {
        HIA_LOG_INFO("Connection Up: Starting Step Count Timer with interval %d s\n", hello_sensor_state.step_count_interval);
        xTimerStart(hello_sensor_state.step_count_timer, 0);
    }

    return WICED_BT_GATT_SUCCESS;
}

/*******************************************************************************
* Function Name: app_bt_gatt_connection_down
********************************************************************************
* Summary:
*  This function is invoked when connection is disconnected
*
* Parameters:
*  wiced_bt_gatt_connection_status_t *p_status : Pointer to data that has
*                                                connection details
*
* Return:
*  wiced_bt_gatt_status_t  : See possible status codes in wiced_bt_gatt_status_e
*                            in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t
app_bt_gatt_connection_down(wiced_bt_gatt_connection_status_t *p_status)
{
    wiced_result_t result;
    HIA_LOG_INFO("Peer device disconnected: ");
    print_bd_address(p_status->bd_addr);
    HIA_LOG_INFO("conn_id:%d reason:%s\n", p_status->conn_id,
           get_bt_gatt_disconn_reason_name(p_status->reason));
     //更新蓝牙连接状态
    // wifi_interface_set_bt_status(false); 
    /* Resetting the device info */
    memset(hello_sensor_state.remote_addr, RESET_VAL, BD_ADDR_LEN);
    hello_sensor_state.conn_id = RESET_VAL;
    g_ready_sent = false;

    /* Stop Heart Rate Timer */
    if (hello_sensor_state.heart_rate_timer != NULL)
    {
        HIA_LOG_INFO("Connection Down: Stopping Heart Rate Timer\n");
        xTimerStop(hello_sensor_state.heart_rate_timer, 0);
    }

    /* Stop SpO2 Timer */
    if (hello_sensor_state.spo2_timer != NULL)
    {
        HIA_LOG_INFO("Connection Down: Stopping SpO2 Timer\n");
        xTimerStop(hello_sensor_state.spo2_timer, 0);
    }

    /* Stop Step Count Timer */
    if (hello_sensor_state.step_count_timer != NULL)
    {
        HIA_LOG_INFO("Connection Down: Stopping Step Count Timer\n");
        xTimerStop(hello_sensor_state.step_count_timer, 0);
    }

    /* Start advertisements after disconnection */
    result = wiced_bt_start_advertisements(BTM_BLE_ADVERT_UNDIRECTED_HIGH,
                                           BLE_ADDR_PUBLIC,
                                           NULL);
    if(WICED_BT_SUCCESS != result)
    {
        HIA_LOG_INFO("Start advertisement failed: %d\n", result);
    }

    return WICED_BT_GATT_SUCCESS;
}

/*******************************************************************************
* Function Name : app_bt_find_by_handle
********************************************************************************
* Summary:
*  Find attribute description by handle.
*
* Parameters:
*  uint16_t handle         : handle to look up.
*
* Return:
*  gatt_db_lookup_table_t  : pointer containing handle data.
*
*******************************************************************************/
gatt_db_lookup_table_t  *app_bt_find_by_handle(uint16_t handle)
{
    int i;

    for (i = ATTR_TABLE_INIT_VAL; i < app_gatt_db_ext_attr_tbl_size; i++)
    {
        if (handle == app_gatt_db_ext_attr_tbl[i].handle)
        {
            return (&app_gatt_db_ext_attr_tbl[i]);
        }
    }

    return NULL;
}

/*******************************************************************************
* Function Name: app_bt_set_value
********************************************************************************
* Summary:
*  This function handles writing to the attribute handle in the GATT
*  database using the data passed from the BT stack. The value to write is
*  stored in a buffer whose starting address is passed as one of the
*  function parameters
*
* Parameters:
*  uint16_t attr_handle : GATT attribute handle
*  uint8_t  p_val       : Pointer to LE GATT write request value
*  uint16_t len         : length of GATT write request
*
* Return:
*  wiced_bt_gatt_status_t: See possible status codes in
*                          wiced_bt_gatt_status_e in wiced_bt_gatt.h
*
*******************************************************************************/
wiced_bt_gatt_status_t app_bt_set_value(uint16_t attr_handle,
                                        uint8_t *p_val,uint16_t len)
{
    wiced_bool_t isHandleInTable = WICED_FALSE;
    wiced_bool_t validLen = WICED_FALSE;
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_INVALID_HANDLE;
    uint8_t *p_attr   = p_val;
    cy_rslt_t rslt;

    /* Check for a matching handle entry */
    for (int i = ATTR_TABLE_INIT_VAL; i < app_gatt_db_ext_attr_tbl_size; i++)
    {
        if (app_gatt_db_ext_attr_tbl[i].handle == attr_handle)
        {
            /* Detected a matching handle in external lookup table */
            isHandleInTable = WICED_TRUE;

            /* Check if the buffer has space to store the data */
            validLen = (app_gatt_db_ext_attr_tbl[i].max_len >= len);

            if (validLen)
            {
                /* Value fits within the supplied buffer; copy over the value */
                app_gatt_db_ext_attr_tbl[i].cur_len = len;
                memcpy(app_gatt_db_ext_attr_tbl[i].p_data, p_val, len);
                gatt_status = WICED_BT_GATT_SUCCESS;

                switch (attr_handle)
                {
                   /* By writing into Characteristic Client Configuration
                    * descriptor peer can enable or disable notification
                    * or indication */
                    case HDLD_HELLO_SENSOR_NOTIFY_CLIENT_CHAR_CONFIG:
                        if (VALID_ATTR_LEN != len)
                        {
                            gatt_status = WICED_BT_GATT_INVALID_ATTR_LEN;
                        }
                        else
                        {
                            app_hello_sensor_notify_client_char_config
                            [CCCD_INDEX_NOTIFY] = p_attr[ATTR_INDEX];
                            peer_cccd_data[bondindex] = p_attr[ATTR_INDEX] |
                                    (p_attr[ATTR_INDEX_1]<< LEFT_SHIFT_VAL);
                            rslt = app_bt_update_cccd(peer_cccd_data[bondindex],
                                    bondindex);
                            if (CY_RSLT_SUCCESS != rslt)
                            {
                                HIA_LOG_INFO("Failed to update CCCD Value in NVM! \n");
                            }
                            else
                            {
                                HIA_LOG_INFO("CCCD value updated in NVM! \n");
                            }

                            app_bt_send_ready_if_enabled();
                        }

                        break;

                    case HDLC_CUSTOM_SERVICE_DETECT_FREQ_SET_VALUE:
                        if (len < 1)
                        {
                            gatt_status = WICED_BT_GATT_INVALID_ATTR_LEN;
                        }
                        else if (p_attr[0] == 0xFF)
                        {
                            /* Unbind command from App */
                            HIA_LOG_INFO("[BIND] Unbind command (0xFF) received from App via handle 0x%04X\n",
                                         attr_handle);
                            app_bt_perform_unbind();
                        }
                        else if (len != 2 ) // 需要至少2个字节：[类型, 频率]
                        {
                            gatt_status = WICED_BT_GATT_INVALID_ATTR_LEN;
                        }
                        else
                        {
                            uint8_t type = p_attr[0];    // 0x01: 心率, 0x02: 血氧, 0x03: 步数
                            uint8_t interval = p_attr[1]; // 频率值(秒)

                            HIA_LOG_INFO("Freq Set Command: Type=%d, Interval=%d\n", type, interval);
                            
                            if (interval > 0)
                            {
                                if (type == 0x01) // 心率
                                {
                                    HIA_LOG_INFO("Updating Heart Rate Interval to %d s\n", interval);
                                    hello_sensor_state.heart_rate_interval = interval;
                                    if (hello_sensor_state.heart_rate_timer != NULL)
                                    {
                                        xTimerChangePeriod(hello_sensor_state.heart_rate_timer, 
                                                           pdMS_TO_TICKS(interval * 1000), 0);
                                    }
                                }
                                else if (type == 0x02) // 血氧
                                {
                                    HIA_LOG_INFO("Updating SpO2 Interval to %d s\n", interval);
                                    hello_sensor_state.spo2_interval = interval;
                                    if (hello_sensor_state.spo2_timer != NULL)
                                    {
                                        xTimerChangePeriod(hello_sensor_state.spo2_timer, 
                                                           pdMS_TO_TICKS(interval * 1000), 0);
                                    }
                                }
                                else if (type == 0x03) // 步数
                                {
                                    HIA_LOG_INFO("Updating Step Count Interval to %d s\n", interval);
                                    hello_sensor_state.step_count_interval = interval;
                                    if (hello_sensor_state.step_count_timer != NULL)
                                    {
                                        xTimerChangePeriod(hello_sensor_state.step_count_timer, 
                                                           pdMS_TO_TICKS(interval * 1000), 0);
                                    }
                                }
                            }
                        }

                        break;

                    case HDLD_GATT_SERVICE_CHANGED_CLIENT_CHAR_CONFIG:
                        gatt_status = WICED_BT_GATT_SUCCESS;
                        break;

                    case HDLC_WIFI_PROVISIONING_SERVICE_SCAN_COMMAND_CHARACTERISTIC_VALUE:
                        gatt_status = app_bt_wifi_prov_handle_scan_command(p_attr, len);
                        break;

                    case HDLC_WIFI_PROVISIONING_SERVICE_PROVISIONING_DATA_CHARACTERISTIC_VALUE:
                        if (len >= 1 && p_attr[0] == WIFI_PROV_OPCODE_UNBIND)
                        {
                            gatt_status = app_bt_wifi_prov_handle_unbind_command();
                        }
                        else
                        {
                            gatt_status = app_bt_wifi_prov_handle_config_command(p_attr, len);
                        }
                        break;
                    
#ifdef HDLC_CUSTOM_SERVICE_REGION_VALUE
                    case HDLC_CUSTOM_SERVICE_REGION_VALUE:
                        if (!app_bt_set_region_byte_and_store_nv(p_attr, len))
                        {
                            gatt_status = WICED_BT_GATT_INVALID_ATTR_LEN;
                        }
                        else
                        {
                            gatt_status = WICED_BT_GATT_SUCCESS;
                        }
                        break;
#endif
                    
                    default:
                        // If the handle is in the table but not handled explicitly above,
                        // we return SUCCESS because the value was already updated in the DB
                        // by the memcpy above.
                        gatt_status = WICED_BT_GATT_SUCCESS;
                        break;
                }
            }
            else
            {
                /* Value to write does not meet size constraints */
                gatt_status = WICED_BT_GATT_INVALID_ATTR_LEN;
            }

            break;
        }
    }
    if (!isHandleInTable)
    {
        switch(attr_handle)
        {
            default:
                /* The write operation was not performed for the
                 * indicated handle */
                HIA_LOG_INFO("Write Request to Invalid Handle: 0x%x\n", attr_handle);
                gatt_status = WICED_BT_GATT_WRITE_NOT_PERMIT;
                break;
        }
    }

    return gatt_status;
}

/*******************************************************************************
* Function Name: app_bt_send_message
********************************************************************************
* Summary:
*  Check if client has registered for notification/indication and send
*  message if appropriate.
*******************************************************************************/
void app_bt_send_message(void)
{
    wiced_bt_gatt_status_t status;

    HIA_LOG_INFO("hello_sensor_send_message: CCCD:%d\n",
            app_hello_sensor_notify_client_char_config[CCCD_INDEX_NOTIFY]);
    if(app_hello_sensor_notify_client_char_config[CCCD_INDEX_NOTIFY] &
            GATT_CLIENT_CONFIG_NOTIFICATION)
    {
        status = wiced_bt_gatt_server_send_notification(hello_sensor_state.conn_id,
                    HDLC_HELLO_SENSOR_NOTIFY_VALUE,app_hello_sensor_notify_len,
                    app_hello_sensor_notify,NULL);
        HIA_LOG_INFO("Notification Status: %d \n", status);
    }
    else if(!hello_sensor_state.flag_indication_sent)
    {
        hello_sensor_state.flag_indication_sent = TRUE;
        status = wiced_bt_gatt_server_send_indication(hello_sensor_state.conn_id,
                   HDLC_HELLO_SENSOR_NOTIFY_VALUE,app_hello_sensor_notify_len,
                   app_hello_sensor_notify,NULL);
        HIA_LOG_INFO("Indication Status: %d \n", status);
    }

    /* If client has not registered for indication or notification, no action */
    else if(NOTIFY_NOT_ENABLED == app_hello_sensor_notify_client_char_config
            [CCCD_INDEX_NOTIFY])
    {
        return;
    }
}

/*******************************************************************************
* Function Name: app_bt_free_buffer
********************************************************************************
* Summary:
*  This function frees up the memory buffer.
*
* Parameters:
*  uint8_t *p_data: Pointer to the buffer to be free.
*
* Return:
*  None
*******************************************************************************/
void app_bt_free_buffer(uint8_t *p_buf)
{
    vPortFree(p_buf);
}

/*******************************************************************************
* Function Name: app_bt_alloc_buffer
********************************************************************************
* Summary:
*  This function allocates a memory buffer.
*
* Parameters:
*  Int len: Length to allocate
*
* Return:
*  None
*******************************************************************************/
void* app_bt_alloc_buffer(int len)
{
    return pvPortMalloc(len);
}

/*******************************************************************************
* Function Name: app_bt_gatt_increment_notify_value
********************************************************************************
* Summary:
*  Keep number of the button pushes in the last byte of the Hello
*  message.That will guarantee that if client reads it, it will have correct
*  data.
*******************************************************************************/
void app_bt_gatt_increment_notify_value(void)
{
    if(NOTIFY_NOT_ENABLED != app_hello_sensor_notify_client_char_config
       [CCCD_INDEX_NOTIFY])
    {
        /* Getting the last byte */
        int last_byte = app_hello_sensor_notify_len - 1 ;
        char notify_character = app_hello_sensor_notify[last_byte];
        notify_character++;

        if ((notify_character < STARTING_VAL) ||
                (notify_character > ENDING_VAL))
        {
            notify_character = STARTING_VAL;
        }
        
        app_hello_sensor_notify[last_byte] = notify_character;
    }
}


/* END OF FILE [] */
