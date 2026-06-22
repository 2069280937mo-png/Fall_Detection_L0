#ifndef MQTT_ROUTER_H_
#define MQTT_ROUTER_H_

#include "cy_result.h"
#include <stdint.h>

/* 当 MQTT 成功连接后调用：完成注册或设备信息上报 */
void mqtt_router_on_mqtt_connected(void);

/* 当 MQTT 断开时调用：按需执行资源清理（当前为空实现，预留） */
void mqtt_router_on_mqtt_disconnected(void);

/* 服务器切换：取消订阅→断开→更新配置→重连→重新订阅→发布者重置 */
cy_rslt_t mqtt_router_switch_server(const char *hostname, uint16_t hostname_len,
                                    uint16_t port,
                                    const char *username, uint16_t username_len,
                                    const char *password, uint16_t password_len,
                                    const char *sub_topic, uint16_t sub_topic_len);

#endif
