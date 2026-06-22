/*******************************************************************************
 * @file        ppg_i2c_adapter.c
 * @brief       PPG传感器I2C适配器实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-11-06
 *
 * @details     为PAH831X传感器提供I2C通信接口适配器，使用低级I2C API
 * @note        使用PPG I2C总线与传感器通信，兼容PAH831X驱动接口
 * @note        参考CST820驱动实现，使用Cy_SCB_I2C_MasterSendStart系列低级API
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-06    liangxiaohu     1.0.0     重构I2C通信为低级API实现
 *  2025-11-04    liangxiaohu     0.1.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "ppg_i2c_adapter.h"
#include "cycfg_peripherals.h"
#include "ppg.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "cy_syslib.h"
#include "cy_scb_i2c.h"
#include "log_control.h"
#include <stdarg.h>
#include <stdio.h>
/* 为了使用LOG_PRINT宏 */
#include "pah831x_comm.h"
/*******************************************************************************
 * 宏定义
 ******************************************************************************/

/** PPG传感器I2C通信参数 */
#define PPG_I2C_TIMEOUT_MS                  (1U)      // I2C操作超时时间
#define PPG_I2C_RETRY_COUNT                 (3U)        // I2C重试次数
#define PPG_SENSOR_DEFAULT_ADDR             (0x40U)     // PPG传感器默认I2C地址

/** 包含统一的LOG管控系统 */
#include "log_control.h"

/*******************************************************************************
 * 变量声明
 ******************************************************************************/

/* PPG I2C互斥锁 */
SemaphoreHandle_t s_ppg_i2c_mutex = NULL;

/* PPG I2C上下文变量 - 在 i2c_controller_cm33ns.c 中定义 */
extern cy_stc_scb_i2c_context_t ppg_i2c_context;

/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

uint32_t ppg_sensor_i2c_write(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
uint32_t ppg_sensor_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
#if 0
static pah_ret ppg_i2c_write(uint8_t addr, const uint8_t *data, size_t write_size);
static pah_ret ppg_i2c_read(uint8_t addr, uint8_t *data, size_t read_size);
static void ppg_delay_ms(uint32_t ms);
#endif
/*******************************************************************************
 * 函数定义
 ******************************************************************************/

 #if 1
/*******************************************************************************
 * @fn          static uint32_t ppg_sensor_i2c_write(uint8_t i2c_addr, uint8_t reg,
 *                                  uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
 *******************************************************************************
 * @brief       PPG传感器专用I²C写函数
 * @details     使用低级I²C API向PPG传感器写入数据，实现方式参考CST820驱动
 *              操作序列：START + ADDR/W + reg + DATA + STOP
 * @param[in]   i2c_addr    I²C从设备地址
 * @param[in]   reg         寄存器地址
 * @param[in]   bufp        要写入的数据缓冲区指针
 * @param[in]   size        要写入的数据大小（字节数）
 * @param[in]   timeoutMs   操作超时时间（毫秒）
 * @return      uint32_t    I²C操作状态
 *              - CY_SCB_I2C_SUCCESS: 写入成功
 *              - 其他: I²C通信错误
 * @note        与CST820实现方式一致，使用低级API确保通信可靠性
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/ 
uint32_t ppg_sensor_i2c_write(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    //LOG_PRINT("[PPG-I2C-DEBUG] Starting I2C write - Addr=0x%02X (device=0x40), Reg=0x%02X, Size=%d\r\n", i2c_addr, reg, size);
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    // ST + ADDR/W + reg + DATA + sp
    status = Cy_SCB_I2C_MasterSendStart(PPG_I2C_CONTROLLER_HW,
        PPG_SENSOR_DEFAULT_ADDR, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &ppg_i2c_context);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterSendStart result: 0x%02lX\r\n", status);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        // 写寄存器地址
        status = Cy_SCB_I2C_MasterWriteByte(PPG_I2C_CONTROLLER_HW, reg,
                          timeoutMs, &ppg_i2c_context);
        //LOG_PRINT("[PPG-I2C-DEBUG] MasterWriteByte(reg) result: 0x%02lX\r\n", status);

        // 写数据
        uint16_t original_size = size;
        uint8_t *original_buf = bufp;
        while (size > 0 && CY_SCB_I2C_SUCCESS == status)
        {
            status = Cy_SCB_I2C_MasterWriteByte(PPG_I2C_CONTROLLER_HW, *bufp,
                     timeoutMs, &ppg_i2c_context);
            //LOG_PRINT("[PPG-I2C-DEBUG] MasterWriteByte(data) byte[0x%02X]=0x%02X, result: 0x%02lX\r\n", (uint16_t)(bufp-original_buf), *bufp, status);
            --size;
            ++bufp;
        }
    }

    // 发送STOP
    Cy_SCB_I2C_MasterSendStop(PPG_I2C_CONTROLLER_HW, timeoutMs,
            &ppg_i2c_context);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterSendStop sent\r\n");

    //LOG_PRINT("[PPG-I2C-DEBUG] Completed I2C write, final status: 0x%02lX\r\n", status);
    return status;
}
#endif

#if 1
/*******************************************************************************
 * @fn          static uint32_t ppg_sensor_i2c_read(uint8_t i2c_addr, uint8_t reg,
 *                                  uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
 *******************************************************************************
 * @brief       PPG传感器专用I²C读函数
 * @details     使用低级I²C API从PPG传感器读取数据，实现方式参考CST820驱动
 *              操作序列：START + ADDR/W + reg + RESTART + ADDR/R + DATA + STOP
 * @param[in]   i2c_addr    I²C从设备地址
 * @param[in]   reg         起始寄存器地址
 * @param[out]  bufp        读取数据缓冲区指针
 * @param[in]   size        要读取的数据大小（字节数）
 * @param[in]   timeoutMs   操作超时时间（毫秒）
 * @return      uint32_t    I²C操作状态
 *              - CY_SCB_I2C_SUCCESS: 读取成功
 *              - 其他: I²C通信错误
 * @note        与CST820实现方式一致，使用低级API确保通信可靠性
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/ 
uint32_t ppg_sensor_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    //LOG_PRINT("[PPG-I2C-DEBUG] Starting I2C read - supposed_dev_addr=0x%02X, reg_addr=0x%02X, data_size=%d\r\n", i2c_addr, reg, size);
    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_ACK;
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    if (NULL == bufp || size == 0) {
        LOG_PRINT("PPG-I2C-DEBUG: I2C read parameters error: bufp=%p, size=%d\r\n", bufp, size);
        return CY_SCB_I2C_BAD_PARAM;
    }

    // ST + ADDR/W + reg + restart + ADDR/R + DATA + sp
    status = Cy_SCB_I2C_MasterSendStart(PPG_I2C_CONTROLLER_HW,
        PPG_SENSOR_DEFAULT_ADDR, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &ppg_i2c_context);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterSendStart(WRITE) with device addr 0x%02X, result: 0x%02lX\r\n", PPG_SENSOR_DEFAULT_ADDR, status);

    if (CY_SCB_I2C_SUCCESS != status) {
        LOG_PRINT("PPG-I2C-DEBUG: I2C read - Send START failed: 0x%02lX\r\n", status);
        goto sensor_i2c_error;
    }

    status = Cy_SCB_I2C_MasterWriteByte(PPG_I2C_CONTROLLER_HW, reg,
            timeoutMs, &ppg_i2c_context);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterWriteByte(reg) result: 0x%02lX\r\n", status);

    if (CY_SCB_I2C_SUCCESS != status) {
        LOG_PRINT("PPG-I2C-DEBUG: I2C read - Write register address failed: 0x%02lX\r\n", status);
        goto sensor_i2c_error;
    }

    status = Cy_SCB_I2C_MasterSendReStart(PPG_I2C_CONTROLLER_HW,
        PPG_SENSOR_DEFAULT_ADDR, CY_SCB_I2C_READ_XFER, timeoutMs,
        &ppg_i2c_context);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterSendReStart(READ) with device addr 0x%02X, result: 0x%02lX\r\n", PPG_SENSOR_DEFAULT_ADDR, status);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterSendReStart(READ) result: 0x%02lX\r\n", status);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        uint16_t original_size = size;
        uint8_t *original_bufp = bufp;
        while (size > 0)
        {
            if (1 == size)
            {
                ack = CY_SCB_I2C_NAK;
            }
            status = Cy_SCB_I2C_MasterReadByte(PPG_I2C_CONTROLLER_HW,
                    ack, (uint8_t *)bufp, timeoutMs,
                    &ppg_i2c_context);

            if (CY_SCB_I2C_SUCCESS != status)
            {
                LOG_PRINT("PPG-I2C-DEBUG: I2C read - Read byte failed: 0x%02lX\r\n", status);
                break;
            }
            //LOG_PRINT("[PPG-I2C-DEBUG] Successfully read byte[%d]=0x%02X\r\n", (int)(bufp - original_bufp), *bufp);
            --size;
            ++bufp;
        }
    }

sensor_i2c_error:
    // 发送STOP
    Cy_SCB_I2C_MasterSendStop(PPG_I2C_CONTROLLER_HW, timeoutMs,
                             &ppg_i2c_context);
    //LOG_PRINT("[PPG-I2C-DEBUG] MasterSendStop sent\r\n");

    //LOG_PRINT("[PPG-I2C-DEBUG] Completed I2C read, final status: 0x%02lX\r\n", status);
    return status;
}
#endif

/*******************************************************************************
 * @fn          cy_rslt_t ppg_i2c_adapter_init(void)
 *******************************************************************************
 * @brief       PPG I2C适配器初始化
 * @details     初始化PPG传感器I2C通信适配器
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        创建I2C互斥锁，确保线程安全
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t ppg_i2c_adapter_init(void)
{
    //LOG_INFO("PPG: Initializing PPG I2C adapter");
    cy_rslt_t result = CY_RSLT_SUCCESS;

    /* 如果已经初始化过，直接返回成功，防止重复初始化 */
    if (s_ppg_i2c_mutex != NULL) {
        return CY_RSLT_SUCCESS;
    }

    /* 初始化I2C控制器 */
    result = Cy_SCB_I2C_Init(PPG_I2C_CONTROLLER_HW, &PPG_I2C_CONTROLLER_config, &ppg_i2c_context);
    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

    /* 启用I2C控制器 */
    Cy_SCB_I2C_Enable(PPG_I2C_CONTROLLER_HW);

    // 创建I2C互斥锁
    s_ppg_i2c_mutex = xSemaphoreCreateMutex();
    if (NULL == s_ppg_i2c_mutex)
    {
        LOG_PRINT("PPG: Failed to create I2C mutex");
        result = CY_RSLT_TYPE_ERROR;
        return result;
    }

    LOG_PRINT("PPG: PPG I2C adapter initialized successfully");
    return result;
}
 
/*******************************************************************************
 * @fn          cy_rslt_t ppg_i2c_adapter_deinit(void)
 *******************************************************************************
 * @brief       PPG I2C适配器反初始化
 * @details     释放PPG传感器I2C通信适配器占用的资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t ppg_i2c_adapter_deinit(void)
{
    //LOG_INFO("PPG: Deinitializing PPG I2C adapter");

    // 删除互斥锁
    if (s_ppg_i2c_mutex != NULL)
    {
        vSemaphoreDelete(s_ppg_i2c_mutex);
        s_ppg_i2c_mutex = NULL;
    }

    LOG_PRINT("PPG: PPG I2C adapter deinitialized successfully");
    return CY_RSLT_SUCCESS;
}
#if 0
/*******************************************************************************
 * @fn          pah_plat ppg_create_platform_interface(void)
 *******************************************************************************
 * @brief       创建平台接口
 * @details     创建并返回PAH831X驱动所需的平台接口
 * @return      pah_plat  平台接口结构体
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
pah_plat ppg_create_platform_interface(void)
{
    LOG_DEBUG("PPG-I2C-DEBUG: Creating platform interface\r\n");

    pah_plat plat = {
        .comm = {
            .user_data = NULL,
            .type = PAH_PLAT_COMM_I2C,
            .max_length = 255,
            .write = ppg_i2c_write,
            .read = ppg_i2c_read
        },
        .time = {
            .user_data = NULL,
            .delay_ms = ppg_delay_ms
        },
        .printer = {
            .user_data = NULL,
            .print = ppg_platform_print
        }
    };

    LOG_INFO("PPG-I2C-DEBUG: Platform interface created successfully, write=%p, read=%p\r\n",
           plat.comm.write, plat.comm.read);
    return plat;
}

/*******************************************************************************
 * @fn          static pah_ret ppg_i2c_write(uint8_t addr, const uint8_t *data, size_t write_size)
 *******************************************************************************
 * @brief       PPG I2C写函数
 * @details     使用PPG I2C总线向传感器写入数据，使用低级I2C API
 * @param[in]   addr        I2C器件地址
 * @param[in]   data        要写入的数据
 * @param[in]   write_size  要写入的数据大小
 * @return      pah_ret     PAH_RET_SUCCESS表示成功
 * @note        与CST820驱动使用相同的低级I2C接口实现
 * @note        使用互斥量和临界区保护I2C操作，防止调度和中断干扰
 * @note        添加了时间测量来验证临界区效果
 * @since       v1.0.4
 * @author      liangxiaohu
 * @date        2025-12-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static pah_ret ppg_i2c_write(uint8_t addr, const uint8_t *data, size_t write_size)
{
    LOG_DEBUG("PPG-I2C-DEBUG: Starting I2C write, reg_addr=0x%02X, data_size=%zu\r\n", addr, write_size);
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_BAD_PARAM;

    // 获取互斥锁以确保I2C总线访问的安全性 (防止其他任务同时访问)
    if (s_ppg_i2c_mutex != NULL)
    {
        if (xSemaphoreTake(s_ppg_i2c_mutex, portMAX_DELAY) != pdTRUE)
        {
            LOG_ERROR("PPG: Failed to take I2C mutex for write operation");
            return PAH_RET_PLAT_FAILED;
        }
    }
    else
    {
        LOG_ERROR("PPG: I2C mutex is NULL");
        return PAH_RET_PLAT_FAILED;
    }

    // 进入临界区，禁用中断和任务调度 (确保I2C时序不受干扰)
    taskENTER_CRITICAL();

    // 正确解释参数：addr是寄存器地址，data是要写入的数据，write_size是要写入的字节数
    // 通信序列：START + (器件地址+写) + 寄存器地址 + 数据 + ... + STOP
    LOG_DEBUG("PPG-I2C-DEBUG: Writing %zu bytes to register 0x%02X inside critical section\r\n", write_size, addr);
    status = ppg_sensor_i2c_write(PPG_SENSOR_DEFAULT_ADDR, addr, (uint8_t *)data, write_size, PPG_I2C_TIMEOUT_MS);
    LOG_DEBUG("PPG-I2C-DEBUG: Register write result: 0x%02X (%s)\r\n", status, (status == CY_SCB_I2C_SUCCESS) ? "OK" : "FAIL");

    // 退出临界区，恢复中断和任务调度
    taskEXIT_CRITICAL();

    // 释放互斥锁
    xSemaphoreGive(s_ppg_i2c_mutex);

    LOG_DEBUG("PPG: I2C Write: RegAddr=0x%02X, Size=%zu, Status=0x%02X", addr, write_size, status);

    return (CY_SCB_I2C_SUCCESS == status) ? PAH_RET_SUCCESS : PAH_RET_PLAT_FAILED;
}

/*******************************************************************************
 * @fn          static pah_ret ppg_i2c_read(uint8_t addr, uint8_t *data, size_t read_size)
 *******************************************************************************
 * @brief       PPG I2C读函数
 * @details     使用PPG I2C总线从传感器读取数据，使用低级I2C API
 * @param[in]   addr       I2C器件地址
 * @param[out]  data       读取的数据存储位置
 * @param[in]   read_size  要读取的数据大小
 * @return      pah_ret    PAH_RET_SUCCESS表示成功
 * @note        与CST820驱动使用相同的低级I2C接口实现
 * @note        使用互斥量和临界区保护I2C操作，防止调度和中断干扰
 * @note        添加了时间测量来验证临界区效果
 * @since       v1.0.4
 * @author      liangxiaohu
 * @date        2025-12-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static pah_ret ppg_i2c_read(uint8_t addr, uint8_t *data, size_t read_size)
{
    LOG_DEBUG("PPG-I2C-DEBUG: Starting I2C read, reg_addr=0x%02X, data_size=%zu\r\n", addr, read_size);
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_BAD_PARAM;


    // 获取互斥锁以确保I2C总线访问的安全性 (防止其他任务同时访问)
    if (s_ppg_i2c_mutex != NULL)
    {
        if (xSemaphoreTake(s_ppg_i2c_mutex, portMAX_DELAY) != pdTRUE)
        {
            LOG_ERROR("PPG: Failed to take I2C mutex for read operation");
            return PAH_RET_PLAT_FAILED;
        }
    }
    else
    {
        LOG_ERROR("PPG: I2C mutex is NULL");
        return PAH_RET_PLAT_FAILED;
    }

    // 进入临界区，禁用中断和任务调度 (确保I2C时序不受干扰)
    taskENTER_CRITICAL();

    // 正确解释参数：addr是寄存器地址，data是用于存储读取数据的缓冲区，read_size是要读取的字节数
    // 通信序列：START + (器件地址+写) + 寄存器地址 + RESTART + (器件地址+读) + 数据 + ... + STOP
    LOG_DEBUG("PPG-I2C-DEBUG: Reading %zu bytes from register 0x%02X inside critical section\r\n", read_size, addr);
    status = ppg_sensor_i2c_read(PPG_SENSOR_DEFAULT_ADDR, addr, data, read_size, PPG_I2C_TIMEOUT_MS);
    LOG_DEBUG("PPG-I2C-DEBUG: I2C read result: 0x%02X (%s)\r\n", status, (status == CY_SCB_I2C_SUCCESS) ? "OK" : "FAIL");

    // 退出临界区，恢复中断和任务调度
    taskEXIT_CRITICAL();

    // 释放互斥锁
    xSemaphoreGive(s_ppg_i2c_mutex);

    LOG_DEBUG("PPG: I2C Read: RegAddr=0x%02X, Size=%zu, Status=0x%02X", addr, read_size, status);

    return (CY_SCB_I2C_SUCCESS == status) ? PAH_RET_SUCCESS : PAH_RET_PLAT_FAILED;
}

/*******************************************************************************
 * @fn          static void ppg_delay_ms(uint32_t ms)
 *******************************************************************************
 * @brief       PPG延时函数
 * @details     提供毫秒级延时功能
 * @param[in]   ms  要延时的毫秒数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void ppg_delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/*******************************************************************************
 * @fn          void ppg_platform_print(const struct pah_plat_printer *printer, int32_t fileline, 
 *                                      const char *funcname, const char *filename, const char *format, ...)
 *******************************************************************************
 * @brief       PPG平台打印函数
 * @details     打印调试信息
 * @param[in]   printer     打印机结构指针
 * @param[in]   fileline    文件行号
 * @param[in]   funcname    函数名
 * @param[in]   filename    文件名
 * @param[in]   format      格式字符串
 * @param[in]   ...         可变参数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ppg_platform_print(const struct pah_plat_printer *printer, int32_t fileline,
                        const char *funcname, const char *filename, const char *format, ...)
{
    (void)printer;  // 避免未使用参数警告
    (void)fileline;
    (void)funcname;
    (void)filename;

    // 屏蔽无用的驱动打印输出
    
    va_list args;
    va_start(args, format);

    LOG_DEBUG("PPG-PRINTER: ");
    vprintf(format, args);

    va_end(args);
    
}

#endif
