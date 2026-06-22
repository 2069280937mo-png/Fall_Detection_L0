#include "cybsp.h"
// #include "wifi_shared_mem.h"
#include "cy_device_headers.h"

/* FreeRTOS header file */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "queue.h"
#include "cybsp_wifi.h"

#include "cy_ota_storage_api.h"
#include "ota_app_config.h"
#include "lwip/netif.h"
#include <string.h>
#include <ctype.h>
#include "wifi_task.h"
#include "ota_task.h"
#include "hia_ota_report.h"
#include "hia_ota.h"
#include "scan_task.h"
#include "subscriber_task.h"
//#include "wifi_monitor.h"
//#include "watchdog_app_cm33ns.h"
// #include "wifi_interface.h"
#include "cy_ota_flash.h"
#include "hia_log.h"
#include "log_control.h"
#include "mqtt_manager.h"
#include "mqtt_task.h"
#include "cy_syslib.h"
#include "heap_usage.h"
#include "watchdog_control.h"   /* 统一看门狗控制接口 */
#include "core_data_exchange_cm55.h"  /* IPC 双核通信，暂停自动健康检测 */
#include "mqtt_report.h"  /* 上报控制接口，暂停上报 */
#include "health_data_writer_cm55.h"  /* OTA升级的时候保存数据 */
extern cy_rslt_t cy_ota_enable_xip(cy_ota_mem_type_t mem_type, bool enable);

/*******************************************************************************
* Macros
********************************************************************************/
#define SDHC_SDIO_64B_BLOCK                 (64U)
#define APP_SDIO_INTERRUPT_PRIORITY         (7U)
#define APP_SDIO_FREQUENCY_HZ               (25000000U)
// #define APP_SDIO_FREQUENCY_HZ               (12500000U)

#include "cy_utils.h"

cy_ota_context_ptr ota_context;
static TaskHandle_t ota_task_handle = NULL;
static QueueHandle_t g_ota_queue = NULL;
static TaskHandle_t ota_agent_starter_handle = NULL;
static volatile bool s_ota_storage_ready = false;

/**
 * @brief HTTP Credentials for OTA
 */
cy_awsport_ssl_credentials_t    http_credentials;

/**
 * @brief network parameters for OTA
 */
cy_ota_network_params_t     ota_network_params = { CY_OTA_CONNECTION_UNKNOWN };

/**
 * @brief aAgent parameters for OTA
 */
cy_ota_agent_params_t     ota_agent_params = { 0 };

/**
 * @brief Storage interface APIs for storage operations.
 */
cy_ota_storage_interface_t ota_interfaces =
{
   .ota_file_open            = cy_ota_storage_open,
   .ota_file_read            = cy_ota_storage_read,
   .ota_file_write           = cy_ota_storage_write,
   .ota_file_close           = cy_ota_storage_close,
   .ota_file_verify          = cy_ota_storage_verify,
   .ota_file_validate        = cy_ota_storage_image_validate,
   .ota_file_get_app_info    = cy_ota_storage_get_app_info
};


static TimerHandle_t ota_download_timer = NULL;

void ota_task(void *arg);
cy_ota_callback_results_t ota_callback(cy_ota_cb_struct_t *cb_data);
static void ota_download_timer_create(void);
static void ota_download_timer_start(void);
static void ota_download_timer_delete(void);
 cy_rslt_t res;
static void ota_agent_starter_task(void *arg);

void ota_task_send_cmd(ota_cmd_type_t type)
{
    if (g_ota_queue == NULL) return;
    ota_cmd_t cmd = { .type = type, .data = NULL };
    if (xPortIsInsideInterrupt()) {
        xQueueSendFromISR(g_ota_queue, &cmd, NULL);
    } else {
        xQueueSend(g_ota_queue, &cmd, portMAX_DELAY);
    }
}

void ota_task(void * arg)
{
	//HIA_LOG_INFO("[OTA]ota_task_init\n");
    cy_rslt_t result;
    uint32_t image_ID;
    ota_cmd_t cmd;

    ota_task_handle = xTaskGetCurrentTaskHandle();

    g_ota_queue = xQueueCreate(OTA_QUEUE_LENGTH, sizeof(ota_cmd_t));
    if (g_ota_queue == NULL)
    {
        HIA_LOG_ERROR("OTA queue creation failed!\n");
        CY_ASSERT(0);
    }
    
    /* Initialize external flash */
    result = cy_ota_storage_init();

    /* External flash init failed. Stop program execution */
    if (result!=CY_RSLT_SUCCESS)
    {
        HIA_LOG_ERROR("OTA storage init failed. Result: 0x%08" PRIx32 "\n", (uint32_t)result);
        CY_ASSERT(0);
    }
    else
    {
        HIA_LOG_INFO("OTA storage init success.\n");
        s_ota_storage_ready = true;
    }
    /* Validate all three images so that swap is permanent */
    for ( image_ID = 1; image_ID < 4; image_ID++)
    {
        cy_ota_storage_image_validate(image_ID);
    }

    for (;;)
    {
        if (xQueueReceive(g_ota_queue, &cmd, pdMS_TO_TICKS(500)) == pdTRUE)
        {
            switch (cmd.type)
            {
                case OTA_CMD_STOP:
                    HIA_LOG_INFO("[OTA] OTA stop requested\n");
                    //if (ota_context != NULL)
                    {
                        HIA_LOG_INFO("OTA stop requested; stopping agent.\n");
                        cy_ota_agent_stop(&ota_context);
                    }
                    break;

                case OTA_CMD_SOFT_REBOOT:
                    HIA_LOG_INFO("[OTA] OTA reboot requested ...\n");

                    //重启前等待1秒钟，确保其它模块逻辑全部跑完
                    vTaskDelay(pdMS_TO_TICKS(1000));
                    
                    //开启重启
                    NVIC_SystemReset();
                    break;

                default:
                    HIA_LOG_WARNING("[OTA] Unknown OTA command: %d\n", cmd.type);
                    break;
            }
        }
    }
    
     HIA_LOG_DEBUG("[OTA]ota_task end\n");
}

static void trim_url(const char *in, char *out, size_t out_len)
{
    size_t n = strlen(in);
    size_t start = 0, end = n;
    while (start < n && (in[start] == ' ' || in[start] == '`' || in[start] == '\t' || in[start] == '\n' || in[start] == '\r')) start++;
    while (end > start && (in[end-1] == ' ' || in[end-1] == '`' || in[end-1] == '\t' || in[end-1] == '\n' || in[end-1] == '\r')) end--;
    size_t len = end > start ? (end - start) : 0;
    if (len >= out_len) len = out_len - 1;
    memcpy(out, in + start, len);
    out[len] = '\0';
}

static bool parse_url(const char *url, char *scheme, size_t scheme_len, char *host, size_t host_len, int *port, char *path, size_t path_len)
{
    char buf[HIA_OTA_URL_MAX_LEN];
    trim_url(url, buf, sizeof(buf));
    const char *p = strstr(buf, "://");
    if (!p) return false;
    size_t s_len = (size_t)(p - buf);
    if (s_len >= scheme_len) s_len = scheme_len - 1;
    memcpy(scheme, buf, s_len);
    scheme[s_len] = '\0';
    const char *after = p + 3;
    const char *slash = strchr(after, '/');
    const char *colon = strchr(after, ':');
    const char *host_end = slash ? slash : buf + strlen(buf);
    if (colon && (!slash || colon < slash))
    {
        size_t hlen = (size_t)(colon - after);
        if (hlen >= host_len) hlen = host_len - 1;
        memcpy(host, after, hlen);
        host[hlen] = '\0';
        const char *port_start = colon + 1;
        const char *port_end = slash ? slash : buf + strlen(buf);
        int pval = 0;
        for (const char *q = port_start; q < port_end; q++)
        {
            if (*q < '0' || *q > '9') break;
            pval = pval * 10 + (*q - '0');
        }
        *port = pval;
    }
    else
    {
        size_t hlen = (size_t)(host_end - after);
        if (hlen >= host_len) hlen = host_len - 1;
        memcpy(host, after, hlen);
        host[hlen] = '\0';
        *port = 0;
    }
    if (slash)
    {
        size_t plen = strlen(slash);
        if (plen >= path_len) plen = path_len - 1;
        memcpy(path, slash, plen);
        path[plen] = '\0';
    }
    else
    {
        if (path_len > 1)
        {
            path[0] = '/';
            path[1] = '\0';
        }
    }
    return true;
}

static char ota_dynamic_host[128];
static char ota_dynamic_file[HIA_OTA_URL_MAX_LEN];

static HIA_OTA_MODE hia_ota_mode = HIA_OTA_MODE_FULL;

static cy_rslt_t hia_ota_start_internal(const char *url, HIA_OTA_MODE mode)
{
    report_info report = {0};
    char scheme[8] = {0};
    char host[sizeof(ota_dynamic_host)] = {0};
    char path[sizeof(ota_dynamic_file)] = {0};
    int port = 0;

    hia_ota_mode = mode;
    // ota_download_timeout_flag = false;

    //设置OTA状态为下载中
    hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADING);
    hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_START, &report);

    /* 暂停 CM33-NS 侧自动健康监测，避免 OTA 期间传感器采集干扰 */
    core_data_exchange_cm55_send_auto_health_pause();
    mqtt_report_pause();
    cy_rslt_t save_result = health_data_save_to_flash_from_sram();
   
    HIA_LOG_DEBUG("[OTA] start_internal url len=%d: %s\n", (int)strlen(url), url);
    if (!parse_url(url, scheme, sizeof(scheme), host, sizeof(host), &port, path, sizeof(path)))
    {
        HIA_LOG_ERROR("[OTA] parse_url failed for: %s\n", url);
        return CY_RSLT_TYPE_ERROR;
    }
    HIA_LOG_INFO("[OTA] Parsed Scheme: %s\n", scheme);

    bool is_https = (strcmp(scheme, "https") == 0);
    if (port == 0)
    {
        port = is_https ? CY_OTA_HTTP_SERVER_PORT_TLS : CY_OTA_HTTP_SERVER_PORT;
        // port = is_https ? 443 : 80;
    }
    HIA_LOG_INFO("[OTA] Parsed Host: %s\n", host);
    HIA_LOG_INFO("[OTA] Parsed Port: %d\n", port);
    HIA_LOG_INFO("[OTA] Parsed Path len=%d: %s\n", (int)strlen(ota_dynamic_file), ota_dynamic_file);  
    HIA_LOG_INFO("[OTA] Parsed Path len=%d: %s\n", (int)strlen(path), path);  

    memset(ota_dynamic_host, 0, sizeof(ota_dynamic_host));
    memset(ota_dynamic_file, 0, sizeof(ota_dynamic_file));
    strncpy(ota_dynamic_host, host, sizeof(ota_dynamic_host) - 1);
    strncpy(ota_dynamic_file, path, sizeof(ota_dynamic_file) - 1);

    if (ota_context != NULL)
    {
        (void)cy_ota_agent_stop(&ota_context);
        HIA_LOG_INFO("[OTA] ota_context != NULL, OTA agent stopped.\n");
    }

    /* Ensure previous timer is deleted to prevent killing the new session */
    ota_download_timer_delete();
    HIA_LOG_DEBUG("[OTA] ota_download_timer_delete done.\n");
    
    // Disable watchdog to prevent wakeup from deep sleep mode
    Cy_WDT_Unlock();
    Cy_WDT_Disable();
    Cy_WDT_Lock();
    /* CM55侧暂停心跳，并通过IPC通知CM33NS暂停看门狗 */
    watchdog_control_pause_all_cm55();
    HIA_LOG_DEBUG("[OTA] Disable WDT done.\n");

    memset(&ota_network_params, 0, sizeof(ota_network_params));
    memset(&ota_agent_params,   0, sizeof(ota_agent_params));

    ota_network_params.initial_connection = is_https ? CY_OTA_CONNECTION_HTTPS : CY_OTA_CONNECTION_HTTP;
    ota_network_params.use_get_job_flow   = CY_OTA_DIRECT_FLOW;
    ota_network_params.http.server.host_name = ota_dynamic_host;
    ota_network_params.http.server.port      = port;
    ota_network_params.http.file             = ota_dynamic_file;
 

    memset(&ota_network_params.http.credentials, 0x00, sizeof(ota_network_params.http.credentials));
    if (is_https)
    {
        memset(&http_credentials, 0, sizeof(http_credentials));
        http_credentials.alpnprotos         = NULL;
        http_credentials.alpnprotoslen      = 0;
        http_credentials.sni_host_name      = ota_dynamic_host;
        http_credentials.sni_host_name_size = strlen(ota_dynamic_host) + 1;
        http_credentials.root_ca            = ROOT_CA_CERTIFICATE;
        http_credentials.root_ca_size       = strlen(http_credentials.root_ca) + 1;
        http_credentials.client_cert        = NULL;
        http_credentials.client_cert_size   = 0;
        http_credentials.private_key        = NULL;
        http_credentials.private_key_size   = 0;
        ota_network_params.http.credentials = http_credentials;
    }

    ota_agent_params.validate_after_reboot  = 1;
    ota_agent_params.reboot_upon_completion = 1;
    ota_agent_params.cb_func                = ota_callback;
    ota_agent_params.cb_arg                 = &ota_context;
    ota_agent_params.do_not_send_result     = 1;

    /* Network and Storage initialization is now done in ota_task() once at startup */
     
    if (!s_ota_storage_ready)
    {
        int wait_loops = 0;
        HIA_LOG_INFO("[OTA] Storage not ready yet, waiting...\n");
        while (!s_ota_storage_ready && wait_loops < 40)
        {
            vTaskDelay(pdMS_TO_TICKS(100));
            wait_loops++;
        }
        if (!s_ota_storage_ready)
        {
            HIA_LOG_ERROR("[OTA] Storage initialization not ready, abort start.\n");
            hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);
            strcpy(report.download_status, "failed");
            strcpy(report.download_failed_code, "storage not ready");
            hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_STATUS, &report);
            hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOAD_FAILED, 0);
            return CY_RSLT_TYPE_ERROR;
        }
    }
    HIA_LOG_INFO("[OTA] Storage ready, OTA Agent Starter Task ready to start.\n");

    HIA_LOG_INFO("[OTA] preparing Agent Host:%s Port:%d File:%s\n", ota_dynamic_host, port, ota_dynamic_file);
    if (ota_agent_starter_handle == NULL)
    {
        // print_heap_usage("BEFORE OTA Task Create");
        BaseType_t tcr = xTaskCreate(ota_agent_starter_task, "OTAAgentStarter",
                                     512U, NULL,
                                     APP_TASK_PRIORITY, &ota_agent_starter_handle);
        if (tcr != pdPASS)
        {
            HIA_LOG_ERROR("OTA agent starter task create failed! Probable Heap Fragmentation.\n");
            // print_heap_usage("AFTER FAILED OTA Create");
            hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);
            strcpy(report.download_status, "failed");
            strcpy(report.download_failed_code, "agent start task");
            hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_STATUS, &report);
            hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOAD_FAILED, 0);
            return CY_RSLT_TYPE_ERROR;
        }
        else
        {
            HIA_LOG_INFO("[OTA] Agent starter task created.\n");
            // print_heap_usage("AFTER SUCCESS OTA Create");
            return CY_RSLT_SUCCESS;
        }
    }
    else
    {
        HIA_LOG_WARNING("[OTA] Agent starter already running, skip duplicate start.\n");
        return CY_RSLT_SUCCESS;
    }
    
}

cy_rslt_t hia_ota_start_from_url(const char *url)
{
    return hia_ota_start_internal(url, HIA_OTA_MODE_FULL);
}

cy_rslt_t hia_ota_start_full(const char *url)
{
    return hia_ota_start_internal(url, HIA_OTA_MODE_FULL);
}

cy_rslt_t hia_ota_start_resume(const char *url)
{
    return hia_ota_start_internal(url, HIA_OTA_MODE_RESUME);
}

cy_ota_callback_results_t ota_callback(cy_ota_cb_struct_t *cb_data)
{
    cy_ota_callback_results_t   cb_result = CY_OTA_CB_RSLT_OTA_CONTINUE;    /* OTA Agent to continue as normal */
    const char                  *state_string;
    const char                  *error_string;
    const char                  *reason_string;
    report_info report = {0};
    report_info report_download_status = {0};
   
    static int last_reported_progress = -1;
    static int last_log_progress = -1;
    static bool is_download_finished_reported = false;

    if (cb_data == NULL)
    {
        return CY_OTA_CB_RSLT_OTA_STOP;
    }

    state_string  = cy_ota_get_state_string(cb_data->ota_agt_state);
    error_string  = cy_ota_get_error_string(cy_ota_get_last_error());
    reason_string = cy_ota_get_callback_reason_string(cb_data->reason);

    switch (cb_data->reason)
    {

    case CY_OTA_LAST_REASON:
        break;

    case CY_OTA_REASON_SUCCESS:
        HIA_LOG_INFO("[OTA CB] SUCCESS. State: %s, Last Error: %s\n", state_string, error_string);
        break;
    case CY_OTA_REASON_FAILURE:
        HIA_LOG_INFO("[OTA CB] FAILURE. State: %s, Last Error: %s\n", state_string, error_string);

        HIA_LOG_INFO("OTA download failed, last error: 0x%lx\n", (unsigned long)cy_ota_get_last_error());

      

        // OTA 下载失败，重启设备
        NVIC_SystemReset();
        
        HIA_LOG_DEBUG("[OTA] OTA download failed, rebooting device...\n");


        //通知ota_task停止OTA任务, 会在ota_task中停止OTA任务（cy_ota_agent_stop(&ota_context);）
        ota_task_send_cmd(OTA_CMD_STOP);


        //设置OTA状态为下载失败
        hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);

        /**************************************/ //OTA埋点 OTA下载失败, 原因：下载http数据失败
        strcpy(report.download_status, "failed");
        strcpy(report.download_failed_code, "download data");
        hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_STATUS, &report);
        hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOAD_FAILED, 0);

        // 通知ota_task下载失败, 会在ota_task中处理下载失败逻辑（hia_ota_download_again();）
        hia_ota_set_download_fail_status(true);

        //下载失败，重启设备
        // ota_task_send_cmd(OTA_CMD_SOFT_REBOOT);
        // HIA_LOG_DEBUG("[OTA] OTA download failed, rebooting device...\n");

        // 尝试使能XIP, 确保下载失败后可以正常运行
        cy_ota_enable_xip(CY_OTA_MEM_TYPE_EXTERNAL_FLASH, true);

        // 删除OTA下载定时器
        ota_download_timer_delete();

        break;
    case CY_OTA_REASON_STATE_CHANGE:

        switch (cb_data->ota_agt_state)
        {
            /* informational */
        case CY_OTA_STATE_NOT_INITIALIZED:
        case CY_OTA_STATE_EXITING:
        case CY_OTA_STATE_INITIALIZING:
        case CY_OTA_STATE_AGENT_STARTED:
        case CY_OTA_STATE_AGENT_WAITING:
            // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB STATE CHANGE state:%d %s last_error:%s\n", cb_data->ota_agt_state, state_string, error_string);
            HIA_LOG_INFO("[OTA CB] State Change: %s\n", state_string);
            break;

        case CY_OTA_STATE_START_UPDATE:
            // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB STATE CHANGE CY_OTA_STATE_START_UPDATE\n");
            HIA_LOG_INFO("[OTA CB] Starting Update...\n");
            last_reported_progress = -1;
            last_log_progress = -1;
            is_download_finished_reported = false;
            break;

        case CY_OTA_STATE_STORAGE_OPEN:
            // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB STORAGE OPEN\n");
             HIA_LOG_INFO("[OTA CB] Storage Open\n");
            break;

        case CY_OTA_STATE_STORAGE_WRITE:
            // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_NOTICE, "APP OTA CB STORAGE WRITE %ld%% (%ld of %ld)\n", cb_data->percentage, cb_data->bytes_written, cb_data->total_size);
            
            
            // (Debug) 每1%打印一次下载进度
             if (cb_data->percentage != last_log_progress) { // Reduce log spam
                last_log_progress = cb_data->percentage;
                HIA_LOG_DEBUG("[OTA CB][DEBUG] Progress: %d%%\n", cb_data->percentage);
            }

            // 每10%上报一次下载进度
            if (cb_data->percentage % 5 == 0 && cb_data->percentage != last_reported_progress) { // Reduce log spam
                last_reported_progress = cb_data->percentage;
                HIA_LOG_INFO("[OTA CB][CY_OTA_STATE_STORAGE_WRITE] Progress: %d%%\n", cb_data->percentage);
                //设置OTA状态为下载中
                hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADING);

               /**************************************/ //OTA埋点 OTA下载进度
                snprintf(report.progress, sizeof(report.progress), "%d", cb_data->percentage);
                hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_PROGRESS, &report);
                hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOADING, cb_data->percentage);
            }

            //下载到99%时, 上报下载完成
            if (cb_data->percentage == 99 && !is_download_finished_reported) {
                    is_download_finished_reported = true;
                    HIA_LOG_INFO("Download Complete\n");
                    
                    //设置OTA状态为下载成功
                    hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADED);

                    //上报下载完成进度100%
                    snprintf(report.progress, sizeof(report.progress), "100");
                    hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_PROGRESS, &report);

                    /**************************************/ //OTA埋点 OTA下载成功
                    strcpy(report_download_status.download_status, "finish");
                    hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_STATUS, &report_download_status);
                    hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOAD_SUCCESS, 0);
                    hia_ota_send_event_ui(OTA_UI_EVENT_INSTALLING, 0);
                    /**************************************/ //OTA埋点 OTA安装开始 （未启动，后续产品需要埋时再打开）
                    //hia_ota_report_send(OTA_REPORT_NAME_INSTALL_START, &report);
                }

            break;

        case CY_OTA_STATE_STORAGE_CLOSE:
            // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB STORAGE CLOSE\n");
            HIA_LOG_INFO("[OTA CB] Storage Close\n");
            break;

        case CY_OTA_STATE_JOB_CONNECT:
            // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB CONNECT FOR JOB\n");
            HIA_LOG_INFO("[OTA CB] Connecting for Job\n");
            /* NOTE:
             *  HTTP - json_doc holds the HTTP "GET" request
             */

            if ( (cb_data->connection_type == CY_OTA_CONNECTION_HTTP) || (cb_data->connection_type == CY_OTA_CONNECTION_HTTPS) )
            {
                if ((cb_data->broker_server.host_name == NULL) ||
                    ( cb_data->broker_server.port == 0) ||
                    ( strlen(cb_data->file) == 0) )
                {
                    // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "ERROR in callback data: HTTP: server: %p port: %d topic: '%p'\n",
                    //         cb_data->broker_server.host_name, cb_data->broker_server.port, cb_data->file);
                    HIA_LOG_INFO("[OTA CB] Error: Invalid Connection Params\n");
                    return CY_OTA_CB_RSLT_OTA_STOP;
                }
                // cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "HTTP: server:%s port: %d file: '%s'\n",
                //         cb_data->broker_server.host_name, cb_data->broker_server.port, cb_data->file);
                 //printf("[OTA CB] HTTP Params: Server=%s, Port=%d, File=%s\n", 
                       // cb_data->broker_server.host_name, cb_data->broker_server.port, cb_data->file);
            }


            break;
        case CY_OTA_STATE_JOB_DOWNLOAD:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB JOB DOWNLOAD using:\n");
            /* NOTE:

             *  HTTP - json_doc holds the HTTP "GET" request
             */

                if ( (cb_data->connection_type == CY_OTA_CONNECTION_HTTP) || (cb_data->connection_type == CY_OTA_CONNECTION_HTTPS) )
            {
                cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "HTTP: '%s'\n", cb_data->file);
            }
            break;

        case CY_OTA_STATE_JOB_DISCONNECT:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB JOB DISCONNECT\n");

            break;

        case CY_OTA_STATE_JOB_PARSE:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, " APP OTA CB PARSE JOB\n");

            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "      '%.*s' \n", strlen(cb_data->json_doc), cb_data->json_doc);

            break;

        case CY_OTA_STATE_JOB_REDIRECT:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "TODO: APP OTA CB JOB REDIRECT\n");
            break;

        case CY_OTA_STATE_DATA_CONNECT:

            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB CONNECT FOR DATA\n");

            break;

        case CY_OTA_STATE_DATA_DOWNLOAD:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_DEBUG2, "APP OTA CB DATA DOWNLOAD using:\n");
            /* NOTE:

             *  HTTP - json_doc holds the HTTP "GET" request
             */
if ( (cb_data->connection_type == CY_OTA_CONNECTION_HTTP) || (cb_data->connection_type == CY_OTA_CONNECTION_HTTPS) )
            
            {

                cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_DEBUG2, "HTTP: '%s' \n", cb_data->json_doc);
                cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_DEBUG2, "                        file: '%s' \n", cb_data->file);
                }
            break;

        case CY_OTA_STATE_DATA_DISCONNECT:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB DATA DISCONNECT\n");

            break;

        case CY_OTA_STATE_VERIFY:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB VERIFY\n");

            break;

        case CY_OTA_STATE_RESULT_REDIRECT:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB RESULT REDIRECT\n");

            break;

        case CY_OTA_STATE_RESULT_CONNECT:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB SEND RESULT CONNECT using ");
            /* NOTE:

             *  HTTP - json_doc holds the HTTP "GET" request
             */

            if ( (cb_data->connection_type == CY_OTA_CONNECTION_HTTP) || (cb_data->connection_type == CY_OTA_CONNECTION_HTTPS) )
            {
                cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "HTTP: Server:%s port: %d\n", cb_data->broker_server.host_name, cb_data->broker_server.port);
            }

            break;

        case CY_OTA_STATE_RESULT_SEND:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB SENDING RESULT using ");
            /* NOTE:

             *  HTTP - json_doc holds the HTTP "PUT"
             */

            if ( (cb_data->connection_type == CY_OTA_CONNECTION_HTTP) || (cb_data->connection_type == CY_OTA_CONNECTION_HTTPS) )

            {
                cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "HTTP: '%s' \n", cb_data->json_doc);
            }

            break;

        case CY_OTA_STATE_RESULT_RESPONSE:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB Got Result response\n");

            break;

        case CY_OTA_STATE_RESULT_DISCONNECT:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB Result Disconnect\n");

            break;

        case CY_OTA_STATE_OTA_COMPLETE:
            cy_log_msg(CYLF_MIDDLEWARE, CY_LOG_INFO, "APP OTA CB Session Complete\n");
            break;

        case CY_OTA_NUM_STATES:
            break;

        default:
            break;

        }   /* switch state */
        break;
    }

    return cb_result;
}

static void ota_agent_starter_task(void *arg)
{
    (void)arg;
    HIA_LOG_DEBUG("[OTA] ota_agent_starter_task start\n");
    // print_heap_usage("INSIDE OTA Starter Task");

    ota_stop_unnecessary_tasks();
    // print_heap_usage("After stopping unnecessary tasks");

    cy_rslt_t result = cy_ota_agent_start(&ota_network_params, &ota_agent_params, &ota_interfaces, &ota_context);
    HIA_LOG_DEBUG("[OTA] cy_ota_agent_start returned: 0x%lx\n", (unsigned long)result);
    if (result == CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("[OTA] Agent started. Host: %s, Port: %d, File: %s\n", ota_dynamic_host, ota_network_params.http.server.port, ota_network_params.http.file);
        (void)cy_ota_get_update_now(ota_context);
        HIA_LOG_INFO("create OTA download timer\n");
        ota_download_timer_create();
        HIA_LOG_INFO("start OTA download timer\n");
        ota_download_timer_start();
    }
    else
    {
        HIA_LOG_ERROR("OTA agent start failed. Result: 0x%lx\n", (unsigned long)result);
        const char *err_str = cy_ota_get_error_string(cy_ota_get_last_error());
        HIA_LOG_ERROR("OTA last error: %s (0x%lx)\n", err_str, (unsigned long)cy_ota_get_last_error());
        if (result == CY_RSLT_TYPE_ERROR)
        {
            HIA_LOG_WARNING("[OTA] TYPE_ERROR: possible RTOS resource exhaustion. Retry once after delay.\n");
            vTaskDelay(pdMS_TO_TICKS(500));
            result = cy_ota_agent_start(&ota_network_params, &ota_agent_params, &ota_interfaces, &ota_context);
            HIA_LOG_INFO("[OTA] cy_ota_agent_start retry returned: 0x%lx\n", (unsigned long)result);
            if (result == CY_RSLT_SUCCESS)
            {
                HIA_LOG_INFO("[OTA] Agent started on retry. Host: %s, Port: %d, File: %s\n", ota_dynamic_host, ota_network_params.http.server.port, ota_network_params.http.file);
                (void)cy_ota_get_update_now(ota_context);
                HIA_LOG_INFO("create OTA download timer\n");
                ota_download_timer_create();
                HIA_LOG_INFO("start OTA download timer\n");
                ota_download_timer_start();
            }
        }
        if (result != CY_RSLT_SUCCESS)
        {
            hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);
            report_info report = {0};
            strcpy(report.download_status, "failed");
            strcpy(report.download_failed_code, "agent start");
            hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_STATUS, &report);
            hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOAD_FAILED, 0);
        }
    }
    
    /* 关键修复：任务结束前清除句柄，允许下次重新创建 */
    ota_agent_starter_handle = NULL;
    vTaskDelete(NULL);
}

static void ota_download_timer_callback(TimerHandle_t xTimer)
{
    BaseType_t status;
    report_info report = {0};
    HIA_LOG_DEBUG("[OTA]OTA download timer callback\n");
    status = xTimerStop(xTimer, 0);
    if (status != pdPASS)
    {
        HIA_LOG_ERROR("[OTA]Failed to stop OTA download timer\n");
    }

    //OTA下载超时，设置OTA状态为DOWNLOADFAIL
    hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);

    /**************************************/ //OTA埋点 OTA下载失败, 原因：下载总时长超时
    strcpy(report.download_status, "failed");
    snprintf(report.download_failed_code, sizeof(report.download_failed_code), "Timeout");
    hia_ota_report_send(OTA_REPORT_NAME_DOWNLOAD_STATUS, &report);
    hia_ota_send_event_ui(OTA_UI_EVENT_DOWNLOAD_FAILED, 0);
    
    // OTA 下载超时，重启设备
    NVIC_SystemReset();

    //通知ota_task停止OTA任务, 会在ota_task中停止OTA任务（cy_ota_agent_stop(&ota_context);）
    ota_task_send_cmd(OTA_CMD_STOP);

    // 关闭XIP模式，确保外部Flash可写
    cy_ota_enable_xip(CY_OTA_MEM_TYPE_EXTERNAL_FLASH, true);

    // 下载超时，发送重启命令
    ota_task_send_cmd(OTA_CMD_SOFT_REBOOT);

    HIA_LOG_DEBUG("[OTA]OTA download time out end\n");
}

/**
 * @brief 停止OTA过程中不必要的任务以释放内存
 */
void ota_stop_unnecessary_tasks(void)
{
    HIA_LOG_INFO("[OTA] Stopping unnecessary tasks to free memory...\n");
    
    scan_service_deinit();
    HIA_LOG_INFO("[OTA] Scan service stopped\n");
    
    subscriber_task_deinit();
    HIA_LOG_INFO("[OTA] Subscriber task stopped\n");
    //watchdog_app_deinit();
    HIA_LOG_INFO("[OTA] Watchdog feed task stopped\n");
    
    //wifi_monitor_deinit();
    HIA_LOG_INFO("[OTA] WifiMonitor task stopped\n");
}

static void ota_download_timer_create(void)
{
    if (ota_download_timer == NULL)
    {
        ota_download_timer = xTimerCreate("OTA_DL_TIMEOUT",
                                //  pdMS_TO_TICKS(900000U), //900s
                                 pdMS_TO_TICKS(2400000U), //40分钟
                                //  pdMS_TO_TICKS(60000U), //debug,设置为1min
                                 pdFALSE,
                                 NULL,
                                 ota_download_timer_callback);
        if (ota_download_timer == NULL)
        {
            HIA_LOG_ERROR("[OTA]Failed to create OTA download timer\n");
        }
        else
        {
            HIA_LOG_DEBUG("[OTA]OTA download timer created\n");
        }
    }
}

static void ota_download_timer_start(void)
{
    BaseType_t status;

    status = xTimerStart(ota_download_timer, 0);
    if (status != pdPASS)
    {
        HIA_LOG_ERROR("[OTA]Failed to start OTA download timer\n");
    }
    else
    {
        HIA_LOG_DEBUG("[OTA]OTA download timer started\n");
    }
}

static void ota_download_timer_delete(void)
{
    BaseType_t status;
    HIA_LOG_DEBUG("ota_download_timer_delete start\n");
    if (ota_download_timer != NULL)
    {
        status = xTimerDelete(ota_download_timer, 0);
        if (status != pdPASS)
        {
            HIA_LOG_ERROR("[OTA]Failed to delete OTA download timer\n");
        }
        else
        {
            HIA_LOG_DEBUG("[OTA]OTA download timer deleted\n");
            ota_download_timer = NULL;
        }
    }
    else
    {
        HIA_LOG_INFO("[OTA]OTA download timer is NULL, no need to delete\n");
    }
}

void ota_task_init(void)
{
    HIA_LOG_INFO("[OTA] start\n");
    BaseType_t ota_res = xTaskCreate(ota_task, ("OTA HTTP"),
                         (1024), NULL,
                         (3U), NULL);
    if (ota_res != pdPASS) {
         HIA_LOG_ERROR("[OTA] ota_task create FAILED: %ld\n", ota_res);
    } else {
         HIA_LOG_INFO("[OTA] ota_task create SUCCESS\n");
    }
    //HIA_LOG_DEBUG("[DEBUG][HeapSize] Heap after ota_task create: %u\n", xPortGetFreeHeapSize());
    HIA_LOG_DEBUG("[OTA] end\n");
}
