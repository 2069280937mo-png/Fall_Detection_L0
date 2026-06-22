#ifndef __BT_HEALTH_H__
#define __BT_HEALTH_H__
#include <stdint.h>
/**
 * @brief 获取当前心率并发送通知
 *        函数内部会自动调用 app_bt_get_heart_rate 获取数据，然后发送 Notify
 */
void app_bt_report_heart_rate(void);

/**
 * @brief 获取当前心率
 * @return 心率值 (单位: 次/分)
 */
uint8_t app_bt_get_heart_rate(void);

// ===========================
/**
 * @brief 获取当前血氧并发送通知
 *        函数内部会自动调用 app_bt_get_spo2 获取数据，然后发送 Notify
 */
void app_bt_report_spo2(void);

/**
 * @brief 获取当前血氧
 * @return 血氧值 (单位: %)
 */
uint8_t app_bt_get_spo2(void);

// ===========================
/**
 * @brief 获取当前步数并发送通知
 *        函数内部会自动调用 app_bt_get_step_count 获取数据，然后发送 Notify
 */
void app_bt_report_step_count(void);

/**
 * @brief 获取当前步数
 * @return 步数值 (单位: 步)
 */
uint16_t app_bt_get_step_count(void);

#endif
