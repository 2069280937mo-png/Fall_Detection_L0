#include <stdlib.h>
#include <stdarg.h>

// 添加兼容的头文件
#include "FreeRTOS.h"
#include "task.h"
#include "pah831x_comm.h"  // 使用英飞凌平台的I2C通信接口
#include "cy_gpio.h"// 如果需要GPIO操作
#include "cycfg_pins.h"
#include "cy_sysint.h"
#include "log_control.h"   // 统一的LOG管控系统

// include Factory test.h
#include "pah831x_factory_test_v4.h"
#include "pah831x_verify_reg_v4_20251013.h"
#include "pah831x_verify_cal_v4.h"

/*============================================================================
TYPE DEFINITIONS
============================================================================*/
typedef const uint8_t(*register_array_t)[2];
typedef const uint16_t(*test_spec_array_t)[3];
//V3.5
typedef struct {
    register_array_t        test_register_array;
    uint32_t                test_register_array_length;
    test_spec_array_t       test_spec_array;
} pah831x_reg_spec_array_s;

typedef struct {
    register_array_t        test_register_cal_array;
    uint32_t                test_register_cal_array_length;

} pah831x_reg_cal_array_s;

/*============================================================================
PRIVATE GLOBAL VARIABLES
============================================================================*/
static pah831x_reg_spec_array_s    g_state;

static pah831x_reg_cal_array_s    g_state_cal;

// 修改GPIO引脚定义为英飞凌平台兼容的引脚
// #define GPIO_INPUT_PIN_INT1 13  /**< Pin number for INT1. */
// #define GPIO_INPUT_PIN_INT2 14  /**< Pin number for INT2. */

// 使用项目中定义的INT引脚，从ppg.h中获取
#include "ppg.h"  // 包含PPG模块的头文件以获取INT引脚定义

// 定义PPG中断引脚 - 从GeneratedSource获取
#define PPG_INT_PIN_NUM PPG_INT_PIN

// 中断标志变量
static volatile bool g_ppg_int_occurred = false;
static volatile bool g_ppg_int_state = false;

// GPIO中断处理函数
static void ppg_int_handler(void)
{
    // 清除中断
    Cy_GPIO_ClearInterrupt(PPG_INT_PORT, PPG_INT_PIN);

    // 读取引脚状态
    g_ppg_int_state = Cy_GPIO_Read(PPG_INT_PORT, PPG_INT_PIN);
    g_ppg_int_occurred = true;
}

#define UINT32_FROM_UINT8(data0, data1, data2, data3)   ((uint32_t)((data0 << 0) | (data1 << 8) | (data2 << 16) | (data3 << 24)))

#define PAH_SET_BIT(var,pos)        do { ((var) |= (1 << (pos))); } while(0)
#define PAH_CLEAR_BIT(var,pos)      do { ((var) &= ~(1 << (pos))); } while(0)
#define PAH_CHECK_BIT(var,pos)      (((var) >> (pos)) & 1)

static bool pah831x_comm_write(uint8_t addr, uint8_t data);
static bool pah831x_comm_read(uint8_t addr, uint8_t *data);

static uint8_t check_table[14]=
{
    0x00,
    0x03,
    0x06,
    0x09,
    0x0C,
    0x0F,
    0x12,
    0x16,
    0x19,
    0x1C,
    0x1F,
    0x22,
    0x25,
    0x28,
};
static uint8_t  reg_bank = 0xFF;

static bool pah831x_comm_write(uint8_t addr, uint8_t data)
{
    uint8_t i = 0 ;
    uint8_t data_read = 0 ;
    uint8_t data_out = 0 ;
    if(addr==0x7F)
    {
        reg_bank = data ;
    }else if(reg_bank == 0x04)
    {
        for (i=0; i<14; i++)
        {
            if(addr==check_table[i])
            {
                pah831x_comm_read(addr,&data_read);
                data_out = (data_read&0x0F)+ (data&0xF0);
                // 替换pxi_nrf_i2c_write为pah_comm_i2c_write
                pah_ret result = pah_comm_i2c_write(addr, &data_out, 1);
                return (result == PAH_RET_SUCCESS) ? true : false;
            }
        }
    }

    // 替换pxi_nrf_i2c_write为pah_comm_i2c_write
    pah_ret result = pah_comm_i2c_write(addr, &data, 1);
    return (result == PAH_RET_SUCCESS) ? true : false;
}

static bool pah831x_comm_read(uint8_t addr, uint8_t *data)
{
    // 替换pxi_nrf_i2c_read为pah_comm_i2c_read
    pah_ret result = pah_comm_i2c_read(addr, data, 1);
    return (result == PAH_RET_SUCCESS) ? true : false;
}

static bool pah831x_comm_burstread(uint8_t addr, uint8_t *data, uint16_t num)
{
    uint16_t read_num=num ;
    uint16_t read_index = 0 ;
    while(read_num>250)
    {
        // 替换pxi_nrf_i2c_read为pah_comm_i2c_read
        pah_ret result = pah_comm_i2c_read(addr, data+read_index, 250);
        if(result != PAH_RET_SUCCESS) return false;
        read_index+=250;
        read_num = read_num- 250;
    }
    // 替换pxi_nrf_i2c_read为pah_comm_i2c_read
    pah_ret result = pah_comm_i2c_read(addr, data+read_index, read_num);
    return (result == PAH_RET_SUCCESS) ? true : false;
}

void pah831x_delay_ms(uint16_t delay_ms)
{
    // 替换pxi_nrf_delay_ms为FreeRTOS的vTaskDelay
    vTaskDelay(pdMS_TO_TICKS(delay_ms));
}

static void pah831x_startup(void)
{
    pah831x_comm_write(0x7f, 0x03);  //bank3
    pah831x_comm_write(0x01, 0x01);  //0x01:PD_Mode_EnH
    //pah831x_delay_ms(10);
    pah831x_delay_ms(2);
    pah831x_comm_write(0x7f, 0x03);  //bank3
    pah831x_comm_write(0x01, 0x00);  //0x01:PD_Mode_EnH
    pah831x_delay_ms(10);
    //pah831x_delay_ms(2);
}

void pah831x_read_id(uint16_t *id)
{
    uint16_t data=0 ;
    pah831x_startup();
    pah831x_comm_write(0x7f, 0x00);   //bank0
    pah831x_comm_burstread(0x00, (uint8_t*)&data, 2);//Product_ID: deault:0x8311
    *id= data ;
    uint8_t version = 0 ;
    pah831x_comm_read(0x02,&version);
    LOG_DEBUG("PAH831X-FACTORY: Product_ID = 0x%x ,version  0x%x\n",data,version);
}

uint32_t get_pah813x_verify_reg_version(void)
{
    return PAH831X_VERIFY_REG_VERSION ;
}

static void pah831x_powerdown(void)
{
    pah831x_comm_write(0x7f, 0x03);  //bank3
    pah831x_comm_write(0x01, 0x01);  //0x01:PD_Mode_EnH
    pah831x_delay_ms(10);
}

static void pah831x_update_flag(void)
{
    pah831x_comm_write(0x7f, 0x00);  //bank0
    pah831x_comm_write(0x7e, 0x80);  //
    pah831x_delay_ms(10);
}

static void pah831x_start_tg(void)
{
    pah831x_comm_write(0x7f, 0x00);  //bank0
    pah831x_comm_write(0x07, 0x01);  //TG enable
    pah831x_delay_ms(10);
}

static void pah831x_write_reg_array(const uint8_t reg_array[][2], uint16_t length)
{
    uint16_t i;
    for (i=0; i<length; i++)
    {
        pah831x_comm_write(reg_array[i][0], reg_array[i][1]);
    }
}

static void pah831x_get_channel_num(const uint8_t reg_array[][2], uint16_t length , uint8_t *channel_en_num , uint16_t *channel_en_bit_out)
{
    uint16_t i;
    int8_t bank_num = -1 ;
    uint16_t channel_en_ch_real=0;
    uint16_t channel_en_bit = 0 ;
    for (i=0; i<length; i++)
    {
        if((reg_array[i][0]==0x7F) && (bank_num!=reg_array[i][1]))
        {
            bank_num = reg_array[i][1] ;
        }
        if( bank_num == 0)
        {
            if(reg_array[i][0]==0x50)//CH_A
            {
                if((reg_array[i][1]&0x01)!=0)
                {
                    channel_en_bit+=1;
                }
                if((reg_array[i][1]&0x02)!=0)
                {
                    channel_en_bit+=2;
                }
            }else if(reg_array[i][0]==0x51)//CH_B
            {
                if((reg_array[i][1]&0x01)!=0)
                {
                    channel_en_bit+=4;
                }
                if((reg_array[i][1]&0x02)!=0)
                {
                    channel_en_bit+=8;
                }
            }else if(reg_array[i][0]==0x52)//CH_C
            {
                if((reg_array[i][1]&0x01)!=0)
                {
                    channel_en_bit+=16;
                }
                if((reg_array[i][1]&0x02)!=0)
                {
                    channel_en_bit+=32;
                }
            }else if(reg_array[i][0]==0x53)//CH_D
            {
                if((reg_array[i][1]&0x01)!=0)
                {
                    channel_en_bit+=64;
                }
                if((reg_array[i][1]&0x02)!=0)
                {
                    channel_en_bit+=128;
                }
            }else if(reg_array[i][0]==0x70)//CH_E
            {
                if((reg_array[i][1]&0x01)!=0)
                {
                    channel_en_bit+=256;
                }
                if((reg_array[i][1]&0x02)!=0)
                {
                    channel_en_bit+=512;
                }
            }else if(reg_array[i][0]==0x71)//CH_F
            {
                if((reg_array[i][1]&0x01)!=0)
                {
                    channel_en_bit+=1024;
                }
                if((reg_array[i][1]&0x02)!=0)
                {
                    channel_en_bit+=2048;

                }
            }else if(reg_array[i][0]==0x1B)
            {
                channel_en_ch_real += (reg_array[i][1]& 0xF );
            }else if(reg_array[i][0]==0x68)
            {
                channel_en_ch_real += ((reg_array[i][1]& 0x3 )<<4);
            }
        }
    }

    for (i=0; i<6; i++)
    {
        if(PAH_CHECK_BIT(channel_en_ch_real,i))
        {
            if(PAH_CHECK_BIT(channel_en_bit,2*i))
            {
                PAH_SET_BIT(*channel_en_bit_out,2*i);
                *channel_en_num+=1;
            }
            if(PAH_CHECK_BIT(channel_en_bit,2*i+1))
            {
                PAH_SET_BIT(*channel_en_bit_out,2*i+1);
                *channel_en_num+=1;
            }
        }
    }
    //LOG_DEBUG("PAH831X-FACTORY: channel_en_ch_real = %d ,channel_en_bit  0x%x\n",channel_en_ch_real,channel_en_bit);
    //LOG_DEBUG("PAH831X-FACTORY: channel_en_num = %d ,channel_en_bit_out  0x%x\n",*channel_en_num,*channel_en_bit_out);
}

static bool pah831x_factory_test_INT(uint16_t *int1_l, uint16_t *int1_h,uint16_t *int2_l, uint16_t *int2_h)
{
    bool verify_result= true ;

    // 初始化中断标志
    g_ppg_int_occurred = false;
    g_ppg_int_state = false;

    // 配置系统中断结构
    cy_stc_sysint_t ppg_int_cfg = {
        .intrSrc = PPG_INT_IRQ,
        .intrPriority = 7
    };

    // 初始化PPG_INT引脚
    Cy_GPIO_Pin_FastInit(PPG_INT_PORT, PPG_INT_PIN,
                         CY_GPIO_DM_HIGHZ, 1, HSIOM_SEL_GPIO);

    // 注册中断处理函数
    Cy_SysInt_Init(&ppg_int_cfg, &ppg_int_handler);

    // 配置中断边沿（下降沿触发，因为PPG_INT通常是下降沿触发）
    Cy_GPIO_SetInterruptEdge(PPG_INT_PORT, PPG_INT_PIN, CY_GPIO_INTR_FALLING);

    // 清除可能存在的中断标志
    Cy_GPIO_ClearInterrupt(PPG_INT_PORT, PPG_INT_PIN);

    // 启用中断
    Cy_GPIO_SetInterruptMask(PPG_INT_PORT, PPG_INT_PIN, 1);

    // 启用全局中断
    NVIC_EnableIRQ(PPG_INT_IRQ);

    pah831x_startup();
    pah831x_write_reg_array(pah831x_verify_int_test_1_array,sizeof(pah831x_verify_int_test_1_array)/2);
    //pah831x_update_flag();

    // 等待中断发生或超时
    uint32_t timeout = 200; // 200ms超时
    uint32_t count = 0;
    g_ppg_int_occurred = false;
    while(!g_ppg_int_occurred && count < timeout) {
        pah831x_delay_ms(1);
        count++;
    }

    *int1_l = g_ppg_int_state ? 1 : 0;

    // 重置中断标志
    g_ppg_int_occurred = false;
    g_ppg_int_state = false;

    pah831x_write_reg_array(pah831x_verify_int_test_2_array,sizeof(pah831x_verify_int_test_2_array)/2);

    // 等待中断发生或超时
    count = 0;
    while(!g_ppg_int_occurred && count < timeout) {
        pah831x_delay_ms(1);
        count++;
    }

    *int1_h = g_ppg_int_state ? 1 : 0;

    LOG_DEBUG("PAH831X-FACTORY: INT1-Low  %d\n",*int1_l);
    LOG_DEBUG("PAH831X-FACTORY: INT1-High %d\n",*int1_h);

    if((*int1_l==0)&&(*int1_h==1))
    {
        verify_result= true  ;
    }else
    {
        verify_result= false;
    }

    // 禁用中断
    NVIC_DisableIRQ(PPG_INT_IRQ);
    Cy_GPIO_SetInterruptMask(PPG_INT_PORT, PPG_INT_PIN, 0);

    pah831x_powerdown();
    return verify_result ;
}

bool pah831x_factory_test_Check_ADC(uint8_t test_mode,uint32_t *touch, uint16_t *adc_data)
{
    uint16_t channel_en_bit = 0 ;
    uint8_t channel_en_num = 0 ;
    uint8_t i = 0 ;
    uint16_t adc_value = 0 ;
    uint16_t adc_value_on = 0 ;
    uint16_t adc_value_off = 0 ;
    uint32_t touch_value = 0 ;
    uint8_t read_index_1 = 0 ;
    uint8_t read_index_2 = 0 ;
    uint8_t ppg_1_2  = 0 ;
    bool verify_result= true ;

    switch(test_mode)
    {
        case Check_Brightness_PCB_Only_test_1_Side_A_2_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_1_Side_A_2_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_1_Side_A_2_LED)/2;
            g_state.test_spec_array = Brightness_PCB_Only_Spec_test_1_Side_A_2_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_Side_A_2_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_Side_A_2_LED)/2;

        break;
        case Check_Brightness_PCB_Only_test_2_Side_B_2_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_2_Side_B_2_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_2_Side_B_2_LED)/2;
            g_state.test_spec_array = Brightness_PCB_Only_Spec_test_2_Side_B_2_LED;


            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_Side_B_2_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_Side_B_2_LED)/2;

        break;
        case Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_1_Side_A_2_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_1_Side_A_2_LED)/2;
            g_state.test_spec_array = Brightness_with_cover_Spec_test_1_Side_A_2_LED;


            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_Side_A_2_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_Side_A_2_LED)/2;

        break;
        case Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_2_Side_B_2_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_2_Side_B_2_LED)/2;
            g_state.test_spec_array = Brightness_with_cover_Spec_test_2_Side_B_2_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_Side_B_2_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_Side_B_2_LED)/2;

        break;
        case Check_Brightness_PCB_Only_test_1_Side_A_1_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_1_Side_A_1_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_1_Side_A_1_LED)/2;
            g_state.test_spec_array = Brightness_PCB_Only_Spec_test_1_Side_A_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_Side_A_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_Side_A_1_LED)/2;

        break;
        case Check_Brightness_PCB_Only_test_2_Side_B_1_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_2_Side_B_1_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_2_Side_B_1_LED)/2;
            g_state.test_spec_array = Brightness_PCB_Only_Spec_test_2_Side_B_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_Side_B_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_Side_B_1_LED)/2;

        break;
        case Check_Brightness_with_mechanical_cover_test_1_Side_A_1_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_1_Side_A_1_LED_ME;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_1_Side_A_1_LED_ME)/2;
            g_state.test_spec_array = Brightness_with_cover_Spec_test_1_Side_A_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_1_LED)/2;

        break;
        case Check_Brightness_with_mechanical_cover_test_2_Side_B_1_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_2_Side_B_1_LED_ME;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_2_Side_B_1_LED_ME)/2;
            g_state.test_spec_array = Brightness_with_cover_Spec_test_2_Side_B_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_1_LED)/2;

        break;
        case Check_Brightness_with_mechanical_cover_test_3_Side_C_1_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_3_Side_C_1_LED_ME;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_3_Side_C_1_LED_ME)/2;
            g_state.test_spec_array = Brightness_with_cover_Spec_test_3_Side_C_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_1_LED)/2;

        break;
        case Check_Brightness_with_mechanical_cover_test_4_Side_D_1_LED:
            g_state.test_register_array=pah831x_verify_led_brightness_array_test_4_Side_D_1_LED_ME;
            g_state.test_register_array_length=sizeof(pah831x_verify_led_brightness_array_test_4_Side_D_1_LED_ME)/2;
            g_state.test_spec_array = Brightness_with_cover_Spec_test_4_Side_D_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_led_brightness_cal_array_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_led_brightness_cal_array_1_LED)/2;

        break;
        case Light_Leak_Test_2_LED:
            g_state.test_register_array=pah831x_verify_light_leakage_array_2_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_light_leakage_array_2_LED)/2;
            g_state.test_spec_array = Light_Leak_Spec_2_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_light_leakage_cal_array_2_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_light_leakage_cal_array_2_LED)/2;

        break;
        case Light_Leak_Test_1_LED:
            g_state.test_register_array=pah831x_verify_light_leakage_array_1_LED;
            g_state.test_register_array_length=sizeof(pah831x_verify_light_leakage_array_1_LED)/2;
            g_state.test_spec_array = Light_Leak_Spec_1_LED;

            g_state_cal.test_register_cal_array=pah831x_verify_light_leakage_cal_array_1_LED;
            g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_light_leakage_cal_array_1_LED)/2;

        break;
    }

    //=================================pah831x_verify_init=============================//
    pah831x_startup();
    pah831x_get_channel_num(g_state.test_register_array,g_state.test_register_array_length,&channel_en_num,&channel_en_bit);
    pah831x_write_reg_array(g_state.test_register_array,g_state.test_register_array_length);

    //=================================pah831x_verify_init_cal=============================//

    pah831x_write_reg_array(g_state_cal.test_register_cal_array,g_state_cal.test_register_cal_array_length);

    pah831x_update_flag();
    pah831x_start_tg();

    pah831x_delay_ms(120);
     //============================================================================//
    pah831x_comm_write(0x7f, 0x00);  //bank0
    pah831x_comm_burstread(0x38, (uint8_t*)&touch_value, 2);

    pah831x_comm_write(0x7f, 0x02);  //bank2
    pah831x_comm_burstread(0x50, (uint8_t*)&adc_data[0], 8);//CH_A
    pah831x_comm_burstread(0x58, (uint8_t*)&adc_data[4], 8);//CH_B
    pah831x_comm_burstread(0x60, (uint8_t*)&adc_data[8], 8);//CH_C
    pah831x_comm_burstread(0x68, (uint8_t*)&adc_data[12], 8);//CH_D
    pah831x_comm_burstread(0x32, (uint8_t*)&adc_data[16], 8);//CH_E
    pah831x_comm_burstread(0x3A, (uint8_t*)&adc_data[20], 8);//CH_F

    for(i = 0 ;i < 12 ; i++)
    {
        if(PAH_CHECK_BIT(channel_en_bit,i)==1)
        {

            adc_value_on = adc_data[2*i];
            adc_value_off= adc_data[2*i+1];

            read_index_1 = 2*i+1;
            read_index_2 = 2*i+2;
            ppg_1_2 = (((read_index_1-1)>>1)&0x01)+1;

            if(g_state.test_spec_array[read_index_1][0])
            {
                if ((test_mode == Light_Leak_Test_2_LED) || (test_mode == Light_Leak_Test_1_LED) || (test_mode == Check_Brightness_with_mechanical_cover_test_1_Side_A_1_LED) || (test_mode == Check_Brightness_with_mechanical_cover_test_2_Side_B_1_LED) || (test_mode == Check_Brightness_with_mechanical_cover_test_3_Side_C_1_LED) || (test_mode == Check_Brightness_with_mechanical_cover_test_4_Side_D_1_LED) || (test_mode == Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED) || (test_mode == Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED))
                {
                    if(adc_value_on>adc_value_off)
                    {
                        adc_value = adc_value_on-adc_value_off;
                    }else
                    {
                        adc_value = 0 ;
                    }
                    printf("[FACTORY] CH_%c_ppg%d     ,(min ,value,max)= ( %d ,%d , %d)\r\n",((read_index_1-1)/4)+65,ppg_1_2,g_state.test_spec_array[read_index_1][1],adc_value,g_state.test_spec_array[read_index_1][2]);
                    if(( adc_value > g_state.test_spec_array[read_index_1][2])||(adc_value < g_state.test_spec_array[read_index_1][1]))
                    {
                        verify_result = false ;
                    }
                }else
                {
                    printf("[FACTORY] CH_%c_ppg%d_on  ,(min ,value,max)= ( %d ,%d , %d)\r\n",((read_index_1-1)/4)+65,ppg_1_2,g_state.test_spec_array[read_index_1][1],adc_value_on,g_state.test_spec_array[read_index_1][2]);
                    if(( adc_value_on > g_state.test_spec_array[read_index_1][2])||(adc_value_on < g_state.test_spec_array[read_index_1][1]))
                    {
                        verify_result = false ;
                    }
                }
            }
            if(g_state.test_spec_array[read_index_2][0])
            {
                printf("[FACTORY] CH_%c_ppg%d_off ,(min ,value,max)= ( %d ,%d , %d)\r\n",((read_index_1-1)/4)+65,ppg_1_2,g_state.test_spec_array[read_index_2][1],adc_value_off,g_state.test_spec_array[read_index_2][2]);
                if(( adc_value_off > g_state.test_spec_array[read_index_2][2])||(adc_value_off < g_state.test_spec_array[read_index_2][1]))
                {
                    verify_result = false ;
                }
            }
        }
    }
    *touch  = touch_value ;
    if(g_state.test_spec_array[0][0])
    {
        printf("[FACTORY] CH T ,(min ,value,max)= ( %d ,%d , %d)\r\n",g_state.test_spec_array[0][1],*touch,g_state.test_spec_array[0][2]);
        if(( *touch > g_state.test_spec_array[0][2])||(*touch < g_state.test_spec_array[0][1]))
        {
            verify_result = false ;
        }
    }
    pah831x_powerdown();
    return verify_result;
}

static bool pah831x_factory_test_Check_PPG_AFE_BUILT_IN(uint16_t *adc_data)
{
    uint16_t channel_en_bit = 0 ;
    uint8_t channel_en_num = 0 ;
    uint8_t i = 0 ;
    uint16_t adc_value = 0 ;
    uint16_t adc_value_offdac1 = 0 ;
    uint16_t adc_value_offdac2 = 0 ;

    uint16_t adc_data_buf[8] ={0};



    bool verify_result= true ;
    //=============================ppg_afe_built_in_test_offdac1===============================================//

    g_state.test_register_array=pah831x_verify_ppg_afe_built_in_test_offdac1;
    g_state.test_register_array_length=sizeof(pah831x_verify_ppg_afe_built_in_test_offdac1)/2;
    g_state.test_spec_array = PPG_AFE_BUILT_IN_TEST_Spec;

    g_state_cal.test_register_cal_array=pah831x_verify_ppg_afe_built_in_test;
    g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_ppg_afe_built_in_test)/2;

    //=================================pah831x_verify_init=============================//
    pah831x_startup();
    pah831x_get_channel_num(g_state.test_register_array,g_state.test_register_array_length,&channel_en_num,&channel_en_bit);
    pah831x_write_reg_array(g_state.test_register_array,g_state.test_register_array_length);

    //=================================pah831x_verify_init_cal=============================//

    pah831x_write_reg_array(g_state_cal.test_register_cal_array,g_state_cal.test_register_cal_array_length);

    pah831x_update_flag();
    pah831x_start_tg();
    pah831x_delay_ms(120);
     //============================================================================//

    pah831x_comm_write(0x7f, 0x02);  //bank2
    pah831x_comm_burstread(0x50, (uint8_t*)&adc_data[0], 2);//CH_A
    pah831x_comm_burstread(0x58, (uint8_t*)&adc_data[2], 2);//CH_B
    pah831x_comm_burstread(0x60, (uint8_t*)&adc_data[4], 2);//CH_C
    pah831x_comm_burstread(0x68, (uint8_t*)&adc_data[6], 2);//CH_D

    pah831x_powerdown();

    //=============================ppg_afe_built_in_test_offdac2===============================================//
    pah831x_startup();

    g_state.test_register_array=pah831x_verify_ppg_afe_built_in_test_offdac2;
    g_state.test_register_array_length=sizeof(pah831x_verify_ppg_afe_built_in_test_offdac2)/2;
    g_state.test_spec_array = PPG_AFE_BUILT_IN_TEST_Spec;

    g_state_cal.test_register_cal_array=pah831x_verify_ppg_afe_built_in_test;
    g_state_cal.test_register_cal_array_length=sizeof(pah831x_verify_ppg_afe_built_in_test)/2;

    //=================================pah831x_verify_init=============================//
    pah831x_startup();
    pah831x_get_channel_num(g_state.test_register_array,g_state.test_register_array_length,&channel_en_num,&channel_en_bit);
    pah831x_write_reg_array(g_state.test_register_array,g_state.test_register_array_length);

    //=================================pah831x_verify_init_cal=============================//

    pah831x_write_reg_array(g_state_cal.test_register_cal_array,g_state_cal.test_register_cal_array_length);

    pah831x_update_flag();
    pah831x_start_tg();
    pah831x_delay_ms(120);
     //============================================================================//

    pah831x_comm_write(0x7f, 0x02);  //bank2
    pah831x_comm_burstread(0x50, (uint8_t*)&adc_data[1], 2);//CH_A
    pah831x_comm_burstread(0x58, (uint8_t*)&adc_data[3], 2);//CH_B
    pah831x_comm_burstread(0x60, (uint8_t*)&adc_data[5], 2);//CH_C
    pah831x_comm_burstread(0x68, (uint8_t*)&adc_data[7], 2);//CH_D

    for(i = 0 ;i < 4 ; i++)
    {
        if(PAH_CHECK_BIT(channel_en_bit,i)==1)
        {

            adc_value_offdac1 = adc_data[2*i];
            adc_value_offdac2=  adc_data[2*i+1];
            adc_value = adc_value_offdac2 -adc_value_offdac1 ;
            adc_data[i]= adc_value ;
            if(g_state.test_spec_array[i][0])
            {

                LOG_DEBUG("PAH831X-FACTORY: CH_%c_ppg_on  ,(min ,value,max)= ( %d ,%d , %d) \n",i+65,g_state.test_spec_array[i][1],adc_value,g_state.test_spec_array[i][2]);
                if(( adc_value > g_state.test_spec_array[i][2])||(adc_value < g_state.test_spec_array[i][1]))
                {
                    verify_result = false ;
                }

            }

        }
    }

    pah831x_powerdown();
    return verify_result;
}


int32_t cvt24bit(uint32_t val)
{
    val &= 0xffffff;  // limit to 24 bits -- may not be necessary
    if (val >= ((uint32_t)1 << 23))
        return (int32_t)val - ((uint32_t)1 << 24);
    else
        return val;
}
#define ECG_GAIN 20.6
static float ADC_to_mV(int32_t ECG_mV)
{
    float ECG_mV_out = 0 ;
    ECG_mV_out = (float)((ECG_mV - (63488*32))*2.4f*1000/(126976*32));
    return ECG_mV_out ;
}

float ADC_to_mV_diff(int32_t ECG_mV)
{
    float ECG_mV_out = 0 ;
    ECG_mV_out = (float)((ECG_mV )*2.4f*1000/(126976*32))/ECG_GAIN;
    //return ECG_mV;
    return ECG_mV_out ;
}

static bool pah831x_factory_test_Check_ECG_Waveform(uint32_t stop_time_ms)
{
    uint8_t data_buff[512] = {0};
    uint16_t i=0, j=0;
    bool verify_result= true;
    uint16_t fifo_read_num_per_sample = 0 ;
    uint16_t fifo_read_num_per_sample_temp = 0 ;
    uint16_t data_count = 0 ;
    int32_t ECG_ADC_data[128]={0};
    int32_t DATA_MAX=0;
    int32_t DATA_MIN=0x7fffffff;
    int32_t DATA_VPP=0;

    float ECG_mV_MAX=0;
    float ECG_mV_MIN=0;
    float ECG_mV_VPP=0;
    g_state.test_register_array=pah831x_verify_ECG_array_test;
    g_state.test_register_array_length=sizeof(pah831x_verify_ECG_array_test)/2;
    //=================================pah831x_verify_init=============================//
    pah831x_startup();
    pah831x_write_reg_array(g_state.test_register_array,g_state.test_register_array_length);
    //=================================pah831x_verify_init=============================//
    pah831x_update_flag();
    pah831x_start_tg();
    pah831x_delay_ms(200);

    pah831x_comm_write(0x7f, 0x00);  //bank0
    pah831x_comm_burstread(0x33, (uint8_t*)&fifo_read_num_per_sample,2);
    fifo_read_num_per_sample_temp = fifo_read_num_per_sample;
    pah831x_comm_write(0x7A, 0x01);
    pah831x_comm_burstread(0x7b, data_buff, fifo_read_num_per_sample*5);
    pah831x_comm_write(0x7A, 0x00);
    LOG_DEBUG("PAH831X-FACTORY: fifo_read_num_per_sample =%d \n",fifo_read_num_per_sample);
    for(i = 0; i < fifo_read_num_per_sample; i++)
    {
        ECG_ADC_data[i]=cvt24bit((uint32_t)(data_buff[i * 5 + 4]<<16)+(data_buff[i * 5 + 3]<<8)+(data_buff[i * 5 + 2]));
    }

    for(j = 15; j < fifo_read_num_per_sample; j++)
    {
        LOG_DEBUG("PAH831X-FACTORY: ECG_ADC_data[%d] =%d \n",j,ECG_ADC_data[j]);
        DATA_MAX = (ECG_ADC_data[j] >= DATA_MAX) ? ECG_ADC_data[j] : DATA_MAX;
        DATA_MIN = (ECG_ADC_data[j] <= DATA_MIN) ? ECG_ADC_data[j] : DATA_MIN;
    }
    DATA_VPP= DATA_MAX - DATA_MIN;

    ECG_mV_MAX=ADC_to_mV(DATA_MAX)/ECG_GAIN;
    ECG_mV_MIN=ADC_to_mV(DATA_MIN)/ECG_GAIN;

    ECG_mV_VPP = (ECG_mV_MAX- ECG_mV_MIN);

    LOG_DEBUG("PAH831X-FACTORY: ECG_mV_MAX =%f ,ECG_mV_MIN =%f ,ECG_mV_VPP = %f,\n",ECG_mV_MAX,ECG_mV_MIN,ECG_mV_VPP);

    pah831x_delay_ms(stop_time_ms);
    pah831x_powerdown();
    if(( ECG_mV_VPP > 52.5f)||(ECG_mV_VPP < 47.5f))
    {
        verify_result = false ;
    }

    return verify_result;

}

static bool pah831x_factory_test_Check_ECG_DC(uint32_t stop_time_ms)
{
    uint8_t data_buff[512] = {0};
    uint16_t i=0, j=0;
    bool verify_result= true;
    uint16_t fifo_read_num_per_sample = 0 ;
    uint16_t fifo_read_num_per_sample_temp = 0 ;
    uint16_t data_count = 0 ;
    int32_t ECG_ADC_data[128]={0};
    int32_t DATA_MAX=0;
    int32_t DATA_MIN=0x7fffffff;
    int32_t DATA_VPP=0;
    float ECG_mV_MAX=0;
    float ECG_mV_MIN=0;
    float ECG_mV_VPP=0;
    g_state.test_register_array=pah831x_verify_ECG_array_test_DC;
    g_state.test_register_array_length=sizeof(pah831x_verify_ECG_array_test_DC)/2;

    //=================================pah831x_verify_init=============================//
    pah831x_startup();
    pah831x_write_reg_array(g_state.test_register_array,g_state.test_register_array_length);
    //=================================pah831x_verify_init=============================//
    pah831x_update_flag();
    pah831x_start_tg();
    pah831x_delay_ms(200);

    pah831x_comm_write(0x7f, 0x00);  //bank0

    pah831x_comm_burstread(0x33, (uint8_t*)&fifo_read_num_per_sample,2);
    fifo_read_num_per_sample_temp = fifo_read_num_per_sample;
    pah831x_comm_write(0x7A, 0x01);
    pah831x_comm_burstread(0x7b, data_buff, fifo_read_num_per_sample*5);
    pah831x_comm_write(0x7A, 0x00);
    LOG_DEBUG("PAH831X-FACTORY: fifo_read_num_per_sample =%d \n",fifo_read_num_per_sample);
    for(i = 0; i < fifo_read_num_per_sample; i++)
    {
        ECG_ADC_data[i]=cvt24bit((uint32_t)(data_buff[i * 5 + 4]<<16)+(data_buff[i * 5 + 3]<<8)+(data_buff[i * 5 + 2]));
    }

    for(j = 15; j < fifo_read_num_per_sample; j++)
    {
        LOG_DEBUG("PAH831X-FACTORY: ECG_ADC_data[%d] =%d \n",j,ECG_ADC_data[j]);
        DATA_MAX = (ECG_ADC_data[j] >= DATA_MAX) ? ECG_ADC_data[j] : DATA_MAX;
        DATA_MIN = (ECG_ADC_data[j] <= DATA_MIN) ? ECG_ADC_data[j] : DATA_MIN;
    }
    DATA_VPP= DATA_MAX - DATA_MIN;

    ECG_mV_MAX=ADC_to_mV(DATA_MAX);
    ECG_mV_MIN=ADC_to_mV(DATA_MIN);

    LOG_DEBUG("PAH831X-FACTORY: ECG_mV_MAX =%f ,ECG_mV_MIN =%f \n",ECG_mV_MAX,ECG_mV_MIN);

    pah831x_delay_ms(stop_time_ms);
    pah831x_powerdown();
    if(( ECG_mV_MAX > 660.0f)||(ECG_mV_MIN <540.0f))
    {
        verify_result = false ;
    }

    return verify_result;

}
static bool pah831x_factory_test_Check_ECG_Waveform_AC_COUPLE(uint32_t stop_time_ms)
{
    uint8_t data_buff[1000] = {0};
    uint16_t i=0, j=0;
    bool verify_result= true;
    uint16_t fifo_read_num_per_sample = 0 ;
    uint16_t fifo_read_num_per_sample_temp = 0 ;
    uint16_t data_count = 0 ;
    int32_t ECG_ADC_data[200]={0};
    int32_t DATA_MAX=0;
    int32_t DATA_MIN=0x7fffffff;
    int32_t DATA_VPP=0;

    float ECG_mV_MAX=0;
    float ECG_mV_MIN=0;
    float ECG_mV_VPP=0;
    g_state.test_register_array=pah831x_verify_ECG_array_test_AC_COUPLE;
    g_state.test_register_array_length=sizeof(pah831x_verify_ECG_array_test_AC_COUPLE)/2;
    //=================================pah831x_verify_init=============================//
    pah831x_startup();
    pah831x_write_reg_array(g_state.test_register_array,g_state.test_register_array_length);
    //=================================pah831x_verify_init=============================//
    pah831x_update_flag();
    pah831x_start_tg();
    pah831x_delay_ms(250);

    pah831x_comm_write(0x7f, 0x00);  //bank0
    pah831x_comm_burstread(0x33, (uint8_t*)&fifo_read_num_per_sample,2);
    fifo_read_num_per_sample_temp = fifo_read_num_per_sample;
    pah831x_comm_write(0x7A, 0x01);
    pah831x_comm_burstread(0x7b, data_buff, fifo_read_num_per_sample*5);
    pah831x_comm_write(0x7A, 0x00);
    LOG_DEBUG("PAH831X-FACTORY: fifo_read_num_per_sample =%d \n",fifo_read_num_per_sample);


    pah831x_delay_ms(stop_time_ms);
    for(i = 0; i < fifo_read_num_per_sample; i++)
    {
        ECG_ADC_data[i]=cvt24bit((uint32_t)(data_buff[i * 5 + 4]<<16)+(data_buff[i * 5 + 3]<<8)+(data_buff[i * 5 + 2]));
    }

    for(j = 50; j < fifo_read_num_per_sample; j++)
    {
        LOG_DEBUG("PAH831X-FACTORY: ECG_ADC_data[%d] =%d \n",j,ECG_ADC_data[j]);
        DATA_MAX = (ECG_ADC_data[j] >= DATA_MAX) ? ECG_ADC_data[j] : DATA_MAX;
        DATA_MIN = (ECG_ADC_data[j] <= DATA_MIN) ? ECG_ADC_data[j] : DATA_MIN;
    }
    DATA_VPP= DATA_MAX - DATA_MIN;

    ECG_mV_MAX=ADC_to_mV(DATA_MAX)/ECG_GAIN;
    ECG_mV_MIN=ADC_to_mV(DATA_MIN)/ECG_GAIN;

    ECG_mV_VPP = (ECG_mV_MAX- ECG_mV_MIN);

    LOG_DEBUG("PAH831X-FACTORY: ECG_mV_MAX =%f ,ECG_mV_MIN =%f ,ECG_mV_VPP = %f,\n",ECG_mV_MAX,ECG_mV_MIN,ECG_mV_VPP);

    pah831x_delay_ms(stop_time_ms);
  //  pah831x_powerdown();
    if(( ECG_mV_VPP > 52.5f)||(ECG_mV_VPP < 47.5f))
    {
        verify_result = false ;
    }

    return verify_result;

}

void demo_factory_mode(pah831x_factory_test_e test_mode)
{
    uint32_t  touch;
    uint16_t int1_low ,int1_high , int2_low ,int2_high;
    uint16_t adc_data[25]={0} ;

    bool verify_result = true ;
    memset(&g_state, 0, sizeof(g_state));
    switch(test_mode)
    {
        case  Check_Brightness_PCB_Only_test_1_Side_A_2_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_PCB_Only_test_1_Side_A_2_LED--// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
	    case  Check_Brightness_PCB_Only_test_2_Side_B_2_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_PCB_Only_test_2_Side_B_2_LED--// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
            case  Check_Brightness_PCB_Only_test_1_Side_A_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_PCB_Only_test_1_Side_A_1_LED--// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
	    case  Check_Brightness_PCB_Only_test_2_Side_B_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_PCB_Only_test_2_Side_B_1_LED--// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
        case INT_TEST:
            LOG_INFO("PAH831X-FACTORY: //----INT_TEST----// \n");
            verify_result = pah831x_factory_test_INT(&int1_low,&int1_high,&int2_low,&int2_high);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
        case Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED:
            printf("[FACTORY] GrayCard Side A start\r\n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                printf("[FACTORY] TEST Pass\r\n");
            }else
            {
                printf("[FACTORY] TEST Fail\r\n");
            }
        break;
        case Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED:
            printf("[FACTORY] GrayCard Side B start\r\n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                printf("[FACTORY] TEST Pass\r\n");
            }else
            {
                printf("[FACTORY] TEST Fail\r\n");
            }
        break;
        case Check_Brightness_with_mechanical_cover_test_1_Side_A_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_with_mechanical_cover_test_1_Side_A_1_LED----// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
        case Check_Brightness_with_mechanical_cover_test_2_Side_B_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_with_mechanical_cover_test_2_Side_B_1_LED----// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
        case Check_Brightness_with_mechanical_cover_test_3_Side_C_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_with_mechanical_cover_test_3_Side_C_1_LED----// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
        case Check_Brightness_with_mechanical_cover_test_4_Side_D_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Check_Brightness_with_mechanical_cover_test_4_Side_D_1_LED----// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n");
            }
        break;
        case Light_Leak_Test_2_LED:
            printf("[FACTORY] Light_Leak_Test_2_LED start\r\n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                printf("[FACTORY] TEST Pass\r\n");
            }else
            {
                printf("[FACTORY] TEST Fail\r\n");
            }
        break;
        case Light_Leak_Test_1_LED:
            LOG_INFO("PAH831X-FACTORY: //----Light_Leak_Test_1_LED----// \n");
            verify_result = pah831x_factory_test_Check_ADC(test_mode ,&touch, adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n\n");
            }
        break;
        case Check_PPG_AFE_BUILT_IN_TEST:
            LOG_INFO("PAH831X-FACTORY: //----Check_PPG_AFE_BUILT_IN_TEST----// \n");
            verify_result = pah831x_factory_test_Check_PPG_AFE_BUILT_IN(adc_data);
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n\n");
            }
        break;
        case Check_ECG_WAVEFORM_TEST:
            LOG_INFO("PAH831X-FACTORY: //----ECG_Waveform_Test----// \n");
            verify_result = pah831x_factory_test_Check_ECG_Waveform(1000);//set delay time ms for LL PIN Test
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n\n");
            }
        break;
        case Check_ECG_WAVEFORM_TEST_AC_COUPLE:
            LOG_INFO("PAH831X-FACTORY: //----ECG_Waveform_Test_AC_COUPLE----// \n");
            verify_result = pah831x_factory_test_Check_ECG_Waveform_AC_COUPLE(1000);//set delay time ms for LL PIN Test
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n\n");
            }
        break;
        case Check_ECG_DC_TEST:
            LOG_INFO("PAH831X-FACTORY: //----ECG_DC_Test----// \n");
            verify_result = pah831x_factory_test_Check_ECG_DC(1000);//set delay time ms for LL PIN Test
            if(verify_result)
            {
                LOG_INFO("PAH831X-FACTORY: TEST Pass \n");
            }else
            {
                LOG_ERROR("PAH831X-FACTORY: TEST Fail \n\n");
            }
        break;
        case Factory_Test_Stop:
            LOG_INFO("PAH831X-FACTORY: //----Factory_Test_Stop----// \n");
            pah831x_powerdown();

        break;
        default:
            LOG_INFO("PAH831X-FACTORY: Not implemented yet \n");
    }

    pah831x_delay_ms(150);
}