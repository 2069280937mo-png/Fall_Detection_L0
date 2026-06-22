#ifndef MQTT_REPORT_H
#define MQTT_REPORT_H

#include <stdint.h>
#define HR_ENTRIES         3000          //最多上报数量
#define SPO2_ENTRIES         3000          //最多上报数量
#define STEP_ENTRIES         3000          //最多上报数量

#define MQTT_REPORT_INTERVAL_MS     300*1000U //上报间隔，设置为2min = 120s = 120 *1000ms

void mqtt_report_init(void);
void mqtt_report_stop(void);
void mqtt_report_pause(void);
void mqtt_report_resume(void);


//上报设备信息
void hia_report_devInfo(void);
//上报OTA更新请求
void hia_update_request(void);
//上报恢复出厂设置
void hia_report_factory_reset(void);
//上报解绑请求
void hia_report_unbind_request(void);
//上报分享绑定请求
void hia_report_bind_request(void);

#endif // MQTT_REPORT_H
