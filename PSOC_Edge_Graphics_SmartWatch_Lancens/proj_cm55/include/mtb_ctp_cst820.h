/*******************************************************************************
 * @file        mtb_ctp_cst820.h
 * @brief       CST820电容触摸屏驱动头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-17
 *
 * @details     PSOC Edge E84的CST820电容触摸屏驱动，提供以下功能：
 *              - I²C通信接口（地址0x15，支持备用地址）
 *              - 触摸坐标读取（最大分辨率368x448）
 *              - 手势识别（上下左右滑动、单击、双击、长按）
 *              - 中断处理（GPIO下降沿触发）
 *              - 休眠/唤醒模式控制
 *              - 运行时统计和诊断功能
 * 
 * 0x01 | GestureID | 手势识别ID。0x00:无, 0x01:上滑, 0x02:下滑, 0x03:左滑, 0x04:右滑, 0x05:单击, 0x0B:双击, 0x0C:长按, 0xAA:大于掌
 * 0x02 | FingerNum | 触摸点数量。0:无手指, 1:1个手指
 * 0x03 | XposH | X坐标高字节（Bits 11-8）及事件标志（Bits 7-6: 00=按下, 01=抬起, 10=保持/移动）
 * 0x04 | XposL | X坐标低字节（Bits 7-0）
 * 0x05 | YposH | Y坐标高字节（Bits 11-8）
 * 0x06 | YposL | Y坐标低字节（Bits 7-0）
 * 0xA7 | ChipID | 芯片型号ID
 * 0xA8 | ProjID | 工程编号
 * 0xA9 | FwVersion | 固件版本号
 * 0xAA | FactoryID | 触摸屏厂家ID
 * 0xE5 | SleepMode | 休眠模式控制。0x03:休眠(无唤醒), 0x01:手势唤醒(需RST或写0x00退出)
 * 0xEA | ErrResetCtl | 错误复位控制。Bit2:长按复位, Bit1:大面积触摸复位, Bit0:双指复位
 * 0xEC | MotionMask | 动作屏蔽。0:禁双击, 1:使能双击, 0x11:使能双击并立即上报
 * 0xED | IrqPlusWidth | 中断低脉冲宽度（1-5ms, 默认1ms）
 * 0xFA | IrqCtl | 中断控制。Bit7:测试模式, Bit6:触摸时脉冲, Bit5:状态变化脉冲, Bit4:手势脉冲
 * 0xFE | DisAutoSleep | 禁止自动休眠。0:使能自动低功耗, 非0:禁止
 * 
 * 该cst820芯片输出的x,y坐标就是屏幕的分辨率368*448，不需要进行坐标转换
 * 
 * 
 * 
 * 
 * @note        需要配合I²C和GPIO模块使用，依赖cy_pdl库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-09-19    liangxiaohu     1.0.0     初始创建
 *  2025-10-17    liangxiaohu     1.0.1     更新文件头和函数注释格式
 * @endverbatim
 ******************************************************************************/

 
#ifndef MTB_CTP_CST820_H
#define MTB_CTP_CST820_H

#include "cy_result.h"
#include "cy_pdl.h"
#include "cybsp.h"
#ifdef __cplusplus
extern "C" {
#endif

/** CST820 I²C从设备地址 */
#define MTB_CTP_CST820_I2C_SLAVE_ADDR      (0x15)

/** CST820 常见备用I²C地址 */
#define CST820_I2C_ADDR_ALT1               (0x1A)    // 备用地址1
#define CST820_I2C_ADDR_ALT2               (0x38)    // 备用地址2
#define CST820_I2C_ADDR_ALT3               (0x5A)    // 备用地址3

/** CST820硬件引脚分配 */
#define CST820_I2C_SCL_PIN                 P17_0    // SCL = P17[0]
#define CST820_I2C_SDA_PIN                 P17_1    // SDA = P17[1]
#define CST820_RST_PIN                     P21_1    // RST = P21[1]
#define CST820_INT_PIN                     P21_2    // INT = P21[2]

/** CST820核心寄存器地址映射 */
#define CST820_REG_GESTURE_ID              (0x01)    // 手势识别ID
#define CST820_REG_FINGER_NUM              (0x02)    // 触摸点数量
#define CST820_REG_XPOS_H                  (0x03)    // X坐标高字节
#define CST820_REG_XPOS_L                  (0x04)    // X坐标低字节
#define CST820_REG_YPOS_H                  (0x05)    // Y坐标高字节
#define CST820_REG_YPOS_L                  (0x06)    // Y坐标低字节
#define CST820_REG_CHIP_ID                 (0xA7)    // 芯片型号ID
#define CST820_REG_PROJ_ID                 (0xA8)    // 工程编号
#define CST820_REG_FW_VERSION              (0xA9)    // 固件版本号
#define CST820_REG_FACTORY_ID              (0xAA)    // 触摸屏厂家ID
#define CST820_REG_SLEEP_MODE              (0xE5)    // 休眠模式控制
#define CST820_REG_ERR_RESET_CTL           (0xEA)    // 错误复位控制
#define CST820_REG_MOTION_MASK             (0xEC)    // 动作屏蔽
#define CST820_REG_IRQ_PLUS_WIDTH          (0xED)    // 中断低脉冲宽度
#define CST820_REG_IRQ_CTL                 (0xFA)    // 中断控制
#define CST820_REG_DIS_AUTO_SLEEP          (0xFE)    // 禁止自动休眠

/** CST820手势识别码定义 */
#define CST820_GESTURE_NONE                (0x00)    // 无手势
#define CST820_GESTURE_UP                  (0x01)    // 上滑
#define CST820_GESTURE_DOWN                (0x02)    // 下滑
#define CST820_GESTURE_LEFT                (0x03)    // 左滑
#define CST820_GESTURE_RIGHT               (0x04)    // 右滑
#define CST820_GESTURE_SINGLE_CLICK        (0x05)    // 单击
#define CST820_GESTURE_DOUBLE_CLICK        (0x0B)    // 双击
#define CST820_GESTURE_LONG_PRESS          (0x0C)    // 长按
#define CST820_GESTURE_LARGE_TOUCH         (0xAA)    // 大于掌

/** CST820触摸事件定义 */
#define CST820_EVENT_PRESS_DOWN            (0x00)    // 按下
#define CST820_EVENT_LIFT_UP               (0x01)    // 抬起
#define CST820_EVENT_CONTACT               (0x02)    // 保持/移动

/** CST820芯片验证ID */
#define CST820_CHIP_ID_VALUE               (0xB7)    // CST820芯片ID值（0xB7或0xB5常见）

/** CST820坐标系参数 */
#define CST820_MAX_X_COORD                 (368)     // X轴最大坐标
#define CST820_MAX_Y_COORD                 (448)     // Y轴最大坐标

/** I²C通信参数 */
#define CST820_I2C_TIMEOUT_MS              (5U)      // I²C操作超时时间
#define CST820_I2C_RETRY_COUNT             (3U)      // I²C重试次数
#define CST820_I2C_DELAY_MS                (1U)      // I²C操作间隔

/** 调试选项 */
#define CST820_IGNORE_INIT_FAILURE         (1U)      // 临时忽略初始化失败


/** 调试打印宏定义 */
#ifndef CST820_DEBUG_ENABLE
#define CST820_DEBUG_ENABLE                (0U)      // 启用调试打印
#endif


#if CST820_DEBUG_ENABLE
#include <stdio.h>
#define CST820_INFO(fmt, ...)     printf("[CST820-INFO] " fmt "\r\n", ##__VA_ARGS__)
#define CST820_DEBUG(fmt, ...)    printf("[CST820-DEBUG] " fmt "\r\n", ##__VA_ARGS__)
#define CST820_WARN(fmt, ...)     printf("[CST820-WARN] " fmt "\r\n", ##__VA_ARGS__)
#define CST820_ERROR(fmt, ...)    printf("[CST820-ERROR] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CST820_INFO(fmt, ...)     ((void)0)
#define CST820_DEBUG(fmt, ...)    ((void)0)
#define CST820_WARN(fmt, ...)     ((void)0)
#define CST820_ERROR(fmt, ...)    ((void)0)
#endif

/** CST820驱动配置结构体 */
typedef struct {
    CySCB_Type* scb_inst;                    // I²C硬件实例
    cy_stc_scb_i2c_context_t* i2c_context;  // I²C上下文
    GPIO_PRT_Type* rst_port;                 // 复位引脚端口
    GPIO_PRT_Type* int_port;                 // 中断引脚端口
    uint32_t rst_pin;                        // 复位引脚号
    uint32_t int_pin;                        // 中断引脚号
    IRQn_Type int_num;                       // 中断号
    volatile bool touch_event;               // 触摸事件标志
} mtb_ctp_cst820_config_t;

/** CST820触摸数据结构体 */
typedef struct {
    uint16_t x;                              // X坐标
    uint16_t y;                              // Y坐标
    uint8_t event;                           // 触摸事件类型
    uint8_t gesture;                         // 手势ID
    uint8_t finger_num;                      // 触摸点数量
} cst820_touch_data_t;

/*******************************************************************************
 * @fn          cy_rslt_t cst820_init(mtb_ctp_cst820_config_t* config)
 *******************************************************************************
 * @brief       CST820触控芯片初始化
 * @details     执行以下初始化操作：
 *              1. 保存配置参数到全局变量
 *              2. 初始化并复位CST820芯片（10ms低电平，50ms恢复）
 *              3. 配置中断引脚为上拉输入，下降沿触发
 *              4. 注册NVIC中断处理函数（优先级7）
 *              5. 使能GPIO和NVIC中断
 *              6. 验证芯片通信（读取Chip ID）
 * @param[in]   config  驱动配置结构体指针，包含I²C、GPIO等硬件配置
 * @return      cy_rslt_t  初始化结果
 *              - CY_RSLT_SUCCESS: 初始化成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或配置失败
 * @note        需要在I²C初始化完成后调用，复位延时约60ms
 * @warning     复位期间会阻塞，不适合在中断中调用
 * @par         示例
 * @code
 *              mtb_ctp_cst820_config_t cst820_cfg = {
 *                  .scb_inst = SCB3,
 *                  .i2c_context = &i2c_context,
 *                  .rst_port = GPIO_PRT21,
 *                  .int_port = GPIO_PRT21,
 *                  .rst_pin = 1U,
 *                  .int_pin = 2U,
 *                  .int_num = ioss_interrupts_gpio_21_IRQn
 *              };
 *              cy_rslt_t result = cst820_init(&cst820_cfg);
 * @endcode
 * @see         cst820_read_chip_id(), cst820_get_touch_data()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_init(mtb_ctp_cst820_config_t* config);

/*******************************************************************************
 * @fn          cy_rslt_t cst820_read_chip_id(uint8_t* chip_id)
 *******************************************************************************
 * @brief       读取CST820芯片ID
 * @details     从寄存器0xA7读取芯片型号ID，用于验证芯片通信是否正常。
 *              CST820的有效ID为：0xB7、0xB5、0xB4
 * @param[out]  chip_id  芯片ID输出指针
 * @return      cy_rslt_t  读取结果
 *              - CY_RSLT_SUCCESS: 读取成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或I²C通信失败
 * @note        可用于验证芯片是否正常工作
 * @par         示例
 * @code
 *              uint8_t chip_id = 0;
 *              if (CY_RSLT_SUCCESS == cst820_read_chip_id(&chip_id)) {
 *                  printf("CST820 Chip ID: 0x%02X\n", chip_id);
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_read_chip_id(uint8_t* chip_id);

/*******************************************************************************
 * @fn          cy_rslt_t cst820_read_xy(int* touch_x, int* touch_y)
 *******************************************************************************
 * @brief       读取触摸坐标数据
 * @details     读取当前触摸点的X和Y坐标，内部调用cst820_get_touch_data()
 *              获取完整触摸数据后提取坐标信息
 * @param[out]  touch_x  X坐标输出指针，范围：0~368
 * @param[out]  touch_y  Y坐标输出指针，范围：0~448
 * @return      cy_rslt_t  读取结果
 *              - CY_RSLT_SUCCESS: 读取成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或通信失败
 * @note        调用此函数会清除INT引脚的低电平状态
 * @see         cst820_get_touch_data()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_read_xy(int* touch_x, int* touch_y);

#if 0  /* 休眠功能暂未使用 */
/*******************************************************************************
 * @fn          cy_rslt_t cst820_sleep_in(void)
 *******************************************************************************
 * @brief       进入睡眠模式
 * @details     向寄存器0xE5写入0x03，使CST820进入低功耗休眠状态
 * @param       无
 * @return      cy_rslt_t  操作结果
 *              - CY_RSLT_SUCCESS: 进入休眠成功
 *              - CY_RSLT_TYPE_ERROR: I²C通信失败
 * @note        休眠后触摸功能将停止工作，需调用cst820_sleep_out()唤醒
 * @see         cst820_sleep_out()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_sleep_in(void);

/*******************************************************************************
 * @fn          cy_rslt_t cst820_sleep_out(void)
 *******************************************************************************
 * @brief       退出睡眠模式
 * @details     向寄存器0xE5写入0x00，使CST820从休眠状态恢复正常工作
 * @param       无
 * @return      cy_rslt_t  操作结果
 *              - CY_RSLT_SUCCESS: 退出休眠成功
 *              - CY_RSLT_TYPE_ERROR: I²C通信失败
 * @note        也可通过复位引脚唤醒芯片
 * @see         cst820_sleep_in()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_sleep_out(void);
#endif  /* 休眠功能 */

/*******************************************************************************
 * @fn          cy_rslt_t cst820_get_touch_data(cst820_touch_data_t* touch_data)
 *******************************************************************************
 * @brief       读取触摸详细数据
 * @details     从寄存器0x01~0x06读取6字节数据，包含：
 *              - 手势ID（0x01）
 *              - 触摸点数（0x02）
 *              - X坐标高低字节（0x03~0x04）
 *              - Y坐标高低字节（0x05~0x06）
 *              读取操作会自动清除INT引脚的低电平状态
 * @param[out]  touch_data  触摸数据结构体指针
 * @return      cy_rslt_t  读取结果
 *              - CY_RSLT_SUCCESS: 读取成功
 *              - CY_RSLT_TYPE_ERROR: 参数错误或通信失败
 * @note        所有数据为0表示无效触摸或释放事件
 * @see         cst820_read_xy()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_get_touch_data(cst820_touch_data_t* touch_data);

#if 0  /* 诊断和统计功能暂未实现 */
/*******************************************************************************
 * @fn          cy_rslt_t cst820_is_alive(void)
 *******************************************************************************
 * @brief       芯片通信验证
 * @details     通过读取芯片ID验证CST820是否存在且通信正常
 * @param       无
 * @return      cy_rslt_t  验证结果
 *              - CY_RSLT_SUCCESS: 通信正常
 *              - CY_RSLT_TYPE_ERROR: 通信失败
 * @note        可用于定期检测芯片是否在线
 * @see         cst820_read_chip_id()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t cst820_is_alive(void);

/*******************************************************************************
 * @fn          lv_indev_drv_t* mtb_touch_cst820_indev(void)
 *******************************************************************************
 * @brief       获取LVGL输入设备驱动（已禁用）
 * @details     该函数已被注释禁用，保留接口以备后续LVGL集成使用
 * @param       无
 * @return      lv_indev_drv_t*  LVGL输入设备驱动指针
 * @note        当前版本未实现，需要LVGL支持
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
#ifdef LV_CONF_H
//lv_indev_drv_t* mtb_touch_cst820_indev(void); //breeze
#endif

/*******************************************************************************
 * @fn          void mtb_ctp_cst820_interrupt_handler(void)
 *******************************************************************************
 * @brief       CST820中断处理函数
 * @details     GPIO中断服务程序，处理触摸中断事件。
 *              该函数声明为弱符号，可被应用层重写以实现自定义中断处理
 * @param       无
 * @return      无
 * @note        需要在中断中清除GPIO中断标志，并设置触摸事件标志
 * @warning     中断处理应尽可能快，避免阻塞
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
__WEAK void mtb_ctp_cst820_interrupt_handler(void);

/*******************************************************************************
* 运行时监控和诊断API
*******************************************************************************/

/*******************************************************************************
 * @fn          const void* cst820_get_statistics(void)
 *******************************************************************************
 * @brief       获取CST820运行时统计信息
 * @details     返回内部统计结构的只读指针，包含中断次数、通信错误等信息
 * @param       无
 * @return      const void*  统计结构指针（只读）
 * @note        返回的指针不可修改，仅供读取
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const void* cst820_get_statistics(void);

/*******************************************************************************
 * @fn          void cst820_reset_statistics(void)
 *******************************************************************************
 * @brief       重置CST820运行时统计数据
 * @details     清零所有统计计数器，用于重新开始统计
 * @param       无
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void cst820_reset_statistics(void);

/*******************************************************************************
 * @fn          void cst820_manual_diagnostics(void)
 *******************************************************************************
 * @brief       手动打印CST820诊断信息
 * @details     打印当前统计数据和芯片状态信息，用于调试
 * @param       无
 * @return      无
 * @note        需要启用CST820_DEBUG_ENABLE才能看到输出
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void cst820_manual_diagnostics(void);

/*******************************************************************************
 * @fn          void cst820_external_interrupt_update(bool is_valid)
 *******************************************************************************
 * @brief       更新中断统计（供外部中断处理调用）
 * @details     由外部中断处理函数调用，用于更新中断统计计数器
 * @param[in]   is_valid  中断是否有效，true=有效触摸，false=无效中断
 * @return      无
 * @note        该函数应在中断处理函数中调用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void cst820_external_interrupt_update(bool is_valid);
#endif  /* 诊断和统计功能 */

#ifdef __cplusplus
}
#endif

#endif /* MTB_CTP_CST820_H */