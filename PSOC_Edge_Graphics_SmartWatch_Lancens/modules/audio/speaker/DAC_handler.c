/*
 * DAC_handler.c
 *
 *  Created on: 2025年7月24日
 *      Author: WangYun
 */
#include "DAC_handler.h"
#include <stddef.h>


#define DAC_INT_PRIORITY (1u)
#define DMA_AUDIO_BACH_SIZE (100u)

//初始状态，DMA会先使用buffer A中的数据
//volatile int16_t dac_dma_buffer_a[DMA_AUDIO_BACH_SIZE];
//volatile int16_t dac_dma_buffer_b[DMA_AUDIO_BACH_SIZE];

volatile uint16_t dac_dma_buffer_a[DMA_AUDIO_BACH_SIZE];
volatile uint16_t dac_dma_buffer_b[DMA_AUDIO_BACH_SIZE];
//标识可以被更新的buffer，这个buffer dac当前并未被使用
//volatile int16_t *dac_ping_pang_buffer = dac_dma_buffer_b;
volatile uint16_t *dac_ping_pang_buffer = dac_dma_buffer_b;

#if 1
__STATIC_INLINE void handle_app_error(void)
{
    /* Disable all interrupts. */
    __disable_irq();

    CY_ASSERT(0);

    /* Infinite loop */
    while(true);
}

static int16_t dac_sine_wave[DMA_AUDIO_BACH_SIZE] = {
0x7FF, 0x880, 0x900, 0x97F, 0x9FC, 0xA78, 0xAF1, 0xB67, 0xBD9, 0xC48, 
0xCB2, 0xD18, 0xD79, 0xDD4, 0xE29, 0xE77, 0xEC0, 0xF01, 0xF3C, 0xF6F, 
0xF9A, 0xFBE, 0xFDA, 0xFEE, 0xFFA, 0xFFF, 0xFFA, 0xFEE, 0xFDA, 0xFBE, 
0xF9A, 0xF6F, 0xF3C, 0xF01, 0xEC0, 0xE77, 0xE29, 0xDD4, 0xD79, 0xD18, 
0xCB2, 0xC48, 0xBD9, 0xB67, 0xAF1, 0xA78, 0x9FC, 0x97F, 0x900, 0x880, 
0x7FF, 0x77E, 0x6FE, 0x67F, 0x602, 0x586, 0x50D, 0x497, 0x425, 0x3B6, 
0x34C, 0x2E6, 0x285, 0x22A, 0x1D5, 0x187, 0x13E, 0x0FD, 0x0C2, 0x08F, 
0x064, 0x040, 0x024, 0x010, 0x004, 0x000, 0x004, 0x010, 0x024, 0x040, 
0x064, 0x08F, 0x0C2, 0x0FD, 0x13E, 0x187, 0x1D5, 0x22A, 0x285, 0x2E6, 
0x34C, 0x3B6, 0x425, 0x497, 0x50D, 0x586, 0x602, 0x67F, 0x6FE, 0x77E
};

void dac_dma_complete(void)
{
//	Cy_GPIO_Write(CYBSP_ARD_ADC_2_PORT, CYBSP_ARD_ADC_2_PIN, 0);
    Cy_DMA_Channel_ClearInterrupt(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL);

    /* Check interrupt cause to capture errors. */
    if (CY_DMA_INTR_CAUSE_COMPLETION == Cy_DMA_Channel_GetStatus
        (CYBSP_DAC_DMA_0_CH_1_HW, CYBSP_DAC_DMA_0_CH_1_CHANNEL))
    {  
		memcpy(&dac_dma_buffer_a[0], dac_sine_wave, 200);
		memcpy(&dac_dma_buffer_b[0], dac_sine_wave, 200);

#if 0  
		if (dac_ping_pang_buffer == dac_dma_buffer_b)    
		{
			dac_ping_pang_buffer = dac_dma_buffer_a;
		}
		else if (dac_ping_pang_buffer == dac_dma_buffer_a) 
		{
			dac_ping_pang_buffer = dac_dma_buffer_b;
		}
#endif
    }
    else
    {
        /* DMA error occurred */
        //dma_error = SET_BIT;
    }
//    Cy_GPIO_Write(CYBSP_ARD_ADC_2_PORT, CYBSP_ARD_ADC_2_PIN, 1);
}

//Initialize DMA for DAC
void configure_dac_dma(uint8_t* buffer_a, uint8_t* buffer_b, cy_stc_sysint_t* int_config)
{
	volatile cy_en_dma_status_t dma_init_status;

    /* Initialize descriptor 1 */
    dma_init_status = Cy_DMA_Descriptor_Init
    (&CYBSP_DAC_DMA_0_CH_1_Descriptor_0,
    &CYBSP_DAC_DMA_0_CH_1_Descriptor_0_config);
    if (CY_DMA_SUCCESS != dma_init_status)
    {
        handle_app_error();
    }
    #if 1
    /* Initialize descriptor 2 */
    dma_init_status = Cy_DMA_Descriptor_Init
    (&CYBSP_DAC_DMA_0_CH_1_Descriptor_1,
    &CYBSP_DAC_DMA_0_CH_1_Descriptor_1_config);
    if (CY_DMA_SUCCESS != dma_init_status)
    {
        handle_app_error();
    }
    #endif
    
    dma_init_status = Cy_DMA_Channel_Init(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL,
           &CYBSP_DAC_DMA_0_CH_1_channelConfig);
    if (CY_DMA_SUCCESS != dma_init_status)
    {
        handle_app_error();
    }

    /* Set source and destination address for descriptor 0 */
    Cy_DMA_Descriptor_SetSrcAddress(&CYBSP_DAC_DMA_0_CH_1_Descriptor_0,
        (uint32_t *) buffer_a);
    uint32_t dstAddr = 0x42E60864;//AUTANALOG_DAC_FW_DAC_VAL_NXT(baseAddr);
    Cy_DMA_Descriptor_SetDstAddress(&CYBSP_DAC_DMA_0_CH_1_Descriptor_0, (uint32_t*)dstAddr);
    #if 1
    /* Set source and destination address for descriptor 1 */
    Cy_DMA_Descriptor_SetSrcAddress(&CYBSP_DAC_DMA_0_CH_1_Descriptor_1,
        (uint32_t *) buffer_b);
    Cy_DMA_Descriptor_SetDstAddress(&CYBSP_DAC_DMA_0_CH_1_Descriptor_1, (uint32_t*)dstAddr);
    #endif
    
    /* Set DMA Channel descriptor */
    Cy_DMA_Channel_SetDescriptor(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL,
            &CYBSP_DAC_DMA_0_CH_1_Descriptor_0);
//    Cy_DMA_Channel_SetDescriptor(CYBSP_DAC_DMA_0_CH_1_HW,
//            CYBSP_DAC_DMA_0_CH_1_CHANNEL,
//            &CYBSP_DAC_DMA_0_CH_1_Descriptor_1);

    /* Initialize and enable interrupt from RxDma */
    Cy_SysInt_Init  (int_config, &dac_dma_complete);
    NVIC_EnableIRQ(int_config->intrSrc);

    /* Enable DMA interrupt source. */
    Cy_DMA_Channel_SetInterruptMask(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL, CY_DMA_INTR_MASK);

    /* Enable channel and DMA block to start descriptor execution process */
    Cy_DMA_Channel_Enable(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL);
    Cy_DMA_Enable(CYBSP_DAC_DMA_0_CH_1_HW);
       
    //for test
//    Cy_DMA_Channel_SetSWTrigger(CYBSP_DAC_DMA_1_CH_0_HW, CYBSP_DAC_DMA_1_CH_0_CHANNEL);
}


void init_dac()
{
	//configure_dac_data_dma_channel2(dac_dma_buffer_a);
	//configure_dac_data_dma_channel3(dac_dma_buffer_b);
	cy_stc_sysint_t DAC_DMA_INT_cfg =
    {
        .intrSrc      = (IRQn_Type)CYBSP_DAC_DMA_0_CH_1_IRQ,
        .intrPriority = DAC_INT_PRIORITY,
    };
    memset((void*)dac_dma_buffer_a, 0, sizeof(dac_dma_buffer_a));
    memset((void*)dac_dma_buffer_b, 0, sizeof(dac_dma_buffer_b));
    configure_dac_dma((uint8_t*)dac_dma_buffer_a, (uint8_t*)dac_dma_buffer_b, &DAC_DMA_INT_cfg);
}

void start_dac()
{
	memset(dac_dma_buffer_a, 0 ,sizeof(dac_dma_buffer_a));
	memset(dac_dma_buffer_b, 0, sizeof(dac_dma_buffer_b));
	/* Set DMA Channel descriptor */
    Cy_DMA_Channel_SetDescriptor(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL,
            &CYBSP_DAC_DMA_0_CH_1_Descriptor_0);
	/* Enable channel and DMA block to start descriptor execution process */
    Cy_DMA_Channel_Enable(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL);   
//    dac_ping_pang_buffer = dac_dma_buffer_b;
}


void stop_dac()
{	
	Cy_DMA_Channel_Disable(CYBSP_DAC_DMA_0_CH_1_HW,
            CYBSP_DAC_DMA_0_CH_1_CHANNEL);

    memset(dac_dma_buffer_a, 0 ,sizeof(dac_dma_buffer_a));
	memset(dac_dma_buffer_b, 0, sizeof(dac_dma_buffer_b));
	dac_ping_pang_buffer = dac_dma_buffer_b;
}

#endif