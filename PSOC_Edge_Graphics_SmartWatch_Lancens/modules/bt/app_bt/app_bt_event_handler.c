/*******************************************************************************
* File Name: app_bt_event_handler.c
*
* Description: This file contains the bluetooth event handler that processes
*              the bluetooth events from host stack.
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
#include "app_bt_bonding.h"
#include "cycfg_gap.h"
#include "app_bt_utils.h"
#include "app_hw_device.h"
#include "app_bt_event_handler.h"
#include "app_bt_gatt_handler.h"
#include "app_bt_utils.h"
#include "wiced_bt_stack.h"
#include "wiced_bt_dev.h"
#include "wiced_bt_ble.h"
#include "retarget_io_init.h"
#include "timers.h"

#include "cy_syslib.h"
#include "hia_crc32.h"
/* CRC32 (IEEE 802.3, polynomial 0xEDB88320) — same as wifi_service.c */

#ifdef ENABLE_BT_SPY_LOG
#include "cybt_debug_uart.h"
#endif
// #include "bt_service.h"
#include "health.h"//健康数据
#include "device_info.h"//设备信息
#include "hia_log.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* Macros to store the local BDA*/
//#define LOCAL_BDA_1                  (0x00U)
#define LOCAL_BDA_1                  (0xC0U)
#define LOCAL_BDA_2                  (0xA0U)
#define LOCAL_BDA_3                  (0x50U)
#define LOCAL_BDA_4                  (0x11U)
#define LOCAL_BDA_5                  (0x44U)
#define LOCAL_BDA_6                  (0x55U)
#define BOND_INDEX_INIT_VALUE        (0U)
#define CCCD_INDEX                   (0U)

/* Advertising manufacturer data values for binding status */
#define ADV_MANUF_DATA_UNBOUND       (0xA5U)
#define ADV_MANUF_DATA_BOUND         (0x5AU)

/*******************************************************************************
* Variable Definitions
*******************************************************************************/
/* Holds the global state of the hello sensor application */
hello_sensor_state_t hello_sensor_state;

/* Mutable manufacturer data for binding status in advertising packet.
 * Format: [Company_ID_Low, Company_ID_High, Binding_Status]
 * BLE spec requires first 2 bytes as Company Identifier for AD Type 0xFF.
 * 0xFFFF = reserved for testing; status byte is at index 2. */
#define ADV_MANUF_COMPANY_ID_LOW    (0xFFU)
#define ADV_MANUF_COMPANY_ID_HIGH   (0xFFU)
static uint8_t adv_manufacturer_data[3] = {
    ADV_MANUF_COMPANY_ID_LOW,
    ADV_MANUF_COMPANY_ID_HIGH,
    ADV_MANUF_DATA_UNBOUND
};

/* Timer handle for deferred unbind operation */
static TimerHandle_t g_unbind_timer = NULL;

/* This is the index for the link keys, cccd and privacy mode of the host we are
 * currently bonded to */
uint8_t  bondindex = BOND_INDEX_INIT_VALUE;

/* Flag to indicate if application initialization has been called */
bool app_init_called = false;

/*******************************************************************************
* Function prototypes
******************************************************************************/
/*Function to set the raw response data*/
static void app_bt_adv_stop_handler(void);

static TimerHandle_t g_pairing_guard_timer = NULL;

static wiced_bt_ble_advert_elem_t* app_bt_find_adv_elem_by_type(wiced_bt_ble_advert_elem_t *elems,
                                                                uint8_t elem_count,
                                                                uint8_t advert_type)
{
    for (uint8_t i = 0; i < elem_count; i++)
    {
        if (elems[i].advert_type == advert_type)
        {
            return &elems[i];
        }
    }

    return NULL;
}

static void bt_pairing_guard_timer_cb(TimerHandle_t timer)
{
    (void)timer;
    pairing_mode = false;
}

static void bt_pairing_window_open(void)
{
    pairing_mode = true;
    if (g_pairing_guard_timer != NULL)
    {
        xTimerStop(g_pairing_guard_timer, 0);
        xTimerChangePeriod(g_pairing_guard_timer, pdMS_TO_TICKS(15000), 0);
        xTimerStart(g_pairing_guard_timer, 0);
    }
}

static void bt_pairing_window_close(void)
{
    pairing_mode = false;
    if (g_pairing_guard_timer != NULL)
    {
        xTimerStop(g_pairing_guard_timer, 0);
    }
}

static void unbind_timer_cb(TimerHandle_t timer)
{
    (void)timer;
    HIA_LOG_INFO("[BIND] === Unbind Start ===\n");

    if (hello_sensor_state.conn_id != 0)
    {
        HIA_LOG_INFO("[BIND] Disconnecting conn_id=%d\n", hello_sensor_state.conn_id);
        wiced_bt_gatt_disconnect(hello_sensor_state.conn_id);
    }

    app_bt_delete_bond_info();
    app_bt_update_adv_binding_status();
}

void app_bt_update_adv_binding_status(void)
{
    wiced_result_t result;

    if (bond_info.slot_data[NUM_BONDED] > 0)
    {
        adv_manufacturer_data[2] = ADV_MANUF_DATA_BOUND;
    }
    else
    {
        adv_manufacturer_data[2] = ADV_MANUF_DATA_UNBOUND;
    }

    /* Manufacturer Data is in Scan Response Packet, update it there */
    wiced_bt_ble_advert_elem_t *manuf_elem =
        app_bt_find_adv_elem_by_type(cy_bt_scan_resp_packet_data,
                                     (uint8_t)CY_BT_SCAN_RESP_PACKET_ELEM_COUNT,
                                     BTM_BLE_ADVERT_TYPE_MANUFACTURER);
    if (manuf_elem != NULL)
    {
        manuf_elem->p_data = adv_manufacturer_data;
        manuf_elem->len = sizeof(adv_manufacturer_data);
    }

    result = wiced_bt_ble_set_raw_scan_response_data(
                 CY_BT_SCAN_RESP_PACKET_DATA_SIZE,
                 cy_bt_scan_resp_packet_data);
    HIA_LOG_INFO("[BIND] Scan resp manuf: FF FF %02X, result=%d\n",
                 adv_manufacturer_data[2], result);
}

void app_bt_perform_unbind(void)
{
    HIA_LOG_INFO("Unbind requested\n");

    if (g_unbind_timer == NULL)
    {
        g_unbind_timer = xTimerCreate("btUnbind",
                                       pdMS_TO_TICKS(100),
                                       pdFALSE,
                                       NULL,
                                       unbind_timer_cb);
    }

    if (g_unbind_timer != NULL)
    {
        xTimerStart(g_unbind_timer, 0);
    }
}

/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
* Function Name: app_bt_management_callback
********************************************************************************
* Summary:
*  This is a Bluetooth stack event handler function to receive
*  management events from the LE stack and process as per the application.
*
* Parameters:
*  wiced_bt_management_evt_t event : LE event code of one byte length
*  wiced_bt_management_evt_data_t *p_event_data: Pointer to LE management
*                                                event structures
*
* Return:
*  wiced_result_t : Error code from WICED_RESULT_LIST or BT_RESULT_LIST
*
*******************************************************************************/
wiced_result_t app_bt_management_callback(wiced_bt_management_evt_t event,
        wiced_bt_management_evt_data_t *p_event_data)
{
    wiced_result_t result = WICED_BT_SUCCESS;
    cy_rslt_t rslt;
    wiced_bt_dev_encryption_status_t *p_status;
    wiced_bt_ble_advert_mode_t *p_mode;
    wiced_bt_dev_ble_pairing_info_t *p_info;
    wiced_bt_device_address_t local_bda = {LOCAL_BDA_1, LOCAL_BDA_2,LOCAL_BDA_3,
                                           LOCAL_BDA_4,LOCAL_BDA_5,LOCAL_BDA_6};
    uint64_t uniqueId;

    // 添加调试信息
    if (event == BTM_ENABLED_EVT) {
        HIA_LOG_INFO("BTM_ENABLED_EVT received - starting advertisement process\n");
    }
    
    HIA_LOG_INFO("Event:%s\n", get_btm_event_name(event));

    switch (event)
    {
        case BTM_ENABLED_EVT:
            /* Bluetooth Controller and Host Stack Enabled */
            if (WICED_BT_SUCCESS == p_event_data->enabled.status)
            {
                if (g_pairing_guard_timer == NULL)
                {
                    g_pairing_guard_timer = xTimerCreate("btPairGuard",
                                                         pdMS_TO_TICKS(15000),
                                                         pdFALSE,
                                                         NULL,
                                                         bt_pairing_guard_timer_cb);
                }

                /* Generate a unique static random address based on silicon ID */
                #if defined (CY_IP_M33SYSCPUSS) || defined (CY_IP_M55APPCPUSS) || defined(CY_IP_M4CPUSS)
                uniqueId = Cy_SysLib_GetUniqueId();
                HIA_LOG_INFO("Silicon Unique ID: 0x%08lx%08lx\n", (uint32_t)(uniqueId >> 32), (uint32_t)uniqueId);

                uint32_t crc = hia_crc32(&uniqueId, sizeof(uniqueId));
                uint32_t wifi_suffix = crc & 0xFFFFFFU;
                /* BT MAC suffix = WiFi MAC suffix + 1 */
                uint32_t bt_suffix = (wifi_suffix + 1U) & 0xFFFFFFU;

                local_bda[0] = 0xC0;                              /* Static Random Address header (11xxxxxx) */
                local_bda[1] = 0x00;
                local_bda[2] = 0x00;
                local_bda[3] = (uint8_t)(bt_suffix >> 16);
                local_bda[4] = (uint8_t)(bt_suffix >> 8);
                local_bda[5] = (uint8_t)(bt_suffix);
                HIA_LOG_INFO("BT MAC suffix: WiFi=0x%06X BT=0x%06X\n", wifi_suffix, bt_suffix);
                #endif

                wiced_bt_set_local_bdaddr(local_bda, BLE_ADDR_PUBLIC);
                wiced_bt_dev_read_local_addr(local_bda);
                HIA_LOG_INFO("Local Bluetooth Address: ");
                print_bd_address(local_bda);
                /* Update the Bluetooth name with the last 4 digits of the MAC address */
                char new_name[32];
                sprintf(new_name, "THW-%02X%02X%02X",local_bda[3], local_bda[4], local_bda[5]);

                /* Update GATT database name */
                if (strlen(new_name) <= MAX_LEN_GAP_DEVICE_NAME)
                {
                    memset(app_gap_device_name, 0, MAX_LEN_GAP_DEVICE_NAME);
                    memcpy(app_gap_device_name, new_name, strlen(new_name));
                    
                    /* Update Advertisement packet data name */
                    wiced_bt_ble_advert_elem_t *adv_name_elem =
                        app_bt_find_adv_elem_by_type(cy_bt_adv_packet_data,
                                                     (uint8_t)CY_BT_ADV_PACKET_ELEM_COUNT,
                                                     BTM_BLE_ADVERT_TYPE_NAME_COMPLETE);
                    if (adv_name_elem != NULL)
                    {
                        adv_name_elem->len = strlen(new_name);
                        adv_name_elem->p_data = (uint8_t*)app_gap_device_name;
                    }
                    
                    HIA_LOG_INFO("Updated Bluetooth Name to: %s\\n", new_name);
                }
                else
                {
                    HIA_LOG_ERROR("New name too long for GATT DB! Max: %d\\n", MAX_LEN_GAP_DEVICE_NAME);
                }
                /* Perform application-specific initialization */
                app_bt_application_init();
                
                /* Set the flag to indicate initialization was called from event */
                app_init_called = true;
            }
            else
            {
                HIA_LOG_ERROR("Bluetooth enable failed \n");
            }

            break;

        case BTM_DISABLED_EVT:
            break;

        case BTM_PAIRING_IO_CAPABILITIES_BLE_REQUEST_EVT:
            bt_pairing_window_open();
            p_event_data->pairing_io_capabilities_ble_request.local_io_cap  =  \
            BTM_IO_CAPABILITIES_NONE;
            p_event_data->pairing_io_capabilities_ble_request.oob_data      =  \
            BTM_OOB_NONE;
            p_event_data->pairing_io_capabilities_ble_request.auth_req      =  \
            BTM_LE_AUTH_REQ_SC_BOND;
            p_event_data->pairing_io_capabilities_ble_request.max_key_size  =  \
            0x10;
            p_event_data->pairing_io_capabilities_ble_request.init_keys     =  \
            BTM_LE_KEY_PENC|BTM_LE_KEY_PID|BTM_LE_KEY_PCSRK|BTM_LE_KEY_LENC;
            p_event_data->pairing_io_capabilities_ble_request.resp_keys     =  \
            BTM_LE_KEY_PENC|BTM_LE_KEY_PID|BTM_LE_KEY_PCSRK|BTM_LE_KEY_LENC;
            break;

        case BTM_PAIRING_COMPLETE_EVT:
            p_info = &p_event_data->pairing_complete.pairing_complete_info.ble;
            HIA_LOG_INFO("Hello sensor, Pairing Complete Reason: %s \n",
                    get_bt_smp_status_name((wiced_bt_smp_status_t)
                    p_info->reason));
            bt_pairing_window_close();

            /* Update of bonded device count is now handled in app_bt_save_device_link_keys */
            break;

        case BTM_BLE_ADVERT_STATE_CHANGED_EVT:
            p_mode = &p_event_data->ble_advert_state_changed;
            HIA_LOG_INFO("Advertisement State Change: %s\n",
                    get_bt_advert_mode_name(*p_mode));

            if (BTM_BLE_ADVERT_OFF == *p_mode)
            {
                app_bt_adv_stop_handler();
            }

            break;

        case BTM_PAIRED_DEVICE_LINK_KEYS_UPDATE_EVT:

            /* save device keys to NVM */
            rslt = app_bt_save_device_link_keys(&
                    (p_event_data->paired_device_link_keys_update));

            if (CY_RSLT_SUCCESS == rslt)
            {
                print_bd_address(p_event_data->
                        paired_device_link_keys_update.bd_addr);
                app_bt_update_adv_binding_status();
            }
            else
            {
                HIA_LOG_ERROR("Failed to bond! \n");
            }

            break;

        case  BTM_PAIRED_DEVICE_LINK_KEYS_REQUEST_EVT:

            /* Paired Device Link Keys Request */
            HIA_LOG_INFO("Paired Device Link keys Request Event for device ");
            print_bd_address((uint8_t *)(p_event_data->
                    paired_device_link_keys_request.bd_addr));

            /* Need to search to see if the BD_ADDR
             * is in NVM. If not, return WICED_BT_ERROR
             * and the stack will generate keys and will then call
             * BTM_PAIRED_DEVICE_LINK_KEYS_UPDATE_EVT so that they
             * can be stored.
             */

            /* Assume the device won't be found.
             * If it is, set this back to WICED_BT_SUCCESS */
            result = WICED_BT_ERROR;
            bondindex = app_bt_find_device_in_nvm(p_event_data->
                    paired_device_link_keys_request.bd_addr);

            if(BOND_INDEX_MAX > bondindex)
            {
                /* Copy the keys to where the stack wants it */
                memcpy(&(p_event_data->paired_device_link_keys_request),
                       &bond_info.link_keys[bondindex],
                       sizeof(wiced_bt_device_link_keys_t));
                result = WICED_BT_SUCCESS;
            }
            else
            {
                HIA_LOG_ERROR("Device Link Keys not found in the database! \n");
            }

            break;

        case BTM_LOCAL_IDENTITY_KEYS_UPDATE_EVT:

            /* Update of local privacy keys - save to NVM */
            rslt = app_bt_save_local_identity_key(p_event_data->
                    local_identity_keys_update);
            if (CY_RSLT_SUCCESS != rslt)
            {
                result = WICED_BT_ERROR;
            }

            break;

        case  BTM_LOCAL_IDENTITY_KEYS_REQUEST_EVT:

            /* Read Local Identity Resolution Keys if present in NVM*/
            rslt = app_bt_read_local_identity_keys();

            if(CY_RSLT_SUCCESS == rslt)
            {
                memcpy(&(p_event_data->local_identity_keys_request),
                       &(identity_keys), sizeof(wiced_bt_local_identity_keys_t));
                print_array(&identity_keys, sizeof(wiced_bt_local_identity_keys_t));
                result = WICED_BT_SUCCESS;
            }
            else
            {
               result = WICED_BT_ERROR;
            }

             break;

        case BTM_ENCRYPTION_STATUS_EVT:
            p_status = &p_event_data->encryption_status;
            HIA_LOG_INFO("Encryption status changed, BDA:");
            print_bd_address(p_status->bd_addr);

            /* Check and retreive the index of the bond data of the device that
             * got connected */
            /* This call will return BOND_INDEX_MAX if the device is not found */
            bondindex = app_bt_find_device_in_nvm(p_event_data->
                    encryption_status.bd_addr);
            if(bondindex < BOND_INDEX_MAX)
            {
                app_bt_restore_bond_data();
                app_bt_restore_cccd();

                /* Set CCCD value from the value that was previously saved in
                 * the NVM */
                app_hello_sensor_notify_client_char_config[CCCD_INDEX] =
                        peer_cccd_data[bondindex];
                HIA_LOG_INFO("Bond info present in NVM for device: ");
                print_bd_address(p_event_data->encryption_status.bd_addr);
            }
            else
            {
                HIA_LOG_ERROR("No Bond info present in NVM for device: ");
                print_bd_address(p_event_data->encryption_status.bd_addr);
                bondindex=BOND_INDEX_INIT_VALUE;
            }

            break;

        case BTM_SECURITY_REQUEST_EVT:
            wiced_bt_ble_security_grant(p_event_data->security_request.bd_addr,
                                        WICED_BT_SUCCESS);
            break;

        case BTM_BLE_CONNECTION_PARAM_UPDATE:
            HIA_LOG_INFO("Connection parameter update status:%d, "
                   "Connection Interval: %d, "
                   "Connection Latency: %d, "
                   "Connection Timeout: %d\n",
                    p_event_data->ble_connection_param_update.status,
                    p_event_data->ble_connection_param_update.conn_interval,
                    p_event_data->ble_connection_param_update.conn_latency,
                    p_event_data->ble_connection_param_update.supervision_timeout);
            break;

        case BTM_BLE_PHY_UPDATE_EVT:

            /* Print the updated BLE physical link*/
            HIA_LOG_INFO("Selected TX PHY - %dM\n Selected RX PHY - %dM\n",
                    p_event_data->ble_phy_update_event.tx_phy,
                    p_event_data->ble_phy_update_event.rx_phy);
            break;

        default:
            HIA_LOG_ERROR("Unhandled Bluetooth Management Event: 0x%x %s\n",
                    event, get_btm_event_name(event));
            break;
    }

    return result;
}

/*******************************************************************************
* Function Name: hci_trace_cback
********************************************************************************
* Summary:
*  This callback routes HCI packets to debug uart.
*
* Parameters:
*  wiced_bt_hci_trace_type_t type : HCI trace type
*  uint16_t length : length of p_data
*  uint8_t* p_data : pointer to data
*
* Return:
*  None
*
*******************************************************************************/
#ifdef ENABLE_BT_SPY_LOG
void hci_trace_cback(wiced_bt_hci_trace_type_t type, uint16_t length,
        uint8_t* p_data)
{
    cybt_debug_uart_send_hci_trace(type, length, p_data);
}
#endif

/*******************************************************************************
* Function Name: heart_rate_timer_cback
********************************************************************************
* Summary:
*  Timer callback for heart rate reporting
*******************************************************************************/
static void heart_rate_timer_cback(TimerHandle_t xTimer)
{
    /* 获取当前心率并上报 */
    app_bt_report_heart_rate();
}

/*******************************************************************************
* Function Name: spo2_timer_cback
********************************************************************************
* Summary:
*  Timer callback for SpO2 reporting
*******************************************************************************/
static void spo2_timer_cback(TimerHandle_t xTimer)
{
    /* 获取当前血氧并上报 */
    app_bt_report_spo2();
}

/*******************************************************************************
* Function Name: step_count_timer_cback
********************************************************************************
* Summary:
*  Timer callback for Step Count reporting
*******************************************************************************/
static void step_count_timer_cback(TimerHandle_t xTimer)
{
    /* 获取当前步数并上报 */
    app_bt_report_step_count();
}

/*******************************************************************************
* Function Name: app_bt_application_init
********************************************************************************
* Summary:
*  This function handles application level initialization tasks and is
*  called from the BT management callback once the LE stack enabled event
*  (BTM_ENABLED_EVT) is triggered. This function is executed in the
*  BTM_ENABLED_EVT management callback.
*******************************************************************************/
void app_bt_application_init(void)
{
    wiced_result_t result = WICED_BT_SUCCESS;
    wiced_bt_gatt_status_t gatt_status = WICED_BT_GATT_SUCCESS;

    #ifdef ENABLE_BT_SPY_LOG
    wiced_bt_dev_register_hci_trace(hci_trace_cback);
    #endif

    HIA_LOG_INFO("\nHello sensor application Init\n");

    if(CY_RSLT_SUCCESS == app_bt_restore_bond_data())
    {
        /* Load previous paired keys for address resolution */
        app_bt_add_devices_to_address_resolution_db();
    }
  

    /* Allow peer to pair */
    wiced_bt_set_pairable_mode(WICED_TRUE, FALSE);
    HIA_LOG_INFO("Pairing mode enabled\n");

    /* Set Advertisement Data */
    result = wiced_bt_ble_set_raw_advertisement_data(CY_BT_ADV_PACKET_DATA_SIZE,
                                                      cy_bt_adv_packet_data);
    HIA_LOG_INFO("Set ADV data result: %d\n", result);

    /* Set Scan Response Data with binding status */
    app_bt_update_adv_binding_status();

    /* Register with BT stack to receive GATT callback */
    gatt_status = wiced_bt_gatt_register(app_bt_gatt_callback);
    HIA_LOG_INFO("GATT event Handler registration status: %s \n",
            get_bt_gatt_status_name(gatt_status));

    /* Initialize GATT Database */
    gatt_status = wiced_bt_gatt_db_init(gatt_database, gatt_database_len, NULL);
    HIA_LOG_INFO("GATT database initialization status: %s \n",
           get_bt_gatt_status_name(gatt_status));

    /* Create Heart Rate Timer */
    hello_sensor_state.heart_rate_interval = 1; // Default 1 second
    hello_sensor_state.heart_rate_timer = xTimerCreate("HR Timer",
                                            pdMS_TO_TICKS(1000),
                                            pdTRUE,
                                            NULL,
                                            heart_rate_timer_cback);
    if (hello_sensor_state.heart_rate_timer == NULL)
    {
        HIA_LOG_INFO("Failed to create Heart Rate Timer!\n");
    }
    else
    {
        HIA_LOG_INFO("Heart Rate Timer created successfully.\n");
    }

    /* Create SpO2 Timer */
    hello_sensor_state.spo2_interval = 2; // Default 2 seconds
    hello_sensor_state.spo2_timer = xTimerCreate("SpO2 Timer",
                                            pdMS_TO_TICKS(2000),
                                            pdTRUE,
                                            NULL,
                                            spo2_timer_cback);
    if (hello_sensor_state.spo2_timer == NULL)
    {
        HIA_LOG_INFO("Failed to create SpO2 Timer!\n");
    }
    else
    {
        HIA_LOG_INFO("SpO2 Timer created successfully.\n");
    }

    /* Create Step Count Timer */
    hello_sensor_state.step_count_interval = 3; // Default 3 seconds
    hello_sensor_state.step_count_timer = xTimerCreate("Step Count Timer",
                                            pdMS_TO_TICKS(3000),
                                            pdTRUE,
                                            NULL,
                                            step_count_timer_cback);
    if (hello_sensor_state.step_count_timer == NULL)
    {
        HIA_LOG_INFO("Failed to create Step Count Timer!\n");
    }
    else
    {
        HIA_LOG_INFO("Step Count Timer created successfully.\n");
    }

    HIA_LOG_INFO("About to start advertisements...\n");
    /* Start Undirected LE Advertisements on device startup */
    result = wiced_bt_start_advertisements(BTM_BLE_ADVERT_UNDIRECTED_HIGH,
                                           BLE_ADDR_PUBLIC,
                                           NULL);
    HIA_LOG_INFO("wiced_bt_start_advertisements returned: %d\n", result);

    /* Failed to start advertisement. Stop program execution */
    if (WICED_BT_SUCCESS != result)
    {
        HIA_LOG_INFO("Failed to start advertisement! \n");
        handle_app_error();
    }
    else
    {
        HIA_LOG_INFO("Advertisement started successfully!\n");
    }
    
    HIA_LOG_INFO("End of app_bt_application_init function reached.\n");
}

/*******************************************************************************
* Function Name: app_bt_adv_stop_handler
********************************************************************************
* Summary:
*  This function handles advertisement stop event.
*******************************************************************************/
static void app_bt_adv_stop_handler(void)
{
    wiced_result_t result;

    if ((!hello_sensor_state.conn_id) && (!pairing_mode))
    {
        /* 广播超时停止后，重新开启低占空比广播，以实现回连功能并降低功耗 */
        result = wiced_bt_start_advertisements(BTM_BLE_ADVERT_UNDIRECTED_LOW,
                                             BLE_ADDR_PUBLIC, NULL);
        if(WICED_BT_SUCCESS != result)
        {
            HIA_LOG_INFO("Advertisement start failed :%d\n", result);
        }
    }
    else
    {
        HIA_LOG_INFO("Stop Advertisement\n");
    }

    CY_UNUSED_PARAMETER(result);
}


/* END OF FILE [] */
