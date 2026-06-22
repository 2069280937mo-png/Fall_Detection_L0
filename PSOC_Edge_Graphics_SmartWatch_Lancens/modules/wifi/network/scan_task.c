/*******************************************************************************
* Header file includes
*******************************************************************************/
#include "cybsp.h"
#include <inttypes.h>
#include "scan_task.h"
#include "retarget_io_init.h"
#include "hia_log.h"

/*******************************************************************************
* Macros
*******************************************************************************/
#define RESET_VAL                                    (0U)
#define ULVALUE_DATA                                 (0U)
#define BITS_TO_CLEARONENTRY                         (0U)
#define BITS_TO_CLEARONEXIT                          (0U)
#define APP_SDIO_INTERRUPT_PRIORITY                  (7U)
#define APP_HOST_WAKE_INTERRUPT_PRIORITY             (2U)
#define APP_SDIO_FREQUENCY_HZ                        (25000000U)
#define SDHC_SDIO_64BYTES_BLOCK                      (64U)


/*******************************************************************************
* Global Variables
*******************************************************************************/
TaskHandle_t scan_task_handle;

/* This variable holds the value of the total number of the scan results that is
 * available in the scan callback function in the current scan.
 */
uint32_t num_scan_result;

/* This is used to decide the type of scan filter to be used. The valid values
 * are provided in the enumeration scan_filter_mode.
 */
static QueueHandle_t scan_req_q;
static char* g_buf;
static size_t g_buf_len;
static size_t g_offset;
static scan_result_cb_t g_cb;
static scan_raw_result_cb_t g_raw_cb;
static void* g_user;
static bool s_inited = false;

static void write_scan_header(void)
{
    if (g_buf == NULL) return;

    const char* hdr1 = "\n----------------------------------------------";
    const char* hdr2 = "------------------------------------------------------\n";
    const char* hdr3 = "  #                  SSID                  RSSI   Channel  ";
    const char* hdr4 = "     MAC Address              Security\n";
    const char* hdr5 = "--------------------------------------------------------";
    const char* hdr6 = "--------------------------------------------\n";
    const char* parts[] = {hdr1, hdr2, hdr3, hdr4, hdr5, hdr6};
    for (size_t i = 0; i < sizeof(parts)/sizeof(parts[0]); ++i) {
        size_t len = strlen(parts[i]);
        if (g_offset + len < g_buf_len) {
            memcpy(g_buf + g_offset, parts[i], len);
            g_offset += len;
        }
    }
}

static void append_scan_result(cy_wcm_scan_result_t *result)
{
    char* security_type_string;

    /* Convert the security type of the scan result to the corresponding
     * security string
     */
    switch (result->security)
    {
        case CY_WCM_SECURITY_OPEN:
            security_type_string = SECURITY_OPEN;
            break;
        case CY_WCM_SECURITY_WEP_PSK:
            security_type_string = SECURITY_WEP_PSK;
            break;
        case CY_WCM_SECURITY_WEP_SHARED:
            security_type_string = SECURITY_WEP_SHARED;
            break;
        case CY_WCM_SECURITY_WPA_TKIP_PSK:
            security_type_string = SECURITY_WEP_TKIP_PSK;
            break;
        case CY_WCM_SECURITY_WPA_AES_PSK:
            security_type_string = SECURITY_WPA_AES_PSK;
            break;
        case CY_WCM_SECURITY_WPA_MIXED_PSK:
            security_type_string = SECURITY_WPA_MIXED_PSK;
            break;
        case CY_WCM_SECURITY_WPA2_AES_PSK:
            security_type_string = SECURITY_WPA2_AES_PSK;
            break;
        case CY_WCM_SECURITY_WPA2_TKIP_PSK:
            security_type_string = SECURITY_WPA2_TKIP_PSK;
            break;
        case CY_WCM_SECURITY_WPA2_MIXED_PSK:
            security_type_string = SECURITY_WPA2_MIXED_PSK;
            break;
        case CY_WCM_SECURITY_WPA2_FBT_PSK:
            security_type_string = SECURITY_WPA2_FBT_PSK;
            break;
        case CY_WCM_SECURITY_WPA3_SAE:
            security_type_string = SECURITY_WPA3_SAE;
            break;
        case CY_WCM_SECURITY_WPA3_WPA2_PSK:
            security_type_string = SECURITY_WPA3_WPA2_PSK;
            break;
        case CY_WCM_SECURITY_IBSS_OPEN:
            security_type_string = SECURITY_IBSS_OPEN;
            break;
        case CY_WCM_SECURITY_WPS_SECURE:
            security_type_string = SECURITY_WPS_SECURE;
            break;
        case CY_WCM_SECURITY_UNKNOWN:
            security_type_string = SECURITY_UNKNOWN;
            break;
        case CY_WCM_SECURITY_WPA2_WPA_AES_PSK:
            security_type_string = SECURITY_WPA2_WPA_AES_PSK;
            break;
        case CY_WCM_SECURITY_WPA2_WPA_MIXED_PSK:
            security_type_string = SECURITY_WPA2_WPA_MIXED_PSK;
            break;
        case CY_WCM_SECURITY_WPA_TKIP_ENT:
            security_type_string = SECURITY_WPA_TKIP_ENT;
            break;
        case CY_WCM_SECURITY_WPA_AES_ENT:
            security_type_string = SECURITY_WPA_AES_ENT;
            break;
        case CY_WCM_SECURITY_WPA_MIXED_ENT:
            security_type_string = SECURITY_WPA_MIXED_ENT;
            break;
        case CY_WCM_SECURITY_WPA2_TKIP_ENT:
            security_type_string = SECURITY_WPA2_TKIP_ENT;
            break;
        case CY_WCM_SECURITY_WPA2_AES_ENT:
            security_type_string = SECURITY_WPA2_AES_ENT;
            break;
        case CY_WCM_SECURITY_WPA2_MIXED_ENT:
            security_type_string = SECURITY_WPA2_MIXED_ENT;
            break;
        case CY_WCM_SECURITY_WPA2_FBT_ENT:
            security_type_string = SECURITY_WPA2_FBT_ENT;
            break;
        default:
            security_type_string = SECURITY_UNKNOWN;
            break;
    }

    if (g_buf == NULL)
    {
        //printf(" %2"PRIu32"   %-32s     %4d     %2d      %02X:%02X:%02X:%02X:%02X:%02X         %-15s\n",
           //    num_scan_result, result->SSID,
            //   result->signal_strength, result->channel, result->BSSID[0],
            //   result->BSSID[1],result->BSSID[2], result->BSSID[3],
            //   result->BSSID[4], result->BSSID[5],
           //    security_type_string);
    }
    else
    {
        char row[160];
        int n = snprintf(row, sizeof(row),
                         " %2"PRIu32"   %-32s     %4d     %2d      %02X:%02X:%02X:%02X:%02X:%02X         %-15s\n",
                         num_scan_result,
                         result->SSID,
                         result->signal_strength,
                         result->channel,
                         result->BSSID[0], result->BSSID[1], result->BSSID[2],
                         result->BSSID[3], result->BSSID[4], result->BSSID[5],
                         security_type_string);
        if (n > 0) {
            size_t write_len = (size_t)n;
            if (g_offset + write_len < g_buf_len) {
                memcpy(g_buf + g_offset, row, write_len);
                g_offset += write_len;
            }
        }
    }
}

/*******************************************************************************
* Function Name: scan_callback
********************************************************************************
* Summary: The callback function which accumulates the scan results. After
* completing the scan, it sends a task notification to scan_task.
*
* Parameters:
*  cy_wcm_scan_result_t *result_ptr: Pointer to the scan result
*  void *user_data: User data.
*  cy_wcm_scan_status_t status: Status of scan completion.
*
* Return:
*  void
*
*******************************************************************************/
static void scan_callback(cy_wcm_scan_result_t *result_ptr, void *user_data, 
            cy_wcm_scan_status_t status)
{

    uint8_t ssid_len = RESET_VAL;

    if(NULL != result_ptr)
    {
        ssid_len = strlen((const char *)result_ptr->SSID);
    }

    if ((RESET_VAL != ssid_len) && (status == CY_WCM_SCAN_INCOMPLETE))
    {
        num_scan_result++;
        append_scan_result(result_ptr);
        if (g_raw_cb)
        {
            g_raw_cb(result_ptr, g_user);
        }
    }

    if (CY_WCM_SCAN_COMPLETE == status)
    {
        if (g_buf == NULL)
        {
            num_scan_result = RESET_VAL;
        }
        xTaskNotify(scan_task_handle, ULVALUE_DATA, eNoAction);
    }
}


static void scan_service_task(void *arg)
{
    for(;;)
    {
        scan_request_t req;
        if (xQueueReceive(scan_req_q, &req, portMAX_DELAY) == pdTRUE)
        {
            HIA_LOG_INFO("[WIFI_SCAN] Received scan request\n");
            scan_task_handle = xTaskGetCurrentTaskHandle();
            g_buf = req.buf;
            g_buf_len = req.buf_len;
            g_offset = 0;
            g_cb = req.cb;
            g_raw_cb = req.raw_cb;
            g_user = req.user;
            num_scan_result = 0;
            write_scan_header();
            
            // Clear any pending notifications
            xTaskNotifyWait(BITS_TO_CLEARONENTRY, BITS_TO_CLEARONEXIT, NULL, 0);

            cy_rslt_t r = cy_wcm_start_scan(scan_callback, NULL, NULL);
            if (CY_RSLT_SUCCESS == r)
            {
                if (xTaskNotifyWait(BITS_TO_CLEARONENTRY, BITS_TO_CLEARONEXIT, NULL, pdMS_TO_TICKS(10000)) == pdFALSE)
                {
                    HIA_LOG_INFO("[WIFI_SCAN] scan timeout, forcing completion\n");
                }
                else
                {
                    HIA_LOG_INFO("[WIFI_SCAN] scan completed via notification\n");
                }
            }
            else
            {
                HIA_LOG_INFO("[WIFI_SCAN] scan start failed: 0x%lx\n", r);
            }
            
            if (g_cb)
            {
                if (g_offset < g_buf_len)
                {
                    g_buf[g_offset] = '\0';
                }
                g_cb(g_buf, num_scan_result, g_user);
            }
            if (g_raw_cb)
            {
                g_raw_cb(NULL, g_user);
            }
            g_buf = NULL;
            g_buf_len = 0;
            g_offset = 0;
            g_cb = NULL;
            g_raw_cb = NULL;
            g_user = NULL;
        }
    }
}

cy_rslt_t scan_service_init(void)
{
    //printf("scan_service_init start\n");
    if (s_inited)
    {
        return CY_RSLT_SUCCESS;
    }
    //printf("********************************************************\n"
       //    "PSOC Edge MCU: Wi-Fi Scan\n"
    //    "********************************************************\n");
    scan_req_q = xQueueCreate(8, sizeof(scan_request_t));
    if (scan_req_q == NULL)
    {
        handle_error();
    }
    BaseType_t rc = xTaskCreate(scan_service_task, "scan_service", SCAN_TASK_STACK_SIZE, NULL, SCAN_TASK_PRIORITY, &scan_task_handle);
    if (rc != pdPASS)
    {
        handle_error();
    }
    //printf("scan_service_task ok\n");
    s_inited = true;
    //printf("scan_service_init end\n");
    return CY_RSLT_SUCCESS;
}

void scan_service_deinit(void)
{
    HIA_LOG_DEBUG("start\n");
    if (scan_task_handle != NULL)
    {
        vTaskDelete(scan_task_handle);
        scan_task_handle = NULL;
    }
    if (scan_req_q != NULL)
    {
        vQueueDelete(scan_req_q);
        scan_req_q = NULL;
    }
    s_inited = false;
}

cy_rslt_t scan_start_async(scan_request_t* req)
{
    //printf("scan_start_async start\n");
    if (req == NULL)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    // Allow NULL buf for raw-only scans
    if ((req->buf != NULL && req->buf_len == 0) || (req->buf == NULL && req->buf_len > 0))
    {
        // Consistency check: if buf provided, len must be > 0. If buf is NULL, len should be ignored (or 0).
        // But let's just enforce that if buf is not NULL, len must be > 0.
        // If buf is NULL, we don't care about len.
        if (req->buf != NULL && req->buf_len == 0) return CY_RSLT_TYPE_ERROR;
    }
    if (xQueueSend(scan_req_q, req, pdMS_TO_TICKS(100)) != pdTRUE)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    //printf("scan_start_async end\n");
    return CY_RSLT_SUCCESS;
}

typedef struct {
    cy_wcm_scan_result_t *results;
    uint32_t max_count;
    uint32_t count;
    SemaphoreHandle_t sem;
} scan_sync_ctx_t;

static void internal_scan_sync_callback(cy_wcm_scan_result_t *result, void* user)
{
    scan_sync_ctx_t *ctx = (scan_sync_ctx_t *)user;
    if (ctx == NULL) return;

    if (result != NULL)
    {
        if (ctx->count < ctx->max_count)
        {
            ctx->results[ctx->count] = *result;
            ctx->count++;
        }
    }
    else
    {
        // Scan complete
        if (ctx->sem) xSemaphoreGive(ctx->sem);
    }
}

cy_rslt_t scan_start_sync(cy_wcm_scan_result_t *results, uint32_t max_count, uint32_t *num_found, uint32_t timeout_ms)
{
    if (results == NULL || num_found == NULL)
    {
        return CY_RSLT_WCM_BAD_ARG;
    }

    scan_sync_ctx_t ctx;
    ctx.results = results;
    ctx.max_count = max_count;
    ctx.count = 0;
    ctx.sem = xSemaphoreCreateBinary();

    if (ctx.sem == NULL)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    scan_request_t req = {0};
    req.buf = NULL;
    req.buf_len = 0;
    req.cb = NULL;
    req.raw_cb = internal_scan_sync_callback;
    req.user = &ctx;

    cy_rslt_t result = scan_start_async(&req);
    if (result != CY_RSLT_SUCCESS)
    {
        vSemaphoreDelete(ctx.sem);
        return result;
    }

    // Wait for scan to complete
    if (xSemaphoreTake(ctx.sem, pdMS_TO_TICKS(timeout_ms)) != pdTRUE)
    {
        vSemaphoreDelete(ctx.sem);
        return CY_RSLT_WCM_WAIT_TIMEOUT;
    }

    *num_found = ctx.count;
    vSemaphoreDelete(ctx.sem);
    return CY_RSLT_SUCCESS;
}

/* [] END OF FILE */
