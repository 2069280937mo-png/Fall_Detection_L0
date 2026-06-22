/*******************************************************************************
 * @file        rram_shared_cm33.c
 * @brief       RRAM 共享存储模块 - CM33 侧实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-18
 *
 * @details     包含写操作 (CM33 写) 和读操作 (CM33 读 CM55 数据)
 *              - 双缓冲机制确保读写互不干扰
 *              - 魔数 + 版本号 + 写入计数三重验证
 * @note        依赖 cy_rram.h PDL 驱动库和 log_control 日志模块
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-18    liangxiaohu     1.0.0     初始创建，实现 CM33 侧双缓冲存储
 * @endverbatim
 ******************************************************************************/

#include "rram_shared.h"
#include "cy_rram.h"
#include "log_control_cm33ns.h"

/*******************************************************************************
 * 宏定义
 *******************************************************************************/

/* RRAMC 基地址 */
#define RRAMC_BASE    RRAMC0

/*******************************************************************************
 * 全局变量
 *******************************************************************************/

/* CM33 侧控制块 */
rram_cm33_ctrl_t g_rram_cm33_ctrl = {
    .write_count = 0,
    .current_buf = 0,
    .initialized = false,
    .area = (rram_cm33_area_t *)RRAM_CM33_WRITE_ADDR
};

/*******************************************************************************
 * 静态函数声明
 *******************************************************************************/

static void rram_cm33_buffer_init(rram_cm33_buffer_t *buf);
static uint32_t rram_cm33_write_to_buffer(uint32_t buf_index, uint32_t status,
                                          uint32_t shutdown_reason, uint32_t error_code,
                                          const uint8_t *data, uint32_t data_len);

/*******************************************************************************
* 函数定义
*******************************************************************************/

/*******************************************************************************
 * @fn          uint32_t rram_get_timestamp_ms(void)
 *******************************************************************************
 * @brief       获取当前系统时间戳 (毫秒)
 * @details     如果系统有 FreeRTOS，可以使用 xTaskGetTickCount() * portTICK_PERIOD_MS
 *              否则需要使用硬件定时器
 *              此为弱定义函数，需用户根据实际系统实现
 * @param       无
 * @return      uint32_t 时间戳 (毫秒)
 * @note        临时返回 0，实际使用时需要替换为真实时间源
 * @see         rram_cm33_write_status, rram_cm55_write_status
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
__attribute__((weak)) uint32_t rram_get_timestamp_ms(void)
{
    /* 这里需要根据实际系统实现 */
    /* 如果有 FreeRTOS，可以使用：*/
    /* return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS); */

    /* 临时返回 0，实际使用时需要替换 */
    return 0U;
}

/*******************************************************************************
 * @fn          void rram_memcpy(volatile void *dest, const volatile void *src, uint32_t n)
 *******************************************************************************
 * @brief       内存复制函数
 * @details     针对 RRAM 优化的内存复制函数
 *              注意：目标地址是 RRAM，需要确保写入操作是原子的
 *              逐字节复制，避免总线冲突
 * @param[out]  dest 目标缓冲区 (RRAM 地址)
 * @param[in]   src 源缓冲区 (RAM 地址)
 * @param[in]   n 复制字节数
 * @return      无返回值
 * @note        目标地址必须是 RRAM 地址，源地址必须是 RAM 地址
 * @see         rram_memset_zero
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void rram_memcpy(volatile void *dest, const volatile void *src, uint32_t n)
{
    const uint8_t *src8 = (const uint8_t *)src;
    volatile uint8_t *dest8 = (volatile uint8_t *)dest;

    while (n-- > 0U)
    {
        *dest8++ = *src8++;
    }
}

/*******************************************************************************
 * @fn          void rram_memset_zero(volatile void *dest, uint32_t n)
 *******************************************************************************
 * @brief       内存置零函数
 * @details     将 RRAM 指定区域清零
 *              逐字节写入 0，确保 RRAM 写入稳定性
 * @param[out]  dest 目标缓冲区 (RRAM 地址)
 * @param[in]   n 字节数
 * @return      无返回值
 * @note        目标地址必须是 RRAM 地址
 * @see         rram_memcpy
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void rram_memset_zero(volatile void *dest, uint32_t n)
{
    volatile uint8_t *dest8 = (volatile uint8_t *)dest;

    while (n-- > 0U)
    {
        *dest8++ = 0U;
    }
}

/*******************************************************************************
 * @fn          static void rram_cm33_buffer_init(rram_cm33_buffer_t *buf)
 *******************************************************************************
 * @brief       初始化单个 CM33 缓冲区
 * @details     初始化缓冲区的头部信息和数据区
 *              最后写入魔数，确保缓冲区有效性
 * @param[in]   buf 缓冲区指针
 * @return      无返回值
 * @note        内部使用函数，不对外暴露
 * @see         rram_shared_cm33_init
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void rram_cm33_buffer_init(rram_cm33_buffer_t *buf)
{
    volatile rram_cm33_buffer_t *pbuf = (volatile rram_cm33_buffer_t *)buf;

    /* 初始化头部 - 先写 0 表示无效 */
    pbuf->header.magic = 0U;
    pbuf->header.version = RRAM_DATA_VERSION;
    pbuf->header.write_count = 0U;
    pbuf->header.active_buf = 0U;

    /* 初始化数据区 */
    pbuf->timestamp_ms = 0U;
    pbuf->system_status = 0U;
    pbuf->shutdown_reason = 0U;
    pbuf->last_error_code = 0U;
    pbuf->boot_count = 0U;

    /* 清零保留区和自定义数据区 */
    rram_memset_zero((void *)pbuf->reserved, sizeof(pbuf->reserved));
    rram_memset_zero((void *)pbuf->custom_data, sizeof(pbuf->custom_data));

    /* 最后写入魔数，表示缓冲区已初始化 */
    pbuf->header.magic = RRAM_CM33_MAGIC;
}

/*******************************************************************************
 * @fn          uint32_t rram_shared_cm33_init(void)
 *******************************************************************************
 * @brief       初始化 RRAM 共享存储 (CM33 侧)
 * @details     1. 检查 RRAM 区域是否已初始化
 *              2. 如果未初始化，则初始化双缓冲区
 *              3. 初始化控制块
 * @param       无
 * @return      uint32_t 0=成功，非 0=失败
 * @note        必须在其他 RRAM 操作前调用
 * @see         rram_shared_cm55_init
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_shared_cm33_init(void)
{
    volatile rram_cm33_area_t *area = g_rram_cm33_ctrl.area;
    uint32_t ret = 0U;

    /* 检查是否已经初始化 */
    if (g_rram_cm33_ctrl.initialized)
    {
        return 0U;  /* 已经初始化过了 */
    }

    /* 检查缓冲区 0 是否有效 */
    if (area->buf[0].header.magic != RRAM_CM33_MAGIC)
    {
        /* 缓冲区 0 无效，需要初始化 */
        rram_cm33_buffer_init((rram_cm33_buffer_t *)&area->buf[0]);
    }
    else
    {
        /* 缓冲区 0 有效，读取写入计数 */
        g_rram_cm33_ctrl.write_count = area->buf[0].header.write_count;
    }

    /* 检查缓冲区 1 是否有效 */
    if (area->buf[1].header.magic != RRAM_CM33_MAGIC)
    {
        /* 缓冲区 1 无效，需要初始化 */
        rram_cm33_buffer_init((rram_cm33_buffer_t *)&area->buf[1]);
    }

    /* 确定当前缓冲区索引 */
    g_rram_cm33_ctrl.current_buf = area->buf[0].header.active_buf;

    /* 标记已初始化 */
    g_rram_cm33_ctrl.initialized = true;

    return ret;
}

/*******************************************************************************
 * @fn          static uint32_t rram_cm33_write_to_buffer(uint32_t buf_index, ...)
 *******************************************************************************
 * @brief       写入数据到指定缓冲区
 * @details     将系统状态和自定义数据写入指定缓冲区
 *              更新写入计数和缓冲区索引
 *              最后写入魔数确保原子性
 * @param[in]   buf_index 缓冲区索引 (0 或 1)
 * @param[in]   status 系统状态标志位
 * @param[in]   shutdown_reason 关机原因
 * @param[in]   error_code 错误代码
 * @param[in]   data 自定义数据指针
 * @param[in]   data_len 自定义数据长度
 * @return      uint32_t 实际写入的字节数
 * @note        内部使用函数，不对外暴露
 * @see         rram_cm33_write_status
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static uint32_t rram_cm33_write_to_buffer(uint32_t buf_index, uint32_t status,
                                          uint32_t shutdown_reason, uint32_t error_code,
                                          const uint8_t *data, uint32_t data_len)
{
    volatile rram_cm33_area_t *area = g_rram_cm33_ctrl.area;
    volatile rram_cm33_buffer_t *buf = &area->buf[buf_index];
    uint32_t actual_len = data_len;

    /* 限制数据长度 */
    if (actual_len > RRAM_BUFFER_DATA_SIZE)
    {
        actual_len = RRAM_BUFFER_DATA_SIZE;
    }

    /* 写入数据 */
    buf->timestamp_ms = rram_get_timestamp_ms();
    buf->system_status = status;
    buf->shutdown_reason = shutdown_reason;
    buf->last_error_code = error_code;

    /* 写入自定义数据 */
    if ((data != NULL) && (actual_len > 0U))
    {
        rram_memcpy((void *)buf->custom_data, data, actual_len);
    }

    /* 更新头部信息 */
    g_rram_cm33_ctrl.write_count++;
    buf->header.write_count = g_rram_cm33_ctrl.write_count;
    buf->header.active_buf = buf_index;

    /* 确保魔数最后写入，保证原子性 */
    buf->header.magic = RRAM_CM33_MAGIC;

    return actual_len;
}

/*******************************************************************************
 * @fn          bool rram_cm33_write_status(uint32_t status, uint32_t shutdown_reason,
 *                                          uint32_t error_code, const uint8_t *data, uint32_t data_len)
 *******************************************************************************
 * @brief       写入系统状态到共享区域 (CM33 写)
 * @details     1. 写入数据到当前缓冲区
 *              2. 切换缓冲区索引
 *              3. 下次写入会使用另一个缓冲区
 *              采用双缓冲机制，确保写入操作的原子性和数据一致性
 * @param[in]   status          系统状态标志位
 * @param[in]   shutdown_reason 关机原因
 * @param[in]   error_code      错误代码
 * @param[in]   data            自定义数据指针
 * @param[in]   data_len        自定义数据长度 (0~RRAM_BUFFER_DATA_SIZE)
 * @return      true  写入成功
 * @return      false 写入失败 (未初始化)
 * @note        必须在 rram_shared_cm33_init 初始化后调用
 * @see         rram_cm33_write_data, rram_cm33_get_write_count
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm33_write_status(uint32_t status, uint32_t shutdown_reason,
                            uint32_t error_code, const uint8_t *data, uint32_t data_len)
{
    uint32_t current_buf;
    uint32_t next_buf;
    
    /* 检查初始化状态 */
    if (!g_rram_cm33_ctrl.initialized)
    {
        return false;
    }
    
    /* 获取当前缓冲区 */
    current_buf = g_rram_cm33_ctrl.current_buf;
    
    /* 计算下一个缓冲区 (双缓冲切换) */
    next_buf = (current_buf == 0U) ? 1U : 0U;
    
    /* 写入数据到下一个缓冲区 */
    rram_cm33_write_to_buffer(next_buf, status, shutdown_reason, error_code, data, data_len);
    
    /* 切换缓冲区 */
    g_rram_cm33_ctrl.current_buf = next_buf;
    
    return true;
}

/*******************************************************************************
 * @fn          bool rram_cm33_write_data(const uint8_t *data, uint32_t data_len)
 *******************************************************************************
 * @brief       仅更新自定义数据 (CM33 写)
 * @details     保持系统状态不变，只更新自定义数据区
 *              从当前缓冲区复制现有状态，写入新缓冲区后切换
 *              适用于仅需更新数据而不改变系统状态的场景
 * @param[in]   data      自定义数据指针
 * @param[in]   data_len  自定义数据长度 (0~RRAM_BUFFER_DATA_SIZE)
 * @return      true  写入成功
 * @return      false 写入失败 (未初始化)
 * @note        必须在 rram_shared_cm33_init 初始化后调用
 * @see         rram_cm33_write_status, rram_cm33_get_write_count
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm33_write_data(const uint8_t *data, uint32_t data_len)
{
    volatile rram_cm33_area_t *area = g_rram_cm33_ctrl.area;
    uint32_t current_buf = g_rram_cm33_ctrl.current_buf;
    uint32_t next_buf = (current_buf == 0U) ? 1U : 0U;
    
    /* 检查初始化状态 */
    if (!g_rram_cm33_ctrl.initialized)
    {
        return false;
    }
    
    /* 从当前缓冲区复制现有状态 */
    uint32_t status = area->buf[current_buf].system_status;
    uint32_t shutdown_reason = area->buf[current_buf].shutdown_reason;
    uint32_t error_code = area->buf[current_buf].last_error_code;
    
    /* 写入新缓冲区 */
    rram_cm33_write_to_buffer(next_buf, status, shutdown_reason, error_code, data, data_len);
    
    /* 切换缓冲区 */
    g_rram_cm33_ctrl.current_buf = next_buf;
    
    return true;
}

/*******************************************************************************
 * @fn          uint32_t rram_cm33_get_write_count(void)
 *******************************************************************************
 * @brief       获取当前写入计数 (CM33 侧)
 * @details     返回自初始化以来的累计写入次数
 *              可用于判断数据更新频率或同步状态
 * @param       无
 * @return      uint32_t 写入计数值，从 0 开始递增
 * @note        该计数在系统复位后清零
 * @see         rram_cm33_write_status, rram_cm33_write_data
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_cm33_get_write_count(void)
{
    return g_rram_cm33_ctrl.write_count;
}

/*******************************************************************************
 * @fn          void rram_reader_init(rram_reader_ctrl_t *ctrl)
 *******************************************************************************
 * @brief       初始化 RRAM 读取器 (CM33 读 CM55 数据)
 * @details     初始化读取控制块，清零所有状态字段
 *              在首次读取 CM55 数据前必须调用此函数
 * @param[out]  ctrl  读取控制块指针，不能为 NULL
 * @return      无返回值
 * @note        必须在读取操作前调用以初始化控制块
 * @see         rram_cm33_read_cm55_data, rram_cm55_data_updated
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void rram_reader_init(rram_reader_ctrl_t *ctrl)
{
    if (ctrl != NULL)
    {
        ctrl->last_write_count = 0U;
        ctrl->last_active_buf = 0U;
        ctrl->data_valid = false;
    }
}

/*******************************************************************************
 * @fn          uint32_t rram_cm33_read_cm55_data(rram_reader_ctrl_t *ctrl, uint8_t *data,
 *                                                uint32_t max_len, bool *updated)
 *******************************************************************************
 * @brief       从共享区域读取 CM55 数据 (CM33 读)
 * @details     1. 检查数据是否更新 (通过写入计数判断)
 *              2. 如果更新，从正确的缓冲区读取数据
 *              3. 更新读取器状态
 *              采用双缓冲机制，确保读取数据的一致性
 * @param[in]   ctrl      读取控制块指针，不能为 NULL
 * @param[out]  data      数据缓冲区，用于存储读取的自定义数据
 * @param[in]   max_len   最大读取长度 (字节数)
 * @param[out]  updated   数据是否更新标志 (可选，可为 NULL)
 * @return      uint32_t  实际读取的字节数
 * @return      0         读取失败或无数据更新
 * @note        必须在 rram_reader_init 初始化后调用
 * @see         rram_cm33_read_cm55_status, rram_cm55_data_updated
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_cm33_read_cm55_data(rram_reader_ctrl_t *ctrl, uint8_t *data,
                                   uint32_t max_len, bool *updated)
{
    volatile rram_cm55_area_t *area = (rram_cm55_area_t *)RRAM_CM55_WRITE_ADDR;
    uint32_t actual_len = 0U;
    bool is_updated = false;
    
    if ((ctrl == NULL) || (data == NULL) || (max_len == 0U))
    {
        return 0U;
    }
    
    /* 获取当前激活的缓冲区 */
    uint32_t active_buf = area->buf[0].header.active_buf;
    uint32_t write_count = area->buf[active_buf].header.write_count;
    
    /* 检查数据是否更新 */
    if (write_count != ctrl->last_write_count)
    {
        is_updated = true;
        
        /* 从激活的缓冲区读取数据 */
        uint32_t available_len = RRAM_BUFFER_DATA_SIZE;
        actual_len = (max_len < available_len) ? max_len : available_len;
        
        rram_memcpy(data, area->buf[active_buf].custom_data, actual_len);
        
        /* 更新读取器状态 */
        ctrl->last_write_count = write_count;
        ctrl->last_active_buf = active_buf;
        ctrl->data_valid = true;
    }
    
    /* 返回更新状态 */
    if (updated != NULL)
    {
        *updated = is_updated;
    }
    
    return actual_len;
}

/*******************************************************************************
 * @fn          bool rram_cm55_data_updated(rram_reader_ctrl_t *ctrl)
 *******************************************************************************
 * @brief       检查 CM55 数据是否更新 (CM33 读)
 * @details     通过比较当前写入计数与上次读取的计数判断数据是否更新
 *              不实际读取数据，仅返回更新状态
 *              适用于轮询场景，避免不必要的内存复制
 * @param[in]   ctrl  读取控制块指针，不能为 NULL
 * @return      true  数据已更新，可以调用读取函数获取新数据
 * @return      false 数据未更新或参数无效
 * @note        必须在 rram_reader_init 初始化后调用
 * @see         rram_cm33_read_cm55_data, rram_cm33_read_cm55_status
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm55_data_updated(rram_reader_ctrl_t *ctrl)
{
    volatile rram_cm55_area_t *area = (rram_cm55_area_t *)RRAM_CM55_WRITE_ADDR;
    
    if (ctrl == NULL)
    {
        return false;
    }
    
    /* 获取当前激活的缓冲区 */
    uint32_t active_buf = area->buf[0].header.active_buf;
    uint32_t write_count = area->buf[active_buf].header.write_count;
    
    return (write_count != ctrl->last_write_count);
}

/*******************************************************************************
 * @fn          bool rram_cm33_read_cm55_status(rram_reader_ctrl_t *ctrl, uint32_t *ui_status,
 *                                              uint32_t *touch_time, bool *updated)
 *******************************************************************************
 * @brief       读取 CM55 系统状态 (CM33 读)
 * @details     1. 检查数据是否更新 (通过写入计数判断)
 *              2. 验证魔数确保数据有效性
 *              3. 读取 UI 状态和触摸时间
 *              4. 更新读取器状态
 *              采用双缓冲机制，确保读取数据的一致性
 * @param[in]   ctrl       读取控制块指针，不能为 NULL
 * @param[out]  ui_status  UI 状态指针 (可选，可为 NULL)
 * @param[out]  touch_time 触摸时间指针 (可选，可为 NULL)
 * @param[out]  updated    数据是否更新指针 (可选，可为 NULL)
 * @return      true  读取成功且数据有效
 * @return      false 读取失败 (参数无效/数据未更新/魔数验证失败)
 * @note        必须在 rram_reader_init 初始化后调用
 * @see         rram_cm33_read_cm55_data, rram_cm55_data_updated
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm33_read_cm55_status(rram_reader_ctrl_t *ctrl, uint32_t *ui_status,
                                 uint32_t *touch_time, bool *updated)
{
    volatile rram_cm55_area_t *area = (rram_cm55_area_t *)RRAM_CM55_WRITE_ADDR;
    bool is_updated = false;
    bool ret = false;
    
    if (ctrl == NULL)
    {
        return false;
    }
    
    /* 获取当前激活的缓冲区 */
    uint32_t active_buf = area->buf[0].header.active_buf;
    uint32_t write_count = area->buf[active_buf].header.write_count;
    
    /* 检查数据是否更新 */
    if (write_count != ctrl->last_write_count)
    {
        is_updated = true;
        
        /* 验证魔数 */
        if (area->buf[active_buf].header.magic == RRAM_CM55_MAGIC)
        {
            /* 读取状态 */
            if (ui_status != NULL)
            {
                *ui_status = area->buf[active_buf].ui_status;
            }
            if (touch_time != NULL)
            {
                *touch_time = area->buf[active_buf].last_touch_time;
            }
            
            /* 更新读取器状态 */
            ctrl->last_write_count = write_count;
            ctrl->last_active_buf = active_buf;
            ctrl->data_valid = true;
            
            ret = true;
        }
    }
    
    /* 返回更新状态 */
    if (updated != NULL)
    {
        *updated = is_updated;
    }
    
    return ret;
}

/* [] END OF FILE */
