/*******************************************************************************
* File Name        : app_logger.c
*
* Description      : This file provides functions to derive and publish 
*                    application statistics. 
*
* Related Document : See README.md
*
********************************************************************************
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

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "app_logger.h"

#include "cy_pdl.h"
#include "cycfg.h"

/* ARM compiler also defines __GNUC__ */
#if defined (__GNUC__) && !defined(__ARMCC_VERSION)
#include <malloc.h>
#endif /* #if defined (__GNUC__) && !defined(__ARMCC_VERSION) */


/*******************************************************************************
* Macros
*******************************************************************************/
#define TO_KB(size_bytes)  ((float)(size_bytes)/1024)

#if defined(USE_PERFORMANCE_MONITOR)
#define PERF_MON_TIMER_MS       (5000U)
#endif /* USE_PERFORMANCE_MONITOR */


/*******************************************************************************
* Global Variables
*******************************************************************************/
extern uint32_t SystemCoreClock;


/*******************************************************************************
* Function Name: process_error
********************************************************************************
* Summary:
*  This function processes unrecoverable errors such as any component
*  initialization errors etc. In that case the error message gets displayed
*  on the debug terminal when APP_LOG_PRINT_EN is defined. It asserts
*  and halts the processor in the debug state.
*
* Parameters:
*  status: Contains the status.
*  message: Contains the message to be printed on the serial terminal.
*
* Return :
*  void
*
*******************************************************************************/
void process_error(cy_rslt_t status, char *message)
{
    if (status)
    {
        if (CY_RSLT_SUCCESS != status)
        {
#ifdef APP_LOG_PRINT_EN
            if (NULL != message)
            {
                app_log_print("Error: %u, %s\r\n", (unsigned int) status, message);
                while (cy_retarget_io_is_tx_active()) {};
            }
#endif
            /* Disable all interrupts. */
            __disable_irq();

            CY_ASSERT(0);

            while(true);
        }
    }
}


#if defined (__GNUC__) && !defined(__ARMCC_VERSION)
/*******************************************************************************
* Function Name: app_print_mem_information
********************************************************************************
* Summary:
*  Prints memory information.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void app_print_mem_information(void)
{
    extern uint8_t __HeapBase;  /* Symbol exported by the linker. */
    extern uint8_t __HeapLimit; /* Symbol exported by the linker. */
    extern uint8_t __StackTop;
    extern uint8_t __StackLimit;

    struct mallinfo mall_info = mallinfo();

    uint8_t* stack_base = (uint8_t *)&__StackTop;
    uint8_t* stack_limit = (uint8_t *)&__StackLimit;
    uint32_t stack_size = (uint32_t)(stack_limit - stack_base);
    app_log_print("******************** Stack ********************\r\n");
    app_log_print("Stack    -[Addr: %p->%p] [Size: %u bytes/%.2f KB]\r\n\r\n",
                  stack_base, stack_limit, (unsigned int) stack_size, TO_KB(stack_size));


    uint8_t* heap_base = (uint8_t *)&__HeapBase;
    uint8_t* heap_limit = (uint8_t *)&__HeapLimit;
    uint32_t heap_size = (uint32_t)(heap_limit - heap_base);
    app_log_print("******************** Heap Usage ********************\r\n");
    app_log_print("Heap Range    -[Addr: %p->%p] [Size: %u bytes/%.2f KB]\r\n",
                  heap_base, heap_limit, (unsigned int) heap_size, TO_KB(heap_size));
    app_log_print("Heap utilized -[%u bytes/%.2f KB,   Percent: %.2f%%]\r\n",
            mall_info.arena, TO_KB(mall_info.arena), ((float) mall_info.arena * 100u)/heap_size);
    app_log_print("Heap InUse now-[%u bytes/%.2f KB,   Percent: %.2f%%]\r\n\r\n",
            mall_info.uordblks, TO_KB(mall_info.uordblks), ((float) mall_info.uordblks * 100u)/heap_size);
}
#endif /* #if defined (__GNUC__) && !defined(__ARMCC_VERSION) */


/*******************************************************************************
* Function Name: app_print_sys_information
********************************************************************************
* Summary:
*  Print system information such as CPU core number, core clock and memory
*  statistics.
*
* Parameters:
*  core_number - CPU core number 1/2 .
*
* Return:
*  void
*
*******************************************************************************/
void app_print_sys_information(unsigned int core_number)
{
    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    app_log_print("\x1b[2J\x1b[;H");

    app_log_print("CORE %u APP STARTED, SysClk: %u, Pwrmode:0x%lx\r\n",
                  core_number, (unsigned int) SystemCoreClock, CY_CFG_PWR_SYS_IDLE_MODE);

#if defined (__GNUC__) && !defined(__ARMCC_VERSION)
    app_print_mem_information();
#endif /* #if defined (__GNUC__) && !defined(__ARMCC_VERSION) */
}


#if defined(USE_PERFORMANCE_MONITOR)
TimerHandle_t perf_monitor_timer = NULL;
volatile uint32_t frame_count    = 0U;
uint32_t start_time_ms           = 0;

/*******************************************************************************
* Function Name: performance_monitor_callback
********************************************************************************
* Summary:
*  Derive and publish the performance data on debug UART.
*
* Parameters:
*  timer: Not used
*
* Return:
*  void
*
*******************************************************************************/
void performance_monitor_callback(TimerHandle_t timer)
{
    uint32_t current_time_ms = 0;
    uint32_t elapsed_time_ms = 0;
    uint32_t fps          = 0;

    CY_UNUSED_PARAMETER(timer);

    current_time_ms = (xTaskGetTickCount() * portTICK_PERIOD_MS);
    elapsed_time_ms = current_time_ms - start_time_ms;

    /* Calculate FPS */
    fps = (1000 * frame_count) / elapsed_time_ms;
    app_log_print("SCREEN FPS: %u\r\n", (unsigned int) fps);

    /* Reset variables for the next calculation */
    start_time_ms = current_time_ms;
    frame_count = 0;
}


/*******************************************************************************
* Function Name: performance_monitor_init
********************************************************************************
* Summary:
*  Initialize 5 sec timer to publish performance data (Fps).
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void performance_monitor_init(void)
{
    /* Create timer to derive and publish graphics frames per sec data */
    perf_monitor_timer = xTimerCreate("Perf Monitor Timer",
                                      pdMS_TO_TICKS(PERF_MON_TIMER_MS),
                                      pdTRUE, NULL,
                                      performance_monitor_callback);

    CY_ASSERT(NULL != perf_monitor_timer);

    /* Start the fps monitor timer */
    xTimerStart(perf_monitor_timer, 0);

    /* Get the start time */
    start_time_ms = (xTaskGetTickCount() * portTICK_PERIOD_MS);
}


#endif /* USE_PERFORMANCE_MONITOR */


/* [] END OF FILE */
