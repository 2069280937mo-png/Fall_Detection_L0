/*******************************************************************************
 * @file        bq25188_registers.h
 * @brief       BQ25188充电管理芯片寄存器定义
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     定义BQ25188充电管理芯片的寄存器地址和位定义，
 *              用于底层寄存器访问操作。
 * @note        该头文件包含BQ25188芯片的寄存器映射和位定义
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef BQ25188_REGISTERS_H
#define BQ25188_REGISTERS_H

// BQ25188 I2C 地址（根据规格书，7位地址为0x6A，8位地址为0xD4）
#define BQ25188_I2C_ADDRESS             0x6A

// 重要说明：根据BQ25188规格书
// - 该器件仅支持7位寻址模式
// - 7位地址为 0x6A
// - 对应的8位读地址为 0xD5，写地址为 0xD4
// - 在I2C通信中，地址字节的最低位表示读/写操作（1=读，0=写）

// 核心寄存器地址定义（根据规格书7.5章节）
#define BQ25188_STAT0                   0x00  // 充电状态寄存器 (R)
#define BQ25188_STAT1                   0x01  // 充电状态和故障寄存器 (R)
#define BQ25188_FLAG0                   0x02  // 标志寄存器 (R/W, W1C)
#define BQ25188_VBAT_CTRL               0x03  // 电池电压控制寄存器 (R/W)
#define BQ25188_ICHG_CTRL               0x04  // 快速充电电流控制寄存器 (R/W)
#define BQ25188_CHARGECTRL0             0x05  // 充电控制0寄存器 (R/W)
#define BQ25188_CHARGECTRL1             0x06  // 充电控制1寄存器 (R/W)
#define BQ25188_IC_CTRL                 0x07  // IC控制寄存器 (R/W)
#define BQ25188_TMR_ILIM                0x08  // 定时器和输入电流限制控制寄存器 (R/W)
#define BQ25188_SHIP_RST                0x09  // 船运模式、复位和按钮控制寄存器 (R/W)
#define BQ25188_SYS_REG                 0x0A  // 系统调节电压控制寄存器 (R/W)
#define BQ25188_TS_CONTROL              0x0B  // TS控制寄存器 (R/W)
#define BQ25188_MASK_ID                 0x0C  // 掩码和设备ID寄存器 (R)

// 关键位定义（根据规格书）
// VBAT_CTRL 寄存器 (0x03) - 电池电压控制
#define BQ25188_VBATREG_MASK            0x7F  // 电池充电电压设置掩码
#define BQ25188_VBATREG_SHIFT           0     // 电压设置位偏移
// 电压计算公式：VBATREG = 3500mV + VBATREG_CODE * 10mV

// ICHG_CTRL 寄存器 (0x04) - 充电电流控制
#define BQ25188_CHG_DIS_MASK            0x80  // 充电使能/禁用位掩码
#define BQ25188_CHG_DIS_SHIFT           7     // 充电使能位偏移
#define BQ25188_ICHG_MASK               0x7F  // 充电电流设置掩码
#define BQ25188_ICHG_SHIFT              0     // 电流设置位偏移
// 电流计算：ICHG > 35mA 时，ICHG = 40 + (ICHG_CODE-31)*10

// STAT0 寄存器 (0x00) - 状态寄存器
#define BQ25188_TS_OPEN_STAT_MASK       0x80  // TS开路状态
#define BQ25188_CHG_STAT_MASK           0x60  // 充电状态掩码
#define BQ25188_CHG_STAT_SHIFT          5     // 充电状态位偏移
#define BQ25188_ILIM_ACTIVE_STAT_MASK   0x10  // 限流激活状态
#define BQ25188_VDPPM_ACTIVE_STAT_MASK  0x08  // VDPPM激活状态
#define BQ25188_VINDPM_ACTIVE_STAT_MASK 0x04  // VINDPM激活状态
#define BQ25188_THERMREG_ACTIVE_STAT_MASK 0x02 // 热调节激活状态
#define BQ25188_VIN_PGOOD_STAT_MASK     0x01  // VIN电源良好状态

// FLAG0 寄存器 (0x02) - 故障标志寄存器 (Write 1 to Clear)
#define BQ25188_TS_FAULT_FLAG_MASK      0x80  // TS故障标志
#define BQ25188_ILIM_ACTIVE_FLAG_MASK   0x40  // 限流激活标志
#define BQ25188_VDPPM_ACTIVE_FLAG_MASK  0x20  // VDPPM激活标志
#define BQ25188_VINDPM_ACTIVE_FLAG_MASK 0x10  // VINDPM激活标志
#define BQ25188_THERMREG_ACTIVE_FLAG_MASK 0x08 // 热调节激活标志
#define BQ25188_VIN_OVP_FAULT_FLAG_MASK 0x04  // VIN过压故障标志
#define BQ25188_BUVLO_FAULT_FLAG_MASK   0x02  // BUVLO故障标志
#define BQ25188_BAT_OCP_FAULT_FLAG_MASK 0x01  // 电池过流保护故障标志

// 位操作宏定义
#define BQ25188_BIT(n)                  (1U << (n))

// 状态寄存器位定义
#define BQ25188_STAT0_TS_OPEN_STAT_MASK     BQ25188_BIT(7)
#define BQ25188_STAT0_CHG_STAT_MASK         (BQ25188_BIT(6) | BQ25188_BIT(5))
#define BQ25188_STAT0_CHG_STAT_SHIFT        5
#define BQ25188_STAT0_ILIM_ACTIVE_STAT_MASK BQ25188_BIT(4)
#define BQ25188_STAT0_VDPPM_ACTIVE_STAT_MASK BQ25188_BIT(3)
#define BQ25188_STAT0_VINDPM_ACTIVE_STAT_MASK BQ25188_BIT(2)
#define BQ25188_STAT0_THERMREG_ACTIVE_STAT_MASK BQ25188_BIT(1)
#define BQ25188_STAT0_VIN_PGOOD_STAT_MASK   BQ25188_BIT(0)

// 故障寄存器位定义
#define BQ25188_STAT1_VIN_OVP_STAT_MASK     BQ25188_BIT(7)
#define BQ25188_STAT1_BUVLO_STAT_MASK       BQ25188_BIT(6)
#define BQ25188_STAT1_TS_STAT_MASK          (BQ25188_BIT(4) | BQ25188_BIT(3))
#define BQ25188_STAT1_TS_STAT_SHIFT         3
#define BQ25188_STAT1_SAFETY_TMR_FAULT_MASK BQ25188_BIT(2)
#define BQ25188_STAT1_WAKE1_FLAG_MASK       BQ25188_BIT(1)
#define BQ25188_STAT1_WAKE2_FLAG_MASK       BQ25188_BIT(0)

// 标志寄存器位定义
#define BQ25188_FLAG0_TS_FAULT_MASK         BQ25188_BIT(7)
#define BQ25188_FLAG0_ILIM_ACTIVE_FLAG_MASK BQ25188_BIT(6)
#define BQ25188_FLAG0_VDPPM_ACTIVE_FLAG_MASK BQ25188_BIT(5)
#define BQ25188_FLAG0_VINDPM_ACTIVE_FLAG_MASK BQ25188_BIT(4)
#define BQ25188_FLAG0_THERMREG_ACTIVE_FLAG_MASK BQ25188_BIT(3)
#define BQ25188_FLAG0_VIN_OVP_FAULT_MASK    BQ25188_BIT(2)
#define BQ25188_FLAG0_BUVLO_FAULT_MASK      BQ25188_BIT(1)
#define BQ25188_FLAG0_BAT_OCP_FAULT_MASK    BQ25188_BIT(0)

#endif // BQ25188_REGISTERS_H