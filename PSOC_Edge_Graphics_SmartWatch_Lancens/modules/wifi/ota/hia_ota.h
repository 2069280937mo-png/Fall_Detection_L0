#ifndef HIA_OTA_H
#define HIA_OTA_H

#include <stdbool.h>
#include "cy_result.h"
#include "cJSON.h"

#define APP_TASK_NAME                       ("OTA HTTP")
#define APP_TASK_STACK_SIZE                 (1024)
#define APP_TASK_PRIORITY                   (configMAX_PRIORITIES - 4)

#define HIA_OTA_MAX_DOWNLOAD_FAIL_CNT (3)
#define HIA_OTA_URL_MAX_LEN (2048)

typedef enum
{
    HIA_OTA_STATUS_IDLE = 0,
    HIA_OTA_STATUS_DOWNLOADING,
    HIA_OTA_STATUS_DOWNLOADFAIL,
    HIA_OTA_STATUS_DOWNLOADED,
    HIA_OTA_STATUS_INSTALLING,
    HIA_OTA_STATUS_INSTALLFAIL,
    HIA_OTA_STATUS_INSTALLED,
}HIA_OTA_STATUS;

typedef enum
{
    HIA_OTA_MODE_FULL = 0,
    HIA_OTA_MODE_RESUME = 1,
}HIA_OTA_MODE;

typedef enum
{
    HIA_OTA_UPDATE_MODE_FORCE = 0, //强制升级；服务下发升级
    HIA_OTA_UPDATE_MODE_NORMAL = 1, //常规升级；用户主动升级
}HIA_OTA_UPDATE_MODE;   

typedef enum
{
    HIA_OTA_FORCE_OK = 0,
    HIA_OTA_FORCE_FAIL_LOW_BATTERY = 1,
    HIA_OTA_FORCE_FAIL_NOT_ON_DOCK = 2,
    HIA_OTA_FORCE_FAIL_URL_INVALID = 3,
    HIA_OTA_FORCE_FAIL_BUSY = 4,
    HIA_OTA_FORCE_FAIL_CHARGER_UNKNOWN = 5
} HIA_OTA_FORCE_RESULT;

typedef struct
{
	bool download_fail_status;
    int download_fail_cnt;
    char ota_file_url[HIA_OTA_URL_MAX_LEN];
    HIA_OTA_STATUS status;
    HIA_OTA_UPDATE_MODE update_mode;
}HIA_OTA, *HIA_OTA_T;

void hia_ota_init(void);

//远程升级——服务下发
bool hia_update_remote_upgrade(cJSON *msg);
cy_rslt_t hia_ota_start_from_url(const char *url);
//全量下载
cy_rslt_t hia_ota_start_full(const char *url);
//断点续传
cy_rslt_t hia_ota_start_resume(const char *url);

void hia_ota_set_download_fail_status(bool status);
bool hia_ota_get_download_fail_status(void);
void hia_ota_set_ota_file_url(const char *url);
void hia_ota_get_ota_file_url(char *url, size_t size);
void hia_ota_set_download_fail_cnt(int cnt);
int hia_ota_get_download_fail_cnt(void);

void hia_ota_set_status(HIA_OTA_STATUS status);
HIA_OTA_STATUS hia_ota_get_status(void);

void hia_ota_on_mqtt_connected(void);
void hia_ota_set_update_mode(HIA_OTA_UPDATE_MODE mode);
HIA_OTA_UPDATE_MODE hia_ota_get_update_mode(void);

bool hia_ota_force_prepare_url(const char *raw_url, char *out_url, size_t out_size, HIA_OTA_FORCE_RESULT *out_result);
cy_rslt_t hia_ota_force_start_full(const char *url);

#endif /* HIA_OTA_H */
