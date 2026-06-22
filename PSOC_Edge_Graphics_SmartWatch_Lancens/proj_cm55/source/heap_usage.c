/*******************************************************************************
 * @file        heap_usage.c
 * @brief       堆内存和任务栈使用统计实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-10
 *
 * @details     实现堆内存使用情况和FreeRTOS任务栈使用情况的统计功能
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

/* FreeRTOS includes */
#include "FreeRTOS.h"
#include "task.h"

/* LVGL includes */
#include "lvgl.h"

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
* 打印堆内存使用情况和FreeRTOS任务栈使用情况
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

    printf("\r\n******************************************\r\n");

    /* --- Part 3: LVGL Memory Usage --- */
    lv_mem_monitor_t lv_mon;
    lv_mem_monitor(&lv_mon);
    
    printf("\r\n--- LVGL Memory Pool ---\r\n");
    printf("Total Size      : %lu bytes (%.2f KB)\r\n", (unsigned long)lv_mon.total_size, TO_KB(lv_mon.total_size));
    printf("Used            : %lu bytes (%.2f KB) [%d%%]\r\n", 
           (unsigned long)(lv_mon.total_size - lv_mon.free_size), 
           TO_KB(lv_mon.total_size - lv_mon.free_size),
           lv_mon.used_pct);
    printf("Free            : %lu bytes (%.2f KB)\r\n", (unsigned long)lv_mon.free_size, TO_KB(lv_mon.free_size));
    printf("Max Free Block  : %lu bytes (%.2f KB)\r\n", (unsigned long)lv_mon.free_biggest_size, TO_KB(lv_mon.free_biggest_size));
    printf("Max Used (Ever) : %lu bytes (%.2f KB)\r\n", (unsigned long)lv_mon.max_used, TO_KB(lv_mon.max_used));
    printf("Fragmentation   : %d%%\r\n", lv_mon.frag_pct);

    /* --- Part 4: FreeRTOS Run-Time Stats --- */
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

/* [] END OF FILE */
