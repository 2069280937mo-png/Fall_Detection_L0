#include "pxi_stm32f4_spi.h"

// c
#include <string.h>


//============================================================================
// Macro
//============================================================================
#ifndef PXI_SET_BIT
#   define PXI_SET_BIT(var,pos)     ((var) |= (1 << (pos)))
#endif

#ifndef PXI_CLEAR_BIT
#   define PXI_CLEAR_BIT(var,pos)   ((var) &= ~(1 << (pos)))
#endif


//============================================================================
// Definitions
//============================================================================
#define TIMEOUT_MS      (10 * 1000)

//// SPI1
#define SPI1_CLK_ENABLE()                __HAL_RCC_SPI1_CLK_ENABLE()
#define SPI1_SCK_GPIO_CLK_ENABLE()       __HAL_RCC_GPIOA_CLK_ENABLE()
#define SPI1_MISO_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()
#define SPI1_MOSI_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOA_CLK_ENABLE()
#define SPI1_FORCE_RESET()               __HAL_RCC_SPI1_FORCE_RESET()
#define SPI1_RELEASE_RESET()             __HAL_RCC_SPI1_RELEASE_RESET()
#define SPI1_SCK_PIN                     GPIO_PIN_5
#define SPI1_SCK_GPIO_PORT               GPIOA
#define SPI1_SCK_AF                      GPIO_AF5_SPI4
#define SPI1_MISO_PIN                    GPIO_PIN_6
#define SPI1_MISO_GPIO_PORT              GPIOA
#define SPI1_MISO_AF                     GPIO_AF5_SPI4
#define SPI1_MOSI_PIN                    GPIO_PIN_7
#define SPI1_MOSI_GPIO_PORT              GPIOA
#define SPI1_MOSI_AF                     GPIO_AF5_SPI4

//// SPI2
#define SPI2_CLK_ENABLE()                __HAL_RCC_SPI2_CLK_ENABLE()
#define SPI2_SCK_GPIO_CLK_ENABLE()       __HAL_RCC_GPIOB_CLK_ENABLE()
#define SPI2_MISO_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOC_CLK_ENABLE()
#define SPI2_MOSI_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOC_CLK_ENABLE()
#define SPI2_FORCE_RESET()               __HAL_RCC_SPI2_FORCE_RESET()
#define SPI2_RELEASE_RESET()             __HAL_RCC_SPI2_RELEASE_RESET()
#define SPI2_SCK_PIN                     GPIO_PIN_10
#define SPI2_SCK_GPIO_PORT               GPIOB
#define SPI2_SCK_AF                      GPIO_AF5_SPI2
#define SPI2_MISO_PIN                    GPIO_PIN_2
#define SPI2_MISO_GPIO_PORT              GPIOC
#define SPI2_MISO_AF                     GPIO_AF5_SPI2
#define SPI2_MOSI_PIN                    GPIO_PIN_3
#define SPI2_MOSI_GPIO_PORT              GPIOC
#define SPI2_MOSI_AF                     GPIO_AF5_SPI2

////// SPI3
//#define SPI3_CLK_ENABLE()                __HAL_RCC_SPI3_CLK_ENABLE()
//#define SPI3_SCK_GPIO_CLK_ENABLE()       __HAL_RCC_GPIOB_CLK_ENABLE()
//#define SPI3_MISO_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
//#define SPI3_MOSI_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOB_CLK_ENABLE()
//#define SPI3_FORCE_RESET()               __HAL_RCC_SPI3_FORCE_RESET()
//#define SPI3_RELEASE_RESET()             __HAL_RCC_SPI3_RELEASE_RESET()
//#define SPI3_SCK_PIN                     GPIO_PIN_3
//#define SPI3_SCK_GPIO_PORT               GPIOB
//#define SPI3_SCK_AF                      GPIO_AF5_SPI3
//#define SPI3_MISO_PIN                    GPIO_PIN_4
//#define SPI3_MISO_GPIO_PORT              GPIOB
//#define SPI3_MISO_AF                     GPIO_AF5_SPI3
//#define SPI3_MOSI_PIN                    GPIO_PIN_5
//#define SPI3_MOSI_GPIO_PORT              GPIOB
//#define SPI3_MOSI_AF                     GPIO_AF5_SPI3

//// SPI4
#define SPI4_CLK_ENABLE()                __HAL_RCC_SPI4_CLK_ENABLE()
#define SPI4_SCK_GPIO_CLK_ENABLE()       __HAL_RCC_GPIOE_CLK_ENABLE()
#define SPI4_MISO_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOE_CLK_ENABLE()
#define SPI4_MOSI_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOE_CLK_ENABLE()
#define SPI4_FORCE_RESET()               __HAL_RCC_SPI4_FORCE_RESET()
#define SPI4_RELEASE_RESET()             __HAL_RCC_SPI4_RELEASE_RESET()
#define SPI4_SCK_PIN                     GPIO_PIN_2
#define SPI4_SCK_GPIO_PORT               GPIOE
#define SPI4_SCK_AF                      GPIO_AF5_SPI4
#define SPI4_MISO_PIN                    GPIO_PIN_5
#define SPI4_MISO_GPIO_PORT              GPIOE
#define SPI4_MISO_AF                     GPIO_AF5_SPI4
#define SPI4_MOSI_PIN                    GPIO_PIN_6
#define SPI4_MOSI_GPIO_PORT              GPIOE
#define SPI4_MOSI_AF                     GPIO_AF5_SPI4

//// SPIx
//#define SPIx_CLK_ENABLE()                __HAL_RCC_SPIx_CLK_ENABLE()
//#define SPIx_SCK_GPIO_CLK_ENABLE()       __HAL_RCC_GPIOx_CLK_ENABLE()
//#define SPIx_MISO_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOx_CLK_ENABLE()
//#define SPIx_MOSI_GPIO_CLK_ENABLE()      __HAL_RCC_GPIOx_CLK_ENABLE()
//#define SPIx_FORCE_RESET()               __HAL_RCC_SPIx_FORCE_RESET()
//#define SPIx_RELEASE_RESET()             __HAL_RCC_SPIx_RELEASE_RESET()
//#define SPIx_SCK_PIN                     GPIO_PIN_x
//#define SPIx_SCK_GPIO_PORT               GPIOx
//#define SPIx_SCK_AF                      GPIO_AF5_SPIx
//#define SPIx_MISO_PIN                    GPIO_PIN_x
//#define SPIx_MISO_GPIO_PORT              GPIOx
//#define SPIx_MISO_AF                     GPIO_AF5_SPIx
//#define SPIx_MOSI_PIN                    GPIO_PIN_x
//#define SPIx_MOSI_GPIO_PORT              GPIOx
//#define SPIx_MOSI_AF                     GPIO_AF5_SPIx


//============================================================================
// Private variables
//============================================================================
static bool                     _has_init = false;
static pxi_stm32f4_spi_setting  _spi_setting;
static SPI_HandleTypeDef        _spi_handle;


//============================================================================
// Private functions
//============================================================================
static void _csn_init(pxi_stm32f4_spi_csn csn)
{
    GPIO_InitTypeDef   GPIO_InitStructure;
    
    switch (csn)
    {
        case PXI_STM32F4_SPI_CSN_PC13:
            {
                /* Enable GPIO clock */
                __GPIOC_CLK_ENABLE();
                
                /* Configure pin as input floating */
                GPIO_InitStructure.Mode     = GPIO_MODE_OUTPUT_PP;	
                GPIO_InitStructure.Pull     = GPIO_PULLUP;
                GPIO_InitStructure.Speed    = GPIO_SPEED_HIGH;
                GPIO_InitStructure.Pin      = GPIO_PIN_13;
                HAL_GPIO_Init(GPIOC, &GPIO_InitStructure);
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
            }
            break;
            
        case PXI_STM32F4_SPI_CSN_PC14:
            {
                /* Enable GPIO clock */
                __GPIOC_CLK_ENABLE();
                
                /* Configure pin as input floating */
                GPIO_InitStructure.Mode     = GPIO_MODE_OUTPUT_PP;	
                GPIO_InitStructure.Pull     = GPIO_PULLUP;
                GPIO_InitStructure.Speed    = GPIO_SPEED_HIGH;
                GPIO_InitStructure.Pin      = GPIO_PIN_14;
                HAL_GPIO_Init(GPIOC, &GPIO_InitStructure);
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, GPIO_PIN_SET);
            }
            break;
            
        case PXI_STM32F4_SPI_CSN_PC15:
            {
                /* Enable GPIO clock */
                __GPIOC_CLK_ENABLE();
                
                /* Configure pin as input floating */
                GPIO_InitStructure.Mode     = GPIO_MODE_OUTPUT_PP;	
                GPIO_InitStructure.Pull     = GPIO_PULLUP;
                GPIO_InitStructure.Speed    = GPIO_SPEED_HIGH;
                GPIO_InitStructure.Pin      = GPIO_PIN_15;
                HAL_GPIO_Init(GPIOC, &GPIO_InitStructure);
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_15, GPIO_PIN_SET);
            }
            break;
            
        default:
            {
                ///* Enable GPIO clock */
                //SPIx_CSN_GPIO_CLK_ENABLE();
                //
                ///* Configure PA0 pin as input floating */
                //GPIO_InitStructure.Mode     = GPIO_MODE_OUTPUT_PP;	
                //GPIO_InitStructure.Pull     = GPIO_PULLUP;
                //GPIO_InitStructure.Speed    = SPIx_CSN_GPIO_SPEED;
                //GPIO_InitStructure.Pin      = SPIx_CSN_PIN;
                //HAL_GPIO_Init(SPIx_CSN_GPIO_PORT, &GPIO_InitStructure);
                //HAL_GPIO_WritePin(SPIx_CSN_GPIO_PORT, SPIx_CSN_PIN, GPIO_PIN_SET);
            }
            break;
    }
}

static void _csn_select(pxi_stm32f4_spi_csn csn, bool select)
{
    GPIO_PinState   pin_state = (select ? GPIO_PIN_RESET : GPIO_PIN_SET);
    GPIO_TypeDef    *gpoi_port = NULL;
    uint16_t        gpio_pin = 0;
    
    switch (csn)
    {
        case PXI_STM32F4_SPI_CSN_PC13:
            {
                gpoi_port   = GPIOC;
                gpio_pin    = GPIO_PIN_13;
            }
            break;
            
        case PXI_STM32F4_SPI_CSN_PC14:
            {
                gpoi_port   = GPIOC;
                gpio_pin    = GPIO_PIN_14;
            }
            break;
            
        case PXI_STM32F4_SPI_CSN_PC15:
            {
                gpoi_port   = GPIOC;
                gpio_pin    = GPIO_PIN_15;
            }
            break;
            
        default:
            return;
    }
    
    HAL_GPIO_WritePin(gpoi_port, gpio_pin, pin_state);
}


//============================================================================
// Public functions
//============================================================================
bool pxi_stm32f4_spi_init(const pxi_stm32f4_spi_setting *spi_setting)
{
    memset(&_spi_handle, 0, sizeof(_spi_handle));
    _spi_setting = *spi_setting;
    
    switch (spi_setting->instance)
    {
        case PXI_STM32F4_SPI_INSTANCE_1:
            _spi_handle.Instance  = SPI1;
            break;
        
        case PXI_STM32F4_SPI_INSTANCE_2:
            _spi_handle.Instance  = SPI2;
            break;
        
        //case PXI_STM32F4_SPI_INSTANCE_3:
        //    _spi_handle.Instance  = SPI3;
        //    break;
        
        case PXI_STM32F4_SPI_INSTANCE_4:
            _spi_handle.Instance  = SPI4;
            break;
        
        default:
            return false;
    }
    
    _spi_handle.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    _spi_handle.Init.Direction         = SPI_DIRECTION_2LINES;
    _spi_handle.Init.CLKPhase          = SPI_PHASE_2EDGE;
    _spi_handle.Init.CLKPolarity       = SPI_POLARITY_HIGH;
    _spi_handle.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    _spi_handle.Init.CRCPolynomial     = 7;
    _spi_handle.Init.DataSize          = SPI_DATASIZE_8BIT;
    _spi_handle.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    _spi_handle.Init.NSS               = SPI_NSS_SOFT;
    _spi_handle.Init.TIMode            = SPI_TIMODE_DISABLE;
    _spi_handle.Init.Mode              = SPI_MODE_MASTER;
    
    if (HAL_SPI_Init(&_spi_handle) != HAL_OK)
        return false;
    
    _has_init = true;
    
    return true;
}

void pxi_stm32f4_spi_deinit(void)
{
    HAL_SPI_DeInit(&_spi_handle);
    
    _has_init = false;
}

void pxi_stm32f4_spi_default_config(pxi_stm32f4_spi_config *spi_config)
{
    memset(spi_config, 0, sizeof(*spi_config));
    
    spi_config->csn                     = PXI_STM32F4_SPI_CSN_PC14;
    spi_config->addr_contains_rw_bit7   = true;
}

bool pxi_stm32f4_spi_register(pxi_stm32f4_spi *spi, const pxi_stm32f4_spi_config *spi_config)
{
    memset(spi, 0, sizeof(*spi));
    
    _csn_init(spi_config->csn);
    
    spi->config = *spi_config;
    
    return true;
}

HAL_StatusTypeDef pxi_stm32f4_spi_write(pxi_stm32f4_spi *spi, uint8_t addr, const uint8_t *data, size_t write_size)
{
    HAL_StatusTypeDef ret = HAL_OK;
    
    if (!_has_init)
        return HAL_ERROR;
    if (write_size > PXI_STM32F4_SPI_MAX_SIZE)
        return HAL_ERROR;
    
    if (spi->config.addr_contains_rw_bit7)
    {
        PXI_CLEAR_BIT(addr, 7);
    }
    
    _csn_select(spi->config.csn, true);
    
    ret = HAL_SPI_Transmit(&_spi_handle, &addr, 1, TIMEOUT_MS);
    
    if (ret == HAL_OK)
        ret = HAL_SPI_Transmit(&_spi_handle, (uint8_t*)data, write_size, TIMEOUT_MS);
    
    _csn_select(spi->config.csn, false);
    
    return ret;
}

HAL_StatusTypeDef pxi_stm32f4_spi_read(pxi_stm32f4_spi *spi, uint8_t addr, uint8_t *data, size_t read_size)
{
    HAL_StatusTypeDef ret = HAL_OK;
    
    if (!_has_init)
        return HAL_ERROR;
    if (read_size > PXI_STM32F4_SPI_MAX_SIZE)
        return HAL_ERROR;
    
    if (spi->config.addr_contains_rw_bit7)
    {
        PXI_SET_BIT(addr, 7);
    }
    
    _csn_select(spi->config.csn, true);
    
    ret = HAL_SPI_Transmit(&_spi_handle, &addr, 1, TIMEOUT_MS);
    
    if (ret == HAL_OK)
        ret = HAL_SPI_Receive(&_spi_handle, data, read_size, TIMEOUT_MS);
    
    _csn_select(spi->config.csn, false);
    
    return ret;
}


//============================================================================
// Private MSP functions
//============================================================================
/**
  * @brief SPI MSP Initialization 
  *        This function configures the hardware resources used in this example: 
  *           - Peripheral's clock enable
  *           - Peripheral's GPIO Configuration  
  * @param hspi: SPI handle pointer
  * @retval None
  */
void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi)
{
    GPIO_InitTypeDef  GPIO_InitStruct;

    switch (_spi_setting.instance)
    {
        case PXI_STM32F4_SPI_INSTANCE_1:
            {
                /*##-1- Enable peripherals and GPIO Clocks #################################*/
                /* Enable GPIO TX/RX clock */
                SPI1_SCK_GPIO_CLK_ENABLE();
                SPI1_MISO_GPIO_CLK_ENABLE();
                SPI1_MOSI_GPIO_CLK_ENABLE();
                /* Enable SPI clock */
                SPI1_CLK_ENABLE();
                
                /*##-2- Configure peripheral GPIO ##########################################*/
                /* SPI SCK GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI1_SCK_PIN;
                GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
                GPIO_InitStruct.Pull        = GPIO_PULLUP;
                GPIO_InitStruct.Speed       = GPIO_SPEED_FAST;
                GPIO_InitStruct.Alternate   = SPI1_SCK_AF;
                
                HAL_GPIO_Init(SPI1_SCK_GPIO_PORT, &GPIO_InitStruct);
                
                /* SPI MISO GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI1_MISO_PIN;
                GPIO_InitStruct.Alternate   = SPI1_MISO_AF;
                
                HAL_GPIO_Init(SPI1_MISO_GPIO_PORT, &GPIO_InitStruct);
                
                /* SPI MOSI GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI1_MOSI_PIN;
                GPIO_InitStruct.Alternate   = SPI1_MOSI_AF;
                
                HAL_GPIO_Init(SPI1_MOSI_GPIO_PORT, &GPIO_InitStruct);
            }
            break;
            
        case PXI_STM32F4_SPI_INSTANCE_2:
            {
                /*##-1- Enable peripherals and GPIO Clocks #################################*/
                /* Enable GPIO TX/RX clock */
                SPI2_SCK_GPIO_CLK_ENABLE();
                SPI2_MISO_GPIO_CLK_ENABLE();
                SPI2_MOSI_GPIO_CLK_ENABLE();
                /* Enable SPI clock */
                SPI2_CLK_ENABLE();
                
                /*##-2- Configure peripheral GPIO ##########################################*/
                /* SPI SCK GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI2_SCK_PIN;
                GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
                GPIO_InitStruct.Pull        = GPIO_PULLUP;
                GPIO_InitStruct.Speed       = GPIO_SPEED_FAST;
                GPIO_InitStruct.Alternate   = SPI2_SCK_AF;
                
                HAL_GPIO_Init(SPI2_SCK_GPIO_PORT, &GPIO_InitStruct);
                
                /* SPI MISO GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI2_MISO_PIN;
                GPIO_InitStruct.Alternate   = SPI2_MISO_AF;
                
                HAL_GPIO_Init(SPI2_MISO_GPIO_PORT, &GPIO_InitStruct);
                
                /* SPI MOSI GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI2_MOSI_PIN;
                GPIO_InitStruct.Alternate   = SPI2_MOSI_AF;
                
                HAL_GPIO_Init(SPI2_MOSI_GPIO_PORT, &GPIO_InitStruct);
            }
            break;
            
        //case PXI_STM32F4_SPI_INSTANCE_3:
        //    {
        //        /*##-1- Enable peripherals and GPIO Clocks #################################*/
        //        /* Enable GPIO TX/RX clock */
        //        SPI3_SCK_GPIO_CLK_ENABLE();
        //        SPI3_MISO_GPIO_CLK_ENABLE();
        //        SPI3_MOSI_GPIO_CLK_ENABLE();
        //        /* Enable SPI clock */
        //        SPI3_CLK_ENABLE();
        //        
        //        /*##-2- Configure peripheral GPIO ##########################################*/
        //        /* SPI SCK GPIO pin configuration  */
        //        GPIO_InitStruct.Pin         = SPI3_SCK_PIN;
        //        GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
        //        GPIO_InitStruct.Pull        = GPIO_PULLUP;
        //        GPIO_InitStruct.Speed       = GPIO_SPEED_FAST;
        //        GPIO_InitStruct.Alternate   = SPI3_SCK_AF;
        //        
        //        HAL_GPIO_Init(SPI3_SCK_GPIO_PORT, &GPIO_InitStruct);
        //        
        //        /* SPI MISO GPIO pin configuration  */
        //        GPIO_InitStruct.Pin         = SPI3_MISO_PIN;
        //        GPIO_InitStruct.Alternate   = SPI3_MISO_AF;
        //        
        //        HAL_GPIO_Init(SPI3_MISO_GPIO_PORT, &GPIO_InitStruct);
        //        
        //        /* SPI MOSI GPIO pin configuration  */
        //        GPIO_InitStruct.Pin         = SPI3_MOSI_PIN;
        //        GPIO_InitStruct.Alternate   = SPI3_MOSI_AF;
        //        
        //        HAL_GPIO_Init(SPI3_MOSI_GPIO_PORT, &GPIO_InitStruct);
        //    }
        //    break;
            
        case PXI_STM32F4_SPI_INSTANCE_4:
            {
                /*##-1- Enable peripherals and GPIO Clocks #################################*/
                /* Enable GPIO TX/RX clock */
                SPI4_SCK_GPIO_CLK_ENABLE();
                SPI4_MISO_GPIO_CLK_ENABLE();
                SPI4_MOSI_GPIO_CLK_ENABLE();
                /* Enable SPI clock */
                SPI4_CLK_ENABLE();
                
                /*##-2- Configure peripheral GPIO ##########################################*/
                /* SPI SCK GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI4_SCK_PIN;
                GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
                GPIO_InitStruct.Pull        = GPIO_PULLUP;
                GPIO_InitStruct.Speed       = GPIO_SPEED_FAST;
                GPIO_InitStruct.Alternate   = SPI4_SCK_AF;
                
                HAL_GPIO_Init(SPI4_SCK_GPIO_PORT, &GPIO_InitStruct);
                
                /* SPI MISO GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI4_MISO_PIN;
                GPIO_InitStruct.Alternate   = SPI4_MISO_AF;
                
                HAL_GPIO_Init(SPI4_MISO_GPIO_PORT, &GPIO_InitStruct);
                
                /* SPI MOSI GPIO pin configuration  */
                GPIO_InitStruct.Pin         = SPI4_MOSI_PIN;
                GPIO_InitStruct.Alternate   = SPI4_MOSI_AF;
                
                HAL_GPIO_Init(SPI4_MOSI_GPIO_PORT, &GPIO_InitStruct);
            }
            break;
        
        default:
            {
                ///*##-1- Enable peripherals and GPIO Clocks #################################*/
                ///* Enable GPIO TX/RX clock */
                //SPIx_SCK_GPIO_CLK_ENABLE();
                //SPIx_MISO_GPIO_CLK_ENABLE();
                //SPIx_MOSI_GPIO_CLK_ENABLE();
                ///* Enable SPI clock */
                //SPIx_CLK_ENABLE();
                //
                ///*##-2- Configure peripheral GPIO ##########################################*/
                ///* SPI SCK GPIO pin configuration  */
                //GPIO_InitStruct.Pin         = SPIx_SCK_PIN;
                //GPIO_InitStruct.Mode        = GPIO_MODE_AF_PP;
                //GPIO_InitStruct.Pull        = GPIO_PULLUP;
                //GPIO_InitStruct.Speed       = GPIO_SPEED_FAST;
                //GPIO_InitStruct.Alternate   = SPIx_SCK_AF;
                //
                //HAL_GPIO_Init(SPIx_SCK_GPIO_PORT, &GPIO_InitStruct);
                //
                ///* SPI MISO GPIO pin configuration  */
                //GPIO_InitStruct.Pin         = SPIx_MISO_PIN;
                //GPIO_InitStruct.Alternate   = SPIx_MISO_AF;
                //
                //HAL_GPIO_Init(SPIx_MISO_GPIO_PORT, &GPIO_InitStruct);
                //
                ///* SPI MOSI GPIO pin configuration  */
                //GPIO_InitStruct.Pin         = SPIx_MOSI_PIN;
                //GPIO_InitStruct.Alternate   = SPIx_MOSI_AF;
                //
                //HAL_GPIO_Init(SPIx_MOSI_GPIO_PORT, &GPIO_InitStruct);
            }
            break;
    }
}

/**
  * @brief SPI MSP De-Initialization 
  *        This function frees the hardware resources used in this example:
  *          - Disable the Peripheral's clock
  *          - Revert GPIO configuration to its default state
  * @param hspi: SPI handle pointer
  * @retval None
  */
void HAL_SPI_MspDeInit(SPI_HandleTypeDef *hspi)
{
    switch (_spi_setting.instance)
    {
        case PXI_STM32F4_SPI_INSTANCE_1:
            {
                /*##-1- Reset peripherals ##################################################*/
                SPI1_FORCE_RESET();
                SPI1_RELEASE_RESET();
                
                /*##-2- Disable peripherals and GPIO Clocks ################################*/
                /* Configure SPI SCK as alternate function  */
                HAL_GPIO_DeInit(SPI1_SCK_GPIO_PORT, SPI1_SCK_PIN);
                /* Configure SPI MISO as alternate function  */
                HAL_GPIO_DeInit(SPI1_MISO_GPIO_PORT, SPI1_MISO_PIN);
                /* Configure SPI MOSI as alternate function  */
                HAL_GPIO_DeInit(SPI1_MOSI_GPIO_PORT, SPI1_MOSI_PIN);
            }
            break;
            
        case PXI_STM32F4_SPI_INSTANCE_2:
            {
                /*##-1- Reset peripherals ##################################################*/
                SPI2_FORCE_RESET();
                SPI2_RELEASE_RESET();
                
                /*##-2- Disable peripherals and GPIO Clocks ################################*/
                /* Configure SPI SCK as alternate function  */
                HAL_GPIO_DeInit(SPI2_SCK_GPIO_PORT, SPI2_SCK_PIN);
                /* Configure SPI MISO as alternate function  */
                HAL_GPIO_DeInit(SPI2_MISO_GPIO_PORT, SPI2_MISO_PIN);
                /* Configure SPI MOSI as alternate function  */
                HAL_GPIO_DeInit(SPI2_MOSI_GPIO_PORT, SPI2_MOSI_PIN);
            }
            break;
            
        //case PXI_STM32F4_SPI_INSTANCE_3:
        //    {
        //        /*##-1- Reset peripherals ##################################################*/
        //        SPI3_FORCE_RESET();
        //        SPI3_RELEASE_RESET();
        //        
        //        /*##-2- Disable peripherals and GPIO Clocks ################################*/
        //        /* Configure SPI SCK as alternate function  */
        //        HAL_GPIO_DeInit(SPI3_SCK_GPIO_PORT, SPI3_SCK_PIN);
        //        /* Configure SPI MISO as alternate function  */
        //        HAL_GPIO_DeInit(SPI3_MISO_GPIO_PORT, SPI3_MISO_PIN);
        //        /* Configure SPI MOSI as alternate function  */
        //        HAL_GPIO_DeInit(SPI3_MOSI_GPIO_PORT, SPI3_MOSI_PIN);
        //    }
        //    break;
            
        case PXI_STM32F4_SPI_INSTANCE_4:
            {
                /*##-1- Reset peripherals ##################################################*/
                SPI4_FORCE_RESET();
                SPI4_RELEASE_RESET();
                
                /*##-2- Disable peripherals and GPIO Clocks ################################*/
                /* Configure SPI SCK as alternate function  */
                HAL_GPIO_DeInit(SPI4_SCK_GPIO_PORT, SPI4_SCK_PIN);
                /* Configure SPI MISO as alternate function  */
                HAL_GPIO_DeInit(SPI4_MISO_GPIO_PORT, SPI4_MISO_PIN);
                /* Configure SPI MOSI as alternate function  */
                HAL_GPIO_DeInit(SPI4_MOSI_GPIO_PORT, SPI4_MOSI_PIN);
            }
            break;
        
        default:
            {
                ///*##-1- Reset peripherals ##################################################*/
                //SPIx_FORCE_RESET();
                //SPIx_RELEASE_RESET();
                //
                ///*##-2- Disable peripherals and GPIO Clocks ################################*/
                ///* Configure SPI SCK as alternate function  */
                //HAL_GPIO_DeInit(SPIx_SCK_GPIO_PORT, SPIx_SCK_PIN);
                ///* Configure SPI MISO as alternate function  */
                //HAL_GPIO_DeInit(SPIx_MISO_GPIO_PORT, SPIx_MISO_PIN);
                ///* Configure SPI MOSI as alternate function  */
                //HAL_GPIO_DeInit(SPIx_MOSI_GPIO_PORT, SPIx_MOSI_PIN);
            }
            break;
    }
}

