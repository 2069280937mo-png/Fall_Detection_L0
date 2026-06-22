/*============================================================================
* To enable i2c
*
* 1. Open "nrf_drv_config.h"
* #define TWI0_ENABLED 1
*
* 2. Add header search path
*  \components_pxi\drivers_nrf\twi_master
*  \components_pxi\libraries\twi
*
* 3. Add bsp source files
*  \components_pxi\drivers_nrf\twi_master\nrf_drv_twi.c
*  \components_pxi\libraries\twi\app_twi.c
*
============================================================================*/

#include "pxi_nrf_i2c.h"

#include <string.h>

// bsp
#include <nrf_drv_config.h>
#include <nrf_gpio.h>
#include <app_twi.h>
#include <app_util_platform.h>


//============================================================================
// Macro
//============================================================================
#define ARRAY_SIZE(arr)         (sizeof(arr) / sizeof(arr[0]))


//============================================================================
// Definitions
//============================================================================
#define SCL_PIN                     TWI0_CONFIG_SCL
#define SDA_PIN                     TWI0_CONFIG_SDA
#define MAX_PENDING_TRANSACTIONS    5
    

//============================================================================
// Private global variables
//============================================================================
static app_twi_t m_app_twi = APP_TWI_INSTANCE(0);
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
    
    APP_TWI_INIT(&m_app_twi, &config, MAX_PENDING_TRANSACTIONS, err_code);
    if (err_code != NRF_SUCCESS)
        return err_code;
    
    nrf_gpio_pin_pull_t pull_config = to_nrf_gpio_pin_pull_t(i2c_setting->pin_pull);
    nrf_gpio_cfg_input(SCL_PIN, pull_config);
    nrf_gpio_cfg_input(SDA_PIN, pull_config);
    
    m_has_init = true;

	return NRF_SUCCESS;
}

void pxi_nrf_i2c_deinit(void)
{
    app_twi_uninit(&m_app_twi);
    
    m_has_init = false;
}

bool pxi_nrf_i2c_register(pxi_nrf_i2c *i2c, const pxi_nrf_i2c_config *i2c_config)
{
    memset(i2c, 0, sizeof(*i2c));
    
    i2c->config = *i2c_config;
    
    return true;
}

ret_code_t pxi_nrf_i2c_write(pxi_nrf_i2c *i2c, uint8_t addr, const uint8_t *data, size_t write_size)
{
    static uint8_t write_buffer[PXI_NRF_I2C_MAX_COMM_SIZE];
    
    if (!m_has_init)
        return NRF_ERROR_INVALID_STATE;
    if (write_size > sizeof(write_buffer))
        return NRF_ERROR_INVALID_LENGTH;
    
    write_buffer[0] = addr;
    memcpy(&write_buffer[1], data, write_size);
    
    app_twi_transfer_t const cfg_transfers[] = {
        APP_TWI_WRITE(i2c->config.slave_addr, write_buffer, write_size + 1, 0),
    };
 
    return app_twi_perform(&m_app_twi, cfg_transfers, ARRAY_SIZE(cfg_transfers), NULL);
}

ret_code_t pxi_nrf_i2c_read(pxi_nrf_i2c *i2c, uint8_t addr, uint8_t *data, size_t read_size)
{
    if (!m_has_init)
        return NRF_ERROR_INVALID_STATE;
    if (read_size > PXI_NRF_I2C_MAX_COMM_SIZE)
        return NRF_ERROR_INVALID_LENGTH;
    
    app_twi_transfer_t const cfg_transfers[] = {
        APP_TWI_WRITE(i2c->config.slave_addr, &addr, 1, 0),
        APP_TWI_READ(i2c->config.slave_addr, data, read_size, 0),
    };
    
    return app_twi_perform(&m_app_twi, cfg_transfers, ARRAY_SIZE(cfg_transfers), NULL);
}



