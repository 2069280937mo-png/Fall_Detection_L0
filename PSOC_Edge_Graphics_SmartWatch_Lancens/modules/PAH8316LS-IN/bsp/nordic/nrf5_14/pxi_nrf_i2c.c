/*============================================================================
*
* 1. Add header search path
*  \components_pxi\drivers_nrf\twi_master
*
* 2. Add bsp source files
*  \components_pxi\drivers_nrf\twi_master\nrf_drv_twi.c
*
============================================================================*/
#include "pxi_nrf_i2c.h"

#include <string.h>

// bsp
#include <boards.h>
#include <nrf_drv_twi.h>
#include <nrf_gpio.h>

//============================================================================
// Macro
//============================================================================
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof(arr[0]))
#endif

//============================================================================
// Definitions
//============================================================================
#define TWI_INSTANCE_ID 0

#define SCL_PIN ARDUINO_SCL_PIN
#define SDA_PIN ARDUINO_SDA_PIN

//============================================================================
// Private global variables
//============================================================================
static const nrf_drv_twi_t m_twi = NRF_DRV_TWI_INSTANCE(TWI_INSTANCE_ID);
static bool m_has_init = false;

//============================================================================
// Private functions
//============================================================================
static nrf_twi_frequency_t to_nrf_twi_frequency_t(pxi_nrf_i2c_frequency frequency)
{
    nrf_twi_frequency_t twi_frequency_t;
    
    switch (frequency)
    {
        case PXI_NRF_I2C_FREQUENCY_100K:
            twi_frequency_t = NRF_TWI_FREQ_100K;
            break;
        
        case PXI_NRF_I2C_FREQUENCY_250K:
            twi_frequency_t = NRF_TWI_FREQ_250K;
            break;
        
        default:
        case PXI_NRF_I2C_FREQUENCY_400K:
            twi_frequency_t = NRF_TWI_FREQ_400K;
            break;
    }
    
    return twi_frequency_t;
}

static nrf_gpio_pin_pull_t to_nrf_gpio_pin_pull_t(pxi_nrf_i2c_pin_pull pin_pull)
{
    nrf_gpio_pin_pull_t gpio_pin_pull;
    
    switch (pin_pull)
    {
        case PXI_NRF_I2C_PIN_PULLDOWN:
            gpio_pin_pull = NRF_GPIO_PIN_PULLDOWN;
            break;
        
        case PXI_NRF_I2C_PIN_PULLUP:
            gpio_pin_pull = NRF_GPIO_PIN_PULLUP;
            break;
        
        default:
            gpio_pin_pull = NRF_GPIO_PIN_NOPULL;
            break;
    }
    
    return gpio_pin_pull;
}

//============================================================================
// Public functions
//============================================================================
void pxi_nrf_i2c_get_default_setting(pxi_nrf_i2c_setting *i2c_setting)
{
    if (!i2c_setting)
        return;
    
    memset(i2c_setting, 0, sizeof(*i2c_setting));
    i2c_setting->frequency = PXI_NRF_I2C_FREQUENCY_400K;
    i2c_setting->pin_pull = PXI_NRF_I2C_PIN_PULLUP;
}

ret_code_t pxi_nrf_i2c_init(const pxi_nrf_i2c_setting *i2c_setting)
{
    ret_code_t err_code = 0;
    nrf_twi_frequency_t frequency = to_nrf_twi_frequency_t(i2c_setting->frequency);
    
    const nrf_drv_twi_config_t config = {
        .scl                = SCL_PIN,
        .sda                = SDA_PIN,
        .frequency          = frequency,
        .interrupt_priority = APP_IRQ_PRIORITY_HIGH
    };
    
    err_code = nrf_drv_twi_init(&m_twi, &config, NULL, NULL);
    if (err_code != NRF_SUCCESS)
        return err_code;
    
    nrf_drv_twi_enable(&m_twi);
    
    nrf_gpio_pin_pull_t pull_config = to_nrf_gpio_pin_pull_t(i2c_setting->pin_pull);
//    nrf_gpio_cfg_input(SCL_PIN, pull_config);
//    nrf_gpio_cfg_input(SDA_PIN, pull_config);
    
    m_has_init = true;

	return NRF_SUCCESS;
}

void pxi_nrf_i2c_deinit(void)
{
    nrf_drv_twi_uninit(&m_twi);
    
    m_has_init = false;
}

bool pxi_nrf_i2c_register(pxi_nrf_i2c *i2c, const pxi_nrf_i2c_config *i2c_config)
{
    memset(i2c, 0, sizeof(*i2c));
    
    i2c->config = *i2c_config;
    
    return true;
}

ret_code_t pxi_nrf_i2c_write(/*pxi_nrf_i2c *i2c,*/uint8_t slave_address, uint8_t addr, const uint8_t *data, size_t write_size)
{
    ret_code_t err_code;
    static uint8_t write_buffer[PXI_NRF_I2C_MAX_COMM_SIZE + 1];
    
    if (!m_has_init)
        return NRF_ERROR_INVALID_STATE;
    if (write_size > PXI_NRF_I2C_MAX_COMM_SIZE)
        return NRF_ERROR_INVALID_LENGTH;
    
    write_buffer[0] = addr;
    memcpy(&write_buffer[1], data, write_size);

    err_code = nrf_drv_twi_tx(&m_twi, slave_address/*i2c->config.slave_addr*/, write_buffer, (uint8_t)write_size + 1, false);
    return err_code;
}

ret_code_t pxi_nrf_i2c_read(/*pxi_nrf_i2c *i2c,*/uint8_t slave_address, uint8_t addr, uint8_t *data, size_t read_size)
{
    ret_code_t err_code;
    
    if (!m_has_init)
        return NRF_ERROR_INVALID_STATE;
    if (read_size > PXI_NRF_I2C_MAX_COMM_SIZE)
        return NRF_ERROR_INVALID_LENGTH;
    
    err_code = nrf_drv_twi_tx(&m_twi, slave_address/*i2c->config.slave_addr*/, &addr, 1, true);
    if (err_code != NRF_SUCCESS)
        return err_code;
    err_code = nrf_drv_twi_rx(&m_twi, slave_address/*i2c->config.slave_addr*/, data, (uint8_t)read_size);
    if (err_code != NRF_SUCCESS)
        return err_code;
    
    return err_code;
}

ret_code_t pxi_nrf_i2c_831x_write( uint8_t addr, const uint8_t *data, size_t write_size)
{
    ret_code_t err_code;
    static uint8_t write_buffer[PXI_NRF_I2C_MAX_COMM_SIZE + 1];
    
    if (!m_has_init)
        return NRF_ERROR_INVALID_STATE;
    if (write_size > PXI_NRF_I2C_MAX_COMM_SIZE)
        return NRF_ERROR_INVALID_LENGTH;
    
    write_buffer[0] = addr;
    memcpy(&write_buffer[1], data, write_size);

    err_code = nrf_drv_twi_tx(&m_twi, 0x40, write_buffer, (uint8_t)write_size + 1, false);
    return err_code;
}

ret_code_t pxi_nrf_i2c_831x_read( uint8_t addr, uint8_t *data, size_t read_size)
{
    ret_code_t err_code;
    
    if (!m_has_init)
        return NRF_ERROR_INVALID_STATE;
    if (read_size > PXI_NRF_I2C_MAX_COMM_SIZE)
        return NRF_ERROR_INVALID_LENGTH;
    
    err_code = nrf_drv_twi_tx(&m_twi, 0x40, &addr, 1, true);
    if (err_code != NRF_SUCCESS)
        return err_code;
    err_code = nrf_drv_twi_rx(&m_twi, 0x40, data, (uint8_t)read_size);
    if (err_code != NRF_SUCCESS)
        return err_code;
    
    return err_code;
}