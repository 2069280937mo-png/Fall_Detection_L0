
// c
#include <stdarg.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

// bsp
#include "pxi_nrf_system_clock.h"
#include "pxi_nrf_uart.h"
#include "pxi_nrf_i2c.h"
#include "pxi_nrf_gpio.h"


#include "pah831x_config.h"
#include "pah831x_comm.h"
#include "pah831x_main.h"

/*============================================================================
  Alg.h file
============================================================================*/
//HRD-Alg //
#include "pah_hrd_alg.h" 

//SHRD Alg //
#include "pah_shrd_alg.h" 

//SpO2 Alg//
#include "pah_spo2_alg.h" 

//HRV-Alg//
#include "pah_hrv_alg.h"

//STRESS-Alg//
#include "pah_stress_alg.h"

//RAW Algo//
#include "pah_ppg_raw.h" 



//***************Factory Test ********************//
#include "pah831x_factory_test_v3.h"  
//=================================================//

//#define UART_BUADRATE PXI_NRF_UART_BUADRATE_115200
#define UART_BUADRATE PXI_NRF_UART_BUADRATE_460800
#define INTERRUPT_INSTANCE PXI_NRF_GPIO_IN_13

#define DELAY_INIT_SEC (3)

//============================================================================
// Global variables
//============================================================================

ppg_data_out _ppg_data_out_alg;

ecg_data_out _ecg_data_out_alg;

int16_t acc_data[3*50];
uint16_t acc_num = 25 ;
uint8_t ppg_work_status = 0 ;


//========= IR TOUCH POLLING===========//	
#ifdef 	demo_ppg_Touch_polling_en_831x
 void demo_pah831x_Touch_polling(void);
#endif   	
	

/*============================================================================
 FUNCTION Define-Dri 
============================================================================*/

// HRD  //
#ifdef 	demo_ppg_HRD_dri_en_831x
void demo_ppg_HRD_dri_831x(void);
#endif

// SHRD  //
#ifdef 	demo_ppg_SHRD_dri_en_831x
void demo_ppg_SHRD_dri_831x(void);
#endif

//SpO2
#ifdef 	demo_ppg_SPO2_dri_en_831x
void demo_ppg_SPO2_dri_831x(void);
#endif

// HRV  //
#ifdef demo_ppg_HRV_dri_en_831x
void demo_ppg_HRV_dri_831x(void);
#endif

//STRESS
#ifdef demo_ppg_STRESS_dri_en_831x
void demo_ppg_STRESS_dri_831x(void);
#endif

//PPG RAW
#ifdef 	demo_ppg_RAW_dri_en_831x
void demo_ppg_RAW_dri_831x(void);
#endif



/*============================================================================
 FUNCTION Define-Polling
============================================================================*/


// HRD  //
#ifdef 	demo_ppg_HRD_polling_en_831x
void demo_ppg_HRD_polling_831x(void);
#endif

// SHRD  //
#ifdef 	demo_ppg_SHRD_polling_en_831x
void demo_ppg_SHRD_polling_831x(void);
#endif

//SpO2
#ifdef 	demo_ppg_SPO2_polling_en_831x
void demo_ppg_SPO2_polling_831x(void);
#endif

// HRV  //
#ifdef demo_ppg_HRV_polling_en_831x
void demo_ppg_HRV_polling_831x(void);
#endif

//STRESS
#ifdef demo_ppg_STRESS_polling_en_831x
void demo_ppg_STRESS_polling_831x(void);
#endif

//PPG_RAW
#ifdef 	demo_ppg_RAW_polling_en_831x
void demo_ppg_RAW_polling_831x(void);
#endif




/*============================================================================
 Test_pattern
============================================================================*/
// HRD //
#ifdef demo_HRD_testpattern_en
       void test_library_HRD(void);
#endif

// SpO2 //
#ifdef demo_SPO2_testpattern_en
       void test_library_SPO2(void);
#endif

// HRV //
#ifdef demo_HRV_testpattern_en
       void test_library_HRV(void);
#endif



static void handle_gpio_interrupt(pxi_nrf_gpio_in gpio_in, pxi_nrf_gpio_status gpio_status);
//============================================================================
// Private function
//============================================================================
static void board_init(void/*main_state *this*/);


static void handle_gpio_interrupt(pxi_nrf_gpio_in gpio_in, pxi_nrf_gpio_status gpio_status)
{
    if (gpio_in == INTERRUPT_INSTANCE)
    {
        if (gpio_status == PXI_NRF_GPIO_STATUS_HIGH)
        {
            pah_interrupt_handle();
        }
    }
}
//============================================================================
// Public functions
//============================================================================
int main(void)
{
   // UNUSED_VAR(pah_plat_print);
    
   // memset(&_state, 0, sizeof(_state));
    
    board_init(/*&_state*/);   
    

//========= IR TOUCH POLLING===========//	
#ifdef 	demo_ppg_Touch_polling_en_831x
    demo_pah831x_Touch_polling();
#endif   	
	
	
/*============================================================================
For PPG_Dri_MODE
============================================================================*/ 
//HRD//
#ifdef 	demo_ppg_HRD_dri_en_831x
   LOG_PRINT("Select demo_ppg_HRD_dri_en_831x \n\n");
    demo_ppg_HRD_dri_831x();
#endif
//SHRD//
#ifdef 	demo_ppg_SHRD_dri_en_831x
   LOG_PRINT("Select demo_ppg_SHRD_dri_en_831x \n\n");
    demo_ppg_SHRD_dri_831x();
#endif
//SPO2//
#ifdef 	demo_ppg_SPO2_dri_en_831x
   LOG_PRINT("Select demo_ppg_SPO2_dri_en_831x \n\n");
    demo_ppg_SPO2_dri_831x();
#endif

// HRV  //
#ifdef demo_ppg_HRV_dri_en_831x
   LOG_PRINT("Select demo_ppg_HRV_dri_en_831x \n\n");
   demo_ppg_HRV_dri_831x();
#endif

//STRESS
#ifdef demo_ppg_STRESS_dri_en_831x
   LOG_PRINT("Select demo_ppg_STRESS_dri_en_831x \n\n");
   demo_ppg_STRESS_dri_831x();
#endif 

//RAW DATA
#ifdef 	demo_ppg_RAW_dri_en_831x
    LOG_PRINT("Select demo_ppg_RAW_dri_en_831x \n\n");
    demo_ppg_RAW_dri_831x();
#endif




/*============================================================================
For PPG_Polling_MODE
============================================================================*/      
//HRD//
#ifdef 	demo_ppg_HRD_polling_en_831x
    LOG_PRINT("Select demo_ppg_HRD_polling_en_831x \n\n"); 
    demo_ppg_HRD_polling_831x();
#endif
//SHRD//
#ifdef 	demo_ppg_SHRD_polling_en_831x
    LOG_PRINT("Select demo_ppg_SHRD_polling_en_831x \n\n"); 
    demo_ppg_SHRD_polling_831x();
#endif
//SPO2//
#ifdef 	demo_ppg_SPO2_polling_en_831x
    LOG_PRINT("Select demo_ppg_SPO2_polling_en_831x \n\n"); 
    demo_ppg_SPO2_polling_831x();
#endif

// HRV  //
#ifdef demo_ppg_HRV_polling_en_831x
    LOG_PRINT("Select demo_ppg_HRV_polling_en_831x \n\n"); 
    demo_ppg_HRV_polling_831x();       
#endif

//STRESS
#ifdef demo_ppg_STRESS_polling_en_831x
    LOG_PRINT("Select demo_ppg_STRESS_polling_en_831x \n\n" ); 
    demo_ppg_STRESS_polling_831x();
#endif

#ifdef 	demo_ppg_RAW_polling_en_831x
    LOG_PRINT("Select demo_ppg_RAW_polling_en_831x \n\n" ); 
    demo_ppg_RAW_polling_831x();
#endif


/*============================================================================
For Factory Test
============================================================================*/   
//  Factory Test  //
#ifdef demo_factory_test_en_831x
   demo_factory_test_V3();
#endif

/*============================================================================
For Test_pattern
============================================================================*/   
// HRD
#ifdef 	demo_ppg_HRD_testpattern_en_831x
    LOG_PRINT("Select demo_HRD_testpattern_en \n\n"); 
   test_library_HRD();
#endif
//SPO2//
#ifdef 	demo_ppg_SPO2_testpattern_en_831x
    LOG_PRINT("Select demo_SPO2_testpattern_en \n\n"); 
    test_library_SPO2();
#endif

//HRV
#ifdef demo_HRV_testpattern_en
    LOG_PRINT("Select demo_HRV_testpattern_en \n\n"); 
    test_library_HRV();
#endif




}

//============================================================================
// Private function
//============================================================================
static void board_init(void/*main_state *this*/)
{
    // time
    pxi_nrf_system_clock_init();
    
    // uart
    pxi_nrf_uart_setting uart_setting = {
        .buadrate = UART_BUADRATE,
    };
    pxi_nrf_uart_init(&uart_setting);

    // gpio
    pxi_nrf_gpio_in_init();
    pxi_nrf_gpio_in_set_interrupt_handler(handle_gpio_interrupt);
 //   pxi_nrf_gpio_in_pull(INTERRUPT_INSTANCE, PXI_NRF_GPIO_PULL_TYPE_PULLDOWN);

    // i2c
    pxi_nrf_i2c_setting i2c_setting = {
        .frequency = PXI_NRF_I2C_FREQUENCY_400K,
        .pin_pull  = PXI_NRF_I2C_PIN_NOPULL/*PXI_NRF_I2C_PIN_PULLUP*/,
    };
    pxi_nrf_i2c_init(&i2c_setting);
    
}


//========= IR TOUCH POLLING===========//
#ifdef 	demo_ppg_Touch_polling_en_831x
void demo_pah831x_Touch_polling(void)
{


    uint8_t i = 0 ;
    uint8_t j= 0 ;
    uint32_t ir_touch_value[30]={0};
    //SENSOR_ENABLE

        pah831x_sensor_init();
    #if defined(PPG_MODE_ONLY)    
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_TOUCH_ONLY,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
    #else
        pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_TOUCH_ONLY,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
    #endif

    

    while (true)
    {
        pah831x_sensor_task();

        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
           LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);

            
            if(_ppg_data_out_alg.ch_num==1)
            {
                LOG_PRINT("Touch_value , %d ",_ppg_data_out_alg.sample_num_per_ch);
                uint32_t *ppg_data = (uint32_t*)_ppg_data_out_alg.ppg_raw_data;
                
                for(i= 0 ; i <_ppg_data_out_alg.sample_num_per_ch;i++)
                {
                    ir_touch_value[i]=(ppg_data[i])>>6;
                    LOG_PRINT(" %d, ", ir_touch_value[i]);
                }
                 LOG_PRINT("\n");

            }

            clear_ppg_data_ready();
        }
 

        pxi_nrf_delay_ms(900);
        

        //SENSOR_DISABLE
        /****** If user want to stop ppg flow ,Please call pah_sensor_stop()******/
        //pah_sensor_stop()
        //ppg_work_setting = PAH831X_PPG_REG_SETTING_IDLE ;

    }
}
#endif


//========= HRD-DRI===========//
#ifdef 	demo_ppg_HRD_dri_en_831x
void demo_ppg_HRD_dri_831x(void)
{
    uint8_t hr_out             = 0 ;
    uint8_t hr_trust_level_out = 0 ;
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#endif
    hr_algorithm_init(); 
     ppg_work_status = get_ppg_enable() ;
        
    while (true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            report_fifo_data_hr(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_trust_level_out,
                _ppg_data_out_alg.is_touched,
                1  
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            hr_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hr_algorithm_close()
        //pah_sensor_stop();
        //hr_algorithm_close();
    }
}
#endif

//========== HRD-Polling========//
#ifdef 	demo_ppg_HRD_polling_en_831x
void demo_ppg_HRD_polling_831x(void)
{
    uint8_t hr_out             = 0 ;
    uint8_t hr_trust_level_out = 0 ;
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_1 ,PAH831X_ECG_REG_SETTING_IDLE,20,50 );
#endif
    hr_algorithm_init();  
     ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
            
            report_fifo_data_hr(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_trust_level_out,
                _ppg_data_out_alg.is_touched ,
                1                
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            hr_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        pxi_nrf_delay_ms(200);
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hr_algorithm_close()
        //pah_sensor_stop();
        //hr_algorithm_close();
    }
}
#endif


//========= SHRD-DRI===========//
#ifdef 	demo_ppg_SHRD_dri_en_831x
void demo_ppg_SHRD_dri_831x(void)
{
    float hr_out        = 0 ;
    float hr_grader_out = 0 ;
    

    
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_init();
    ppg_work_status = get_ppg_enable() ;    
    while (true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched,
                1  
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & shrd_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
    }
}
#endif

//========== SHRD-Polling========//
#ifdef 	demo_ppg_SHRD_polling_en_831x
void demo_ppg_SHRD_polling_831x(void)
{
    float hr_out        = 0 ;
    float hr_grader_out = 0 ;
    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_init(); 
    ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
            
            report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched ,
                1                
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        pxi_nrf_delay_ms(200);
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & shrd_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
    }
}
#endif


//====== SpO2-Dri======  //
#ifdef demo_ppg_SPO2_dri_en_831x
void demo_ppg_SPO2_dri_831x(void)
{
    uint8_t got_time_out              = 0    ; 
    float hr_out = 0 ;
    float hr_grader_out = 0 ;
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_close();
    spo2_algorithm_close(); 
     ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        pah831x_sensor_task();
 
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            
             report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched,
                0
                
            );
    
            report_fifo_data_spo2(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &got_time_out,
                _ppg_data_out_alg.is_touched,  
                hr_out,
                1
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            spo2_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }

        // If user want to stop ppg flow ,Please call pah_sensor_stop() & spo2_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
        //spo2_algorithm_close();

    }
}
#endif

//=======SpO2 Polling========= //
#ifdef 	demo_ppg_SPO2_polling_en_831x
void demo_ppg_SPO2_polling_831x(void)
{
    uint8_t got_time_out              = 0    ; 
    float hr_out = 0 ;
    float hr_grader_out = 0 ;    
    pah831x_sensor_init();
#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_2 ,PAH831X_ECG_REG_SETTING_IDLE,25,40 );
#endif
    shrd_algorithm_close();
    spo2_algorithm_close();
	ppg_work_status = get_ppg_enable() ;
    while (true)
    {
        
		pxi_nrf_delay_ms(200);
		pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
    
            report_fifo_data_shrd(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &hr_out,
                &hr_grader_out,
                _ppg_data_out_alg.is_touched,
                0
                
            );
    
            report_fifo_data_spo2(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                &got_time_out,
                _ppg_data_out_alg.is_touched,  
                hr_out,
                1
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            shrd_algorithm_close();
            spo2_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }

        
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & spo2_algorithm_close()
        //pah_sensor_stop();
        //shrd_algorithm_close();
        //spo2_algorithm_close();

    }
}
#endif

//========= HRV-DRI=========//
#ifdef demo_ppg_HRV_dri_en_831x
void demo_ppg_HRV_dri_831x(void)
{
    float   HRV_out                = 0.0f ;
    uint8_t HRV_withHR             = 0.0f ;
    float   HRV_singal_quality     = 0.0f ;
    uint8_t got_HRV                = 0    ;
    uint8_t HRV_Anomaly            = 0    ;
    uint8_t got_hrv                = 0    ;
    uint8_t got_time_out              = 0    ;
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );
#endif    
    
    hrv_algorithm_close(); 
     ppg_work_status = get_ppg_enable() ; 
    while(true)
    {
        pah831x_sensor_task();   
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;

              report_fifo_data_hrv(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*acc_num*/, 
                &HRV_out,               
                &HRV_withHR,                 
                &HRV_singal_quality,
                &HRV_Anomaly,    
                &got_hrv,
                &got_time_out,
                _ppg_data_out_alg.is_touched  ,
                LOG_DATA_ENABLE,
				25
            );
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
            hrv_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        if(got_hrv==1 || got_time_out==1)
        {
            pah_sensor_stop();
            hrv_algorithm_close();
            got_hrv=0;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();


    }
}
#endif

//======== HRV-Polling=======//
#ifdef demo_ppg_HRV_polling_en_831x
void demo_ppg_HRV_polling_831x(void)
{
    
    float   HRV_out                = 0.0f ;
    uint8_t HRV_withHR             = 0.0f ;
    float   HRV_singal_quality     = 0.0f ;
    uint8_t got_HRV                = 0    ;
    uint8_t HRV_Anomaly            = 0    ;
    uint8_t got_hrv                = 0    ;
    uint8_t got_time_out              = 0    ; 
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_HRV/*interrupt_report_num*/,40/*sample_period*/ );

#endif

    hrv_algorithm_close(); 
    ppg_work_status = get_ppg_enable() ;
    while(true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {

            _ppg_data_out_alg = get_ppg_data_out() ;
          
             report_fifo_data_hrv(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*acc_num*/, 
                &HRV_out,               
                &HRV_withHR,                 
                &HRV_singal_quality,
                &HRV_Anomaly,    
                &got_hrv,
                &got_time_out,
                _ppg_data_out_alg.is_touched  ,
                LOG_DATA_ENABLE,
				25
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
                hrv_algorithm_close();
                ppg_work_status = get_ppg_enable() ;
        }
         pxi_nrf_delay_ms(800);
        if(got_hrv==1 || got_time_out==1)
        {
                pah_sensor_stop();
                hrv_algorithm_close();
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();
        
    }
}
#endif


//========= STRESS-DRI=========//
#ifdef demo_ppg_STRESS_dri_en_831x
void demo_ppg_STRESS_dri_831x(void)
{
    
    float       Stress_out                = 0.0f ;
    uint8_t     Stress_withHR             = 0.0f ;
    float       Stress_singal_quality     = 0.0f ;
    uint8_t     got_stress                = 0    ;
    uint8_t     Stress_Anomaly            = 0    ;
    uint8_t     Stress_Enable             = 0    ;
    int32_t     score                     = 50   ;           
    
    
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );
#endif    
    
    stress_algorithm_close(); 
    ppg_work_status = get_ppg_enable() ;
    while(true)
    {
        pah831x_sensor_task();   
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;

             
            report_fifo_data_stress(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                _ppg_data_out_alg.sample_num_per_ch/*acc_num*/, 
                &Stress_out,               
                &Stress_withHR,                 
                &Stress_singal_quality,
                &Stress_Anomaly,  
                &got_stress,
                _ppg_data_out_alg.is_touched ,
                score  ,         
                1
            );
            
            
            
            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
            stress_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
        if(got_stress==1 )
        {
            pah_sensor_stop();
            stress_algorithm_close();
            got_stress=0;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();


    }
}
#endif

//======== STRESS-Polling=======//
#ifdef demo_ppg_STRESS_polling_en_831x
void demo_ppg_STRESS_polling_831x(void)
{
    
    float       Stress_out                = 0.0f ;
    uint8_t     Stress_withHR             = 0.0f ;
    float       Stress_singal_quality     = 0.0f ;
    uint8_t     got_stress                = 0    ;
    uint8_t     Stress_Anomaly            = 0    ;
    uint8_t     Stress_Enable             = 0    ;
    int32_t     score                     = 50   ;           
    
    //memset(&_ppg_data_out_alg, 0, sizeof(_ppg_data_out_alg));
    pah831x_sensor_init();

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE  ,PAH831X_PPG_REG_SETTING_3 ,PAH831X_ECG_REG_SETTING_IDLE,PPG_WATERMARK_STRESS/*interrupt_report_num*/,40/*sample_period*/ );

#endif

    stress_algorithm_close();
    ppg_work_status = get_ppg_enable() ;
    while(true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {

            _ppg_data_out_alg = get_ppg_data_out() ;
          
            report_fifo_data_stress(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                _ppg_data_out_alg.sample_num_per_ch/*acc_num*/, 
                &Stress_out,               
                &Stress_withHR,                 
                &Stress_singal_quality,
                &Stress_Anomaly,  
                &got_stress,
                _ppg_data_out_alg.is_touched ,
                score  ,         
                1
            );

            clear_ppg_data_ready();
        }
        if((get_ppg_enable())!=(ppg_work_status))
        {
            stress_algorithm_close();
            ppg_work_status = get_ppg_enable() ;
        }
         pxi_nrf_delay_ms(800);
        if(got_stress==1 )
        {
            pah_sensor_stop();
            stress_algorithm_close();
            got_stress = 0 ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & hrv_algorithm_close()
        //pah_sensor_stop();
        //hrv_algorithm_close();
        
    }
}
#endif



#ifdef 	demo_ppg_RAW_dri_en_831x
void demo_ppg_RAW_dri_831x(void)
{
    uint8_t ppg_count             = 0 ;
    //uint8_t ppg_work_flag= 0;
    pah831x_sensor_init();
    //SENSOR_ENABLE

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,128,3.91f);
#else
    pah831x_sensor_start(PAH831X_WORK_DRI ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,128,3.91f );
#endif


    raw_ppg_init();   

    while (true)
    {
        pah831x_sensor_task();
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);

            report_ppg_fifo_data(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                _ppg_data_out_alg.is_touched  
            );

            clear_ppg_data_ready();
           
            
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            ppg_work_status = get_ppg_enable() ;
        }
        // If user want to stop ppg flow ,Please call pah_sensor_stop() & raw_algorithm_close()
        //pah_sensor_stop();
        //raw_ppg_close();
    }
}
#endif

#ifdef 	demo_ppg_RAW_polling_en_831x
void demo_ppg_RAW_polling_831x(void)
{
    uint8_t ppg_count             = 0 ;
    pah831x_sensor_init();
    

#if defined(PPG_MODE_ONLY)    
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_ALWAYS_RUN,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,256,3.91f );
#else
    pah831x_sensor_start(PAH831X_WORK_POLLING ,PAH831X_INIT_AUTO_MODE,PAH831X_PPG_REG_SETTING_7 ,PAH831X_ECG_REG_SETTING_IDLE,256,3.91f );
#endif

    raw_ppg_init();  
    //ppg_alg_flag |= pah_alg_mode_HR;
    while (true)
    {
        pah831x_sensor_task();
  
        if(get_ppg_data_ready())
        {
            _ppg_data_out_alg = get_ppg_data_out() ;
            LOG_PRINT("Touch_value = %d \n", _ppg_data_out_alg.touch_value);
            
            report_ppg_fifo_data(
                (uint32_t)_ppg_data_out_alg.end_timestamp,     
                _ppg_data_out_alg.duration, 
                (uint32_t*)_ppg_data_out_alg.ppg_raw_data,
                _ppg_data_out_alg.ppg_dac_data,
                _ppg_data_out_alg.sample_num_per_ch,
                _ppg_data_out_alg.ch_num,
                acc_data,
                acc_num/*25*/, 
                _ppg_data_out_alg.is_touched  
            );
            //LOG_PRINT("_ppg_data_out_alg.is_touched  %d\n",  _ppg_data_out_alg.is_touched );
//    
            clear_ppg_data_ready();
            

            
        }
        if((get_ppg_enable())!=(ppg_work_status)){
            ppg_work_status = get_ppg_enable() ;
        }
        pxi_nrf_delay_ms(500);

        // If user want to stop ppg flow ,Please call pah_sensor_stop() & raw_algorithm_close()
        //pah_sensor_stop();
        //raw_ppg_close();
    }
}
#endif


