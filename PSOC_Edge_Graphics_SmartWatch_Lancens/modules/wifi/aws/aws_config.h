#ifndef AWS_CONFIG_H_
#define AWS_CONFIG_H_

#include <stdint.h>
#include "user_data_layout.h"

#ifndef AWS_PSA_DEVICE_KEY_ID
#define AWS_PSA_DEVICE_KEY_ID  (0x10000001u)
#endif

#ifndef AWS_USE_PSA_PRIVATE_KEY
#define AWS_USE_PSA_PRIVATE_KEY 0
#endif

typedef enum
{
    AWS_REGION_CN = 0,
    AWS_REGION_US = 1,
    AWS_REGION_EU = 2
} aws_region_t;

#ifndef AWS_ACTIVE_REGION
#define AWS_ACTIVE_REGION AWS_REGION_CN
#endif

#ifndef AWS_USE_TEST_SERVER
#define AWS_USE_TEST_SERVER (1)
#endif

#ifndef AWS_IOT_MQTT_PORT
#define AWS_IOT_MQTT_PORT (8883u)
#endif

#ifndef AWS_FLEET_PROVISIONING_TEMPLATE
#define AWS_FLEET_PROVISIONING_TEMPLATE "hiawatch"
#endif

#ifndef AWS_MQTT_KEEP_ALIVE_SEC
#define AWS_MQTT_KEEP_ALIVE_SEC (60u)
#endif

#ifndef AWS_MQTT_TIMEOUT_MS
#define AWS_MQTT_TIMEOUT_MS (5000u)
#endif

#ifndef AWS_MQTT_NETWORK_BUFFER_SIZE
#define AWS_MQTT_NETWORK_BUFFER_SIZE (16u * 1024u)
#endif
//设备有密钥对生成的能力
#define AWS_TOPIC_CREATE_FROM_CSR_REQ "$aws/certificates/create-from-csr/json"
#define AWS_TOPIC_CREATE_FROM_CSR_ACCEPTED "$aws/certificates/create-from-csr/json/accepted"
#define AWS_TOPIC_CREATE_FROM_CSR_REJECTED "$aws/certificates/create-from-csr/json/rejected"
//设备无密钥对生成的能力，需要从aws获取密钥对
#define AWS_TOPIC_CREATE_REQ "$aws/certificates/create/json"
#define AWS_TOPIC_CREATE_ACCEPTED "$aws/certificates/create/json/accepted"
#define AWS_TOPIC_CREATE_REJECTED "$aws/certificates/create/json/rejected"

#define AWS_TOPIC_PROVISION_REQ_PREFIX "$aws/provisioning-templates/"
#define AWS_TOPIC_PROVISION_REQ_SUFFIX "/provision/json"
#define AWS_TOPIC_PROVISION_ACCEPTED_SUFFIX "/provision/json/accepted"
#define AWS_TOPIC_PROVISION_REJECTED_SUFFIX "/provision/json/rejected"

/* 
 * AWS 用户数据偏移地址定义已移至 user_data_layout.h
 * 
 * 可用宏定义（与原有地址保持一致）：
 * - AWS_USERDATA_OFFSET_DEVICE_CREDS_CN (0x00020000u) - 中国区域设备证书
 * - AWS_USERDATA_OFFSET_TOKEN_CN        (0x00030000u) - 中国区域 Token
 * - AWS_USERDATA_OFFSET_DEVICE_CREDS_US (0x00020000u) - 美国区域设备证书
 * - AWS_USERDATA_OFFSET_TOKEN_US        (0x00030000u) - 美国区域 Token
 * - AWS_USERDATA_OFFSET_DEVICE_CREDS_EU (0x00020000u) - 欧洲区域设备证书
 * - AWS_USERDATA_OFFSET_TOKEN_EU        (0x00030000u) - 欧洲区域 Token
 * - AWS_USERDATA_SECTOR_SIZE_BYTES      (0x00010000u) - 扇区大小 64KB
 */

#ifndef CY_MQTT_ACK_RECEIVE_TIMEOUT_MS
#define CY_MQTT_ACK_RECEIVE_TIMEOUT_MS (10000U)
#endif

#ifndef CY_MQTT_MESSAGE_SEND_TIMEOUT_MS
#define CY_MQTT_MESSAGE_SEND_TIMEOUT_MS (10000U)
#endif

#ifndef AWS_DEVICE_CERT_VALIDITY_DAYS
#define AWS_DEVICE_CERT_VALIDITY_DAYS (365u)
// #define AWS_DEVICE_CERT_VALIDITY_DAYS (90u)
#endif

#ifndef AWS_DEVICE_CERT_PRE_REFRESH_DAYS
#define AWS_DEVICE_CERT_PRE_REFRESH_DAYS (90u)
#endif

#endif /* AWS_CONFIG_H_ */
