/******************************************************************************
* File Name:   heap_usage_cm33ns.c
*
* Description: This file contains the code for printing heap and task stack usage.
*
*******************************************************************************/

#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

/* FreeRTOS includes */
#include "FreeRTOS.h"
#include "task.h"
#include "hia_log.h"
#include "log_control_cm33ns.h"
#include "main.h"
/* ARM compiler also defines __GNUC__ */
#if defined (__GNUC__) && !defined(__ARMCC_VERSION)
#include <malloc.h>
#endif /* #if defined (__GNUC__) && !defined(__ARMCC_VERSION) */

/*******************************************************************************
 * Macros
 ******************************************************************************/
#define TO_KB(size_bytes)  ((float)(size_bytes)/1024)

/*******************************************************************************
* Function Name: print_heap_usage
********************************************************************************
* Summary:
* Prints the available heap (heap_3), utilized heap, and task stack usage.
*******************************************************************************/
void print_heap_usage(char *msg)
{
    printf("\r\n\n********** Memory Status Report **********\r\n");
    if (msg != NULL)
    {
        printf("Context: %s\r\n", msg);
    }

    /* --- Part 1: Heap Usage (Standard C Heap for Heap_3) --- */
#if defined (__GNUC__) && !defined(__ARMCC_VERSION)
    /* GCC Implementation */
    struct mallinfo mall_info = mallinfo();
    extern uint8_t __HeapBase;
    extern uint8_t __HeapLimit;
    uint32_t heap_size = (uint32_t)(&__HeapLimit - &__HeapBase);

    printf("\r\n--- Standard C Heap (GCC) ---\r\n");
    printf("Total Heap Size: %"PRIu32" bytes (%.2f KB)\r\n", heap_size, TO_KB(heap_size));
    printf("Heap Utilized  : %u bytes (%.2f KB)\r\n", mall_info.uordblks, TO_KB(mall_info.uordblks));
    printf("Heap Free      : %"PRIu32" bytes (%.2f KB)\r\n", heap_size - mall_info.uordblks, TO_KB(heap_size - mall_info.uordblks));

#elif defined(__ARMCC_VERSION)
    /* ARMCC Implementation */
    extern uint32_t Image$$ARM_LIB_HEAP$$Base;
    extern uint32_t Image$$ARM_LIB_HEAP$$ZI$$Limit;
    uint32_t heap_base = (uint32_t)&Image$$ARM_LIB_HEAP$$Base;
    uint32_t heap_limit = (uint32_t)&Image$$ARM_LIB_HEAP$$ZI$$Limit;
    uint32_t heap_size = heap_limit - heap_base;

    printf("\r\n--- Standard C Heap (ARMCC) ---\r\n");
    printf("Heap Range: 0x%08X - 0x%08X (Size: %u bytes / %.2f KB)\r\n", 
           (unsigned int)heap_base, (unsigned int)heap_limit, heap_size, TO_KB(heap_size));
    
    /* Call ARM library stats function */
    extern void __heapstats(void (*)(void *, const char *, ...), void *);
    __heapstats((void (*)(void *, const char *, ...))fprintf, stdout);
#endif

    /* --- Part 2: Task Stack Usage (FreeRTOS) --- */
#if (configUSE_TRACE_FACILITY == 1)
    UBaseType_t uxArraySize = uxTaskGetNumberOfTasks();
    TaskStatus_t *pxTaskStatusArray = pvPortMalloc(uxArraySize * sizeof(TaskStatus_t));

    if (pxTaskStatusArray != NULL)
    {
        uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, NULL);
        printf("\r\n--- FreeRTOS Task Status ---\r\n");
        printf("%-16s %-10s %-10s %-10s\r\n", "Task Name", "State", "Prio", "Stack High Water Mark (bytes)");
        
        for (UBaseType_t x = 0; x < uxArraySize; x++)
        {
            const char *pcState;
            switch (pxTaskStatusArray[x].eCurrentState)
            {
                case eRunning:   pcState = "Running";   break;
                case eReady:     pcState = "Ready";     break;
                case eBlocked:   pcState = "Blocked";   break;
                case eSuspended: pcState = "Suspended"; break;
                case eDeleted:   pcState = "Deleted";   break;
                default:         pcState = "Unknown";   break;
            }

            printf("%-16s %-10s %-10u %-10u\r\n", 
                   pxTaskStatusArray[x].pcTaskName, 
                   pcState, 
                   (unsigned int)pxTaskStatusArray[x].uxCurrentPriority, 
                   (unsigned int)pxTaskStatusArray[x].usStackHighWaterMark * sizeof(StackType_t));
        }
        vPortFree(pxTaskStatusArray);
    }
    else
    {
        printf("\r\nFailed to allocate memory for task stats!\r\n");
    }
#else
    printf("\r\nTask statistics not available (configUSE_TRACE_FACILITY != 1)\r\n");
#endif

    /* --- Part 3: FreeRTOS Run-Time Stats --- */
#if (configGENERATE_RUN_TIME_STATS == 1)
    {
        char *pcRunTimeBuffer = pvPortMalloc(1024);
        if (pcRunTimeBuffer != NULL)
        {
            vTaskGetRunTimeStats(pcRunTimeBuffer);
            printf("\r\n--- FreeRTOS Run-Time Stats ---\r\n");
            printf("%s\r\n", pcRunTimeBuffer);
            vPortFree(pcRunTimeBuffer);
        }
        else
        {
            printf("\r\nFailed to allocate memory for run-time stats!\r\n");
        }
    }
#else
    printf("\r\nRun-time stats not available (configGENERATE_RUN_TIME_STATS != 1)\r\n");
#endif

    printf("\r\n******************************************\r\n");
}

#if ENABLE_MEM_MONITOR_cm33ns
/**
 * @brief Memory monitor task - periodically print heap and task stack usage
 */
void mem_monitor_task(void *pvParameters)
{
    (void)pvParameters;
    /* Wait for system to fully start */
    vTaskDelay(pdMS_TO_TICKS(10000)); 
    for (;;)
    {
        print_heap_usage("Periodic System Health Check");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
#endif /* ENABLE_MEM_MONITOR_cm33ns */

/* [] END OF FILE */
