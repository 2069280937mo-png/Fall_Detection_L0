/*******************************************************************************
*  Include guard
*******************************************************************************/
#ifndef SOURCE_SCAN_TASK_H_
#define SOURCE_SCAN_TASK_H_

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */


/*******************************************************************************
* Header file includes
*******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"
#include "cy_wcm.h"
#include <stdio.h>
#include <queue.h>

/*******************************************************************************
* Macros
*******************************************************************************/

/* The delay in milliseconds between successive scans.*/
#define SCAN_DELAY_MS                        (3000U)

#define SCAN_TASK_STACK_SIZE                 (1024U)
#define SCAN_TASK_PRIORITY                   (3U)

#define MAX_SECURITY_STRING_LENGTH           (15U)

#define SECURITY_OPEN                        "OPEN"
#define SECURITY_WEP_PSK                     "WEP-PSK"
#define SECURITY_WEP_SHARED                  "WEP-SHARED"
#define SECURITY_WEP_TKIP_PSK                "WEP-TKIP-PSK"
#define SECURITY_WPA_TKIP_PSK                "WPA-TKIP-PSK"
#define SECURITY_WPA_AES_PSK                 "WPA-AES-PSK"
#define SECURITY_WPA_MIXED_PSK               "WPA-MIXED-PSK"
#define SECURITY_WPA2_AES_PSK                "WPA2-AES-PSK"
#define SECURITY_WPA2_TKIP_PSK               "WPA2-TKIP-PSK"
#define SECURITY_WPA2_MIXED_PSK              "WPA2-MIXED-PSK"
#define SECURITY_WPA2_FBT_PSK                "WPA2-FBT-PSK"
#define SECURITY_WPA3_SAE                    "WPA3-SAE"
#define SECURITY_WPA2_WPA_AES_PSK            "WPA2-WPA-AES-PSK"
#define SECURITY_WPA2_WPA_MIXED_PSK          "WPA2-WPA-MIXED-PSK"
#define SECURITY_WPA3_WPA2_PSK               "WPA3-WPA2-PSK"
#define SECURITY_WPA_TKIP_ENT                "WPA-TKIP-ENT"
#define SECURITY_WPA_AES_ENT                 "WPA-AES-ENT"
#define SECURITY_WPA_MIXED_ENT               "WPA-MIXED-ENT"
#define SECURITY_WPA2_TKIP_ENT               "WPA2-TKIP-ENT"
#define SECURITY_WPA2_AES_ENT                "WPA2-AES-ENT"
#define SECURITY_WPA2_MIXED_ENT              "WPA2-MIXED-ENT"
#define SECURITY_WPA2_FBT_ENT                "WPA2-FBT-ENT"
#define SECURITY_IBSS_OPEN                   "IBSS-OPEN"
#define SECURITY_WPS_SECURE                  "WPS-SECURE"
#define SECURITY_UNKNOWN                     "UNKNOWN"

#define PRINT_SCAN_TEMPLATE()                \
printf("\n----------------------------------------------" \
"------------------------------------------------------\n" \
"  #                  SSID                  RSSI   Channel  " \
"     MAC Address              Security\n" \
"--------------------------------------------------------" \
"--------------------------------------------\n");

#define APP_INFO( x )           do { printf("\nInfo: "); printf x;} while(0);

/*******************************************************************************
* Global Variables
*******************************************************************************/
/* Network connection task handle */
extern TaskHandle_t scan_task_handle;

/*******************************************************************************
* Enumerations
*******************************************************************************/
typedef void (*scan_result_cb_t)(const char* buf, uint32_t count, void* user);
typedef void (*scan_raw_result_cb_t)(cy_wcm_scan_result_t *result, void* user);

typedef struct {
    char* buf;
    size_t buf_len;
    scan_result_cb_t cb;
    scan_raw_result_cb_t raw_cb;
    void* user;
} scan_request_t;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
cy_rslt_t scan_service_init(void);
void scan_service_deinit(void);
cy_rslt_t scan_start_async(scan_request_t* req);

/**
 * @brief Synchronous scan function.
 * 
 * @param[out] results Pointer to an array of cy_wcm_scan_result_t to store the results.
 * @param[in] max_count Maximum number of results to store.
 * @param[out] num_found Pointer to variable to store the actual number of results found.
 * @param[in] timeout_ms Timeout in milliseconds.
 * @return cy_rslt_t CY_RSLT_SUCCESS if successful, error code otherwise.
 */
cy_rslt_t scan_start_sync(cy_wcm_scan_result_t *results, uint32_t max_count, uint32_t *num_found, uint32_t timeout_ms);

cy_rslt_t wifi_net_init(void);

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* SOURCE_SCAN_TASK_H_ */

/* [] END OF FILE */
