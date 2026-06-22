/*******************************************************************************
* File Name        : mmc5603nj.c
*
* Description      : MMC5603NJ magnetometer driver implementation for PSOC Edge
*                    Based on eMAKER MMC5603NJ driver
*
* Related Document : MMC5603NJ Datasheet
*
********************************************************************************
* Copyright 2023-2025, PSOC Edge Project
*******************************************************************************/

#include "mmc5603nj.h"
#include "cy_pdl.h"
#include "cy_syslib.h"
#include "cy_scb_i2c.h"
#include "cycfg_peripherals.h"

/*******************************************************************************
* Local Variables
*******************************************************************************/
static cy_stc_scb_i2c_context_t *g_mmc5603nj_i2c_context = NULL;
static bool mmc5603nj_initialized = false;

/*******************************************************************************
* Local Function Prototypes
*******************************************************************************/
static cy_en_scb_i2c_status_t mmc5603nj_i2c_write(uint8_t reg_addr,
                                                   const uint8_t *data,
                                                   uint16_t length);
static cy_en_scb_i2c_status_t mmc5603nj_i2c_read(uint8_t reg_addr,
                                                  uint8_t *data,
                                                  uint16_t length);

/*******************************************************************************
* Local Functions
*******************************************************************************/


/**
 * @brief Write data to MMC5603NJ register via I2C
 */
static cy_en_scb_i2c_status_t mmc5603nj_i2c_write(uint8_t reg_addr,
                                                   const uint8_t *data,
                                                   uint16_t length)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;
    uint16_t timeout_ms = 1000;

    // Send START + slave address + write bit
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_I2C_CONTROLLER_HW,
                                        MMC5603NJ_DEFAULT_ADDRESS,
                                        CY_SCB_I2C_WRITE_XFER,
                                        timeout_ms,
                                        g_mmc5603nj_i2c_context);

    if (status != CY_SCB_I2C_SUCCESS) {
        goto error_exit;
    }

    // Send register address
    status = Cy_SCB_I2C_MasterWriteByte(CYBSP_I2C_CONTROLLER_HW,
                                        reg_addr,
                                        timeout_ms,
                                        g_mmc5603nj_i2c_context);

    if (status != CY_SCB_I2C_SUCCESS) {
        goto error_exit;
    }

    // Send data bytes
    for (uint16_t i = 0; i < length && status == CY_SCB_I2C_SUCCESS; i++) {
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_I2C_CONTROLLER_HW,
                                            data[i],
                                            timeout_ms,
                                            g_mmc5603nj_i2c_context);
    }

error_exit:
    // Send STOP
    Cy_SCB_I2C_MasterSendStop(CYBSP_I2C_CONTROLLER_HW,
                              timeout_ms,
                              g_mmc5603nj_i2c_context);

    return status;
}

/**
 * @brief Read data from MMC5603NJ register via I2C
 */
static cy_en_scb_i2c_status_t mmc5603nj_i2c_read(uint8_t reg_addr,
                                                  uint8_t *data,
                                                  uint16_t length)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;
    cy_en_scb_i2c_command_t ack = CY_SCB_I2C_ACK;
    uint16_t timeout_ms = 1000;

    if (data == NULL || length == 0) {
        return CY_SCB_I2C_BAD_PARAM;
    }

    // Send START + slave address + write bit
    status = Cy_SCB_I2C_MasterSendStart(CYBSP_I2C_CONTROLLER_HW,
                                        MMC5603NJ_DEFAULT_ADDRESS,
                                        CY_SCB_I2C_WRITE_XFER,
                                        timeout_ms,
                                        g_mmc5603nj_i2c_context);

    if (status != CY_SCB_I2C_SUCCESS) {
        goto error_exit;
    }

    // Send register address
    status = Cy_SCB_I2C_MasterWriteByte(CYBSP_I2C_CONTROLLER_HW,
                                        reg_addr,
                                        timeout_ms,
                                        g_mmc5603nj_i2c_context);

    if (status != CY_SCB_I2C_SUCCESS) {
        goto error_exit;
    }

    // Send RESTART + slave address + read bit
    status = Cy_SCB_I2C_MasterSendReStart(CYBSP_I2C_CONTROLLER_HW,
                                          MMC5603NJ_DEFAULT_ADDRESS,
                                          CY_SCB_I2C_READ_XFER,
                                          timeout_ms,
                                          g_mmc5603nj_i2c_context);

    if (status != CY_SCB_I2C_SUCCESS) {
        goto error_exit;
    }

    // Read data bytes
    for (uint16_t i = 0; i < length && status == CY_SCB_I2C_SUCCESS; i++) {
        if (i == (length - 1)) {
            ack = CY_SCB_I2C_NAK;  // NACK on last byte
        }

        status = Cy_SCB_I2C_MasterReadByte(CYBSP_I2C_CONTROLLER_HW,
                                           ack,
                                           &data[i],
                                           timeout_ms,
                                           g_mmc5603nj_i2c_context);
    }

error_exit:
    // Send STOP
    Cy_SCB_I2C_MasterSendStop(CYBSP_I2C_CONTROLLER_HW,
                              timeout_ms,
                              g_mmc5603nj_i2c_context);

    return status;
}

/*******************************************************************************
* Public Functions
*******************************************************************************/

bool mmc5603nj_init(cy_stc_scb_i2c_context_t *i2c_context)
{
    uint8_t who_am_i;

    if (i2c_context == NULL) {
        return false;
    }

    // Store the I2C context pointer
    g_mmc5603nj_i2c_context = i2c_context;
    mmc5603nj_initialized = true;

    // Check WHO_AM_I register
    who_am_i = mmc5603nj_whoami();
    if (who_am_i != MMC5603NJ_WHO_AM_I) {
        return false;
    }

    // Optional: Perform soft reset
    // uint8_t reset_cmd = MMC5603NJ_REG_CONF0_RESET | MMC5603NJ_REG_CONF0_SR;
    // mmc5603nj_i2c_write(MMC5603NJ_REG_CONF0, &reset_cmd, 1);
    // Cy_SysLib_Delay(10);

    return true;
}

uint8_t mmc5603nj_whoami(void)
{
    uint8_t who_am_i = 0xFF;

    if (mmc5603nj_i2c_read(MMC5603NJ_REG_ID, &who_am_i, 1) != CY_SCB_I2C_SUCCESS) {
        return 0xFF;
    }

    return who_am_i;
}

void mmc5603nj_setContinuousMode(uint8_t odr)
{
    uint8_t reg_value;

    // Set output data rate
    mmc5603nj_i2c_write(MMC5603NJ_REG_ODR, &odr, 1);

    // Configure CONF0: Auto mode frequency + Set/Reset
    reg_value = MMC5603NJ_REG_CONF0_FREQ | MMC5603NJ_REG_CONF0_SR;
    mmc5603nj_i2c_write(MMC5603NJ_REG_CONF0, &reg_value, 1);

    // Configure CONF1: Bandwidth
    reg_value = MMC5603NJ_REG_CONF1_BW12;
    mmc5603nj_i2c_write(MMC5603NJ_REG_CONF1, &reg_value, 1);

    // Configure CONF2: Enable continuous mode
    reg_value = MMC5603NJ_REG_CONF2_CMMEN;
    mmc5603nj_i2c_write(MMC5603NJ_REG_CONF2, &reg_value, 1);
}

uint8_t mmc5603nj_getRawTemp(void)
{
    uint8_t temp_data = 0;
    uint8_t status = 0;
    uint8_t retry_count = 0;
    const uint8_t max_retries = 5;

    // Trigger temperature measurement
    uint8_t measure_cmd = MMC5603NJ_REG_CONF0_MEAST;
    if (mmc5603nj_i2c_write(MMC5603NJ_REG_CONF0, &measure_cmd, 1) != CY_SCB_I2C_SUCCESS) {
        return 127;  // Error code
    }

    // Wait for measurement completion
    do {
        Cy_SysLib_Delay(5);
        if (mmc5603nj_i2c_read(MMC5603NJ_REG_STATUS1, &status, 1) != CY_SCB_I2C_SUCCESS) {
            return 126;  // Error code
        }
        retry_count++;
    } while (!(status & (1 << MMC5603NJ_REG_STATUS_MEAST)) && retry_count < max_retries);

    if (retry_count >= max_retries) {
        return 125;  // Timeout error
    }

    // Read temperature data
    if (mmc5603nj_i2c_read(MMC5603NJ_REG_TOUT, &temp_data, 1) != CY_SCB_I2C_SUCCESS) {
        return 124;  // Read error
    }

    return temp_data;
}

float mmc5603nj_getTemp(void)
{
    uint8_t raw_temp = mmc5603nj_getRawTemp();

    // Check for error codes
    if (raw_temp >= 124) {
        return -999.0f;  // Error indicator
    }

    // Convert to temperature in degrees Celsius
    return (float)raw_temp * 0.8f - 75.0f;
}

mmc5603nj_raw_data_t mmc5603nj_getRawMag(void)
{
    uint8_t mag_data[9];
    uint8_t status = 0;
    uint8_t retry_count = 0;
    const uint8_t max_retries = 5;
    mmc5603nj_raw_data_t raw_mag = {-9999, -9999, -9999};  // Error values

    // Trigger magnetic field measurement
    uint8_t measure_cmd = MMC5603NJ_REG_CONF0_MEASM;
    if (mmc5603nj_i2c_write(MMC5603NJ_REG_CONF0, &measure_cmd, 1) != CY_SCB_I2C_SUCCESS) {
        return raw_mag;
    }

    // Wait for measurement completion
    do {
        Cy_SysLib_Delay(5);
        if (mmc5603nj_i2c_read(MMC5603NJ_REG_STATUS1, &status, 1) != CY_SCB_I2C_SUCCESS) {
            return raw_mag;
        }
        retry_count++;
    } while (!(status & (1 << MMC5603NJ_REG_STATUS_MEASM)) && retry_count < max_retries);

    if (retry_count >= max_retries) {
        return raw_mag;  // Timeout
    }

    // Read magnetic field data (9 bytes starting from XOUT0)
    if (mmc5603nj_i2c_read(MMC5603NJ_REG_XOUT0, mag_data, 9) == CY_SCB_I2C_SUCCESS) {
        // Combine data bytes to form 20-bit values
        raw_mag.x = ((uint32_t)mag_data[0] << 12) | ((uint32_t)mag_data[1] << 4) | (mag_data[6] >> 4);
        raw_mag.y = ((uint32_t)mag_data[2] << 12) | ((uint32_t)mag_data[3] << 4) | (mag_data[7] >> 4);
        raw_mag.z = ((uint32_t)mag_data[4] << 12) | ((uint32_t)mag_data[5] << 4) | (mag_data[8] >> 4);

        // Convert from unsigned 20-bit to signed values
        raw_mag.x -= (1 << 19);
        raw_mag.y -= (1 << 19);
        raw_mag.z -= (1 << 19);
    }

    return raw_mag;
}

mmc5603nj_mag_data_t mmc5603nj_getMag(void)
{
    mmc5603nj_raw_data_t raw_mag = mmc5603nj_getRawMag();
    mmc5603nj_mag_data_t mag_data = {0.0f, 0.0f, 0.0f};

    // Check for error values
    if (raw_mag.x == -9999 || raw_mag.y == -9999 || raw_mag.z == -9999) {
        mag_data.x = -999.0f;
        mag_data.y = -999.0f;
        mag_data.z = -999.0f;
        return mag_data;
    }

    // Convert to milli-Tesla (mT)
    // LSB sensitivity: 0.0625 mT
    mag_data.x = (float)raw_mag.x * 0.0625f;
    mag_data.y = (float)raw_mag.y * 0.0625f;
    mag_data.z = (float)raw_mag.z * 0.0625f;

    return mag_data;
}

/**
 * @brief Power down MMC5603NJ magnetometer
 * @details Sets the sensor to a low power state by disabling continuous measurement mode
 * @return true if power down was successful, false otherwise
 */
bool mmc5603nj_powerDown(void)
{
    uint8_t reg_value;

    // To power down, we need to disable continuous measurement mode
    // by clearing the CMMEN bit in CONF2 register
    reg_value = 0;  // Clear all bits to disable continuous mode
    if (mmc5603nj_i2c_write(MMC5603NJ_REG_CONF2, &reg_value, 1) != CY_SCB_I2C_SUCCESS) {
        return false;
    }

    // Optionally, we can also disable the frequency setting in CONF0
    reg_value = 0;  // Clear all bits in CONF0
    if (mmc5603nj_i2c_write(MMC5603NJ_REG_CONF0, &reg_value, 1) != CY_SCB_I2C_SUCCESS) {
        return false;
    }

    return true;
}