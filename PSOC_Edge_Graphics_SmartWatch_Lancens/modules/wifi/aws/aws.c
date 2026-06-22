#include "aws.h"
#include "aws_config.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "cy_mqtt_api.h"
#include "cy_result.h"

#include "wifi_manager.h"
#include "wifi_service.h"
#include "hia_time.h"
#include "hia_log.h"
#include "log_control.h"

#include "cJSON.h"
#include "user_data_storage.h"
#include "hia_register.h"
#include "mqtt_report.h"
#include "mqtt_app.h"
#include "mqtt_client_config.h"
#include "hia_ota.h"
#include "core_data_exchange_cm55.h"
#include "aws_jobs.h"

#include "mbedtls/pk.h"
#include "mbedtls/ecp.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/md.h"
#include "mbedtls/x509_csr.h"
#include "psa/crypto.h"
#if defined(MBEDTLS_X509_CSR_WRITE_C) && defined(MBEDTLS_PEM_WRITE_C)
#define AWS_HAVE_CSR_WRITE 1
#else
#define AWS_HAVE_CSR_WRITE 0
#endif

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define AWS_PROVISION_DIAG 0

typedef enum
{
    AWS_CMD_PROVISION_IF_NEEDED = 1,
    AWS_CMD_ROTATE_CERTIFICATE = 2,
    AWS_CMD_WIFI_CONNECTED = 3,
    AWS_CMD_WIFI_DISCONNECTED = 4
} aws_cmd_t;

typedef struct
{
    char *topic;
    uint16_t topic_len;
    char *payload;
    size_t payload_len;
} aws_rx_msg_t;

typedef struct
{
    cy_mqtt_t handle;
    uint8_t *network_buf;
    QueueHandle_t rx_q;
    bool connected;
    char *hostname;
    uint16_t hostname_len;
    uint16_t port;
    cy_awsport_ssl_credentials_t creds;
    char *root_ca_copy;
    char *client_cert_copy;
    char *client_key_copy;
    uint32_t client_key_id;
    bool client_key_is_id;
} aws_mqtt_ctx_t;

typedef struct
{
    char *aws_url;
    char *root_ca;
    char *claim_cert;
    char *claim_key;
} aws_claim_profile_t;

typedef struct
{
    char *device_cert;
    char *certificate_id;
    char *device_key; /* This now stores the public key from AWS / generated */
} aws_device_creds_t;

static char aws_step_tag[16] = "S0";
static bool aws_sha256_hex(const void *data, size_t len, char out_hex[65]);
static bool aws_flash_read_blob_quiet(uint32_t base_offset, char **out, uint32_t *out_len);
static bool aws_device_creds_load(aws_region_t region, aws_device_creds_t *out_creds);
static void aws_device_creds_free(aws_device_creds_t *c);

static void aws_diag_dump_blob(uint32_t base_offset, const char *tag)
{
    (void)base_offset;
    (void)tag;
}

static void aws_diag_dump_device_creds_fields(aws_region_t region)
{
    (void)region;
}

static bool aws_psa_init_once(void)
{
    static bool inited = false;
    if (inited) return true;
    psa_status_t st = psa_crypto_init();
    if (st != PSA_SUCCESS)
    {
        HIA_LOG_ERROR("%s [PSA] psa_crypto_init failed: %ld\n", aws_step_tag, (long)st);
        return false;
    }
    inited = true;
    return true;
}

static TaskHandle_t aws_task_handle = NULL;
static TaskHandle_t aws_rx_task_handle = NULL;
static QueueHandle_t aws_cmd_q = NULL;
static aws_mqtt_ctx_t aws_mqtt = {0};
static bool aws_connected = false;
static volatile int aws_disconnect_suppress_depth = 0;
static char aws_template_name[64] = {0};

static void aws_set_step_tag(const char *tag)
{
    if (tag == NULL || tag[0] == '\0')
    {
        strcpy(aws_step_tag, "S0");
        return;
    }
    strncpy(aws_step_tag, tag, sizeof(aws_step_tag) - 1);
    aws_step_tag[sizeof(aws_step_tag) - 1] = '\0';
}

static void aws_pem_unescape_inplace(char *s)
{
    if (s == NULL) return;

    char *r = s;
    char *w = s;
    while (*r)
    {
        if (r[0] == '\\' && r[1] == 'n')
        {
            *w++ = '\n';
            r += 2;
            continue;
        }
        if (r[0] == '\\' && r[1] == 'r')
        {
            *w++ = '\r';
            r += 2;
            continue;
        }
        *w++ = *r++;
    }
    *w = '\0';
}




static cy_rslt_t aws_mqtt_subscribe_one(aws_mqtt_ctx_t *ctx, const char *topic, cy_mqtt_qos_t qos);
static void aws_mqtt_free_rx_msg(aws_rx_msg_t *msg);
static bool aws_device_pubkey_load(aws_region_t region, char **out_pubkey);
#if !AWS_USE_PSA_PRIVATE_KEY
static bool aws_device_key_load(aws_region_t region, char **out_key_pem);
#endif

static void aws_rx_dispatch_task(void *arg)
{
    (void)arg;
    for (;;)
    {
        aws_rx_msg_t rx = {0};
        if (aws_mqtt.rx_q == NULL)
        {
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        if (xQueueReceive(aws_mqtt.rx_q, &rx, portMAX_DELAY) == pdTRUE)
        {
            if (rx.topic != NULL && rx.payload != NULL && rx.topic_len >= 5U && (strncmp(rx.topic, "life/", 5U) == 0))
            {
                mqttApp_msg_handle(rx.topic, (int)rx.topic_len, rx.payload, (int)rx.payload_len);
            }
            else if (rx.topic != NULL && rx.payload != NULL && rx.topic_len >= 5U && (strncmp(rx.topic, "$aws/", 5U) == 0))
            {
                aws_jobs_handle_message(rx.topic, rx.topic_len, rx.payload, rx.payload_len);
            }
            aws_mqtt_free_rx_msg(&rx);
        }
    }
}

static void aws_pem_log_stats(const char *name, const char *pem)
{
#if !AWS_PROVISION_DIAG
    (void)name;
    (void)pem;
    return;
#endif
    if (name == NULL) name = "";
    if (pem == NULL)
    {
        HIA_LOG_INFO("%s [PEM] %s: NULL\n", aws_step_tag, name);
        return;
    }

    size_t len = strlen(pem);
    size_t nl = 0;
    size_t esc_nl = 0;
    for (size_t i = 0; pem[i] != '\0'; ++i)
    {
        if (pem[i] == '\n') nl++;
        if (pem[i] == '\\' && pem[i + 1] == 'n') esc_nl++;
    }
    HIA_LOG_INFO("%s [PEM] %s: len=%lu newline=%lu escaped_newline=%lu\n",
                 aws_step_tag, name, (unsigned long)len, (unsigned long)nl, (unsigned long)esc_nl);
    HIA_LOG_INFO("%s [PEM] %s: head=%.24s\n", aws_step_tag, name, pem);
}

static void aws_log_private_key_fingerprint(const char *name, const char *key_pem)
{
#if !AWS_PROVISION_DIAG
    (void)name;
    (void)key_pem;
    return;
#endif
    if (name == NULL) name = "key";
    if (key_pem == NULL)
    {
        HIA_LOG_INFO("%s [KEY] %s: NULL\n", aws_step_tag, name);
        return;
    }

    aws_pem_log_stats(name, key_pem);

    char key_sha[65];
    if (aws_sha256_hex(key_pem, strlen(key_pem), key_sha))
    {
        HIA_LOG_INFO("%s [KEY] %s: sha256=%s len=%lu\n",
                     aws_step_tag,
                     name,
                     key_sha,
                     (unsigned long)strlen(key_pem));
    }

    char *tmp = (char *)pvPortMalloc(strlen(key_pem) + 1);
    if (tmp == NULL)
    {
        HIA_LOG_INFO("%s [KEY] %s: tmp alloc failed\n", aws_step_tag, name);
        return;
    }
    strcpy(tmp, key_pem);
    aws_pem_unescape_inplace(tmp);

    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context drbg;
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&drbg);
    const char *pers = "aws_key_fp";
    if (mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy,
                              (const unsigned char *)pers, strlen(pers)) != 0)
    {
        vPortFree(tmp);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return;
    }

    mbedtls_pk_context key;
    mbedtls_pk_init(&key);
    int parse_ret = mbedtls_pk_parse_key(&key,
                             (const unsigned char *)tmp,
                             strlen(tmp) + 1,
                             NULL,
                             0,
                             mbedtls_ctr_drbg_random,
                             &drbg);
    if (parse_ret != 0)
    {
        /* Try parsing as public key since we now store public keys for device creds */
        parse_ret = mbedtls_pk_parse_public_key(&key, (const unsigned char *)tmp, strlen(tmp) + 1);
    }

    if (parse_ret == 0)
    {
        unsigned char *pub_buf = (unsigned char *)pvPortMalloc(1024);
        if (pub_buf)
        {
            memset(pub_buf, 0, 1024);
            if (mbedtls_pk_write_pubkey_pem(&key, pub_buf, 1024) == 0)
            {
                char pub_sha[65];
                if (aws_sha256_hex(pub_buf, strlen((char *)pub_buf), pub_sha))
                {
                    HIA_LOG_INFO("%s [KEY] %s: pubkey_pem_sha256=%s pubkey_len=%lu\n",
                                 aws_step_tag,
                                 name,
                                 pub_sha,
                                 (unsigned long)strlen((char *)pub_buf));
                }
            }
            vPortFree(pub_buf);
        }
    }

    mbedtls_pk_free(&key);
    mbedtls_ctr_drbg_free(&drbg);
    mbedtls_entropy_free(&entropy);
    vPortFree(tmp);
}

static bool aws_wait_for_time_ready(uint32_t timeout_ms)
{
    TickType_t start = xTaskGetTickCount();
    TickType_t timeout_ticks = pdMS_TO_TICKS(timeout_ms);
    while ((xTaskGetTickCount() - start) < timeout_ticks)
    {
        long long ms = 0;
        if (hia_time_fetch_network_epoch_ms(&ms))
        {
            if (ms > 1600000000000LL)
            {
                unsigned long epoch_s = (unsigned long)(ms / 1000LL);
                HIA_LOG_INFO("%s [TIME] ready epoch_s=%lu\n", aws_step_tag, epoch_s);
                return true;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(300));
    }
    HIA_LOG_INFO("%s [TIME] ready timeout\n", aws_step_tag);
    return false;
}

static const char *aws_region_to_string(aws_region_t region)
{
    switch (region)
    {
        case AWS_REGION_CN: return "cn";
        case AWS_REGION_US: return "us";
        case AWS_REGION_EU: return "eu";
        default: return "cn";
    }
}

static uint32_t aws_device_creds_offset(aws_region_t region)
{
    switch (region)
    {
        case AWS_REGION_US:
            return AWS_USERDATA_OFFSET_DEVICE_CREDS_US;
        case AWS_REGION_EU:
            return AWS_USERDATA_OFFSET_DEVICE_CREDS_EU;
        case AWS_REGION_CN:
            return AWS_USERDATA_OFFSET_DEVICE_CREDS_CN;
        default:
            return 0;  
    }
}

static void aws_free_str(char **p)
{
    if (p && *p)
    {
        vPortFree(*p);
        *p = NULL;
    }
}

static void aws_json_redact_secrets(cJSON *node)
{
    if (node == NULL)
    {
        return;
    }

    if (node->type == cJSON_Object)
    {
        const char *keys[] = { "claimPrivateKey", "pendingClaimPrivateKey", "privateKey", "certificateOwnershipToken", "prodSecret" };
        for (size_t i = 0; i < (sizeof(keys) / sizeof(keys[0])); ++i)
        {
            cJSON *it = cJSON_GetObjectItem(node, keys[i]);
            if (it && it->type == cJSON_String && it->valuestring != NULL)
            {
                cJSON_DeleteItemFromObject(node, keys[i]);
                cJSON_AddStringToObject(node, keys[i], "<redacted>");
            }
        }
        for (cJSON *child = node->child; child != NULL; child = child->next)
        {
            aws_json_redact_secrets(child);
        }
        return;
    }

    if (node->type == cJSON_Array)
    {
        for (cJSON *child = node->child; child != NULL; child = child->next)
        {
            aws_json_redact_secrets(child);
        }
        return;
    }
}

static bool aws_sha256_hex(const void *data, size_t len, char out_hex[65])
{
    if (data == NULL || out_hex == NULL)
    {
        return false;
    }

    const mbedtls_md_info_t *md_info = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if (md_info == NULL)
    {
        return false;
    }

    unsigned char digest[32];
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    int ret = mbedtls_md_setup(&ctx, md_info, 0);
    if (ret == 0) ret = mbedtls_md_starts(&ctx);
    if (ret == 0) ret = mbedtls_md_update(&ctx, (const unsigned char *)data, len);
    if (ret == 0) ret = mbedtls_md_finish(&ctx, digest);
    mbedtls_md_free(&ctx);
    if (ret != 0)
    {
        return false;
    }

    static const char *hex = "0123456789abcdef";
    for (int i = 0; i < 32; ++i)
    {
        out_hex[i * 2 + 0] = hex[(digest[i] >> 4) & 0x0F];
        out_hex[i * 2 + 1] = hex[(digest[i] >> 0) & 0x0F];
    }
    out_hex[64] = '\0';
    return true;
}

static void aws_log_payload_sanitized(const char *tag, const char *payload)
{
#if !AWS_PROVISION_DIAG
    (void)tag;
    (void)payload;
    return;
#endif
    if (tag == NULL)
    {
        tag = "aws";
    }
    if (payload == NULL)
    {
        HIA_LOG_DEBUG("%s %s: payload=<null>\n", aws_step_tag, tag);
        return;
    }

    cJSON *root = cJSON_Parse(payload);
    if (root)
    {
        aws_json_redact_secrets(root);
        char *s = cJSON_PrintUnformatted(root);
        if (s)
        {
            HIA_LOG_DEBUG("%s %s: payload=%s\n", aws_step_tag, tag, s);
            free(s);
        }
        cJSON_Delete(root);
        return;
    }

    char sha[65];
    if (aws_sha256_hex(payload, strlen(payload), sha))
    {
        HIA_LOG_INFO("%s %s: payload_sha256=%s len=%lu\n", aws_step_tag, tag, sha, (unsigned long)strlen(payload));
        return;
    }
    HIA_LOG_INFO("%s %s: payload_len=%lu\n", aws_step_tag, tag, (unsigned long)strlen(payload));
}

static bool aws_flash_read_blob(uint32_t base_offset, char **out)
{
    if (out == NULL)
    {
        return false;
    }
    *out = NULL;

    typedef struct
    {
        uint32_t magic;
        uint32_t stored_len;
        uint32_t crc32;
        uint32_t reserved;
    } aws_flash_blob_hdr_t;

    const uint32_t AWS_FLASH_BLOB_MAGIC = 0x42535741u;

    uint32_t word0 = 0;
    cy_rslt_t rslt = user_data_read(base_offset, (uint8_t *)&word0, sizeof(word0));
    if (rslt != CY_RSLT_SUCCESS)
    {
        return false;
    }

    uint32_t stored_len = 0;
    uint32_t expected_crc = 0;
    uint32_t header_size = sizeof(uint32_t);
    uint32_t data_offset = base_offset + sizeof(uint32_t);

    if (word0 == AWS_FLASH_BLOB_MAGIC)
    {
        aws_flash_blob_hdr_t hdr = {0};
        rslt = user_data_read(base_offset, (uint8_t *)&hdr, sizeof(hdr));
        if (rslt != CY_RSLT_SUCCESS)
        {
            return false;
        }
        stored_len = hdr.stored_len;
        expected_crc = hdr.crc32;
        header_size = (uint32_t)sizeof(hdr);
        data_offset = base_offset + header_size;
    }
    else
    {
        stored_len = word0;
    }

    if (stored_len == 0 || stored_len == 0xFFFFFFFFu)
    {
        return false;
    }
    if (stored_len > (AWS_USERDATA_SECTOR_SIZE_BYTES - header_size))
    {
        return false;
    }

    char *buf = (char *)pvPortMalloc(stored_len);
    if (buf == NULL)
    {
        return false;
    }

    rslt = user_data_read(data_offset, (uint8_t *)buf, stored_len);
    if (rslt != CY_RSLT_SUCCESS)
    {
        vPortFree(buf);
        return false;
    }

    buf[stored_len - 1] = '\0';

    if (word0 == AWS_FLASH_BLOB_MAGIC)
    {
        uint32_t crc = 0xFFFFFFFFu;
        for (uint32_t i = 0; i < stored_len; i++)
        {
            crc ^= (uint8_t)buf[i];
            for (int b = 0; b < 8; b++)
            {
                uint32_t mask = (uint32_t)(-(int)(crc & 1u));
                crc = (crc >> 1) ^ (0xEDB88320u & mask);
            }
        }
        crc ^= 0xFFFFFFFFu;
        if (crc != expected_crc)
        {
            vPortFree(buf);
            return false;
        }
    }

    *out = buf;
    return true;
}

static bool aws_flash_read_blob_quiet(uint32_t base_offset, char **out, uint32_t *out_len)
{
    if (out == NULL || out_len == NULL)
    {
        return false;
    }
    *out = NULL;
    *out_len = 0;

    typedef struct
    {
        uint32_t magic;
        uint32_t stored_len;
        uint32_t crc32;
        uint32_t reserved;
    } aws_flash_blob_hdr_t;

    const uint32_t AWS_FLASH_BLOB_MAGIC = 0x42535741u;

    uint32_t word0 = 0;
    cy_rslt_t rslt = user_data_read(base_offset, (uint8_t *)&word0, sizeof(word0));
    if (rslt != CY_RSLT_SUCCESS)
    {
        return false;
    }

    uint32_t stored_len = 0;
    uint32_t expected_crc = 0;
    uint32_t header_size = sizeof(uint32_t);
    uint32_t data_offset = base_offset + sizeof(uint32_t);

    if (word0 == AWS_FLASH_BLOB_MAGIC)
    {
        aws_flash_blob_hdr_t hdr = {0};
        rslt = user_data_read(base_offset, (uint8_t *)&hdr, sizeof(hdr));
        if (rslt != CY_RSLT_SUCCESS)
        {
            return false;
        }
        stored_len = hdr.stored_len;
        expected_crc = hdr.crc32;
        header_size = (uint32_t)sizeof(hdr);
        data_offset = base_offset + header_size;
    }
    else
    {
        stored_len = word0;
    }

    if (stored_len == 0 || stored_len == 0xFFFFFFFFu)
    {
        return false;
    }
    if (stored_len > (AWS_USERDATA_SECTOR_SIZE_BYTES - header_size))
    {
        return false;
    }

    char *buf = (char *)pvPortMalloc(stored_len);
    if (buf == NULL)
    {
        return false;
    }

    rslt = user_data_read(data_offset, (uint8_t *)buf, stored_len);
    if (rslt != CY_RSLT_SUCCESS)
    {
        vPortFree(buf);
        return false;
    }

    buf[stored_len - 1] = '\0';

    if (word0 == AWS_FLASH_BLOB_MAGIC)
    {
        uint32_t crc = 0xFFFFFFFFu;
        for (uint32_t i = 0; i < stored_len; i++)
        {
            crc ^= (uint8_t)buf[i];
            for (int b = 0; b < 8; b++)
            {
                uint32_t mask = (uint32_t)(-(int)(crc & 1u));
                crc = (crc >> 1) ^ (0xEDB88320u & mask);
            }
        }
        crc ^= 0xFFFFFFFFu;
        if (crc != expected_crc)
        {
            vPortFree(buf);
            return false;
        }
    }

    *out = buf;
    *out_len = stored_len;
    return true;
}

static bool aws_flash_write_blob(uint32_t base_offset, const char *str)
{
    if (str == NULL)
    {
        return false;
    }

    typedef struct
    {
        uint32_t magic;
        uint32_t stored_len;
        uint32_t crc32;
        uint32_t reserved;
    } aws_flash_blob_hdr_t;

    const uint32_t AWS_FLASH_BLOB_MAGIC = 0x42535741u;

    size_t len = strlen(str) + 1;
    if (len > (AWS_USERDATA_SECTOR_SIZE_BYTES - sizeof(aws_flash_blob_hdr_t)))
    {
        return false;
    }

    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++)
    {
        crc ^= (uint8_t)str[i];
        for (int b = 0; b < 8; b++)
        {
            uint32_t mask = (uint32_t)(-(int)(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    crc ^= 0xFFFFFFFFu;

    aws_flash_blob_hdr_t hdr = {0};
    hdr.magic = AWS_FLASH_BLOB_MAGIC;
    hdr.stored_len = (uint32_t)len;
    hdr.crc32 = crc;
    hdr.reserved = 0;

    size_t blob_len = sizeof(hdr) + len;
    uint8_t *blob = (uint8_t *)pvPortMalloc(blob_len);
    if (blob == NULL)
    {
        return false;
    }

    memcpy(blob, &hdr, sizeof(hdr));
    memcpy(blob + sizeof(hdr), str, len);

    cy_rslt_t rslt = user_data_write(base_offset, blob, blob_len);
    vPortFree(blob);
    return (rslt == CY_RSLT_SUCCESS);
}

static cJSON *aws_parse_flash_json(uint32_t base_offset)
{
    char *json_str = NULL;
    if (!aws_flash_read_blob(base_offset, &json_str))
    {
        return NULL;
    }

    cJSON *root = cJSON_Parse(json_str);
    vPortFree(json_str);
    return root;
}

static bool aws_flash_write_json(uint32_t base_offset, cJSON *root)
{
    if (root == NULL)
    {
        return false;
    }
    char *json_str = cJSON_PrintUnformatted(root);
    if (json_str == NULL)
    {
        return false;
    }
    size_t len = strlen(json_str) + 1;
    if (len > (AWS_USERDATA_SECTOR_SIZE_BYTES - sizeof(uint32_t)))
    {
        free(json_str);
        return false;
    }
    bool ok = aws_flash_write_blob(base_offset, json_str);
    free(json_str);
    return ok;
}
static const char *aws_get_string_any(cJSON *obj, const char *k1, const char *k2, const char *k3, const char *k4, const char *k5)
{
    const char *keys[5] = {k1, k2, k3, k4, k5};
    for (size_t i = 0; i < 5; i++)
    {
        if (keys[i] == NULL) continue;
        cJSON *it = cJSON_GetObjectItem(obj, keys[i]);
        if (it && it->type == cJSON_String && it->valuestring)
        {
            return it->valuestring;
        }
    }
    return NULL;
}

static cJSON *aws_find_region_in_array(cJSON *arr, const char *region)
{
    if (arr == NULL || arr->type != cJSON_Array) return NULL;

    cJSON *it = arr->child;
    while (it)
    {
        if (it->type == cJSON_Object)
        {
            cJSON *r = cJSON_GetObjectItem(it, "region");
            if (r && r->type == cJSON_String && r->valuestring && strcmp(r->valuestring, region) == 0)
            {
                return it;
            }
        }
        it = it->next;
    }

    if (arr->child && arr->child->type == cJSON_Object)
    {
        return arr->child;
    }

    return NULL;
}

static cJSON *aws_select_region_entry(cJSON *root, const char *region)
{
    if (root == NULL || region == NULL)
    {
        return NULL;
    }

    if (root->type == cJSON_Array)
    {
        return aws_find_region_in_array(root, region);
    }

    if (root->type != cJSON_Object)
    {
        return NULL;
    }

    cJSON *arr = cJSON_GetObjectItem(root, "claimInfos");
    cJSON *hit = aws_find_region_in_array(arr, region);
    if (hit) return hit;

    arr = cJSON_GetObjectItem(root, "testServer");
    hit = aws_find_region_in_array(arr, region);
    if (hit) return hit;

    arr = cJSON_GetObjectItem(root, "prodServer");
    hit = aws_find_region_in_array(arr, region);
    if (hit) return hit;

    cJSON *direct = cJSON_GetObjectItem(root, region);
    if (direct && direct->type == cJSON_Object)
    {
        return direct;
    }

    const char *aws_url = aws_get_string_any(root, "awsUrl", "awsURL", "endpoint", "host", "url");
    if (aws_url)
    {
        return root;
    }

    return NULL;
}

static uint32_t aws_token_offset_for_region(aws_region_t region)
{
    switch (region)
    {
        case AWS_REGION_US:
            return AWS_USERDATA_OFFSET_TOKEN_US;
        case AWS_REGION_EU:
            return AWS_USERDATA_OFFSET_TOKEN_EU;
        case AWS_REGION_CN:
        default:
            return AWS_USERDATA_OFFSET_TOKEN_CN;
    }
}

static cJSON *aws_load_server_json(void)
{
    return aws_parse_flash_json(MQTT_USERDATA_OFFSET_SERVER);
}

static bool aws_save_server_json(cJSON *root)
{
    return aws_flash_write_json(MQTT_USERDATA_OFFSET_SERVER, root);
}

static cJSON *aws_get_region_obj(cJSON *root, aws_region_t region)
{
    if (root == NULL) return NULL;
    const char *rname = aws_region_to_string(region);
    return aws_select_region_entry(root, rname);
}

static bool aws_token_load(aws_region_t region, char **out_token, long long *out_ts_ms)
{
    if (out_token == NULL || out_ts_ms == NULL) return false;
    *out_token = NULL;
    *out_ts_ms = 0;

    uint32_t off = aws_token_offset_for_region(region);
    char *raw = NULL;
    if (!aws_flash_read_blob(off, &raw))
    {
        return false;
    }

    cJSON *root = cJSON_Parse(raw);
    vPortFree(raw);
    if (root == NULL)
    {
        return false;
    }

    cJSON *tok = cJSON_GetObjectItem(root, "certificateOwnershipToken");
    cJSON *ts = cJSON_GetObjectItem(root, "TokenValidityTs");
    if (tok == NULL || tok->type != cJSON_String || tok->valuestring == NULL ||
        ts == NULL || ts->type != cJSON_Number)
    {
#if AWS_PROVISION_DIAG
        HIA_LOG_INFO("%s [DIAG][TOKEN] invalid json fields offset=0x%08lx\n",
                     aws_step_tag,
                     (unsigned long)off);
#endif
        cJSON_Delete(root);
        return false;
    }

    size_t tlen = strlen(tok->valuestring) + 1;
    char *t = (char *)pvPortMalloc(tlen);
    if (t == NULL)
    {
        cJSON_Delete(root);
        return false;
    }
    memcpy(t, tok->valuestring, tlen);
    *out_token = t;
    *out_ts_ms = (long long)ts->valuedouble;
    cJSON_Delete(root);
    return true;
}

static bool aws_token_store(aws_region_t region, const char *token, long long ts_ms)
{
    if (token == NULL) return false;
    uint32_t off = aws_token_offset_for_region(region);
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return false;
    cJSON_AddStringToObject(root, "certificateOwnershipToken", token);
    cJSON_AddNumberToObject(root, "TokenValidityTs", (double)ts_ms);
    bool ok = aws_flash_write_json(off, root);
    cJSON_Delete(root);
    return ok;
}

static bool aws_token_is_expired(long long token_ts_ms, long long now_ms)
{
    if (token_ts_ms <= 0 || now_ms <= 0) return true;
    return (now_ms - token_ts_ms) > (60LL * 60LL * 1000LL);
}

static int aws_json_get_int(cJSON *obj, const char *key, int default_val)
{
    cJSON *it = cJSON_GetObjectItem(obj, key);
    if (it && it->type == cJSON_Number)
    {
        return (int)(it->valuedouble);
    }
    return default_val;
}

static long long aws_json_get_ll(cJSON *obj, const char *key, long long default_val)
{
    cJSON *it = cJSON_GetObjectItem(obj, key);
    if (it && it->type == cJSON_Number)
    {
        return (long long)(it->valuedouble);
    }
    return default_val;
}

static void aws_json_set_int(cJSON *obj, const char *key, int v)
{
    cJSON *it = cJSON_GetObjectItem(obj, key);
    if (it)
    {
        cJSON_DeleteItemFromObject(obj, key);
    }
    cJSON_AddNumberToObject(obj, key, (double)v);
}

static void aws_json_set_ll(cJSON *obj, const char *key, long long v)
{
    cJSON *it = cJSON_GetObjectItem(obj, key);
    if (it)
    {
        cJSON_DeleteItemFromObject(obj, key);
    }
    cJSON_AddNumberToObject(obj, key, (double)v);
}

static void aws_json_set_string(cJSON *obj, const char *key, const char *v)
{
    cJSON *it = cJSON_GetObjectItem(obj, key);
    if (it)
    {
        cJSON_DeleteItemFromObject(obj, key);
    }
    if (v)
    {
        cJSON_AddStringToObject(obj, key, v);
    }
}

static bool aws_generate_csr_from_psa_key(const char *dev_id, char **out_csr_pem)
{
    if (dev_id == NULL || out_csr_pem == NULL) return false;
    *out_csr_pem = NULL;

    if (!aws_psa_init_once())
    {
        return false;
    }

    psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
    psa_status_t status = psa_get_key_attributes(AWS_PSA_DEVICE_KEY_ID, &attributes);
    if (status != PSA_SUCCESS)
    {
        HIA_LOG_ERROR("%s [PSA] Key not found for CSR generation: %ld\n", aws_step_tag, status);
        return false;
    }

    mbedtls_pk_context opaque_pk;
    mbedtls_pk_init(&opaque_pk);
    int ret = mbedtls_pk_setup_opaque(&opaque_pk, AWS_PSA_DEVICE_KEY_ID);
    if (ret != 0)
    {
        HIA_LOG_ERROR("%s [PSA] mbedtls_pk_setup_opaque failed: -0x%04x\n", aws_step_tag, -ret);
        return false;
    }

    mbedtls_x509write_csr csr;
    mbedtls_x509write_csr_init(&csr);
    mbedtls_x509write_csr_set_md_alg(&csr, MBEDTLS_MD_SHA256);
    mbedtls_x509write_csr_set_key(&csr, &opaque_pk);

    char subj[80];
    snprintf(subj, sizeof(subj), "CN=%s", dev_id);
    if (mbedtls_x509write_csr_set_subject_name(&csr, subj) != 0)
    {
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&opaque_pk);
        return false;
    }

    unsigned char *csr_buf = (unsigned char *)pvPortMalloc(2048);
    if (csr_buf == NULL)
    {
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&opaque_pk);
        return false;
    }
    memset(csr_buf, 0, 2048);

    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context drbg;
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&drbg);
    const char *pers = "aws_csr";
    mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy,
                          (const unsigned char *)pers, strlen(pers));

    if (mbedtls_x509write_csr_pem(&csr, csr_buf, 2048, mbedtls_ctr_drbg_random, &drbg) != 0)
    {
        vPortFree(csr_buf);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&opaque_pk);
        return false;
    }

    size_t csr_len = strlen((char *)csr_buf) + 1;
    char *out = (char *)pvPortMalloc(csr_len);
    if (out == NULL)
    {
        vPortFree(csr_buf);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&opaque_pk);
        return false;
    }
    memcpy(out, csr_buf, csr_len);
    vPortFree(csr_buf);

    mbedtls_ctr_drbg_free(&drbg);
    mbedtls_entropy_free(&entropy);
    mbedtls_x509write_csr_free(&csr);
    mbedtls_pk_free(&opaque_pk);

    char sha[65];
    if (aws_sha256_hex(out, strlen(out), sha))
    {
        HIA_LOG_INFO("%s [S3] reuse key -> csr_sha256=%s csr_len=%lu\n",
                     aws_step_tag,
                     sha,
                     (unsigned long)strlen(out));
    }
    *out_csr_pem = out;
    return true;
}

#if !AWS_USE_PSA_PRIVATE_KEY
static bool aws_private_key_pem_is_parseable(const char *pem)
{
    if (pem == NULL || pem[0] == '\0') return false;
    if (strstr(pem, "BEGIN PRIVATE KEY") == NULL &&
        strstr(pem, "BEGIN EC PRIVATE KEY") == NULL &&
        strstr(pem, "BEGIN RSA PRIVATE KEY") == NULL)
    {
        return false;
    }

    char *tmp = (char *)pvPortMalloc(strlen(pem) + 1);
    if (tmp == NULL)
    {
        return false;
    }
    strcpy(tmp, pem);
    aws_pem_unescape_inplace(tmp);

    mbedtls_pk_context key;
    mbedtls_pk_init(&key);
    int ret = mbedtls_pk_parse_key(&key,
                                   (const unsigned char *)tmp,
                                   strlen(tmp) + 1,
                                   NULL,
                                   0,
                                   NULL,
                                   NULL);
    mbedtls_pk_free(&key);
    vPortFree(tmp);
    return (ret == 0);
}

static bool aws_generate_csr_from_private_key_pem(const char *dev_id, const char *key_pem, char **out_csr_pem)
{
    if (dev_id == NULL || key_pem == NULL || out_csr_pem == NULL) return false;
    *out_csr_pem = NULL;

    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context drbg;
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&drbg);
    const char *pers = "aws_csr";
    if (mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy,
                              (const unsigned char *)pers, strlen(pers)) != 0)
    {
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }

    char *tmp = (char *)pvPortMalloc(strlen(key_pem) + 1);
    if (tmp == NULL)
    {
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }
    strcpy(tmp, key_pem);
    aws_pem_unescape_inplace(tmp);

    mbedtls_pk_context key;
    mbedtls_pk_init(&key);
    if (mbedtls_pk_parse_key(&key,
                             (const unsigned char *)tmp,
                             strlen(tmp) + 1,
                             NULL,
                             0,
                             mbedtls_ctr_drbg_random,
                             &drbg) != 0)
    {
        mbedtls_pk_free(&key);
        vPortFree(tmp);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }
    vPortFree(tmp);

    mbedtls_x509write_csr csr;
    mbedtls_x509write_csr_init(&csr);
    mbedtls_x509write_csr_set_md_alg(&csr, MBEDTLS_MD_SHA256);
    mbedtls_x509write_csr_set_key(&csr, &key);

    char subj[80];
    snprintf(subj, sizeof(subj), "CN=%s", dev_id);
    if (mbedtls_x509write_csr_set_subject_name(&csr, subj) != 0)
    {
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&key);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }

    unsigned char *csr_buf = (unsigned char *)pvPortMalloc(2048);
    if (csr_buf == NULL)
    {
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&key);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }
    memset(csr_buf, 0, 2048);

    if (mbedtls_x509write_csr_pem(&csr, csr_buf, 2048, mbedtls_ctr_drbg_random, &drbg) != 0)
    {
        vPortFree(csr_buf);
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&key);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }

    size_t csr_len = strlen((char *)csr_buf) + 1;
    char *out = (char *)pvPortMalloc(csr_len);
    if (out == NULL)
    {
        vPortFree(csr_buf);
        mbedtls_x509write_csr_free(&csr);
        mbedtls_pk_free(&key);
        mbedtls_ctr_drbg_free(&drbg);
        mbedtls_entropy_free(&entropy);
        return false;
    }
    memcpy(out, csr_buf, csr_len);
    vPortFree(csr_buf);

    mbedtls_x509write_csr_free(&csr);
    mbedtls_pk_free(&key);
    mbedtls_ctr_drbg_free(&drbg);
    mbedtls_entropy_free(&entropy);
    *out_csr_pem = out;
    return true;
}
#endif

static bool aws_public_key_pem_is_parseable(const char *pem)
{
    if (pem == NULL || pem[0] == '\0') return false;
    if (strstr(pem, "BEGIN PUBLIC KEY") == NULL && strstr(pem, "BEGIN EC PUBLIC KEY") == NULL)
    {
        return false;
    }

    char *tmp = (char *)pvPortMalloc(strlen(pem) + 1);
    if (tmp == NULL) return false;
    strcpy(tmp, pem);
    aws_pem_unescape_inplace(tmp);

    mbedtls_pk_context pk;
    mbedtls_pk_init(&pk);
    int ret = mbedtls_pk_parse_public_key(&pk, (const unsigned char *)tmp, strlen(tmp) + 1);
    mbedtls_pk_free(&pk);
    vPortFree(tmp);
    return (ret == 0);
}

static bool aws_psa_key_exists(void)
{
    if (!aws_psa_init_once()) return false;
    psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
    psa_status_t st = psa_get_key_attributes(AWS_PSA_DEVICE_KEY_ID, &attributes);
    psa_reset_key_attributes(&attributes);
    if (st == PSA_SUCCESS) return true;
    if (st == PSA_ERROR_NOT_PERMITTED)
    {
        HIA_LOG_INFO("%s [PSA] key exists but not permitted to read attributes (id=0x%08lx)\n",
                     aws_step_tag,
                     (unsigned long)AWS_PSA_DEVICE_KEY_ID);
        return true;
    }
    return false;
}

static bool aws_psa_public_key_pem_from_key_id(uint32_t key_id, char **out_pubkey_pem)
{
    if (out_pubkey_pem == NULL) return false;
    *out_pubkey_pem = NULL;

    if (!aws_psa_init_once())
    {
        return false;
    }

    mbedtls_pk_context pk;
    mbedtls_pk_init(&pk);
    int ret = mbedtls_pk_setup_opaque(&pk, key_id);
    if (ret != 0)
    {
        HIA_LOG_INFO("%s [PSA] mbedtls_pk_setup_opaque failed key_id=0x%08lx ret=%d\n",
                     aws_step_tag,
                     (unsigned long)key_id,
                     ret);
        mbedtls_pk_free(&pk);
        return false;
    }

    unsigned char buf[1024];
    memset(buf, 0, sizeof(buf));
    ret = mbedtls_pk_write_pubkey_pem(&pk, buf, sizeof(buf));
    mbedtls_pk_free(&pk);
    if (ret != 0)
    {
        HIA_LOG_INFO("%s [PSA] mbedtls_pk_write_pubkey_pem failed ret=%d\n", aws_step_tag, ret);
        return false;
    }

    char *out = (char *)pvPortMalloc(strlen((char *)buf) + 1);
    if (out == NULL)
    {
        return false;
    }
    strcpy(out, (char *)buf);
    *out_pubkey_pem = out;
    return true;
}

static bool aws_psa_generate_keypair_store_pubkey(aws_region_t region, char **out_pubkey_pem)
{
    if (out_pubkey_pem == NULL) return false;
    *out_pubkey_pem = NULL;

    if (!aws_psa_init_once())
    {
        return false;
    }

    if (aws_psa_key_exists())
    {
        if (aws_device_pubkey_load(region, out_pubkey_pem))
        {
            return true;
        }
        (void)aws_psa_public_key_pem_from_key_id(AWS_PSA_DEVICE_KEY_ID, out_pubkey_pem);
        return true;
    }

    psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_id(&attributes, AWS_PSA_DEVICE_KEY_ID);
    psa_set_key_lifetime(&attributes, PSA_KEY_LIFETIME_PERSISTENT);
    psa_set_key_type(&attributes, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
    psa_set_key_bits(&attributes, 256);
    psa_set_key_algorithm(&attributes, PSA_ALG_ECDSA(PSA_ALG_SHA_256));
    psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_VERIFY_HASH);
    psa_key_id_t key_id = 0;
    psa_status_t st = psa_generate_key(&attributes, &key_id);
    psa_reset_key_attributes(&attributes);

    if (st == PSA_ERROR_ALREADY_EXISTS)
    {
        HIA_LOG_INFO("%s [PSA] psa_generate_key already exists id=0x%08lx\n",
                     aws_step_tag,
                     (unsigned long)AWS_PSA_DEVICE_KEY_ID);
        st = PSA_SUCCESS;
    }
    if (st != PSA_SUCCESS)
    {
        HIA_LOG_ERROR("%s [PSA] psa_generate_key failed: %ld\n", aws_step_tag, (long)st);
        return false;
    }
    HIA_LOG_INFO("%s [PSA] key ready id_req=0x%08lx id_ret=0x%08lx\n",
                 aws_step_tag,
                 (unsigned long)AWS_PSA_DEVICE_KEY_ID,
                 (unsigned long)key_id);

    if (!aws_psa_public_key_pem_from_key_id(AWS_PSA_DEVICE_KEY_ID, out_pubkey_pem))
    {
        return false;
    }
    return true;
}
static bool aws_claim_profile_load(aws_region_t region, aws_claim_profile_t *out_profile)
{
    if (out_profile == NULL)
    {
        HIA_LOG_INFO("%s [S1] claim_profile_load: out_profile is NULL\n", aws_step_tag);
        return false;
    }
    memset(out_profile, 0, sizeof(*out_profile));

    uint32_t base = MQTT_USERDATA_OFFSET_SERVER;
    HIA_LOG_INFO("%s [S1] claim_profile_load: source=server offset=0x%08lx\n",
                 aws_step_tag,
                 (unsigned long)base);
    cJSON *root = aws_parse_flash_json(base);
    if (root == NULL)
    {
        HIA_LOG_INFO("%s [S1] claim_profile_load: JSON root is NULL\n", aws_step_tag);
        return false;
    }

    const char *region_str = aws_region_to_string(region);
    HIA_LOG_INFO("%s [S1] claim_profile_load: region=%s\n", aws_step_tag, region_str);
    cJSON *entry = aws_select_region_entry(root, region_str);
    if (entry == NULL)
    {
        HIA_LOG_INFO("%s [S1] claim_profile_load: region entry not found\n", aws_step_tag);
        cJSON_Delete(root);
        return false;
    }

    const char *aws_url = aws_get_string_any(entry, "awsUrl", "awsURL", "endpoint", "host", "url");
    const char *root_ca = aws_get_string_any(entry, "rootCa", "rootCA", "root_ca", "ca", NULL);
    const char *claim_cert = aws_get_string_any(entry, "claimCertificatePem", "claimCertPem", "claimCert", "certificatePem", NULL);
    const char *claim_key = aws_get_string_any(entry, "claimPrivateKey", "claimPrivateKeyPem", "claimKey", "privateKey", NULL);
    const char *tpl = aws_get_string_any(entry, "templateName", "fleetTemplate", "provisionTemplate", "template", NULL);
    if (!tpl)
    {
        tpl = aws_get_string_any(root, "templateName", "fleetTemplate", "provisionTemplate", "template", NULL);
    }

    if (aws_url == NULL || root_ca == NULL || claim_cert == NULL || claim_key == NULL)
    {
        HIA_LOG_INFO("%s [S1] claim_profile_load: missing fields awsUrl=%d rootCa=%d claimCert=%d claimKey=%d\n",
                     aws_step_tag,
                     aws_url != NULL, root_ca != NULL, claim_cert != NULL, claim_key != NULL);
        cJSON_Delete(root);
        return false;
    }

    out_profile->aws_url = (char *)pvPortMalloc(strlen(aws_url) + 1);
    out_profile->root_ca = (char *)pvPortMalloc(strlen(root_ca) + 1);
    out_profile->claim_cert = (char *)pvPortMalloc(strlen(claim_cert) + 1);
    out_profile->claim_key = (char *)pvPortMalloc(strlen(claim_key) + 1);
    if (!out_profile->aws_url || !out_profile->root_ca || !out_profile->claim_cert || !out_profile->claim_key)
    {
        aws_free_str(&out_profile->aws_url);
        aws_free_str(&out_profile->root_ca);
        aws_free_str(&out_profile->claim_cert);
        aws_free_str(&out_profile->claim_key);
        cJSON_Delete(root);
        return false;
    }
    strcpy(out_profile->aws_url, aws_url);
    strcpy(out_profile->root_ca, root_ca);
    strcpy(out_profile->claim_cert, claim_cert);
    strcpy(out_profile->claim_key, claim_key);
    cJSON_Delete(root);
    HIA_LOG_INFO("%s [S1] claim_profile_load: awsUrl=%s\n", aws_step_tag, out_profile->aws_url);
    HIA_LOG_INFO("%s [S1] claim_profile_load: rootCa_len=%lu claimCert_len=%lu claimKey_len=%lu\n",
                 aws_step_tag,
                 (unsigned long)strlen(out_profile->root_ca),
                 (unsigned long)strlen(out_profile->claim_cert),
                 (unsigned long)strlen(out_profile->claim_key));
    if (tpl && strlen(tpl) < sizeof(aws_template_name))
    {
        strcpy(aws_template_name, tpl);
        HIA_LOG_INFO("%s [S1] claim_profile_load: templateName=%s\n", aws_step_tag, aws_template_name);
    }
    return true;
}

static void aws_claim_profile_free(aws_claim_profile_t *p)
{
    if (p == NULL) return;
    aws_free_str(&p->aws_url);
    aws_free_str(&p->root_ca);
    aws_free_str(&p->claim_cert);
    aws_free_str(&p->claim_key);
}

static bool aws_device_creds_load(aws_region_t region, aws_device_creds_t *out_creds)
{
    if (out_creds == NULL)
    {
        return false;
    }
    memset(out_creds, 0, sizeof(*out_creds));

    char *raw = NULL;
    if (!aws_flash_read_blob(aws_device_creds_offset(region), &raw))
    {
        return false;
    }

    cJSON *root = cJSON_Parse(raw);
    vPortFree(raw);
    if (root == NULL)
    {
        return false;
    }

    cJSON *key = cJSON_GetObjectItem(root, "privateKey");
    cJSON *certId = cJSON_GetObjectItem(root, "certificateId");
    cJSON *cert = cJSON_GetObjectItem(root, "certificatePem");
    if (cert == NULL || cert->type != cJSON_String || cert->valuestring == NULL || cert->valuestring[0] == '\0')
    {
#if AWS_PROVISION_DIAG
        HIA_LOG_INFO("%s [DIAG][CREDS] missing certificatePem\n", aws_step_tag);
#endif
        cJSON_Delete(root);
        return false;
    }

#if AWS_USE_PSA_PRIVATE_KEY
    if (key && key->type == cJSON_String && key->valuestring && key->valuestring[0] != '\0')
    {
        if (!aws_public_key_pem_is_parseable(key->valuestring))
        {
#if AWS_PROVISION_DIAG
            HIA_LOG_INFO("%s [DIAG][CREDS] public key not parseable\n", aws_step_tag);
#endif
            cJSON_Delete(root);
            return false;
        }
        out_creds->device_key = (char *)pvPortMalloc(strlen(key->valuestring) + 1);
        if (out_creds->device_key == NULL)
        {
            cJSON_Delete(root);
            return false;
        }
        strcpy(out_creds->device_key, key->valuestring);
    }
#else
    if (key == NULL || key->type != cJSON_String || key->valuestring == NULL || key->valuestring[0] == '\0')
    {
#if AWS_PROVISION_DIAG
        HIA_LOG_INFO("%s [DIAG][CREDS] missing privateKey\n", aws_step_tag);
#endif
        cJSON_Delete(root);
        return false;
    }
    if (!aws_private_key_pem_is_parseable(key->valuestring))
    {
#if AWS_PROVISION_DIAG
        HIA_LOG_INFO("%s [DIAG][CREDS] private key not parseable (will still try use it)\n", aws_step_tag);
#endif
    }
    out_creds->device_key = (char *)pvPortMalloc(strlen(key->valuestring) + 1);
    if (out_creds->device_key == NULL)
    {
        cJSON_Delete(root);
        return false;
    }
    strcpy(out_creds->device_key, key->valuestring);
#endif

    if (certId && certId->type == cJSON_String && certId->valuestring)
    {
        out_creds->certificate_id = (char *)pvPortMalloc(strlen(certId->valuestring) + 1);
        if (out_creds->certificate_id) strcpy(out_creds->certificate_id, certId->valuestring);
    }

    if (strstr(cert->valuestring, "BEGIN CERTIFICATE") == NULL)
    {
#if AWS_PROVISION_DIAG
        HIA_LOG_INFO("%s [DIAG][CREDS] certificatePem does not contain BEGIN CERTIFICATE\n", aws_step_tag);
#endif
        aws_free_str(&out_creds->device_key);
        aws_free_str(&out_creds->certificate_id);
        cJSON_Delete(root);
        return false;
    }
    out_creds->device_cert = (char *)pvPortMalloc(strlen(cert->valuestring) + 1);
    if (out_creds->device_cert == NULL)
    {
        aws_free_str(&out_creds->device_key);
        aws_free_str(&out_creds->certificate_id);
        cJSON_Delete(root);
        return false;
    }
    strcpy(out_creds->device_cert, cert->valuestring);

    cJSON_Delete(root);
    return true;
}
static bool aws_device_creds_store(aws_region_t region, const char *device_cert, const char *device_key, const char *certificate_id)
{
    const char *key = device_key;
#if AWS_USE_PSA_PRIVATE_KEY
    if (key == NULL) key = "";
#else
    if (key == NULL) return false;
#endif

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        return false;
    }
    cJSON_AddStringToObject(root, "certificatePem", (device_cert != NULL) ? device_cert : "");
    cJSON_AddStringToObject(root, "certificateId", (certificate_id != NULL) ? certificate_id : "");
    cJSON_AddStringToObject(root, "privateKey", key);
    bool ok = aws_flash_write_json(aws_device_creds_offset(region), root);
    cJSON_Delete(root);
    return ok;
}

static void aws_device_creds_free(aws_device_creds_t *c)
{
    if (c == NULL) return;
    aws_free_str(&c->device_cert);
    aws_free_str(&c->device_key);
    aws_free_str(&c->certificate_id);
}

static bool aws_device_pubkey_load(aws_region_t region, char **out_pubkey)
{
    if (out_pubkey == NULL) return false;
    *out_pubkey = NULL;

    char *raw = NULL;
    if (!aws_flash_read_blob(aws_device_creds_offset(region), &raw))
    {
        return false;
    }

    cJSON *root = cJSON_Parse(raw);
    vPortFree(raw);
    if (root == NULL)
    {
        return false;
    }

    cJSON *key = cJSON_GetObjectItem(root, "privateKey");
    if (key == NULL || key->type != cJSON_String || key->valuestring == NULL || key->valuestring[0] == '\0')
    {
        cJSON_Delete(root);
        return false;
    }
    if (!aws_public_key_pem_is_parseable(key->valuestring))
    {
        cJSON_Delete(root);
        return false;
    }

    char *k = (char *)pvPortMalloc(strlen(key->valuestring) + 1);
    if (k == NULL)
    {
        cJSON_Delete(root);
        return false;
    }
    strcpy(k, key->valuestring);
    cJSON_Delete(root);
    *out_pubkey = k;
    return true;
}

#if !AWS_USE_PSA_PRIVATE_KEY
static bool aws_device_key_load(aws_region_t region, char **out_key_pem)
{
    if (out_key_pem == NULL) return false;
    *out_key_pem = NULL;

    char *raw = NULL;
    if (!aws_flash_read_blob(aws_device_creds_offset(region), &raw))
    {
        return false;
    }

    cJSON *root = cJSON_Parse(raw);
    vPortFree(raw);
    if (root == NULL)
    {
        return false;
    }

    cJSON *key = cJSON_GetObjectItem(root, "privateKey");
    if (key == NULL || key->type != cJSON_String || key->valuestring == NULL || key->valuestring[0] == '\0')
    {
        cJSON_Delete(root);
        return false;
    }

    char *k = (char *)pvPortMalloc(strlen(key->valuestring) + 1);
    if (k == NULL)
    {
        cJSON_Delete(root);
        return false;
    }
    strcpy(k, key->valuestring);
    cJSON_Delete(root);
    *out_key_pem = k;
    return true;
}
#endif

static void aws_mqtt_free_rx_msg(aws_rx_msg_t *msg)
{
    if (msg == NULL) return;
    if (msg->topic) vPortFree(msg->topic);
    if (msg->payload) vPortFree(msg->payload);
    memset(msg, 0, sizeof(*msg));
}

static void aws_mqtt_event_cb(cy_mqtt_t handle, cy_mqtt_event_t event, void *user_data)
{
    aws_mqtt_ctx_t *ctx = (aws_mqtt_ctx_t *)user_data;
    (void)handle;
    if (ctx == NULL) return;

    if (event.type == CY_MQTT_EVENT_TYPE_DISCONNECT)
    {
       
        HIA_LOG_INFO("%s [MQTT][EVT] DISCONNECT\n", aws_step_tag);
       
        ctx->connected = false;
        aws_connected = false;
        mqtt_report_stop();
        return;
    }

    if (event.type == CY_MQTT_EVENT_TYPE_SUBSCRIPTION_MESSAGE_RECEIVE)
    {
        if (ctx->rx_q == NULL) return;
        cy_mqtt_publish_info_t *m = &(event.data.pub_msg.received_message);

        aws_rx_msg_t rx = {0};
        rx.topic_len = m->topic_len;
        rx.payload_len = m->payload_len;

        rx.topic = (char *)pvPortMalloc((size_t)rx.topic_len + 1);
        rx.payload = (char *)pvPortMalloc(rx.payload_len + 1);
        if (rx.topic == NULL || rx.payload == NULL)
        {
            if (rx.topic) vPortFree(rx.topic);
            if (rx.payload) vPortFree(rx.payload);
            return;
        }
        memcpy(rx.topic, m->topic, rx.topic_len);
        rx.topic[rx.topic_len] = '\0';
        memcpy(rx.payload, m->payload, rx.payload_len);
        rx.payload[rx.payload_len] = '\0';

        HIA_LOG_INFO("%s [MQTT][RX] topic=%s len=%lu\n",
                     aws_step_tag,
                     rx.topic,
                     (unsigned long)rx.payload_len);
        aws_log_payload_sanitized("[MQTT][RX]", rx.payload);

        if (xQueueSend(ctx->rx_q, &rx, 0) != pdTRUE)
        {
            aws_mqtt_free_rx_msg(&rx);
        }
    }
}

static void aws_subscribe_device_topics(void)
{
    if (!aws_connected)
    {
        return;
    }

    char uid[39] = {0};
    if (!hia_service_get_uid(uid) || uid[0] == '\0')
    {
        return;
    }

    char topic[160];
    int n = snprintf(topic, sizeof(topic), "life/%s/%s/set", WIFI_REGISTER_PROD_KEY, uid);
    if (n <= 0 || (size_t)n >= sizeof(topic))
    {
        return;
    }

    cy_rslt_t r = aws_mqtt_subscribe_one(&aws_mqtt, topic, CY_MQTT_QOS1);
    HIA_LOG_INFO("[AWS] subscribe device topic=%s rslt=0x%08lx\n", topic, (unsigned long)r);

    char job_topic[180];
    if (aws_jobs_build_notify_next_topic(job_topic, sizeof(job_topic)))
    {
        r = aws_mqtt_subscribe_one(&aws_mqtt, job_topic, CY_MQTT_QOS1);
        HIA_LOG_INFO("[AWS] subscribe jobs topic=%s rslt=0x%08lx\n", job_topic, (unsigned long)r);
    }
}

void aws_deinit_subscription(void)
{
    if (!aws_connected || !aws_mqtt.connected || aws_mqtt.handle == NULL)
    {
        return;
    }

    char uid[39] = {0};
    if (!hia_service_get_uid(uid) || uid[0] == '\0')
    {
        return;
    }

    char device_topic[160];
    int n = snprintf(device_topic, sizeof(device_topic), "life/%s/%s/set", WIFI_REGISTER_PROD_KEY, uid);
    if (n <= 0 || (size_t)n >= sizeof(device_topic))
    {
        return;
    }

    cy_mqtt_unsubscribe_info_t unsub[2];
    memset(unsub, 0, sizeof(unsub));
    uint8_t unsub_count = 0;
    unsub[unsub_count].qos = CY_MQTT_QOS1;
    unsub[unsub_count].topic = device_topic;
    unsub[unsub_count].topic_len = (uint16_t)strlen(device_topic);
    unsub_count++;

    char job_topic[180];
    if (aws_jobs_build_notify_next_topic(job_topic, sizeof(job_topic)))
    {
        unsub[unsub_count].qos = CY_MQTT_QOS1;
        unsub[unsub_count].topic = job_topic;
        unsub[unsub_count].topic_len = (uint16_t)strlen(job_topic);
        unsub_count++;
    }

    cy_rslt_t r = cy_mqtt_unsubscribe(aws_mqtt.handle, unsub, unsub_count);
    HIA_LOG_INFO("[AWS] ota unsubscribe rslt=0x%08lx count=%u\n", (unsigned long)r, (unsigned)unsub_count);

    if (aws_mqtt.rx_q)
    {
        aws_rx_msg_t tmp = {0};
        while (xQueueReceive(aws_mqtt.rx_q, &tmp, 0) == pdTRUE)
        {
            aws_mqtt_free_rx_msg(&tmp);
        }
    }
}

static void aws_mqtt_ctx_clear(aws_mqtt_ctx_t *ctx)
{
    if (ctx == NULL) return;

    if (ctx->handle)
    {
        aws_disconnect_suppress_depth++;
        (void)cy_mqtt_disconnect(ctx->handle);
        cy_mqtt_delete(ctx->handle);
        ctx->handle = NULL;
        if (aws_disconnect_suppress_depth > 0) aws_disconnect_suppress_depth--;
    }
    if (ctx->network_buf)
    {
        vPortFree(ctx->network_buf);
        ctx->network_buf = NULL;
    }
    if (ctx->hostname)
    {
        vPortFree(ctx->hostname);
        ctx->hostname = NULL;
    }
    if (ctx->root_ca_copy)
    {
        vPortFree(ctx->root_ca_copy);
        ctx->root_ca_copy = NULL;
    }
    if (ctx->client_cert_copy)
    {
        vPortFree(ctx->client_cert_copy);
        ctx->client_cert_copy = NULL;
    }
    if (ctx->client_key_copy)
    {
        vPortFree(ctx->client_key_copy);
        ctx->client_key_copy = NULL;
    }
    if (ctx->rx_q)
    {
        aws_rx_msg_t tmp;
        while (xQueueReceive(ctx->rx_q, &tmp, 0) == pdTRUE)
        {
            aws_mqtt_free_rx_msg(&tmp);
        }
        vQueueDelete(ctx->rx_q);
        ctx->rx_q = NULL;
    }
    memset(&ctx->creds, 0, sizeof(ctx->creds));
    ctx->hostname_len = 0;
    ctx->port = 0;
    ctx->connected = false;
    ctx->client_key_id = 0;
    ctx->client_key_is_id = false;
}

static cy_rslt_t aws_mqtt_connect_with_creds(aws_mqtt_ctx_t *ctx,
                                           const char *hostname,
                                           uint16_t port,
                                           const char *client_id,
                                           const char *root_ca,
                                           const char *client_cert,
                                           const char *client_key)
{
    if (ctx == NULL || hostname == NULL || client_id == NULL || root_ca == NULL || client_cert == NULL || client_key == NULL)
    {
        HIA_LOG_INFO("2.1 aws_mqtt_connect_with_creds: invalid params\n");
        return CY_RSLT_TYPE_ERROR;
    }

    HIA_LOG_INFO("%s [MQTT][CONNECT] host=%s port=%u clientId=%s\n",
                 aws_step_tag,
                 hostname, (unsigned)port, client_id);
    aws_pem_log_stats("rootCa", root_ca);
    aws_pem_log_stats("clientCert", client_cert);
    aws_pem_log_stats("clientKey", client_key);

    if (cy_mqtt_init() != CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("2.1 aws_mqtt_connect_with_creds: cy_mqtt_init failed\n");
        return ~CY_RSLT_SUCCESS;
    }

    aws_mqtt_ctx_clear(ctx);

    ctx->hostname = (char *)pvPortMalloc(strlen(hostname) + 1);
    if (ctx->hostname == NULL)
    {
        return ~CY_RSLT_SUCCESS;
    }
    strcpy(ctx->hostname, hostname);
    ctx->hostname_len = (uint16_t)strlen(ctx->hostname);
    ctx->port = port;
    ctx->client_key_id = 0;
    ctx->client_key_is_id = false;

    ctx->root_ca_copy = (char *)pvPortMalloc(strlen(root_ca) + 1);
    ctx->client_cert_copy = (char *)pvPortMalloc(strlen(client_cert) + 1);
    ctx->client_key_copy = (char *)pvPortMalloc(strlen(client_key) + 1);
    if (ctx->root_ca_copy == NULL || ctx->client_cert_copy == NULL || ctx->client_key_copy == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }
    strcpy(ctx->root_ca_copy, root_ca);
    strcpy(ctx->client_cert_copy, client_cert);
    strcpy(ctx->client_key_copy, client_key);

    aws_pem_unescape_inplace(ctx->root_ca_copy);
    aws_pem_unescape_inplace(ctx->client_cert_copy);
    aws_pem_unescape_inplace(ctx->client_key_copy);
    aws_pem_log_stats("rootCa_norm", ctx->root_ca_copy);
    aws_pem_log_stats("clientCert_norm", ctx->client_cert_copy);
    aws_pem_log_stats("clientKey_norm", ctx->client_key_copy);

    ctx->network_buf = (uint8_t *)pvPortMalloc(AWS_MQTT_NETWORK_BUFFER_SIZE);
    if (ctx->network_buf == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }

    ctx->rx_q = xQueueCreate(6, sizeof(aws_rx_msg_t));
    if (ctx->rx_q == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }
    /* enlarge queue to reduce drop */
    vQueueDelete(ctx->rx_q);
    ctx->rx_q = xQueueCreate(10, sizeof(aws_rx_msg_t));
    if (ctx->rx_q == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }

    memset(&ctx->creds, 0, sizeof(ctx->creds));
    ctx->creds.root_ca = ctx->root_ca_copy;
    ctx->creds.root_ca_size = strlen(ctx->root_ca_copy) + 1;
    ctx->creds.client_cert = ctx->client_cert_copy;
    ctx->creds.client_cert_size = strlen(ctx->client_cert_copy) + 1;
    ctx->creds.private_key = ctx->client_key_copy;
    ctx->creds.private_key_size = strlen(ctx->client_key_copy) + 1;
    ctx->creds.alpnprotos = NULL;
    ctx->creds.alpnprotoslen = 0;
    ctx->creds.sni_host_name = ctx->hostname;
    ctx->creds.sni_host_name_size = ctx->hostname_len + 1;

    cy_mqtt_broker_info_t broker;
    memset(&broker, 0, sizeof(broker));
    broker.hostname = ctx->hostname;
    broker.hostname_len = ctx->hostname_len;
    broker.port = ctx->port;

    cy_mqtt_connect_info_t conn;
    memset(&conn, 0, sizeof(conn));
    conn.client_id = client_id;
    conn.client_id_len = strlen(client_id);
    conn.clean_session = true;
    conn.keep_alive_sec = AWS_MQTT_KEEP_ALIVE_SEC;
    conn.will_info = NULL;

    cy_rslt_t r = cy_mqtt_create(ctx->network_buf, AWS_MQTT_NETWORK_BUFFER_SIZE, &ctx->creds, &broker, "AWS", &ctx->handle);
    if (r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("2.1 aws_mqtt_connect_with_creds: cy_mqtt_create failed 0x%08lx\n", (unsigned long)r);
        aws_mqtt_ctx_clear(ctx);
        return r;
    }

    r = cy_mqtt_register_event_callback(ctx->handle, (cy_mqtt_callback_t)aws_mqtt_event_cb, ctx);
    if (r != CY_RSLT_SUCCESS)
    {
        aws_mqtt_ctx_clear(ctx);
        return r;
    }

    r = cy_mqtt_connect(ctx->handle, &conn);
    if (r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("%s [MQTT][CONNECT] failed 0x%08lx type=%lu mod=0x%lx code=%lu\n",
                     aws_step_tag,
                     (unsigned long)r,
                     (unsigned long)CY_RSLT_GET_TYPE(r),
                     (unsigned long)CY_RSLT_GET_MODULE(r),
                     (unsigned long)CY_RSLT_GET_CODE(r));
        aws_mqtt_ctx_clear(ctx);
        return r;
    }

    ctx->connected = true;
    aws_connected = true;
    HIA_LOG_INFO("%s [MQTT][CONNECT] ok\n", aws_step_tag);
    return CY_RSLT_SUCCESS;
}

static cy_rslt_t aws_mqtt_connect_with_psa_key(aws_mqtt_ctx_t *ctx,
                                              const char *hostname,
                                              uint16_t port,
                                              const char *client_id,
                                              const char *root_ca,
                                              const char *client_cert,
                                              uint32_t psa_key_id)
{
    if (ctx == NULL || hostname == NULL || client_id == NULL || root_ca == NULL || client_cert == NULL || psa_key_id == 0)
    {
        HIA_LOG_INFO("2.1 aws_mqtt_connect_with_psa_key: invalid params\n");
        return CY_RSLT_TYPE_ERROR;
    }

    HIA_LOG_INFO("%s [MQTT][CONNECT] host=%s port=%u clientId=%s\n",
                 aws_step_tag,
                 hostname, (unsigned)port, client_id);
    aws_pem_log_stats("rootCa", root_ca);
    aws_pem_log_stats("clientCert", client_cert);

    if (cy_mqtt_init() != CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("2.1 aws_mqtt_connect_with_psa_key: cy_mqtt_init failed\n");
        return ~CY_RSLT_SUCCESS;
    }

    aws_mqtt_ctx_clear(ctx);

    ctx->hostname = (char *)pvPortMalloc(strlen(hostname) + 1);
    if (ctx->hostname == NULL)
    {
        return ~CY_RSLT_SUCCESS;
    }
    strcpy(ctx->hostname, hostname);
    ctx->hostname_len = (uint16_t)strlen(ctx->hostname);
    ctx->port = port;
    ctx->client_key_id = psa_key_id;
    ctx->client_key_is_id = true;

    ctx->root_ca_copy = (char *)pvPortMalloc(strlen(root_ca) + 1);
    ctx->client_cert_copy = (char *)pvPortMalloc(strlen(client_cert) + 1);
    if (ctx->root_ca_copy == NULL || ctx->client_cert_copy == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }
    strcpy(ctx->root_ca_copy, root_ca);
    strcpy(ctx->client_cert_copy, client_cert);

    aws_pem_unescape_inplace(ctx->root_ca_copy);
    aws_pem_unescape_inplace(ctx->client_cert_copy);
    aws_pem_log_stats("rootCa_norm", ctx->root_ca_copy);
    aws_pem_log_stats("clientCert_norm", ctx->client_cert_copy);

    ctx->network_buf = (uint8_t *)pvPortMalloc(AWS_MQTT_NETWORK_BUFFER_SIZE);
    if (ctx->network_buf == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }

    ctx->rx_q = xQueueCreate(10, sizeof(aws_rx_msg_t));
    if (ctx->rx_q == NULL)
    {
        aws_mqtt_ctx_clear(ctx);
        return ~CY_RSLT_SUCCESS;
    }

    memset(&ctx->creds, 0, sizeof(ctx->creds));
    ctx->creds.root_ca = ctx->root_ca_copy;
    ctx->creds.root_ca_size = strlen(ctx->root_ca_copy) + 1;
    ctx->creds.client_cert = ctx->client_cert_copy;
    ctx->creds.client_cert_size = strlen(ctx->client_cert_copy) + 1;
    ctx->creds.private_key = (const char *)&ctx->client_key_id;
    ctx->creds.private_key_size = sizeof(ctx->client_key_id) + 1;
    ctx->creds.alpnprotos = NULL;
    ctx->creds.alpnprotoslen = 0;
    ctx->creds.sni_host_name = ctx->hostname;
    ctx->creds.sni_host_name_size = ctx->hostname_len + 1;

    cy_mqtt_broker_info_t broker;
    memset(&broker, 0, sizeof(broker));
    broker.hostname = ctx->hostname;
    broker.hostname_len = ctx->hostname_len;
    broker.port = ctx->port;

    cy_mqtt_connect_info_t conn;
    memset(&conn, 0, sizeof(conn));
    conn.client_id = client_id;
    conn.client_id_len = strlen(client_id);
    conn.clean_session = true;
    conn.keep_alive_sec = AWS_MQTT_KEEP_ALIVE_SEC;
    conn.will_info = NULL;

    cy_rslt_t r = cy_mqtt_create(ctx->network_buf, AWS_MQTT_NETWORK_BUFFER_SIZE, &ctx->creds, &broker, "AWS", &ctx->handle);
    if (r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("2.1 aws_mqtt_connect_with_psa_key: cy_mqtt_create failed 0x%08lx\n", (unsigned long)r);
        aws_mqtt_ctx_clear(ctx);
        return r;
    }

    r = cy_mqtt_register_event_callback(ctx->handle, (cy_mqtt_callback_t)aws_mqtt_event_cb, ctx);
    if (r != CY_RSLT_SUCCESS)
    {
        aws_mqtt_ctx_clear(ctx);
        return r;
    }

    r = cy_mqtt_connect(ctx->handle, &conn);
    if (r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_INFO("%s [MQTT][CONNECT] failed 0x%08lx type=%lu mod=0x%lx code=%lu\n",
                     aws_step_tag,
                     (unsigned long)r,
                     (unsigned long)CY_RSLT_GET_TYPE(r),
                     (unsigned long)CY_RSLT_GET_MODULE(r),
                     (unsigned long)CY_RSLT_GET_CODE(r));
        aws_mqtt_ctx_clear(ctx);
        return r;
    }

    ctx->connected = true;
    aws_connected = true;
    HIA_LOG_INFO("%s [MQTT][CONNECT] ok\n", aws_step_tag);
    return CY_RSLT_SUCCESS;
}

static cy_rslt_t aws_mqtt_disconnect(aws_mqtt_ctx_t *ctx)
{
    if (ctx == NULL) return CY_RSLT_TYPE_ERROR;
    aws_mqtt_ctx_clear(ctx);
    aws_connected = false;
    return CY_RSLT_SUCCESS;
}

static cy_rslt_t aws_mqtt_subscribe_one(aws_mqtt_ctx_t *ctx, const char *topic, cy_mqtt_qos_t qos)
{
    if (ctx == NULL || topic == NULL || !ctx->connected) return CY_RSLT_TYPE_ERROR;

    cy_mqtt_subscribe_info_t sub;
    memset(&sub, 0, sizeof(sub));
    sub.qos = qos;
    sub.topic = topic;
    sub.topic_len = (uint16_t)strlen(topic);
    return cy_mqtt_subscribe(ctx->handle, &sub, 1);
}

static cy_rslt_t aws_mqtt_publish_json(aws_mqtt_ctx_t *ctx, const char *topic, cJSON *payload, cy_mqtt_qos_t qos)
{
    if (ctx == NULL || topic == NULL || payload == NULL || !ctx->connected) return CY_RSLT_TYPE_ERROR;

    char *json_str = cJSON_PrintUnformatted(payload);
    if (json_str == NULL) return ~CY_RSLT_SUCCESS;
    cJSON *dbg = cJSON_Duplicate(payload, 1);
    if (dbg)
    {
        aws_json_redact_secrets(dbg);
        char *dbg_str = cJSON_PrintUnformatted(dbg);
        if (dbg_str)
        {
            HIA_LOG_INFO("%s [MQTT][PUB] topic=%s qos=%u payload=%s\n", aws_step_tag, topic, (unsigned)qos, dbg_str);
            free(dbg_str);
        }
        cJSON_Delete(dbg);
    }

    cy_mqtt_publish_info_t info;
    memset(&info, 0, sizeof(info));
    info.qos = qos;
    info.topic = topic;
    info.topic_len = (uint16_t)strlen(topic);
    info.payload = json_str;
    info.payload_len = strlen(json_str);
    info.retain = false;
    info.dup = false;

    cy_rslt_t r = cy_mqtt_publish(ctx->handle, &info);
    free(json_str);
    return r;
}

static bool aws_mqtt_wait_for_topic(aws_mqtt_ctx_t *ctx, const char *topic, aws_rx_msg_t *out, uint32_t timeout_ms)
{
    if (ctx == NULL || topic == NULL || out == NULL) return false;
    memset(out, 0, sizeof(*out));

    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(timeout_ms);
    while (xTaskGetTickCount() < deadline)
    {
        aws_rx_msg_t msg = {0};
        TickType_t wait = deadline - xTaskGetTickCount();
        if (xQueueReceive(ctx->rx_q, &msg, wait) == pdTRUE)
        {
            if (msg.topic && strcmp(msg.topic, topic) == 0)
            {
                *out = msg;
                return true;
            }
            aws_mqtt_free_rx_msg(&msg);
        }
    }
    return false;
}

static int aws_mqtt_wait_for_any_topic(aws_mqtt_ctx_t *ctx,
                                      const char *topic_a,
                                      const char *topic_b,
                                      aws_rx_msg_t *out,
                                      uint32_t timeout_ms)
{
    if (ctx == NULL || out == NULL) return 0;
    if (topic_a == NULL && topic_b == NULL) return 0;
    memset(out, 0, sizeof(*out));

    TickType_t start = xTaskGetTickCount();
    TickType_t timeout_ticks = pdMS_TO_TICKS(timeout_ms);
    TickType_t slice = pdMS_TO_TICKS(500);
    HIA_LOG_INFO("%s [MQTT][WAIT] start timeout_ms=%lu\n", aws_step_tag, (unsigned long)timeout_ms);
    while ((xTaskGetTickCount() - start) < timeout_ticks)
    {
        if (!ctx->connected)
        {
            HIA_LOG_INFO("%s [MQTT][WAIT] disconnected while waiting\n", aws_step_tag);
            return -1;
        }
        aws_rx_msg_t msg = {0};
        if (xQueueReceive(ctx->rx_q, &msg, slice) == pdTRUE)
        {
            if (msg.topic)
            {
                if (topic_a && strcmp(msg.topic, topic_a) == 0)
                {
                    *out = msg;
                    return 1;
                }
                if (topic_b && strcmp(msg.topic, topic_b) == 0)
                {
                    *out = msg;
                    return 2;
                }
                HIA_LOG_INFO("%s [MQTT][WAIT] drop topic=%s len=%lu\n",
                             aws_step_tag,
                             msg.topic,
                             (unsigned long)msg.payload_len);
            }
            aws_mqtt_free_rx_msg(&msg);
        }
    }
    HIA_LOG_INFO("%s [MQTT][WAIT] timeout\n", aws_step_tag);
    return 0;
}

#if AWS_HAVE_CSR_WRITE
static bool aws_generate_key_and_csr(aws_region_t region, const char *dev_id, char **out_pubkey_pem, char **out_csr_pem)
{
    if (dev_id == NULL || out_pubkey_pem == NULL || out_csr_pem == NULL)
    {
        return false;
    }
    *out_pubkey_pem = NULL;
    *out_csr_pem = NULL;

    char *key_or_pub = NULL;
    char *csr = NULL;

#if AWS_USE_PSA_PRIVATE_KEY
    if (!aws_psa_generate_keypair_store_pubkey(region, &key_or_pub))
    {
        return false;
    }
    if (!aws_generate_csr_from_psa_key(dev_id, &csr))
    {
        if (key_or_pub) vPortFree(key_or_pub);
        return false;
    }
#else
    mbedtls_pk_context key;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_x509write_csr csr_ctx;
    mbedtls_pk_init(&key);
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&ctr_drbg);
    mbedtls_x509write_csr_init(&csr_ctx);

    int ret = 0;
    unsigned char *key_buf = NULL;
    unsigned char *csr_buf = NULL;
    const char *pers = "aws_csr";
    ret = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy, (const unsigned char *)pers, strlen(pers));
    if (ret != 0) goto cleanup_pem;

    ret = mbedtls_pk_setup(&key, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY));
    if (ret != 0) goto cleanup_pem;

    ret = mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, mbedtls_pk_ec(key), mbedtls_ctr_drbg_random, &ctr_drbg);
    if (ret != 0) goto cleanup_pem;

    key_buf = (unsigned char *)pvPortMalloc(4096);
    if (key_buf == NULL) { ret = -1; goto cleanup_pem; }
    memset(key_buf, 0, 4096);
    ret = mbedtls_pk_write_key_pem(&key, key_buf, 4096);
    if (ret != 0) goto cleanup_pem;

    char subject[96];
    snprintf(subject, sizeof(subject), "CN=%s", dev_id);

    mbedtls_x509write_csr_set_md_alg(&csr_ctx, MBEDTLS_MD_SHA256);
    mbedtls_x509write_csr_set_key(&csr_ctx, &key);
    ret = mbedtls_x509write_csr_set_subject_name(&csr_ctx, subject);
    if (ret != 0) goto cleanup_pem;

    csr_buf = (unsigned char *)pvPortMalloc(4096);
    if (csr_buf == NULL) { ret = -1; goto cleanup_pem; }
    memset(csr_buf, 0, 4096);
    ret = mbedtls_x509write_csr_pem(&csr_ctx, csr_buf, 4096, mbedtls_ctr_drbg_random, &ctr_drbg);
    if (ret != 0) goto cleanup_pem;

    key_or_pub = (char *)pvPortMalloc(strlen((char *)key_buf) + 1);
    csr = (char *)pvPortMalloc(strlen((char *)csr_buf) + 1);
    if (key_or_pub == NULL || csr == NULL)
    {
        aws_free_str(&key_or_pub);
        aws_free_str(&csr);
        ret = -1;
        goto cleanup_pem;
    }
    strcpy(key_or_pub, (char *)key_buf);
    strcpy(csr, (char *)csr_buf);

cleanup_pem:
    if (key_buf) vPortFree(key_buf);
    if (csr_buf) vPortFree(csr_buf);
    mbedtls_x509write_csr_free(&csr_ctx);
    mbedtls_pk_free(&key);
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);
    if (ret != 0)
    {
        return false;
    }
#endif

    *out_pubkey_pem = key_or_pub;
    *out_csr_pem = csr;
    return true;
}
#endif

#if AWS_HAVE_CSR_WRITE
static bool aws_parse_create_cert_accepted(const char *payload, char **out_cert_pem, char **out_token, char **out_cert_id)
{
    if (payload == NULL || out_cert_pem == NULL || out_token == NULL || out_cert_id == NULL) return false;
    *out_cert_pem = NULL;
    *out_token = NULL;
    *out_cert_id = NULL;

    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) return false;

    cJSON *cert = cJSON_GetObjectItem(root, "certificatePem");
    cJSON *certId = cJSON_GetObjectItem(root, "certificateId");
    cJSON *tok = cJSON_GetObjectItem(root, "certificateOwnershipToken");
    if (!(cert && cert->type == cJSON_String && cert->valuestring) ||
        !(tok && tok->type == cJSON_String && tok->valuestring))
    {
        cJSON_Delete(root);
        return false;
    }

    *out_cert_pem = (char *)pvPortMalloc(strlen(cert->valuestring) + 1);
    *out_token = (char *)pvPortMalloc(strlen(tok->valuestring) + 1);
    if (certId && certId->type == cJSON_String && certId->valuestring && certId->valuestring[0] != '\0')
    {
        *out_cert_id = (char *)pvPortMalloc(strlen(certId->valuestring) + 1);
    }

    if (*out_cert_pem == NULL || *out_token == NULL || (certId && certId->type == cJSON_String && certId->valuestring && certId->valuestring[0] != '\0' && *out_cert_id == NULL))
    {
        aws_free_str(out_cert_pem);
        aws_free_str(out_token);
        aws_free_str(out_cert_id);
        cJSON_Delete(root);
        return false;
    }
    strcpy(*out_cert_pem, cert->valuestring);
    strcpy(*out_token, tok->valuestring);
    if (*out_cert_id)
    {
        strcpy(*out_cert_id, certId->valuestring);
    }
    cJSON_Delete(root);
    return true;
}
#endif

static bool aws_build_provision_topics(char *out_req, size_t out_req_sz,
                                      char *out_acc, size_t out_acc_sz,
                                      char *out_rej, size_t out_rej_sz)
{
    const char *tpl = (aws_template_name[0] != '\0') ? aws_template_name : AWS_FLEET_PROVISIONING_TEMPLATE;
    int n1 = snprintf(out_req, out_req_sz, "%s%s%s", AWS_TOPIC_PROVISION_REQ_PREFIX, tpl, AWS_TOPIC_PROVISION_REQ_SUFFIX);
    int n2 = snprintf(out_acc, out_acc_sz, "%s%s%s", AWS_TOPIC_PROVISION_REQ_PREFIX, tpl, AWS_TOPIC_PROVISION_ACCEPTED_SUFFIX);
    int n3 = snprintf(out_rej, out_rej_sz, "%s%s%s", AWS_TOPIC_PROVISION_REQ_PREFIX, tpl, AWS_TOPIC_PROVISION_REJECTED_SUFFIX);
    return (n1 > 0 && (size_t)n1 < out_req_sz && n2 > 0 && (size_t)n2 < out_acc_sz && n3 > 0 && (size_t)n3 < out_rej_sz);
}

static bool aws_connect_with_claim(const aws_claim_profile_t *p, const char *client_id)
{
    for (int attempt = 1; attempt <= 3; ++attempt)
    {
        HIA_LOG_INFO("3.1 Claim connect attempt %d/3\n", attempt);
        cy_rslt_t r = aws_mqtt_connect_with_creds(&aws_mqtt, p->aws_url, (uint16_t)AWS_IOT_MQTT_PORT, client_id, p->root_ca, p->claim_cert, p->claim_key);
        if (r == CY_RSLT_SUCCESS)
        {
            return true;
        }
        HIA_LOG_ERROR("[AWS] Claim connect failed: 0x%08lx\n", (unsigned long)r);
        (void)aws_mqtt_disconnect(&aws_mqtt);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    return false;
}

static bool aws_connect_with_device(const aws_claim_profile_t *p, const aws_device_creds_t *c, const char *client_id)
{
    aws_log_private_key_fingerprint("flash.claimPrivateKey", p ? p->claim_key : NULL);
    aws_log_private_key_fingerprint(AWS_USE_PSA_PRIVATE_KEY ? "flash.devicePubKey" : "flash.devicePrivateKey", c ? c->device_key : NULL);
    HIA_LOG_INFO("[AWS] device certId=%s\n", (c && c->certificate_id) ? c->certificate_id : "(null)");
    HIA_LOG_INFO("[AWS] device certPem_len=%lu\n",
                 (unsigned long)((c && c->device_cert) ? strlen(c->device_cert) : 0));
    for (int attempt = 1; attempt <= 3; ++attempt)
    {
        HIA_LOG_INFO("8.1 Device connect attempt %d/3\n", attempt);
        cy_rslt_t r;
#if AWS_USE_PSA_PRIVATE_KEY
        r = aws_mqtt_connect_with_psa_key(&aws_mqtt,
                                         p->aws_url,
                                         (uint16_t)AWS_IOT_MQTT_PORT,
                                         client_id,
                                         p->root_ca,
                                         c->device_cert,
                                         AWS_PSA_DEVICE_KEY_ID);
#else
        r = aws_mqtt_connect_with_creds(&aws_mqtt,
                                       p->aws_url,
                                       (uint16_t)AWS_IOT_MQTT_PORT,
                                       client_id,
                                       p->root_ca,
                                       c->device_cert,
                                       c->device_key);
#endif
        if (r == CY_RSLT_SUCCESS)
        {
            hia_report_devInfo();
            aws_subscribe_device_topics();
            hia_report_bind_request();

            return true;
        }
        HIA_LOG_ERROR("[AWS] Device connect failed: 0x%08lx\n", (unsigned long)r);
        (void)aws_mqtt_disconnect(&aws_mqtt);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
    return false;
}

static void aws_make_client_id(char out[64], const char *suffix)
{
    char uid[39] = {0};
    if (!hia_service_get_uid(uid) || strlen(uid) == 0)
    {
        char mac[18] = {0};
        hia_service_get_mac(mac);
        snprintf(out, 64, "aws_%s", mac);
        for (size_t i = 0; out[i] != '\0'; i++)
        {
            if (out[i] == ':' || out[i] == '-' || out[i] == ' ') out[i] = '_';
        }
        return;
    }
    (void)suffix;
    snprintf(out, 64, "%s", uid);
}

static bool aws_parse_create_accepted(const char *payload, char **out_cert_pem, char **out_key_pem, char **out_token)
{
    if (payload == NULL || out_cert_pem == NULL || out_key_pem == NULL || out_token == NULL) return false;
    *out_cert_pem = NULL;
    *out_key_pem = NULL;
    *out_token = NULL;

    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) return false;

    cJSON *cert = cJSON_GetObjectItem(root, "certificatePem");
    cJSON *key = cJSON_GetObjectItem(root, "privateKey");
    cJSON *tok = cJSON_GetObjectItem(root, "certificateOwnershipToken");
    if (!(cert && cert->type == cJSON_String && cert->valuestring) ||
        !(key && key->type == cJSON_String && key->valuestring) ||
        !(tok && tok->type == cJSON_String && tok->valuestring))
    {
        cJSON_Delete(root);
        return false;
    }

    *out_cert_pem = (char *)pvPortMalloc(strlen(cert->valuestring) + 1);
    *out_key_pem = (char *)pvPortMalloc(strlen(key->valuestring) + 1);
    *out_token = (char *)pvPortMalloc(strlen(tok->valuestring) + 1);
    if (*out_cert_pem == NULL || *out_key_pem == NULL || *out_token == NULL)
    {
        aws_free_str(out_cert_pem);
        aws_free_str(out_key_pem);
        aws_free_str(out_token);
        cJSON_Delete(root);
        return false;
    }
    strcpy(*out_cert_pem, cert->valuestring);
    strcpy(*out_key_pem, key->valuestring);
    strcpy(*out_token, tok->valuestring);
    cJSON_Delete(root);
    return true;
}

#if AWS_HAVE_CSR_WRITE
static bool aws_run_create_from_csr(const char *csr_pem, char **out_cert_pem, char **out_token, char **out_cert_id)
{
    if (csr_pem == NULL || out_cert_pem == NULL || out_token == NULL || out_cert_id == NULL) return false;
    *out_cert_pem = NULL;
    *out_token = NULL;
    *out_cert_id = NULL;

    aws_set_step_tag("S3");
    HIA_LOG_INFO("%s [S3] CreateFromCsr subscribe accepted=%s\n", aws_step_tag, AWS_TOPIC_CREATE_FROM_CSR_ACCEPTED);
    cy_rslt_t r = aws_mqtt_subscribe_one(&aws_mqtt, AWS_TOPIC_CREATE_FROM_CSR_ACCEPTED, CY_MQTT_QOS1);
    if (r != CY_RSLT_SUCCESS) return false;
    HIA_LOG_INFO("%s [S3] CreateFromCsr subscribe rejected=%s\n", aws_step_tag, AWS_TOPIC_CREATE_FROM_CSR_REJECTED);
    r = aws_mqtt_subscribe_one(&aws_mqtt, AWS_TOPIC_CREATE_FROM_CSR_REJECTED, CY_MQTT_QOS1);
    if (r != CY_RSLT_SUCCESS) return false;

    cJSON *req = cJSON_CreateObject();
    if (req == NULL) return false;
    cJSON_AddStringToObject(req, "certificateSigningRequest", csr_pem);
    HIA_LOG_INFO("%s [S3] CreateFromCsr publish topic=%s\n", aws_step_tag, AWS_TOPIC_CREATE_FROM_CSR_REQ);
    r = aws_mqtt_publish_json(&aws_mqtt, AWS_TOPIC_CREATE_FROM_CSR_REQ, req, CY_MQTT_QOS1);
    cJSON_Delete(req);
    if (r != CY_RSLT_SUCCESS) return false;

    aws_set_step_tag("S4");
    HIA_LOG_INFO("%s [S4] CreateFromCsr wait accepted/rejected\n", aws_step_tag);
    aws_rx_msg_t msg = {0};
    int got = aws_mqtt_wait_for_any_topic(&aws_mqtt,
                                          AWS_TOPIC_CREATE_FROM_CSR_ACCEPTED,
                                          AWS_TOPIC_CREATE_FROM_CSR_REJECTED,
                                          &msg,
                                          AWS_MQTT_TIMEOUT_MS);
    if (got == 1)
    {
        aws_log_payload_sanitized("CreateFromCsr accepted", msg.payload);
        bool ok = aws_parse_create_cert_accepted(msg.payload, out_cert_pem, out_token, out_cert_id);
        aws_mqtt_free_rx_msg(&msg);
        return ok;
    }
    if (got == 2)
    {
        aws_log_payload_sanitized("[AWS] CreateFromCsr rejected", msg.payload);
        aws_mqtt_free_rx_msg(&msg);
    }
    return false;
}
#endif

static bool aws_run_create_certificate(char **out_cert_pem, char **out_key_pem, char **out_token)
{
    if (out_cert_pem == NULL || out_key_pem == NULL || out_token == NULL) return false;
    *out_cert_pem = NULL;
    *out_key_pem = NULL;
    *out_token = NULL;

    HIA_LOG_INFO("4.1 CreateCertificate: subscribe accepted=%s\n", AWS_TOPIC_CREATE_ACCEPTED);
    cy_rslt_t r = aws_mqtt_subscribe_one(&aws_mqtt, AWS_TOPIC_CREATE_ACCEPTED, CY_MQTT_QOS1);
    if (r != CY_RSLT_SUCCESS) return false;
    HIA_LOG_INFO("4.1 CreateCertificate: subscribe rejected=%s\n", AWS_TOPIC_CREATE_REJECTED);
    r = aws_mqtt_subscribe_one(&aws_mqtt, AWS_TOPIC_CREATE_REJECTED, CY_MQTT_QOS1);
    if (r != CY_RSLT_SUCCESS) return false;

    cJSON *req = cJSON_CreateObject();
    if (req == NULL) return false;
    HIA_LOG_INFO("4.2 CreateCertificate: publish topic=%s\n", AWS_TOPIC_CREATE_REQ);
    r = aws_mqtt_publish_json(&aws_mqtt, AWS_TOPIC_CREATE_REQ, req, CY_MQTT_QOS1);
    cJSON_Delete(req);
    if (r != CY_RSLT_SUCCESS) return false;

    HIA_LOG_INFO("4.3 CreateCertificate: wait accepted/rejected...\n");
    aws_rx_msg_t msg = {0};
    int got = aws_mqtt_wait_for_any_topic(&aws_mqtt,
                                          AWS_TOPIC_CREATE_ACCEPTED,
                                          AWS_TOPIC_CREATE_REJECTED,
                                          &msg,
                                          AWS_MQTT_TIMEOUT_MS);
    if (got == 1)
    {
        bool ok = aws_parse_create_accepted(msg.payload, out_cert_pem, out_key_pem, out_token);
        aws_mqtt_free_rx_msg(&msg);
        HIA_LOG_INFO("4.3 CreateCertificate: accepted parse=%d\n", ok ? 1 : 0);
        return ok;
    }
    if (got == 2)
    {
        HIA_LOG_ERROR("[AWS] Create rejected: %s\n", msg.payload ? msg.payload : "");
        aws_mqtt_free_rx_msg(&msg);
    }
    return false;
}

static bool aws_run_register_thing(const char *token, char *out_thingName, size_t out_thingName_size)
{
    if (token == NULL || out_thingName == NULL || out_thingName_size == 0) return false;
    out_thingName[0] = '\0';

    aws_set_step_tag("S5");

    char uid[39] = {0};
    if (!hia_service_get_uid(uid) || strlen(uid) == 0) return false;
    HIA_LOG_INFO("%s [S5] RegisterThing SerialNumber=%s\n", aws_step_tag, uid);
    char tok_sha[65];
    if (aws_sha256_hex(token, strlen(token), tok_sha))
    {
        HIA_LOG_INFO("%s [S5] RegisterThing token_sha256=%s token_len=%lu\n",
                     aws_step_tag,
                     tok_sha,
                     (unsigned long)strlen(token));
    }

    char req_topic[160];
    char acc_topic[180];
    char rej_topic[180];
    if (!aws_build_provision_topics(req_topic, sizeof(req_topic), acc_topic, sizeof(acc_topic), rej_topic, sizeof(rej_topic)))
    {
        return false;
    }
    HIA_LOG_INFO("%s [S5] RegisterThing publish=%s\n", aws_step_tag, req_topic);
    HIA_LOG_INFO("%s [S5] RegisterThing sub accepted=%s\n", aws_step_tag, acc_topic);
    HIA_LOG_INFO("%s [S5] RegisterThing sub rejected=%s\n", aws_step_tag, rej_topic);

    cy_rslt_t r = aws_mqtt_subscribe_one(&aws_mqtt, acc_topic, CY_MQTT_QOS1);
    HIA_LOG_INFO("%s [S5] RegisterThing subscribe accepted rslt=0x%08lx\n", aws_step_tag, (unsigned long)r);
    if (r != CY_RSLT_SUCCESS) return false;
    r = aws_mqtt_subscribe_one(&aws_mqtt, rej_topic, CY_MQTT_QOS1);
    HIA_LOG_INFO("%s [S5] RegisterThing subscribe rejected rslt=0x%08lx\n", aws_step_tag, (unsigned long)r);
    if (r != CY_RSLT_SUCCESS) return false;

    cJSON *req = cJSON_CreateObject();
    cJSON *params = cJSON_CreateObject();
    if (req == NULL || params == NULL)
    {
        if (req) cJSON_Delete(req);
        if (params) cJSON_Delete(params);
        return false;
    }
    cJSON_AddStringToObject(req, "certificateOwnershipToken", token);
    cJSON_AddStringToObject(params, "SerialNumber", uid);
    cJSON_AddItemToObject(req, "parameters", params);

    HIA_LOG_INFO("%s [S5] RegisterThing payload ready\n", aws_step_tag);
    long long t0 = hia_get_current_time_ms();
    r = aws_mqtt_publish_json(&aws_mqtt, req_topic, req, CY_MQTT_QOS1);
    long long t1 = hia_get_current_time_ms();
    cJSON_Delete(req);
    HIA_LOG_INFO("%s [S5] RegisterThing publish rslt=0x%08lx type=%lu mod=0x%lx code=%lu\n",
                 aws_step_tag,
                 (unsigned long)r,
                 (unsigned long)CY_RSLT_GET_TYPE(r),
                 (unsigned long)CY_RSLT_GET_MODULE(r),
                 (unsigned long)CY_RSLT_GET_CODE(r));
    char cost_ms_str[32];
    hia_i64_to_dec(cost_ms_str, sizeof(cost_ms_str), (t1 > t0) ? (t1 - t0) : -1);
    HIA_LOG_INFO("%s [S5] RegisterThing publish cost_ms=%s\n", aws_step_tag, cost_ms_str);
    if (r != CY_RSLT_SUCCESS) return false;

    aws_set_step_tag("S6");
    HIA_LOG_INFO("%s [S6] RegisterThing waiting accepted/rejected\n", aws_step_tag);
    aws_rx_msg_t msg = {0};
    int got = aws_mqtt_wait_for_any_topic(&aws_mqtt,
                                          acc_topic,
                                          rej_topic,
                                          &msg,
                                          30000);
    if (got == 1)
    {
        aws_log_payload_sanitized("RegisterThing accepted", msg.payload);
        cJSON *root = cJSON_Parse(msg.payload ? msg.payload : "");
        if (root)
        {
            cJSON *tn = cJSON_GetObjectItem(root, "thingName");
            if (tn && tn->type == cJSON_String && tn->valuestring)
            {
                strncpy(out_thingName, tn->valuestring, out_thingName_size - 1);
                out_thingName[out_thingName_size - 1] = '\0';
            }
            cJSON_Delete(root);
        }
        aws_mqtt_free_rx_msg(&msg);
        return (out_thingName[0] != '\0');
    }
    if (got == 2)
    {
        aws_log_payload_sanitized("[AWS] RegisterThing rejected", msg.payload);
        aws_mqtt_free_rx_msg(&msg);
        return false;
    }
    if (got == -1)
    {
        HIA_LOG_INFO("%s [S6] RegisterThing disconnected while waiting\n", aws_step_tag);
        return false;
    }
    HIA_LOG_INFO("%s [S6] RegisterThing timeout\n", aws_step_tag);
    HIA_LOG_INFO("%s [S6] hint: check template/policy for topic=%s\n", aws_step_tag, req_topic);
    return false;
}

static bool aws_provision_flow(bool force_rotate)
{
    aws_set_step_tag("S0");
    HIA_LOG_INFO("%s [START] force_rotate=%d\n", aws_step_tag, force_rotate ? 1 : 0);
    if (!wifi_manager_is_connected())
    {
        HIA_LOG_INFO("%s [START] WiFi not connected\n", aws_step_tag);
        return false;
    }

    aws_set_step_tag("S8");
    if (!core_data_exchange_cm55_is_hb_paused())
    {
        HIA_LOG_INFO("%s [S8] time sync\n", aws_step_tag);
        (void)hia_time_update_rtc_local_time();
        (void)aws_wait_for_time_ready(15000);
    }
    else
    {
        HIA_LOG_INFO("%s [S8] time sync skipped (hb_paused)\n", aws_step_tag);
    }

    aws_region_t region = AWS_REGION_CN;
    HIA_NODE node = hia_service_GetNode();
    if (node == HIA_NODE_UNKNOWN)
    {
        HIA_LOG_INFO("%s [REGION] need app send region (node unknown)\n", aws_step_tag);
        return false;
    }
    if (node == HIA_NODE_MODE_USA) region = AWS_REGION_US;
    else if (node == HIA_NODE_MODE_EUROPE) region = AWS_REGION_EU;

    bool cn_test_mode = false;
    {
        cJSON *srv0 = aws_load_server_json();
        cJSON *e0 = aws_get_region_obj(srv0, region);
        const char *env = NULL;
        if (e0)
        {
            env = aws_get_string_any(e0, "env", "ENV", NULL, NULL, NULL);
        }
        if (srv0) cJSON_Delete(srv0);
        if (region == AWS_REGION_CN && hia_service_GetWorkMode() == HIA_WORK_MODE_FACTORY &&
            env != NULL && strcmp(env, "test") == 0)
        {
            cn_test_mode = true;
        }
    }
    if (cn_test_mode)
    {
        (void)hia_service_set_aws_thingName("");
        (void)hia_service_set_aws_certificateValidityTs(0);
    }

    aws_claim_profile_t claim = {0};
    aws_set_step_tag("S1");
    if (!aws_claim_profile_load(region, &claim))
    {
        HIA_LOG_ERROR("[AWS] Claim profile not available in flash\n");
        return false;
    }

    aws_set_step_tag("S9");
    HIA_LOG_INFO("%s [S9] region=%s template=%s\n",
                 aws_step_tag,
                 aws_region_to_string(region),
                 (aws_template_name[0] != '\0') ? aws_template_name : AWS_FLEET_PROVISIONING_TEMPLATE);

    if (!force_rotate)
    {
        char thingName[128] = {0};
        (void)hia_service_get_aws_thingName_to_NVS(thingName, sizeof(thingName));

        long long certTs = 0;
        (void)hia_service_get_aws_certificateValidityTs_to_NVS(&certTs);

        bool need_refresh = false;
        if (certTs > 0)
        {
            long long now_ms = hia_get_current_time_ms();
            long long validity_ms = (long long)AWS_DEVICE_CERT_VALIDITY_DAYS * 24LL * 3600LL * 1000LL;
            long long pre_ms = (long long)AWS_DEVICE_CERT_PRE_REFRESH_DAYS * 24LL * 3600LL * 1000LL;
            if (now_ms > 0)
            {
                long long expire_ms = certTs + validity_ms;
                if (now_ms >= (expire_ms - pre_ms))
                {
                    need_refresh = true;
                }
            }
            char cert_ts_str[32];
            hia_i64_to_dec(cert_ts_str, sizeof(cert_ts_str), certTs);
            HIA_LOG_INFO("%s [S8] certValidityTs_ms=%s need_refresh=%d\n",
                         aws_step_tag,
                         cert_ts_str,
                         need_refresh ? 1 : 0);
        }
        HIA_LOG_INFO("%s [S8] thingName=%s\n", aws_step_tag, (thingName[0] != '\0') ? thingName : "(empty)");

        if (thingName[0] != '\0' && !need_refresh)
        {
            aws_device_creds_t dev = {0};
            bool have_dev = aws_device_creds_load(region, &dev);
#if AWS_USE_PSA_PRIVATE_KEY
            have_dev = have_dev && aws_psa_key_exists();
#endif
            if (!have_dev)
            {
                HIA_LOG_INFO("%s [S7] device creds missing/incomplete -> restart provision flow\n", aws_step_tag);
                aws_diag_dump_device_creds_fields(region);
                aws_diag_dump_blob(AWS_USERDATA_OFFSET_DEVICE_CREDS_CN, "DEVICE_CREDS");
                aws_diag_dump_blob(AWS_USERDATA_OFFSET_TOKEN_CN, "TOKEN");
                aws_diag_dump_blob(MQTT_USERDATA_OFFSET_SERVER, "SERVER");
                goto do_provision;
            }
            char cid[64];
            aws_make_client_id(cid, "dev");
            aws_set_step_tag("S7");
            bool ok = aws_connect_with_device(&claim, &dev, cid);
            aws_device_creds_free(&dev);
            if (ok)
            {
                aws_claim_profile_free(&claim);
                return true;
            }
            HIA_LOG_INFO("%s [S7] connect device failed\n", aws_step_tag);
            aws_claim_profile_free(&claim);
            return false;
        }
    }

do_provision:
    char uid[39] = {0};
    if (!hia_service_get_uid(uid) || strlen(uid) == 0)
    {
        aws_set_step_tag("S0");
        HIA_LOG_INFO("%s [START] uid missing\n", aws_step_tag);
        aws_claim_profile_free(&claim);
        return false;
    }
    aws_set_step_tag("S0");
    HIA_LOG_INFO("%s [START] devId(uid)=%s\n", aws_step_tag, uid);

    char claim_cid[64];
    aws_make_client_id(claim_cid, "claim");
    aws_set_step_tag("S1");
    HIA_LOG_INFO("%s [S1] connect claim clientId=%s\n", aws_step_tag, claim_cid);
    if (!aws_connect_with_claim(&claim, claim_cid))
    {
        aws_claim_profile_free(&claim);
        return false;
    }

    char *key_pem = NULL;
    char *csr_pem = NULL;

    aws_set_step_tag("S2");
    HIA_LOG_INFO("%s [S2] keypair prepare\n", aws_step_tag);
    bool have_key = false;
    if (!force_rotate)
    {
#if AWS_USE_PSA_PRIVATE_KEY
        have_key = aws_psa_key_exists();
        if (have_key)
        {
            (void)aws_device_pubkey_load(region, &key_pem);
        }
#else
        if (aws_device_key_load(region, &key_pem) && aws_private_key_pem_is_parseable(key_pem))
        {
            have_key = true;
        }
        else
        {
            aws_free_str(&key_pem);
        }
#endif
    }
    HIA_LOG_INFO("%s [S2] have_key=%d force_rotate=%d\n", aws_step_tag, have_key ? 1 : 0, force_rotate ? 1 : 0);

    if (have_key)
    {
        aws_set_step_tag("S3");
        bool csr_ok = false;
#if AWS_USE_PSA_PRIVATE_KEY
        csr_ok = aws_generate_csr_from_psa_key(uid, &csr_pem);
#else
        csr_ok = aws_generate_csr_from_private_key_pem(uid, key_pem, &csr_pem);
#endif
        if (!csr_ok)
        {
            HIA_LOG_INFO("%s [S3] CSR generation failed, try recreate key\n", aws_step_tag);
            aws_free_str(&key_pem);
#if AWS_USE_PSA_PRIVATE_KEY
            (void)psa_destroy_key(AWS_PSA_DEVICE_KEY_ID);
#endif
            char *gen_pubkey = NULL;
            char *gen_csr = NULL;
            if (!aws_generate_key_and_csr(region, uid, &gen_pubkey, &gen_csr))
            {
                HIA_LOG_INFO("%s [S2] recreate key+csr failed\n", aws_step_tag);
                aws_mqtt_disconnect(&aws_mqtt);
                aws_claim_profile_free(&claim);
                return false;
            }
            csr_pem = gen_csr;
            key_pem = gen_pubkey;
            (void)aws_device_creds_store(region, "", key_pem, "");
        }
        /* key_pem kept alive for S4 combined creds store */
    }
    else
    {
        char *gen_pubkey = NULL;
        char *gen_csr = NULL;
        if (!aws_generate_key_and_csr(region, uid, &gen_pubkey, &gen_csr))
        {
            HIA_LOG_INFO("%s [S2] generate_key_and_csr failed\n", aws_step_tag);
            aws_mqtt_disconnect(&aws_mqtt);
            aws_claim_profile_free(&claim);
            return false;
        }
        csr_pem = gen_csr;
        key_pem = gen_pubkey;

        (void)aws_device_creds_store(region, "", key_pem, "");
    }

    aws_set_step_tag("S4");
    HIA_LOG_INFO("%s [S4] CreateFromCsr / token prepare\n", aws_step_tag);
    bool need_new_token = true;
    long long token_ts_ms = 0;
    char *token_val = NULL;
    if (aws_token_load(region, &token_val, &token_ts_ms))
    {
        long long now_ms = hia_get_current_time_ms();
        if (!aws_token_is_expired(token_ts_ms, now_ms))
        {
            need_new_token = false;
        }
        vPortFree(token_val);
        token_val = NULL;
    }
    {
        aws_device_creds_t tmp = {0};
        bool has_cert = aws_device_creds_load(region, &tmp);
        aws_device_creds_free(&tmp);
        if (!has_cert)
        {
            need_new_token = true;
        }
    }

    if (need_new_token)
    {
        aws_set_step_tag("S3");
        HIA_LOG_INFO("%s [S3] CreateFromCsr start\n", aws_step_tag);
        char *new_cert_pem = NULL;
        char *new_token = NULL;
        char *new_cert_id = NULL;

        bool ok = aws_run_create_from_csr(csr_pem, &new_cert_pem, &new_token, &new_cert_id);
        aws_free_str(&csr_pem);
        if (!ok)
        {
            aws_free_str(&key_pem);
            aws_mqtt_disconnect(&aws_mqtt);
            aws_claim_profile_free(&claim);
            return false;
        }

        aws_set_step_tag("S4");
        long long now_ms = hia_get_current_time_ms();
        char *dev_key = key_pem;
        key_pem = NULL;
        if (dev_key == NULL)
        {
            (void)aws_psa_public_key_pem_from_key_id(AWS_PSA_DEVICE_KEY_ID, &dev_key);
        }
        
        if (dev_key == NULL)
        {
            HIA_LOG_ERROR("%s [S4] Public key missing for combined creds store\n", aws_step_tag);
            aws_free_str(&new_cert_pem);
            aws_free_str(&new_token);
            aws_free_str(&new_cert_id);
            aws_mqtt_disconnect(&aws_mqtt);
            aws_claim_profile_free(&claim);
            return false;
        }
        bool ok_store = aws_device_creds_store(region, new_cert_pem, dev_key, new_cert_id);
        vPortFree(dev_key);
        if (!ok_store)
        {
            aws_free_str(&new_cert_pem);
            aws_free_str(&new_token);
            aws_free_str(&new_cert_id);
            aws_mqtt_disconnect(&aws_mqtt);
            aws_claim_profile_free(&claim);
            return false;
        }
        (void)aws_token_store(region, new_token, now_ms);

        aws_free_str(&new_cert_pem);
        aws_free_str(&new_token);
        aws_free_str(&new_cert_id);
    }
    else
    {
        aws_free_str(&csr_pem);
        aws_free_str(&key_pem);
    }

    aws_set_step_tag("S5");
    HIA_LOG_INFO("%s [S5] RegisterThing\n", aws_step_tag);
    char *token_rb = NULL;
    long long tok_ts = 0;
    if (!aws_token_load(region, &token_rb, &tok_ts))
    {
        aws_mqtt_disconnect(&aws_mqtt);
        aws_claim_profile_free(&claim);
        return false;
    }
    long long now_ms = hia_get_current_time_ms();
    if (aws_token_is_expired(tok_ts, now_ms))
    {
        vPortFree(token_rb);
        HIA_LOG_INFO("%s [S5] token expired -> restart CreateFromCsr\n", aws_step_tag);
        aws_mqtt_disconnect(&aws_mqtt);
        aws_claim_profile_free(&claim);
        return false;
    }
    char newThingName[128] = {0};
    bool ok_reg = aws_run_register_thing(token_rb, newThingName, sizeof(newThingName));
    vPortFree(token_rb);
    if (!ok_reg)
    {
        aws_mqtt_disconnect(&aws_mqtt);
        aws_claim_profile_free(&claim);
        return false;
    }

    if (!cn_test_mode)
    {
        (void)hia_service_set_aws_thingName(newThingName);
        (void)hia_service_set_aws_certificateValidityTs(hia_get_current_time_ms());
    }

    HIA_LOG_INFO("%s [S6] disconnect claim\n", aws_step_tag);
    aws_mqtt_disconnect(&aws_mqtt);

    aws_set_step_tag("S7");
    aws_claim_profile_free(&claim);
    aws_device_creds_t dev = {0};
    if (!aws_device_creds_load(region, &dev))
    {
        return false;
    }
    char dev_cid[64];
    aws_make_client_id(dev_cid, "dev");
    HIA_LOG_INFO("%s [S7] connect device clientId=%s\n", aws_step_tag, dev_cid);
    aws_claim_profile_t device_profile = {0};
    if (!aws_claim_profile_load(region, &device_profile))
    {
        aws_device_creds_free(&dev);
        return false;
    }
    bool ok_conn = aws_connect_with_device(&device_profile, &dev, dev_cid);
    aws_device_creds_free(&dev);
    aws_claim_profile_free(&device_profile);
    HIA_LOG_INFO("%s [S7] done result=%d\n", aws_step_tag, ok_conn ? 1 : 0);
    return ok_conn;
}

bool aws_factory_reset_clear_flash(void)
{
    return true;
}

static int aws_wdog_pause_depth = 0;
static bool aws_wdog_paused_remote = false;

void aws_wdog_pause_begin(void)
{
    if (aws_wdog_pause_depth++ == 0)
    {
        bool ipc_ok = core_data_exchange_cm55_is_connected();
        bool hb_paused = core_data_exchange_cm55_is_hb_paused();
        HIA_LOG_INFO("[AWS][WDOG] pause begin: ipc_connected=%d hb_paused=%d\n", ipc_ok ? 1 : 0, hb_paused ? 1 : 0);
        if (!ipc_ok)
        {
            HIA_LOG_INFO("[AWS][WDOG] pause skipped: IPC not connected\n");
            aws_wdog_paused_remote = false;
            return;
        }
        if (hb_paused)
        {
            HIA_LOG_INFO("[AWS][WDOG] pause skipped: already paused\n");
            aws_wdog_paused_remote = false;
            return;
        }
        cy_rslt_t r = core_data_exchange_cm55_request_wdog_pause();
        HIA_LOG_INFO("[AWS][WDOG] pause sent: rslt=0x%08lx\n", (unsigned long)r);
        aws_wdog_paused_remote = (r == CY_RSLT_SUCCESS);
        vTaskDelay(pdMS_TO_TICKS(50));
        HIA_LOG_INFO("[AWS][WDOG] pause done: ipc_connected=%d\n", core_data_exchange_cm55_is_connected() ? 1 : 0);
    }
    else
    {
        HIA_LOG_INFO("[AWS][WDOG] pause nested: depth=%d\n", aws_wdog_pause_depth);
    }
}

void aws_wdog_pause_end(void)
{
    if (aws_wdog_pause_depth <= 0)
    {
        aws_wdog_pause_depth = 0;
        return;
    }
    aws_wdog_pause_depth--;
    if (aws_wdog_pause_depth == 0)
    {
        bool ipc_ok = core_data_exchange_cm55_is_connected();
        bool hb_paused = core_data_exchange_cm55_is_hb_paused();
        HIA_LOG_INFO("[AWS][WDOG] resume begin: ipc_connected=%d hb_paused=%d remote_paused=%d\n",
                     ipc_ok ? 1 : 0,
                     hb_paused ? 1 : 0,
                     aws_wdog_paused_remote ? 1 : 0);
        if (hb_paused)
        {
            HIA_LOG_INFO("[AWS][WDOG] resume skipped: hb_paused\n");
        }
        else if (aws_wdog_paused_remote && ipc_ok)
        {
            cy_rslt_t r = core_data_exchange_cm55_request_wdog_resume();
            HIA_LOG_INFO("[AWS][WDOG] resume sent: rslt=0x%08lx\n", (unsigned long)r);
        }
        else
        {
            HIA_LOG_INFO("[AWS][WDOG] resume skipped\n");
        }
        aws_wdog_paused_remote = false;
        vTaskDelay(pdMS_TO_TICKS(50));
        HIA_LOG_INFO("[AWS][WDOG] resume done: ipc_connected=%d\n", core_data_exchange_cm55_is_connected() ? 1 : 0);
    }
    else
    {
        HIA_LOG_INFO("[AWS][WDOG] resume nested: depth=%d\n", aws_wdog_pause_depth);
    }
}

static bool aws_provision_flow_guarded(bool force_rotate)
{
    aws_wdog_pause_begin();
    bool ok = aws_provision_flow(force_rotate);
    aws_wdog_pause_end();
    return ok;
}

static void aws_wifi_event_handler(wifi_manager_event_t event, void *arg)
{
    (void)arg;
    if (aws_cmd_q == NULL) return;
    aws_cmd_t cmd;
    if (event == WIFI_MANAGER_EVENT_CONNECTED)
    {
        cmd = AWS_CMD_WIFI_CONNECTED;
    }
    else
    {
        cmd = AWS_CMD_WIFI_DISCONNECTED;
    }

    if (xQueueSend(aws_cmd_q, &cmd, 0) != pdTRUE)
    {
        xQueueReset(aws_cmd_q);
        (void)xQueueSend(aws_cmd_q, &cmd, 0);
    }
}

static void aws_task(void *arg)
{
    (void)arg;
    aws_cmd_t cmd;
    TickType_t retry_tick = 0;
    uint32_t backoff_ms = 2000;

    while (1)
    {
        if (xQueueReceive(aws_cmd_q, &cmd, pdMS_TO_TICKS(500)) == pdTRUE)
        {
            if (cmd == AWS_CMD_WIFI_DISCONNECTED)
            {
                mqtt_report_stop();
                if (aws_rx_task_handle != NULL)
                {
                    vTaskDelete(aws_rx_task_handle);
                    aws_rx_task_handle = NULL;
                }
                (void)aws_mqtt_disconnect(&aws_mqtt);
                retry_tick = 0;
                backoff_ms = 2000;
                continue;
            }
            if (cmd == AWS_CMD_WIFI_CONNECTED || cmd == AWS_CMD_PROVISION_IF_NEEDED || cmd == AWS_CMD_ROTATE_CERTIFICATE)
            {
                bool force_rotate = (cmd == AWS_CMD_ROTATE_CERTIFICATE);
                if (aws_rx_task_handle != NULL)
                {
                    vTaskDelete(aws_rx_task_handle);
                    aws_rx_task_handle = NULL;
                }
                HIA_LOG_INFO("[AWS] Provision check start\n");
                bool ok = false;
                if (wifi_manager_is_connected())
                {
                    ok = aws_provision_flow_guarded(force_rotate);
                }
                HIA_LOG_INFO("[AWS] Provision check end: %d\n", ok ? 1 : 0);

                if (ok && aws_connected)
                {
                    mqtt_report_init();
                    if (aws_rx_task_handle == NULL)
                    {
                        xTaskCreate(aws_rx_dispatch_task, "aws_rx", 2048, NULL, 3, &aws_rx_task_handle);
                    }
                    retry_tick = 0;
                    backoff_ms = 2000;
                }
                else if (wifi_manager_is_connected())
                {
                    TickType_t now = xTaskGetTickCount();
                    retry_tick = now + pdMS_TO_TICKS(backoff_ms);
                    if (backoff_ms < 30000)
                    {
                        backoff_ms = backoff_ms * 2;
                        if (backoff_ms > 30000) backoff_ms = 30000;
                    }
                }
                continue;
            }
        }
        else
        {
            if (wifi_manager_is_connected() && !aws_connected && retry_tick == 0)
            {
                retry_tick = xTaskGetTickCount();
            }
            if (retry_tick != 0 && wifi_manager_is_connected() && !aws_connected)
            {
                TickType_t now = xTaskGetTickCount();
                if (now >= retry_tick)
                {
                    aws_cmd_t retry = AWS_CMD_PROVISION_IF_NEEDED;
                    if (xQueueSend(aws_cmd_q, &retry, 0) != pdTRUE)
                    {
                        xQueueReset(aws_cmd_q);
                        (void)xQueueSend(aws_cmd_q, &retry, 0);
                    }
                    retry_tick = 0;
                }
            }
        }
    }
}

void aws_init(void)
{
    if (aws_task_handle != NULL) return;

    aws_cmd_q = xQueueCreate(6, sizeof(aws_cmd_t));
    if (aws_cmd_q == NULL) return;

    wifi_manager_register_callback(aws_wifi_event_handler, NULL);
    xTaskCreate(aws_task, "aws_task", 4096, NULL, 4, &aws_task_handle);

    if (wifi_manager_is_connected())
    {
        aws_cmd_t cmd = AWS_CMD_WIFI_CONNECTED;
        xQueueSend(aws_cmd_q, &cmd, 0);
    }
}

void aws_request_provision_if_needed(void)
{
    if (aws_cmd_q == NULL) return;
    aws_cmd_t cmd = AWS_CMD_PROVISION_IF_NEEDED;
    xQueueSend(aws_cmd_q, &cmd, 0);
}

void aws_request_rotate_certificate(void)
{
    if (aws_cmd_q == NULL) return;
    aws_cmd_t cmd = AWS_CMD_ROTATE_CERTIFICATE;
    xQueueSend(aws_cmd_q, &cmd, 0);
}

bool aws_is_connected(void)
{
    return aws_connected;
}

bool aws_get_current_certificate_id(char *out, uint32_t out_size)
{
    if (out == NULL || out_size == 0)
    {
        return false;
    }
    out[0] = '\0';

    aws_region_t region = AWS_REGION_CN;
    HIA_NODE node = hia_service_GetNode();
    if (node == HIA_NODE_UNKNOWN)
    {
        return false;
    }
    if (node == HIA_NODE_MODE_USA) region = AWS_REGION_US;
    else if (node == HIA_NODE_MODE_EUROPE) region = AWS_REGION_EU;

    aws_device_creds_t dev = {0};
    if (!aws_device_creds_load(region, &dev))
    {
        return false;
    }

    bool ok = false;
    if (dev.certificate_id != NULL && dev.certificate_id[0] != '\0')
    {
        strncpy(out, dev.certificate_id, out_size - 1u);
        out[out_size - 1u] = '\0';
        ok = true;
    }
    aws_device_creds_free(&dev);
    return ok;
}

cy_rslt_t aws_publish_json(const char *topic, cJSON *payload, cy_mqtt_qos_t qos)
{
    return aws_mqtt_publish_json(&aws_mqtt, topic, payload, qos);
}

