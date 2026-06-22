#include "lsm6ds3tr_adapter.h"
#include "cy_scb_i2c.h"
#include "cybsp.h"

/* 使用专用I2C上下文，用于与显示屏、MMC5603NJ等使用相同I2C总线的设备通信 */
extern cy_stc_scb_i2c_context_t disp_sensor_i2c_context;

uint32_t Sensor_I2C_Write(uint8_t i2c_addr, uint8_t reg,
                    const uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    // 添加调试信息
    #ifdef DEBUG_LSM6DS3TR_I2C
    printf("[DEBUG] LSM6DS3TR I2C Write: addr=0x%02X, reg=0x%02X, size=%d\r\n", i2c_addr, reg, size);
    #endif

    status = Cy_SCB_I2C_MasterSendStart(CYBSP_I2C_CONTROLLER_HW,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &disp_sensor_i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_I2C_CONTROLLER_HW, reg,
                    timeoutMs, &disp_sensor_i2c_context);

        for (uint16_t i = 0; i < size && CY_SCB_I2C_SUCCESS == status; i++)
        {
            status = Cy_SCB_I2C_MasterWriteByte(CYBSP_I2C_CONTROLLER_HW, bufp[i],
                     timeoutMs, &disp_sensor_i2c_context);
        }
    }

    // 确保总是发送停止条件
    Cy_SCB_I2C_MasterSendStop(CYBSP_I2C_CONTROLLER_HW, timeoutMs,
            &disp_sensor_i2c_context);

    return status;
}

uint32_t Sensor_I2C_Read(uint8_t i2c_addr, uint8_t reg,
                    uint8_t *bufp, uint16_t size, uint16_t timeoutMs)
{
    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_ACK;
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;

    // 添加调试信息
    #ifdef DEBUG_LSM6DS3TR_I2C
    printf("[DEBUG] LSM6DS3TR I2C Read: addr=0x%02X, reg=0x%02X, size=%d\r\n", i2c_addr, reg, size);
    #endif

    // 发送开始条件和设备地址（写）
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_I2C_CONTROLLER_HW,
        i2c_addr, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &disp_sensor_i2c_context);
    
    if (CY_SCB_I2C_SUCCESS != status) {
        goto sensor_i2c_error;
    }

    // 发送寄存器地址
    status = Cy_SCB_I2C_MasterWriteByte(CYBSP_I2C_CONTROLLER_HW, reg,
            timeoutMs, &disp_sensor_i2c_context);
    
    if (CY_SCB_I2C_SUCCESS != status) {
        goto sensor_i2c_error;
    }

    // 发送重新开始条件和设备地址（读）
    status = Cy_SCB_I2C_MasterSendReStart(CYBSP_I2C_CONTROLLER_HW,
        i2c_addr, CY_SCB_I2C_READ_XFER, timeoutMs,
        &disp_sensor_i2c_context);

    if (CY_SCB_I2C_SUCCESS == status)
    {
        for (uint16_t i = 0; i < size && CY_SCB_I2C_SUCCESS == status; i++)
        {
            if (i == size - 1)
            {
                ack = CY_SCB_I2C_NAK;  // 最后一个字节发送NAK
            }
            status = Cy_SCB_I2C_MasterReadByte(CYBSP_I2C_CONTROLLER_HW,
                    ack, &bufp[i], timeoutMs, &disp_sensor_i2c_context);
            Cy_SysLib_Delay(1);
        }
    }

sensor_i2c_error:
    Cy_SCB_I2C_MasterSendStop(CYBSP_I2C_CONTROLLER_HW, timeoutMs,
                             &disp_sensor_i2c_context);
    return status;
}

/*******************************************************************************
* Function Name: lsm6ds3tr_c_hia_init
********************************************************************************
* Summary:
* LSM6DS3TR-C六轴IMU初始化函数，包含P9[1]中断引脚配置
*
* Return:
*  void
*
*******************************************************************************/
