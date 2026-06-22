#include "aws_jobs.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "wifi_service.h"
#include "aws.h"
#include "hia_ota.h"
#include "hia_log.h"

static bool aws_jobs_topic_is_notify_next(const char *topic, uint16_t topic_len)
{
    const char *suffix = "/jobs/notify-next";
    size_t suffix_len = strlen(suffix);
    if (topic == NULL) return false;
    if (topic_len < suffix_len) return false;
    if (strncmp(topic, "$aws/things/", 11) != 0) return false;
    return (strncmp(topic + (topic_len - suffix_len), suffix, suffix_len) == 0);
}

static bool aws_jobs_extract_thing_name(const char *topic, uint16_t topic_len, char *out, size_t out_size)
{
    if (topic == NULL || out == NULL || out_size == 0) return false;
    out[0] = '\0';

    const char *prefix = "$aws/things/";
    size_t prefix_len = strlen(prefix);
    if (topic_len <= prefix_len) return false;
    if (strncmp(topic, prefix, prefix_len) != 0) return false;

    const char *p = topic + prefix_len;
    const char *end = topic + topic_len;
    const char *slash = memchr(p, '/', (size_t)(end - p));
    if (slash == NULL) return false;
    size_t n = (size_t)(slash - p);
    if (n == 0) return false;
    if (n >= out_size) n = out_size - 1;
    memcpy(out, p, n);
    out[n] = '\0';
    return (out[0] != '\0');
}

static bool aws_jobs_build_update_topic(char *out, size_t out_size, const char *thing_name, const char *job_id)
{
    if (out == NULL || out_size == 0 || thing_name == NULL || job_id == NULL) return false;
    int n = snprintf(out, out_size, "$aws/things/%s/jobs/%s/update", thing_name, job_id);
    return (n > 0 && (size_t)n < out_size);
}

static void aws_jobs_publish_job_update(const char *thing_name, const char *job_id, const char *status)
{
    if (thing_name == NULL || job_id == NULL || status == NULL) return;

    char topic[180];
    if (!aws_jobs_build_update_topic(topic, sizeof(topic), thing_name, job_id))
    {
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) return;
    cJSON_AddStringToObject(root, "status", status);
    (void)aws_publish_json(topic, root, CY_MQTT_QOS1);
    cJSON_Delete(root);
}

bool aws_jobs_build_notify_next_topic(char *out, size_t out_size)
{
    if (out == NULL || out_size == 0) return false;
    out[0] = '\0';

    char thing[128] = {0};
    (void)hia_service_get_aws_thingName_to_NVS(thing, sizeof(thing));
    if (thing[0] == '\0')
    {
        return false;
    }

    int n = snprintf(out, out_size, "$aws/things/%s/jobs/notify-next", thing);
    return (n > 0 && (size_t)n < out_size);
}

static void aws_jobs_handle_firmware_update(const char *topic, uint16_t topic_len, cJSON *job_doc, const char *job_id)
{
    if (job_doc == NULL || job_id == NULL || job_id[0] == '\0') return;

    char thing[128] = {0};
    if (!aws_jobs_extract_thing_name(topic, topic_len, thing, sizeof(thing)))
    {
        return;
    }

    cJSON *fw_url = cJSON_GetObjectItem(job_doc, "firmwareUrl");
    if (fw_url == NULL || fw_url->type != cJSON_String || fw_url->valuestring == NULL)
    {
        aws_jobs_publish_job_update(thing, job_id, "FAILED");
        return;
    }

    HIA_LOG_INFO("[AWS Jobs] firmwareUrl raw len=%d\n", (int)strlen(fw_url->valuestring));

    char url[HIA_OTA_URL_MAX_LEN];
    HIA_OTA_FORCE_RESULT pre = HIA_OTA_FORCE_FAIL_URL_INVALID;
    if (!hia_ota_force_prepare_url(fw_url->valuestring, url, sizeof(url), &pre))
    {
        aws_jobs_publish_job_update(thing, job_id, "FAILED");
        return;
    }

    aws_jobs_publish_job_update(thing, job_id, "SUCCEEDED");

    aws_deinit_subscription();

    (void)hia_ota_force_start_full(url);
}

static void aws_jobs_handle_notify_next(const char *topic, uint16_t topic_len, const char *payload)
{
    if (payload == NULL) return;

    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) return;

    cJSON *exec = cJSON_GetObjectItem(root, "execution");
    if (exec == NULL || exec->type != cJSON_Object)
    {
        HIA_LOG_INFO("[AWS Jobs] empty notify-next (no pending job), ignored\n");
        cJSON_Delete(root);
        return;
    }

    cJSON *job_id = cJSON_GetObjectItem(exec, "jobId");
    cJSON *job_doc = cJSON_GetObjectItem(exec, "jobDocument");
    if (job_id == NULL || job_id->type != cJSON_String || job_id->valuestring == NULL ||
        job_doc == NULL || job_doc->type != cJSON_Object)
    {
        cJSON_Delete(root);
        return;
    }

    cJSON *op = cJSON_GetObjectItem(job_doc, "operation");
    if (op && op->type == cJSON_String && op->valuestring)
    {
        if (strcmp(op->valuestring, "firmwareUpdate") == 0)
        {
            aws_jobs_handle_firmware_update(topic, topic_len, job_doc, job_id->valuestring);
        }
    }

    cJSON_Delete(root);
}

void aws_jobs_handle_message(const char *topic, uint16_t topic_len, const char *payload, size_t payload_len)
{
    (void)payload_len;
    if (topic == NULL || payload == NULL) return;

    if (aws_jobs_topic_is_notify_next(topic, topic_len)) // 处理通知下一个任务
    {
        aws_jobs_handle_notify_next(topic, topic_len, payload);
        return;
    }
}
