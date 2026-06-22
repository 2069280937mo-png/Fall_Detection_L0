
#include <stdarg.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

#include "pxi_nrf_system_clock.h"
#include "pxi_nrf_uart.h"
#include "pxi_nrf_i2c.h"
#include "pxi_nrf_gpio.h"

#include "pah831x_comm.h"

/* 包含统一的LOG管控系统 */
#include "log_control.h"

//***************Factory Test ********************//
#include "pah831x_factory_test_v4.h"  
//=================================================//

//#define FACTORY_1_LED
#define FACTORY_2_LED



void demo_factory_test_V4(void)
{
    uint16_t sensor_pid = 0 ;
    pah831x_read_id(&sensor_pid);

    if(sensor_pid==0x8311)
    {
        LOG_INFO("PAH831X-FACTORY: ID Check Success. Sensor_pid = 0x%x \n",sensor_pid);
    }
    else
    {
        LOG_ERROR("PAH831X-FACTORY: ID Check Fail.    Sensor_pid = 0x%x \n",sensor_pid);
        return;
    }
    LOG_INFO("PAH831X-FACTORY: PAH831X_VERIFY_REG_VERSION = 0x%x \n",get_pah813x_verify_reg_version());
#ifdef FACTORY_1_LED
    //Check Light_Leak_Test
    demo_factory_mode(Light_Leak_Test_1_LED);

    //Check_Brightness_PCB_Only

    demo_factory_mode(Check_Brightness_PCB_Only_test_1_Side_A_1_LED);    
    
    demo_factory_mode(Check_Brightness_PCB_Only_test_2_Side_B_1_LED); 


//    //Check_Brightness_with_mechanical_cover
//  
    demo_factory_mode(Check_Brightness_with_mechanical_cover_test_1_Side_A_1_LED);    
    
    demo_factory_mode(Check_Brightness_with_mechanical_cover_test_2_Side_B_1_LED); 
    
    demo_factory_mode(Check_Brightness_with_mechanical_cover_test_3_Side_C_1_LED); 
    
    demo_factory_mode(Check_Brightness_with_mechanical_cover_test_4_Side_D_1_LED); 
    
    //INT_TEST
    demo_factory_mode(INT_TEST);
    
#endif

#ifdef FACTORY_2_LED
    //Check Light_Leak_Test
    demo_factory_mode(Light_Leak_Test_2_LED);

    //Check_Brightness_PCB_Only

    demo_factory_mode(Check_Brightness_PCB_Only_test_1_Side_A_2_LED);    
    
    demo_factory_mode(Check_Brightness_PCB_Only_test_2_Side_B_2_LED); 
//    //INT_TEST
    demo_factory_mode(INT_TEST);

//    //Check_Brightness_with_mechanical_cover
//  
    demo_factory_mode(Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED);    
    
    demo_factory_mode(Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED); 
#endif



    demo_factory_mode(Check_PPG_AFE_BUILT_IN_TEST);
 
 


}
