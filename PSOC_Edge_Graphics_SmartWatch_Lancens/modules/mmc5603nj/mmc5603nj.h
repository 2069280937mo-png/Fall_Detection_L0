/*******************************************************************************
* File Name        : mmc5603nj.h
*
* Description      : MMC5603NJ magnetometer driver header for PSOC Edge
*                    Based on eMAKER MMC5603NJ driver
*
* Related Document : MMC5603NJ Datasheet
*
********************************************************************************
* Copyright 2023-2025, PSOC Edge Project
*******************************************************************************/

#ifndef MMC5603NJ_H
#define MMC5603NJ_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "cy_scb_i2c.h"

/*******************************************************************************
* MMC5603NJ Register Definitions
*******************************************************************************/
// I2C Address
#define MMC5603NJ_DEFAULT_ADDRESS    (0x30)
#define MMC5603NJ_WHO_AM_I           (0x10)
#define MMC5603NJ_REG_ID             (0x39)

// Configuration Registers
#define MMC5603NJ_REG_ODR            (0x1A)
#define MMC5603NJ_REG_CONF0          (0x1B)
#define MMC5603NJ_REG_CONF1          (0x1C)
#define MMC5603NJ_REG_CONF2          (0x1D)

// Configuration Bits
#define MMC5603NJ_REG_CONF0_MEASM    (0x01)  // Measure magnetic field
#define MMC5603NJ_REG_CONF0_MEAST    (0x02)  // Measure temperature
#define MMC5603NJ_REG_CONF0_FREQ     (0x80)  // Auto mode frequency
#define MMC5603NJ_REG_CONF0_SR       (0x20)  // Set/Reset
#define MMC5603NJ_REG_CONF0_RESET    (0x10)  // Soft reset

#define MMC5603NJ_REG_CONF1_BW66     (0x00)  // Bandwidth 66Hz
#define MMC5603NJ_REG_CONF1_BW35     (0x01)  // Bandwidth 35Hz
#define MMC5603NJ_REG_CONF1_BW20     (0x02)  // Bandwidth 20Hz
#define MMC5603NJ_REG_CONF1_BW12     (0x03)  // Bandwidth 12Hz

#define MMC5603NJ_REG_CONF2_CMMEN    (0x10)  // Continuous mode enable

// Status Register Bits
#define MMC5603NJ_REG_STATUS_MEASM   (6)     // Magnetic measurement done bit
#define MMC5603NJ_REG_STATUS_MEAST   (7)     // Temperature measurement done bit

// Data Output Registers
#define MMC5603NJ_REG_XOUT0          (0x00)
#define MMC5603NJ_REG_XOUT1          (0x01)
#define MMC5603NJ_REG_XOUT2          (0x06)
#define MMC5603NJ_REG_YOUT0          (0x02)
#define MMC5603NJ_REG_YOUT1          (0x03)
#define MMC5603NJ_REG_YOUT2          (0x07)
#define MMC5603NJ_REG_ZOUT0          (0x04)
#define MMC5603NJ_REG_ZOUT1          (0x05)
#define MMC5603NJ_REG_ZOUT2          (0x08)
#define MMC5603NJ_REG_TOUT           (0x09)
#define MMC5603NJ_REG_STATUS1        (0x18)

/*******************************************************************************
* Data Structures
*******************************************************************************/
typedef struct {
    int32_t x;
    int32_t y;
    int32_t z;
} mmc5603nj_raw_data_t;

typedef struct {
    float x;
    float y;
    float z;
} mmc5603nj_mag_data_t;

/*******************************************************************************
* Function Declarations
*******************************************************************************/
/**
 * @brief Initialize MMC5603NJ sensor
 * @param i2c_context Pointer to I2C context (must be pre-initialized)
 * @return true if initialization successful, false otherwise
 */
bool mmc5603nj_init(cy_stc_scb_i2c_context_t *i2c_context);

/**
 * @brief Get WHO_AM_I register value
 * @return WHO_AM_I value (should be 0x10), or 0xFF on error
 */
uint8_t mmc5603nj_whoami(void);

/**
 * @brief Configure sensor for continuous mode
 * @param odr Output data rate value
 */
void mmc5603nj_setContinuousMode(uint8_t odr);

/**
 * @brief Get raw temperature value
 * @return Raw temperature value, or error codes (125-127) on failure
 */
uint8_t mmc5603nj_getRawTemp(void);

/**
 * @brief Get temperature in degrees Celsius
 * @return Temperature in °C
 */
float mmc5603nj_getTemp(void);

/**
 * @brief Get raw magnetic field data
 * @return Raw magnetic field data structure
 */
mmc5603nj_raw_data_t mmc5603nj_getRawMag(void);

/**
 * @brief Get magnetic field data in milli-Tesla
 * @return Magnetic field data in mT
 */
mmc5603nj_mag_data_t mmc5603nj_getMag(void);

/* Power management functions */
bool mmc5603nj_powerDown(void);

#ifdef __cplusplus
}
#endif

#endif /* MMC5603NJ_H */