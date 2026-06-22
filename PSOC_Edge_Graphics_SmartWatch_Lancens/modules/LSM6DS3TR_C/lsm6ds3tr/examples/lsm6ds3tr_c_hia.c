/*******************************************************************************
 * @file        lsm6ds3tr_c_hia.c
 * @brief       LSM6DS3TR传感器驱动高级接口适配器实现文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-11
 *
 * @details     该文件提供LSM6DS3TR传感器驱动的高级接口适配器实现，
 *              包括传感器初始化、数据读取、中断处理和计步功能接口。
 * @note        该适配器层简化了与主应用程序的集成。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-11  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "lsm6ds3tr-c_reg.h"
#include "lsm6ds3tr_step_counter.h"
#include <string.h>
#include <stdio.h>
#ifdef LSM6DS3TR_USE_CM33NS_LOG_CONTROL
#include "log_control_cm33ns.h"
#else
#include "log_control.h"
#endif
#include "cy_gpio.h"
#include "cy_sysint.h"
#include "cybsp.h"
#include "cycfg_pins.h"
#include <stdbool.h>

/* FreeRTOS includes */
#include "FreeRTOS.h"
#include "semphr.h"

/* GPIO shared IRQ manager (for shared Port 9 interrupt with PPG) */
#include "../../../gpio_shared_irq/gpio_shared_irq.h"

/* Private macro -------------------------------------------------------------*/
#define    BOOT_TIME            15 //ms
#define    TX_BUF_DIM         1000

/* Private variables ---------------------------------------------------------*/
static int16_t data_raw_acceleration[3];
static int16_t data_raw_angular_rate[3];
static int16_t data_raw_temperature;
static float_t acceleration_mg[3];
static float_t angular_rate_mdps[3];
static float_t temperature_degC;
static uint8_t whoamI, rst;
static SemaphoreHandle_t g_lsm6ds3tr_data_sem = NULL;  /* FreeRTOS semaphore for event-driven mode */
static uint8_t tx_buffer[TX_BUF_DIM];

/* Accelerometer data ring buffer for PPG tasks and step counting */
#define ACC_RING_BUFFER_SIZE     128  /* Ring buffer size (power of 2 for efficient wrap) */
#define ACC_RING_BUFFER_MASK     (ACC_RING_BUFFER_SIZE - 1)
static int16_t g_acc_ring_buffer[ACC_RING_BUFFER_SIZE * 3];  /* X,Y,Z interleaved ring buffer */
static volatile uint32_t g_acc_write_index = 0;   /* Write index (updated by LSM6DS3TR task) */
static volatile uint32_t g_acc_read_index = 0;    /* Read index (for reference) */
static SemaphoreHandle_t g_acc_buffer_mutex = NULL;  /* Mutex for thread-safe buffer access */

/* Extern variables ----------------------------------------------------------*/
extern uint32_t Sensor_I2C_Read(uint8_t i2c_addr, uint8_t reg,
                    uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
extern uint32_t Sensor_I2C_Write(uint8_t i2c_addr, uint8_t reg,
                    const uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
extern void Cy_SysLib_Delay(uint32_t milliseconds);

/* Private functions ---------------------------------------------------------*/

/*******************************************************************************
 * @fn          static int32_t platform_write(void *handle, uint8_t reg, const uint8_t *bufp, uint16_t len)
 *******************************************************************************
 * @brief       平台特定的写寄存器函数
 * @details     用于向传感器写入数据的平台特定实现
 * @param[in]   handle  自定义参数，用于选择正确的传感器总线处理器
 * @param[in]   reg     要写的寄存器
 * @param[in]   bufp    指向要写入寄存器reg的数据的指针
 * @param[in]   len     要连续写入的寄存器数量
 * @return      int32_t 操作结果
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int32_t platform_write(void *handle, uint8_t reg, const uint8_t *bufp,
                              uint16_t len);

/*******************************************************************************
 * @fn          static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp, uint16_t len)
 *******************************************************************************
 * @brief       平台特定的读寄存器函数
 * @details     用于从传感器读取数据的平台特定实现
 * @param[in]   handle  自定义参数，用于选择正确的传感器总线处理器
 * @param[in]   reg     要读取的寄存器
 * @param[out]  bufp    指向存储读取数据的缓冲区的指针
 * @param[in]   len     要连续读取的寄存器数量
 * @return      int32_t 操作结果
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp,
                             uint16_t len);

/*******************************************************************************
 * @fn          static void tx_com(uint8_t *tx_buffer, uint16_t len)
 *******************************************************************************
 * @brief       数据传输函数
 * @details     用于传输数据的平台特定实现
 * @param[in]   tx_buffer   要传输的缓冲区
 * @param[in]   len         要发送的字节数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void tx_com( uint8_t *tx_buffer, uint16_t len );

/*******************************************************************************
 * @fn          static void platform_delay(uint32_t ms)
 *******************************************************************************
 * @brief       平台特定的延时函数
 * @details     平台特定的延时实现
 * @param[in]   ms      以毫秒为单位的延时
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void platform_delay(uint32_t ms);

/*******************************************************************************
 * @fn          static void platform_init(void)
 *******************************************************************************
 * @brief       平台特定的初始化函数
 * @details     平台特定的初始化实现
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void platform_init(void);

/*******************************************************************************
 * @fn          static void lsm6ds3tr_interrupt_handler(void)
 *******************************************************************************
 * @brief       LSM6DS3TR-C中断处理函数
 * @details     处理来自LSM6DS3TR传感器的中断事件
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void lsm6ds3tr_interrupt_handler(uint8_t pin_num, void *user_data);

static stmdev_ctx_t dev_ctx;
static volatile bool g_lsm6ds3tr_data_ready = false;


/*******************************************************************************
 * @fn          void lsm6ds3tr_c_hia_init(void)
 *******************************************************************************
 * @brief       LSM6DS3TR传感器高级接口适配器初始化函数
 * @details     初始化LSM6DS3TR传感器，包括：
 *              1. 初始化传感器驱动接口
 *              2. 检查设备ID
 *              3. 重置到默认配置
 *              4. 配置输出数据速率和满量程范围
 *              5. 配置滤波链
 *              6. 配置中断引脚P9[1]
 *              7. 配置数据就绪中断
 * @return      无
 * @note        该函数完成传感器的基本初始化，为后续数据读取做准备
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void lsm6ds3tr_c_hia_init(void)
{
  LOG_INFO("LSM6DS3TR: Starting initialization...\r\n");

  /* Initialize mems driver interface */
  LOG_DEBUG("LSM6DS3TR: Setting up driver interface...\r\n");
  dev_ctx.write_reg = platform_write;
  dev_ctx.read_reg = platform_read;
  dev_ctx.mdelay = platform_delay;

  /* Init test platform */
  LOG_DEBUG("LSM6DS3TR: Initializing platform...\r\n");
  platform_init();

  /* Wait sensor boot time */
  LOG_DEBUG("LSM6DS3TR: Waiting for sensor boot (%d ms)...\r\n", BOOT_TIME);
  platform_delay(BOOT_TIME);

  /* Create semaphore for event-driven data reading (must be created before return) */
  if (g_lsm6ds3tr_data_sem == NULL) {
    g_lsm6ds3tr_data_sem = xSemaphoreCreateBinary();
    if (g_lsm6ds3tr_data_sem == NULL) {
      LOG_ERROR("LSM6DS3TR: Failed to create data semaphore!\r\n");
    } else {
      LOG_DEBUG("LSM6DS3TR: Data semaphore created successfully\r\n");
    }
  }

  /* Create mutex for ring buffer access protection */
  if (g_acc_buffer_mutex == NULL) {
    g_acc_buffer_mutex = xSemaphoreCreateMutex();
    if (g_acc_buffer_mutex == NULL) {
      LOG_ERROR("LSM6DS3TR: Failed to create acc buffer mutex!\r\n");
    } else {
      LOG_DEBUG("LSM6DS3TR: Acc buffer mutex created\r\n");
    }
  }

  /* Check device ID */
  LOG_DEBUG("LSM6DS3TR: Reading device ID...\r\n");
  whoamI = 0;
  lsm6ds3tr_c_device_id_get(&dev_ctx, &whoamI);
  LOG_INFO("LSM6DS3TR: Device ID read: 0x%02X (expected: 0x%02X)\r\n", whoamI, LSM6DS3TR_C_ID);

  if ( whoamI != LSM6DS3TR_C_ID ) {
    LOG_ERROR("LSM6DS3TR: ERROR - Device ID mismatch! Sensor not found or I2C communication failed.\r\n");
    LOG_ERROR("LSM6DS3TR: Please check:\r\n");
    LOG_ERROR("  - I2C connections (SDA, SCL)\r\n");
    LOG_ERROR("  - Power supply to sensor\r\n");
    LOG_ERROR("  - I2C address (current: 0x%02X)\r\n", LSM6DS3TR_C_I2C_ADD_H);
    /* Continue anyway - don't return, as task needs semaphore to exist */
  } else {
    LOG_INFO("LSM6DS3TR: Device ID verified successfully!\r\n");
  }

  /* Restore default configuration */
  LOG_DEBUG("LSM6DS3TR: Resetting to default configuration...\r\n");
  lsm6ds3tr_c_reset_set(&dev_ctx, PROPERTY_ENABLE);

  LOG_DEBUG("LSM6DS3TR: Waiting for reset completion...\r\n");
  do {
    lsm6ds3tr_c_reset_get(&dev_ctx, &rst);
    platform_delay(1); // Add small delay to avoid tight loop
  } while (rst);
  LOG_DEBUG("LSM6DS3TR: Reset completed!\r\n");

  /* Enable Block Data Update */
  LOG_DEBUG("LSM6DS3TR: Enabling Block Data Update...\r\n");
  lsm6ds3tr_c_block_data_update_set(&dev_ctx, PROPERTY_ENABLE);

  /* Set Output Data Rate */
  LOG_DEBUG("LSM6DS3TR: Setting output data rates...\r\n");
  /* Accelerometer ODR = 26Hz (for PPG: HR@20Hz, SpO2@25Hz) */
  lsm6ds3tr_c_xl_data_rate_set(&dev_ctx, LSM6DS3TR_C_XL_ODR_52Hz);
  /* Disable gyroscope (GY ODR = OFF) */
  lsm6ds3tr_c_gy_data_rate_set(&dev_ctx, LSM6DS3TR_C_GY_ODR_OFF);

  /* Set full scale */
  LOG_DEBUG("LSM6DS3TR: Setting full scale ranges...\r\n");
  /* Accelerometer full scale: 4g */
  lsm6ds3tr_c_xl_full_scale_set(&dev_ctx, LSM6DS3TR_C_4g);
  /* Gyroscope disabled, no need to set full scale */

  /* Configure filtering chain(No aux interface) */
  LOG_DEBUG("LSM6DS3TR: Configuring filters...\r\n");
  /* Accelerometer - analog filter */
  lsm6ds3tr_c_xl_filter_analog_set(&dev_ctx,
                                   LSM6DS3TR_C_XL_ANA_BW_400Hz);
  /* Accelerometer - LPF1 path ( LPF2 not used )*/
  //lsm6ds3tr_c_xl_lp1_bandwidth_set(&dev_ctx, LSM6DS3TR_C_XL_LP1_ODR_DIV_4);
  /* Accelerometer - LPF1 + LPF2 path */
  lsm6ds3tr_c_xl_lp2_bandwidth_set(&dev_ctx,
                                   LSM6DS3TR_C_XL_LOW_NOISE_LP_ODR_DIV_100);
  /* Accelerometer - High Pass / Slope path */
  //lsm6ds3tr_c_xl_reference_mode_set(&dev_ctx, PROPERTY_DISABLE);
  //lsm6ds3tr_c_xl_hp_bandwidth_set(&dev_ctx, LSM6DS3TR_C_XL_HP_ODR_DIV_100);
  /* Gyroscope disabled, skip gyro filtering chain */

  /* Configure P9[1] interrupt pin (LSM6DS3TR_I2C_INT1) using shared IRQ module
   * Note: PPG (P9[0]) and LSM6DS3TR (P9[1]) share ioss_interrupts_gpio_9_IRQn
   */
  LOG_DEBUG("LSM6DS3TR: Configuring P9[1] interrupt pin using shared IRQ...\r\n");

  /* Use GPIO shared IRQ module to avoid NVIC conflict with PPG */
  gpio_shared_pin_cfg_t lsm_cfg = GPIO_SHARED_LSM6DS3TR_INT_CFG_DEFAULT;
  cy_rslt_t result = gpio_shared_setup(&lsm_cfg, lsm6ds3tr_interrupt_handler, NULL);
  
  if (result != CY_RSLT_SUCCESS) {
    LOG_ERROR("LSM6DS3TR: Failed to setup shared IRQ for P9[1], will use polling mode\r\n");
    /* Continue anyway - task will fall back to polling mode */
  } else {
    LOG_DEBUG("LSM6DS3TR: Shared IRQ setup OK for P9[1]\r\n");
  }

  /* Configure LSM6DS3TR-C INT1 pin for data ready interrupt */
  LOG_DEBUG("LSM6DS3TR: Configuring INT1 pin properties...\r\n");
  
  /* Configure INT1 pin: Active High (default), Push-Pull (default)
   * Note: This matches the hardware connection to P9[1] with rising edge trigger
   * H_LACTIVE = 0: Active high - interrupt pin goes HIGH when triggered
   * PP_OD = 0: Push-pull mode - stronger drive capability
   */
  lsm6ds3tr_c_pin_polarity_set(&dev_ctx, LSM6DS3TR_C_ACTIVE_HIGH);
  lsm6ds3tr_c_pin_mode_set(&dev_ctx, LSM6DS3TR_C_PUSH_PULL);
  //xiaomo-----------------------------------------------------
  LOG_DEBUG("LSM6DS3TR: Enabling data ready interrupt on INT1 pin...\r\n");
  lsm6ds3tr_c_int1_route_t int1_route = {0};
  int1_route.int1_drdy_xl = PROPERTY_ENABLE;  /* Accelerometer data ready on INT1 */
  /* Gyroscope disabled, no gyro data ready interrupt */
  lsm6ds3tr_c_pin_int1_route_set(&dev_ctx, int1_route);
  //xiaomo-----------------------------------------------------
#define LSM6DS3TR_ENABLE_VERIFICATION 1
#if defined(DEBUG) || defined(LSM6DS3TR_ENABLE_VERIFICATION)
  /* Verification: Check INT1 configuration */
  LOG_DEBUG("LSM6DS3TR: Verifying INT1 configuration...\r\n");
  lsm6ds3tr_c_int1_route_t int1_route_check = {0};
  lsm6ds3tr_c_pin_int1_route_get(&dev_ctx, &int1_route_check);
  LOG_INFO("LSM6DS3TR: INT1 config - drdy_xl=%d, drdy_g=%d\r\n", 
           int1_route_check.int1_drdy_xl, int1_route_check.int1_drdy_g);

  /* Verification: Check accelerometer ODR setting */
  lsm6ds3tr_c_odr_xl_t odr_xl_check = LSM6DS3TR_C_XL_ODR_OFF;
  lsm6ds3tr_c_xl_data_rate_get(&dev_ctx, &odr_xl_check);
  LOG_INFO("LSM6DS3TR: Accel ODR = %d (expected 2 for 26Hz)\r\n", odr_xl_check);

  /* Verification: Check gyroscope ODR setting (should be OFF) */
  lsm6ds3tr_c_odr_g_t odr_g_check = LSM6DS3TR_C_GY_ODR_OFF;
  lsm6ds3tr_c_gy_data_rate_get(&dev_ctx, &odr_g_check);
  LOG_INFO("LSM6DS3TR: Gyro ODR = %d (expected 0 for OFF)\r\n", odr_g_check);

  /* Clear any pending data and interrupt */
  LOG_DEBUG("LSM6DS3TR: Clearing pending data and interrupts...\r\n");
  lsm6ds3tr_c_reg_t reg;
  lsm6ds3tr_c_status_reg_get(&dev_ctx, &reg.status_reg);
  if (reg.status_reg.xlda) {
    int16_t dummy_acc[3] = {0};
    lsm6ds3tr_c_acceleration_raw_get(&dev_ctx, dummy_acc);
    LOG_DEBUG("LSM6DS3TR: Cleared pending accel data\r\n");
  }
  
  /* Clear GPIO interrupt flag */
  Cy_GPIO_ClearInterrupt(LSM6DS3TR_I2C_INT2_PORT, LSM6DS3TR_I2C_INT2_PIN);
  LOG_DEBUG("LSM6DS3TR: GPIO interrupt flag cleared\r\n");
#endif

  /* Critical: Clear any pending data and interrupt flags BEFORE task starts
     * This prevents interrupt loss race condition during system restart:
     * - After sensor config, data ready interrupt may fire immediately
     * - If ISR runs before task starts waiting on semaphore, interrupt is lost
     * - This ensures a clean state when task begins execution
     */
    LOG_DEBUG("LSM6DS3TR: Final cleanup before task start...\r\n");
    
    /* Clear pending sensor data */
    lsm6ds3tr_c_reg_t final_reg;
    lsm6ds3tr_c_status_reg_get(&dev_ctx, &final_reg.status_reg);
    if (final_reg.status_reg.xlda) {
        int16_t dummy_acc[3] = {0};
        lsm6ds3tr_c_acceleration_raw_get(&dev_ctx, dummy_acc);
        LOG_DEBUG("LSM6DS3TR: Cleared pending data before task start\r\n");
    }
    
    /* Clear GPIO interrupt flag one more time to ensure clean state */
    Cy_GPIO_ClearInterrupt(LSM6DS3TR_I2C_INT2_PORT, LSM6DS3TR_I2C_INT2_PIN);

  LOG_INFO("LSM6DS3TR: Initialization completed\r\n");
  if (whoamI == LSM6DS3TR_C_ID) {
    LOG_INFO("LSM6DS3TR: P9[1] interrupt pin (INT1) configured for data ready events\r\n");
  } else {
    LOG_WARNING("LSM6DS3TR: Sensor may not be responding, but task will continue\r\n");
  }
}

/*******************************************************************************
 * @fn          uint8_t lsm6ds3tr_c_hia_read_raw(int16_t *acc)
 *******************************************************************************
 * @brief       从LSM6DS3TR传感器读取加速度原始数据
 * @details     从LSM6DS3TR加速度计读取原始数据（仅3轴加速度）
 * @param[out]  acc     3D加速度计输出寄存器
 * @return      uint8_t bit0表示加速度是否读取成功,1表示成功
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t lsm6ds3tr_c_hia_read_raw(int16_t *acc)
{
  lsm6ds3tr_c_reg_t reg;
  lsm6ds3tr_c_status_reg_get(&dev_ctx, &reg.status_reg);

  uint8_t ret = 0;
  if (reg.status_reg.xlda) {
    /* Read acceleration data */
    memset(acc, 0x00, 3 * sizeof(int16_t));
    lsm6ds3tr_c_acceleration_raw_get(&dev_ctx, acc);
    ret |= 1;
  }

  // if (reg.status_reg.gda) {
  //   /* Read gyroscope data */
  //   memset(gyro, 0x00, 3 * sizeof(int16_t));
  //   lsm6ds3tr_c_angular_rate_raw_get(&dev_ctx, gyro);
  //   ret |= 2;
  // }

  // if (reg.status_reg.tda) {
  //   /* Read temperature data */
  //   memset(tmp, 0x00, sizeof(int16_t));
  //   lsm6ds3tr_c_temperature_raw_get(&dev_ctx, tmp);
  //   ret |= 4;
  // }

  return ret;
}

void lsm6ds3tr_c_hia_read_loop(void)
{
  /* Read samples in polling mode (no int) */
  while (1) {
    /* Read output only if new value is available */
    lsm6ds3tr_c_reg_t reg;
    lsm6ds3tr_c_status_reg_get(&dev_ctx, &reg.status_reg);

    if (reg.status_reg.xlda) {
      /* Read magnetic field data */
      memset(data_raw_acceleration, 0x00, 3 * sizeof(int16_t));
      lsm6ds3tr_c_acceleration_raw_get(&dev_ctx,
                                       data_raw_acceleration);
      acceleration_mg[0] = lsm6ds3tr_c_from_fs4g_to_mg(
                             data_raw_acceleration[0]);
      acceleration_mg[1] = lsm6ds3tr_c_from_fs4g_to_mg(
                             data_raw_acceleration[1]);
      acceleration_mg[2] = lsm6ds3tr_c_from_fs4g_to_mg(
                             data_raw_acceleration[2]);
      snprintf((char *)tx_buffer, sizeof(tx_buffer),
              "Acceleration [mg]:%4.2f\t%4.2f\t%4.2f\r\n",
              acceleration_mg[0], acceleration_mg[1], acceleration_mg[2]);
      tx_com( tx_buffer, strlen( (char const *)tx_buffer ) );
    }

    if (reg.status_reg.gda) {
      /* Read magnetic field data */
      memset(data_raw_angular_rate, 0x00, 3 * sizeof(int16_t));
      lsm6ds3tr_c_angular_rate_raw_get(&dev_ctx,
                                       data_raw_angular_rate);
      angular_rate_mdps[0] = lsm6ds3tr_c_from_fs2000dps_to_mdps(
                               data_raw_angular_rate[0]);
      angular_rate_mdps[1] = lsm6ds3tr_c_from_fs2000dps_to_mdps(
                               data_raw_angular_rate[1]);
      angular_rate_mdps[2] = lsm6ds3tr_c_from_fs2000dps_to_mdps(
                               data_raw_angular_rate[2]);
      snprintf((char *)tx_buffer, sizeof(tx_buffer),
              "Angular rate [mdps]:%4.2f\t%4.2f\t%4.2f\r\n",
              angular_rate_mdps[0], angular_rate_mdps[1], angular_rate_mdps[2]);
      tx_com( tx_buffer, strlen( (char const *)tx_buffer ) );
    }

    if (reg.status_reg.tda) {
      /* Read temperature data */
      memset(&data_raw_temperature, 0x00, sizeof(int16_t));
      lsm6ds3tr_c_temperature_raw_get(&dev_ctx, &data_raw_temperature);
      temperature_degC = lsm6ds3tr_c_from_lsb_to_celsius(
                           data_raw_temperature );
      snprintf((char *)tx_buffer, sizeof(tx_buffer), "Temperature [degC]:%6.2f\r\n",
              temperature_degC );
      tx_com( tx_buffer, strlen( (char const *)tx_buffer ) );
    }
  }
}

/*
 * @brief  Write generic device register (platform dependent)
 *
 * @param  handle    customizable argument. In this examples is used in
 *                   order to select the correct sensor bus handler.
 * @param  reg       register to write
 * @param  bufp      pointer to data to write in register reg
 * @param  len       number of consecutive register to write
 *
 */
static int32_t platform_write(void *handle, uint8_t reg, const uint8_t *bufp,
                              uint16_t len)
{
  int32_t result = Sensor_I2C_Write(LSM6DS3TR_C_I2C_ADD_H, reg, bufp, len, 1000);
  if (result != 0) {
    LOG_ERROR("LSM6DS3TR I2C Write Error: addr=0x%02X, reg=0x%02X, len=%d, result=%ld\r\n",
           LSM6DS3TR_C_I2C_ADD_H, reg, len, result);
  }
  return result;
}

/*
 * @brief  Read generic device register (platform dependent)
 *
 * @param  handle    customizable argument. In this examples is used in
 *                   order to select the correct sensor bus handler.
 * @param  reg       register to read
 * @param  bufp      pointer to buffer that store the data read
 * @param  len       number of consecutive register to read
 *
 */
static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp,
                             uint16_t len)
{
  int32_t result = Sensor_I2C_Read(LSM6DS3TR_C_I2C_ADD_H, reg, bufp, len, 1000);
  if (result != 0) {
    LOG_ERROR("LSM6DS3TR I2C Read Error: addr=0x%02X, reg=0x%02X, len=%d, result=%ld\r\n",
           LSM6DS3TR_C_I2C_ADD_H, reg, len, result);
  }
  return result;
}

/*
 * @brief  Write generic device register (platform dependent)
 *
 * @param  tx_buffer     buffer to transmit
 * @param  len           number of byte to send
 *
 */
static void tx_com(uint8_t *tx_buffer, uint16_t len)
{
  LOG_DEBUG("%s", tx_buffer);
}

/*
 * @brief  platform specific delay (platform dependent)
 *
 * @param  ms        delay in ms
 *
 */
static void platform_delay(uint32_t ms)
{
  Cy_SysLib_Delay(ms);
}

/*
 * @brief  platform specific initialization (platform dependent)
 */
static void platform_init(void)
{
}

/*
 * @brief  LSM6DS3TR-C中断处理函数 (Event-driven mode with FreeRTOS semaphore)
 * @note   This callback is registered with gpio_shared_irq module
 */
static void lsm6ds3tr_interrupt_handler(uint8_t pin_num, void *user_data)
{
    (void)pin_num;      /* Should be 1 for P9[1] */
    (void)user_data;    /* Not used */
    
    static uint32_t irq_count = 0;
    irq_count++;
    
    /* Clear the GPIO interrupt (done by shared IRQ module, but clear again to be safe) */
    Cy_GPIO_ClearInterrupt(LSM6DS3TR_I2C_INT2_PORT, LSM6DS3TR_I2C_INT2_PIN);

    /* Set data ready flag (for polling mode compatibility) */
    g_lsm6ds3tr_data_ready = true;

    /* Give semaphore to notify waiting task (ISR safe) */
    if (g_lsm6ds3tr_data_sem != NULL) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(g_lsm6ds3tr_data_sem, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }

    /* Debug: print every 100 interrupts */
    // if (irq_count % 100 == 0) {
    //     LOG_INFO("LSM6DS3TR: IRQ triggered %lu times\r\n", irq_count);
    // }
}

/*
 * @brief  检查LSM6DS3TR-C数据是否就绪
 * @return true if data ready, false otherwise
 */
bool lsm6ds3tr_c_hia_data_ready(void)
{
    bool ready = g_lsm6ds3tr_data_ready;
    if (ready) {
        g_lsm6ds3tr_data_ready = false; // Clear flag after reading
    }
    return ready;
}

/*
 * @brief  获取信号量指针（用于调试）
 * @return 信号量指针
 */
void* lsm6ds3tr_c_hia_get_sem(void)
{
    return (void*)g_lsm6ds3tr_data_sem;
}

/*
 * @brief  阻塞等待LSM6DS3TR-C数据就绪 (Event-driven mode with semaphore)
 * @param  timeout_ms  超时时间（毫秒），0表示无限等待
 * @return true if data ready, false if timeout
 * @note   此函数使用FreeRTOS信号量实现事件驱动，任务会在等待时阻塞，节省CPU
 */
bool lsm6ds3tr_c_hia_wait_data_ready(uint32_t timeout_ms)
{
    if (g_lsm6ds3tr_data_sem == NULL) {
        return false;
    }
    
    TickType_t xTicksToWait = (timeout_ms == 0) ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTake(g_lsm6ds3tr_data_sem, xTicksToWait) == pdTRUE;
}

/* LSM6DS3TR计步功能接口实现 */

/* 应用层接口：启用步数计数功能 */
int32_t lsm6ds3tr_step_counter_enable(void)
{
    return lsm6ds3tr_step_counter_enable_impl(&dev_ctx);
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_disable(void)
 *******************************************************************************
 * @brief       禁用步数计数功能
 * @details     禁用LSM6DS3TR传感器中的嵌入式计步器功能
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_disable(void)
{
    return lsm6ds3tr_step_counter_disable_impl(&dev_ctx);
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_reset(void)
 *******************************************************************************
 * @brief       将步数计数器重置为零
 * @details     将累计的步数计数重置为零
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_reset(void)
{
    return lsm6ds3tr_step_counter_reset_impl(&dev_ctx);
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_read_step_counter(uint16_t *steps)
 *******************************************************************************
 * @brief       读取步数计数值
 * @details     从传感器读取当前累计的步数计数
 * @param[out]  steps   存储步数计数的指针 (16位值)
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_read_step_counter(uint16_t *steps)
{
    return lsm6ds3tr_read_step_counter_impl(&dev_ctx, steps);
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_configure_step_counter(uint8_t threshold,
 *                                                      uint8_t min_threshold,
 *                                                      uint8_t min_step,
 *                                                      uint8_t latency)
 *******************************************************************************
 * @brief       配置步数计数器参数
 * @details     设置步数检测算法的参数
 * @param[in]   threshold       步数检测阈值 (0-31, 典型值0x17对应156mg)
 * @param[in]   min_threshold   步数识别的最小阈值 (0-31)
 * @param[in]   min_step        最小步数持续时间 (ODR计数, 0-7)
 * @param[in]   latency         步数识别延迟 (ODR计数, 0-31)
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_configure_step_counter(uint8_t threshold,
                                        uint8_t min_threshold,
                                        uint8_t min_step,
                                        uint8_t latency)
{
    return lsm6ds3tr_configure_step_counter_impl(&dev_ctx, threshold, min_threshold, min_step, latency);
}

/*============================================================================
 * LSM6DS3TR 环形缓冲区实现 (用于PPG任务获取加速度数据)
 * LSM6DS3TR持续采集(26Hz)，PPG需要时直接读取缓冲区中的最新数据
 *===========================================================================*/

/*******************************************************************************
 * @fn          void lsm6ds3tr_acc_buffer_write(int16_t *acc_data)
 *******************************************************************************
 * @brief       向环形缓冲区写入一个加速度样本（LSM6DS3TR任务调用）
 * @param[in]   acc_data  加速度数据 [X, Y, Z]
 * @note        此函数在中断上下文或任务上下文中调用，线程安全
 *******************************************************************************/
void lsm6ds3tr_acc_buffer_write(int16_t *acc_data)
{
    if (acc_data == NULL) {
        return;
    }
    
    uint32_t write_idx = g_acc_write_index & ACC_RING_BUFFER_MASK;
    g_acc_ring_buffer[write_idx * 3 + 0] = acc_data[0];
    g_acc_ring_buffer[write_idx * 3 + 1] = acc_data[1];
    g_acc_ring_buffer[write_idx * 3 + 2] = acc_data[2];
    g_acc_write_index++;
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_acc_buffer_read_latest(int16_t *acc_data, uint32_t num_samples)
 *******************************************************************************
 * @brief       读取环形缓冲区中最新的N个加速度样本（PPG任务调用）
 * @details     LSM6DS3TR持续采集数据到环形缓冲区，PPG需要数据时直接读取
 *              最新的num_samples个样本，不需要通知LSM6DS3TR。
 * @param[out]  acc_data      加速度数据缓冲区 (大小 >= num_samples * 3)
 * @param[in]   num_samples   需要读取的样本数（建议HR: 52, SpO2: 52）
 * @return      int32_t       实际读取的样本数
 * @note        如果缓冲区中样本数不足，返回实际可提供的样本数
 *              数据按时间顺序排列（旧→新）
 *******************************************************************************/
int32_t lsm6ds3tr_acc_buffer_read_latest(int16_t *acc_data, uint32_t num_samples)
{
    if (acc_data == NULL || num_samples == 0 || num_samples > ACC_RING_BUFFER_SIZE) {
        LOG_ERROR("LSM6DS3TR: Invalid read request: acc_data=%p, num_samples=%lu\r\n", acc_data, num_samples);
        return 0;
    }
    
    /* Take mutex for thread-safe access */
    if (g_acc_buffer_mutex != NULL) {
        if (xSemaphoreTake(g_acc_buffer_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
            LOG_WARNING("LSM6DS3TR: Failed to take buffer mutex\r\n");
            return 0;
        }
    }
    
    /* Calculate available samples */
    uint32_t total_samples = g_acc_write_index;
    uint32_t samples_to_read = (num_samples < total_samples) ? num_samples : total_samples;
    
    if (samples_to_read == 0) {
        if (g_acc_buffer_mutex != NULL) {
            xSemaphoreGive(g_acc_buffer_mutex);
        }
        return 0;
    }
    
    /* Read the latest samples from ring buffer */
    /* Data in buffer: [..., sample_N-3, sample_N-2, sample_N-1] */
    /* Output should be: [sample_N-n, ..., sample_N-2, sample_N-1] (old to new) */
    for (uint32_t i = 0; i < samples_to_read; i++) {
        /* Get index from newest backwards */
        uint32_t src_idx = (g_acc_write_index - samples_to_read + i) & ACC_RING_BUFFER_MASK;
        /* Store in output buffer from oldest to newest */
        acc_data[i * 3 + 0] = g_acc_ring_buffer[src_idx * 3 + 0];
        acc_data[i * 3 + 1] = g_acc_ring_buffer[src_idx * 3 + 1];
        acc_data[i * 3 + 2] = g_acc_ring_buffer[src_idx * 3 + 2];
    }
    
    if (g_acc_buffer_mutex != NULL) {
        xSemaphoreGive(g_acc_buffer_mutex);
    }
    
    LOG_DEBUG("LSM6DS3TR: Read %lu samples from ring buffer (total: %lu)\r\n", 
              samples_to_read, total_samples);
    return (int32_t)samples_to_read;
}

/*******************************************************************************
 * @fn          uint32_t lsm6ds3tr_acc_buffer_get_count(void)
 *******************************************************************************
 * @brief       获取环形缓冲区中当前的样本总数
 * @return      uint32_t 缓冲区中的样本数（最大为ACC_RING_BUFFER_SIZE）
 *******************************************************************************/
uint32_t lsm6ds3tr_acc_buffer_get_count(void)
{
    return (g_acc_write_index > ACC_RING_BUFFER_SIZE) ? ACC_RING_BUFFER_SIZE : g_acc_write_index;
}

/*******************************************************************************
 * @fn          void lsm6ds3tr_acc_buffer_clear(void)
 *******************************************************************************
 * @brief       清空环形缓冲区
 * @note        在需要重新开始采集时调用（如PPG测量开始）
 *******************************************************************************/
void lsm6ds3tr_acc_buffer_clear(void)
{
    if (g_acc_buffer_mutex != NULL) {
        xSemaphoreTake(g_acc_buffer_mutex, portMAX_DELAY);
    }
    
    g_acc_write_index = 0;
    g_acc_read_index = 0;
    memset(g_acc_ring_buffer, 0, sizeof(g_acc_ring_buffer));
    
    if (g_acc_buffer_mutex != NULL) {
        xSemaphoreGive(g_acc_buffer_mutex);
    }
    
    LOG_DEBUG("LSM6DS3TR: ACC ring buffer cleared\r\n");
}

/* LSM6DS3TR睡眠功能实现 */
/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_sleep(void)
 *******************************************************************************
 * @brief       将LSM6DS3TR传感器置于睡眠模式
 * @details     配置LSM6DS3TR传感器进入低功耗睡眠模式
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_sleep(void)
{
    // 配置传感器进入睡眠模式
    // 使用陀螺仪睡眠模式设置
    uint8_t sleep_mode = 1; // 启用睡眠模式

    // 设置陀螺仪睡眠模式
    if (lsm6ds3tr_c_gy_sleep_mode_set(&dev_ctx, sleep_mode) != 0) {
        return -1; // 设置失败
    }

    // 可选：设置加速度计的低功耗模式
    // lsm6ds3tr_c_xl_power_mode_set(&dev_ctx, LSM6DS3TR_C_XL_PWR_MODE_LP);

    return 0; // 成功
}

