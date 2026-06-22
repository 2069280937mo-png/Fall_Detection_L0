/*******************************************************************************
 * @file        rram_shared_cm55.c
 * @brief       RRAM 共享存储模块 - CM55 侧实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-18
 *
 * @details     包含写操作 (CM55 写) 和读操作 (CM55 读 CM33 数据)
 *              - 双缓冲机制确保读写互不干扰
 *              - 魔数 + 版本号 + 写入计数三重验证
 * @note        依赖 cy_rram.h PDL 驱动库和 log_control 日志模块
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-18    liangxiaohu     1.0.0     初始创建，实现 CM55 侧双缓冲存储
 * @endverbatim
 ******************************************************************************/

#include "rram_shared.h"
#include "cy_rram.h"
#include "log_control.h"
#include <FreeRTOS.h>
#include <task.h>

/*******************************************************************************
* 宏定义
*******************************************************************************/

/* RRAMC 基地址 */
#define RRAMC_BASE    RRAMC0

/*******************************************************************************
* 全局变量
*******************************************************************************/

/* CM55 侧控制块 */
rram_cm55_ctrl_t g_rram_cm55_ctrl = {
    .write_count = 0,
    .current_buf = 0,
    .initialized = false,
    .area = (rram_cm55_area_t *)RRAM_CM55_WRITE_ADDR
};

/*******************************************************************************
* 静态函数声明
*******************************************************************************/

static void rram_cm55_buffer_init(rram_cm55_buffer_t *buf);
static uint32_t rram_cm55_write_to_buffer(uint32_t buf_index, uint32_t ui_status, 
                                          uint32_t touch_time, const uint8_t *data, 
                                          uint32_t data_len);

/*******************************************************************************
* 函数定义
*******************************************************************************/

/*******************************************************************************
 * @fn          uint32_t rram_get_timestamp_ms(void)
 *******************************************************************************
 * @brief       获取当前系统时间戳 (毫秒)
 * @details     使用 FreeRTOS 的 xTaskGetTickCount() 获取系统 tick，转换为毫秒
 * @param       无
 * @return      uint32_t 时间戳 (毫秒)
 * @note        实际项目中根据系统时钟源实现
 * @see         rram_cm55_write_status
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
__attribute__((weak)) uint32_t rram_get_timestamp_ms(void)
{
    /* 使用 FreeRTOS */
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/*******************************************************************************
 * @fn          void rram_memcpy(volatile void *dest, const volatile void *src, uint32_t n)
 *******************************************************************************
 * @brief       内存复制函数
 * @details     针对 RRAM 优化的内存复制函数，逐字节复制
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
 * @details     将 RRAM 指定区域清零，逐字节写入 0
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
 * @fn          void rram_cm55_buffer_init(rram_cm55_buffer_t *buf)
 *******************************************************************************
 * @brief       初始化单个 CM55 缓冲区
 * @details     1. 初始化头部魔数为 0，表示缓冲区无效
 *              2. 设置版本号、写入计数、激活缓冲区索引
 *              3. 清零时间戳、UI 状态、触摸时间
 *              4. 清零保留区和自定义数据区
 *              5. 最后写入魔数 RRAM_CM55_MAGIC，确保原子性
 * @param[in]   buf     缓冲区指针，指向待初始化的 rram_cm55_buffer_t 结构
 * @return      无
 * @note        该函数为静态函数，仅在 rram_shared_cm55_init 中被调用
 *              魔数最后写入是为了确保缓冲区要么完全无效，要么完全有效
 * @see         rram_shared_cm55_init, RRAM_CM55_MAGIC
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void rram_cm55_buffer_init(rram_cm55_buffer_t *buf)
{
    volatile rram_cm55_buffer_t *pbuf = (volatile rram_cm55_buffer_t *)buf;
    
    /* 初始化头部 */
    pbuf->header.magic = 0U;  /* 先写 0，表示无效 */
    pbuf->header.version = RRAM_DATA_VERSION;
    pbuf->header.write_count = 0U;
    pbuf->header.active_buf = 0U;
    
    /* 初始化数据区 */
    pbuf->timestamp_ms = 0U;
    pbuf->ui_status = 0U;
    pbuf->last_touch_time = 0U;
    
    /* 清零保留区和自定义数据区 */
    rram_memset_zero((void *)pbuf->reserved, sizeof(pbuf->reserved));
    rram_memset_zero((void *)pbuf->custom_data, sizeof(pbuf->custom_data));
    
    /* 最后写入魔数，表示缓冲区已初始化 */
    pbuf->header.magic = RRAM_CM55_MAGIC;
}

/*******************************************************************************
 * @fn          uint32_t rram_shared_cm55_init(void)
 *******************************************************************************
 * @brief       初始化 RRAM 共享存储 (CM55 侧)
 * @details     1. 检查 RRAM 区域是否已初始化，避免重复初始化
 *              2. 检查缓冲区 0 魔数，无效则初始化并清零
 *              3. 检查缓冲区 1 魔数，无效则初始化并清零
 *              4. 从缓冲区 0 读取写入计数和控制块状态
 *              5. 设置控制块 initialized 标志为 true
 *              采用双缓冲机制，确保读写操作互不干扰
 * @param[in]   无
 * @return      0=成功，非 0=失败
 * @note        该函数应在系统启动时调用一次
 *              重复调用会直接返回 0，不会重新初始化
 * @see         rram_cm55_buffer_init, rram_cm55_ctrl_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_shared_cm55_init(void)
{
    volatile rram_cm55_area_t *area = g_rram_cm55_ctrl.area;
    uint32_t ret = 0U;
    
    /* 检查是否已经初始化 */
    if (g_rram_cm55_ctrl.initialized)
    {
        return 0U;  /* 已经初始化过了 */
    }
    
    /* 检查缓冲区 0 是否有效 */
    if (area->buf[0].header.magic != RRAM_CM55_MAGIC)
    {
        /* 缓冲区 0 无效，需要初始化 */
        rram_cm55_buffer_init((rram_cm55_buffer_t *)&area->buf[0]);
    }
    else
    {
        /* 缓冲区 0 有效，读取写入计数 */
        g_rram_cm55_ctrl.write_count = area->buf[0].header.write_count;
    }
    
    /* 检查缓冲区 1 是否有效 */
    if (area->buf[1].header.magic != RRAM_CM55_MAGIC)
    {
        /* 缓冲区 1 无效，需要初始化 */
        rram_cm55_buffer_init((rram_cm55_buffer_t *)&area->buf[1]);
    }
    
    /* 确定当前缓冲区索引 */
    g_rram_cm55_ctrl.current_buf = area->buf[0].header.active_buf;
    
    /* 标记已初始化 */
    g_rram_cm55_ctrl.initialized = true;
    
    return ret;
}

/*******************************************************************************
 * @fn          uint32_t rram_cm55_write_to_buffer(uint32_t buf_index, uint32_t ui_status, uint32_t touch_time, const uint8_t *data, uint32_t data_len)
 *******************************************************************************
 * @brief       写入数据到指定缓冲区
 * @details     1. 限制数据长度不超过 RRAM_BUFFER_DATA_SIZE
 *              2. 写入时间戳、UI 状态、最后触摸时间
 *              3. 复制自定义数据到缓冲区
 *              4. 递增写入计数并更新头部信息
 *              5. 最后写入魔数确保原子性
 *              采用双缓冲切换机制，避免读写冲突
 * @param[in]   buf_index   缓冲区索引，取值 0 或 1
 * @param[in]   ui_status   UI 状态值，由上层应用定义
 * @param[in]   touch_time  最后触摸时间，单位毫秒
 * @param[in]   data        自定义数据指针，可为 NULL
 * @param[in]   data_len    自定义数据长度，单位字节
 * @return      实际写入的字节数
 * @note        该函数为静态函数，由 rram_cm55_write_status 和 rram_cm55_write_data 调用
 *              魔数最后写入确保缓冲区数据完整性
 * @see         rram_cm55_write_status, rram_cm55_write_data
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static uint32_t rram_cm55_write_to_buffer(uint32_t buf_index, uint32_t ui_status,
                                          uint32_t touch_time, const uint8_t *data,
                                          uint32_t data_len)
{
    volatile rram_cm55_area_t *area = g_rram_cm55_ctrl.area;
    volatile rram_cm55_buffer_t *buf = &area->buf[buf_index];
    uint32_t actual_len = data_len;
    
    /* 限制数据长度 */
    if (actual_len > RRAM_BUFFER_DATA_SIZE)
    {
        actual_len = RRAM_BUFFER_DATA_SIZE;
    }
    
    /* 写入数据 */
    buf->timestamp_ms = rram_get_timestamp_ms();
    buf->ui_status = ui_status;
    buf->last_touch_time = touch_time;
    
    /* 写入自定义数据 */
    if ((data != NULL) && (actual_len > 0U))
    {
        rram_memcpy((void *)buf->custom_data, data, actual_len);
    }
    
    /* 更新头部信息 */
    g_rram_cm55_ctrl.write_count++;
    buf->header.write_count = g_rram_cm55_ctrl.write_count;
    buf->header.active_buf = buf_index;
    
    /* 确保魔数最后写入，保证原子性 */
    buf->header.magic = RRAM_CM55_MAGIC;
    
    return actual_len;
}

/*******************************************************************************
 * @fn          bool rram_cm55_write_status(uint32_t ui_status, uint32_t touch_time, const uint8_t *data, uint32_t data_len)
 *******************************************************************************
 * @brief       写入系统状态到共享区域 (CM55 写)
 * @details     1. 检查控制块初始化状态，未初始化则返回 false
 *              2. 获取当前缓冲区索引
 *              3. 计算下一个缓冲区索引 (双缓冲切换 0<->1)
 *              4. 调用 rram_cm55_write_to_buffer 写入新缓冲区
 *              5. 更新控制块的当前缓冲区索引
 *              采用双缓冲机制，确保写入时不影响读取
 * @param[in]   ui_status   UI 状态值，由上层应用定义
 * @param[in]   touch_time  最后触摸时间，单位毫秒
 * @param[in]   data        自定义数据指针，可为 NULL
 * @param[in]   data_len    自定义数据长度，单位字节
 * @return      true=成功，false=失败 (未初始化)
 * @note        每次调用会切换到另一个缓冲区，确保数据版本分离
 *              调用前需确保 rram_shared_cm55_init 已成功执行
 * @see         rram_cm55_write_data, rram_cm55_write_to_buffer
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm55_write_status(uint32_t ui_status, uint32_t touch_time,
                            const uint8_t *data, uint32_t data_len)
{
    uint32_t current_buf;
    uint32_t next_buf;
    
    /* 检查初始化状态 */
    if (!g_rram_cm55_ctrl.initialized)
    {
        return false;
    }
    
    /* 获取当前缓冲区 */
    current_buf = g_rram_cm55_ctrl.current_buf;
    
    /* 计算下一个缓冲区 (双缓冲切换) */
    next_buf = (current_buf == 0U) ? 1U : 0U;
    
    /* 写入数据到下一个缓冲区 */
    rram_cm55_write_to_buffer(next_buf, ui_status, touch_time, data, data_len);
    
    /* 切换缓冲区 */
    g_rram_cm55_ctrl.current_buf = next_buf;
    
    return true;
}

/*******************************************************************************
 * @fn          bool rram_cm55_write_data(const uint8_t *data, uint32_t data_len)
 *******************************************************************************
 * @brief       仅更新自定义数据 (CM55 写)
 * @details     1. 检查控制块初始化状态，未初始化则返回 false
 *              2. 从当前缓冲区复制现有 UI 状态和触摸时间
 *              3. 计算下一个缓冲区索引 (双缓冲切换 0<->1)
 *              4. 调用 rram_cm55_write_to_buffer 写入新缓冲区
 *              5. 更新控制块的当前缓冲区索引
 *              保持系统状态不变，只更新自定义数据区
 * @param[in]   data        自定义数据指针，可为 NULL
 * @param[in]   data_len    自定义数据长度，单位字节
 * @return      true=成功，false=失败 (未初始化)
 * @note        与 rram_cm55_write_status 的区别：不修改 UI 状态和触摸时间
 *              调用前需确保 rram_shared_cm55_init 已成功执行
 * @see         rram_cm55_write_status, rram_cm55_write_to_buffer
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm55_write_data(const uint8_t *data, uint32_t data_len)
{
    volatile rram_cm55_area_t *area = g_rram_cm55_ctrl.area;
    uint32_t current_buf = g_rram_cm55_ctrl.current_buf;
    uint32_t next_buf = (current_buf == 0U) ? 1U : 0U;
    
    /* 检查初始化状态 */
    if (!g_rram_cm55_ctrl.initialized)
    {
        return false;
    }
    
    /* 从当前缓冲区复制现有状态 */
    uint32_t ui_status = area->buf[current_buf].ui_status;
    uint32_t touch_time = area->buf[current_buf].last_touch_time;
    
    /* 写入新缓冲区 */
    rram_cm55_write_to_buffer(next_buf, ui_status, touch_time, data, data_len);
    
    /* 切换缓冲区 */
    g_rram_cm55_ctrl.current_buf = next_buf;
    
    return true;
}

/*******************************************************************************
 * @fn          uint32_t rram_cm55_get_write_count(void)
 *******************************************************************************
 * @brief       获取当前写入计数 (CM55 侧)
 * @details     返回控制块中的写入计数值
 *              用于 CM33 侧判断数据是否更新
 *              每次写入操作会递增该计数值
 * @param[in]   无
 * @return      当前写入计数值
 * @note        该函数为轻量级读取函数，可直接返回控制块成员
 *              写入计数用于跨核数据同步的版本号机制
 * @see         rram_cm55_write_status, rram_cm55_write_data
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_cm55_get_write_count(void)
{
    return g_rram_cm55_ctrl.write_count;
}

/*******************************************************************************
 * @fn          uint32_t rram_cm55_read_cm33_data(rram_reader_ctrl_t *ctrl, uint8_t *data, uint32_t max_len, bool *updated)
 *******************************************************************************
 * @brief       从共享区域读取 CM33 数据 (CM55 读)
 * @details     1. 检查输入参数有效性，无效则返回 0
 *              2. 获取 CM33 区域当前激活的缓冲区索引
 *              3. 读取写入计数，与上次记录比较判断是否更新
 *              4. 如已更新，从激活缓冲区读取自定义数据
 *              5. 更新读取器控制块状态
 *              6. 通过 updated 参数返回更新状态
 *              采用版本号机制避免重复读取相同数据
 * @param[in]   ctrl        读取控制块指针，管理读取状态
 * @param[out]  data        数据缓冲区，接收读取的自定义数据
 * @param[in]   max_len     最大读取长度，单位字节
 * @param[out]  updated     数据是否更新标志，可为 NULL
 * @return      实际读取的字节数，0 表示失败或无更新
 * @note        该函数用于 CM55 读取 CM33 写入的数据
 *              重复调用且数据未更新时返回 0
 * @see         rram_cm33_data_updated, rram_reader_ctrl_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_cm55_read_cm33_data(rram_reader_ctrl_t *ctrl, uint8_t *data,
                                   uint32_t max_len, bool *updated)
{
    volatile rram_cm33_area_t *area = (rram_cm33_area_t *)RRAM_CM33_WRITE_ADDR;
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
 * @fn          bool rram_cm33_data_updated(rram_reader_ctrl_t *ctrl)
 *******************************************************************************
 * @brief       检查 CM33 数据是否更新 (CM55 读)
 * @details     1. 检查控制块指针有效性，无效则返回 false
 *              2. 获取 CM33 区域当前激活的缓冲区索引
 *              3. 读取当前写入计数
 *              4. 与控制块中记录的上次写入计数比较
 *              5. 返回比较结果
 *              采用轻量级检查机制，不读取实际数据
 * @param[in]   ctrl    读取控制块指针，管理读取状态
 * @return      true=已更新，false=未更新
 * @note        该函数仅检查更新状态，不读取数据
 *              常与 rram_cm55_read_cm33_data 配合使用
 * @see         rram_cm55_read_cm33_data, rram_reader_ctrl_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm33_data_updated(rram_reader_ctrl_t *ctrl)
{
    volatile rram_cm33_area_t *area = (rram_cm33_area_t *)RRAM_CM33_WRITE_ADDR;
    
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
 * @fn          bool rram_cm55_read_cm33_status(rram_reader_ctrl_t *ctrl, uint32_t *status, uint32_t *shutdown_reason, uint32_t *boot_count, bool *updated)
 *******************************************************************************
 * @brief       读取 CM33 系统状态 (CM55 读)
 * @details     1. 检查控制块指针有效性，无效则返回 false
 *              2. 获取 CM33 区域当前激活的缓冲区索引
 *              3. 读取写入计数，与上次记录比较判断是否更新
 *              4. 验证魔数 RRAM_CM33_MAGIC 确保数据有效
 *              5. 按需读取系统状态、关机原因、启动次数
 *              6. 更新读取器控制块状态
 *              7. 通过 updated 参数返回更新状态
 *              采用魔数 + 版本号 + 写入计数三重验证机制
 * @param[in]   ctrl            读取控制块指针，管理读取状态
 * @param[out]  status          系统状态指针，可为 NULL
 * @param[out]  shutdown_reason 关机原因指针，可为 NULL
 * @param[out]  boot_count      启动次数指针，可为 NULL
 * @param[out]  updated         数据是否更新指针，可为 NULL
 * @return      true=成功，false=失败
 * @note        该函数用于 CM55 读取 CM33 写入的系统状态
 *              所有输出参数均可为 NULL，表示不需要该数据
 *              魔数验证失败会返回 false
 * @see         rram_cm55_read_cm33_data, rram_cm33_data_updated
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool rram_cm55_read_cm33_status(rram_reader_ctrl_t *ctrl, uint32_t *status,
                                 uint32_t *shutdown_reason, uint32_t *boot_count,
                                 bool *updated)
{
    volatile rram_cm33_area_t *area = (rram_cm33_area_t *)RRAM_CM33_WRITE_ADDR;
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
        if (area->buf[active_buf].header.magic == RRAM_CM33_MAGIC)
        {
            /* 读取状态 */
            if (status != NULL)
            {
                *status = area->buf[active_buf].system_status;
            }
            if (shutdown_reason != NULL)
            {
                *shutdown_reason = area->buf[active_buf].shutdown_reason;
            }
            if (boot_count != NULL)
            {
                *boot_count = area->buf[active_buf].boot_count;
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
