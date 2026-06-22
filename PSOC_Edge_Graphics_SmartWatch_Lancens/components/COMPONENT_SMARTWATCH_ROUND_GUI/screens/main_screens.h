/**
 * @home_screens.h
 *
 */

#ifndef HOME_SCREENS_H
#define HOME_SCREENS_H
#include "ui.h"
#include "hia_ota_report.h"

/*****************************************************
 *      DEFINES
 *****************************************************/
#define SLIDE_MODE


#define SCREEN_CLICK                        0
#define SCREEN_HOME_BUTTON_VIEW_ALERTS      2
#define SCREEN_CALLING_SOS_BUTTON_CANCEL    4
#define MAX_BUTTON_COUNT                    9
//#define SCREEN_FALL_BUTTON_CALL_SOS         3
//#define SCREEN_FALL_BUTTON_IM_OK            4

#define SCREEN_BUTTON_0                     0
#define SCREEN_BUTTON_1                     1
#define SCREEN_BUTTON_2                     2
#define SCREEN_BUTTON_3                     3
#define SCREEN_BUTTON_4                     4

//NOT USED
#define SCREEN_PHY_BUTTON_1                 3
#define SCREEN_PHY_BUTTON_2                 4

#define EXTERNAL_PHY_BUTTON_1               5 //4
#define EXTERNAL_PHY_BUTTON_2               6 //5

#define SCREEN_SLIDE_LEFT                   7 //6
#define SCREEN_SLIDE_RIGHT                  8 //7

#define SCREEN_TYPE1_BUTTON_SIZE            320, 112

#define START_SCREEN_OF_TYPE4               SCREEN_3_2_1_A
#define CALL_CONTACT_IDX_IN_TYPE4           0
#define MEMO_CONTACT_IDX_IN_TYPE4           2


/*****************************************************
 *      TYPEDEFS
 *****************************************************/
typedef enum {
    SCREEN_IDLE,                             //0
    SCREEN_IDLE_HOME,                 //1
    SCREEN_HOME,                          //2
    SCREEN_WEATHER,
    SCREEN_WEATHER_DETAILS,
	SCREEN_WEATHER_DETAILS_PLUS,
    SCREEN_ALBUM_COVER,
    SCREEN_FALL,                             //6
    SCREEN_CALLING_SOS,               //7
    SCREEN_TEST,
    SCREEN_MEMO_3_1B,
    SCREEN_MEMO_4_1_3,               //10
    SCREEN_3_1_A,  //start of type1
    SCREEN_3_2_A,
    SCREEN_3_2_2_A,
    SCREEN_3_1_2,
    SCREEN_3_1_4,
    SCREEN_4_1_1, 
    SCREEN_4_1_2,       
    SCREEN_4_2,
    SCREEN_4_3_1,
    SCREEN_4_3_2,
    SCREEN_4_4_1,
    SCREEN_4_4_2,
    SCREEN_4_4_3,
    SCREEN_4_5,
    SCREEN_4_6,
    SCREEN_4_7_1,
    SCREEN_5_1,
    SCREEN_4_5_B,
	SCREEN_4_5_C,
    SCREEN_4_6_B,    
    SCREEN_4_8_B,    
    SCREEN_4_8_A,    
    SCREEN_4_9_A,    
    SCREEN_4_9_B, 
    SCREEN_4_9_C,    
    SCREEN_4_9_D,    
    SCREEN_2_5,      //start of type2
    SCREEN_3_5_2,
    SCREEN_3_5_3,
    SCREEN_3_1_B,  //start of type3   40
    SCREEN_3_2_B,                  //41
    SCREEN_3_1_3_A,
    SCREEN_3_1_3_B,
    SCREEN_4_3_3,
    SCREEN_3_2_1_A,//start of type4
    SCREEN_3_2_1_B,
    SCREEN_3_1_1,
    SCREEN_4_1_3,
    SCREEN_3_5_1, //start of type5
    SCREEN_3_3_3_A,  //start of type6
    SCREEN_6_1,    //start of misc
    SCREEN_6_2,
    SCREEN_PHOTO,
    SCREEN_NAMES,
    SCREEN_TOP_MENU,
    SCREEN_TEST_PROGBAR,  //TEST ONLY
    SCREEN_SET_RTC,
    SCREEN_POWER_OFF,
	SCREEN_POWER_OFF_CONFIRM,
    SCREEN_SETTINGS_VOL,
    SCREEN_SETTINGS_VIB,
    SCREEN_SETTINGS_BRT,
    SCREEN_SETTINGS,
	SCREEN_SETTINGS_SPO2_BPM,
	SCREEN_FIRMWARE_UPDATE,
	SCREEN_HR_START,         //64
    SCREEN_HR_MEASURING,
	SCREEN_HR_RESULT,
	SCREEN_SPO2_START,
	SCREEN_SPO2_MEASURING,
	SCREEN_SPO2_RESULT,
	SCREEN_SPO2_FAILED,
	SCREEN_SYS_STATUS,
	SCREEN_DEVICE_INFO,
	SCREEN_DEVICE_INFO_SCROLL,
	SCREEN_HEALTH_DATA_SCROLL,
    SCREEN_HEALTH_DATA_SCROLL_SPO2,
	SCREEN_ENTRANCE_DATA_REPORT,
	SCREEN_STEP_COUNT,
	SCREEN_CANCEL_MEMO_CALL,
	SCREEN_CHARGING,
	SCREEN_NEW_PHOTO,
	SCREEN_TRIGGERING_EMERGENCY,
	SCREEN_FALL_SIMULATION,
	SCREEN_EMERGENCY_TRIGGERED,
	SCREEN_SLIDERS,
	SCREEN_TEST_ENTRANCE,
    SCREEN_GREY_CARD_DATA_SCROLL,
    SCREEN_LIGHT_LEAKAGE_DATA_SCROLL,
    SCREEN_FACTORY_RESET,
    SCREEN_MENU,
	SCREEN_HEALTH_ACTIVITY,
	SCREEN_NOTIFY,
	SCREEN_5_2_A,
    SCREEN_5_2_B,
    SCREEN_5_4,
    SCREEN_5_3,
    SCREEN_5_4_B,
    SCREEN_5_4_C,
    SCREEN_5_5,
    SCREEN_5_6_B,
    SCREEN_5_6_A,
    SCREEN_5_7,
	SCREEN_NULL,  //For special cases where the screen might be changed
    SCREEN_COUNT

} screen_id_t;

typedef enum {
    SUNNY,
    CLOUDY,
    RAINY,
    SNOWY,
    WEATHER_COUNT

} weather_t;

typedef enum {
    BUTTON_OK,
    BUTTON_GOOD,
    BUTTON_HELP,
    BUTTON_BACK,
    BUTTON_CANCEL,
    BUTTON_ABOUT,
    BUTTON_BLANK1,
    BUTTON_BLANK2,    
    BUTTON_COUNT
} ButtonType;

typedef struct {
    int btn_id;          
} ButtonData;

typedef enum{
				NEXT,
				PREVIOUS
} PageDir;

/*****************************************************
 * EXTERNAL VARIABLES
 *****************************************************/
extern lv_obj_t *screens[SCREEN_COUNT];
extern lv_obj_t * idle_home_screen;
extern lv_obj_t * home_screen;
extern lv_obj_t * label_time;
extern lv_obj_t * label_am_pm;
extern lv_obj_t * label_date;
extern lv_obj_t * label_day;

extern screen_id_t current_screen_id;

extern int year;
extern int month;
extern int day;

extern int real_year;
extern int real_month;
extern int real_day;

extern lv_obj_t *lo_bat_img;
extern lv_obj_t *charging_img;
extern bool low_battery;
extern bool is_charging;
extern lv_obj_t * bat_v_label;
extern lv_obj_t * bat_soc_label;  // 电量百分比标签

extern lv_obj_t * spo2_label;
extern lv_obj_t * bpm_label;
extern bool HrIsOn;
extern bool Spo2IsOn;

/******************************************************
 * GLOBAL PROTOTYPES
 *****************************************************/
//FOR TEST ONLY
void clean_up_and_start_calling(void);

void auto_dial_count_down_cb(lv_timer_t *timer);
void create_home_screens(void);
void switch_screen(void);
void goto_screen(screen_id_t idx);   //line
void ota_event_callback(OTA_UI_EVENT event, int progress);

void HandleButtonPress(lv_event_t *e);
void set_btn_id(lv_obj_t * btn, int btn_id);
void create_screen_weather(void);
void create_screen_weather_details(void);

void create_screen_power_off_confirm(void);

void create_screen_settings_spo2_bpm(void);

void create_screen_hr_start(void);
void create_screen_hr_measuring(void);
void create_screen_hr_result(void);
void create_screen_spo2_start(void);
void create_screen_spo2_measuring(void);
void create_screen_spo2_result(void);

void create_screen_device_info(void);
//void create_screen_device_info_scroll(void);
void create_screen_sliders(void);

void switch_to_next_health_info(void);
void switch_to_previous_health_info(void);

/*******************************************************************************
 * @fn          stop_battery_update_timer(void)
 *******************************************************************************
 * @brief       停止电量更新定时器
 * @details     删除电量更新定时器并将其指针设为NULL，防止内存泄漏
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        调用此函数后，电量更新定时器将停止运行
 * @warning     无
 * @par         示例
 * @code
 *              stop_battery_update_timer();
 * @endcode
 * @see         create_screen_sys_status
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void stop_battery_update_timer(void);
/*******************************************************************************
 * @fn          stop_imu_timer(void)
 *******************************************************************************
 * @brief       停止IMU定时器
 * @details     删除IMU数据更新定时器并将其指针设为NULL，防止内存泄漏
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        调用此函数后，IMU数据更新定时器将停止运行
 * @warning     无
 * @par         示例
 * @code
 *              stop_imu_timer();
 * @endcode
 * @see         start_imu_timer, create_screen_idle, create_screen_device_info_scroll
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void stop_imu_timer(void);
/*******************************************************************************
 * @fn          start_imu_timer(void)
 *******************************************************************************
 * @brief       启动IMU定时器
 * @details     创建并启动IMU数据更新定时器，每1秒更新一次六轴传感器数据
 *              如果定时器已存在，则先删除旧定时器再创建新定时器
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        定时器回调函数为imu_timer_cb，间隔为1000ms
 * @warning     无
 * @par         示例
 * @code
 *              start_imu_timer();
 * @endcode
 * @see         stop_imu_timer, imu_timer_cb
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void start_imu_timer(void);
void create_screen_health_data_scroll(void);
void create_screen_health_data_scroll_spo2(void);
void create_screen_entrance_data_report(void);
void create_screen_step_count(void);
void update_health_data_labels_spo2_wrapper(void);
void update_health_data_labels_wrapper(void);
void load_step_count(void);
void create_screen_cancel_memo_call(void);

void create_screen_charging(void);

void ui_start_charging(void);
void ui_stop_charging(void);

void create_screen_album_cover(void);



void load_next_memo_contact(void);
void load_next_call_contact(void);

static void load_next_photo(void);
void create_screen_new_photo(void);
void create_screen_triggering_emergency(void);
void create_screen_fall_simulation(void);
void create_screen_emergency_triggered(void);




void create_screen_home(void);
void create_screen_idle_home(void);
void create_home_screens(void);



extern uint8_t health_monitor_mode;  // PPG的几个模式，0: idle, 1: hr measurement, 2: spo2 measurement
const char* get_health_monitor_mode_desc(void);

void screen_slide_action(void);
void HandlePhyButtonPress(int btn_id);
void HandleSosPhyButtonPress(void);
void HandleSosPhyButtonRelease(void);
void ui_event_screen_swiping(lv_event_t * e);

void rtc_val_init(void);

void show_love(void);
void cancel_love(void);
void factory_reset(void);
void escape_factory_reset_screen(void);
void clear_uid_action(void);
void ui_update_leakage_data_labels(void);
void ui_update_grey_card_data_labels(void);
void factory_test_update_grey_card_ui(void);
void factory_test_update_leakage_ui(void);
void clean_screen_test_entrance(void);




#endif
