/*******************************************************************************
 * @file        factory_test_shared.h
 * @brief       工厂测试（灰卡/漏光）SRAM 共享结构定义
 * @version     1.0.0
 * @date        2026-05-19
 *
 * @details     CM33-NS 执行工厂测试后写入结果，CM55 读取并显示
 *              存储位置：SRAM 预留扩展区
 *
 * @note        该头文件被 CM33-NS 和 CM55 同时包含，必须保持同步
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef FACTORY_TEST_SHARED_H_
#define FACTORY_TEST_SHARED_H_

#include <stdint.h>
#include <stdbool.h>
#include "sram_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * SRAM 布局定义
 ******************************************************************************/

/* 工厂测试结果区 - 放在 SRAM 预留扩展区起始位置 */
#define FACTORY_TEST_SRAM_OFFSET    (SRAM_OFFSET_RESERVED)  /**< 0x11000, 基于 SRAM_SHARED_BASE_ADDR */
#define FACTORY_TEST_SRAM_SIZE      (512UL)                 /**< 分配 512 bytes，足够扩展 */

/*******************************************************************************
 * 数据行数定义
 ******************************************************************************/

#define FACTORY_TEST_GREY_CARD_ROWS     19
#define FACTORY_TEST_LEAKAGE_ROWS       14

/*******************************************************************************
 * 灰卡 19 行数据定义（与 UI 显示对应）
 ******************************************************************************/

typedef enum {
    GREY_CARD_ROW_TOUCH = 0,        /* Touch 值 */
    GREY_CARD_ROW_A1,               /* CH_A PPG1 ON/OFF */
    GREY_CARD_ROW_A2,               /* CH_A PPG2 ON/OFF */
    GREY_CARD_ROW_B1,               /* CH_B PPG1 ON/OFF */
    GREY_CARD_ROW_B2,               /* CH_B PPG2 ON/OFF */
    GREY_CARD_ROW_C1,               /* CH_C PPG1 ON/OFF */
    GREY_CARD_ROW_C2,               /* CH_C PPG2 ON/OFF */
    GREY_CARD_ROW_D1,               /* CH_D PPG1 ON/OFF */
    GREY_CARD_ROW_D2,               /* CH_D PPG2 ON/OFF */
    GREY_CARD_ROW_E1,               /* CH_E PPG1 ON/OFF */
    GREY_CARD_ROW_E2,               /* CH_E PPG2 ON/OFF */
    GREY_CARD_ROW_F1,               /* CH_F PPG1 ON/OFF */
    GREY_CARD_ROW_F2,               /* CH_F PPG2 ON/OFF */
    GREY_CARD_ROW_TIME,             /* 时 / 分 */
    GREY_CARD_ROW_DATE,             /* 月 / 日 */
    GREY_CARD_ROW_RESV15,
    GREY_CARD_ROW_RESV16,
    GREY_CARD_ROW_RESV17,
    GREY_CARD_ROW_RESV18,
} grey_card_row_index_t;

/*******************************************************************************
 * 漏光 14 行数据定义（与 UI 显示对应）
 ******************************************************************************/

typedef enum {
    LEAKAGE_ROW_TOUCH = 0,          /* Touch 值 */
    LEAKAGE_ROW_A1,                 /* CH_A PPG1 Diff/OFF */
    LEAKAGE_ROW_A2,                 /* CH_A PPG2 Diff/OFF */
    LEAKAGE_ROW_B1,                 /* CH_B PPG1 Diff/OFF */
    LEAKAGE_ROW_B2,                 /* CH_B PPG2 Diff/OFF */
    LEAKAGE_ROW_C1,                 /* CH_C PPG1 Diff/OFF */
    LEAKAGE_ROW_C2,                 /* CH_C PPG2 Diff/OFF */
    LEAKAGE_ROW_D1,                 /* CH_D PPG1 Diff/OFF */
    LEAKAGE_ROW_D2,                 /* CH_D PPG2 Diff/OFF */
    LEAKAGE_ROW_E1,                 /* CH_E PPG1 Diff/OFF */
    LEAKAGE_ROW_E2,                 /* CH_E PPG2 Diff/OFF */
    LEAKAGE_ROW_F1,                 /* CH_F PPG1 Diff/OFF */
    LEAKAGE_ROW_F2,                 /* CH_F PPG2 Diff/OFF */
    LEAKAGE_ROW_OVERALL,            /* 漏光总体结果 */
} leakage_row_index_t;

/*******************************************************************************
 * 共享数据结构
 ******************************************************************************/

typedef struct {
    /* 灰卡结果 */
    volatile uint8_t  grey_card_completed;      /**< 0=未完成, 1=已完成 */
    volatile uint8_t  grey_card_overall_result; /**< 0=PASS, 1=FAIL */
    volatile uint8_t  _pad0[2];                 /**< 对齐到4字节，确保 float 从偏移4开始 */
    volatile float    grey_card_data[FACTORY_TEST_GREY_CARD_ROWS][2]; /**< 19行×2列 */
    volatile uint32_t grey_card_row_result;     /**< 每行1bit, bit=0 PASS, bit=1 FAIL */
    
    /* 漏光结果 */
    volatile uint8_t  leakage_completed;        /**< 0=未完成, 1=已完成 */
    volatile uint8_t  leakage_overall_result;   /**< 0=PASS, 1=FAIL */
    volatile uint8_t  _pad1[2];                 /**< 对齐到4字节，确保 float 从偏移4开始 */
    volatile float    leakage_data[FACTORY_TEST_LEAKAGE_ROWS][2];     /**< 14行×2列 */
    volatile uint32_t leakage_row_result;       /**< 每行1bit, bit=0 PASS, bit=1 FAIL */
    
    /* 时间戳（CM55 收到 IPC 后填写） */
    volatile uint32_t timestamp;
    
    /* 预留对齐 */
    volatile uint8_t  reserved[16];
    
} factory_test_shared_result_t;

/*******************************************************************************
 * 辅助宏
 ******************************************************************************/

/* 获取 SRAM 地址 */
#define FACTORY_TEST_SRAM_ADDR      (SRAM_SHARED_BASE_ADDR + FACTORY_TEST_SRAM_OFFSET)

/* 获取结构体指针 */
#define FACTORY_TEST_RESULT_PTR     ((factory_test_shared_result_t *)FACTORY_TEST_SRAM_ADDR)

/* 设置/读取行结果掩码 */
#define FACTORY_TEST_SET_ROW_FAIL(mask, row)    ((mask) |= (1UL << (row)))
#define FACTORY_TEST_SET_ROW_PASS(mask, row)    ((mask) &= ~(1UL << (row)))
#define FACTORY_TEST_IS_ROW_FAIL(mask, row)     (((mask) >> (row)) & 1UL)

/*******************************************************************************
 * 函数声明
 ******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* FACTORY_TEST_SHARED_H_ */
