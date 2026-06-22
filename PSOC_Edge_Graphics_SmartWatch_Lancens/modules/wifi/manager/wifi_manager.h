#ifndef WIFI_MANAGER_H_
#define WIFI_MANAGER_H_

#include "cy_result.h"
#include <stdbool.h>
#include "cybsp.h"
#include "inttypes.h"
#include "cy_wcm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    WIFI_MANAGER_EVENT_CONNECTED,      /**< Wi-Fi connected successfully */
    WIFI_MANAGER_EVENT_DISCONNECTED,   /**< Wi-Fi disconnected */
    WIFI_MANAGER_EVENT_CONNECT_FAILED  /**< Wi-Fi connection failed */
} wifi_manager_event_t;

typedef enum {
    WIFI_CMD_CONNECT,
    WIFI_CMD_CONNECT_WITH_PROVISION, // New command for connecting with specific credentials (e.g. provision)
    WIFI_CMD_DISCONNECT,
    WIFI_CMD_LINK_DOWN,
    WIFI_CMD_LINK_UP
} wifi_manager_cmd_type_t;

typedef void (*wifi_manager_callback_t)(wifi_manager_event_t event, void *arg);

// Callback function type for connection result notification
typedef void (*wifi_manager_connect_result_cb_t)(cy_rslt_t result, void *arg);

#define HIA_RSLT_WIFI_MANAGER_ERR_BASE              CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, CY_RSLT_MODULE_USER_BASE, 0x0100)
#define HIA_RSLT_WIFI_MANAGER_NO_SUITABLE_NETWORK   (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 1)
#define HIA_RSLT_WIFI_MANAGER_MISSING_PROV_PARAMS   (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 2)
#define HIA_RSLT_WIFI_MANAGER_PROV_SSID_EMPTY       (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 3)
#define HIA_RSLT_WIFI_MANAGER_QUEUE_CREATE_FAILED   (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 4)
#define HIA_RSLT_WIFI_MANAGER_TASK_CREATE_FAILED    (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 5)
#define HIA_RSLT_WIFI_MANAGER_TOO_MANY_CALLBACKS    (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 6)
#define HIA_RSLT_WIFI_MANAGER_QUEUE_FULL            (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 7)
#define HIA_RSLT_WIFI_MANAGER_NOT_INITIALIZED       (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 8)
#define HIA_RSLT_WIFI_MANAGER_ALLOC_FAILED          (HIA_RSLT_WIFI_MANAGER_ERR_BASE + 9)

cy_rslt_t wifi_manager_init(void);
cy_rslt_t wifi_manager_register_callback(wifi_manager_callback_t callback, void *arg);
bool wifi_manager_is_connected(void);
void wifi_manager_connect(void);
void wifi_manager_connect_provisioned(const char* ssid, const char* pwd, cy_wcm_security_t sec); 
void wifi_manager_connect_with_callback(wifi_manager_connect_result_cb_t callback, void *arg);
void wifi_manager_connect_provisioned_with_callback(const char* ssid, const char* pwd, cy_wcm_security_t sec, wifi_manager_connect_result_cb_t callback, void *arg);
void wifi_manager_disconnect(void);
void wifi_manager_set_auto_reconnect(bool enabled);
void wifi_manager_set_retry_level(uint8_t connect_retry_level); //设置自动连接重试次数
uint8_t wifi_manager_get_retry_level(void); //获取自动连接重试次数

#ifdef __cplusplus
}
#endif

#endif /* WIFI_MANAGER_H_ */
