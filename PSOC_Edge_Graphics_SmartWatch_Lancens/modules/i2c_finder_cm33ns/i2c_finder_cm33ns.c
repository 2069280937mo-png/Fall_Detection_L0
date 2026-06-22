/*******************************************************************************
 * @file        i2c_finder_cm33ns.c
 * @brief       I2C设备查找器模块，用于扫描I2C总线上的设备地址 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-15
 *
 * @details     该模块用于扫描I2C总线上的设备地址，帮助识别连接的I2C设备
 *              基于FreeRTOS的任务架构，可周期性或一次性扫描
 *              专为 CM33-NS 核心定制，只扫描传感器I2C总线 (CYBSP_I2C_CONTROLLER_HW)
 *              用于LSM6DS3TR六轴传感器、MMC5603NJ磁力传感器等设备
 * @note        依赖主项目中已初始化的I2C控制器
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15    liangxiaohu     1.0.0     为 CM33-NS 定制，仅扫描传感器I2C总线
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 * Header Files
 ******************************************************************************/
#include <stdio.h>
#include "i2c_finder_cm33ns.h"
#include "i2c_finder_cm33ns_config.h"
#include "cy_pdl.h"
#include "cy_scb_i2c.h"
#include "cybsp.h"
#include "FreeRTOS.h"
#include "task.h"

// Define debug print macro - only prints when debug is enabled
#if I2C_FINDER_DEBUG_ENABLED_cm33ns
    #define I2C_FINDER_DEBUG_PRINT(...) printf(__VA_ARGS__)
#else
    #define I2C_FINDER_DEBUG_PRINT(...)
#endif

// External declarations to use main project's I2C contexts
extern cy_stc_scb_i2c_context_t disp_sensor_i2c_context; // For sensor I2C (CYBSP_I2C_CONTROLLER_HW)

/*******************************************************************************
* Macros
*******************************************************************************/
#define I2C_SUCCESS                (0UL)
#define I2C_FAILURE                (1UL)
#define TX_WRITE_READ_TIMEOUT      (0UL)
#define SIZE_VALUE_ZERO            (0UL)
#define SIZE_VALUE_ONE             (1UL)
#define BUFFER_INIT_VAL            (0UL)
#define TX_PACKET_SIZE             (6UL)
#define TX_PACKET_INIT_POS         (0UL)
#define I2C_TARGET_GENERIC_ADDRESS (0UL)
#define PACKET_SOP                 (0x01UL)
#define PACKET_EOP                 (0x17UL)

// Static variables for I2C operations
static uint8_t i2c_buffer_cm33ns[TX_PACKET_SIZE] = {BUFFER_INIT_VAL};
static uint8_t size_cm33ns;
static uint8_t *data_cm33ns;

/*******************************************************************************
 * @fn          cy_en_scb_i2c_command_t I2C_Finder_AddressJudge_cm33ns(cy_stc_scb_i2c_context_t *context, CySCB_Type *hw, uint8_t address)
 *******************************************************************************
 * @brief       判断I2C地址是否有设备响应
 * @details     通过向指定地址发送读命令并检查应答信号来判断设备是否存在
 *              如果设备存在则返回ACK，否则返回NAK
 * @param[in]   context  I2C上下文结构体指针，可为NULL（使用主项目上下文）
 * @param[in]   hw       硬件寄存器基地址
 * @param[in]   address  要测试的7位I2C地址
 * @return      CY_SCB_I2C_ACK表示设备存在，CY_SCB_I2C_NAK表示设备不存在
 * @note        该函数依赖主项目中已初始化的I2C控制器
 * @warning     确保I2C总线处于空闲状态后再调用此函数
 * @see         i2c_finder_scan_bus
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
// I2C总线恢复函数 - 用于处理总线被锁死的情况
static void I2C_Finder_RecoverBus(CySCB_Type *hw)
{
    // 目前使用简单的延迟来让总线稳定
    // 在实际应用中，可能需要更复杂的总线恢复机制
    vTaskDelay(pdMS_TO_TICKS(10)); // 短暂延迟让总线稳定
}

cy_en_scb_i2c_command_t I2C_Finder_AddressJudge_cm33ns(cy_stc_scb_i2c_context_t *context,
                                                 CySCB_Type *hw,
                                                 uint8_t address)
{
    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_NAK;
    size_cm33ns = TX_PACKET_SIZE;
    data_cm33ns = &i2c_buffer_cm33ns[TX_PACKET_INIT_POS];
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    address &= 0x7F;

    // Use the provided context, or determine context based on hardware instance
    cy_stc_scb_i2c_context_t *use_context = context;
    if (context == NULL) {
        // Determine context based on hardware instance
        if (hw == CYBSP_I2C_CONTROLLER_HW) {
            use_context = &disp_sensor_i2c_context;
        } else {
            // Unknown hardware instance
            return CY_SCB_I2C_NAK;
        }
    }

    // Small delay to ensure I2C bus is stable before each transaction
    vTaskDelay(pdMS_TO_TICKS(I2C_FINDER_ADDR_DELAY_MS_cm33ns));

    // Debug print if enabled
    I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] About to test address 0x%02X on I2C bus", address);

    // 检查I2C硬件是否处于忙碌状态，如果是，则尝试恢复总线
    if (Cy_SCB_I2C_IsBusBusy(hw) == true)
    {
        I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] I2C bus appears busy, attempting recovery for address 0x%02X", address);
        I2C_Finder_RecoverBus(hw);
    }

    // Retry mechanism to handle transient I2C errors that might cause乱码
    int retry_count = 0;
    bool success = false;

    while(retry_count <= I2C_FINDER_MAX_RETRIES_cm33ns && !success) {
        I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Attempt %d for address 0x%02X", retry_count + 1, address);

        if (use_context->state == CY_SCB_I2C_IDLE)
        {
            I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Sending START for address 0x%02X", address);
            status = Cy_SCB_I2C_MasterSendStart(hw,
                address, CY_SCB_I2C_READ_XFER, I2C_FINDER_TRANSACTION_TIMEOUT_cm33ns,
                use_context);
        }
        else
        {
            I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Sending RESTART for address 0x%02X", address);
            status = Cy_SCB_I2C_MasterSendReStart(hw,
                address, CY_SCB_I2C_READ_XFER, I2C_FINDER_TRANSACTION_TIMEOUT_cm33ns,
                use_context);
        }

        if (CY_SCB_I2C_SUCCESS == status)
        {
            I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Send successful for address 0x%02X", address);
            // Wait briefly for transaction to complete
            vTaskDelay(pdMS_TO_TICKS(2));

            ack = CY_SCB_I2C_ACK;
            success = true;
        }
        else
        {
            I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Send failed (status: 0x%08lX) for address 0x%02X", (unsigned long)status, address);
            ack = CY_SCB_I2C_NAK;
            retry_count++;

            // Brief delay before retry to allow bus to stabilize
            if(retry_count <= I2C_FINDER_MAX_RETRIES_cm33ns) {
                vTaskDelay(pdMS_TO_TICKS(I2C_FINDER_ADDR_DELAY_MS_cm33ns * 2)); // Slightly longer delay on retry
            }
        }
    }

    /* Controller send stop command - with error checking */
    I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Sending STOP for address 0x%02X", address);
    cy_en_scb_i2c_status_t stop_status = Cy_SCB_I2C_MasterSendStop(hw, I2C_FINDER_TRANSACTION_TIMEOUT_cm33ns, use_context);

    I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Stop command result: 0x%08lX for address 0x%02X", (unsigned long)stop_status, address);

    // Wait for stop condition to complete
    vTaskDelay(pdMS_TO_TICKS(I2C_FINDER_ADDR_DELAY_MS_cm33ns));

    I2C_FINDER_DEBUG_PRINT("\r\n[DEBUG] Completed test for address 0x%02X, returning %s", address,
           (ack == CY_SCB_I2C_ACK ? "ACK" : "NAK"));

    return ack;
}


/*******************************************************************************
 * @fn          void I2C_Finder_ScanBus_cm33ns(i2c_finder_bus_t_cm33ns bus_type)
 *******************************************************************************
 * @brief       扫描I2C总线上的连接设备并将结果打印到控制台
 * @details     遍历I2C地址范围(0x00-0x7F)，对每个地址进行设备检测
 *              以表格形式输出扫描结果，标记有响应的设备地址
 *              CM33-NS 专用版：只扫描传感器I2C总线
 * @param[in]   bus_type  要扫描的I2C总线类型
 *                        I2C_FINDER_SENSOR_BUS_cm33ns: 传感器I2C总线 (LSM6DS3TR, MMC5603NJ等)
 * @return      无返回值
 * @note        该函数依赖主项目中已初始化的I2C控制器
 * @warning     确保I2C总线在扫描前已正确初始化
 * @see         i2c_finder_address_judge
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
void I2C_Finder_ScanBus_cm33ns(i2c_finder_bus_t_cm33ns bus_type)
{
    uint8_t addr = 0;
    uint8_t i2c_array_status[0x80] = {0};

    // Small delay to ensure I2C is ready
    vTaskDelay(pdMS_TO_TICKS(50));

    // Note: I2C controllers are already initialized by main project's init_i2c_controller()
    // We just need to perform the scanning using the already-initialized hardware

    if(bus_type == I2C_FINDER_SENSOR_BUS_cm33ns)
    {
        printf("\r\nSENSOR I2C Controller Scan Results (CM33-NS):\r\n");
        printf("   00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F");

        for (addr = 0; addr < 0x80; addr++)
        {
            // Debug print every 16 addresses to track progress
            if ((addr % 16) == 0)
            {
                printf("\r\n%02x:", addr);
            }

            i2c_buffer_cm33ns[TX_PACKET_INIT_POS] = I2C_TARGET_GENERIC_ADDRESS;

            // Debug print for each address being tested (only when debug is enabled)
            I2C_FINDER_DEBUG_PRINT("\r\nTesting address 0x%02X on SENSOR I2C...", addr);

            cy_en_scb_i2c_command_t result = I2C_Finder_AddressJudge_cm33ns(NULL,  // Using main project's initialized context
                                                          CYBSP_I2C_CONTROLLER_HW,  // Sensor/Display I2C
                                                          addr);
            if(CY_SCB_I2C_ACK == result)
            {
                i2c_array_status[addr] = '*';
                I2C_FINDER_DEBUG_PRINT(" ACK");
            }
            else
            {
                i2c_array_status[addr] = '-';
                I2C_FINDER_DEBUG_PRINT(" NAK");
            }

            printf(" %c ", i2c_array_status[addr]);

            // 添加短暂延迟以避免总线过于繁忙
            vTaskDelay(pdMS_TO_TICKS(1));
        }
        printf("\r\nSENSOR I2C Scan Complete (CM33-NS)\r\n");
    }
}

/*******************************************************************************
 * @fn          void I2C_Finder_Task_cm33ns(void *pvParameters)
 *******************************************************************************
 * @brief       I2C查找器FreeRTOS任务 (CM33-NS 专用版)
 * @details     基于配置执行I2C扫描的FreeRTOS任务
 *              可以一次性执行或周期性执行扫描
 *              CM33-NS 专用版：只扫描传感器I2C总线
 * @param[in]   pvParameters  任务参数（未使用）
 * @return      无返回值
 * @note        默认只执行一次扫描，然后删除任务
 * @warning     任务会在单次扫描完成后自动删除自身
 * @par         示例
 * @code
 *              // 创建I2C Finder任务
 *              xTaskCreate(i2c_finder_task, "I2CFinder", 1024, NULL,
 *                         tskIDLE_PRIORITY + 1, NULL);
 * @endcode
 * @see         i2c_finder_scan_bus
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
void I2C_Finder_Task_cm33ns(void *pvParameters)
{
    printf("\r\nStarting I2C Finder Task (CM33-NS)...\r\n");
    vTaskDelay(pdMS_TO_TICKS(5000));//加延时测试，为了让打印延后看看会不会乱码
    // Perform I2C scan - scan sensor bus only (CM33-NS specific)
    I2C_Finder_ScanBus_cm33ns(I2C_FINDER_SENSOR_BUS_cm33ns);

    printf("I2C Finder Task Complete (CM33-NS).\r\n");

    // Delete the task after single execution
    vTaskDelete(NULL);
}

/* [] END OF FILE */