/*******************************************************************************
 * @file        rram_shared.h
 * @brief       RRAM 共享存储模块头文件（双缓冲机制）
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-18
 *
 * @details     用于 CM33 和 CM55 双核之间的数据共享
 *              采用双缓冲机制确保读写操作不会冲突
 *              - RRAM_cm33_write 区域：CM33 写，CM55 读
 *              - RRAM_cm55_write 区域：CM55 写，CM33 读
 * @note        依赖 cy_rram.h PDL 驱动库
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-18    liangxiaohu     1.0.0     初始创建，实现双缓冲共享存储机制
 * @endverbatim
 ******************************************************************************/

#ifndef RRAM_SHARED_H
#define RRAM_SHARED_H

#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
* 宏定义
*******************************************************************************/

/* RRAM 基地址 (CM33 访问) */
#define RRAM_BASE_ADDRESS           0x22000000UL

/* 共享区域偏移和大小 */
#define RRAM_CM33_WRITE_OFFSET      0x00079000UL
#define RRAM_CM55_WRITE_OFFSET      0x0007C800UL
#define RRAM_SHARED_REGION_SIZE     0x00003800UL  /* 14KB = 14336 字节 */

/* CM33 写区域地址 (CM33 写，CM55 读) */
#define RRAM_CM33_WRITE_ADDR        (RRAM_BASE_ADDRESS + RRAM_CM33_WRITE_OFFSET)

/* CM55 写区域地址 (CM55 写，CM33 读) */
#define RRAM_CM55_WRITE_ADDR        (RRAM_BASE_ADDRESS + RRAM_CM55_WRITE_OFFSET)

/* CM55 访问地址映射 (CBus 地址) */
#define RRAM_CM55_ACCESS_BASE       0x02000000UL
#define RRAM_CM33_WRITE_FOR_CM55    (RRAM_CM55_ACCESS_BASE + RRAM_CM33_WRITE_OFFSET)
#define RRAM_CM55_WRITE_FOR_CM55    (RRAM_CM55_ACCESS_BASE + RRAM_CM55_WRITE_OFFSET)

/* 魔数，用于验证数据有效性 */
#define RRAM_CM33_MAGIC             0xC33DA7A5UL  /* "CM33DATA" */
#define RRAM_CM55_MAGIC             0xC55DA7A5UL  /* "CM55DATA" */

/* 数据结构版本 */
#define RRAM_DATA_VERSION           0x00010000UL  /* v1.0.0 */

/* 系统状态标志位定义 */
#define SYS_STATUS_SHUTDOWN_PENDING     (1UL << 0)   /* 关机中 */
#define SYS_STATUS_CHARGING             (1UL << 1)   /* 充电中 */
#define SYS_STATUS_LOW_BATTERY          (1UL << 2)   /* 低电量 */
#define SYS_STATUS_ALARM_SET            (1UL << 3)   /* 闹钟已设置 */
#define SYS_STATUS_BT_CONNECTED         (1UL << 4)   /* 蓝牙已连接 */
#define SYS_STATUS_WIFI_CONNECTED       (1UL << 5)   /* WiFi 已连接 */
#define SYS_STATUS_SENSOR_READY         (1UL << 6)   /* 传感器就绪 */
#define SYS_STATUS_RESERVED             (1UL << 7)   /* 保留 */

/* 关机原因定义 */
#define SHUTDOWN_REASON_NORMAL          0U           /* 正常关机 */
#define SHUTDOWN_REASON_LOW_BATTERY     1U           /* 低电量关机 */
#define SHUTDOWN_REASON_LONG_PRESS      2U           /* 长按关机 */
#define SHUTDOWN_REASON_WATCHDOG        3U           /* 看门狗复位 */
#define SHUTDOWN_REASON_ERROR           4U           /* 错误关机 */

/* 双缓冲配置 */
#define RRAM_DOUBLE_BUFFER_ENABLED      1U           /* 1=启用双缓冲，0=单缓冲 */
#define RRAM_BUFFER_COUNT               2U           /* 缓冲区数量 */

/* 每个缓冲区可用空间计算 */
/* 头部 16 字节 + 状态区 40 字节 = 56 字节 */
#define RRAM_HEADER_SIZE                56U
#define RRAM_BUFFER_DATA_SIZE           (RRAM_SHARED_REGION_SIZE / RRAM_BUFFER_COUNT - RRAM_HEADER_SIZE)

/*******************************************************************************
* 数据结构定义
*******************************************************************************/

/**
* @brief 共享数据头部结构
* @details 用于验证数据有效性、版本和缓冲区切换
*/
typedef struct {
    uint32_t magic;         /**< 魔数，用于验证数据有效性 */
    uint32_t version;       /**< 数据结构版本 */
    uint32_t write_count;   /**< 写入计数，每次写入后递增，用于检测更新 */
    uint32_t active_buf;    /**< 当前激活的缓冲区索引 (0 或 1) */
} rram_shared_header_t;

/**
* @brief CM33 写区域数据结构 (CM33 写入，CM55 读取) - 单缓冲区
* @details 存放 CM33 需要共享给 CM55 的系统状态信息
*/
typedef struct {
    rram_shared_header_t header;      /**< 头部信息 */
    uint32_t timestamp_ms;            /**< 时间戳 (毫秒) */
    uint32_t system_status;           /**< 系统状态标志位，见 SYS_STATUS_ 定义 */
    uint32_t shutdown_reason;         /**< 关机原因：见 SHUTDOWN_REASON_ 定义 */
    uint32_t last_error_code;         /**< 最后错误代码 */
    uint32_t boot_count;              /**< 系统启动次数 */
    uint32_t reserved[8];             /**< 保留空间 */
    uint8_t  custom_data[1];          /**< 自定义数据区 (灵活大小) */
} rram_cm33_buffer_t;

/**
* @brief CM55 写区域数据结构 (CM55 写入，CM33 读取) - 单缓冲区
* @details 存放 CM55 需要共享给 CM33 的系统状态信息
*/
typedef struct {
    rram_shared_header_t header;      /**< 头部信息 */
    uint32_t timestamp_ms;            /**< 时间戳 (毫秒) */
    uint32_t ui_status;               /**< UI 状态：0=空闲，1=显示中，2=动画中 */
    uint32_t last_touch_time;         /**< 最后触摸时间 */
    uint32_t reserved[9];             /**< 保留空间 */
    uint8_t  custom_data[1];          /**< 自定义数据区 (灵活大小) */
} rram_cm55_buffer_t;

/**
* @brief CM33 写区域完整结构 (包含双缓冲)
* @details 两个缓冲区交替使用，避免读写冲突
*/
typedef struct {
    rram_cm33_buffer_t buf[RRAM_BUFFER_COUNT];  /**< 双缓冲区 */
} rram_cm33_area_t;

/**
* @brief CM55 写区域完整结构 (包含双缓冲)
* @details 两个缓冲区交替使用，避免读写冲突
*/
typedef struct {
    rram_cm55_buffer_t buf[RRAM_BUFFER_COUNT];  /**< 双缓冲区 */
} rram_cm55_area_t;

/**
* @brief 双缓冲控制块 (CM33 侧)
*/
typedef struct {
    uint32_t write_count;           /**< 累计写入次数 */
    uint32_t current_buf;           /**< 当前写入缓冲区 (0 或 1) */
    bool initialized;               /**< 是否已初始化 */
    rram_cm33_area_t *area;         /**< 指向 RRAM 区域 */
} rram_cm33_ctrl_t;

/**
* @brief 双缓冲控制块 (CM55 侧)
*/
typedef struct {
    uint32_t write_count;           /**< 累计写入次数 */
    uint32_t current_buf;           /**< 当前写入缓冲区 (0 或 1) */
    bool initialized;               /**< 是否已初始化 */
    rram_cm55_area_t *area;         /**< 指向 RRAM 区域 */
} rram_cm55_ctrl_t;

/**
* @brief 读取侧控制块 (用于检测更新)
*/
typedef struct {
    uint32_t last_write_count;      /**< 上次读取的写入计数 */
    uint32_t last_active_buf;       /**< 上次读取的缓冲区索引 */
    bool data_valid;                /**< 数据是否有效 */
} rram_reader_ctrl_t;

/*******************************************************************************
* 外部变量声明
*******************************************************************************/

/* CM33 侧控制块 */
extern rram_cm33_ctrl_t g_rram_cm33_ctrl;

/* CM55 侧控制块 */
extern rram_cm55_ctrl_t g_rram_cm55_ctrl;

/*******************************************************************************
* 函数声明 (CM33 侧 API - 写操作)
*******************************************************************************/

/**
* @brief 初始化 RRAM 共享存储 (CM33 侧)
* @details 初始化 CM33 写区域和双缓冲控制
* @return uint32_t 0=成功，非 0=失败
*/
uint32_t rram_shared_cm33_init(void);

/**
* @brief 写入系统状态到共享区域 (CM33 写)
* @details 将系统状态写入当前缓冲区，然后切换缓冲区
* @param[in] status 系统状态标志位
* @param[in] shutdown_reason 关机原因
* @param[in] error_code 错误代码
* @param[in] data 自定义数据指针
* @param[in] data_len 自定义数据长度 (最大 RRAM_BUFFER_DATA_SIZE 字节)
* @return bool true=成功，false=失败
*/
bool rram_cm33_write_status(uint32_t status, uint32_t shutdown_reason, 
                            uint32_t error_code, const uint8_t *data, uint32_t data_len);

/**
* @brief 仅更新自定义数据 (CM33 写)
* @details 保持系统状态不变，只更新自定义数据区
* @param[in] data 自定义数据指针
* @param[in] data_len 自定义数据长度
* @return bool true=成功，false=失败
*/
bool rram_cm33_write_data(const uint8_t *data, uint32_t data_len);

/**
* @brief 获取当前写入计数 (CM33 侧)
* @details 用于外部记录
* @return uint32_t 写入计数
*/
uint32_t rram_cm33_get_write_count(void);

/*******************************************************************************
* 函数声明 (CM55 侧 API - 写操作)
*******************************************************************************/

/**
* @brief 初始化 RRAM 共享存储 (CM55 侧)
* @details 初始化 CM55 写区域和双缓冲控制
* @return uint32_t 0=成功，非 0=失败
*/
uint32_t rram_shared_cm55_init(void);

/**
* @brief 写入系统状态到共享区域 (CM55 写)
* @details 将系统状态写入当前缓冲区，然后切换缓冲区
* @param[in] ui_status UI 状态
* @param[in] touch_time 最后触摸时间
* @param[in] data 自定义数据指针
* @param[in] data_len 自定义数据长度 (最大 RRAM_BUFFER_DATA_SIZE 字节)
* @return bool true=成功，false=失败
*/
bool rram_cm55_write_status(uint32_t ui_status, uint32_t touch_time, 
                            const uint8_t *data, uint32_t data_len);

/**
* @brief 仅更新自定义数据 (CM55 写)
* @details 保持系统状态不变，只更新自定义数据区
* @param[in] data 自定义数据指针
* @param[in] data_len 自定义数据长度
* @return bool true=成功，false=失败
*/
bool rram_cm55_write_data(const uint8_t *data, uint32_t data_len);

/**
* @brief 获取当前写入计数 (CM55 侧)
* @details 用于外部记录
* @return uint32_t 写入计数
*/
uint32_t rram_cm55_get_write_count(void);

/*******************************************************************************
* 函数声明 (CM33 侧 API - 读操作，读取 CM55 写入的数据)
*******************************************************************************/

/**
* @brief 初始化 RRAM 读取器 (CM33 读 CM55 数据)
* @details 初始化读取控制块
* @param[out] ctrl 读取控制块指针
* @return void
*/
void rram_reader_init(rram_reader_ctrl_t *ctrl);

/**
* @brief 从共享区域读取 CM55 数据 (CM33 读)
* @details 读取 CM55 写入的数据，自动处理双缓冲切换
* @param[in] ctrl 读取控制块指针
* @param[out] data 数据缓冲区
* @param[in] max_len 最大读取长度
* @param[out] updated 数据是否更新 (可选，NULL 表示不关心)
* @return uint32_t 实际读取的字节数，0 表示失败或无更新
*/
uint32_t rram_cm33_read_cm55_data(rram_reader_ctrl_t *ctrl, uint8_t *data, 
                                   uint32_t max_len, bool *updated);

/**
* @brief 检查 CM55 数据是否更新 (CM33 读)
* @details 不读取数据，只检查是否有更新
* @param[in] ctrl 读取控制块指针
* @return bool true=已更新，false=未更新
*/
bool rram_cm55_data_updated(rram_reader_ctrl_t *ctrl);

/**
* @brief 读取 CM55 系统状态 (CM33 读)
* @details 专门读取系统状态字段
* @param[in] ctrl 读取控制块指针
* @param[out] ui_status UI 状态指针 (可选)
* @param[out] touch_time 触摸时间指针 (可选)
* @param[out] updated 数据是否更新指针 (可选)
* @return bool true=成功，false=失败
*/
bool rram_cm33_read_cm55_status(rram_reader_ctrl_t *ctrl, uint32_t *ui_status, 
                                 uint32_t *touch_time, bool *updated);

/*******************************************************************************
* 函数声明 (CM55 侧 API - 读操作，读取 CM33 写入的数据)
*******************************************************************************/

/**
* @brief 从共享区域读取 CM33 数据 (CM55 读)
* @details 读取 CM33 写入的数据，自动处理双缓冲切换
* @param[in] ctrl 读取控制块指针
* @param[out] data 数据缓冲区
* @param[in] max_len 最大读取长度
* @param[out] updated 数据是否更新 (可选，NULL 表示不关心)
* @return uint32_t 实际读取的字节数，0 表示失败或无更新
*/
uint32_t rram_cm55_read_cm33_data(rram_reader_ctrl_t *ctrl, uint8_t *data, 
                                   uint32_t max_len, bool *updated);

/**
* @brief 检查 CM33 数据是否更新 (CM55 读)
* @details 不读取数据，只检查是否有更新
* @param[in] ctrl 读取控制块指针
* @return bool true=已更新，false=未更新
*/
bool rram_cm33_data_updated(rram_reader_ctrl_t *ctrl);

/**
* @brief 读取 CM33 系统状态 (CM55 读)
* @details 专门读取系统状态字段
* @param[in] ctrl 读取控制块指针
* @param[out] status 系统状态指针 (可选)
* @param[out] shutdown_reason 关机原因指针 (可选)
* @param[out] boot_count 启动次数指针 (可选)
* @param[out] updated 数据是否更新指针 (可选)
* @return bool true=成功，false=失败
*/
bool rram_cm55_read_cm33_status(rram_reader_ctrl_t *ctrl, uint32_t *status, 
                                 uint32_t *shutdown_reason, uint32_t *boot_count, 
                                 bool *updated);

/*******************************************************************************
 * 工具函数 (双核通用)
 ******************************************************************************/

/**
 *******************************************************************************
 * @fn          uint32_t rram_get_timestamp_ms(void)
 *******************************************************************************
 * @brief       获取当前系统时间戳 (毫秒)
 * @details     需要用户根据实际系统实现
 *              - 如使用 FreeRTOS: xTaskGetTickCount() * portTICK_PERIOD_MS
 *              - 或使用硬件定时器
 * @param       无
 * @return      uint32_t 时间戳 (毫秒)
 * @note        此为弱定义函数，需用户根据实际应用实现
 * @see         rram_cm33_write_status, rram_cm55_write_status
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-18
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司.All Rights Reserved.
 *              SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t rram_get_timestamp_ms(void);

/**
 *******************************************************************************
 * @fn          void rram_memcpy(volatile void *dest, const volatile void *src, uint32_t n)
 *******************************************************************************
 * @brief       内存复制函数
 * @details     安全的内存复制，针对 RRAM 优化
 *              逐字节复制，确保 RRAM 写入稳定性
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
void rram_memcpy(volatile void *dest, const volatile void *src, uint32_t n);

/**
 *******************************************************************************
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
void rram_memset_zero(volatile void *dest, uint32_t n);

#endif /* RRAM_SHARED_H */
