#include "wifi_hardware.h"
#include "cybsp.h"
#include <inttypes.h>
#include "retarget_io_init.h"
#include "cycfg_peripherals.h"
#include "cy_wcm.h"
#include "wifi_service.h"
#include "hia_log.h"
#include "log_control.h"

#define RESET_VAL                                    (0U)
#define ULVALUE_DATA                                 (0U)
#define BITS_TO_CLEARONENTRY                         (0U)
#define BITS_TO_CLEARONEXIT                          (0U)
#define APP_SDIO_INTERRUPT_PRIORITY                  (7U)
#define APP_HOST_WAKE_INTERRUPT_PRIORITY             (2U)
#define APP_SDIO_FREQUENCY_HZ                        (25000000U)
#define SDHC_SDIO_64BYTES_BLOCK                      (64U)

// 定义SDIO实例和SDHC主机上下文
mtb_hal_sdio_t sdio_instance;
cy_stc_sd_host_context_t sdhc_host_context;
static cy_wcm_config_t wcm_config;

#if (CY_CFG_PWR_SYS_IDLE_MODE == CY_CFG_PWR_MODE_DEEPSLEEP)

/* SysPm callback parameter structure for SDHC */
static cy_stc_syspm_callback_params_t sdcardDSParams =
{
    .context   = &sdhc_host_context,
    .base      = CYBSP_WIFI_SDIO_HW
};

/* SysPm callback structure for SDHC*/
static cy_stc_syspm_callback_t sdhcDeepSleepCallbackHandler =
{
    .callback           = Cy_SD_Host_DeepSleepCallback,
    .skipMode           = SYSPM_SKIP_MODE,
    .type               = CY_SYSPM_DEEPSLEEP,
    .callbackParams     = &sdcardDSParams,
    .prevItm            = NULL,
    .nextItm            = NULL,
    .order              = SYSPM_CALLBACK_ORDER
};
#endif

static void sdio_interrupt_handler(void)
{
    mtb_hal_sdio_process_interrupt(&sdio_instance);
}

extern void bt_host_wake_interrupt_handler(void);

static void wifi_host_wake_interrupt_handler(void)
{
    mtb_hal_gpio_process_interrupt(&wcm_config.wifi_host_wake_pin);
    //printf("HOST_WAKE_IRQ\n");
    // wifi_psm_wake_notify();
}

static void shared_gpio_16_interrupt_handler(void)
{
    /* Check BT Host Wake (P16.0) */
    if (Cy_GPIO_GetInterruptStatusMasked(CYBSP_BT_HOST_WAKE_PORT, CYBSP_BT_HOST_WAKE_PIN))
    {
        bt_host_wake_interrupt_handler();
    }

    /* Check WiFi Host Wake (P16.3) */
    if (Cy_GPIO_GetInterruptStatusMasked(CYBSP_WIFI_HOST_WAKE_PORT, CYBSP_WIFI_HOST_WAKE_PIN))
    {
        wifi_host_wake_interrupt_handler();
    }
}

void app_sdio_init(void)
{
    HIA_LOG_INFO("app_sdio_init start\n");
    cy_rslt_t result;
    mtb_hal_sdio_cfg_t sdio_hal_cfg;
    
    cy_stc_sysint_t sdio_intr_cfg =
    {
        .intrSrc = CYBSP_WIFI_SDIO_IRQ,
        .intrPriority = APP_SDIO_INTERRUPT_PRIORITY
    };

    cy_stc_sysint_t host_wake_intr_cfg =
    {
            .intrSrc = CYBSP_WIFI_HOST_WAKE_IRQ,
            .intrPriority = APP_HOST_WAKE_INTERRUPT_PRIORITY
    };

    /* Setup GPIO using the HAL object for WIFI WL REG ON  */
    mtb_hal_gpio_setup(&wcm_config.wifi_wl_pin, CYBSP_WIFI_WL_REG_ON_PORT_NUM, CYBSP_WIFI_WL_REG_ON_PIN);

    /* Wi-Fi Hard Reset: Drive WL_REG_ON Low -> Delay -> High -> Delay */
    Cy_GPIO_Write(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN, 0U);
    Cy_SysLib_Delay(100); /* Ensure complete power down */
    Cy_GPIO_Write(CYBSP_WIFI_WL_REG_ON_PORT, CYBSP_WIFI_WL_REG_ON_PIN, 1U);
    Cy_SysLib_Delay(100); /* Wait for chip to boot */

    /* Initialize the SDIO interrupt and specify the interrupt handler. */
    cy_en_sysint_status_t interrupt_init_status = Cy_SysInt_Init(&sdio_intr_cfg, sdio_interrupt_handler);

    /* SDIO interrupt initialization failed. Stop program execution. */
    if(CY_SYSINT_SUCCESS != interrupt_init_status)
    {
        handle_error();
    }

    /* Enable NVIC interrupt. */
    NVIC_EnableIRQ(CYBSP_WIFI_SDIO_IRQ);

    /* Setup SDIO using the HAL object and desired configuration */
    result = mtb_hal_sdio_setup(&sdio_instance, &CYBSP_WIFI_SDIO_sdio_hal_config, NULL, &sdhc_host_context);

    /* SDIO setup failed. Stop program execution. */
    if(CY_RSLT_SUCCESS != result)
    {
        handle_error();
    }

    /* Initialize and Enable SD HOST */
    Cy_SD_Host_Enable(CYBSP_WIFI_SDIO_HW);
    Cy_SD_Host_Init(CYBSP_WIFI_SDIO_HW, CYBSP_WIFI_SDIO_sdio_hal_config.host_config, &sdhc_host_context);
    Cy_SD_Host_SetHostBusWidth(CYBSP_WIFI_SDIO_HW, CY_SD_HOST_BUS_WIDTH_4_BIT);

    sdio_hal_cfg.frequencyhal_hz = APP_SDIO_FREQUENCY_HZ;
    sdio_hal_cfg.block_size = SDHC_SDIO_64BYTES_BLOCK;

    /* Configure SDIO */
    mtb_hal_sdio_configure(&sdio_instance, &sdio_hal_cfg);

#if (CY_CFG_PWR_SYS_IDLE_MODE == CY_CFG_PWR_MODE_DEEPSLEEP)
    /* SDHC SysPm callback registration */
    Cy_SysPm_RegisterCallback(&sdhcDeepSleepCallbackHandler);
#endif /* (CY_CFG_PWR_SYS_IDLE_MODE == CY_CFG_PWR_MODE_DEEPSLEEP) */

    /* Setup GPIO using the HAL object for WIFI HOST WAKE PIN  */
    mtb_hal_gpio_setup(&wcm_config.wifi_host_wake_pin, CYBSP_WIFI_HOST_WAKE_PORT_NUM, CYBSP_WIFI_HOST_WAKE_PIN);

    /* Initialize the Host wakeup interrupt and specify the interrupt handler. */
    cy_en_sysint_status_t interrupt_init_status_host_wake =  Cy_SysInt_Init(&host_wake_intr_cfg, shared_gpio_16_interrupt_handler);

    /* Host wake up interrupt initialization failed. Stop program execution. */
    if(CY_SYSINT_SUCCESS != interrupt_init_status_host_wake)
    {
        handle_error();
    }

    /* Enable NVIC interrupt. */
    NVIC_EnableIRQ(CYBSP_WIFI_HOST_WAKE_IRQ);
    HIA_LOG_INFO("app_sdio_init end\n");
}


void wifi_hardware_init(void)
{
    HIA_LOG_INFO("wifi_hardware_init start\n");
    //HIA_LOG_DEBUG("[HeapSize] Heap before wifi_hardware_init: %u\n", xPortGetFreeHeapSize());
    //app_sdio_init
    app_sdio_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after sdio_init: %u\n", xPortGetFreeHeapSize());
    HIA_LOG_INFO("app_sdio_init ok\n");


    //cy_wcm_init
    wcm_config.interface = CY_WCM_INTERFACE_TYPE_STA;
    wcm_config.wifi_interface_instance = &sdio_instance;
    //hia_service_set_mac_to_NVS("00:A0:50:76:ad:08");
    cy_rslt_t wcm_result = cy_wcm_init(&wcm_config);
    //HIA_LOG_DEBUG("[HeapSize] Heap after cy_wcm_init: %u\n", xPortGetFreeHeapSize());
    if(CY_RSLT_SUCCESS != wcm_result)
    {
        handle_error();
        HIA_LOG_INFO("cy_wcm_init failed\n");
    }
    else
    {
        HIA_LOG_INFO("cy_wcm_init ok\n");
    }


    HIA_LOG_INFO("wifi_hardware_init end\n");
}
