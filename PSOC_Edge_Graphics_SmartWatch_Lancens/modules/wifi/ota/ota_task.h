#ifndef WIFI_OTA_TASK_H_
#define WIFI_OTA_TASK_H_

#define OTA_QUEUE_LENGTH                     (4)

typedef enum {
    OTA_CMD_STOP,
    OTA_CMD_SOFT_REBOOT,
} ota_cmd_type_t;

typedef struct {
    ota_cmd_type_t type;
    void *data;
} ota_cmd_t;

void ota_task_init(void);
void ota_task_send_cmd(ota_cmd_type_t type);
void ota_stop_unnecessary_tasks(void);

#endif /* WIFI_OTA_TASK_H_ */
