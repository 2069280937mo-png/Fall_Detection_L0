#include "FreeRTOS.h"
#include "task.h"
#include "cy_utils.h"

/*
 * These functions override the default weak implementations in cyabs_freertos_helpers.c
 * to move the Idle and Timer task stacks from DTCM (.bss) to SOC SRAM (.cy_socmem_data).
 * This helps free up space in the limited 256KB DTCM.
 */

static StaticTask_t xIdleTaskTCB CY_SECTION(".cy_socmem_data");
static StackType_t  uxIdleTaskStack[configMINIMAL_STACK_SIZE] CY_SECTION(".cy_socmem_data");

static StaticTask_t xTimerTaskTCB CY_SECTION(".cy_socmem_data");
static StackType_t  uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH] CY_SECTION(".cy_socmem_data");

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}
