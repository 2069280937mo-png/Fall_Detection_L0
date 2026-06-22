/*
 * ADC_handler.c
 *
 *  Created on: 2025年7月24日
 *      Author: WangYun
 */
#if 1
#include "ADC_handler.h"
//#include "denoise.h"
#include <string.h>

//for test
#include "wave.h"

#define ANALOG_FIFO_IDX        (0U)
#define ANALOG_FIFO_BUF0_IDX   (0U)
#define ANALOG_FIFO_LEVEL      (128U)
volatile bool intr_fifo_flag	= false;


void analog_interrupt_init(void);

__STATIC_INLINE void handle_app_error(void)
{
    /* Disable all interrupts. */
    __disable_irq();

    CY_ASSERT(0);

    /* Infinite loop */
    while(true);
}

uint32_t gTestCount = 0;
uint16_t fifoSize;
int32_t audio_buffer[512U];
int16_t record_array[16000*2];
uint32_t record_index = 0;
uint32_t pass_data_batch = 0;
extern bool bFinishRecord;

int16_t process_audio_buffer[128];
int16_t process_clean_audio_buffer[128];



uint32_t exclude_index = 0;
extern volatile int16_t *spi_tx_free_ping_pong_buffer;
uint32_t wave_data_index = 0;

//NS_State_16k ns_state;

#define QUIET_AUDIO_HIGH_THRESHOLD   1000
#define QUIET_AUDIO_LOW_THRESHOLD   -3000
#define QUIET_TOLERANCE_NUM         10

bool areAllInt16InRange(int16_t* arr, uint32_t size) {
    // 首先检查范围是否有效
    uint16_t out_of_range_num = 0;

    for (size_t i = 0; i < size; i++) {
        if (arr[i] < QUIET_AUDIO_LOW_THRESHOLD || arr[i] > QUIET_AUDIO_HIGH_THRESHOLD) {
            //return false; // 发现不在范围内的元素
            out_of_range_num++;
        }
    }
    
    if(out_of_range_num <= QUIET_TOLERANCE_NUM)
    {
		return true;
	}
	else
	{
		return false;
	}
      
}


void findMinMaxInt16(int16_t *arr, size_t size, int16_t *min, int16_t *max) {
    if (size == 0) {
        // 空数组，可以返回默认值或错误（这里不做处理，调用者需检查 size > 0）
        return;
    }

    *min = arr[0]; // 初始化 min
    *max = arr[0]; // 初始化 max

    for (size_t i = 1; i < size; i++) {
        if (arr[i] < *min) {
            *min = arr[i]; // 更新最小值
        }
        if (arr[i] > *max) {
            *max = arr[i]; // 更新最大值
        }
    }
}

int16_t gAudioMin = 0;
int16_t gAudioMax = 0;

void analog_fifo_isr(void)
{
    uint32_t intr_status;

    /* Read interrupt status register */
    intr_status = Cy_AutAnalog_FIFO_GetInterruptStatus(ANALOG_FIFO_IDX);

	/* Disable the FIFO level interrupt. This needs to be re-enabled after reading the FIFO */
	Cy_AutAnalog_FIFO_ClearInterruptMask(ANALOG_FIFO_IDX,CY_AUTANALOG_INT_FIFO_LEVEL0);

    /* Clear handled interrupt */
    Cy_AutAnalog_FIFO_ClearInterrupt(ANALOG_FIFO_IDX, intr_status);

    /* Check FIFO0 interrupt */
    if ((intr_status & (uint32_t)(CY_AUTANALOG_INT_FIFO_LEVEL0)) != 0UL)
    {
        intr_fifo_flag = true;
       
        fifoSize = Cy_AutAnalog_FIFO_ReadData(ANALOG_FIFO_IDX, ANALOG_FIFO_BUF0_IDX, ANALOG_FIFO_LEVEL,audio_buffer);
        
        //for recording audio
        #if 1
        if (pass_data_batch++ >= 256)
        {
			for (int i = 0; i < ANALOG_FIFO_LEVEL; i++)
	        {
				if (record_index < 16000*2)
				{
					record_array[record_index++] = (int16_t)audio_buffer[i];
				}
			}
			bFinishRecord = true;
		}
        
		#endif
		
		//for add de-noise algorithm
		#if 0
		if (exclude_index++ >= 30)
		{
			//Combined_Denoise(audio_buffer, process_audio_buffer, ANALOG_FIFO_LEVEL);
			for(int i = 0; i < ANALOG_FIFO_LEVEL; i++)
			{
				process_audio_buffer[i] = (int16_t)audio_buffer[i];
				//*(spi_tx_free_ping_pong_buffer+i*2) = ((uint16_t)((int16_t)audio_buffer[i]+32768))>>4;
				//*(spi_tx_free_ping_pong_buffer+i*2) = (*(spi_tx_free_ping_pong_buffer+i*2) << 4)-32768;
				//*(spi_tx_free_ping_pong_buffer+i*2+1) = 0;
			}
			#if 0 //find the minimum and maximum quiet value
			int16_t tempmin = 0;
			int16_t tempmax = 0;
			
			findMinMaxInt16(process_audio_buffer, ANALOG_FIFO_LEVEL, &tempmin, &tempmax);
			if(gAudioMin > tempmin)
			{
				gAudioMin = tempmin;
			}
			if(gAudioMax < tempmax)
			{
				gAudioMax = tempmax;
			}
			#endif
			
			if (areAllInt16InRange(process_audio_buffer, ANALOG_FIFO_LEVEL) == true)
			{
				memset(process_audio_buffer, 0, sizeof(process_audio_buffer));
			}
			
			// 执行噪声抑制
        	//ns_16k_process_frame(&ns_state, process_audio_buffer, process_clean_audio_buffer);
        	for(int i = 0; i < ANALOG_FIFO_LEVEL; i++)
        	{
				//*(spi_tx_free_ping_pong_buffer+i*2) = process_clean_audio_buffer[i];
				*(spi_tx_free_ping_pong_buffer+i*2) = process_audio_buffer[i];
				*(spi_tx_free_ping_pong_buffer+i*2+1) = 0;
			}
		}
		
		#endif
		
		//for send recorded audio
		#if 0
		for(int i = 0; i < ANALOG_FIFO_LEVEL; i++)
		{
			*(spi_tx_free_ping_pong_buffer+i*2) = (int16_t)wave_data[wave_data_index++];
			if(wave_data_index >= WAVE_SIZE)
			{
				wave_data_index = 0;
			}
			*(spi_tx_free_ping_pong_buffer+i*2+1) = (int16_t)wave_data[wave_data_index++];
			if(wave_data_index >= WAVE_SIZE)
			{
				wave_data_index = 0;
			}
		}
		#endif
		
		#if 0
		gTestCount++;
		if(gTestCount % 2 == 0)
		{
			for(int i = 0; i < ANALOG_FIFO_LEVEL; i++)
			{
				*(spi_tx_free_ping_pong_buffer+i*2) = 0x5A5A;
				*(spi_tx_free_ping_pong_buffer+i*2+1) = 0;
			}
		}
		else 
		{
			for(int i = 0; i < ANALOG_FIFO_LEVEL; i++)
			{
				*(spi_tx_free_ping_pong_buffer+i*2) = 0x1234;
				*(spi_tx_free_ping_pong_buffer+i*2+1) = 0;
			}
		}
		#endif
		
    }
    Cy_AutAnalog_FIFO_SetInterruptMask(ANALOG_FIFO_IDX,CY_AUTANALOG_INT_FIFO_LEVEL0);
}

void analog_init(void)
{
    /* Variables to capture return value of functions */
    uint32_t status;
    

	/* Initialize Autonomous Analog  */
	status = Cy_AutAnalog_Init(&autonomous_analog_init);
	if (CY_AUTANALOG_SUCCESS != status)
    {
        handle_app_error();
    }    	
   
	if (CY_AUTANALOG_SUCCESS == status)
	{
		/* Advanced power controls:
		 * Autonomous Controller power cycling:	disabled (default)
		 * LP Oscillator power cycling        : disabled (default)
		 * SAR Core and Buffer power cycling  : enabled */
		Cy_AutAnalog_AdvPowerControl(false,false,true);
				

		/* LPOSC Trim */
		//CY_SET_REG32(0x42EE01F0, 0x00100170);
		/* SAR BUFF0 Compensation Trim */
		//CY_SET_REG32(0x42E80F08, 0x00000002);		

		analog_interrupt_init();
	}
	else
	{
		CY_ASSERT(0);
	}
}

void analog_interrupt_init(void)
{
	cy_en_sysint_status_t sysIntStatus;
    /* Configuration of Autonomous Analog FIFO Interrupt */
	const cy_stc_sysint_t AUT_ANALOG_FIFO_IRQ_cfg =
	{
		.intrSrc      = pass_interrupt_fifo_IRQn,
		.intrPriority = 2U,
	};
	/* Register FIFO interrupt service routine */
	sysIntStatus = Cy_SysInt_Init(&AUT_ANALOG_FIFO_IRQ_cfg, &analog_fifo_isr);
	if (sysIntStatus == CY_SYSINT_SUCCESS)
	{
		/* Enable interrupt in NVIC */
		NVIC_ClearPendingIRQ(pass_interrupt_fifo_IRQn);
		NVIC_EnableIRQ(pass_interrupt_fifo_IRQn);
	}
	else
	{
		CY_ASSERT(0);
	}

	/* Enable the FIFO0 level interrupt */
	Cy_AutAnalog_FIFO_SetInterruptMask(ANALOG_FIFO_IDX,CY_AUTANALOG_INT_FIFO_LEVEL0);

}

void analog_start()
{
	//NoiseReducer_Init();
	// 初始化，设置初始噪声基底为80（根据实际环境调整）
    //ns_16k_init(&ns_state, 80);
	/* Start the AC */
	Cy_AutAnalog_StartAutonomousControl();
}

void analog_stop(void)
{
	Cy_AutAnalog_PauseAutonomousControl();
	
	if(Cy_AutAnalog_IsBusy() == false)
	{
		Cy_AutAnalog_RunControllerState(0);
	}	
}
#endif


#if 0
/*
 * ADC_handler.c
 *
 *  Created on: 2025年7月24日
 *      Author: WangYun
 */

#include "ADC_handler.h"
#define ANALOG_FIFO_IDX        (0U)
#define ANALOG_FIFO_BUF0_IDX   (0U)


uint32_t gtestcount = 0;
uint16_t fifoSize;
int32_t audio_buffer[512U];


//for test
#define WAVEFORM_SUMPLES_NUM              (100U)
int32_t u32waveform[WAVEFORM_SUMPLES_NUM] ={
0xFFF, 0x080, 0x100, 0x17F, 0x1FC, 0x278, 0x2F1, 0x367, 0x3D9, 0x448,
0x4B2, 0x518, 0x579, 0x5D4, 0x629, 0x677, 0x6C0, 0x701, 0x73C, 0x76F,
0x79A, 0x7BE, 0x7DA, 0x7EE, 0x7FA, 0x7FF, 0x7FA, 0x7EE, 0x7DA, 0x7BE,
0x79A, 0x76F, 0x73C, 0x701, 0x6C0, 0x677, 0x629, 0x5D4, 0x579, 0x518,
0x4B2, 0x448, 0x3D9, 0x367, 0x2F1, 0x278, 0x1FC, 0x17F, 0x100, 0x080,
0xFFF, 0xF7E, 0xEFE, 0xE7F, 0xE02, 0xD86, 0xD0D, 0xC97, 0xC25, 0xBB6,
0xB4C, 0xAE6, 0xA85, 0xA2A, 0x9D5, 0x987, 0x93E, 0x8FD, 0x8C2, 0x88F,
0x864, 0x840, 0x824, 0x810, 0x804, 0x801, 0x804, 0x810, 0x824, 0x840,
0x864, 0x88F, 0x8C2, 0x8FD, 0x93E, 0x987, 0x9D5, 0xA2A, 0xA85, 0xAE6,
0xB4C, 0xBB6, 0xC25, 0xC97, 0xD0D, 0xD86, 0xE02, 0xE7F, 0xEFE, 0xF7E
};
int32_t u32waveform_0[WAVEFORM_SUMPLES_NUM] ={
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};



__STATIC_INLINE void handle_app_error(void)
{
    /* Disable all interrupts. */
    __disable_irq();

    CY_ASSERT(0);

    /* Infinite loop */
    while(true);
}


#ifdef RECORD_AUDIO_TO_ARRAY
int32_t audio_record[16000*3];
int32_t record_index = 0;
bool bprintArray = false;
bool bRecordFinished = false;
#endif

void analog_fifo_isr(void)
{
    uint32_t intr_status;
    
    Cy_GPIO_Write(CYBSP_ARD_ADC_1_PORT, CYBSP_ARD_ADC_1_PIN, 0);
	
    /* Read interrupt status register */
    intr_status = Cy_AutAnalog_FIFO_GetInterruptStatus(ANALOG_FIFO_IDX);

	/* Disable the FIFO level interrupt. This needs to be re-enabled after reading the FIFO */
	Cy_AutAnalog_FIFO_ClearInterruptMask(ANALOG_FIFO_IDX,CY_AUTANALOG_INT_FIFO_LEVEL0);

    /* Clear handled interrupt */
    Cy_AutAnalog_FIFO_ClearInterrupt(ANALOG_FIFO_IDX, intr_status);

    /* Check FIFO0 interrupt */
    if ((intr_status & (uint32_t)(CY_AUTANALOG_INT_FIFO_LEVEL0)) != 0UL)
    {		
        	
        #if 1 
		fifoSize = Cy_AutAnalog_FIFO_ReadAllData(ANALOG_FIFO_IDX, ANALOG_FIFO_BUF0_IDX, audio_buffer);
		
		if(fifoSize > 0)
		{
#if 1
			for(int i = 0; i < fifoSize; i++)
			{
				audio_buffer[i] = audio_buffer[i] << 4;
			}
#endif
			gtestcount++;	
#if 0
			//for test
			gtestcount++;
			if(gtestcount %2 != 0)
			{
				ring_buffer_queue_arr(&ring_buffer_obj, u32waveform, 100);
					
			}
			else 
			{
				ring_buffer_queue_arr(&ring_buffer_obj, u32waveform_0, 100);
			}			
#endif

#ifdef RECORD_AUDIO_TO_ARRAY					
			if (record_index + fifoSize < 16000*3)
			{
				memcpy((audio_record+record_index), audio_buffer, fifoSize*4);
				record_index = record_index + fifoSize;
			}
			else
			{
				bRecordFinished = true;							
			}			
#endif
			
		}  
		#endif    	       
    }
   Cy_AutAnalog_FIFO_SetInterruptMask(ANALOG_FIFO_IDX,CY_AUTANALOG_INT_FIFO_LEVEL0);
   Cy_GPIO_Write(CYBSP_ARD_ADC_1_PORT, CYBSP_ARD_ADC_1_PIN, 1);
}

void analog_interrupt_init(void)
{
	cy_en_sysint_status_t sysIntStatus;
    /* Configuration of Autonomous Analog FIFO Interrupt */
	const cy_stc_sysint_t AUT_ANALOG_FIFO_IRQ_cfg =
	{
		.intrSrc      = pass_interrupt_fifo_IRQn,
		.intrPriority = 3U,
	};
	/* Register FIFO interrupt service routine */
	sysIntStatus = Cy_SysInt_Init(&AUT_ANALOG_FIFO_IRQ_cfg, &analog_fifo_isr);
	if (sysIntStatus == CY_SYSINT_SUCCESS)
	{
		/* Enable interrupt in NVIC */
		NVIC_ClearPendingIRQ(pass_interrupt_fifo_IRQn);
		NVIC_EnableIRQ(pass_interrupt_fifo_IRQn);
	}
	else
	{
		CY_ASSERT(0);
	}

	/* Enable the FIFO0 level interrupt */
	Cy_AutAnalog_FIFO_SetInterruptMask(ANALOG_FIFO_IDX,CY_AUTANALOG_INT_FIFO_LEVEL0);

}

void analog_init(void)
{
    /* Variables to capture return value of functions */
    uint32_t status;

	/* Initialize Autonomous Analog  */
	status = Cy_AutAnalog_Init(&autonomous_analog_init);
	if (CY_AUTANALOG_SUCCESS != status)
    {
        handle_app_error();
    }    	
   
	if (CY_AUTANALOG_SUCCESS == status)
	{
		/* Advanced power controls:
		 * Autonomous Controller power cycling:	disabled (default)
		 * LP Oscillator power cycling        : disabled (default)
		 * SAR Core and Buffer power cycling  : enabled */
		Cy_AutAnalog_AdvPowerControl(false,false,true);

		/* LPOSC Trim */
		CY_SET_REG32(0x42EE01F0, 0x00100170);
		/* SAR BUFF0 Compensation Trim */
		CY_SET_REG32(0x42E80F08, 0x00000002);

		analog_interrupt_init();

		/* Start the AC */
		Cy_AutAnalog_StartAutonomousControl();

	}
	else
	{
		CY_ASSERT(0);
	}
}
#endif