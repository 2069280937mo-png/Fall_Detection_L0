
#pragma once
// c
#include <stdarg.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

#include <string.h>
#include <stdint.h>

// AE Info Read
typedef struct
{
    
    uint32_t                Expo_time_A;
    uint32_t                Expo_time_B;
    uint32_t                Expo_time_C;
    uint32_t                Expo_time_D;
    uint32_t                touch_data;
    uint8_t                 LEDDAC_A;
    uint8_t                 LEDDAC_B;
    uint8_t                 LEDDAC_C;
    uint8_t                 LEDDAC_D;
    int32_t                 cap_touch_data;
} pah_ae_info;


typedef struct {
    uint64_t            end_timestamp;
    uint64_t            start_timestamp;
    uint8_t             ppg_data_ready;
    uint32_t            duration;
    uint8_t             is_touched ;
    uint8_t             ch_num;
    uint32_t            sample_num_per_ch;
    uint8_t             *ppg_raw_data;
    uint8_t             *ppg_dac_data;
    uint16_t             *ppg_adc_data;
    uint32_t            touch_value ;
    uint8_t             afe_gain_flag;
  //  pah_ae_info         pah_ae_info_data;
  //  pah_815x_touch_data touch_data;
    //uint8_t             ppg_status;
} ppg_data_out;   

typedef struct {
    uint64_t            end_timestamp;
//    uint64_t            start_timestamp;
    uint32_t            duration;
//   uint8_t             ppg_data_ready;
    uint8_t             is_touched ;
    uint8_t             ch_num;
    uint8_t             acc_data_num;
    uint32_t            sample_num_per_ch;
    uint32_t             ppg_raw_data[55];
    uint8_t             ppg_dac_data[6];
    int16_t             acc_data[170];
 //   uint32_t            touch_value ;
    uint32_t            frame_count ;
    uint8_t             afe_gain_flag;
  //  pah_ae_info         pah_ae_info_data;
  //  pah_815x_touch_data touch_data;
    //uint8_t             ppg_status;
} ppg_data_out_buffer;   



typedef struct {
    uint64_t            end_timestamp;
    uint64_t            start_timestamp;
    uint8_t             ecg_data_ready;
    uint32_t            duration;
    uint8_t             is_touched ;
    uint8_t             ch_num;
    uint32_t            sample_num_per_ch;
    uint8_t             *ecg_raw_data;
    float               *ecg_raw_data_mv;
    uint8_t             *ecg_tag_data;
  //  pah_ae_info         pah_ae_info_data;
  //  pah_815x_touch_data touch_data;
    //uint8_t             ppg_status;
} ecg_data_out;


typedef enum
{
    PAH831X_WORK_IDLE = 0,
    PAH831X_WORK_DRI,//中断
    PAH831X_WORK_POLLING,//轮询
} pah831x_work_mode;
typedef enum
{
    PAH831X_INIT_IDLE = 0,
    PAH831X_INIT_AUTO_MODE,
    PAH831X_INIT_ALWAYS_RUN,
    PAH831X_INIT_TOUCH_ONLY,
} pah831x_operate_mode;
typedef enum
{
    PAH831X_PPG_REG_SETTING_IDLE = 0,
    PAH831X_PPG_REG_SETTING_1,
    PAH831X_PPG_REG_SETTING_2,
    PAH831X_PPG_REG_SETTING_3,
    PAH831X_PPG_REG_SETTING_4,
    PAH831X_PPG_REG_SETTING_5,
    PAH831X_PPG_REG_SETTING_6, // add
    PAH831X_PPG_REG_SETTING_7, // add
    PAH831X_PPG_REG_SETTING_8, // add
    PAH831X_PPG_REG_SETTING_9, // add
    PAH831X_PPG_REG_SETTING_10, // add

} pah831x_ppg_reg_setting_table;
typedef enum
{
    PAH831X_ECG_REG_SETTING_IDLE = 0,
    PAH831X_ECG_REG_SETTING_1,
    PAH831X_ECG_REG_SETTING_2,
    PAH831X_ECG_REG_SETTING_3,
    PAH831X_ECG_REG_SETTING_4,
    PAH831X_ECG_REG_SETTING_5,
    PAH831X_ECG_REG_SETTING_6, // add
    PAH831X_ECG_REG_SETTING_7, // add
    PAH831X_ECG_REG_SETTING_8, // add
    PAH831X_ECG_REG_SETTING_9, // add
    PAH831X_ECG_REG_SETTING_10, // add   

} pah831x_ecg_reg_setting_table;


typedef enum {
    pah_AFE_GAIN_CHA_IDLE      =0 ,
    pah_AFE_GAIN_CHA_75K       =1 ,
    pah_AFE_GAIN_CHA_150K      =2 ,
	pah_AFE_GAIN_CHA_350K      =3 ,
	pah_AFE_GAIN_CHA_1000K     =4 ,
    pah_AFE_GAIN_CHA_350K_LOW  =5 ,

} pah_afe_gain_e;

typedef enum
{
    alg_status_idle,
    alg_status_process,
    alg_status_close,
    alg_status_finish,
    alg_status_data_weak,
} alg_status_e;

typedef enum {
    pah_alg_mode_IDLE     =0x00 , 
    pah_alg_mode_HR_25HZ  =0x02 ,// HR Detect
    pah_alg_mode_HR       =0x04, // HR Detect
	pah_alg_mode_SPO2     =0x08 ,// SPO2
	pah_alg_mode_HRV      =0x10 ,// HRV
    pah_alg_mode_STRESS   =0x20 ,// STRESS
	pah_alg_mode_RR       =0x40 ,// RR
    pah_alg_mode_SS       =0x80 ,// SS
} pah_alg_mode_e;

typedef enum {
    pah_alg_mode_bit_HR_25HZ  =1 ,// HR Detect
    pah_alg_mode_bit_HR       =2 ,// HR Detect
	pah_alg_mode_bit_SPO2     =3 ,// SPO2
	pah_alg_mode_bit_HRV      =4 ,// HRV
    pah_alg_mode_bit_STRESS   =5 ,// STRESS
	pah_alg_mode_bit_RR       =6 ,// RR
    pah_alg_mode_bit_SS       =7 ,// SS
} pah_alg_mode_bit_e;





typedef enum
{
    LOG_DATA_DISABLE=0,
    LOG_DATA_ENABLE=1,
} lod_data_en_e;

typedef enum
{
    HRD_ACTION_MODE_IDLE               =0 ,
    HRD_ACTION_MODE_NORMAL             =1 ,
    HRD_ACTION_MODE_OUTDOOR_RUN        =2 ,    
    HRD_ACTION_MODE_INDOOR_RUN         =3 ,
    HRD_ACTION_MODE_OUTDOOR_WALK       =4 ,
    HRD_ACTION_MODE_INDOOR_WALK        =5 ,
    HRD_ACTION_MODE_OUTDOOR_BIKE       =6 ,
    HRD_ACTION_MODE_INDOOR_BIKE        =7 ,
    HRD_ACTION_MODE_Elliptical_trainer =8 ,
    HRD_ACTION_MODE_Rowing_machine     =9 ,
    HRD_ACTION_MODE_HITT               =10,
    HRD_ACTION_MODE_BALL               =11,
    HRD_ACTION_MODE_Swimming           =12,
    HRD_ACTION_MODE_reserved1          =13,    
    HRD_ACTION_MODE_reserved2          =14,    
} hrd_action_mode_e;
///*{ Parameter, , NORMAL ,  INDOOR_RUN , INDOOR_WALK , OUTDOOR_BIKE , Rowing_machine , HITT  , OUTDOOR_RUN , OUTDOOR_WALK , INDOOR_BIKE , Elliptical_trainer , BALL  , reserved */
#if 0
typedef enum
{
ORUN  = 0,//«Ç¥~¶]¨B
IRUN = 1,//«Ç¤º¶]¨B
OWALK = 2,//¤á¥~¨«¸ô
IWALK = 3,//«Ç¤º¨«¸ô
HIKING = 4,//®{¨B
OCYCLE = 5,//¤á¥~ÃM¦æ
ICYCLE = 6,//«Ç¤º³æ¨®
CRICKET = 7,//ªO²y
FOOTBALL = 8,//¨¬²y
PSWIM = 9,//ªa¦À´åªa
OSWIM = 10,//¶}©ñ°Ï´åªa
YOGA = 11,//·ì¦÷
PILATES = 12,//´¶©Ô´£
DANCE = 13,//¸õ»R
ZUMBA = 14,//´L¤Ú»R
ROWER = 15,//¦E²î¾÷
ELLIPTICAL = 16,//¾ò¶ê¾÷
CTRAINING = 17,//®Ö¤ß°V½m
TSTRAINING = 18,//¶Ç²Î¤O¶q°V½m
FSTRAINING = 19,//¥\¯à©Ê¤O¶q°V½m
HIIT = 20,//HIIT
COOLDOWN = 21,//¾ã²z©ñÃP
WORKOUT = 22,//¦Û¥Ñ°V½m
FITNESS = 23,//°·¨­
TRAIL_RUNNING = 24,//
// °·¨­,//
TREADMILL = 25,//½ñ¨B¾÷
AEROBICS = 26,//¦³®ñ°·¨­¾Þ
SIT_UP = 27,//¥õª×°_§¤
PLANK = 28,//¥­ªO¤ä¼µ
JUMPING_JACK = 29,//¶}¦X¸õ
CHIN_UP = 30,//¤ÞÅé¦V¤W
PUSH_UP = 31,//­Áª×¼µ
DEEP_SQUAT = 32,//²`ÃÛ
HIGH_KNEE_LIFT = 33,//°ª©ï»L
DUMBBELL = 34,//°×¹a
BARBELL = 35,//§þ¹a
BOXING = 36,//®±À»
KICKBOXING = 37,//¦Û¥Ñ·iÀ»
HORIZONTAL_BAR = 38,//³æ§þ
PARALLEL_BARS = 39,//Âù§þ
WALKING_MACHINE = 40,//º©¨B¾÷
SUMMIT_TRAINERS = 41,//µn¤s¾÷
/*²yÃþ*///
BOWLING = 42,//«OÄÖ²y
TENNIS = 43,//ºô²y
TABLE_TENNIS = 44,//¥â¥ã²y
GOLF = 45,//°ªº¸¤Ò²y
BASKETBALL = 46,//Äx²y
BADMINTON = 47,//¦Ð¤ò²y
HOCKEY = 48,//¦±´Ò²y
RUGBY = 49,//¾ñÆV²y
HANDBALL = 50,//¤â²y
SQUASH = 51,//¾À²y
BASEBALL = 52,//´Î²y
SOFTBALL = 53,//ÂS²y
SHUTTLECOCK = 54,//··²y
SEPAKTAKRAW = 55,//ÃÃ²y
/*¥ð¶¢¹B°Ê*///
STREET_DANCE = 56,//µó»R
MOUNTAIN_CLINBING = 57,//µn¤s
ROPE_SKIPPING = 58,//¸õÃ·
CLIMB_STAIRS = 59,//ª¦¼Ó
BALLET = 60,//ªÝÁ¢
SOCIAL_DANCE = 61,//ªÀ¥æ»R
DARTS = 62,//­¸Ãð
HORSEBACK_RIDING = 63,//ÃM°¨
ROLLER_SKATING = 64,//½ü·Æ
TAI_CHI = 65,//¤Ó·¥
FRISBEE = 66,//­¸½L
HULA_HOOP = 67,//©I°Õ°é
/*¦B³·¹B°Ê*///
SLEIGH = 68,//³·¾õ
SKATING = 69,//·Æ¦B
BOBSLEIGH_AND_TOBOGGANING = 70,//³·¨®
CURLING = 71,//¦B³ý
ICE_HOCKEY = 72,//¦B²y
/*¤ô¤W¹B°Ê*///
SURFING = 73,//½Ä®ö
SAILBOAT = 74,//¦|²î
SAILBOARD = 75,//¦|ªO
FOLDBOATING = 76,//¥Ö¸¥
CANOEING = 77,//¦E¸¥
BOAT_RACE = 78,//ÁÉ¸¥
MOTORBOAT = 79,//¼¯¦«¸¥
WATER_POLO = 80,//¤ô²y

/*·¥­­¹B°Ê*///
SLIDING_PLATE = 81,//·ÆªO
ROCK_CLIMBING = 82,//Ãk©¥
BUNGEE_JUMPING = 83,//ÂÛ·¥
PARKOUR = 84,//¶]»Å
OTHER = 85,//¨ä¥L

/*·s¼W¹B°Ê*///
SPINNING = 86,//°Ê·P³æ¨®
MARTIAL_ARTS = 87,//ªZ³N
TAEKWONDO = 88,//¶`®±¹D
KARATE = 89,//ªÅ¤â¹D
GYMNASTICS = 90,//Åé¾Þ
PADEL = 91,//Å¢¦¡ºô²y
PICKLEBALL = 92,//¤Ç§J²y
SNOWBOARDING = 93,//³æªO·Æ³·
SKIING = 94,//ÂùªO·Æ³·
PADDLING = 95,//¹º¼Õ
BMX = 96,//¤p½ü¨®

HRD_SPORT_MODE_IDLE               =200 ,
HRD_SPORT_MODE_NORMAL             =201 ,
HRD_SPORT_MODE_OUTDOOR_RUN        =202 ,    
HRD_SPORT_MODE_INDOOR_RUN         =203 ,
HRD_SPORT_MODE_OUTDOOR_WALK       =204 ,
HRD_SPORT_MODE_INDOOR_WALK        =205 ,
HRD_SPORT_MODE_OUTDOOR_BIKE       =206 ,
HRD_SPORT_MODE_INDOOR_BIKE        =207 ,
HRD_SPORT_MODE_Elliptical_trainer =208 ,
HRD_SPORT_MODE_Rowing_machine     =209 ,
HRD_SPORT_MODE_HITT               =210,
HRD_SPORT_MODE_BALL               =211,
HRD_SPORT_MODE_Swimming           =212,
HRD_SPORT_MODE_reserved1          =213,    
HRD_SPORT_MODE_reserved2          =214, 
} hrd_sport_mode_e;
#endif





//void uart_print(const char* format, ...);
void pah_interrupt_handle(void);
//void demo_pah831x(void);
void pah831x_sensor_init(void);
void pah831x_sensor_start(uint8_t work_mode ,uint8_t operate_mode ,uint8_t ppg_reg_setting ,uint8_t ecg_reg_setting,uint16_t interrupt_report_num,float sample_period );
void pah831x_sensor_task(void);

uint8_t get_ppg_enable(void);
uint8_t get_ppg_data_ready(void);
void clear_ppg_data_ready(void);
ppg_data_out get_ppg_data_out(void);

uint8_t get_ecg_enable(void);
uint8_t get_ecg_data_ready(void);
void clear_ecg_data_ready(void);
ecg_data_out get_ecg_data_out(void);

void pah_sensor_stop(void);

/**
 * @fn          void safe_stop_ppg_only(void)
 * @brief       安全地停止PPG功能，仅设置PPG使能标志位
 * @details     该函数只设置PPG使能标志位为0，让pah831x_hr_task_loop或pah831x_spo2_task_loop
 *              检测到状态变化后安全地关闭算法，避免直接停止任务带来的风险
 *******************************************************************************/
void safe_stop_ppg_only(void);

/**
 * @fn          void complete_stop_ppg_system(void)
 * @brief       完整停止PPG系统（硬件层面）
 * @details     该函数仅停止PPG硬件，应在算法已通过安全方式关闭后调用
 *              使用此函数将完全停止PPG测量系统硬件
 *******************************************************************************/
void complete_stop_ppg_system(void);

void set_ir_r_led_switch_status(bool status);

uint16_t get_pah831x_touch_value(void);
