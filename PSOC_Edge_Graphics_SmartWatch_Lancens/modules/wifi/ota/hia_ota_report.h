#ifndef HIA_OTA_REPORT_H
#define HIA_OTA_REPORT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// OTA发送给UI的事件类型
typedef enum {
    OTA_UI_EVENT_IDLE = 0, //空闲

    OTA_UI_EVENT_CHECKING, //检查中
    OTA_UI_EVENT_CHECK_FAILED,//检查失败
    //OTA_UI_EVENT_CHECK_SUCCESS,//检查成功

    OTA_UI_EVENT_DOWNLOADING,//下载中
    OTA_UI_EVENT_DOWNLOAD_FAILED,//下载失败
    OTA_UI_EVENT_DOWNLOAD_SUCCESS,//下载成功

    OTA_UI_EVENT_INSTALLING,//安装中
    //OTA_UI_EVENT_INSTALL_FAILED,//安装失败
    //OTA_UI_EVENT_INSTALL_SUCCESS,//安装成功
} OTA_UI_EVENT;

// MQTT状态定义（按用户要求修改枚举项）
typedef enum {
    OTA_REPORT_NAME_STRATEGY = 0,
    OTA_REPORT_NAME_DOWNLOAD_START,
    OTA_REPORT_NAME_DOWNLOAD_STATUS,
    OTA_REPORT_NAME_DOWNLOAD_PROGRESS,//下载中
    OTA_REPORT_NAME_INSTALL_START,
    OTA_REPORT_NAME_INSTALL_STATUS
} OTA_REPORT_NAME;

// OTA事件上报结构体（严格按用户给定字段命名，不新增或删除其他字段）
typedef struct {
    // 升级策略
    int  fw_size;           // 升级包大小
    char fw_url[128];       // 升级包下载链接
    char fw_module[32];     // 升级包模块名
    char fw_checksum[64];   // 升级包校验和
    char fw_version[32];    // 升级包版本号

    // 下载开始

    // 下载结果
    char download_status[8];// 下载状态finish/failed
    char download_failed_code[64];  // 下载失败代码

    // 下载中进度
    char progress[8];       // 进度（字符串，例如 "0"~"100"）

    // 安装开始

    // 安装结果
    char install_status[8];// 安装状态finish/failed
    char install_failed_code[64];  // 安装失败代码
} report_info, *report_info_t;

void hia_ota_report_init(void);
bool hia_ota_report_send(OTA_REPORT_NAME event_type, const report_info_t report_info);
void hia_ota_send_event_ui(OTA_UI_EVENT event, int progress); //OTA


#endif // HIA_OTA_REPORT_H