#include "pxi_stm32f4_i2c.h"

// c
#include <string.h>


//============================================================================
// Definitions
//============================================================================
#define TIMEOUT_MS      (10 * 1000)


/* User can use this section to tailor I2Cx/I2Cx instance used and associated 
   resources */

//// I2C1
#define I2C1_CLK_ENABLE()               __HAL_RCC_I2C1_CLK_ENABLE()
#define I2C1_SDA_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define I2C1_SCL_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define I2C1_FORCE_RESET()              __HAL_RCC_I2C1_FORCE_RESET()
#define I2C1_RELEASE_RESET()            __HAL_RCC_I2C1_RELEASE_RESET()
#define I2C1_SCL_PIN                    GPIO_PIN_6
#define I2C1_SCL_GPIO_PORT              GPIOB
#define I2C1_SCL_AF                     GPIO_AF4_I2C1
#define I2C1_SDA_PIN                    GPIO_PIN_7
#define I2C1_SDA_GPIO_PORT              GPIOB
#define I2C1_SDA_AF                     GPIO_AF4_I2C1

//// I2C2
#define I2C2_CLK_ENABLE()               __HAL_RCC_I2C2_CLK_ENABLE()
#define I2C2_SDA_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define I2C2_SCL_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
#define I2C2_FORCE_RESET()              __HAL_RCC_I2C2_FORCE_RESET()
#define I2C2_RELEASE_RESET()            __HAL_RCC_I2C2_RELEASE_RESET()
#define I2C2_SCL_PIN                    GPIO_PIN_10
#define I2C2_SCL_GPIO_PORT              GPIOB
#define I2C2_SCL_AF                     GPIO_AF4_I2C2
#define I2C2_SDA_PIN                    GPIO_PIN_11
#define I2C2_SDA_GPIO_PORT              GPIOB
#define I2C2_SDA_AF                     GPIO_AF4_I2C2

//// I2C3
#define I2C3_CLK_ENABLE()               __HAL_RCC_I2C3_CLK_ENABLE()
#define I2C3_SDA_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOC_CLK_ENABLE()
#define I2C3_SCL_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()
#define I2C3_FORCE_RESET()              __HAL_RCC_I2C3_FORCE_RESET()
#define I2C3_RELEASE_RESET()            __HAL_RCC_I2C3_RELEASE_RESET()
#define I2C3_SCL_PIN                    GPIO_PIN_8
#define I2C3_SCL_GPIO_PORT              GPIOA
#define I2C3_SCL_AF                     GPIO_AF4_I2C3
#define I2C3_SDA_PIN                    GPIO_PIN_9
#define I2C3_SDA_GPIO_PORT              GPIOC
#define I2C3_SDA_AF                     GPIO_AF4_I2C3

//// General
#define I2C_GPIO_PULL                   GPIO_PULLUP
#define I2C_GPIO_SPEED                  GPIO_SPEED_FAST


typedef struct {
    
    void    (*clock_enable)(void);
    void    (*clock_disable)(void);
    
    GPIO_TypeDef    *scl_port;
    uint32_t        scl_pin;
    uint32_t        scl_alternate;
    
    GPIO_TypeDef    *sda_port;
    uint32_t        sda_pin;
    uint32_t        sda_alternate;
    
} msp_init_info;


//============================================================================
// Private functions
//============================================================================
static void i2c1_clock_enable(void)
{
    /* Enable GPIO TX/RX clock */
    I2C1_SCL_GPIO_CLK_ENABLE();
    I2C1_SDA_GPIO_CLK_ENABLE();
    /* Enable I2Cx clock */
    I2C1_CLK_ENABLE();
}

static void i2c1_clock_disable(void)
{
    I2C1_FORCE_RESET();
    I2C1_RELEASE_RESET();
}

static void i2c2_clock_enable(void)
{
    /* Enable GPIO TX/RX clock */
    I2C2_SCL_GPIO_CLK_ENABLE();
    I2C2_SDA_GPIO_CLK_ENABLE();
    /* Enable I2Cx clock */
    I2C2_CLK_ENABLE();
}

static void i2c2_clock_disable(void)
{
    I2C2_FORCE_RESET();
    I2C2_RELEASE_RESET();
}

static void i2c3_clock_enable(void)
{
    /* Enable GPIO TX/RX clock */
    I2C3_SCL_GPIO_CLK_ENABLE();
    I2C3_SDA_GPIO_CLK_ENABLE();
    /* Enable I2Cx clock */
    I2C3_CLK_ENABLE();
}

static void i2c3_clock_disable(void)
{
    I2C3_FORCE_RESET();
    I2C3_RELEASE_RESET();
}


//============================================================================
// Private variables
//============================================================================
static const msp_init_info MSP_INIT_INFO_LIST[] = {
    
    // I2C1
    {
        .clock_enable   = i2c1_clock_enable,
        .clock_disable  = i2c1_clock_disable,
        .scl_port       = I2C1_SCL_GPIO_PORT,
        .scl_pin        = I2C1_SCL_PIN,
        .scl_alternate  = I2C1_SCL_AF,
        .sda_port       = I2C1_SDA_GPIO_PORT,
        .sda_pin        = I2C1_SDA_PIN,
        .sda_alternate  = I2C1_SDA_AF,
    },
    
    // I2C2
    {
        .clock_enable   = i2c2_clock_enable,
        .clock_disable  = i2c2_clock_disable,
        .scl_port       = I2C2_SCL_GPIO_PORT,
        .scl_pin        = I2C2_SCL_PIN,
        .scl_alternate  = I2C2_SCL_AF,
        .sda_port       = I2C2_SDA_GPIO_PORT,
        .sda_pin        = I2C2_SDA_PIN,
        .sda_alternate  = I2C2_SDA_AF,
    },
    
    // I2C3
    {
        .clock_enable   = i2c3_clock_enable,
        .clock_disable  = i2c3_clock_disable,
        .scl_port       = I2C3_SCL_GPIO_PORT,
        .scl_pin        = I2C3_SCL_PIN,
        .scl_alternate  = I2C3_SCL_AF,
        .sda_port       = I2C3_SDA_GPIO_PORT,
        .sda_pin        = I2C3_SDA_PIN,
        .sda_alternate  = I2C3_SDA_AF,
    },
};

static I2C_HandleTypeDef        I2cHandle;
static bool                     _has_init = false;
static pxi_stm32f4_i2c_setting  _i2c_setting;


//============================================================================
// Public functions
//============================================================================
void pxi_stm32f4_i2c_default_setting(pxi_stm32f4_i2c_setting *i2c_setting)
{
    memset(i2c_setting, 0, sizeof(*i2c_setting));
    
    i2c_setting->instance   = PXI_STM32F4_I2C_INSTANCE_3;
    i2c_setting->output     = PXI_STM32F4_I2C_OUTPUT_OPEN_DRAIN;
    i2c_setting->frequency  = PXI_STM32F4_I2C_FREQUENCY_400K;
}

bool pxi_stm32f4_i2c_init(const pxi_stm32f4_i2c_setting *i2c_setting)
{
    I2C_TypeDef *instance = I2C3;
    
    _i2c_setting = *i2c_setting;
    
    switch (i2c_setting->instance)
    {
        case PXI_STM32F4_I2C_INSTANCE_1:
            instance  = I2C1;
            break;
        
        case PXI_STM32F4_I2C_INSTANCE_2:
            instance  = I2C2;
            break;
        
        case PXI_STM32F4_I2C_INSTANCE_3:
            instance  = I2C3;
            break;
        
        default:
            return false;
    }
    
    memset(&I2cHandle, 0, sizeof(I2cHandle));
    I2cHandle.Instance              = instance;
	I2cHandle.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
	I2cHandle.Init.ClockSpeed       = i2c_setting->frequency;		
	I2cHandle.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
	I2cHandle.Init.DutyCycle        = I2C_DUTYCYCLE_16_9;
	I2cHandle.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
	I2cHandle.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;
	I2cHandle.Init.OwnAddress1      = 0xFE;
	I2cHandle.Init.OwnAddress2      = 0xFE;
    
    if (HAL_I2C_Init(&I2cHandle) != HAL_OK)
        return false;
    
    _has_init = true;
    
    return true;
}

void pxi_stm32f4_i2c_deinit(void)
{
    HAL_I2C_DeInit(&I2cHandle);
    
    _has_init = false;
}

bool pxi_stm32f4_i2c_register(pxi_stm32f4_i2c *i2c, const pxi_stm32f4_i2c_config *i2c_config)
{
    memset(i2c, 0, sizeof(*i2c));
    
    i2c->config = *i2c_config;
    
    return true;
}

HAL_StatusTypeDef pxi_stm32f4_i2c_write(pxi_stm32f4_i2c *i2c, uint8_t addr, const uint8_t *data, size_t write_size)
{
    uint8_t write_buffer[PXI_STM32F4_I2C_MAX_SIZE + 1];
    
    if (!_has_init)
        return HAL_ERROR;
    if (write_size > PXI_STM32F4_I2C_MAX_SIZE)
        return HAL_ERROR;
    
    write_buffer[0] = addr;
    memcpy(&write_buffer[1], data, write_size);
    
    return HAL_I2C_Master_Transmit(&I2cHandle, (i2c->config.slave_addr << 1), write_buffer, (write_size + 1), TIMEOUT_MS);
}

HAL_StatusTypeDef pxi_stm32f4_i2c_read(pxi_stm32f4_i2c *i2c, uint8_t addr, uint8_t *data, size_t read_size)
{
    HAL_StatusTypeDef ret;
    
    if (!_has_init)
        return HAL_ERROR;
    if (read_size > PXI_STM32F4_I2C_MAX_SIZE)
        return HAL_ERROR;
    
    ret = HAL_I2C_Master_Transmit(&I2cHandle, (i2c->config.slave_addr << 1), &addr, 1, TIMEOUT_MS);
    if (ret != HAL_OK)
        return ret;
   
    return HAL_I2C_Master_Receive(&I2cHandle, (i2c->config.slave_addr << 1), data, read_size, TIMEOUT_MS);
}


//============================================================================
// Private MSP functions
//============================================================================
/**
 * @brief I2C MSP Initialization
 *        This function configures the hardware resources used in this example:
 *           - Peripheral's clock enable
 *           - Peripheral's GPIO Configuration
 *           - DMA configuration for transmission request by peripheral
 *           - NVIC configuration for DMA interrupt request enable
 * @param hi2c: I2C handle pointer
 * @retval None
 */
void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    const msp_init_info *msp_init_info = &MSP_INIT_INFO_LIST[_i2c_setting.instance];
    GPIO_InitTypeDef GPIO_InitStruct;
    uint32_t mode = GPIO_MODE_AF_OD;
    
    switch (_i2c_setting.output)
    {
        case PXI_STM32F4_I2C_OUTPUT_PUSH_PULL:
            mode = GPIO_MODE_AF_PP;
            break;
        
        case PXI_STM32F4_I2C_OUTPUT_OPEN_DRAIN:
        default:
            mode = GPIO_MODE_AF_OD;
            break;
    }
    
    /*##-1- Enable peripherals and GPIO Clocks #################################*/
    msp_init_info->clock_enable();
    
    /*##-2- Configure peripheral GPIO ##########################################*/
    /* I2C TX GPIO pin configuration  */
    GPIO_InitStruct.Mode        = mode;
    GPIO_InitStruct.Pull        = I2C_GPIO_PULL;
    GPIO_InitStruct.Speed       = I2C_GPIO_SPEED;
    GPIO_InitStruct.Pin         = msp_init_info->scl_pin;
    GPIO_InitStruct.Alternate   = msp_init_info->scl_alternate;
    
    HAL_GPIO_Init(msp_init_info->scl_port, &GPIO_InitStruct);
    
    /* I2C RX GPIO pin configuration  */
    GPIO_InitStruct.Pin         = msp_init_info->sda_pin;
    GPIO_InitStruct.Alternate   = msp_init_info->sda_alternate;
    
    HAL_GPIO_Init(msp_init_info->sda_port, &GPIO_InitStruct);
}

/**
 * @brief I2C MSP De-Initialization
 *        This function frees the hardware resources used in this example:
 *          - Disable the Peripheral's clock
 *          - Revert GPIO, DMA and NVIC configuration to their default state
 * @param hi2c: I2C handle pointer
 * @retval None
 */
void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
    const msp_init_info *msp_init_info = &MSP_INIT_INFO_LIST[_i2c_setting.instance];
    
    /*##-1- Reset peripherals ##################################################*/
    msp_init_info->clock_disable();
    
    /*##-2- Disable peripherals and GPIO Clocks ################################*/
    /* Configure I2C Tx as alternate function  */
    HAL_GPIO_DeInit(msp_init_info->scl_port, msp_init_info->scl_pin);
    /* Configure I2C Rx as alternate function  */
    HAL_GPIO_DeInit(msp_init_info->sda_port, msp_init_info->sda_pin);
}

