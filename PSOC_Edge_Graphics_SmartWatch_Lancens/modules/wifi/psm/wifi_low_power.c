#include "wifi_low_power.h"
#include "cybsp.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cy_wcm.h"
#include "cy_network_mw_core.h"
#include "lwip/netif.h"
#include <stdint.h>
#include <stddef.h>
#include "whd.h"
#include "whd_wifi_api.h"
#include "network_activity_handler.h"
#include "hia_log.h"

/* OLM / Offload headers */
#include "cy_lpa_wifi_ol.h"
#include "cy_lpa_wifi_olm.h"
#include "cy_lpa_wifi_arp_ol.h"
#include "cy_lpa_wifi_nullko_ol.h"

/* OLM helpers (provided by LPA middleware) */
extern whd_interface_t cy_olm_get_whd_interface(void);
extern const ol_desc_t *get_default_ol_list(void);
extern void *cy_get_olm_instance(void);
extern cy_rslt_t cy_olm_init_ols(olm_t *olm, void *whd, void *ip);
extern whd_result_t whd_wifi_set_iovar_value(whd_interface_t ifp, const char *iovar, uint32_t value);

/* Wi-Fi chip PM2 parameters */
#define WIFI_PM2_RETURN_TO_SLEEP_MS   (10U)
#define WIFI_BCN_LI_DTIM              (1U)

/* Fallback offload instances when Device Configurator list is absent */
static arp_ol_t arp_ol_instance;
static nullko_ol_t nullko_ol_instance;

static const arp_ol_cfg_t arp_ol_fallback_cfg = {
    .awake_enable_mask = CY_ARP_OL_ALL_FEATURE_ENABLE,
    .sleep_enable_mask = CY_ARP_OL_ALL_FEATURE_ENABLE,
    .peerage = CY_ARP_OL_DEFAULT_PEERAGE_VALUE
};

static cy_nullko_ol_cfg_t nullko_ol_fallback_cfg = {
    .interval = NULL_KEEPALIVE_DEFALUT_INTERVAL_SEC
};

static ol_desc_t fallback_offload_list[] = {
    { ARP_NAME, &arp_ol_fallback_cfg, &arp_ol_fns, &arp_ol_instance, NULL },
    { NULLKO_NAME, &nullko_ol_fallback_cfg, &nullko_ol_fns, &nullko_ol_instance, NULL },
    { NULL, NULL, NULL, NULL, NULL }
};

static void wifi_configure_offloads(void *wifi)
{
    whd_interface_t ifp;
    int32_t ol_result;

    if (get_default_ol_list() != NULL)
        return;

    HIA_LOG_INFO("[LP] Applying fallback offloads (ARP + NullKO)\n");

    ol_result = cylpa_restart_olm(fallback_offload_list, wifi);
    if (ol_result != CY_RSLT_SUCCESS) {
        HIA_LOG_ERROR("[LP] OLM restart failed (%d)\n", (int)ol_result);
        return;
    }

    ifp = cy_olm_get_whd_interface();
    if (ifp == NULL) {
        HIA_LOG_ERROR("[LP] WHD interface NULL\n");
        return;
    }

    ol_result = (int32_t)cy_olm_init_ols(cy_get_olm_instance(), ifp, wifi);
    if (ol_result != CY_RSLT_SUCCESS) {
        HIA_LOG_ERROR("[LP] Offload init failed (%d)\n", (int)ol_result);
    } else {
        HIA_LOG_INFO("[LP] Offloads initialized (ARP + NullKO)\n");
    }

    /* Enable Wi-Fi chip PM2 power save */
    whd_result_t whd_ret = whd_wifi_enable_powersave_with_throughput(ifp, WIFI_PM2_RETURN_TO_SLEEP_MS);
    if (whd_ret != WHD_SUCCESS) {
        HIA_LOG_ERROR("[LP] PM2 enable failed (%d)\n", (int)whd_ret);
        return;
    }

    whd_ret = whd_wifi_set_iovar_value(ifp, "bcn_li_dtim", WIFI_BCN_LI_DTIM);
    if (whd_ret != WHD_SUCCESS) {
        HIA_LOG_ERROR("[LP] bcn_li_dtim set failed (%d)\n", (int)whd_ret);
    } else {
        HIA_LOG_INFO("[LP] WiFi PM2 enabled, bcn_li_dtim=%u\n", WIFI_BCN_LI_DTIM);
    }
}

static void wifi_low_power_task(void *arg)
{
    struct netif *wifi_netif = NULL;

    while (true)
    {
        /* 1. Wait for WiFi connection (netif exists AND connected to AP) */
        while (true)
        {
            wifi_netif = (struct netif *)cy_network_get_nw_interface(
                CY_NETWORK_WIFI_STA_INTERFACE, WIFI_LP_INTERFACE_ID);
            if (wifi_netif != NULL && cy_wcm_is_connected_to_ap())
                break;
            wifi_netif = NULL;
            vTaskDelay(pdMS_TO_TICKS(1000));
        }

        /* 2. Configure offloads (ARP + NullKO) to keep WiFi alive while MCU sleeps */
        wifi_configure_offloads(wifi_netif);

        /* 3. Main loop: suspend network stack when idle, resume on activity */
        while (cy_wcm_is_connected_to_ap())
        {
            wait_net_suspend(wifi_netif, portMAX_DELAY,
                           WIFI_LP_INACTIVE_INTERVAL_MS,
                           WIFI_LP_INACTIVE_WINDOW_MS);
            vTaskDelay(pdMS_TO_TICKS(100));
        }

        /* 4. WiFi disconnected, reset and wait for reconnect */
        HIA_LOG_INFO("[LP] WiFi disconnected, waiting for reconnect\n");
        wifi_netif = NULL;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

cy_rslt_t wifi_low_power_init(void)
{
    if (xTaskCreate(wifi_low_power_task, "wifi_lp",
                    WIFI_LP_TASK_STACK_SIZE, NULL,
                    WIFI_LP_TASK_PRIORITY, NULL) != pdPASS)
    {
        HIA_LOG_ERROR("[LP] Failed to create task\n");
        return CY_RSLT_TYPE_ERROR;
    }
    HIA_LOG_INFO("[LP] Low power task created\n");
    return CY_RSLT_SUCCESS;
}
