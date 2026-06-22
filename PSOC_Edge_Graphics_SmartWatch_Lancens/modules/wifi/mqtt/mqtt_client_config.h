/******************************************************************************
* File Name:   mqtt_client_config.h
*
* Description: This file contains all the configuration macros used by the
*              MQTT client in this example.
*
* Related Document: See README.md
*
*
*******************************************************************************
* Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

#ifndef MQTT_CLIENT_CONFIG_H_
#define MQTT_CLIENT_CONFIG_H_

#include "cy_mqtt_api.h"
#include "wifi_service.h"

//未注册则使用默认配置
#if 1
//#define MQTT_REGISTER_BROKER_ADDRESS               "192.168.3.16"  
#define MQTT_REGISTER_BROKER_ADDRESS               "52.81.5.225" 
#define MQTT_REGISTER_PORT                         1123
#define MQTT_REGISTER_USERNAME                     "life"
#define MQTT_REGISTER_PASSWORD                     "life"
#else
#define MQTT_REGISTER_BROKER_ADDRESS               "52.81.5.225"
#define MQTT_REGISTER_PORT                         1883
#define MQTT_REGISTER_USERNAME                     "device1"
#define MQTT_REGISTER_PASSWORD                     "device123"
#endif


//已注册则使用正式配置
#if 0
#define MQTT_BROKER_ADDRESS               "a1tlhu5izaqsc2.ats.iot.cn-north-1.amazonaws.com.cn"
#define MQTT_PORT                         8883
#define MQTT_USERNAME                     ""
#define MQTT_PASSWORD                     ""
#else
//#define MQTT_BROKER_ADDRESS               "192.168.3.16"
#define MQTT_BROKER_ADDRESS               "52.81.5.225"
#define MQTT_PORT                         1122
#define MQTT_USERNAME                     "admin"
#define MQTT_PASSWORD                     "emqx123456!@"
#endif

#define MQTT_SECURE_CONNECTION            ( 0 )

#define MQTT_PUB_TOPIC                    "ledstatus"
// 定义主题格式模板，%s 将在运行时被 UID 替换
#define MQTT_SUB_TOPIC_FMT                "ledstatusledstatusledstatusledstatus"
// 保留原定义作为默认值或编译占位
// #define MQTT_SUB_TOPIC                    "life/watch/" TEMP_UID "/set"


/* Set the QoS that is associated with the MQTT publish, and subscribe messages.
 * Valid choices are 0, 1, and 2. Other values should not be used in this macro.
 */
#define MQTT_MESSAGES_QOS                 ( 1 )

/* Configuration for the 'Last Will and Testament (LWT)'. It is an MQTT message
 * that will be published by the MQTT broker if the MQTT connection is
 * unexpectedly closed. This configuration is sent to the MQTT broker during
 * MQTT connect operation and the MQTT broker will publish the Will message on
 * the Will topic when it recognizes an unexpected disconnection from the client.
 *
 * If you want to use the last will message, set this macro to 1 and configure
 * the topic and will message, else 0.
 */
#define ENABLE_LWT_MESSAGE                ( 0 )
#if ENABLE_LWT_MESSAGE
    #define MQTT_WILL_TOPIC_NAME          MQTT_PUB_TOPIC "/will"
    #define MQTT_WILL_MESSAGE             ("MQTT client unexpectedly disconnected!")
#endif

/* MQTT messages which are published on the MQTT_PUB_TOPIC that controls the
 * device (user LED in this example) state in this code example.
 */
#define MQTT_DEVICE_ON_MESSAGE            "TURN ON"
#define MQTT_DEVICE_OFF_MESSAGE           "TURN OFF"


/******************* OTHER MQTT CLIENT CONFIGURATION MACROS *******************/
/* A unique client identifier to be used for every MQTT connection. */
#define MQTT_CLIENT_IDENTIFIER            "wb3d373763f44ea8a348c10556d04dbb"
// #define MQTT_CLIENT_IDENTIFIER            "psocedge-mqtt-client"
/* Every active MQTT connection must have a unique client identifier. If you
 * are using the above 'MQTT_CLIENT_IDENTIFIER' as client ID for multiple MQTT
 * connections simultaneously, set this macro to 1. The device will then
 * generate a unique client identifier by appending a timestamp to the
 * 'MQTT_CLIENT_IDENTIFIER' string. Example: 'psoc6-mqtt-client5927'
 */
#define GENERATE_UNIQUE_CLIENT_ID         ( 1 )

/* The timeout in milliseconds for MQTT operations in this example. */
#define MQTT_TIMEOUT_MS                   ( 5000 )

/* The keep-alive interval in seconds used for MQTT ping request. */
#define MQTT_KEEP_ALIVE_SECONDS           ( 120 )



/* The longest client identifier that an MQTT server must accept (as defined
 * by the MQTT 3.1.1 spec) is 23 characters. However some MQTT brokers support
 * longer client IDs. Configure this macro as per the MQTT broker specification.
 */
#define MQTT_CLIENT_IDENTIFIER_MAX_LEN    ( 32 )

/* As per Internet Assigned Numbers Authority (IANA) the port numbers assigned
 * for MQTT protocol are 1883 for non-secure connections and 8883 for secure
 * connections. In some cases there is a need to use other ports for MQTT like
 * port 443 (which is reserved for HTTPS). Application Layer Protocol
 * Negotiation (ALPN) is an extension to TLS that allows many protocols to be
 * used over a secure connection. The ALPN ProtocolNameList specifies the
 * protocols that the client would like to use to communicate over TLS.
 *
 * This macro specifies the ALPN Protocol Name to be used that is supported
 * by the MQTT broker in use.
 * Note: For AWS IoT, currently "x-amzn-mqtt-ca" is the only supported ALPN
 *       ProtocolName and it is only supported on port 443.
 *
 * Uncomment the below line and specify the ALPN Protocol Name to use this
 * feature.
 */
// #define MQTT_ALPN_PROTOCOL_NAME           "x-amzn-mqtt-ca"

/* Server Name Indication (SNI) is extension to the Transport Layer Security
 * (TLS) protocol. As required by some MQTT Brokers, SNI typically includes the
 * hostname in the Client Hello message sent during TLS handshake.
 *
 * Uncomment the below line and specify the SNI Host Name to use this extension
 * as specified by the MQTT Broker.
 */
// #define MQTT_SNI_HOSTNAME                 "SNI_HOST_NAME"

/* A Network buffer is allocated for sending and receiving MQTT packets over
 * the network. Specify the size of this buffer using this macro.
 *
 * Note: The minimum buffer size is defined by 'CY_MQTT_MIN_NETWORK_BUFFER_SIZE'
 * macro in the MQTT library. Please ensure this macro value is larger than
 * 'CY_MQTT_MIN_NETWORK_BUFFER_SIZE'.
 */
#define MQTT_NETWORK_BUFFER_SIZE          ( 256*CY_MQTT_MIN_NETWORK_BUFFER_SIZE )

/* MQTT re-connection time interval in milliseconds. */
#define MQTT_CONN_RETRY_INTERVAL_MS      (2000)


/**************** MQTT CLIENT CERTIFICATE CONFIGURATION MACROS ****************/

/* Configure the below credentials in case of a secure MQTT connection. */
/* PEM-encoded client certificate */
#define CLIENT_CERTIFICATE      \
"-----BEGIN CERTIFICATE-----\n" \
"MIIDWTCCAkGgAwIBAgIUSUMudwgzall3g7xa3q7hZCMOgj8wDQYJKoZIhvcNAQEL\n" \
"BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g\n" \
"SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI2MDMwMzAyNTM1\n" \
"MloXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0\n" \
"ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAMeSKPUigH2S95ZYSk2t\n" \
"AfGbUMNC5otCi05xG6CGRH5NB3kxLPtLBe6jLYXP8mGfPvVT/UfyQ+w9gKehiPxs\n" \
"grrZNsrn1ScQsgj9KR05t7x99BW8LRqMgOMShyTWFqtMu+F/WthOxyCkScJr4pYi\n" \
"kUvn3I1Tt3wpDYUtiyX1FNRlQ7JTdNJyUacXuX3pZRfueeHeue4XHDD6Os2PK8Dl\n" \
"BxLvVJhjAmYxmk2ng1GGpHOkx9jILQbRK+g6X933JKtvZBE69KHm+w5mDWgyqDo5\n" \
"x19ZFSKpOpNJicXuJ+cf0vL7QUHf+jiFOR/jBFsQtqI/M/q0nXK/Ytei/D/uc5iv\n" \
"Z5ECAwEAAaNgMF4wHwYDVR0jBBgwFoAUYFei2riL1vghpEfX8/vocJ5pDlcwHQYD\n" \
"VR0OBBYEFGwqjBNxy9VfdI9KU2D/ML37YSRmMAwGA1UdEwEB/wQCMAAwDgYDVR0P\n" \
"AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQBylXVybF8f+JDrzR1cD0awLfpe\n" \
"Lvx8Yh9dZcqG60j1z//8JtpiIWWcVh0uFebw9lo2iViBiPEzuM6YI3F4aR6/LKh4\n" \
"vodUaot4kS98uAFlEePk2bTDHFPm0ikhSoh8PMYtGeY3UZA2dal2SzObNP2QW3BF\n" \
"2E7LUODvlK50faFi3/ZzxoG9Adv7eDv9wIk6WDEZtMApADYtll1WReJ0RnBmXxjL\n" \
"aWdb1ZhsmLIf/rSfkb0Xm04i6hv9kTrPFt8fVf3MmwtLjfao7t6+Tlb7lEjMcfdq\n" \
"XdfMZC0Z5R0kDNm+hyJdf0r55UH7lNCM2rMqRT+Abp+SuxfldyMbP9tUwFCE\n" \
"-----END CERTIFICATE-----"

/* PEM-encoded client private key */
#define CLIENT_PRIVATE_KEY          \
"-----BEGIN RSA PRIVATE KEY-----\n" \
"MIIEpAIBAAKCAQEAx5Io9SKAfZL3llhKTa0B8ZtQw0Lmi0KLTnEboIZEfk0HeTEs\n" \
"+0sF7qMthc/yYZ8+9VP9R/JD7D2Ap6GI/GyCutk2yufVJxCyCP0pHTm3vH30Fbwt\n" \
"GoyA4xKHJNYWq0y74X9a2E7HIKRJwmviliKRS+fcjVO3fCkNhS2LJfUU1GVDslN0\n" \
"0nJRpxe5fellF+554d657hccMPo6zY8rwOUHEu9UmGMCZjGaTaeDUYakc6TH2Mgt\n" \
"BtEr6Dpf3fckq29kETr0oeb7DmYNaDKoOjnHX1kVIqk6k0mJxe4n5x/S8vtBQd/6\n" \
"OIU5H+MEWxC2oj8z+rSdcr9i16L8P+5zmK9nkQIDAQABAoIBAGLlDt7Kxhl0JrSd\n" \
"89QiE4CCkrbwBAamZxnr+uDFKFPeIAHyWHP+bWYf/oL81QODQlOX1z870mTS5Vos\n" \
"NhHAQ9gLo5dQ4tOE9nR131XYMDB7yeSrZz5sucHMgKPEY19nmwLXdVETWKHYR6TM\n" \
"iXAUmSOgNi7ieV5RiZ2hP/8DP9svoxp7w6ZVlbeuXimROA2mcKxeNlMQ3S8rsP0K\n" \
"VYQrFhVGa73sNLEKbjCjH/J4+Rv78YDNcPqaDPWTz/rZKJUR0HlBBoNC5rswczbU\n" \
"14tp5HHvNc3PaFH/T1Qa7zAFAis1lBSPO36cpbjejDURH5Wi/zvHTdR94PAICD1z\n" \
"iyhTd/ECgYEA5iuHn4akUjpk/YDhcYHXz1GXjc3HQo3w4EdrNI2m71k7ghtoMAP+\n" \
"s/56MfMhXwkHiBRXRmw3OWr3Fpj4W1TueUiiGu9SPgoUCy1OUNJ18XHJZyRNYMkV\n" \
"fXb3dyB0hrQkYMjqrc/d/KEGPnfZuw8gfERtA++K6HwfQo+rKjAZr+cCgYEA3feP\n" \
"VweP2YvBacmj9DnPKs84/mVvKI8B6To4IBN8cXWvpvDzfGuaG0nmpv6Ivy559Ea8\n" \
"Puv9jpojnejCGAWLb7GpiDgilJv1ko2Q1CPN7TsRLfAxHAZ+UxmgfYvk0xoLcdA9\n" \
"yaq1pLGH0e94RzouqlpAlkxHw36JrrxPM16RnccCgYEA4+0DNoPcQNk2nJp9pStR\n" \
"DCneDDxUL6HjgBT5ImeLgcU5WpPNTo8GMDO1ybTbvQJyBN0vt7r9zMwRtrzwY3Dt\n" \
"XgkBDe8j3++W/aJ1xS9EQD3PlWWrgkZeE4o1cDAhdCr7QyRy0H/hcYP7bOy+HbDT\n" \
"GHuiAJ27TpFrWzxt4S8UoM0CgYEApCEGMMg6qhYZMmwTe+ezNGh+MD4477ivJRIT\n" \
"pkRCZHMtKzhIEtxN25fNofXcj+GB9ArJ74z4tJVteLo/qxuOe0zXmw5HI7Qe5fsf\n" \
"+H1xK9XdYiaVaa+zgScV8T+cOCyuAb6FsbU1E07iq21zdtei4fxSfdBx0DClBjvg\n" \
"JI/tBMkCgYA0r7fwk4HhS+WcT6L9BdlVNhwpMhI/bo3Pgqhu6Ne+H+AliEq73h7y\n" \
"zILPXTqLnqxCiwu7P8PWKZ0iCn1NgTZ9h4Ar8jrMkkDv0Cs/4o6/BirpmUdw2kcU\n" \
"skOfx0Axzoh8B/FbTb+Wh4QWzdmbXoHr7aLjqCmLXhtF59kSNc7W/g==\n" \
"-----END RSA PRIVATE KEY-----"

/* PEM-encoded Root CA certificate */
#define ROOT_CA_CERTIFICATE     \
"-----BEGIN CERTIFICATE-----\n" \
"MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF\n" \
"ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6\n" \
"b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL\n" \
"MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv\n" \
"b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj\n" \
"ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM\n" \
"9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw\n" \
"IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6\n" \
"VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L\n" \
"93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm\n" \
"jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC\n" \
"AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA\n" \
"A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI\n" \
"U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs\n" \
"N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv\n" \
"o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU\n" \
"5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy\n" \
"rqXRfboQnoZsG4q5WTP468SQvvG5\n" \
"-----END CERTIFICATE-----"

/******************************************************************************
* Global Variables
*******************************************************************************/
extern cy_mqtt_broker_info_t broker_info;
extern cy_awsport_ssl_credentials_t  *security_info;
extern cy_mqtt_connect_info_t connection_info;


#endif /* MQTT_CLIENT_CONFIG_H_ */
