#ifndef WIFI_LOW_POWER_H_
#define WIFI_LOW_POWER_H_

#include "cy_wcm.h"
#include "cy_result.h"

/* Network activity monitoring (from both demos: interval=300ms, window=200ms) */
#define WIFI_LP_INACTIVE_INTERVAL_MS   (300U)
#define WIFI_LP_INACTIVE_WINDOW_MS     (200U)
#define WIFI_LP_INTERFACE_ID            (0U)
#define WIFI_LP_TASK_STACK_SIZE         (1024U)
#define WIFI_LP_TASK_PRIORITY           (3U)

cy_rslt_t wifi_low_power_init(void);

#endif /* WIFI_LOW_POWER_H_ */
