#include "pah831x.h"
//#include "pah831x_reg_default.h"

#ifdef PAH8311_2LED_TYPE
//#include "pah831x_reg_default_note_0109_2LED_20250328.h"
#include "pah831x_reg_default_note_0109_2LED_20250915.h"
#endif
#ifdef PAH8311_1LED_TYPE
//#include "pah831x_reg_default_note_0109_1LED.h"
#include "pah831x_reg_default_note_0109_1LED_20251007.h"
#endif

#include "pah831x_main.h"
#include "pah831x_comm.h"

// bsp - 替换为PSOC兼容的头文件
#include "cy_pdl.h"
#include "cybsp.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "ppg_i2c_adapter.h"

/* 包含统一的LOG管控系统 */
#include "log_control.h"

// c
#include <stdarg.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
//============================================================================
// Macro
//============================================================================
#define UNUSED_VAR(var)             (void)(var)

//#define DEBUG_PRINT(format, ...)    printf(format, ##__VA_ARGS__)
//============================================================================
// Option
//============================================================================
#define ENABLE_PPG_SENSOR (0)
#define ENABLE_ECG_SENSOR (1)

//============================================================================
// Develop Option
//============================================================================
#define ENABLE_PRINT_PPG_EVENT_DATA (1)
#define ENABLE_PRINT_ECG_EVENT_DATA (1)
#define ENABLE_PRINT_TOUCH_EVENT_DATA (1)

//============================================================================
// Definitions
//============================================================================
typedef enum
{
    TOUCH_STATUS__UNKNOWN,
    TOUCH_STATUS__ON,
    TOUCH_STATUS__OFF,
} touch_status;


typedef struct
{
    bool touch_is_enabled ;
    bool ppg_is_enabled ;
    bool ecg_is_enabled ;
} sensor_config;


typedef struct
{
    volatile bool has_interrupt;
    volatile uint64_t interrupt_timestamp;
    
    // pxi_nrf_i2c i2c;  // 移除特定平台的I2C接口，使用pah_plat接口
    
    pah831x core;
    uint64_t prev_task_timestamp;
    uint64_t task_timestamp;
    
    // ppg
    uint64_t ppg_prev_timestamp;
    
    // ecg
    uint64_t ecg_prev_timestamp;
    
    // touch
    touch_status touch_status;
    //Dri or Polling
    uint8_t work_mode;
    
    //operate_mode
    uint8_t operate_mode;

    sensor_config config;

    uint8_t ppg_reg_setting ;
    uint8_t ecg_reg_setting;
    
    uint8_t led_dac_check_count ;
    bool led_dac_check_flag  ;
    bool led_dac_check_status  ;
    bool led_dac_check_powersave  ;
    uint32_t led_dac_check_period ;
    uint8_t afe_gain_flag;
//    bool ir_r_led_switch_enable  ;
//    bool ir_r_led_switch_status ;
//    bool ir_r_led_switch_new_status ;
    float sample_period;
    uint16_t interrupt_report_num;
    
} main_state;

//============================================================================
// Global variables
//============================================================================
static main_state _state;


ppg_data_out _ppg_data_out ;
ecg_data_out _ecg_data_out ;

//uint8_t fifo_buffer[2000];
uint8_t fifo_buffer[1500];

uint32_t ppg_buffer[300];
uint8_t ppg_dac_buffer[300];
uint16_t adc_buf[24];

#ifdef ENABLE_PAH831X_ECG_FUNCTION
uint32_t ecg_buffer[350];
uint8_t ecg_tag_buffer[350];
#endif

//void demo_pah831x(void);

static bool sensor_basic_verification(main_state *this, pah_plat *plat);
static bool verify_product_id(uint16_t product_id);

static void start_ppg_ecg(main_state *this);
static void start_touch(main_state *this);

static void read_fifo_callback(void *user_data, uint8_t *fifo, uint16_t data_count, float read_size_ratio);
static void send_fifo_data(main_state *this, uint8_t *fifo, uint16_t data_count, float read_size_ratio);
static float update_sample_interval(main_state *this, uint64_t start_timestamp, uint64_t end_timestamp, uint32_t sample_num, float read_size_ratio);

static void send_ppg_event(main_state *this, uint64_t timestamp, const pah831x_ppg_sample *ppg_sample);
static void send_ecg_event(main_state *this, uint64_t timestamp, const pah831x_ecg_sample *ecg_sample);
static void send_touch_event(main_state *this, uint64_t timestamp, const touch_status touch_status);


static int32_t cvt24bit(uint32_t val)
{
    val &= 0xffffff;  // limit to 24 bits -- may not be necessary
    if (val >= ((uint32_t)1 << 23))
        return (int32_t)val - ((uint32_t)1 << 24);
    else
        return val;
}


void pah831x_sensor_init(void)
{
    memset(&_state, 0, sizeof(_state));
    pah_plat plat = {
        .comm.user_data         = &_state,
        .comm.type              = PAH_PLAT_COMM_I2C,
        .comm.max_length        = 255,  // 使用默认最大长度
    };
    #if 1
    if (!sensor_basic_verification(&_state, &plat))
    {
        LOG_PRINT("PAH831X-MAIN: Failed to verify product_id");
        return;
    }
    #endif
    pah831x_init_reg_setting init_reg_setting;
    memset(&init_reg_setting, 0, sizeof(init_reg_setting));
    PAH_REG_ARR_SETUP(init_reg_setting.init, PAH831X_REG_INIT);
    PAH_REG_ARR_SETUP(init_reg_setting.deinit, PAH831X_REG_DEINIT);
    pah831x_init(&_state.core, &plat, &init_reg_setting);
    
    pah831x_set_batch_period(&_state.core, REQ_BATCH_PERIOD);
}




void pah831x_sensor_start(uint8_t work_mode ,uint8_t operate_mode ,uint8_t ppg_reg_setting ,uint8_t ecg_reg_setting,uint16_t interrupt_report_num,float sample_period )
{
    
    _state.work_mode=work_mode;
    _state.operate_mode = operate_mode;
    _state.ppg_reg_setting = ppg_reg_setting;
    _state.ecg_reg_setting = ecg_reg_setting;
    _state.sample_period   = sample_period ;
    _state.interrupt_report_num = interrupt_report_num ;
    uint32_t batch_period_ms = (uint32_t) (_state.sample_period*_state.interrupt_report_num);
    pah831x_set_batch_period(&_state.core, batch_period_ms);
    LOG_PRINT("PAH831X-MAIN: batch_period_ms =%d ,sample_period =%f , interrupt_report_num =%d\n",batch_period_ms,_state.sample_period,_state.interrupt_report_num);

    if(_state.operate_mode==PAH831X_INIT_AUTO_MODE)
    {        
        start_touch(&_state);
        LOG_PRINT("PAH831X-MAIN: PAH831X_INIT_AUTO_MODE \n");

    }else if(_state.operate_mode==PAH831X_INIT_ALWAYS_RUN)
    {
        start_ppg_ecg(&_state);
        LOG_PRINT("PAH831X-MAIN: PAH831X_INIT_ALWAYS_RUN \n");
    }else if(_state.operate_mode==PAH831X_INIT_TOUCH_ONLY)
    {
        start_touch(&_state);
        LOG_PRINT("PAH831X-MAIN: PAH831X_INIT_TOUCH_ONLY \n");
    }
    _state.has_interrupt = false;
    TickType_t raw_tick_count = xTaskGetTickCount();
    uint64_t now_timestamp = (uint64_t)(raw_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    LOG_PRINT("PAH831X-MAIN: pah831x_sensor_start raw_tick_count=%lu, now_timestamp=%ld\r\n", raw_tick_count, now_timestamp);
    _state.prev_task_timestamp = now_timestamp;
    _state.ppg_prev_timestamp = now_timestamp;
    _state.ecg_prev_timestamp = now_timestamp;
    raw_tick_count = xTaskGetTickCount();
    _state.interrupt_timestamp = (uint64_t)(raw_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    LOG_PRINT("PAH831X-MAIN: pah831x_sensor_start raw_interrupt_tick_count=%lu, _state.interrupt_timestamp=%ld\r\n", raw_tick_count, _state.interrupt_timestamp);
}

 void disable_ppg_sensor(main_state *this)
{
    this->config.ppg_is_enabled=0;
    start_ppg_ecg(this);
}

/**
 * @fn          void safe_stop_ppg_only(void)
 * @brief       安全地停止PPG功能，仅设置PPG使能标志位
 * @details     该函数只设置PPG使能标志位为0，让pah831x_hr_task_loop或pah831x_spo2_task_loop
 *              检测到状态变化后安全地关闭算法，避免直接停止任务带来的风险
 *******************************************************************************/
void safe_stop_ppg_only(void)
{
    _state.config.ppg_is_enabled = 0;
    LOG_PRINT("PAH831X-MAIN: PPG enable flag set to 0, waiting for task loop to close algorithm safely\r\n");
}
#if 0
/**
 * @fn          void complete_stop_ppg_system(void)
 * @brief       完整停止PPG系统（硬件层面）
 * @details     该函数仅停止PPG硬件，应在算法已通过安全方式关闭后调用
 *              使用此函数将完全停止PPG测量系统硬件
 *******************************************************************************/
void complete_stop_ppg_system(void)
{
    // 直接停止硬件（算法应已通过安全方式关闭）
    pah831x_deinit(&_state.core);
    _state.work_mode = PAH831X_WORK_IDLE;

    LOG_PRINT("PAH831X-MAIN: PPG system hardware stopped\r\n");
}
#endif
void disable_touch_sensor(main_state *this)
{
    this->config.touch_is_enabled=0;
    start_touch(this);
}


void pah_sensor_stop(void)
{
//    disable_touch_sensor(&_state);
//    disable_ppg_sensor(&_state);
    pah831x_deinit(&_state.core);
    _state.work_mode = PAH831X_WORK_IDLE ;
}


void pah831x_data_ready_interrupt(main_state *this)
{
    LOG_PRINT("PAH831X-MAIN: in pah831x_data_ready_interrupt\r\n");
    bool touch_status_changed = false;
    if (_state.has_interrupt)
    {
        _state.has_interrupt = false;

        // 更新中断时间戳
        TickType_t raw_interrupt_tick_count = xTaskGetTickCount();
        _state.interrupt_timestamp = (uint64_t)(raw_interrupt_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
        LOG_PRINT("PAH831X-MAIN: pah831x_data_ready_interrupt raw_tick_count=%lu, _state.interrupt_timestamp=%ld\r\n", raw_interrupt_tick_count, _state.interrupt_timestamp);

        pah831x_int_flag int_flag;
        pah831x_read_int_flag(&_state.core, &int_flag);
        LOG_PRINT("PAH831X-MAIN: int_flag(data[1],fifo,touch): 0x%02X, %d, %d,\n", int_flag.data[1], (int)PAH831X_HAS_FIFO_INT(int_flag), (int)PAH831X_HAS_TOUCH_INT(int_flag));
        //uint16_t touch_value = 0 ;
        //bool touch_flag = false;
        pah831x_read_touch_flag(&_state.core,&_state.core.touch_flag);
        pah831x_read_touch_value(&_state.core, &_state.core.touch_value);
        //_state.core.touch_value=20;//测试假数据
        LOG_PRINT("PAH831X-MAIN: touch_flag= %d, touch_value =%d,\n",_state.core.touch_flag,_state.core.touch_value);
        touch_status touch_status = TOUCH_STATUS__UNKNOWN;
        //if (PAH831X_HAS_TOUCH_INT(int_flag))
        {
            //touch_status touch_status = (int_flag.touch_flag > 0 ? TOUCH_STATUS__ON : TOUCH_STATUS__OFF);
            touch_status = (int_flag.touch_flag > 0 ? TOUCH_STATUS__ON : TOUCH_STATUS__OFF);
            if (_state.touch_status != touch_status)
            {
                _state.touch_status = touch_status;
                touch_status_changed = true;
                send_touch_event(&_state, _state.interrupt_timestamp, touch_status);
            }
        }
        
        if (PAH831X_HAS_FIFO_INT(int_flag))
        {
            uint16_t data_count = pah831x_read_fifo_data_count(&_state.core);

            if (data_count > 0)
            {
                _state.task_timestamp = _state.interrupt_timestamp;
                
//                uint8_t buffer[254];
                pah831x_read_fifo(&_state.core, fifo_buffer, sizeof(fifo_buffer), data_count, read_fifo_callback, &_state);


//                uint16_t adc_buf[24];
                uint16_t i = 0 ;
                if(_state.ppg_reg_setting!=PAH831X_PPG_REG_SETTING_IDLE)
                {
                    pah831x_extract_PPG_ADC(adc_buf);
                    LOG_PRINT("PAH831X-ADC: ADC: ");
                    for(i=0;i<24;i++)
                    {
                        LOG_PRINT(" %d ,",adc_buf[i]);
                    }
                    LOG_PRINT("\r\n");
                }
                if(_state.led_dac_check_flag==true)
                {
                    
                    if((_state.led_dac_check_status==true)&& (this->touch_status == TOUCH_STATUS__ON))
                    {    
                        _state.led_dac_check_period+=_state.task_timestamp-_state.prev_task_timestamp;
                        LOG_PRINT("_state.led_dac_check_period =%d\n", _state.led_dac_check_period);
                        if(_state.led_dac_check_period > LED_DAC_CHECK_TIME)
                        {
                            uint8_t *ppg_dac_data= _ppg_data_out.ppg_dac_data ;
                            uint16_t  ch_a_point = (_ppg_data_out.sample_num_per_ch-1)* _ppg_data_out.ch_num;   
                            LOG_PRINT("CH_A DAC = %d ,ch_a_point =%d\n", ppg_dac_data[ch_a_point],ch_a_point);
                            if(ppg_dac_data[ch_a_point]>=230)
                            {
                                LOG_PRINT("pah831x_update_ch_a_1000k\n");
                                _state.afe_gain_flag = pah_AFE_GAIN_CHA_1000K ;
                                pah831x_update_ch_a_1000k();
                            }

                            
                            _state.led_dac_check_status=false ;
                        }
                    }else if(this->touch_status == TOUCH_STATUS__OFF) 
                    {
                        
                        _state.led_dac_check_status=true ;
                        _state.led_dac_check_period = 0 ;
                    }
                }
    
                
                

                _state.prev_task_timestamp = _state.task_timestamp;
            }
        }
    
        pah_ret ret = pah831x_task(&_state.core);
        if (PAH_FAILED(ret))
            LOG_PRINT("PAH831X-TASK: task() failed, ret: %d\r\n", ret);
    }
    if ((touch_status_changed)&&(_state.operate_mode==PAH831X_INIT_AUTO_MODE))
    {
        if (this->touch_status == TOUCH_STATUS__ON)
        {
            start_ppg_ecg(this);
			_state.has_interrupt = false;
            TickType_t raw_touch_tick_count = xTaskGetTickCount();
            uint64_t now_timestamp = (uint64_t)(raw_touch_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
            LOG_PRINT("PAH831X-TOUCH: touch_status ON - raw_tick_count=%lu, now_timestamp=%llu\r\n", raw_touch_tick_count, now_timestamp);
            this->prev_task_timestamp = now_timestamp;
            this->ppg_prev_timestamp = now_timestamp;
        }
        else if (this->touch_status == TOUCH_STATUS__OFF)
        {
            start_touch(this);
        }
    }
}
void pah831x_polling(main_state *this)
{
    LOG_PRINT("PAH831X-POLLING: in pah831x_polling\r\n");
    bool touch_status_changed = false;
    //if (_state.has_interrupt)
    {
        //_state.has_interrupt = false;
        TickType_t raw_polling_tick_count = xTaskGetTickCount();
        uint64_t now_timestamp = (uint64_t)(raw_polling_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
        LOG_PRINT("PAH831X-POLLING: pah831x_polling raw_tick_count=%lu, now_timestamp=%llu\r\n", raw_polling_tick_count, now_timestamp);
        pah831x_int_flag int_flag;
        pah831x_read_int_flag(&_state.core, &int_flag);
        LOG_PRINT("PAH831X-INT: int_flag(data[1],fifo,touch): 0x%02X, %d, %d\r\n", int_flag.data[1], (int)PAH831X_HAS_FIFO_INT(int_flag), (int)PAH831X_HAS_TOUCH_INT(int_flag));
        pah831x_read_touch_flag(&_state.core,&_state.core.touch_flag);
        pah831x_read_touch_value(&_state.core, &_state.core.touch_value);
        //_state.core.touch_value=20;//测试假数据
        LOG_PRINT("PAH831X-TOUCH: touch_flag= %d, touch_value =%d ,\r\n",_state.core.touch_flag,_state.core.touch_value);
        touch_status touch_status = TOUCH_STATUS__UNKNOWN;
        //if (PAH831X_HAS_TOUCH_INT(int_flag))
        {
            //touch_status touch_status = (int_flag.touch_flag > 0 ? TOUCH_STATUS__ON : TOUCH_STATUS__OFF);
            touch_status = (int_flag.touch_flag > 0 ? TOUCH_STATUS__ON : TOUCH_STATUS__OFF);
            if (_state.touch_status != touch_status)
            {
                _state.touch_status = touch_status;
                touch_status_changed = true;
                LOG_PRINT("PAH831X-POLLING: pah831x_polling now_timestamp=%llu，touch_status=%d\r\n",now_timestamp,touch_status);
                send_touch_event(&_state, now_timestamp, touch_status);
            }
        }
        
        //if (PAH831X_HAS_FIFO_INT(int_flag))
        {
            uint16_t data_count = pah831x_read_fifo_data_count(&_state.core);
            if (data_count > 0)
            {
                _state.task_timestamp = now_timestamp;
                pah831x_polling_fifo_begin(&_state.core);
                //uint8_t buffer[254];
                pah831x_read_fifo(&_state.core, fifo_buffer, sizeof(fifo_buffer), data_count, read_fifo_callback, &_state);
                
                LOG_PRINT("PAH831X-FIFO: pah831x_read_fifo finish\r\n");
                uint16_t i = 0 ;
                if(_state.ppg_reg_setting!=PAH831X_PPG_REG_SETTING_IDLE)
                {
                    pah831x_extract_PPG_ADC(adc_buf);
                    LOG_PRINT("PAH831X-ADC: ADC: ");
                    for(i=0;i<24;i++)
                    {
                        LOG_PRINT(" %d ,",adc_buf[i]);
                    }
                    LOG_PRINT("\r\n");
                }
                LOG_PRINT("PAH831X-ADC: after pah831x_extract_PPG_ADC\r\n");
                if(_state.led_dac_check_flag==true) 
                {
                    
                    if((_state.led_dac_check_status==true)&& (this->touch_status == TOUCH_STATUS__ON))
                    {    
                        _state.led_dac_check_period+=_state.task_timestamp-_state.prev_task_timestamp;
                        LOG_PRINT("_state.led_dac_check_period =%d\n", _state.led_dac_check_period);
                        if(_state.led_dac_check_period > LED_DAC_CHECK_TIME)
                        {
                            uint8_t *ppg_dac_data= _ppg_data_out.ppg_dac_data ;
                            uint16_t  ch_a_point = (_ppg_data_out.sample_num_per_ch-1)* _ppg_data_out.ch_num;   
                            LOG_PRINT("CH_A DAC = %d ,ch_a_point =%d\n", ppg_dac_data[ch_a_point],ch_a_point);
                            if(ppg_dac_data[ch_a_point]>=230)
                            {
                                LOG_PRINT("pah831x_update_ch_a_1000k\n");
                                _state.afe_gain_flag = pah_AFE_GAIN_CHA_1000K ;
                                pah831x_update_ch_a_1000k();
                            }
                            _state.led_dac_check_status=false ;
                        }
                    }else if(this->touch_status == TOUCH_STATUS__OFF) 
                    {
                        _state.led_dac_check_status=true ;
                        _state.led_dac_check_period = 0 ;
                    }
                }
                

                _state.prev_task_timestamp = _state.task_timestamp;
            }
        }
    
        pah_ret ret = pah831x_task(&_state.core);
        if (PAH_FAILED(ret))
            DEBUG_PRINT("task() failed, ret: %d", ret);
    }
    if ((touch_status_changed)&&(_state.operate_mode==PAH831X_INIT_AUTO_MODE))
    {
        if (this->touch_status == TOUCH_STATUS__ON)
        {
            start_ppg_ecg(this);
            TickType_t raw_touch_tick_count = xTaskGetTickCount();
            uint64_t now_timestamp = (uint64_t)(raw_touch_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
            LOG_PRINT("PAH831X-TOUCH: touch_status ON - raw_tick_count=%lu, now_timestamp=%llu\r\n", raw_touch_tick_count, now_timestamp);
            this->prev_task_timestamp = now_timestamp;
            this->ppg_prev_timestamp = now_timestamp;
        }
        else if (this->touch_status == TOUCH_STATUS__OFF)
        {
            start_touch(this);
            TickType_t raw_touch_tick_count = xTaskGetTickCount();
            uint64_t now_timestamp = (uint64_t)(raw_touch_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
            LOG_PRINT("PAH831X-TOUCH: touch_status OFF - raw_tick_count=%lu, now_timestamp=%llu\r\n", raw_touch_tick_count, now_timestamp);
        }
    }
}

void pah831x_sensor_task(void)
{
    if(_state.work_mode == PAH831X_WORK_DRI)
    {
        pah831x_data_ready_interrupt(&_state);
    }
    else if (_state.work_mode == PAH831X_WORK_POLLING)
    {
        pah831x_polling(&_state);
    }
}

static bool sensor_basic_verification(main_state *this, pah_plat *plat)
{
    uint16_t product_id = 0;
    int retry = 3;
    LOG_PRINT("PAH831X-VERIFICATION: in sensor_basic_verification\r\n");
    do
    {
        pah831x_hal_soft_reset(plat);
        LOG_PRINT("PAH831X-VERIFICATION: after pah831x_hal_soft_reset\r\n");
        pah831x_hal_verify_product_id(plat, &product_id);
        if (verify_product_id(product_id))
            break;
        --retry;
    } while (retry > 0);

    LOG_PRINT("PAH831X-VERIFICATION: product_id = 0x%04X\r\n", product_id);
    return verify_product_id(product_id);
}

static bool verify_product_id(uint16_t product_id)
{
    return product_id == 0x8311;
}

/**
 * @brief 启动PPG和ECG传感器功能
 *
 * 该函数根据配置参数启动PPG和/或ECG传感器，设置相应的寄存器配置和参数
 *
 * @param this 指向main_state结构的指针，包含传感器配置和状态信息
 */
static void start_ppg_ecg(main_state *this)
{
    //pah831x_set_batch_period(&this->core, REQ_BATCH_PERIOD);
    // 计算批处理周期（毫秒）= 采样周期 × 中断报告数量
    // 这个周期用于确定传感器数据采集和上报的时间间隔
    uint32_t batch_period_ms = (uint32_t) (this->sample_period * this->interrupt_report_num);
    pah831x_set_batch_period(&_state.core, batch_period_ms);
    //pah_reg_arr *ppg_reg_arr_ptr;
    pah_reg_arr ppg_reg_arr;
    //DEBUG_PRINT("task() failed\r\n");
    // 打印调试信息，显示当前函数调用及配置参数
    LOG_PRINT("PAH831X-PPGECG: in start_ppg_ecg\r\n");
    LOG_PRINT("PAH831X-PPGECG: ppg_reg_setting = %d , ecg_reg_setting = %d\r\n", this->ppg_reg_setting, this->ecg_reg_setting);
    // 检查是否需要配置PPG传感器
    if(this->ppg_reg_setting != 0)
    {
       // pah_reg_arr ppg_reg_arr;
        PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_1);
        // 设置AFE（模拟前端）增益标志为75K欧姆，用于信号调理
        _state.afe_gain_flag = pah_AFE_GAIN_CHA_75K ;
        // 启用LED DAC功率节省功能，在触摸检测时降低功耗
        this->led_dac_check_powersave = true;
        // 根据PPG设置索引选择对应的寄存器配置
        switch (this->ppg_reg_setting)
        {
            case PAH831X_PPG_REG_SETTING_1 :
                // 选择PPG寄存器配置1，用于特定的PPG测量模式
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_1);
//                this->led_dac_check_flag=true;
//                this->led_dac_check_status=true;
                break;
            case PAH831X_PPG_REG_SETTING_2 :
                // 选择PPG寄存器配置2，用于另一种PPG测量模式
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_2);
//                this->led_dac_check_flag=true;
//                this->led_dac_check_status=true;
                break;
            case PAH831X_PPG_REG_SETTING_3 :
                // 选择PPG寄存器配置3，用于第三种PPG测量模式
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_3);
                break;
            case PAH831X_PPG_REG_SETTING_4 :
                // 选择PPG寄存器配置4
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_4);
                break;
            case PAH831X_PPG_REG_SETTING_5 :
                // 选择PPG寄存器配置5
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_5);
                break;
            case PAH831X_PPG_REG_SETTING_6 :
                // 选择PPG寄存器配置6
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_6);
                break;
            case PAH831X_PPG_REG_SETTING_7 :
                // 选择PPG寄存器配置7，可能用于原始PPG数据采集
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_7);
                break;
            case PAH831X_PPG_REG_SETTING_8 :
                // 选择PPG寄存器配置8
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_8);

                break;
            case PAH831X_PPG_REG_SETTING_9 :
                // 选择PPG寄存器配置9
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_9);

                break;
            case PAH831X_PPG_REG_SETTING_10 :
                // 选择PPG寄存器配置10
                PAH_REG_ARR_SETUP(ppg_reg_arr, PAH831X_REG_PPG_10);

                break;
            default:
                // 如果配置索引无效，打印错误信息
                LOG_WARNING("PAH831X-PPG: No Support Setting \r\n");
                break;
        }
        //ppg_reg_arr_ptr = &ppg_reg_arr;
    }
    else
    {
       // ppg_reg_arr_ptr = NULL;
        //ppg_reg_arr = NULL;
        memset(&ppg_reg_arr, 0, sizeof(ppg_reg_arr));
    }

    //pah_reg_arr *ecg_reg_arr_ptr ;
    pah_reg_arr ecg_reg_arr;
    // 检查是否需要配置ECG传感器
    if(this->ecg_reg_setting)
    {
        //pah_reg_arr ecg_reg_arr;
        // 根据ECG设置索引选择对应的寄存器配置
        switch (this->ecg_reg_setting)
        {
            case PAH831X_ECG_REG_SETTING_1 :
                // 选择ECG寄存器配置1，用于特定的ECG测量模式
                PAH_REG_ARR_SETUP(ecg_reg_arr, PAH831X_REG_ECG_1);
                break;
            case PAH831X_ECG_REG_SETTING_2 :
                // 选择ECG寄存器配置2，用于另一种ECG测量模式
                PAH_REG_ARR_SETUP(ecg_reg_arr, PAH831X_REG_ECG_2);
                break;
            case PAH831X_ECG_REG_SETTING_3 :
                // 选择ECG寄存器配置3
                PAH_REG_ARR_SETUP(ecg_reg_arr, PAH831X_REG_ECG_3);
                break;
            case PAH831X_ECG_REG_SETTING_4 :
                // 选择ECG寄存器配置4
                PAH_REG_ARR_SETUP(ecg_reg_arr, PAH831X_REG_ECG_4);
                break;
            case PAH831X_ECG_REG_SETTING_5 :
                // 选择ECG寄存器配置5
                PAH_REG_ARR_SETUP(ecg_reg_arr, PAH831X_REG_ECG_5);
                break;
            default:
                // 如果配置索引无效，打印错误信息
                LOG_WARNING("PAH831X-ECG: No ECG Support Setting \r\n");
                break;
        }
       // ecg_reg_arr_ptr = &ecg_reg_arr;
    }
    else
    {
       // ecg_reg_arr_ptr = NULL;
        //ecg_reg_arr = NULL;
        memset(&ecg_reg_arr, 0, sizeof(ecg_reg_arr));
    }
     //this->led_dac_check_flag=true;
     // 重置LED DAC检查周期，用于监控LED电流
     this->led_dac_check_period = 0 ;

    // 设置PPG传感器启用标志，表示PPG功能已激活
    this->config.ppg_is_enabled = true;


    //pah831x_start_2(&this->core, ppg_reg_arr_ptr, ecg_reg_arr_ptr);
    // 调用底层API启动PPG和ECG传感器，传入配置好的寄存器数组
    // 这个函数会实际向传感器写入寄存器配置并启动测量
    pah831x_start_2(&this->core, &ppg_reg_arr, &ecg_reg_arr);
}

static void start_touch(main_state *this)
{
    LOG_PRINT("PAH831X-TOUCH: in start_touch \r\n");
    pah_reg_arr touch_reg_arr;
    this->config.ppg_is_enabled = 0;
    PAH_REG_ARR_SETUP(touch_reg_arr, PAH831X_REG_TOUCH);
    pah831x_start(&this->core, &touch_reg_arr);
}


static void read_fifo_callback(void *user_data, uint8_t *fifo, uint16_t data_count, float read_size_ratio)
{
    main_state *this = (main_state*)user_data;
    
    send_fifo_data(this, fifo, data_count, read_size_ratio);
}

static void send_fifo_data(main_state *this, uint8_t *fifo, uint16_t data_count, float read_size_ratio)
{
    uint16_t ppg_sample_num = 0;
    uint16_t ecg_sample_num = 0;
    uint16_t i = 0 ;
    uint32_t duration = 0 ;
    pah831x_extract_sample_num(fifo, data_count, &ppg_sample_num, &ecg_sample_num);
    LOG_PRINT("PAH831X-SAMPLE: sample_num(ppg,ecg): %d, %d\r\n", (int)ppg_sample_num, (int)ecg_sample_num);
    
    if (ppg_sample_num > 0 && ecg_sample_num == 0)
    {
        float ppg_sample_interval = update_sample_interval(this, this->prev_task_timestamp, this->task_timestamp, ppg_sample_num, read_size_ratio);        
        
        
        if((this->task_timestamp)<(this->prev_task_timestamp))
        {
            duration = ppg_sample_num *  this->sample_period;
        }else
        {
            duration =(uint32_t)(this->task_timestamp - this->prev_task_timestamp );
        }
        
        _ppg_data_out.ppg_data_ready++;
        _ppg_data_out.duration = duration;
        _ppg_data_out.is_touched = _state.touch_status ;
        _ppg_data_out.ch_num = this->core.ppg.ch_num  ;
        _ppg_data_out.sample_num_per_ch = ppg_sample_num ;
        _ppg_data_out.touch_value = _state.core.touch_value;
        
        _ppg_data_out.afe_gain_flag =_state.afe_gain_flag ;
        
        uint16_t total_samples = _ppg_data_out.ch_num * _ppg_data_out.sample_num_per_ch;
        if (total_samples > 300) {
            LOG_PRINT("PPG: FIFO samples exceed buffer limit: %d > 300, truncating\r\n", total_samples);
            total_samples = 300;
        }
        for (i = 0; i < total_samples; i++)
        {
            uint16_t fifo_index = PAH831X_DATA_SIZE * i;
            uint8_t dac = fifo[fifo_index + 0];
            uint32_t data = 0;
            uint32_t data_normalize = 0;
            memcpy((uint8_t*)&data, &fifo[fifo_index + 2], 3);
            data_normalize = dac>0? ((data*256)/ dac) :data;
        #ifdef PPG_DATA_NORMALIZE
            
            ppg_buffer[i] = data_normalize ;
        #else
            ppg_buffer[i] = data ;
        #endif
            ppg_dac_buffer[i] = dac ;
          //  DEBUG_PRINT("send_fifo_data:data= %d,dac= %d , data_normalize = %d\n", data,dac, data_normalize);
        }
        _ppg_data_out.ppg_raw_data = (uint8_t*)ppg_buffer ;
        _ppg_data_out.ppg_dac_data = ppg_dac_buffer ;
        _ppg_data_out.ppg_adc_data = adc_buf;
    }
#ifdef ENABLE_PAH831X_ECG_FUNCTION
    if (ecg_sample_num > 0 && ppg_sample_num == 0)
    {
        duration =(uint32_t)(this->task_timestamp - this->prev_task_timestamp );
        _ecg_data_out.ecg_data_ready++;
        _ecg_data_out.duration = duration;
        _ecg_data_out.is_touched = 1 ;
        _ecg_data_out.ch_num = 1  ;
        _ecg_data_out.sample_num_per_ch = ecg_sample_num ;
        
        for (i = 0; i < (ecg_sample_num); i++)
        {
            uint16_t fifo_index = PAH831X_DATA_SIZE * i;
            uint8_t ecg_tag = fifo[fifo_index + 0];
            uint32_t rawdata = 0;

            memcpy((uint8_t*)&rawdata, &fifo[fifo_index + 2], 3);

            ecg_tag_buffer[i] = ecg_tag;
            ecg_buffer[i] = cvt24bit(rawdata);
           
        }
        _ecg_data_out.ecg_raw_data = (uint8_t*)ecg_buffer ;
        _ecg_data_out.ecg_tag_data = ecg_tag_buffer ;
        
        
    }
    
    if (ecg_sample_num > 0 && ppg_sample_num > 0)
    {
        duration =(uint32_t)(this->task_timestamp - this->prev_task_timestamp );
        _ecg_data_out.ecg_data_ready++;
        _ecg_data_out.duration = duration;
        //_ecg_data_out.is_touched = 1 ;
        _ecg_data_out.ch_num = 1  ;
        _ecg_data_out.sample_num_per_ch = ecg_sample_num ;
        _ppg_data_out.ppg_data_ready++;
        _ppg_data_out.duration = duration;
        _ppg_data_out.is_touched = _state.touch_status ;
        _ppg_data_out.ch_num = this->core.ppg.ch_num  ;
        //_ppg_data_out.ch_num = 1  ;
        _ppg_data_out.sample_num_per_ch = ppg_sample_num ;
        _ppg_data_out.touch_value = _state.core.touch_value;
        uint16_t  ecg_buffer_cnt = 0;
        uint16_t  ppg_buffer_cnt = 0;
        uint8_t   ECG_CH_TAG = 0x06;
     //   DEBUG_PRINT("_ecg_data_out.ch_num=  %d, _ppg_data_out.ch_num = %d\n",_ecg_data_out.ch_num,_ppg_data_out.ch_num);
        uint16_t total_samples = (_ppg_data_out.ch_num + _ecg_data_out.ch_num) * _ppg_data_out.sample_num_per_ch;
        if (total_samples > 300) {
            LOG_PRINT("PPG: FIFO samples exceed buffer limit: %d > 300, truncating\r\n", total_samples);
            total_samples = 300;
        }
        for (i = 0; i < total_samples; i++)
        {
            uint16_t fifo_index = PAH831X_DATA_SIZE * i;
            uint8_t tag = fifo[fifo_index + 0];
            uint8_t ECG_tag = (fifo[fifo_index + 1]&ECG_CH_TAG);
            uint32_t data = 0;
            uint32_t data_normalize = 0;
            memcpy((uint8_t*)&data, &fifo[fifo_index + 2], 3);
           // DEBUG_PRINT("ECG_tag: %d, tag = %d\n", ECG_tag,tag);
            if(ECG_tag!=ECG_CH_TAG)
            {
               // DEBUG_PRINT("ppg raw: %d, \n", data);
                if(tag!=0)
                    data_normalize = (data*256) / tag;
                #ifdef PPG_DATA_NORMALIZE
                    ppg_buffer[ppg_buffer_cnt] = data_normalize ;
                #else
                    ppg_buffer[ppg_buffer_cnt] = tag ;
                #endif
                ppg_dac_buffer[ppg_buffer_cnt] = tag ;
                
               // DEBUG_PRINT("ppg raw: %d,%d,%d \n", data,data_normalize,ppg_buffer[ppg_buffer_cnt]);
                ppg_buffer_cnt++;
            }
            else
            {
                ecg_tag_buffer[ecg_buffer_cnt] = tag;
                ecg_buffer[ecg_buffer_cnt] = cvt24bit(data);
                ecg_buffer_cnt++;
            }
            
        }
      //  DEBUG_PRINT("ppg_buffer_cnt: %d, ecg_buffer_cnt = %d\n", ppg_buffer_cnt,ecg_buffer_cnt);
        _ppg_data_out.ppg_raw_data = (uint8_t*)ppg_buffer ;
        _ppg_data_out.ppg_dac_data = ppg_dac_buffer ;
        _ecg_data_out.ecg_raw_data = (uint8_t*)ecg_buffer ;
        _ecg_data_out.ecg_tag_data = ecg_tag_buffer ;
    }
#endif
}

uint8_t get_ppg_data_ready(void)
{
    return _ppg_data_out.ppg_data_ready ;
}

void clear_ppg_data_ready(void)
{
    taskENTER_CRITICAL();
    _ppg_data_out.ppg_data_ready = 0;
    taskEXIT_CRITICAL();
}

ppg_data_out get_ppg_data_out(void)
{
    ppg_data_out temp;
    taskENTER_CRITICAL();
    temp = _ppg_data_out;
    taskEXIT_CRITICAL();
    return temp;
}
uint8_t get_ppg_enable(void)
{
    return _state.config.ppg_is_enabled ;
}

uint8_t get_ecg_data_ready(void)
{
    return _ecg_data_out.ecg_data_ready ;
}

void clear_ecg_data_ready(void)
{
    _ecg_data_out.ecg_data_ready--;
}
ecg_data_out get_ecg_data_out(void)
{
    return _ecg_data_out ;
}

uint8_t get_ecg_enable(void)
{
    return _state.config.ecg_is_enabled ;
}

static float update_sample_interval(main_state *this, uint64_t start_timestamp, uint64_t end_timestamp, uint32_t sample_num, float read_size_ratio)
{
    float sample_interval = (float)(end_timestamp - start_timestamp) / sample_num;
    return sample_interval * read_size_ratio;
}

static void send_ppg_event(main_state *this, uint64_t timestamp, const pah831x_ppg_sample *ppg_sample)
{
    UNUSED_VAR(this);

#if ENABLE_PRINT_PPG_EVENT_DATA
    LOG_PRINT("PAH831X-PPG: PPG(time,a1,b1,c1,d1,e1,f1,a2,b2,c2,d2,e2,f2): %lu, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d\r\n", (unsigned long)timestamp,
        (int)ppg_sample->data[PAH831X_CH__PPG_A1],
        (int)ppg_sample->data[PAH831X_CH__PPG_B1],
        (int)ppg_sample->data[PAH831X_CH__PPG_C1],
        (int)ppg_sample->data[PAH831X_CH__PPG_D1],
        (int)ppg_sample->data[PAH831X_CH__PPG_E1],
        (int)ppg_sample->data[PAH831X_CH__PPG_F1],
        (int)ppg_sample->data[PAH831X_CH__PPG_A2],
        (int)ppg_sample->data[PAH831X_CH__PPG_B2],
        (int)ppg_sample->data[PAH831X_CH__PPG_C2],
        (int)ppg_sample->data[PAH831X_CH__PPG_D2],
        (int)ppg_sample->data[PAH831X_CH__PPG_E2],
        (int)ppg_sample->data[PAH831X_CH__PPG_F2]);
#endif
}
#define ECG_GAIN 20.6
static float ADC_to_mV(int32_t ECG_mV)
{
    float ECG_mV_out = 0 ;
    ECG_mV_out = (float)((ECG_mV - (63488*32))*2.4f*1000/(126976*32));
    return ECG_mV_out ;
}

static void send_ecg_event(main_state *this, uint64_t timestamp, const pah831x_ecg_sample *ecg_sample)
{
    UNUSED_VAR(this);
    float temp = 0 ;
    temp = ADC_to_mV((int)ecg_sample->data);
#if ENABLE_PRINT_ECG_EVENT_DATA
    //DEBUG_PRINT("ECG(time,data,tag): %lu, %d, %d", (unsigned long)timestamp, (int)ecg_sample->data, (int)ecg_sample->tag);
    LOG_PRINT("PAH831X-ECG: ECG(time,data,tag): %lu, %f, %d\r\n", (unsigned long)timestamp, temp, (int)ecg_sample->tag);
#endif
}

static void send_touch_event(main_state *this, uint64_t timestamp, const touch_status touch_status)
{
    UNUSED_VAR(this);

#if ENABLE_PRINT_TOUCH_EVENT_DATA
    if (touch_status == TOUCH_STATUS__ON)
        LOG_PRINT("PAH831X-TOUCH: TOUCH(time,status): %lu, ON\r\n", (unsigned long)timestamp);
    else if (touch_status == TOUCH_STATUS__OFF)
        LOG_PRINT("PAH831X-TOUCH: TOUCH(time,status): %lu, OFF\r\n", (unsigned long)timestamp);
#endif
}

void pah_interrupt_handle(void)
{
    _state.has_interrupt = true;
    TickType_t raw_interrupt_tick_count = xTaskGetTickCount();
    _state.interrupt_timestamp = (uint64_t)(raw_interrupt_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    LOG_PRINT("PAH831X-INTERRUPT: pah_interrupt_handle raw_tick_count=%lu, _state.interrupt_timestamp=%llu\r\n", raw_interrupt_tick_count, _state.interrupt_timestamp);
}

void set_ir_r_led_switch_status(bool status)
{
    _state.core.ir_r_led_switch_new_status = status;
}

uint16_t get_pah831x_touch_value()
{
    uint16_t pah831x_touch_value = 0 ;

    pah831x_read_touch_value(&_state.core, &pah831x_touch_value);
    
    return pah831x_touch_value ;
}
