/*
 * HFP_driver.c
 *
 *  Created on: 2025年8月5日
 */
#include "HFP_driver.h"

#include "cy_autanalog.h"
//#include "i2s_controller.h"
//#include "spi_dma.h"
#include "ADC_handler.h"
#include "DAC_handler.h"

/*******************************************************************************
* Macros
*******************************************************************************/
#define I2S_WORD_LENGTH                 (16U)

/*******************************************************************************
* Global Variables
*******************************************************************************/

/*******************************************************************************
* Function Name: 
********************************************************************************
* Summary:

*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
static void handle_app_error()
{
	while(1)
	{}
}
/*******************************************************************************
* Function Name: 
********************************************************************************
* Summary:

*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
void HFP_driver_init()
{
	 cy_rslt_t result;
    init_dac();
    analog_init();  
    analog_start();
    
    #if 1   
    /* Initialze TCPWM block with required timer configuration */
    if (CY_TCPWM_SUCCESS != Cy_TCPWM_Counter_Init(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                                                  CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM, 
                                                  &CYBSP_TCPWM_0_GRP_0_COUNTER_0_config))
    {
        CY_ASSERT(0);
    } 
    Cy_TCPWM_Counter_Enable(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                            CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM);   
                            
//   /* Initialze TCPWM block with required timer configuration */
//    if (CY_TCPWM_SUCCESS != Cy_TCPWM_Counter_Init(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                                                  CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM, 
//                                                  &CYBSP_TCPWM_0_GRP_0_COUNTER_2_config))
//    {
//        CY_ASSERT(0);
//    } 
//    Cy_TCPWM_Counter_Enable(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                            CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM);
#endif   
}
/*******************************************************************************
* Function Name: 
********************************************************************************
* Summary:

*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/
void HFP_driver_reinit()
{
	 cy_rslt_t result;
	 init_dac();
	 start_dac();

    Cy_AutAnalog_Enable();
    analog_init();  
    analog_start();
    
    #if 1   
    /* Initialze TCPWM block with required timer configuration */
    if (CY_TCPWM_SUCCESS != Cy_TCPWM_Counter_Init(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                                                  CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM, 
                                                  &CYBSP_TCPWM_0_GRP_0_COUNTER_0_config))
    {
        CY_ASSERT(0);
    } 
    Cy_TCPWM_Counter_Enable(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                            CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM);   
                            
//   /* Initialze TCPWM block with required timer configuration */
//    if (CY_TCPWM_SUCCESS != Cy_TCPWM_Counter_Init(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                                                  CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM, 
//                                                  &CYBSP_TCPWM_0_GRP_0_COUNTER_2_config))
//    {
//        CY_ASSERT(0);
//    } 
//    Cy_TCPWM_Counter_Enable(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                            CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM);
#endif   
}
void HFP_driver_start(uint8_t data_rate)
{
	HFP_driver_reinit();	
	if (HFP_AUDIO_DATA_RATE_8K == data_rate)
	{
		Cy_TCPWM_Counter_SetPeriod(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM, 63);
//		Cy_TCPWM_Counter_SetPeriod(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM, 31);
//		Cy_SysClk_PeriPclkDisableDivider((en_clk_dst_t)I2S_CLOCK_GRP_NUM, CY_SYSCLK_DIV_8_BIT, 3U);
//	    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)I2S_CLOCK_GRP_NUM, CY_SYSCLK_DIV_8_BIT, 3U, 95U);
//	    Cy_SysClk_PeriPclkEnableDivider((en_clk_dst_t)I2S_CLOCK_GRP_NUM, CY_SYSCLK_DIV_8_BIT, 3U);
	}	
	else if(HFP_AUDIO_DATA_RATE_16K == data_rate)	
	{
		Cy_TCPWM_Counter_SetPeriod(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM, 31);
//		Cy_TCPWM_Counter_SetPeriod(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM, 15);
//		Cy_SysClk_PeriPclkDisableDivider((en_clk_dst_t)I2S_CLOCK_GRP_NUM, CY_SYSCLK_DIV_8_BIT, 3U);
//	    Cy_SysClk_PeriPclkSetDivider((en_clk_dst_t)I2S_CLOCK_GRP_NUM, CY_SYSCLK_DIV_8_BIT, 3U, 47U);
//	    Cy_SysClk_PeriPclkEnableDivider((en_clk_dst_t)I2S_CLOCK_GRP_NUM, CY_SYSCLK_DIV_8_BIT, 3U);
	}
	/* Start the counter -> trigger LPPASS AC*/
	Cy_TCPWM_Enable_Single(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                         CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM);
//    Cy_TCPWM_Enable_Single(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                         CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM);
                         
	Cy_TCPWM_TriggerStart_Single(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                         CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM);
    //62.5us*50
    Cy_SysLib_Delay(3);
    
    //trigger SPI tx dma and dac next value
//    Cy_TCPWM_TriggerStart_Single(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                         CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM);
}
/*******************************************************************************
* Function Name: 
********************************************************************************
* Summary:

*
* Parameters:
*  void
*
* Return:
*  void
*******************************************************************************/

void HFP_driver_stop()
{
	//timer
	Cy_TCPWM_Disable_Single(CYBSP_TCPWM_0_GRP_0_COUNTER_0_HW, 
                         CYBSP_TCPWM_0_GRP_0_COUNTER_0_NUM);
//    Cy_TCPWM_Disable_Single(CYBSP_TCPWM_0_GRP_0_COUNTER_2_HW, 
//                         CYBSP_TCPWM_0_GRP_0_COUNTER_2_NUM);
    
    //Cy_AutAnalog_Disable();
                                 
}