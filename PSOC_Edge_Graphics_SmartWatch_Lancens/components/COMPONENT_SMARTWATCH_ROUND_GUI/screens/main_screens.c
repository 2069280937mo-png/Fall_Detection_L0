
/********************************************************************************

How to port source code of LVGL functions?

1. Update folder assets and screens
2. Update folder ui_evnet.c
3. Add to cm55 Makefile: SEARCH+=../modules


*********************************************************************************/
/******************************************************************************
 * File Name:    main_screens.c
 * Description:  This file implements home-screen functions including
 *
 * Author:       Breeze Ji
 * Creation Date:    July 25, 2025
 * Latest Update:    May 28,2026
 * Current Version:  v1.0.1
 * Version History:
 *     v1.0.0 - 2025-07-25 - Breeze Ji - Initial version with basic functions
 *     v1.0.1 - 2025-11-21 - Breeze Ji - almost align with figma UI spec.
 * Notes:
 *
 * Copyright Information: (Optional)
 * Copyright (c) HIA Life.studio.Co., Ltd. All rights reserved.
 *****************************************************************************/

/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "main_screens.h"
#include "fall_screen.h"
#include "control_panel.h"
#include "settings.h"
#include "notify.h"
#include "health_activity.h"
#include "weather.h"
#include "ui.h"
#include "assets.h"
#include "main_screens.h"
#include "main_tables.h"
#include "lv_port_indev.h"
#include "smartwatch_app.h"
#include "main.h"
#include "rtos.h"
#include "app_state_manager.h"  // 包含application_states_t定义
// #include "wifi_interface.h"//测试wifi指标数据
#include "healthwatch_version.h"  // 包含固件版本信息
#include "lsm6ds3tr_adapter.h"  // 包含LSM6DS3TR传感器接口
#include "lv_port_disp.h"
#include "watchdog_control.h"   /* 统一看门狗控制接口 */
#include "log_control.h"
#include "core_data_exchange_types.h"  /* IPC消息类型 */
#include "ipc_communication_cm55.h"    /* IPC通信 */
#include "core_data_exchange_cm55.h"   /* IPC数据交换 */
#include "cy_ipc_pipe.h"               /* IPC管道 */
#include "wifi_ui.h"//wifi与UI交互接口层
#include "wifi_service.h"
/* SRAM 传感器数据读取模块 - 用于从CM33-NS读取PPG数据 */
#include "sensor_data_reader_cm55.h"
#include "sensor_data_shared.h"
/* 步数历史数据读取模块 - 用于显示当日历史步数 */
#include "step_history_reader_cm55.h"
#include "utc_time_shared.h"
#include "sram_layout.h"
#include "factory_test_shared.h"
#include "wifi_factory_reset.h"
/* 屏幕关闭倒计时定时器控制（用于OTA等场景） */
extern void screen_timeout_timer_stop(void);
extern void screen_timeout_timer_start(void);

void create_menu_screen(void);


/*********************
 *      DEFINES FOR DEBUG PRINTS
 *********************/

#define DEBUG_TOUCH_EVENTS 0  // Set to 1 to enable touch event prints, 0 to disable
#define DEBUG_SCREEN_NAVIGATION 0  // Set to 1 to enable screen navigation prints, 0 to disable
// 简洁的调试打印宏
#if DEBUG_TOUCH_EVENTS
#define TOUCH_PRINT(...) printf(__VA_ARGS__)
#else
#define TOUCH_PRINT(...)
#endif

#if DEBUG_SCREEN_NAVIGATION
#define NAV_PRINT(...) printf(__VA_ARGS__)
#else
#define NAV_PRINT(...)
#endif

#if defined(MTB_DISPLAY_CO5300)
#include "mtb_display_co5300.h"
#elif defined(W4P3INCH_DISP)
#include "mtb_disp_dsi_waveshare_4p3.h"
#endif
#if ENABLE_BQ25188_CHARGER
#include "bq25188.h"
#endif
#include "bq27426.h"  // 电量计驱动头文件

/* 包含健康历史数据头文件 (CM55 版本，从 SRAM 读取) */
//#include "pah831x_health_history_cm55.h"
/* 包含健康数据 Flash 读取接口 */
#include "health_data_reader_cm55.h"
#include <time.h>

int main_dsp(void);
/* 外部变量声明 */
extern volatile application_states_t active_state;  // 应用程序状态

/* 六轴传感器数据标签 */
extern lv_obj_t * accel_data_label;

/* 六轴传感器数据定时器 */
static lv_timer_t * imu_timer;
extern lv_timer_t * spo2_measuring_timer;
extern lv_timer_t * hr_measuring_timer;

extern int current_progress;

/*********************
 *      DEFINES
 *********************/
#define RESET_VALUE                       (0U)

#define TREND_ICON        9
#define WEATHER_ICON    1

#define     SET_TREND_ICON(trend_idx)             lv_img_set_src( lv_obj_get_child(home_screen, TREND_ICON), \
                                                                              trend_list[trend_idx]);

#define     SET_WEATHER_ICON(weather_idx)    lv_img_set_src( lv_obj_get_child(home_screen, WEATHER_ICON),\
                                                                              weather_icon_list[weather_idx]);

#define USE_PIC_SRC_FOR_BUTTON  //Use image src(c file) for button
//#define DEBUG_SCREEN_NAVIGATOR

#define USE_EVENT_SIMULATION  //for test only, will be removed
//#define DEMO_MODE   1  //
#define DEMO_MODE   2  //normal
#define DBG_MODE
#define USE_INDEPENDENT_TAB_FILE

#define ICON_HEALTH_DATA_X     24
#define ICON_HEALTH_DATA_Y     332

#define LABEL_HEALTH_DATA_X     80
#define LABEL_HEALTH_DATA_Y     332

#define LABEL_HEALTH_DATA_VAL_X     210
#define LABEL_HEALTH_DATA_VAL_Y     332

void power_enter_hibernate_mode(void);







/*
github url:  https://github.com/breeze428lv/SmartWatch
Update to github: 
  1. WIN+R   D:   CD D:\backup\LT-based
  2. Check status to see if local repository is updated, if not, try step 2:
     git status

  3. submit to local git repository:
     git add .
	 git commit -m "new version xxxx"
     OR
     git add mtb_shared/
     git add PSOC_Edge_Graphics_SmartWatch_Lancens/

     git commit -m "new version xxxx"
  
  4. Push to remote repository:
     git push


Get remote repository link:  git remote -v
*/
/**********************
 *      TYPEDEFS
 **********************/
#ifdef USE_EVENT_SIMULATION
typedef struct{
    int counter;
    int event;

} VirtualEvent;

typedef enum{
        EVT_CALL_IN,
        EVT_MSG_IN

} EventType;

VirtualEvent v_evt = {0, EVT_CALL_IN};


typedef enum{
        WEAK,
        MODERATE,
        STRONG

} SignalStrengthType;

typedef struct{
    int battery;
    SignalStrengthType WiFiStrength;
    SignalStrengthType BleStrength;
} StatusType;

char* strength_tab[3] = {
                                        "Weak",
                                        "Moderate",
                                        "Strong"
};

StatusType sys_status = {
        86,
        STRONG,
        WEAK
};

#endif // USE_EVENT_SIMULATION
/**********************
 *  STATIC PROTOTYPES
 **********************/


/**********************
 *  DECLARATIONS
 **********************/
LV_IMAGE_DECLARE(bkg01);
LV_IMAGE_DECLARE(pic1);
LV_IMAGE_DECLARE(pic6);

//System
LV_IMAGE_DECLARE(low_batt);

//Health trend
LV_IMAGE_DECLARE(trend_green);
LV_IMAGE_DECLARE(trend_red);

//Weather
LV_IMAGE_DECLARE(sunny);
LV_IMAGE_DECLARE(cloudy);
LV_IMAGE_DECLARE(rainy);
LV_IMAGE_DECLARE(snowy);
LV_IMAGE_DECLARE(umbrella);

//Memo
LV_IMAGE_DECLARE(memo);
LV_IMAGE_DECLARE(memo_blue);
LV_IMAGE_DECLARE(record_memo);
LV_IMAGE_DECLARE(call);
LV_IMAGE_DECLARE(icon_charging);
LV_IMAGE_DECLARE(bell);
LV_IMAGE_DECLARE(green_phone);
LV_IMAGE_DECLARE(msg);
LV_IMAGE_DECLARE(respond);
LV_IMAGE_DECLARE(btn_read);
LV_IMAGE_DECLARE(red_batt);
LV_IMAGE_DECLARE(bad_wifi);
LV_IMAGE_DECLARE(tick);
LV_IMAGE_DECLARE(done);
LV_IMAGE_DECLARE(white_ok);
LV_IMAGE_DECLARE(view);
LV_IMAGE_DECLARE(I_fell);
LV_IMAGE_DECLARE(not_fell);
LV_IMAGE_DECLARE(btn2hrs);
LV_IMAGE_DECLARE(btn5hrs);

LV_IMAGE_DECLARE(mid_rect_green_button);
LV_IMAGE_DECLARE(up_rect_green_button);
//LV_IMAGE_DECLARE(up_rect_blue_button);
LV_IMAGE_DECLARE(next_contact);
LV_IMAGE_DECLARE(btn_play_again);

LV_IMAGE_DECLARE(lightning);

LV_IMAGE_DECLARE(step);
LV_IMAGE_DECLARE(sleeping);

lv_obj_t* icon_health_data;
lv_obj_t* label_health_data;
lv_obj_t* label_health_data_val;


//Album
/*
LV_IMAGE_DECLARE(pic1);
LV_IMAGE_DECLARE(pic2);
LV_IMAGE_DECLARE(pic3);
LV_IMAGE_DECLARE(pic4);
LV_IMAGE_DECLARE(pic5);
LV_IMAGE_DECLARE(pic6);
LV_IMAGE_DECLARE(pic7);*/
LV_IMAGE_DECLARE(camera);

//LV_IMAGE_DECLARE(app);
LV_IMAGE_DECLARE(btn_qr_code);
LV_IMAGE_DECLARE(off);
LV_IMAGE_DECLARE(off_icon);
LV_IMAGE_DECLARE(mid_rect_red_button);

//FOR TEST ONLY
LV_IMAGE_DECLARE(fall);

LV_IMAGE_DECLARE(bat_sta);
LV_IMAGE_DECLARE(wifi_sta);
LV_IMAGE_DECLARE(ble_sta);
LV_IMAGE_DECLARE(bpm);
LV_IMAGE_DECLARE(bpm_red);
LV_IMAGE_DECLARE(spo2);
LV_IMAGE_DECLARE(spo2_blue);

LV_IMAGE_DECLARE(btn_green);
LV_IMAGE_DECLARE(bat_red);
LV_IMAGE_DECLARE(wifi_green);
LV_IMAGE_DECLARE(double_excl);
LV_IMAGE_DECLARE(bedtime);
LV_IMAGE_DECLARE(charging);
LV_IMAGE_DECLARE(love);


/**********************
 *   GLOBAL VARIABLES
 **********************/
lv_obj_t *idle_screen;
lv_obj_t *idle_home_screen;
lv_obj_t *home_screen;

lv_obj_t * the_label;

screen_id_t current_screen_id = -1;
lv_obj_t *screens[SCREEN_COUNT];

int clicked_btn_id;

extern lv_obj_t *fall_screen;

extern char ui_version[];


char * names[10] = {"Stephanie", "Michael","John", "Tommy", "Bob", "Amanda", "#", "#", "#", "#"};
int memo_contact_idx = 0;
int call_contact_idx = 0;
char current_contact[20];

lv_obj_t * btn_memo_contact;
lv_obj_t * btn_call_contact;
lv_obj_t * btn_contact_list[3];

lv_obj_t * current_photo;

lv_obj_t * label_time;
lv_obj_t * label_am_pm;
lv_obj_t * label_date;
lv_obj_t * label_day;

bool all_btn_frozen = false;

lv_obj_t *lo_bat_img;
lv_obj_t *charging_img;
lv_obj_t * img_love;
lv_obj_t * bat_v_label;
lv_obj_t * bat_soc_label;  // 电量百分比标签
bool low_battery = false;
bool is_charging = false;

bool factory_rest = false;

/**********************
 *  STATIC VARIABLES
 **********************/

static lv_obj_t *label_time2;

// 电量更新定时器
static lv_timer_t *battery_update_timer;

static const lv_img_dsc_t *trend_list[]  = {
    &trend_green,
    &trend_red,
};

static const lv_img_dsc_t *weather_icon_list[]  = {
    &sunny,
    &cloudy,
    &rainy,
    &snowy,
};
#if 1
static lv_img_dsc_t *album_pages[]  = {
   // &pic1,
    //&pic2,
   // &pic3
   &bkg01,
   &pic1,
   &pic1,
};
static lv_img_dsc_t *album_cover[3];

int album_pointer = 0;
#endif

//For test only
static uint8_t trend_cnt = 0;
static uint8_t weather_cnt = 0;
extern uint8_t test_seconds_count;

uint8_t current_spo2 = 95;  // 初始血氧值（95%是正常范围）
uint16_t current_bpm = 70;   // 初始心率值（70 BPM是正常范围）


lv_obj_t *spo2_label;
lv_obj_t *bpm_label;
static lv_obj_t * designer_label;

bool HrIsOn = false;
bool Spo2IsOn = false;
uint8_t health_monitor_mode = 0;  // PPG的几个模式，0: idle, 1: hr measurement, 2: spo2 measurement



// 获取健康监测模式的描述
const char* get_health_monitor_mode_desc(void) {
    switch(health_monitor_mode) {
        case 0:
            return "IDLE";
        case 1:
            return "HR Measurement";
        case 2:
            return "SpO2 Measurement";
        default:
            return "UNKNOWN";
    }
}


extern void set_ppg_mode_by_health_monitor_with_param(uint8_t mode);
static uint8_t fall_event = 0;  //

lv_obj_t * auto_dial_img;



// 存储当前页面和页面对象
static lv_obj_t *page0;
static lv_obj_t *page1;
static lv_obj_t *page2;
static lv_obj_t *page3;

//
extern  lv_obj_t *page_test;

static lv_obj_t * warn_label;
static lv_obj_t * warn_bg;
static lv_obj_t * warn_icon;


#define DBG_SCREEN_NUMBER 24

 void create_screen_idle(void);
 void create_screen_idle_home(void);
 void create_screen_home(void);

 void create_screen_album_cover(void);


 //============================================






char * get_txt_for_screen(int id)
 {

     if (id == 0)
     {
         char * result = "Halloween";
         return result;
     }
     else
     {
         char * result = "";
         return result;
     }
 }

 lv_obj_t * test_screen;
 lv_obj_t * create_btn(lv_obj_t * parent, int x, int y, ButtonBodyStyle btn_body_style_type,  ShadowStyle * shadow_group);
 void add_text( lv_obj_t * parent, char* text, int x, int y, const lv_font_t* font, lv_color_t color);


/*
  Get pointer of the screen from idx as screen id
  eg. get_screen(SCREEN_COUNT) returns the real screen pointer
*/
static lv_obj_t * get_screen(screen_id_t idx)
{
    if (idx < SCREEN_COUNT)
        return screens[idx];
}

/*
   Attach btn_id to button btn
   NOTICE: here the concept of 'button' is a
               generalized one and  can also include a screen
*/
void set_btn_id(lv_obj_t * btn, int btn_id)
{
    // Allocate memory for the data
    ButtonData *data = malloc(sizeof(ButtonData));
    data->btn_id = btn_id;

    // Bind data and btn together
    lv_obj_set_user_data(btn, data);

}

//FOR TEST ONLY
void change_weather(void)
{
        weather_cnt = (weather_cnt + 1) %  WEATHER_COUNT;
        SET_WEATHER_ICON(weather_cnt)
}


//FOR TEST ONLY
void clean_up_and_start_calling(void)
{
    del_auto_dial_timer();
    test_seconds_count = 3;
}

/**
 * @brief    Switch to a new screen
 * @param    data  data from old screen, must be deleted along with the screen itself
                   if the screen is a dynamic one
 * @param    target_screen_id  id of the new screen.  eg. HOME_SCREEN
 * @return   null
 * @note     
 */


void leave_and_goto_screen(ButtonData * data, screen_id_t target_screen_id)
{
        //Dynamic screen must be deleted before leaving
         if (scr_factory_tab[current_screen_id].is_static == 0)
         {
                printf("Breeze:                                     Screen %d is dynamic, deleting....\n", current_screen_id);
                if (data != NULL)
                {
                    free(data);  // Free Memory occupied by data
                    printf("Free Memory occupied by data for screen %d\n", current_screen_id);
                }
                lv_obj_del(screens[current_screen_id]);  //Delete current screen
                screens[current_screen_id] = NULL;       //Remove it form record
         }

        // Jump to next screen
        goto_screen(target_screen_id);
        NAV_PRINT("Breeze:                                               Switched to screen %d\n", current_screen_id);

}


/**
 * @brief    Switch to a new screen triggered by a physical button
 * @param    data  data from old screen, must be deleted along with the screen itself
                   if the screen is a dynamic one
 * @param    target_screen_id  id of the new screen.  eg. HOME_SCREEN
 * @return   null
 * @note     
 */

void leave_and_goto_screen_phy_btn(screen_id_t target_screen_id)
{
        //Dynamic screen must be deleted before leaving
         if (scr_factory_tab[current_screen_id].is_static == 0)
         {
                printf("Breeze:                             Screen %d is dynamic, deleting....\n", current_screen_id);
               
                lv_obj_del(screens[current_screen_id]);  //Delete current screen
                screens[current_screen_id] = NULL;       //Remove it form record
         }

        // Jump to next screen
        goto_screen(target_screen_id);
        NAV_PRINT("Breeze:                                      Switched to screen %d\n", current_screen_id);

}


static bool handle_phy_btn_for_special_cases(screen_id_t scr, int btn)
{
	#if 0
    /* if ota is not started yet, phy-btn1 brings the screen back to the previous one */
    if ((scr == SCREEN_FIRMWARE_UPDATE) && (btn == EXTERNAL_PHY_BUTTON_1) && (!ota_started))
    {
        leave_and_goto_screen_phy_btn(SCREEN_SETTINGS);
        return true;   
    }
    #endif
    
    return false;

}

/*******************************************************************************
 * @fn          HandlePhyButtonPress(int btn_id)
 *******************************************************************************
 * @brief       处理物理按钮按下事件
 * @details     根据当前屏幕和按钮ID执行相应的动作和屏幕跳转
 *              - 在HIGH_PERFORMANCE_STATE状态下会关闭PPG测量
 *              - 查找buttonActions表中定义的动作和目标屏幕
 *              - 执行关联的动作函数并跳转到目标屏幕
 * @param[in]   btn_id  按钮ID
 * @param[out]  none
 * @return      none
 * @note        该函数用于处理物理按钮（如SW1、SW2）的按下事件
 * @warning     在HIGH_PERFORMANCE_STATE状态下会停止PPG测量
 * @par         示例
 * @code
 *              HandlePhyButtonPress(EXTERNAL_PHY_BUTTON_1);
 * @endcode
 * @see         buttonActions, leave_and_goto_screen_phy_btn
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void HandlePhyButtonPress(int btn_id)
{
    // 在HIGH_PERFORMANCE_STATE状态下，关闭PPG
    set_ppg_mode_by_health_monitor_with_param(0);

    if (handle_phy_btn_for_special_cases(current_screen_id, btn_id))
        return;

	ButtonAction action = buttonActions[current_screen_id][btn_id];
    printf("Breeze:                                       button %d has been pressed\n", btn_id);
    //Action needed
    if (action.action != NULL) {
        action.action();  // 传递参数
    }
    

    //Jump to next screen
    if (action.targetScreen != current_screen_id)
    {
        leave_and_goto_screen_phy_btn(action.targetScreen);
    }
}


void HandleSosPhyButtonPress(void)
{
	printf("SOS button triggered!/n");

	printf("sw2 long pressed, make an SOS call right away!\n");
	all_btn_frozen = true;
	
	rest_inactive_timer();
	if (SCREEN_TRIGGERING_EMERGENCY != current_screen_id)
    {
		start_emergency_trigger_timer();
        leave_and_goto_screen_phy_btn(SCREEN_TRIGGERING_EMERGENCY);
    }
	
}


void HandleButtonPress(lv_event_t *e) {
    // 在HIGH_PERFORMANCE_STATE状态下，关闭PPG
    // if (active_state == HIGH_PERFORMANCE_STATE) {
    //     set_ppg_mode_by_health_monitor_with_param(0);
    //     printf("[BUTTON] PPG task stopped in HIGH_PERFORMANCE_STATE\n\r");
    // }
	printf("Breeze:                                      button has been pressed\n");
	if (all_btn_frozen) return;
	if ( screen_wkp_evt == 1)
	{
		screen_wkp_evt = 0;
	}
	else
	{
	    lv_obj_t *btn = lv_event_get_target(e);  // 获取触发事件的按钮
	    ButtonData *data = lv_obj_get_user_data(btn);  // 获取关联的数据
	    ButtonAction action = buttonActions[current_screen_id][data->btn_id];
	    printf("Breeze:                                      button %d has been pressed\n", data->btn_id);
	    // 检查是否是在心率或血氧测量相关屏幕点击了按钮
	    if (current_screen_id == SCREEN_HR_RESULT || current_screen_id == SCREEN_HR_MEASURING || current_screen_id == SCREEN_HR_START ||
	        current_screen_id == SCREEN_SPO2_RESULT || current_screen_id == SCREEN_SPO2_MEASURING || current_screen_id == SCREEN_SPO2_START) {
	        // 检查按钮是否是SCREEN_BUTTON_1 (Finish按钮)
	        if (data->btn_id == SCREEN_BUTTON_1) {
	            // 如果是点击Finish按钮，停止定时器并停止PPG，无论跳转到哪个界面
	            extern TimerHandle_t input_inactivity_timer;
	            if (input_inactivity_timer != NULL) {
	                xTimerStart(input_inactivity_timer, RESET_VALUE);
	                printf("HandleButtonPress Health Measurement: Re-enabled automatic deep sleep timer\n");
	            }
	            // 重置健康监测模式为idle并停止PPG模式
                set_ppg_mode_by_health_monitor_with_param(0);
	            printf("HandleButtonPress Health Measurement: Stopped PPG measurement\n");
	        }
	    }

	    //Action needed
	    if (action.action != NULL) {
	        action.action();  // 传递参数
	    }
	
	    //Jump to next screen
	   if (action.targetScreen != current_screen_id)
	   {
	       /*
	         //Dynamic screen must be deleted before leaving
	         if (scr_factory_tab[current_screen_id].is_static == 0)
	         {
	                printf("Breeze: Screen %d is dynamic, deleting....\n", current_screen_id);
	                if (data != NULL)
	                {
	                    free(data);  // 释放 user_data 结构体本身
	                    printf("Free Memory occupied by data for screen %d\n", current_screen_id);
	                }
	                lv_obj_del(screens[current_screen_id]);
	                screens[current_screen_id] = NULL;
	         }
	
	        // Jump to next screen
	        goto_screen(action.targetScreen);
	        printf("Breeze: Switched to screen %d\n", current_screen_id);
	        */
	        leave_and_goto_screen(data, action.targetScreen);
	    }
	}

}

int is_btn_in_screen(ButtonType btn, screen_id_t screen_id) {
	int size = sizeof(buttonActions[screen_id]) / sizeof(buttonActions[screen_id][0]);
    for (int i = 0; i < size; i++) {
        if (buttonActions[screen_id][i].button == btn) {
            return 1;  // 存在
        }
    }
    return 0;  // 不存在
}


#if 1
void ui_event_screen_swiping(lv_event_t * e)
{
/*
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_GESTURE &&  lv_indev_get_gesture_dir(lv_indev_active()) == LV_DIR_LEFT) {
        lv_indev_wait_release(lv_indev_active());
		TOUCH_PRINT("LEFT SLIDING FOUND\n");
		goto_screen(SCREEN_3_5_1);
		//goto_screen()
        //_ui_screen_change(&ui_MusicScreen, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_MusicScreen_screen_init);
    }  15/1/2
*/

	lv_event_code_t event_code = lv_event_get_code(e);
	lv_dir_t swip_dir = lv_indev_get_gesture_dir(lv_indev_active());
	printf("screen swiped! event_code:%d     swip_dir:%d\n", event_code, swip_dir);



	if(event_code == LV_EVENT_GESTURE &&\
	  			((swip_dir == LV_DIR_LEFT) || (swip_dir == LV_DIR_RIGHT)))
	{
	    lv_indev_wait_release(lv_indev_active());
		TOUCH_PRINT("LEFT SLIDING FOUND\n");
		

		
		ButtonType btn = (swip_dir == LV_DIR_LEFT)?SCREEN_SLIDE_LEFT:SCREEN_SLIDE_RIGHT;

		if (!is_btn_in_screen(btn, current_screen_id)) return;

		ButtonAction action = buttonActions[current_screen_id][btn];
		// ButtonAction action = buttonActions[current_screen_id][data->btn_id];
		TOUCH_PRINT("----->>>>interrupt No. %d\n", tp_int_counter);
		if (is_no_response_touch)
	    {
			TOUCH_PRINT("screen cliked, no response\n");
	    }
		else
		{
			if (screen_wkp_evt == 1)
			{
				screen_wkp_evt = 0;
			}
			else
			{
				tp_int_counter = 0;
				TOUCH_PRINT("screen cliked, handle event\n");
			    //Execute Callback
			    if (action.action != NULL) {
			        action.action();
			    }
				
				if (action.targetScreen == SCREEN_NULL) return;
			    // Jump to next screen
			    if (action.targetScreen != current_screen_id){
			        goto_screen(action.targetScreen);
			        NAV_PRINT("Breeze:                                       Switched to screen%d\n ", action.targetScreen);
			    }
			}
		}
	}


}

#endif
typedef struct {
   // lv_obj_t *label;
    int counter;
} TimerData;

 // 将void*类型的user_data转换为具体结构体指针
void timer_callback(lv_timer_t *timer) {
    // 将void*类型的user_data转换为具体结构体指针
    TimerData *data = (TimerData *)lv_timer_get_user_data(timer);
    
    // 使用数据更新界面
    data->counter++;
    printf("Count: %d\n", data->counter);
    
    // 示例：条件满足时删除定时器并释放内存
    if (data->counter >= 5) {
        lv_timer_del(timer);
        free(data);  // 释放动态分配的user_data内存
		all_btn_frozen = false;
		printf("******************************all buttons unlocked\n", data->counter);
    }
}

void start_btn_unfreeze(void){
   // 创建定时器并传递user_data
	TimerData *data = malloc(sizeof(TimerData));  // 动态分配内存
	data->counter = 0;
	//data->label = lv_label_create(lv_scr_act());
	
	lv_timer_t *timer = lv_timer_create(
	    timer_callback,   // 回调函数
	    10,             // 执行周期（毫秒）
	    data              // 传递user_data指针
	);
}


void HandleSosPhyButtonRelease(void)
{
	start_btn_unfreeze();
	
	rest_inactive_timer();
	if (SCREEN_TRIGGERING_EMERGENCY != current_screen_id)
    {
		start_emergency_trigger_timer();
        leave_and_goto_screen_phy_btn(SCREEN_TRIGGERING_EMERGENCY);
    }
	
}

//
void HandleSosBtnLongPressRelease(lv_event_t *e) {
    /*After release, there will be a waiting time buffer 
     before the next effective btn click is accepted: use an one-shot timer*/
	printf("-----------------------------Released from long press\n");
	start_btn_unfreeze();
	
}

void HandleSosBtnLongPress(lv_event_t *e) {

	printf("screen long pressed, make an SOS call right away!\n");
	all_btn_frozen = true;
	//start_call_sos();
	goto_screen(SCREEN_TRIGGERING_EMERGENCY);
}

void HandleScreenLongPress(lv_event_t *e) {

	printf("screen long pressed, make an SOS call right away!\n");
	//all_btn_frozen = true;
	start_emergency_trigger_timer();
	goto_screen(SCREEN_TRIGGERING_EMERGENCY);
}

void HandleScreenClick(lv_event_t *e) {
    // lv_obj_t *btn = lv_event_get_target(e);  // 获取触发事件的按钮
    // ButtonData *data = lv_obj_get_user_data(btn);  // 获取关联的数据
    //Read action data: callback and target screen
    ButtonAction action = buttonActions[current_screen_id][SCREEN_CLICK];
    // ButtonAction action = buttonActions[current_screen_id][data->btn_id];
   TOUCH_PRINT("----->>>>interrupt No. %d\n", tp_int_counter);
   if (is_no_response_touch)
   {
		TOUCH_PRINT("screen cliked, no response\n");
   }
	else
	{
		if ( screen_wkp_evt == 1)
		{
			screen_wkp_evt = 0;
		}
		else
		{
			tp_int_counter = 0;
			TOUCH_PRINT("screen cliked, handle event\n");
		    //Execute Callback
		    if (action.action != NULL) {
		        action.action();
		    }
		
		    // Jump to next screen
		   if (action.targetScreen != current_screen_id){
		        goto_screen(action.targetScreen);
		       NAV_PRINT("Breeze:                                       Switched to screen%d\n ", action.targetScreen);
		    }
		}
	}
}

lv_obj_t * get_nth_child(lv_obj_t * parent, int n) {
    lv_obj_t * child = NULL;
    for (int i = 0; i <= n; i++) {
        child = lv_obj_get_child(parent, ' ');
        if (child == NULL) break; // 超出子对象数量
    }
    return child; // 返回第 n 个子对象（从 0 开始），失败返回
}

void load_next_call_contact(void)
{
    call_contact_idx++;
    if (names[call_contact_idx][0] == '#')
    {
        call_contact_idx = 0;
    }
    printf("current call contact: %s", names[call_contact_idx]);

    lv_label_set_text(btn_contact_list[CALL_CONTACT_IDX_IN_TYPE4], names[call_contact_idx]);
}

void load_next_memo_contact(void)
{
    memo_contact_idx++;
    if (names[memo_contact_idx][0] == '#')
    {
        memo_contact_idx = 0;
    }
    printf("current contact: %s", names[memo_contact_idx]);

    lv_label_set_text(btn_contact_list[MEMO_CONTACT_IDX_IN_TYPE4], names[memo_contact_idx]);
}


 void screen_data_preload(int id)
 {
     if (id == 0)
     {
        char * caller = "Michael";
        sprintf(txt00, "Call from \n %s", caller);
     }
    else if (id == SCREEN_3_2_2_A)
     {
          sprintf(txt_3_2_2_a,  "Calling\n %s", names[call_contact_idx]);
     }
     else if (id == SCREEN_3_1_A)
     {
          sprintf(txt_3_1_a, "Record\n Voice Memo\n for %s", current_contact);
     }
    else if (id == SCREEN_3_1_1)
     {
          //sprintf(txt_3_1_1, "%s", current_contact);
          sprintf(txt_3_1_1, "%s", names[memo_contact_idx]);

     }
    else if (id == SCREEN_3_2_1_A)
     {
         sprintf(txt_3_2_1_a, "%s", names[memo_contact_idx]);
     }
 }

int get_data_idx_for_screen(int id)
{
    if (id <  SCREEN_2_5)                //type1
        return id - SCREEN_3_1_A;
    else if (id < SCREEN_3_1_B)      //type2
        return id - SCREEN_2_5;
    else if (id < SCREEN_3_2_1_A)  //type3
        return id -SCREEN_3_1_B;
    else if (id < SCREEN_3_5_1)      //type4
        return id - SCREEN_3_2_1_A;
    else if (id < SCREEN_3_3_3_A)      //type5
        return id - SCREEN_3_5_1;
    else
        return id - SCREEN_3_3_3_A;  //type6
}

 bool is_black_text(int id)
 {
    return (id == SCREEN_3_1_2) || (id == SCREEN_4_2) || (id == SCREEN_4_3_1)\
         ||(id == SCREEN_4_4_1) || (id == SCREEN_4_4_2) || (id == SCREEN_4_4_3)\
          ||(id == SCREEN_4_7_1) || (id == SCREEN_4_9_A) || (id == SCREEN_4_9_B)\
           ||(id == SCREEN_4_9_C) || (id == SCREEN_4_9_D)\
          ||(id == SCREEN_4_6_B) || (id == SCREEN_4_8_A);
 }

 void register_as_sos_trigger(lv_obj_t * obj, bool is_btn)
 {
	if (is_btn) // 
	{
		lv_obj_add_event_cb(obj,  HandleSosBtnLongPress, LV_EVENT_LONG_PRESSED, NULL);
		lv_obj_add_event_cb(obj,  HandleSosBtnLongPressRelease, LV_EVENT_RELEASED, NULL);
	}
	else //screen
	{
		//Add long-press event for the whole screen brz 2025-11-20
    	lv_obj_add_event_cb(obj,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);
	}
 }

 /*
    UXUI URL:
       https://www.figma.com/design/wHxzp1BVqI5AOdK6l6GJyo/%E2%9C%85-RFD--Health-Watch?node-id=309-350&p=f&t=UNXWFgOFZ4fTlWnk-0
   
    Screen number list for type1
		3_1_a
		3_2_a
		3_2_2_a
		3_1_2
		3_1_4
		4_1_1
		4_2
		4_3_1
		4_3_2
		4_4_1
		4_4_2
		4_4_3
		4_5
		4_6
		4_7_1
		5_1

 */
 void create_screen_type1(int id)
 {
     screen_data_preload(id);
     ScrLayOutType1 scr_layout = screen_data_frames_1[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;
    
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    if (scr_layout.top_icon_data.pic_src != NULL)
    {
	    lv_obj_t * icon = lv_img_create(this_screen); //1
	    
	    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
	    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);
	}
    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


    lv_label_set_text(label, scr_layout.mid_text_data.text); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, scr_layout.mid_text_data.x, scr_layout.mid_text_data.y);

    //Button
    #ifdef USE_PIC_SRC_FOR_BUTTON

    //Create a button
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // Set image source for btn
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //Button Size
    lv_obj_set_size(btn, SCREEN_TYPE1_BUTTON_SIZE); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    //Button text
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);
	printf("lv_label_set_text(%s)\n", scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    if (is_black_text(id))
    
        lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x000000), 0);
    else
         lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE1_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	
	//Add long-press even for btn, brz 2025-11-20
    lv_obj_add_event_cb(btn,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);

    

	//Add long-press even for the whole screen brz 2025-11-20
    lv_obj_add_event_cb(this_screen,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    #endif // USE_PIC_SRC_FOR_BUTTON

    // For debug only
    test_screen = this_screen;
 }




/*
	Screen number list for type2
		2_5
		3_5_2
		3_5_3

*/
 void create_screen_type2(int id)
 {
    screen_data_preload(id);
    ScrLayOutType2 scr_layout = screen_data_frames_2[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); 
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, scr_layout.top_text_data.text); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, scr_layout.top_text_data.x, scr_layout.top_text_data.y);
    

    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 147); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, scr_layout.mid_btn_data.x, scr_layout.mid_btn_data.y);
    lv_obj_t * btn_txt1 = lv_label_create(btn1);
    lv_label_set_text(btn_txt1, scr_layout.mid_btn_data.text);
    lv_obj_set_style_text_align(btn_txt1, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt1, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt1, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt1);

    // Add button 2
    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    
    lv_obj_t * btn_txt = lv_label_create(btn2);
    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE2_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);
    //Bind SCREEN_TYPE2_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    //Add click even for the whole screen
   // lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);


    test_screen = this_screen;
 }



/*
	Screen number list for type3

	3_1_b
	3_2_b
	3_1_3_a
	4_3_3

*/

 void create_screen_type3(int id)
 {
     screen_data_preload(id);
     ScrLayOutType3 scr_layout = screen_data_frames_3[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);



    //Button

    // Add button


    // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, scr_layout.btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 319, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.btn_data.x, scr_layout.btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

	register_as_sos_trigger(btn, true);
	register_as_sos_trigger(this_screen, false);

    test_screen = this_screen;
 }

void save_btn_txt_pointer(int id, lv_obj_t * btn_txt)
{
    int offset = id - START_SCREEN_OF_TYPE4;
    btn_contact_list[offset] = btn_txt;

}


 void create_screen_type4(int id)
 {
     screen_data_preload(id);
     ScrLayOutType4 scr_layout = screen_data_frames_4[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);



    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, scr_layout.mid_btn_data.x, scr_layout.mid_btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, scr_layout.mid_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    save_btn_txt_pointer(id, btn_txt);



    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    //Button text
    lv_obj_t * btn2_txt = lv_label_create(btn2);
    lv_label_set_text(btn2_txt, scr_layout.bottom_btn_data.text);
	//printf("lv_label_set_text(%s)\n", scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn2_txt, LV_TEXT_ALIGN_CENTER, 0);
    if (is_black_text(id))
        lv_obj_set_style_text_color(btn2_txt, lv_color_hex(0x000000), 0);
    else
         lv_obj_set_style_text_color(btn2_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn2_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn2_txt);


    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    test_screen = this_screen;
 }



 void create_screen_type5(int id)
 {
     screen_data_preload(id);
     ScrLayOutType5 scr_layout = screen_data_frames_5[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);



    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, scr_layout.mid_btn_data.x, scr_layout.mid_btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, scr_layout.mid_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    test_screen = this_screen;
 }


 void create_screen_type6(int id)
 {
     screen_data_preload(id);
     ScrLayOutType6 scr_layout = screen_data_frames_6[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


    lv_label_set_text(label, scr_layout.mid_text_data.text); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, scr_layout.mid_text_data.x, scr_layout.mid_text_data.y);

    //Button
    #ifdef USE_PIC_SRC_FOR_BUTTON

    //Create a button
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // Set image source for btn
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //Button Size
    lv_obj_set_size(btn, SCREEN_TYPE1_BUTTON_SIZE); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE1_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);


    #else

    #endif // USE_PIC_SRC_FOR_BUTTON

    // For debug only
    test_screen = this_screen;
 }

 void create_a_screen(int id)
 {
     if (id < 6)
     {
         ScreenCreators[id]();
     }

     else if (id < SCREEN_3_1_A)
     {

     }
    else if (id < SCREEN_2_5)
        create_screen_type1(id);
    else if (id < SCREEN_3_1_B)
        create_screen_type2(id);
    else if (id < SCREEN_3_2_1_A)
        create_screen_type3(id);
    else if (id < SCREEN_3_5_1)
        create_screen_type4(id);
    else  if (id < SCREEN_3_3_3_A)
        create_screen_type5(id);
    else
        create_screen_type6(id);
 }

 /**********************
 *  STATIC FUNCTIONS
 **********************/


// FOR DEBUG ONLY: create random numbers (90~99)
static uint8_t generate_random_spo2(uint8_t base) {
    int delta = rand() % 7 - 3; // 生成 -3 到 +3 的随机偏移
    int new_val = base + delta;
    return (new_val < 90) ? 90 : (new_val > 99) ? 99 : (uint8_t)new_val; // 限制在 90~99%
}

// FOR DEBUG ONLY: create random numbers (50~120)
static uint16_t generate_random_bpm(uint16_t base) {
    int delta = rand() % 5 - 2; // 生成 -2 到 +2 的随机偏移
    int new_val = base + delta;
    return (new_val < 50) ? 50 : (new_val > 120) ? 120 : (uint16_t)new_val; // 限制在 50~120 BPM
}


 static void update_time_event_home_screen_cb(lv_timer_t *timer) {

    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    if (sensor_data_get_ppg(&ppg_data)) {
        /* 更新全局变量用于显示 */
        if (ppg_data.spo2_value > 0) {
            current_spo2 = ppg_data.spo2_value;
        }
        if (ppg_data.hr_value > 0) {
            current_bpm = ppg_data.hr_value;
        }
    }

    // Refresh labels
    char spo2_text[20];
    char bpm_text[30];
    snprintf(spo2_text, sizeof(spo2_text), "SpO2: %d%%", current_spo2);
    snprintf(bpm_text, sizeof(bpm_text), "Heart Rate: %d BPM", current_bpm);

    lv_label_set_text(spo2_label, spo2_text);
    lv_label_set_text(bpm_label, bpm_text);

    // Adjust color according to the value of real time data
    if (current_spo2 < 88) {
        lv_obj_set_style_text_color(spo2_label, lv_palette_main(LV_PALETTE_YELLOW), 0);
        fall_event = 1;
    } else {
        lv_obj_set_style_text_color(spo2_label, lv_palette_main(LV_PALETTE_BLUE), 0);
        if (current_spo2 > 94)
        {
            fall_event = 0;
        }
    }

    if (current_bpm > 100) {
        lv_obj_set_style_text_color(bpm_label, lv_palette_main(LV_PALETTE_RED), 0);

    }
    else {
        lv_obj_set_style_text_color(bpm_label, lv_palette_main(LV_PALETTE_GREEN), 0);
    }

}





static void btn_event_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e); // 获取触发事件的按钮

    if (btn == lv_obj_get_child(home_screen, 8)) { // 如果点击的是 Page1 的按钮

        weather_cnt = (weather_cnt + 1) %  WEATHER_COUNT;
        SET_WEATHER_ICON(weather_cnt)

    }

}


/*******************************************************************************
 * @fn          goto_screen(screen_id_t idx)
 *******************************************************************************
 * @brief       切换到指定屏幕
 * @details     切换到指定的屏幕ID，并处理相关定时器的启停
 *              - 当离开使用IMU定时器的屏幕（SCREEN_IDLE或SCREEN_DEVICE_INFO_SCROLL）时，停止IMU定时器
 *              - 当进入使用IMU定时器的屏幕（SCREEN_IDLE或SCREEN_DEVICE_INFO_SCROLL）时，启动IMU定时器
 *              - 当离开系统状态屏幕（SCREEN_SYS_STATUS）时，可选择停止电池更新定时器
 * @param[in]   idx  目标屏幕ID
 * @param[out]  none
 * @return      none
 * @note        该函数会自动管理IMU定时器和电池更新定时器的生命周期
 * @warning     无
 * @par         示例
 * @code
 *              goto_screen(SCREEN_IDLE);
 * @endcode
 * @see         start_imu_timer, stop_imu_timer, stop_battery_update_timer
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void goto_screen(screen_id_t idx)
{
    //printf("DEBUG: goto_screen - current_screen_id=%d, idx=%d\n", current_screen_id, idx);

    // 在切换屏幕前，如果当前屏幕是idle屏幕或设备信息滚动屏幕且即将切换到非这些屏幕，则停止IMU定时器
    if ((current_screen_id == SCREEN_IDLE || current_screen_id == SCREEN_DEVICE_INFO_SCROLL) &&
        idx != SCREEN_IDLE && idx != SCREEN_DEVICE_INFO_SCROLL) {
        //printf("DEBUG: Leaving screen with IMU timer, stopping IMU timer\n");
        stop_imu_timer();  // 停止IMU定时器
    }

    // 如果目标屏幕是系统状态屏幕且当前不是系统状态屏幕，停止电池更新定时器（如果存在其他屏幕需要这样做）
    if (current_screen_id == SCREEN_SYS_STATUS && idx != SCREEN_SYS_STATUS) {
        // 如果需要在离开系统状态屏幕时停止电池更新定时器，可以取消下面的注释
        // stop_battery_update_timer();
    }

        // 如果目标屏幕是idle屏幕或设备信息滚动屏幕且当前不是这些屏幕，则启动IMU定时器
    if ((idx == SCREEN_IDLE || idx == SCREEN_DEVICE_INFO_SCROLL) &&
        current_screen_id != SCREEN_IDLE && current_screen_id != SCREEN_DEVICE_INFO_SCROLL) {
        //printf("DEBUG: Entering screen with IMU timer, starting IMU timer\n");
        start_imu_timer();
    } else {
        //printf("DEBUG: Condition not met - idx=%d, current_screen_id=%d\n", idx, current_screen_id);
    }

    if (scr_factory_tab[idx].is_static == 0)
    {
        if (screens[idx] == NULL)  //screen does not exist
        {
           printf("Create screen %d\n", idx);
           create_a_screen(idx);
        }
    }

    lv_scr_load(get_screen(idx));
    NAV_PRINT("lv_scr_load... Done\n");
    current_screen_id = idx;
}

// URL for git
static void url_event_cb(lv_event_t * e) {
 
}

void create_test_screen(void)
{
    //create_screen_type_1(SCREEN_TEST, &snowy, "  Record\nVocie Memo\n   for...");
}

void add_text( lv_obj_t * parent, char* text, int x, int y, const lv_font_t* font, lv_color_t color)
{
    lv_obj_t * btn_txt = lv_label_create(parent);
    lv_label_set_text(btn_txt, text);
    lv_obj_set_style_text_color(btn_txt, color, 0);
    lv_obj_set_style_text_font(btn_txt, font, 0); // 使用大字体
    //lv_obj_center(btn_txt);
    lv_obj_align(btn_txt, LV_ALIGN_CENTER, x, y);
}

#ifdef USE_EVENT_SIMULATION
static void virtual_event_cb(lv_event_t * e)
{
    v_evt.counter = 3;
}
#endif // USE_EVENT_SIMULATOR
/*************************wifi指标测试开始***************************/
extern lv_obj_t * accel_data_label;
extern lv_obj_t * status_text_label;
extern lv_obj_t * rssi_text_label;
extern lv_obj_t * per_text_label;
extern lv_obj_t * band_text_label;
extern lv_obj_t * wifi_status_label;
extern lv_obj_t * wifi_rssi_label;
extern lv_obj_t * wifi_per_label;
extern lv_obj_t * wifi_band_label;
extern lv_obj_t * wifi_img;
extern lv_obj_t * wifi_mac_text_label;
extern lv_obj_t * mqtt_status_text_label;
extern lv_obj_t * bt_mac_text_label;
extern lv_obj_t * bt_status_text_label;



/*************************wifi指标测试结束***************************/

static void wifi_timer_home(lv_timer_t *timer) {
    bool is_connected = hia_interface_get_network_is_connected();
    int16_t rssi = 0;
    float per = 0.0f;
    uint8_t band = 0;
    hia_interface_get_wifi_signal_strength(&rssi);
    hia_interface_get_wifi_packet_error_rate(&per);
    hia_interface_get_wifi_band(&band);
    char status_text[32];
    char rssi_text[32];
    char per_text[32];
    char band_text[32];
    snprintf(status_text, sizeof(status_text), "Wifi Status: %s", is_connected ? "Connected" : "Disconnected");
    snprintf(rssi_text, sizeof(rssi_text), "RSSI: %d dBm", rssi);
    snprintf(per_text, sizeof(per_text), "PER: %.2f%%", per);
    snprintf(band_text, sizeof(band_text), "Band: %s", band == 1 ? "2.4G" : (band == 2 ? "5G" : "--"));
    lv_label_set_text(wifi_status_label, status_text);
    lv_label_set_text(wifi_rssi_label, rssi_text);
    lv_label_set_text(wifi_per_label, per_text);
    lv_label_set_text(wifi_band_label, band_text);
}

/*******************************************************************************
 * @fn          imu_timer_cb(lv_timer_t *timer)
 *******************************************************************************
 * @brief       六轴传感器数据定时器回调函数
 * @details     每秒更新一次加速度计和陀螺仪数据，并在界面上显示
 *              读取LSM6DS3TR传感器的原始数据并格式化显示
 * @param[in]   timer  LVGL定时器指针
 * @param[out]  none
 * @return      none
 * @note        该函数每1000ms被调用一次，用于更新传感器数据显示
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(imu_timer_cb, 1000, NULL);
 * @endcode
 * @see         start_imu_timer, stop_imu_timer
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void imu_timer_cb(lv_timer_t *timer) {
    // 读取六轴传感器数据
    int16_t acc[3] = {0};   /* 加速度计数据 [x, y, z] */
    //int16_t gyro[3] = {0};  /* 陀螺仪数据 [x, y, z] */
    //int16_t temp = 0;       /* 温度数据 */
    #if ENABLE_LSM6DS3TR_READ_DATA_IN_MAINSCREAN//开关在main.h
    // 调用LSM6DS3TR读取函数
    uint8_t result = lsm6ds3tr_c_hia_read_raw(acc);
    #endif
    // 更新加速度计数据显示
    char accel_text[64];
    snprintf(accel_text, sizeof(accel_text), "Acc: X=%d, Y=%d, Z=%d", acc[0], acc[1], acc[2]);
    lv_label_set_text(accel_data_label, accel_text);

    // 更新陀螺仪数据显示
    // char gyro_text[64];
    // snprintf(gyro_text, sizeof(gyro_text), "Gyr: X=%d, Y=%d, Z=%d", gyro[0], gyro[1], gyro[2]);
    // lv_label_set_text(gyro_data_label, gyro_text);

    // 打印到串口（可选）
    //printf("[LSM6DS3TR]:imu_timer_cb_%s\r\n", accel_text);
    //printf("[LSM6DS3TR]:imu_timer_cb_%s\r\n", gyro_text);
}

void create_screen_idle(void) {

    idle_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_IDLE] = idle_screen;

    lv_obj_set_style_bg_color(idle_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(idle_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Firmware Version
    lv_obj_t * firmware_version_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(firmware_version_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(firmware_version_label, lv_color_white(), 0);
    char firmware_version_str[80];
    snprintf(firmware_version_str, sizeof(firmware_version_str), "FW: %s", get_version());
    lv_label_set_text(firmware_version_label, firmware_version_str);
    lv_obj_align(firmware_version_label, LV_ALIGN_CENTER, 0, -170);

    //Build Time
    lv_obj_t * build_time_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(build_time_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(build_time_label, lv_color_white(), 0);
    char build_time_str[80];
    snprintf(build_time_str, sizeof(build_time_str), "Build: %s %s", __DATE__, __TIME__);
    lv_label_set_text(build_time_label, build_time_str);
    lv_obj_align(build_time_label, LV_ALIGN_CENTER, 0, -150);

    //Version
    lv_obj_t * version_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(version_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(version_label, lv_color_white(), 0);
    lv_label_set_text(version_label, ui_version);
    lv_obj_align(version_label, LV_ALIGN_CENTER, 0, -130);

    //Accelerometer Data
    accel_data_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(accel_data_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(accel_data_label, lv_color_white(), 0);
    lv_label_set_text(accel_data_label, "Acc: X=0, Y=0, Z=0");
    lv_obj_align(accel_data_label, LV_ALIGN_CENTER, 0, -110);

    //Gyroscope Data
    // gyro_data_label = lv_label_create(idle_screen);
    // lv_obj_set_style_text_font(gyro_data_label, &lv_font_montserrat_18, 0);
    // lv_obj_set_style_text_color(gyro_data_label, lv_color_white(), 0);
    // lv_label_set_text(gyro_data_label, "Gyr: X=0, Y=0, Z=0");
    // lv_obj_align(gyro_data_label, LV_ALIGN_CENTER, 0, -90);


/*************************wifi指标测试开始***************************/
    // wifi数据定时更新数据
    bool is_connected = hia_interface_get_network_is_connected();
    int16_t rssi = 0;
    float per = 0.0f;
    hia_interface_get_wifi_signal_strength(&rssi);
    hia_interface_get_wifi_packet_error_rate(&per);

    char status_text[32];
    char rssi_text[32];
    char per_text[32];
    
    snprintf(status_text, sizeof(status_text), "Wifi Status: %s", is_connected ? "Connected" : "Disconnected");
    snprintf(rssi_text, sizeof(rssi_text), "RSSI: %d dBm", rssi);
    snprintf(per_text, sizeof(per_text), "PER: %.2f%%", per);
    printf("%s, %s, %s\n", status_text, rssi_text, per_text);
    
    //Version
    status_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(status_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(status_text_label, lv_color_white(), 0);
    lv_label_set_text(status_text_label, status_text);
    lv_obj_align(status_text_label, LV_ALIGN_CENTER, 0, -60);
    //RSSI
    rssi_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(rssi_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(rssi_text_label, lv_color_white(), 0);
    lv_label_set_text(rssi_text_label, rssi_text);
    lv_obj_align(rssi_text_label, LV_ALIGN_CENTER, 0, -30);
    //PER
    per_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(per_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(per_text_label, lv_color_white(), 0);
    lv_label_set_text(per_text_label, per_text);
    lv_obj_align(per_text_label, LV_ALIGN_CENTER, 0, 30);
    //Band
    band_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(band_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(band_text_label, lv_color_white(), 0);
    lv_label_set_text(band_text_label, "Band: --");
    lv_obj_align(band_text_label, LV_ALIGN_CENTER, 0, 60);

    //Create an 1s timer
   // lv_timer_create(wifi_timer, 2000, NULL);

    // 注意：IMU定时器不在这里创建，只在进入idle屏幕时创建
	/*************************wifi指标测试结束***************************/

#ifdef USE_GIT
    lv_obj_t * btn = lv_btn_create(idle_screen);
    lv_obj_set_size(btn, 80, 30);
    lv_obj_set_style_bg_color(btn, lv_palette_main(LV_PALETTE_GREEN), 0);
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, "Github");
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 150);
#endif




    //Add click event for the whole screen
    lv_obj_add_event_cb(idle_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

#ifdef USE_GIT
    //Add click event for "Github" button
    lv_obj_add_event_cb(btn, url_event_cb, LV_EVENT_CLICKED, NULL);
#endif


# if (DEMO_MODE == 0)
    test_screen = idle_screen;
#endif
}



lv_obj_t * charging_label;
lv_timer_t *charging_timer;
static void charging_ui_timer(lv_timer_t *timer)
{
	static bool percentage_phase = false;
	char tmp[8];
	uint8_t bat_val = bq27426_get_soc();  /* 使用 SOC 寄存器值，与其他界面保持一致 */
    snprintf(tmp, sizeof(tmp), "%d%%", bat_val);

	if (percentage_phase)
	{
		lv_obj_set_style_text_font(charging_label, &lv_font_montserrat_48, 0);
		lv_label_set_text(charging_label, tmp);
		percentage_phase = false;
	}
	else
	{
		lv_obj_set_style_text_font(charging_label, &lv_font_montserrat_36, 0);
		lv_label_set_text(charging_label, "Charging...");
		percentage_phase = true;
	}
	
	
}

static bool is_charging_now = false;
void ui_start_charging(void)
{
	goto_screen(SCREEN_CHARGING); //!!!to be optimized, clean-up work needed
	lv_timer_resume(charging_timer);
	is_charging_now = true;
}

void ui_stop_charging(void)
{
	goto_screen(SCREEN_HOME); //!!!to be optimized, clean-up work needed
	lv_timer_pause(charging_timer);
	is_charging_now = false;
}

void flip_charging(void)
{
	if (is_charging_now) 
		ui_stop_charging();
	else
 		ui_start_charging();
	
}

void create_screen_charging(void)
 {

    lv_obj_t * this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_CHARGING] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	lv_obj_t *icon_bat_charging = lv_img_create(this_screen); //1

    lv_img_set_src(icon_bat_charging, &charging); // Set the image source
    lv_obj_align(icon_bat_charging, LV_ALIGN_CENTER,  0, -170);

    //
    charging_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(charging_label, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(charging_label, lv_color_white(), 0);

    lv_label_set_text(charging_label, "Charging...");
    lv_obj_align(charging_label, LV_ALIGN_CENTER, 0, 0);

 
    //Create an 2s timer
    charging_timer = lv_timer_create(charging_ui_timer, 2000, NULL);
	lv_timer_pause(charging_timer);

}


void create_screen_album_cover(void) {
	lv_obj_t * this_screen = lv_obj_create(NULL);
	screens[SCREEN_ALBUM_COVER] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_scroll_dir(this_screen, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    lv_obj_set_style_clip_corner(this_screen, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(this_screen, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）
    
    lv_obj_t *camera_icon = lv_img_create(this_screen); //1

    lv_img_set_src(camera_icon, &camera); // Set the image source
    lv_obj_align(camera_icon, LV_ALIGN_CENTER,  0, -170);

    int len = sizeof(album_pages)/sizeof(album_pages[0]);

    //printf("++++++++++++++++++++++++++++++++++++++++++++++len = %d\n", len);
    //load album cover
    album_cover[0] = (lv_img_dsc_t*)album_pages[album_pointer];
    album_cover[1] = (lv_img_dsc_t*)album_pages[(album_pointer + len - 1) % len];
    album_cover[2] = (lv_img_dsc_t*)album_pages[(album_pointer + 1) % len];

        // 2. 获取图片尺寸
    lv_image_header_t header;
    lv_img_dsc_t _pic1 = *album_cover[0];
    lv_img_dsc_t _pic2 = *album_cover[1];
    lv_img_dsc_t _pic3 = *album_cover[2];
    int gap = 15;

    int size1 = 200;
    int size2 = 200;
    int size3 = 200;
    int size_h = 168;
    int extra_zoom = 255;

    int pos2 = -(int)((size1 + size2) / 2) - gap;
    int pos3 = (int)((size1 + size3) / 2) + gap;


    // 2. 添加中间图片（正常显示）
    lv_obj_t * img_frame = lv_img_create(this_screen);
    lv_obj_set_size(img_frame, size1, size_h);
    lv_obj_center(img_frame);
    lv_obj_set_style_bg_color(img_frame, lv_color_hex(0x0), 0);
    lv_obj_set_style_radius(img_frame, 20, 0);

	lv_obj_set_scroll_dir(img_frame, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_style_clip_corner(img_frame, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(img_frame, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）


    lv_obj_t * img_center = lv_img_create(img_frame);
    lv_img_set_src(img_center, album_cover[0]);
    lv_img_set_zoom(img_center, 150);//130); // 中间图片较大
    lv_obj_align(img_center, LV_ALIGN_CENTER, 0, 0);


    lv_obj_t * img_frame_left = lv_img_create(this_screen);
    lv_obj_set_size(img_frame_left, size2, size_h);
    //lv_obj_center(img_frame_left);
     lv_obj_align(img_frame_left, LV_ALIGN_CENTER, pos2, 0);
    lv_obj_set_style_bg_color(img_frame_left, lv_color_hex(0x0), 0);
    lv_obj_set_style_radius(img_frame_left, 20, 0);

    lv_obj_set_scroll_dir(img_frame_left, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_style_clip_corner(img_frame_left, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(img_frame_left, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）

    // 3. 添加左侧图片（部分裁剪）
    lv_obj_t * img_left = lv_img_create(img_frame_left);//(album);
    lv_img_set_src(img_left, album_cover[1]);
    lv_img_set_zoom(img_left, extra_zoom); // 与中间图片同尺寸
    lv_obj_center(img_left);
   // lv_obj_align(img_left, LV_ALIGN_CENTER, pos2, 0); // 向左偏移，超出容器被裁剪

    lv_obj_t * img_frame_right = lv_img_create(this_screen);
    lv_obj_set_size(img_frame_right, size3, size_h);
    //lv_obj_center(img_frame_left);
     lv_obj_align(img_frame_right, LV_ALIGN_CENTER, pos3, 0);
    lv_obj_set_style_bg_color(img_frame_right, lv_color_hex(0x0), 0);
    lv_obj_set_style_radius(img_frame_right, 20, 0);


    lv_obj_set_scroll_dir(img_frame_right, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_style_clip_corner(img_frame_right, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(img_frame_right, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）

    // 4. 添加右侧图片（部分裁剪）
    lv_obj_t * img_right = lv_img_create(img_frame_right);
    lv_img_set_src(img_right, album_cover[2]);
    lv_img_set_zoom(img_right, extra_zoom);
    //lv_obj_align(img_right, LV_ALIGN_CENTER, pos3, 0); // 向右偏移
    lv_obj_center(img_right);


    // Add button 'View Photos'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 150); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "View Photos");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);


    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    
    
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    
}


static void load_next_photo(void)
{

    album_pointer++;
    if (album_pointer >= sizeof(album_pages)/sizeof(album_pages[0]))
    {
        album_pointer = 0;
    }
    lv_img_set_src(current_photo, (lv_img_dsc_t*)album_pages[album_pointer]);

}



static void create_screen_photo(void) {

    lv_obj_t * this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_PHOTO] =this_screen;

    current_photo= lv_img_create(this_screen);
    lv_img_set_src(current_photo, (lv_img_dsc_t*)album_pages[album_pointer]); // Picture source
   // lv_obj_center(current_photo);
    lv_obj_align(current_photo, LV_ALIGN_CENTER, 0, -35);

    // Add button 'View Photos'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 143); //

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);
    
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Next Photo");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

}


void create_screen_new_photo(void) {

    lv_obj_t * this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_NEW_PHOTO] =this_screen;


    lv_obj_t *photo= lv_img_create(this_screen);
    lv_img_set_src(photo, &bkg01); // Picture source
   // lv_obj_center(current_photo);
    lv_obj_align(photo, LV_ALIGN_CENTER, 0, -35);

    // Add button "Send Love"
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 143); //

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);
   
    img_love = lv_img_create(img_btn);
    lv_img_set_src(img_love, &love);  
    lv_obj_align(img_love, LV_ALIGN_CENTER,  -110, 0);  
   
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Send Love");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    //lv_obj_center(btn_txt);
    lv_obj_align(btn_txt, LV_ALIGN_CENTER,  30, 0);  

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

}



void create_screen_fall_simulation(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_FALL_SIMULATION] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Fall\nSimulation");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);




}


void create_screen_power_off_confirm(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_POWER_OFF_CONFIRM] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &off_icon); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);


   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Tap Again\nTo Shut\nDown");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
}


static void switch_hr_event_cb(lv_event_t * e) {
    lv_obj_t * obj = lv_event_get_target(e);
    bool is_on = lv_obj_has_state(obj, LV_STATE_CHECKED);
    if (is_on) {
		HrIsOn = true;
        printf("Switch heart rate is ON\n");  // 实际项目中可替换为控制硬件的代码
    } else {
		HrIsOn = false;
        printf("Switch heart rate is OFF\n");
    }
}

static void switch_spo2_event_cb(lv_event_t * e) {
    lv_obj_t * obj = lv_event_get_target(e);
    bool is_on = lv_obj_has_state(obj, LV_STATE_CHECKED);
    if (is_on) {
        Spo2IsOn = true;
        printf("Switch SPO2 is ON\n");  // 实际项目中可替换为控制硬件的代码
    } else {
		Spo2IsOn = false;
        printf("Switch SPO2 is OFF\n");
    }
}



//spo2/bpm
void create_screen_settings_spo2_bpm(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_SETTINGS_SPO2_BPM] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	lv_obj_t * label1 = lv_label_create(this_screen); //2
	lv_obj_set_style_text_font(label1,  &lv_font_montserrat_24, 0);
	lv_obj_set_style_text_align(label1, LV_TEXT_ALIGN_CENTER, 0);
	
	lv_label_set_text(label1, "HR"); //
	lv_obj_set_style_text_color(label1, lv_color_white(), 0);
	lv_obj_align(label1, LV_ALIGN_CENTER, -120, -120);

	lv_obj_t * label2 = lv_label_create(this_screen); //2
	lv_obj_set_style_text_font(label2,  &lv_font_montserrat_24, 0);
	lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, 0);
	
	lv_label_set_text(label2, "SPO2"); //
	lv_obj_set_style_text_color(label2, lv_color_white(), 0);
	lv_obj_align(label2, LV_ALIGN_CENTER, -120, 0);


 	lv_obj_t * switch_obj_hr = lv_switch_create(this_screen);
	lv_obj_set_size(switch_obj_hr, 200, 80);
    lv_obj_align(switch_obj_hr, LV_ALIGN_CENTER, 60, -120);  // 居中对齐

    // 添加事件回调
    lv_obj_add_event_cb(switch_obj_hr, switch_hr_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    // 可选：自定义样式（示例：设置指示器颜色）
    lv_obj_set_style_bg_color(switch_obj_hr, lv_color_hex(0xFF0000), LV_STATE_DEFAULT | LV_PART_INDICATOR);  // 关闭时红色
    lv_obj_set_style_bg_color(switch_obj_hr, lv_color_hex(0x00A2E8), LV_STATE_CHECKED | LV_PART_INDICATOR);  // 开启时绿色

	lv_obj_t * switch_obj_spo2 = lv_switch_create(this_screen);
	lv_obj_set_size(switch_obj_spo2, 200, 80);
    lv_obj_align(switch_obj_spo2, LV_ALIGN_CENTER, 60, 0);  // 居中对齐

    // 添加事件回调
    lv_obj_add_event_cb(switch_obj_spo2, switch_spo2_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    // 可选：自定义样式（示例：设置指示器颜色）
    lv_obj_set_style_bg_color(switch_obj_spo2, lv_color_hex(0xFF0000), LV_STATE_DEFAULT | LV_PART_INDICATOR);  // 关闭时红色
    lv_obj_set_style_bg_color(switch_obj_spo2, lv_color_hex(0x00A2E8), LV_STATE_CHECKED | LV_PART_INDICATOR);  // 开启时绿色

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
	//lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}


/* 发送IPC消息给CM33NS（简化版） */
static void send_ipc_to_cm33ns(uint8_t cmd, uint32_t data)
{
    uint32_t msg[2];
    ipc_pack_msg(msg, CM33_IPC_CLIENT_ID, CY_IPC_CYPIPE_CHAN_MASK_EP2, cmd, data);
    Cy_IPC_Pipe_SendMessage(CM33_IPC_EP_ADDR, CM55_IPC_EP_ADDR, (void *)msg, NULL);
}


//ota事件回调，临时放这里
void ota_event_callback(OTA_UI_EVENT event, int progress)
{
    switch(event)
    {
        case OTA_UI_EVENT_IDLE:
            printf("[ota_event_callback] OTA_UI_EVENT_IDLE\n");
            break;
        case OTA_UI_EVENT_CHECKING:
            printf("[ota_event_callback] OTA_UI_EVENT_CHECKING\n");
            //UI显示“检查中”
            //lv_label_set_text(status_label, "Checking...");
            break;
        case OTA_UI_EVENT_CHECK_FAILED:
            printf("[ota_event_callback] OTA_UI_EVENT_CHECK_FAILED\n");
            //UI显示“检查失败”
            //lv_label_set_text(status_label, "Check Failed!");
            break;
        case OTA_UI_EVENT_DOWNLOADING:
            // printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOADING\n");
            //UI显示“下载中”
            //lv_label_set_text(status_label, "Downloading...");

            //更新进度条
           // ui_refresh_ota_progress_bar(progress);
            current_progress = progress;
            // printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOADING progress=%d\n", progress); //当前下载进度，OTA每10%更新一次进度
            break;
        case OTA_UI_EVENT_DOWNLOAD_FAILED:
            printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOAD_FAILED\n");
            current_progress = -1;
            //UI显示“下载失败”
            //lv_label_set_text(status_label, "Download Failed!");
            break;
        case OTA_UI_EVENT_DOWNLOAD_SUCCESS:
            printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOAD_SUCCESS\n");
            //UI显示“下载成功”
            //lv_label_set_text(status_label, "Download Success!");
            break;
        case OTA_UI_EVENT_INSTALLING:
            printf("[ota_event_callback] OTA_UI_EVENT_INSTALLING\n");
            //UI显示“安装中”
            // lv_label_set_text(status_label, "Installing...");
            break;
        default:
            printf("unknown event\n");
            break;
    }

    
}


//----------------

/*******************************************************************************
 * @fn          battery_update_timer_cb(lv_timer_t *timer)
 *******************************************************************************
 * @brief       电量更新定时器回调函数
 * @details     每隔一定时间从bq27426电量计获取实时电量值，并更新显示标签
 *              根据电量值动态改变显示颜色：低于20%显示红色，20%-49%显示黄色，50%以上显示绿色
 * @param[in]   timer  LVGL定时器指针，包含标签对象作为用户数据
 * @param[out]  none
 * @return      none
 * @note        该函数每5000ms被调用一次，用于更新电量显示
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(battery_update_timer_cb, 5000, label_bat_val);
 * @endcode
 * @see         create_screen_sys_status, bq27426_get_soc
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void battery_update_timer_cb(lv_timer_t *timer)
{
    // 获取实时电量值
    uint16_t soc = bq27426_get_soc();

    // 从定时器获取用户数据（标签指针）
    lv_obj_t *bat_label = (lv_obj_t *)lv_timer_get_user_data(timer);
    if (bat_label != NULL) {
        char buff[10];
        sprintf(buff, "%d%%", soc);
        lv_label_set_text(bat_label, buff);

        // 根据电量值改变颜色
        if (soc < 20) {
            lv_obj_set_style_text_color(bat_label, lv_palette_main(LV_PALETTE_RED), 0);
        } else if (soc < 50) {
            lv_obj_set_style_text_color(bat_label, lv_palette_main(LV_PALETTE_YELLOW), 0);
        } else {
            lv_obj_set_style_text_color(bat_label, lv_palette_main(LV_PALETTE_GREEN), 0);
        }
    }
}


void create_screen_device_info(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_DEVICE_INFO] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


}
/*
Device name Lifeline Health Watch vl
Serial number HW928-421-418 Activation date Nov 25, 2025

eral numer
HW928-421-418 Activation date Nov 25,2025 Warranty expires
Nov 25, 2027 Hardware ver. A4280
*/
// 3. 定义段落数据
char * paragraphs[] = {
    "Device name", "Lifeline Health\nWatch v1",
    "Serial number", "HW928-421-418",
    "Activation date", "Nov 25, 2025",

    "Warranty expires", "Nov 25, 2027",
    "Hardware ver.", "A4280",

};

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
void stop_battery_update_timer(void)
{
    if (battery_update_timer != NULL) {
        lv_timer_del(battery_update_timer);
        battery_update_timer = NULL;
    }
}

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
void stop_imu_timer(void)
{
    if (imu_timer != NULL) {
        lv_timer_del(imu_timer);
        imu_timer = NULL;
    }
}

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
void start_imu_timer(void)
{
    // 如果定时器已经存在，先停止它
    if (imu_timer != NULL) {
        lv_timer_del(imu_timer);
    }
    imu_timer = lv_timer_create(imu_timer_cb, 1000, NULL);
}

//original
#if 0  
void create_screen_device_info_scroll(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_DEVICE_INFO_SCROLL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

  // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
     lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    lv_obj_t * parent = lv_obj_create(container);
    lv_obj_set_style_bg_opa(parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(parent, 0, 0);
    lv_obj_set_size(parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);


    // 4. 动态创建段落
    for (int i = 0; i < sizeof(paragraphs) / sizeof(paragraphs[0]); i += 2) {
        // 第一行（白色）
        lv_obj_t * line1 = lv_label_create(parent);
		lv_obj_set_style_text_font(line1, &lv_font_montserrat_36, 0); 
        lv_label_set_text(line1, paragraphs[i]);
        lv_obj_set_style_text_color(line1, lv_color_white(), 0);
        lv_obj_set_width(line1, lv_pct(90));

        // 第二行（灰色）
        lv_obj_t * line2 = lv_label_create(parent);
		lv_obj_set_style_text_font(line2, &lv_font_montserrat_36, 0); 
        lv_label_set_text(line2, paragraphs[i + 1]);
        lv_obj_set_style_text_color(line2, lv_color_hex(0x009900), 0);
        lv_obj_set_width(line2, lv_pct(90));

        // 段间空行（除非是最后一段）
        if (i + 2 < sizeof(paragraphs) / sizeof(paragraphs[0])) {
            lv_obj_t * space = lv_label_create(parent);
            lv_label_set_text(space, "");
            lv_obj_set_height(space, 10); // 空行高度
        }
    }

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
 }
#endif

void create_screen_entrance_data_report(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_ENTRANCE_DATA_REPORT] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Button

    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn0, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -130);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "SPO2");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt0);
    
    
    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "HR");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 130);
    
    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "Step \nCounter");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);

 
    //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_0);
    
    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);
    
    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    test_screen = this_screen;

}

// Heath Data - 动态从健康历史数据获取
// 定义全局或静态数组存储标签指针
#define MAX_LINES 100  // 支持更多行数据（24条心率数据 × 4行 = 96行）
static lv_obj_t *label_lines[MAX_LINES] = {NULL};
static int line_count = 0;
static lv_obj_t *current_parent = NULL; // 保存父容器以便重新创建标签

/*******************************************************************************
 * @fn          update_health_data_labels
 *******************************************************************************
 * @brief       更新心率历史数据显示标签
 * @details     清理现有标签并根据心率历史数据创建新的显示标签
 *              - 获取心率历史数据并转换为可读格式
 *              - 为每条数据创建时间戳、平均心率、最小心率和最大心率标签
 *              - 处理无数据情况的提示信息显示
 * @param[in]   parent  父容器对象指针
 * @param[out]  none
 * @return      none
 * @note        该函数会清理现有标签并重新创建，以显示最新的心率历史数据
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels(parent_container);
 * @endcode
 * @see         health_history_get_hr_entries
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void update_health_data_labels(lv_obj_t *parent) {
    // 清理现有标签
    for (int i = 0; i < MAX_LINES; i++) {
        if (label_lines[i] != NULL) {
            lv_obj_del(label_lines[i]);
            label_lines[i] = NULL;
        }
    }
    line_count = 0;

    /* 【SRAM 快速读取】直接从 SRAM 读取历史数据，无需 Flash 操作 */
    printf("[HR_SCREEN] Reading heart rate history from SRAM (fast)...\n");
    
    // 获取心率历史数据（从 SRAM 读取，最多30条）
    uint8_t count = 30; // SRAM 中最多存储30条
    sram_hr_entry_t buffer[30];

    cy_rslt_t result = health_data_get_hr_from_sram(buffer, &count);
    printf("[HR_SCREEN] Got %d heart rate entries from SRAM, result=%d\n", count, result);

    if (result == CY_RSLT_SUCCESS && count > 0) {
        printf("[HR_SCREEN] Processing %d heart rate history entries\n", count);
        // 动态创建段落 - 每条数据包含4行：日期时间、平均心率、最小心率、最大心率
        for (int i = 0; i < count && line_count < MAX_LINES; i++) {
            // 使用 UTC 秒 + 时区偏移格式化为本地时间
            char time_str[32];
            sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
            int16_t tz_offset = utc_time_get_timezone_offset(utc);
            time_t t = (time_t)((int64_t)buffer[i].utc_sec + tz_offset);
            struct tm *tm_info = gmtime(&t);
            if (tm_info != NULL) {
                snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d",
                         tm_info->tm_year + 1900, tm_info->tm_mon + 1,
                         tm_info->tm_mday, tm_info->tm_hour, tm_info->tm_min);
            } else {
                snprintf(time_str, sizeof(time_str), "Invalid Time");
            }

            // 第一行：日期时间（白色）
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_30, 0);
                lv_label_set_text(label_lines[line_count], time_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_white(), 0);
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                printf("[HR_SCREEN] Created time label: %s at index %d\n", time_str, line_count);
            } else {
                printf("[HR_SCREEN] Failed to create time label at index %d\n", line_count);
            }
            line_count++;
            
            /* 每创建8个标签让出CPU一次，避免阻塞UI（8个标签=2条完整数据）*/
            if (line_count % 8 == 0) {
                lv_task_handler();
                vTaskDelay(pdMS_TO_TICKS(5));
            }

            // 第二行：平均心率（绿色）
            char hr_str[32];
            snprintf(hr_str, sizeof(hr_str), "HR avg:%d", buffer[i].avg_hr);
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines[line_count], hr_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_hex(0x00FF00), 0); // 绿色
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                //printf("[HR_SCREEN] Created HR label: %s at index %d\n", hr_str, line_count);
            } else {
                //printf("[HR_SCREEN] Failed to create HR label at index %d\n", line_count);
            }
            line_count++;

            // 第三行：最小心率（浅绿色）
            char min_hr_str[32];
            snprintf(min_hr_str, sizeof(min_hr_str), "HR min:%d", buffer[i].min_hr);
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines[line_count], min_hr_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_hex(0x90EE90), 0); // 浅绿色
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                //printf("[HR_SCREEN] Created min HR label: %s at index %d\n", min_hr_str, line_count);
            } else {
                //printf("[HR_SCREEN] Failed to create min HR label at index %d\n", line_count);
            }
            line_count++;

            // 第四行：最大心率（深绿色）
            char max_hr_str[32];
            snprintf(max_hr_str, sizeof(max_hr_str), "HR max:%d", buffer[i].max_hr);
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines[line_count], max_hr_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_hex(0x006400), 0); // 深绿色
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                //printf("[HR_SCREEN] Created max HR label: %s at index %d\n", max_hr_str, line_count);
            } else {
                //printf("[HR_SCREEN] Failed to create max HR label at index %d\n", line_count);
            }
            line_count++;

            // 段间空行（除非是最后一段）
            if (i + 1 < count && line_count < MAX_LINES) {
                label_lines[line_count] = lv_label_create(parent);
                lv_label_set_text(label_lines[line_count], "");
                lv_obj_set_height(label_lines[line_count], 10); // 空行高度
                line_count++;
            }
        }
    } else {
        // 如果没有历史数据，显示提示信息
        label_lines[line_count] = lv_label_create(parent);
        lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
        lv_label_set_text(label_lines[line_count], "No HR data available");
        lv_obj_set_style_text_color(label_lines[line_count], lv_color_white(), 0);
        lv_obj_set_width(label_lines[line_count], lv_pct(90));
        line_count++;
    }

    // 确保所有创建的标签都是可见的，并隐藏多余的标签
    for (int j = 0; j < line_count; j++) {
        if (label_lines[j] != NULL) {
            lv_obj_clear_flag(label_lines[j], LV_OBJ_FLAG_HIDDEN); // 确保创建的标签可见
        }
    }

    // 隐藏多余的标签
    for (int j = line_count; j < MAX_LINES; j++) {
        if (label_lines[j] != NULL) {
            lv_obj_add_flag(label_lines[j], LV_OBJ_FLAG_HIDDEN); // 隐藏多余的标签
        }
    }
}



/*******************************************************************************
 * @fn          health_data_update_timer_cb
 *******************************************************************************
 * @brief       心率健康数据更新定时器回调函数
 * @details     定期清理并重新创建心率健康数据标签，以更新显示的心率历史数据
 *              - 检查全局父容器指针是否为空
 *              - 调用实际的心率数据更新函数
 * @param[in]   timer  LVGL定时器指针
 * @param[out]  none
 * @return      none
 * @note        该函数通过检查current_parent是否为空来决定是否更新标签
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(health_data_update_timer_cb, 30000, NULL);
 * @endcode
 * @see         update_health_data_labels
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void health_data_update_timer_cb(lv_timer_t *timer) {
    // 定时器已禁用：只在进入页面时读取一次Flash
    // 如需刷新，可通过 update_health_data_labels_wrapper() 手动调用
    (void)timer;
}

/*******************************************************************************
 * @fn          create_screen_health_data_scroll
 *******************************************************************************
 * @brief       创建心率历史数据滚动屏幕
 * @details     创建显示心率历史数据的滚动屏幕，包含时间戳、平均心率、最小心率和最大心率
 *              - 创建滚动容器和垂直布局
 *              - 初始化心率历史数据标签
 *              - 设置30秒定时器自动更新数据
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该屏幕显示心率历史数据，每30秒自动更新一次
 * @warning     无
 * @par         示例
 * @code
 *              create_screen_health_data_scroll();
 * @endcode
 * @see         update_health_data_labels, health_data_update_timer_cb
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void create_screen_health_data_scroll(void)
{
    // 重置标签计数器，确保从索引0开始
    line_count = 0;

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HEALTH_DATA_SCROLL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    current_parent = lv_obj_create(container);
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

    // 初始化并创建标签（只在进入页面时读取一次Flash）
    update_health_data_labels(current_parent);

    // 移除定时器：只在进入页面时读取一次，不自动刷新
    // lv_timer_create(health_data_update_timer_cb, 30000, NULL);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

/*******************************************************************************
 * @fn          update_health_data_labels_wrapper
 *******************************************************************************
 * @brief       心率历史数据更新包装函数
 * @details     包装函数，用于在状态表中调用心率历史数据更新功能
 *              - 检查全局父容器指针是否为空
 *              - 调用实际的心率数据更新函数
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该函数主要用于在状态表中调用心率数据更新功能
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels_wrapper();
 * @endcode
 * @see         update_health_data_labels
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void update_health_data_labels_wrapper(void) {
    // 使用全局的 current_parent 参数调用原函数
    if (current_parent != NULL) {
        update_health_data_labels(current_parent);
    }
}


 

// 定义全局或静态数组存储标签指针
static lv_obj_t *label_lines_spo2[MAX_LINES] = {NULL};
static int line_count_spo2 = 0;
static lv_obj_t *current_parent_spo2 = NULL; // 保存父容器以便重新创建标签

/*******************************************************************************
 * @fn          update_health_data_labels_spo2
 *******************************************************************************
 * @brief       更新血氧历史数据显示标签
 * @details     清理现有标签并根据血氧历史数据创建新的显示标签
 *              - 获取血氧历史数据并转换为可读格式
 *              - 为每条数据创建时间戳和平均血氧值标签
 *              - 处理无数据情况的提示信息显示
 * @param[in]   parent  父容器对象指针
 * @param[out]  none
 * @return      none
 * @note        该函数会清理现有标签并重新创建，以显示最新的血氧历史数据
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels_spo2(parent_container);
 * @endcode
 * @see         health_history_get_spo2_entries
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void update_health_data_labels_spo2(lv_obj_t *parent) {
    // 清理现有标签
    for (int i = 0; i < MAX_LINES; i++) {
        if (label_lines_spo2[i] != NULL) {
            lv_obj_del(label_lines_spo2[i]);
            label_lines_spo2[i] = NULL;
        }
    }
    line_count_spo2 = 0;

    /* 【SRAM 快速读取】直接从 SRAM 读取历史数据，无需 Flash 操作 */
    LOG_INFO("[SPO2_SCREEN] Reading SpO2 history from SRAM (fast)...\n");
    
    // 获取血氧历史数据（从 SRAM 读取，最多48条）
    uint8_t count = 30; // 最多显示30条
    sram_spo2_entry_t buffer[30];

    cy_rslt_t result = health_data_get_spo2_from_sram(buffer, &count);
    LOG_INFO("[SPO2_SCREEN] Got %d SpO2 entries from SRAM, result=%d\n", count, result);

    if (result == CY_RSLT_SUCCESS && count > 0) {
        LOG_INFO("[SPO2_SCREEN] Processing %d SpO2 history entries\n", count);
        // 动态创建段落 - 每条数据包含2行：日期时间、血氧值
        for (int i = 0; i < count && line_count_spo2 < MAX_LINES; i++) {
            // 使用 UTC 秒 + 时区偏移格式化为本地时间
            char time_str[32];
            sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
            int16_t tz_offset = utc_time_get_timezone_offset(utc);
            time_t t = (time_t)((int64_t)buffer[i].utc_sec + tz_offset);
            struct tm *tm_info = gmtime(&t);
            if (tm_info != NULL) {
                snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d",
                         tm_info->tm_year + 1900, tm_info->tm_mon + 1,
                         tm_info->tm_mday, tm_info->tm_hour, tm_info->tm_min);
            } else {
                snprintf(time_str, sizeof(time_str), "Invalid Time");
            }

            // 第一行：日期时间（白色）
            label_lines_spo2[line_count_spo2] = lv_label_create(parent);
            if (label_lines_spo2[line_count_spo2] != NULL) {
                lv_obj_set_style_text_font(label_lines_spo2[line_count_spo2], &lv_font_montserrat_30, 0);
                lv_label_set_text(label_lines_spo2[line_count_spo2], time_str);
                lv_obj_set_style_text_color(label_lines_spo2[line_count_spo2], lv_color_white(), 0);
                lv_obj_set_width(label_lines_spo2[line_count_spo2], lv_pct(90));
                LOG_INFO("[SPO2_SCREEN] Created time label: %s at index %d\n", time_str, line_count_spo2);
            } else {
                LOG_ERROR("[SPO2_SCREEN] Failed to create time label at index %d\n", line_count_spo2);
            }
            line_count_spo2++;

            // 第二行：血氧值（绿色）- 显示单次测量值
            char spo2_str[32];
            snprintf(spo2_str, sizeof(spo2_str), "SPO2:%d%%", buffer[i].spo2_value);
            label_lines_spo2[line_count_spo2] = lv_label_create(parent);
            if (label_lines_spo2[line_count_spo2] != NULL) {
                lv_obj_set_style_text_font(label_lines_spo2[line_count_spo2], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines_spo2[line_count_spo2], spo2_str);
                lv_obj_set_style_text_color(label_lines_spo2[line_count_spo2], lv_color_hex(0x00FF00), 0); // 绿色
                lv_obj_set_width(label_lines_spo2[line_count_spo2], lv_pct(90));
                //printf("[SPO2_SCREEN] Created SPO2 label: %s at index %d\n", spo2_str, line_count_spo2);
            } else {
                //printf("[SPO2_SCREEN] Failed to create SPO2 label at index %d\n", line_count_spo2);
            }
            line_count_spo2++;
            
            /* 每创建6个标签让出CPU一次，避免阻塞UI（6个标签=2条完整数据）*/
            if (line_count_spo2 % 6 == 0) {
                lv_task_handler();
                vTaskDelay(pdMS_TO_TICKS(5));
            }

            // 段间空行（除非是最后一段）
            if (i + 1 < count && line_count_spo2 < MAX_LINES) {
                label_lines_spo2[line_count_spo2] = lv_label_create(parent);
                lv_label_set_text(label_lines_spo2[line_count_spo2], "");
                lv_obj_set_height(label_lines_spo2[line_count_spo2], 10); // 空行高度
                line_count_spo2++;
            }
        }
    } else {
        // 如果没有历史数据，显示提示信息
        label_lines_spo2[line_count_spo2] = lv_label_create(parent);
        lv_obj_set_style_text_font(label_lines_spo2[line_count_spo2], &lv_font_montserrat_42, 0);
        lv_label_set_text(label_lines_spo2[line_count_spo2], "No SPO2 data available");
        lv_obj_set_style_text_color(label_lines_spo2[line_count_spo2], lv_color_white(), 0);
        lv_obj_set_width(label_lines_spo2[line_count_spo2], lv_pct(90));
        line_count_spo2++;
    }

    // 确保所有创建的标签都是可见的，并隐藏多余的标签
    for (int j = 0; j < line_count_spo2; j++) {
        if (label_lines_spo2[j] != NULL) {
            lv_obj_clear_flag(label_lines_spo2[j], LV_OBJ_FLAG_HIDDEN); // 确保创建的标签可见
        }
    }

    // 隐藏多余的标签
    for (int j = line_count_spo2; j < MAX_LINES; j++) {
        if (label_lines_spo2[j] != NULL) {
            lv_obj_add_flag(label_lines_spo2[j], LV_OBJ_FLAG_HIDDEN); // 隐藏多余的标签
        }
    }
}



/*******************************************************************************
 * @fn          health_data_update_timer_spo2_cb
 *******************************************************************************
 * @brief       血氧健康数据更新定时器回调函数
 * @details     定期清理并重新创建血氧健康数据标签，以更新显示的血氧历史数据
 * @param[in]   timer  LVGL定时器指针
 * @param[out]  none
 * @return      none
 * @note        该函数通过检查current_parent_spo2是否为空来决定是否更新标签
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(health_data_update_timer_spo2_cb, 30000, NULL);
 * @endcode
 * @see         update_health_data_labels_spo2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

static void health_data_update_timer_spo2_cb(lv_timer_t *timer) {
    // 定时器已禁用：只在进入页面时读取一次Flash
    // 如需刷新，可通过 update_health_data_labels_spo2_wrapper() 手动调用
    (void)timer;
}

/*******************************************************************************
 * @fn          create_screen_health_data_scroll_spo2
 *******************************************************************************
 * @brief       创建血氧历史数据滚动屏幕
 * @details     创建显示血氧历史数据的滚动屏幕，包含时间戳和平均血氧值
 *              - 创建滚动容器和垂直布局
 *              - 初始化血氧历史数据标签
 *              - 设置30秒定时器自动更新数据
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该屏幕显示血氧历史数据，每30秒自动更新一次
 * @warning     无
 * @par         示例
 * @code
 *              create_screen_health_data_scroll_spo2();
 * @endcode
 * @see         update_health_data_labels_spo2, health_data_update_timer_spo2_cb
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void create_screen_health_data_scroll_spo2(void)
{
    // 重置标签计数器，确保从索引0开始
    line_count_spo2 = 0;

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HEALTH_DATA_SCROLL_SPO2] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    current_parent_spo2 = lv_obj_create(container);
    lv_obj_set_style_bg_opa(current_parent_spo2, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent_spo2, 0, 0);
    lv_obj_set_size(current_parent_spo2, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent_spo2, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(current_parent_spo2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

    // 初始化并创建标签（只在进入页面时读取一次Flash）
    update_health_data_labels_spo2(current_parent_spo2);

    // 移除定时器：只在进入页面时读取一次，不自动刷新
    // lv_timer_create(health_data_update_timer_spo2_cb, 30000, NULL);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

/*******************************************************************************
 * @fn          update_health_data_labels_spo2_wrapper
 *******************************************************************************
 * @brief       血氧历史数据更新包装函数
 * @details     包装函数，用于在状态表中调用血氧历史数据更新功能
 *              - 检查全局父容器指针是否为空
 *              - 调用实际的血氧数据更新函数
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该函数主要用于在状态表中调用血氧数据更新功能
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels_spo2_wrapper();
 * @endcode
 * @see         update_health_data_labels_spo2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void update_health_data_labels_spo2_wrapper(void) {
    // 使用全局的 current_parent_spo2 参数调用原函数
    if (current_parent_spo2 != NULL) {
        update_health_data_labels_spo2(current_parent_spo2);
    }
}

int step_count = 10000;
lv_obj_t * label_step_count;
static lv_timer_t * step_count_timer = NULL;

/* Step Counter 界面定时器回调 - 每2秒更新步数 */
static void step_count_timer_cb(lv_timer_t * timer)
{
    (void)timer;
    
    if (label_step_count == NULL) {
        return;
    }
    
    /* 检查 Step Counter 界面是否可见 */
    lv_obj_t * screen = lv_obj_get_parent(label_step_count);
    if (screen == NULL || !lv_obj_is_visible(screen)) {
        return;
    }
    
    char tmp[16];
    uint32_t steps;
    
    /* CM55 独占管理步数历史，直接读取今日总步数 */
    steps = step_history_get_today_steps();
    
    snprintf(tmp, sizeof(tmp), "%lu", (unsigned long)steps);
    lv_label_set_text(label_step_count, tmp);
    
    
    
    /* 同步更新主界面步数标签 */
    ui_step_cb(steps);
}

void load_step_count(void)
{
    char tmp[16];
    uint32_t steps;
    
    /* CM55 独占管理步数历史，直接读取今日总步数 */
    steps = step_history_get_today_steps();
    
    snprintf(tmp, sizeof(tmp), "%lu", (unsigned long)steps);
    lv_label_set_text(label_step_count, tmp);
    
    /* Refresh step count on health activity screen */
    refresh_step_count_scr_ha(steps);
    /* 创建定时器，每2秒更新一次步数（如果还没有创建） */
    if (step_count_timer == NULL) {
        step_count_timer = lv_timer_create(step_count_timer_cb, 2000, NULL);
    }
}
void create_screen_step_count(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_STEP_COUNT] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	//Title
    lv_obj_t * title_label = lv_label_create(this_screen); //2
    
    lv_obj_set_style_text_font(title_label,  &lv_font_montserrat_30, 0);
    lv_label_set_text(title_label, "Current Step Count"); //" 82 ° F"
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_align(title_label, LV_ALIGN_CENTER, 0, -150);
	
    // Step count Label
    label_step_count = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_step_count, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(label_step_count, lv_color_white(), 0);
    lv_obj_align(label_step_count, LV_ALIGN_CENTER, 0, -10); // 向上偏移30像素
    lv_label_set_text(label_step_count, "12047");
}

void create_screen_cancel_memo_call(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_CANCEL_MEMO_CALL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t * label = lv_label_create(this_screen); 
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, "Cancel Memo?"); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, -150);



    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "Yes, Cancel");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, &btn_blue, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, &btn_blue, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 130);
    
    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "No, Record");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    test_screen = this_screen;
}



char screen_6_1_txt[10] = "62%";
 void create_screen_6_1(void)
 {
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_6_1] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &icon_charging); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
     lv_obj_set_style_text_font(label,  &lv_font_montserrat_48, 0);
     lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


      lv_label_set_text(label, screen_6_1_txt); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);


    // For debug only
    test_screen = this_screen;
 }

void create_screen_6_2(void)
 {
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_6_2] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &icon_charging); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


    lv_label_set_text(label, "Updating...\nKeep On\nCharger"); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

#ifdef USE_GIF
    gif_img = lv_img_create(this_screen);
    lv_img_set_src(gif_img, &gif_frames[0]); // 设置图片源
    lv_obj_align(gif_img,  LV_ALIGN_CENTER, 0, 150);

    lv_timer_create(anim_cb, 40, NULL);
#endif // USE_GIF

    // For debug only
    test_screen = this_screen;
}


void create_screen_5_4(void)
 {
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_5_4] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);



#ifdef USE_GIF
//gif_img
    gif_img1 = lv_img_create(this_screen);
    lv_img_set_src(gif_img1, &gif_frames[0]); // 设置图片源
    lv_obj_align(gif_img1,  LV_ALIGN_CENTER, 0, 0);

    lv_timer_create(anim_cb1, 40, NULL);
#endif // USE_GIF

    // For debug only
    test_screen = this_screen;
}


//#include "../../lv_examples.h"
//#if LV_USE_LIST && LV_BUILD_EXAMPLES
static lv_obj_t * list1;


static void contact_sel_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target_obj(e);
    if(code == LV_EVENT_CLICKED) {
        LV_UNUSED(obj);
        sprintf(current_contact, "%s", lv_list_get_button_text(list1, obj));
        LV_LOG_USER("Clicked: %s", lv_list_get_button_text(list1, obj));

         sprintf(txt_3_1_a, "Record\n Voice Memo\n for %s",current_contact);


        goto_screen(SCREEN_3_1_A);
        NAV_PRINT("Breeze:                                          Switched to screen %d\n", current_screen_id);

        printf("current_contact: %s", current_contact);
    }
}


void get_pic_size(lv_img_dsc_t * pic, int * pic_size)
{
            // 2. 获取图片尺寸
    lv_image_header_t header;
    lv_img_dsc_t _pic = *pic;

    pic_size[0] = _pic.header.w;
    pic_size[1] = _pic.header.h;
}
void add_img_to_btn(lv_obj_t * btn, lv_img_dsc_t * pic)
{

    lv_obj_remove_style_all(btn);

    lv_obj_set_style_bg_img_src(btn, pic, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, pic, LV_STATE_PRESSED | LV_PART_MAIN);

   int pic_size[2];
   get_pic_size(&memo, pic_size);
    // Button Size
    lv_obj_set_size(btn, pic_size[0], pic_size[1]);

}
#ifdef  USE_TOP_MENU
// Create Main Screen（Black bg + 4 buttons）
static void create_screen_top_menu(void) {

     lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_TOP_MENU] = this_screen;
        // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_img_set_src(bg_img, &blk_watch); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, 0);

    // 创建 4 个按钮（2x2 网格布局）
    lv_obj_t * btn1 = lv_btn_create(this_screen);
    lv_obj_t * btn2 = lv_btn_create(this_screen);
    lv_obj_t * btn3 = lv_btn_create(this_screen);
    lv_obj_t * btn4 = lv_btn_create(this_screen);

    // 设置按钮位置（2x2 网格）
    lv_obj_set_size(btn1, 100, 100);
    lv_obj_set_size(btn2, 100, 100);
    lv_obj_set_size(btn3, 100, 100);
    lv_obj_set_size(btn4, 100, 100);

    add_img_to_btn(btn1, &memo);


    lv_obj_align(btn1, LV_ALIGN_CENTER, -60, -60);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 60, -60);
    lv_obj_align(btn3, LV_ALIGN_CENTER, -60, 60);
    lv_obj_align(btn4, LV_ALIGN_CENTER, 60, 60);

/*
    // 添加按钮图标（使用 LVGL 内置符号）
    lv_obj_t * label1 = lv_label_create(btn1);
    lv_label_set_text(label1, LV_SYMBOL_CALL " App1");
    lv_obj_center(label1);
*/
    lv_obj_t * label2 = lv_label_create(btn2);
    lv_label_set_text(label2, LV_SYMBOL_WIFI " App2");
    lv_obj_center(label2);

    lv_obj_t * label3 = lv_label_create(btn3);
    lv_label_set_text(label3, LV_SYMBOL_SETTINGS " App3");
    lv_obj_center(label3);

    lv_obj_t * label4 = lv_label_create(btn4);
    lv_label_set_text(label4, LV_SYMBOL_BLUETOOTH " App4");
    lv_obj_center(label4);

    set_btn_id(btn1, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    /*
    // 绑定按钮点击事件
    lv_obj_add_event_cb(btn1, [](lv_event_t * e) {
        lv_scr_load_anim(app1_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app1_page;
    }, LV_EVENT_CLICKED,);

    lv_obj_add_event_cb(btn2, [](lv_event_t * e) {
        lv_scr_load_anim(app2_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app2_page;
    }, LV_EVENT_CLICKED,);

    lv_obj_add_event_cb(btn3, [](lv_event_t * e) {
        lv_scr_load_anim(app3_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app3_page;
    }, LV_EVENT_CLICKED,);

    lv_obj_add_event_cb(btn4, [](lv_event_t * e) {
        lv_scr_load_anim(app4_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app4_page;
    }, LV_EVENT_CLICKED,);
    */
}

#endif
void lvgl_test(void)
{


}

int slider_counter = 0;
static void slider_timer_cb(lv_timer_t *timer) {

        printf("%d\n", slider_counter);

         if (slider_counter < 6)
         {
              lv_scr_load(get_screen(slider_counter));
              current_screen_id = slider_counter;
         }
        else if ((slider_counter >= 6) && (slider_counter < SCREEN_3_1_A)) //invalid
         {

         }
        else //type1,2,3
        {
             lv_scr_load(get_screen(slider_counter + 11));
             current_screen_id = slider_counter + 11;

        }
        printf("%d\n", current_screen_id);
        slider_counter ++;
        if (current_screen_id  >= SCREEN_COUNT - 1)
        {
            slider_counter = 0;
        }

}



void ui_data_init(void)
{
   // sprintf(current_contact, "%s", names[0]);
}

int is_static(screen_id_t id)
{
    for (int i=0; i < STATIC_SCREEN_COUNT; i++)
    {
        if (static_screens[i] == id)
            return 1;
    }
    return 0;
}
#ifdef USE_EVENT_SIMULATION

#define EVENT       0        //0:Fall   1:Call in
static void chk_evt(lv_timer_t *timer)
{
    if (v_evt.counter)
    {
        v_evt.counter--;
        if (v_evt.counter == 0)
        {
            printf("Event: %d occurs\n", v_evt.event);
            if (v_evt.event == EVT_CALL_IN)
            {
#if (EVENT== 0)
                start_auto_dial_prepare();

                goto_screen(SCREEN_FALL);
#endif

#if (EVENT== 1)

                goto_screen(SCREEN_4_2);  //Call in
#endif
            }

        }
    }
    
   

}
#endif // USE_EVENT_SIMULATION









static void btn_event_cb_brz(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target_obj(e);
    printf("---------------------------------*****************************\n");
    if(code == LV_EVENT_CLICKED) {
		 printf("***********************************\n");
        static uint8_t cnt = 0;
        cnt++;
		printf("Button: %d\n", cnt);
        /*Get the first child of the button which is the label and change its text*/
       // lv_obj_t * label = lv_obj_get_child(btn, 0);
       // lv_label_set_text_fmt(the_label, "Button: %d", cnt);
       lv_scr_load(home_screen);
    }
}

/**
 * Create a button with a label and react on click event.
 */
void create_screen_idle_home(void)
{
    idle_home_screen  = lv_obj_create(NULL);    /*Add a button the current screen*/
    screens[SCREEN_IDLE_HOME] = idle_home_screen;

	//lv_obj_set_style_bg_color(idle_home_screen, lv_color_black(), LV_PART_MAIN);  
	//lv_obj_set_style_bg_opa(idle_home_screen, LV_OPA_COVER, LV_PART_MAIN);
    
    #if 1
    // Add a background image
    lv_obj_t *bg_img = lv_img_create(idle_home_screen);  //0

    lv_img_set_src(bg_img, &bkg01); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, -35);
    
   // the_label = lv_label_create(ui_StartScreenBrz);          /*Add a label to the button*/
    //lv_label_set_text(the_label, "Button");                     /*Set the labels text*/
  
    //lv_obj_align(the_label, LV_ALIGN_CENTER, 0, -50);
    #endif
    

	//lv_obj_add_event_cb(idle_home_screen, btn_event_cb_brz, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(idle_home_screen, HandleScreenClick, LV_EVENT_CLICKED, NULL);
    
    #if 0
    lv_obj_set_pos(btn, 10, 10);                            /*Set its position*/
    lv_obj_set_size(btn, 250, 120);                          /*Set its size*/
    
    
    
    lv_obj_add_event_cb(btn, btn_event_cb_brz, LV_EVENT_ALL, NULL);           /*Assign a callback to the button*/

    the_label = lv_label_create(btn);          /*Add a label to the button*/
    lv_label_set_text(the_label, "Button");                     /*Set the labels text*/
    lv_obj_center(the_label);
    #endif
}

void check_alert(lv_event_t *e) 
{
	goto_screen(SCREEN_4_1_1);

}


void show_love(void)
{
	// Set recolor
	lv_obj_set_style_img_recolor(img_love, lv_color_hex(0xFFC0CB), 0);  // 0 表示默认状态
	
	// Set transparency
	lv_obj_set_style_img_recolor_opa(img_love, LV_OPA_COVER, 0);
	
}


void cancel_love(void)
{
	// Set recolor
	lv_obj_set_style_img_recolor(img_love, lv_color_hex(0xFFFFFF), 0);  // 0 表示默认状态
	
	// Set transparency
	lv_obj_set_style_img_recolor_opa(img_love, LV_OPA_COVER, 0);
	
}


static void slider1_event_cb(lv_event_t * e) {
    lv_obj_t * slider = lv_event_get_target(e);
    int val = (int)lv_slider_get_value(slider);
    // 此处调用你的驱动函数，如：set_brightness(val);
     mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(val));
    printf("Brightness: %d\n", val);
}

static void slider2_event_cb(lv_event_t * e) {
    lv_obj_t * slider = lv_event_get_target(e);
    int val = (int)lv_slider_get_value(slider);
    // 此处调用你的驱动函数，如：set_brightness(val);
    printf("Volume: %d\n", val);
}

void create_screen_sliders(void) 
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SLIDERS] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	//Brightness
	lv_obj_t *label1 = lv_label_create(this_screen); 

    lv_obj_set_style_text_font(label1,  &lv_font_montserrat_24, 0);
    lv_label_set_text(label1, "Brightness"); 
    lv_obj_set_style_text_color(label1, lv_color_white(), 0);
    lv_obj_align(label1, LV_ALIGN_CENTER, -80, -200);
	
    /* 创建滑块容器或直接在屏幕上创建 */
    lv_obj_t * slider1 = lv_slider_create(this_screen);
 
    lv_obj_set_size(slider1, 60, 250);      // 长条形布局
    //lv_obj_center(slider);  
    lv_obj_align(slider1, LV_ALIGN_CENTER, -80, 0);               // 居中显示
    
    /* 设置范围与初始值 */
    lv_slider_set_range(slider1, 0, 100);
    lv_slider_set_value(slider1, DEFAULT_BRIGHTNESS_LEVEL, LV_ANIM_OFF);

    /* 绑定回调函数 */
    lv_obj_add_event_cb(slider1, slider1_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* 进阶：修改背景和旋钮颜色 */
    lv_obj_set_style_bg_color(slider1, lv_palette_main(LV_PALETTE_BLUE), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider1, lv_palette_main(LV_PALETTE_GREY), LV_PART_MAIN);
    
    //Volume
    lv_obj_t *label2 = lv_label_create(this_screen); 
   
    lv_obj_set_style_text_font(label2,  &lv_font_montserrat_24, 0);
    lv_label_set_text(label2, "Volume"); 
    lv_obj_set_style_text_color(label2, lv_color_white(), 0);
    lv_obj_align(label2, LV_ALIGN_CENTER, 80, -200);
        /* 创建滑块容器或直接在屏幕上创建 */
    lv_obj_t * slider2 = lv_slider_create(this_screen);
    lv_obj_set_size(slider2, 60, 250);      // 长条形布局
    //lv_obj_center(slider);  
    lv_obj_align(slider2, LV_ALIGN_CENTER, 80, 0);               // 居中显示
    
    /* 设置范围与初始值 */
    lv_slider_set_range(slider2, 0, 100);
    lv_slider_set_value(slider2, 50, LV_ANIM_OFF);

    /* 绑定回调函数 */
    lv_obj_add_event_cb(slider2, slider2_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* 进阶：修改背景和旋钮颜色 */
    lv_obj_set_style_bg_color(slider2, lv_palette_main(LV_PALETTE_RED), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider2, lv_palette_main(LV_PALETTE_GREY), LV_PART_MAIN);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}





#define CIRCLE_X     -25
#define CIRCLE_Y     164
#define CIRCLE_GAP  25

#define WEATHER_ICON    0
#define     SET_WEATHER_ICON(weather_idx)    lv_img_set_src( lv_obj_get_child(home_screen, WEATHER_ICON),\
                                                                              weather_icon_list[weather_idx]);

static lv_obj_t* circle_array[3];
static int current_page_idx = 0;
static int x_pos[3] = {CIRCLE_X, 0, CIRCLE_GAP};
static int circle_array_layout[3] = {0, 1, 2};



static void shift_circle_array(int idx)
{
    int partner;
    if (circle_array_layout[0] == idx) return;

    if (circle_array_layout[1] == idx)
    {
        partner = 1;
    }
    else  if (circle_array_layout[2] == idx)
    {
        partner = 2;
    }
    else{
        return;
    }

    circle_array_layout[partner] = circle_array_layout[0] ;
    circle_array_layout[0] = idx;
    printf("%d   %d    %d\n", circle_array_layout[0], circle_array_layout[1], circle_array_layout[2]);
}

static void show_indicator_for_new_page(int idx)
{
        shift_circle_array(idx);
        for (int i = 0; i <3; i++)
        {
            lv_obj_set_pos( circle_array[i], x_pos[circle_array_layout[i]], CIRCLE_Y);
        }
}

static void refresh_circle_array(PageDir dir)
{
	
	if ((dir == NEXT) && (current_page_idx < 2))
	{
		current_page_idx = current_page_idx + 1;
	}
	else if ((dir == PREVIOUS) && (current_page_idx > 0))
	{
		current_page_idx = current_page_idx - 1;
	}
	show_indicator_for_new_page(current_page_idx);
	
    
}
const lv_img_dsc_t *icon_list[]  = {
    &sunny,
    &cloudy,
    &rainy,
};

typedef struct{
    lv_img_dsc_t * icon;
    char name[8];
    char val[8];

} HealthInfoUnit;

HealthInfoUnit  health_info_list[3] = {
        {&bpm_red, "HR", "73 BPM"},
        {&step,        "Steps", "7056"},
        {&sleeping, "Sleep", "9h 24m"},

};


static void load_health_info(uint8_t idx)
{
    lv_img_set_src(icon_health_data,  health_info_list[idx].icon);
    lv_label_set_text(label_health_data, health_info_list[idx].name);
    lv_label_set_text(label_health_data_val, health_info_list[idx].val);
}

 static void add_commas(char *str) {
    int len = strlen(str);
    int comma_pos = len - 3; // ��������ÿ3λ���붺��

    while (comma_pos > 0) {
        // �����ź���ַ�����ƶ�1λ
        memmove(str + comma_pos + 1, str + comma_pos, len - comma_pos + 1);
        str[comma_pos] = ','; // ���붺��
        len++; // �ַ�����������
        comma_pos -= 3; // ����������
    }
}

void refresh_step_home_scr(uint32_t val)
{
    /* refresh display-buffer with HR */
	sprintf(health_info_list[1].val, "%d", val);
    add_commas(health_info_list[1].val);
    
    if (current_page_idx == 1) load_health_info(1);
	
}

void switch_to_next_health_info(void)
{

	refresh_circle_array(NEXT);
	load_health_info(current_page_idx);
	
}

void switch_to_previous_health_info(void)
{

	refresh_circle_array(PREVIOUS);
	load_health_info(current_page_idx);
	
}

static void create_circle_array(lv_obj_t* scr, int idx)
{
   for (int i = 0; i <3; i++)
   {
          //3 circles
        lv_obj_t * circle = lv_obj_create(scr);
        if (i == idx)
        {
            lv_obj_set_size(circle, 18, 18);                    // 直径10（半径5）
            lv_obj_set_style_radius(circle, 9, 0);              // 圆角=半径，形成正圆
            lv_obj_set_style_bg_color(circle, lv_color_hex(0xffffff), 0);  //
            /* 新增：关键修复 */
            lv_obj_set_style_pad_all(circle, 0, 0);           // 移除所有内边距
            lv_obj_clear_flag(circle, LV_OBJ_FLAG_SCROLLABLE); // 禁用滚动条


        }
        else
        {
            lv_obj_set_size(circle, 10, 10);                    // 直径10（半径5）
            lv_obj_set_style_radius(circle, 5, 0);              // 圆角=半径，形成正圆
            lv_obj_set_style_bg_color(circle, lv_color_hex(0x808080), 0);  // 灰色填充
        }

        lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);   // 不透明
        lv_obj_set_style_border_width(circle, 0, 0);
        lv_obj_align(circle, LV_ALIGN_CENTER, CIRCLE_X + CIRCLE_GAP * i, CIRCLE_Y);
      //  lv_obj_set_pos(circle, CIRCLE_X + i * CIRCLE_GAP, CIRCLE_Y);


         circle_array[i] = circle;
   }


}



// home_screen
void create_screen_home(void) {

    home_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_HOME] = home_screen;
  
    lv_obj_set_style_bg_color(home_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(home_screen, LV_OPA_COVER, LV_PART_MAIN);


	//battery level(%)
	bat_v_label = lv_label_create(home_screen); //2

    lv_obj_set_style_text_font(bat_v_label,  &lv_font_montserrat_24, 0);
    lv_label_set_text(bat_v_label, ""); //
    lv_obj_set_style_text_color(bat_v_label, lv_color_white(), 0);
    lv_obj_align(bat_v_label, LV_ALIGN_CENTER, 120, -220);
    lv_obj_add_flag(bat_v_label, LV_OBJ_FLAG_HIDDEN);
    

    //battery SOC (State of Charge)
    bat_soc_label = lv_label_create(home_screen); // New label for battery percentage

    lv_obj_set_style_text_font(bat_soc_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(bat_soc_label, ""); // Will be updated by timer
    lv_obj_set_style_text_color(bat_soc_label, lv_color_white(), 0);
    lv_obj_align(bat_soc_label, LV_ALIGN_CENTER, 40, -220); // Positioned next to voltage label
	lv_obj_add_flag(bat_soc_label, LV_OBJ_FLAG_HIDDEN);

    // Weather Icon and Temperature
    lv_obj_t *weather_icon = lv_img_create(home_screen); //1

     // Weather Icon
   // SET_WEATHER_ICON(weather_cnt)
    lv_img_set_src(weather_icon, &umbrella); // Set the image source
    lv_obj_align(weather_icon, LV_ALIGN_CENTER,  -140, -160);

    //Temperature
    lv_obj_t * temp_label = lv_label_create(home_screen); //2
    
     lv_obj_set_style_text_font(temp_label,  &lv_font_montserrat_bold_42, 0);
    lv_label_set_text(temp_label, "82 \u00B0F"); //" 82 ° F"
    lv_obj_set_style_text_color(temp_label, lv_color_white(), 0);
    lv_obj_align(temp_label, LV_ALIGN_CENTER, -40, -180);

#if 1
    //Wi-Fi Icon
    wifi_img = lv_img_create(home_screen);  //3
    lv_img_set_src(wifi_img, &wifi_green);     // image source
    lv_img_set_zoom(wifi_img, 180);
    
    lv_obj_align(wifi_img, LV_ALIGN_CENTER,  -100, -230);
	lv_obj_add_flag(wifi_img, LV_OBJ_FLAG_HIDDEN);

    //BLE Icon
    lv_obj_t *ble_img = lv_img_create(home_screen);  //3
    lv_img_set_src(ble_img, &ble_sta);     // image source
    lv_img_set_zoom(ble_img, 180);
    lv_obj_align(ble_img, LV_ALIGN_CENTER,  -40, -230);
	lv_obj_add_flag(ble_img, LV_OBJ_FLAG_HIDDEN);

   // lightning Icon
    charging_img = lv_img_create(home_screen);  //3
    lv_img_set_src(charging_img, &lightning);     // image source
    lv_img_set_zoom(charging_img, 500);
    lv_obj_align(charging_img, LV_ALIGN_CENTER,  20, -230);
	lv_obj_add_flag(charging_img, LV_OBJ_FLAG_HIDDEN);

   // Low battery Icon
    lo_bat_img = lv_img_create(home_screen);  //3
    lv_img_set_src(lo_bat_img, &low_batt);     // image source
    lv_obj_align(lo_bat_img, LV_ALIGN_CENTER,  120, -180);
	lv_obj_add_flag(lo_bat_img, LV_OBJ_FLAG_HIDDEN);

     // 创建血氧标签（第一行）
    spo2_label = lv_label_create(home_screen);  //4
    lv_obj_set_style_text_font(spo2_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(spo2_label,  lv_palette_main(LV_PALETTE_BLUE), 0); //lv_color_hex(0xffffff), 0);
    lv_label_set_text(spo2_label, "SpO2: 99%");
    lv_obj_align(spo2_label, LV_ALIGN_CENTER, 0, -120);
    lv_obj_add_flag(spo2_label, LV_OBJ_FLAG_HIDDEN);

    // 创建心率标签（第二行）
    bpm_label = lv_label_create(home_screen);//5
    lv_obj_set_style_text_font(bpm_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(bpm_label, lv_palette_main(LV_PALETTE_GREEN), 0); //lv_color_hex(0xffffff), 0);
    lv_label_set_text(bpm_label, "Heart Rate: 72 BPM");
    lv_obj_align(bpm_label, LV_ALIGN_CENTER, 0, -90);
	lv_obj_add_flag(bpm_label, LV_OBJ_FLAG_HIDDEN);

#endif

    // 3. Time Label
    label_time = lv_label_create(home_screen);//6
    //lv_obj_set_style_text_font(label_time, &ui_font_Number_big, 0); // 使用大字体
    lv_obj_set_style_text_font(label_time, &lv_font_montserrat_extrabold92, 0); // 使用大字体
    lv_obj_set_style_text_color(label_time, lv_color_white(), 0);
    //lv_obj_align(label_time, LV_ALIGN_CENTER, -30, -10); // 向上偏移30像素
    lv_obj_set_pos(label_time, 30, 166);
    lv_label_set_text(label_time, "12:00");
    
    
    
    label_am_pm = lv_label_create(home_screen);//6
    lv_obj_set_style_text_font(label_am_pm, &lv_font_montserrat_bold_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_am_pm, lv_color_white(), 0);
    //lv_obj_align(label_am_pm, LV_ALIGN_CENTER, 165, -40); // 向上偏移30像素
    lv_obj_set_pos(label_am_pm, 310, 202);
    lv_label_set_text(label_am_pm, "PM");    
     
     //
    label_day = lv_label_create(home_screen);//7
    lv_obj_set_style_text_font(label_day, &lv_font_montserrat_bold_42, 0); // 小字体
    lv_obj_set_style_text_color(label_day, lv_color_hex(0xFFFFFF), 0); // 灰色
    lv_obj_align(label_day, LV_ALIGN_CENTER, -125, 30); // 底部居中，上边距20
    lv_label_set_text(label_day, "Thu");

    // 4. 创建日期标签（底部，小字体）
    label_date = lv_label_create(home_screen);//7
    lv_obj_set_style_text_font(label_date, &lv_font_montserrat_medium_42, 0); // 小字体
    lv_obj_set_style_text_color(label_date, lv_color_hex(0xC6C6CC), 0); // 灰色
    lv_obj_align(label_date, LV_ALIGN_CENTER, 55, 30); 
    lv_label_set_text(label_date, "Dec 16, '25");
  
 
   // Icon health data
    icon_health_data = lv_img_create(home_screen); //1
   // lv_img_set_src(icon_health_data,  &bpm_red);
    lv_obj_set_pos(icon_health_data, ICON_HEALTH_DATA_X, ICON_HEALTH_DATA_Y);




    //Text
    label_health_data= lv_label_create(home_screen); //2
    lv_obj_set_style_text_font(label_health_data,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label_health_data, LV_TEXT_ALIGN_LEFT, 0);

  //  lv_label_set_text(label_health_data, "HR");

    lv_obj_set_style_text_color(label_health_data, lv_color_white(), 0);
    lv_obj_set_pos(label_health_data, LABEL_HEALTH_DATA_X, LABEL_HEALTH_DATA_Y);

   //
    label_health_data_val= lv_label_create(home_screen); //2
    lv_obj_set_style_text_font(label_health_data_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_health_data_val, LV_TEXT_ALIGN_LEFT, 0);


    lv_obj_set_style_text_color(label_health_data_val, lv_color_hex(0xC6C6CC), 0); // 灰色
    lv_obj_set_pos(label_health_data_val, LABEL_HEALTH_DATA_VAL_X, LABEL_HEALTH_DATA_VAL_Y);

    load_health_info(0);
    create_circle_array(home_screen, 0);
    
    lv_obj_add_event_cb(home_screen, ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);



    //Bind SCREEN_CLICK to this_screen
    set_btn_id(home_screen, SCREEN_CLICK);

    //Add click even for the whole screen
    //lv_obj_add_event_cb(home_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

	//Add long-press even for the whole screen brz 2025-11-20
	register_as_sos_trigger(home_screen, false);
	
	//register_as_sos_trigger(EXTERNAL_PHY_BUTTON_2, true);


	//Create an 1s timer
    lv_timer_create(update_time_event_home_screen_cb, 1000, NULL);


    //lv_obj_add_event_cb(home_screen,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);

	//lv_obj_add_event_cb(home_screen,  HandleScreenLongPressRelease, LV_EVENT_RELEASED, NULL);


    //////////
   // start_auto_dial_prepare();
    /* auto_dial_timer = lv_timer_create(auto_dial_count_down_cb, 1000, NULL);
     lv_timer_pause(auto_dial_timer);
*/

}


int real_year = 2000;
int real_month = 1;
int real_day = 1;


int year;
int month;
int day;
int hour;
int minute;
int idx = 0;

lv_obj_t *year_label;
lv_obj_t *month_label;
lv_obj_t *day_label;
lv_obj_t *hour_label;
lv_obj_t *minute_label;

bool validRTC(void)
{
	
	return (month > 0) && (month <= 12) && (day > 0) && (day <=31) && (hour < 24) && (minute<60);
}

void set_RTC(void)
{
	if (validRTC())
	{
		
		cy_stc_rtc_config_t RTC_set_data =
		{
		    .sec = 0U,
		    .min = 0,
		    .hour = 11,
		    .amPm = CY_RTC_AM,
		    .hrFormat = CY_RTC_24_HOURS,
		    .dayOfWeek = CY_RTC_MONDAY,
		    .date = 1,
		    .month = 4,
		    .year = 24,
		};
		
		RTC_set_data.min = minute;
		RTC_set_data.hour = hour;
		Cy_RTC_SetDateAndTime(&RTC_set_data);
		
		//to be replaced later
		real_year = year;
		real_month = month;
		real_day = day;
	}
	//Cy_RTC_SetDateAndTimeDirect(0, 1, 14, 1, 4, 24);
}





void rtc_val_init(void)
{
    year =2000;
    month = 0;
    day = 0;
    hour = 0;
    minute = 0;
    idx = 0;

}
static void set_rtc_element(int val, int i)
{
    int k;
    char tmp[20];
    if (i % 2 == 0)
    {
        k = 10;
    }
    else
    {
        k = 1;
    }
    if (i < 2)
    {
        year += k * val;
        if (i % 2 == 0)
        {
			sprintf(tmp,  "%d*-", (int)(year / 10));
		}
        else
        {
			sprintf(tmp,  "%d-", year);
		}
        
        lv_label_set_text(year_label, tmp);
    }
    else  if (i < 4)
    {
        month += k * val;
        if (i % 2 == 0)
        {
			sprintf(tmp,  "%d*-", (int)(month / 10));
		}
        else
        {
			sprintf(tmp,  "%02d-", month);
		}
        lv_label_set_text(month_label, tmp);
    }
    else  if (i < 6)
    {
        day += k * val;
        if (i % 2 == 0)
        	sprintf(tmp,  "%d*    ", (int)(day / 10));
        else
 			sprintf(tmp,  "%02d    ", day);
        lv_label_set_text(day_label, tmp);
    }
    else  if (i < 8)
    {
        hour += k * val;
        if (i % 2 == 0)
        	sprintf(tmp,  "%d* : ", (int)(hour / 10));
        else
 			sprintf(tmp,  "%02d : ", hour);
        lv_label_set_text(hour_label, tmp);
    }
    else  if (i < 10)
    {
        minute += k * val;
        if (i % 2 == 0)
        	sprintf(tmp,  "%d*", (int)(minute / 10));
        else
 			sprintf(tmp,  "%02d", minute);
        lv_label_set_text(minute_label, tmp);
    }
}

static void clear_date_time(void)
{
	idx = 0;
	lv_label_set_text(year_label, "");
	lv_label_set_text(month_label, "");
	lv_label_set_text(day_label, "");
	lv_label_set_text(hour_label, "");
	lv_label_set_text(minute_label, "");
}

static void kb_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target_obj(e);
    if(code == LV_EVENT_VALUE_CHANGED) {
        uint32_t id = lv_buttonmatrix_get_selected_button(obj);
        const char * txt = lv_buttonmatrix_get_button_text(obj, id);

        set_rtc_element((id + 1) % 10, idx);
         idx++;
        LV_UNUSED(txt);
        //printf("%s was pressed, id = %d\n", txt, id);
        if (id == 10)
        {
			set_RTC();
			clear_date_time();
            lv_disp_load_scr(home_screen);
            current_screen_id = SCREEN_HOME;
            
          //  printf("%d-%02d-%02d %2d:%02d\n", year, month, day, hour, minute);
        }
        else if (id == 11)
        {
			clear_date_time();
            lv_disp_load_scr(home_screen);
            current_screen_id = SCREEN_HOME;
            
           // printf("Breeze: Switched to screen %d\n", current_screen_id);
            //printf("%d-%02d-%02d %2d:%02d\n", year, month, day, hour, minute);
        }
    }
}



//#define SLIDE_MODE
#ifdef SLIDE_MODE
#define SLIDE_TASK_DELAY_MS      (1000U)
int scr_idx_for_show = 0;
screen_id_t slide_tab[4] = {

		SCREEN_3_2_1_A,
		SCREEN_IDLE_HOME,
		SCREEN_HOME,
	    SCREEN_SET_RTC, 

		
	};
	

void screen_slide_action(void)
{
	
	lv_scr_load(get_screen(slide_tab[scr_idx_for_show]));
	current_screen_id = slide_tab[scr_idx_for_show];
	
	printf("scr_idx_for_show = %d\n", scr_idx_for_show);
	
}
#endif


#define USE_TEST_EVT_SIMULATION
 #ifdef USE_TEST_EVT_SIMULATION
 #define TEST_RESULT

typedef enum{
        TEST_START,
        TEST_PASS,
        TEST_FAIL

} TEST_INFO_ID_T;
 const char* info_list[3] = {
                                                "Test started",
                                                "Test Pass",
                                                "Test failed"

 };

 void show_test_info(TEST_INFO_ID_T info_id)
 {
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    lv_label_set_text(title, info_list[info_id]);
 }

void one_shot_timer_gc_cb(lv_timer_t* timer)
{
    lv_timer_del(timer);
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
    bool pass = (sram->grey_card_overall_result == 0);  /* 0=PASS */
//     printf("Grey card test done! result=%s\n", pass ? "PASS" : "FAIL");
    show_test_info(pass ? TEST_PASS : TEST_FAIL);
}
void one_shot_timer_ll_cb(lv_timer_t* timer)
{
    lv_timer_del(timer);
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
    bool pass = (sram->leakage_overall_result == 0);  /* 0=PASS */
//     printf("Light leak test done! result=%s\n", pass ? "PASS" : "FAIL");
    show_test_info(pass ? TEST_PASS : TEST_FAIL);
}
 #endif
 void start_grey_card_test(lv_event_t *e) {

    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    lv_label_set_text(title, "Test grey card");
    
    /* 通过 IPC 通知 CM33NS 执行灰卡测试 */
    core_data_exchange_cm55_send_factory_test(FACTORY_TEST_CMD_GREY_CARD);

 #ifdef USE_TEST_EVT_SIMULATION
    lv_timer_t * timer = lv_timer_create(one_shot_timer_gc_cb, 2000, NULL);
#endif
 }

  void start_leakage_test(lv_event_t *e) {

    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    lv_label_set_text(title, "Test leakage");
    
    /* 通过 IPC 通知 CM33NS 执行漏光测试 */
    core_data_exchange_cm55_send_factory_test(FACTORY_TEST_CMD_LEAKAGE);
    
 #ifdef USE_TEST_EVT_SIMULATION
    lv_timer_t * timer = lv_timer_create(one_shot_timer_ll_cb, 2000, NULL);
#endif
 }

/*******************************************************************************
 * @brief 点击 Test Result 按钮，跳转到测试结果页面
 * @details 从 SRAM 读取工厂测试结果，更新 UI，然后跳转到灰卡结果页
 ******************************************************************************/
void show_test_result_page(lv_event_t *e)
{
    (void)e;
    
//     printf("[UI_FACTORY] show_test_result_page entered\r\n");
    
    /* 从 SRAM 读取并更新灰卡/漏光 UI */
//     printf("[UI_FACTORY] calling update_grey_card\r\n");
    factory_test_update_grey_card_ui();
//     printf("[UI_FACTORY] update_grey_card done\r\n");
    
//     printf("[UI_FACTORY] calling update_leakage\r\n");
    factory_test_update_leakage_ui();
//     printf("[UI_FACTORY] update_leakage done\r\n");
    
    /* 跳转到灰卡结果页面（可左右滑动切换到漏光页面） */
//     printf("[UI_FACTORY] goto_screen SCREEN_GREY_CARD_DATA_SCROLL\r\n");
    goto_screen(SCREEN_GREY_CARD_DATA_SCROLL);
//     printf("[UI_FACTORY] goto_screen done\r\n");
}

 void clean_screen_test_entrance(void)
 {
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    lv_label_set_text(title, "Test Entrance");
 }



void create_screen_test_entrance(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_TEST_ENTRANCE] = this_screen;
    lv_obj_t * screen_test_entrance = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Title
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Test Entrance");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -230);

    //Buttons
    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);

    // Button Size
    lv_obj_set_size(btn0, 320, 80); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -160);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Factory Reset");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_center(btn_txt0);


    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);


    // Button Size
    lv_obj_set_size(btn1, 320, 80); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, -60);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "Grey Card");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);


    lv_obj_set_size(btn2, 320, 80); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 40);

    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "Light Leakage");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);


    // Add button 3
    // Create a button
    lv_obj_t *btn3 = lv_btn_create(this_screen);

    //
    lv_obj_set_size(btn3, 320, 80); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn3, LV_ALIGN_CENTER, 0, 140);

    lv_obj_t * btn_txt3 = lv_label_create(btn3);
    lv_label_set_text(btn_txt3, "Test Result");
    lv_obj_set_style_text_align(btn_txt3, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt3, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt3, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt3);

    // Add button 4 - Clear UID
    lv_obj_t *btn4 = lv_btn_create(this_screen);
    lv_obj_set_size(btn4, 320, 80);
    lv_obj_align(btn4, LV_ALIGN_CENTER, 0, 240);
    lv_obj_t * btn_txt4 = lv_label_create(btn4);
    lv_label_set_text(btn_txt4, "Clear UID");
    lv_obj_set_style_text_align(btn_txt4, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt4, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt4, &lv_font_montserrat_42, 0);
    lv_obj_center(btn_txt4);

   //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_2);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_3);

    //Bind SCREEN_TYPE4_BUTTON_3 to btn3
    set_btn_id(btn3, SCREEN_BUTTON_4);

    //Bind Clear UID button
    set_btn_id(btn4, SCREEN_BUTTON_0);

    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, start_grey_card_test, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, start_leakage_test, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn3
    lv_obj_add_event_cb(btn3, show_test_result_page, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn4 (Clear UID)
    lv_obj_add_event_cb(btn4, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}




#define NBR_OF_LINES_GREY_CARD    19
#define NBR_OF_LINES_LEAKAGE      14

//小虎：灰卡测试结果存在以下数组
//Grey card test result should be put here
float data_buff[NBR_OF_LINES_GREY_CARD][2] = {
                                             {1.76, 15.1},
                                            {1.89, 15.2},
                                            {1.85, 15.2},
                                            {1.89, 15.1},
                                            {1.83, 15.2},
                                            {1.81, 15.1},
                                            {1.84, 15.1},
                                            {1.86, 15.2},
                                            {1.9, 15.2},
                                            {1.83, 15.2},
                                            {1.84, 15.1},
                                            {1.87, 15.1},
                                            {1.87, 15.2},
                                            {1.86, 15.2},
                                            {1.82, 15.1},
                                            {1.83, 15.1},
                                            {1.86, 15.1},
                                            {1.83, 15.1},
                                            {1.82, 15.1},

};

//小虎：漏光测试结果存在以下数组
//light leakage test result should be put here
float data_buff2[NBR_OF_LINES_LEAKAGE][2] = {
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f},
};

lv_obj_t* grey_card_data_labels[NBR_OF_LINES_GREY_CARD][2];
lv_obj_t* light_leakage_data_labels[NBR_OF_LINES_LEAKAGE][2];

lv_obj_t* parent_gc;
lv_obj_t* parent_ll;
/*******************************************************************************
 * 工厂测试结果标签名定义
 ******************************************************************************/
static const char* grey_card_label_names[NBR_OF_LINES_GREY_CARD] = {
    "CH_T", "CHA1", "CHA2", "CHB1", "CHB2", "CHC1", "CHC2",
    "SA", "CHD1", "CHD2", "CHE1", "CHE2", "CHF1", "CHF2",
    "SB", "Time", "Date", "Rsv", "Rsv"
};

static const char* leakage_label_names[NBR_OF_LINES_LEAKAGE] = {
    "CH_T", "CHA1", "CHA2", "CHB1", "CHB2", "CHC1", "CHC2",
    "CHD1", "CHD2", "CHE1", "CHE2", "CHF1", "CHF2", "Overall"
};

/*******************************************************************************
 * 从 SRAM 读取工厂测试结果并更新灰卡显示
 ******************************************************************************/
void factory_test_update_grey_card_ui(void)
{
    /* 确保从 SRAM 读取到 CM33-NS 写入的最新数据 */
    __DSB();
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
//     printf("[UI_FACTORY] update_grey_card: ptr=%p, completed=%d\r\n",
//            (void*)sram, sram->grey_card_completed);
    
    /* 有效性检查：completed 只能是 0 或 1，否则是脏数据 */
    if (sram->grey_card_completed != 0 && sram->grey_card_completed != 1) {
//         printf("[UI_FACTORY] grey_card dirty data (%d), clear and skip\r\n",
//                sram->grey_card_completed);
        sram->grey_card_completed = 0;
        return;
    }
    
    if (sram->grey_card_completed == 0) {
//         printf("[UI_FACTORY] grey_card not completed, skip\r\n");
        return;  /* 灰卡测试未完成，不更新 */
    }
    
    char buf_right[48];
    
    for (int i = 0; i < NBR_OF_LINES_GREY_CARD; i++) {
        bool is_fail = FACTORY_TEST_IS_ROW_FAIL(sram->grey_card_row_result, i);
        lv_color_t color = is_fail ? lv_color_hex(0xFF0000) : lv_color_hex(0x00FF00);
        
        /* 左列标签名 */
        lv_label_set_text(grey_card_data_labels[i][0], grey_card_label_names[i]);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], color, 0);
        
        /* 右列：结果 + 换行 + 数值（只显示差值，避免过宽导致换行） */
        if (i == 7 || i == 14) {
            /* SideA/SideB 结果行 */
            sprintf(buf_right, "%s\n%s", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0] > 0.5f ? "PASS" : "FAIL");
        } else if (i == 15) {
            sprintf(buf_right, "%s\n%02.0f:%02.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0], sram->grey_card_data[i][1]);
        } else if (i == 16) {
            sprintf(buf_right, "%s\n%02.0f/%02.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0], sram->grey_card_data[i][1]);
        } else {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0]);
        }
        lv_label_set_text(grey_card_data_labels[i][1], buf_right);
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], color, 0);
    }
}

void ui_update_grey_card_data_labels(void)
{
    factory_test_update_grey_card_ui();
}

/*******************************************************************************
 * 从 SRAM 读取工厂测试结果并更新漏光显示
 ******************************************************************************/
void factory_test_update_leakage_ui(void)
{
    /* 确保从 SRAM 读取到 CM33-NS 写入的最新数据 */
    __DSB();
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
//     printf("[UI_FACTORY] update_leakage: ptr=%p, completed=%d\r\n",
//            (void*)sram, sram->leakage_completed);
    
    /* 有效性检查：completed 只能是 0 或 1，否则是脏数据 */
    if (sram->leakage_completed != 0 && sram->leakage_completed != 1) {
//         printf("[UI_FACTORY] leakage dirty data (%d), clear and skip\r\n",
//                sram->leakage_completed);
        sram->leakage_completed = 0;
        return;
    }
    
    if (sram->leakage_completed == 0) {
//         printf("[UI_FACTORY] leakage not completed, skip\r\n");
        return;  /* 漏光测试未完成，不更新 */
    }
    
    char buf_right[48];
    
    for (int i = 0; i < NBR_OF_LINES_LEAKAGE; i++) {
//         printf("[UI_FACTORY] leak row%d start\r\n", i);
        
        bool is_fail = FACTORY_TEST_IS_ROW_FAIL(sram->leakage_row_result, i);
        lv_color_t color = is_fail ? lv_color_hex(0xFF0000) : lv_color_hex(0x00FF00);
        
        /* 左列标签名 */
//         printf("[UI_FACTORY] leak row%d left txt=%s\r\n", i, leakage_label_names[i]);
        lv_label_set_text(light_leakage_data_labels[i][0], leakage_label_names[i]);
//         printf("[UI_FACTORY] leak row%d left color\r\n", i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][0], color, 0);
        
        /* 右列：结果 + 换行 + 数值（只显示差值，避免过宽导致换行） */
//         printf("[UI_FACTORY] leak row%d sprintf data0=%.0f\r\n", i, sram->leakage_data[i][0]);
        if (i == LEAKAGE_ROW_TOUCH) {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0]);
        } else if (i == LEAKAGE_ROW_OVERALL) {
            /* Overall 行：显示 PASS/FAIL，不显示数值 */
            sprintf(buf_right, "%s\n%s", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0] > 0.5f ? "PASS" : "FAIL");
        } else {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0]);
        }
//         printf("[UI_FACTORY] leak row%d right txt=%s\r\n", i, buf_right);
        lv_label_set_text(light_leakage_data_labels[i][1], buf_right);
//         printf("[UI_FACTORY] leak row%d right color\r\n", i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][1], color, 0);
        
//         printf("[UI_FACTORY] leak row%d done\r\n", i);
    }
//     printf("[UI_FACTORY] update_leakage all done\r\n");
}

void ui_update_leakage_data_labels(void)
{
    factory_test_update_leakage_ui();
}


void create_grey_card_data_labels(lv_obj_t *parent)
{
    for (int i = 0; i < NBR_OF_LINES_GREY_CARD; i++) {
        /* 左列：标签名，固定宽度 */
        grey_card_data_labels[i][0] = lv_label_create(parent);
        lv_label_set_text(grey_card_data_labels[i][0], grey_card_label_names[i]);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][0], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][0], 2, 0);
        lv_obj_set_width(grey_card_data_labels[i][0], 80);
        lv_label_set_long_mode(grey_card_data_labels[i][0], LV_LABEL_LONG_CLIP);

        /* 右列：结果+数值，固定宽度让内部换行 */
        grey_card_data_labels[i][1] = lv_label_create(parent);
        lv_label_set_text(grey_card_data_labels[i][1], "-");
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][1], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][1], 2, 0);
        lv_obj_set_width(grey_card_data_labels[i][1], 270);
        lv_label_set_long_mode(grey_card_data_labels[i][1], LV_LABEL_LONG_CLIP);
    }
 }
 
void create_light_leakage_data_labels(lv_obj_t *parent)
{
    for (int i = 0; i < NBR_OF_LINES_LEAKAGE; i++) {
        /* 左列：标签名，固定宽度 */
        light_leakage_data_labels[i][0] = lv_label_create(parent);
        lv_label_set_text(light_leakage_data_labels[i][0], leakage_label_names[i]);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(light_leakage_data_labels[i][0], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(light_leakage_data_labels[i][0], 2, 0);
        lv_obj_set_width(light_leakage_data_labels[i][0], 80);
        lv_label_set_long_mode(light_leakage_data_labels[i][0], LV_LABEL_LONG_CLIP);

        /* 右列：结果+数值，固定宽度让内部换行 */
        light_leakage_data_labels[i][1] = lv_label_create(parent);
        lv_label_set_text(light_leakage_data_labels[i][1], "-");
        lv_obj_set_style_text_color(light_leakage_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(light_leakage_data_labels[i][1], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(light_leakage_data_labels[i][1], 2, 0);
        lv_obj_set_width(light_leakage_data_labels[i][1], 270);
        lv_label_set_long_mode(light_leakage_data_labels[i][1], LV_LABEL_LONG_CLIP);
    }
 }

void create_screen_grey_card_data_scroll(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_GREY_CARD_DATA_SCROLL] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


      //Headers
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Grey Card Test");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 380);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_style_pad_all(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    lv_obj_t *current_parent = lv_obj_create(container);
    parent_gc = current_parent;
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_style_pad_all(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent,  LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    // 设置行间距（垂直方向）
    lv_obj_set_style_pad_row(current_parent, 5, 0);

    // 设置列间距（水平方向）
    lv_obj_set_style_pad_column(current_parent, 5, 0);

    // 整体内容向右偏移
    lv_obj_set_style_pad_left(current_parent, 20, 0);

    // 初始化并创建标签
    create_grey_card_data_labels(current_parent);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
        
}


void create_screen_light_leakage_data_scroll(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_LIGHT_LEAKAGE_DATA_SCROLL] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      //Headers
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Light Leakage Test");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    // Create a scrollable container
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 380);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_style_pad_all(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // Create a vertical layout (for automatically arranging paragraphs)
    lv_obj_t *current_parent = lv_obj_create(container);
    parent_ll = current_parent;
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_style_pad_all(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent,  LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    // Set line spacing (vertically)
    lv_obj_set_style_pad_row(current_parent, 5, 0);

    // Set column spacing (horizontally)
    lv_obj_set_style_pad_column(current_parent, 5, 0);

    // 整体内容向右偏移
    lv_obj_set_style_pad_left(current_parent, 20, 0);

    //Initialize data lables
    create_light_leakage_data_labels(current_parent);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

void factory_reset(void)
{
    lv_obj_t* msg = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 0);
    lv_obj_t* btn1 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 1);
    lv_obj_t* btn2 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 2);
    //Put factory reset function here
    //factory_reset_cb();
    lv_label_set_text(msg, "Factory reset done!");
    lv_obj_set_pos(msg, 0, 0);
    lv_obj_add_flag(btn1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(btn2, LV_OBJ_FLAG_HIDDEN);
    factory_rest = true;
    
   // lv_timer_t* timer = lv_timer_create(wifi_factory_reset_cb, 50, NULL);
    //lv_timer_set_repeat_count(timer, 1);
    
   // 
}

static void clear_uid_timer_cb(lv_timer_t* timer)
{
    hia_interface_clear_uid();  //清空UID
    printf("[CLEAR UID]: uid has been cleared, rebooting...\n");
    lv_timer_del(timer);
    NVIC_SystemReset();
}
void clear_uid_action(void)
{
    lv_timer_t* timer = lv_timer_create(clear_uid_timer_cb, 500, NULL);
    lv_timer_set_repeat_count(timer, 1);
}
void escape_factory_reset_screen(void)
{
    lv_obj_t* msg = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 0);
    lv_obj_t* btn1 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 1);
    lv_obj_t* btn2 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 2);
    lv_label_set_text(msg, "Are you sure?");
    lv_obj_set_pos(msg, 0, -200);
    lv_obj_clear_flag(btn1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(btn2, LV_OBJ_FLAG_HIDDEN);
}
void create_screen_factory_reset(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_FACTORY_RESET] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
  //Title
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Are you sure?");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);
    //Button
    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);
    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);
    // Button Size
    lv_obj_set_size(btn0, 320, 184); // 根据实际图片尺寸调整
    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -60);
    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Yes");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt0);
    //Button
    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);
    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);
    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整
    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 120);
    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "No");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);
    //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_1);
    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_2);
    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);
}


void create_home_screens(void)
{
    LV_EVENT_GET_COMP_CHILD = lv_event_register_id();

    lv_disp_t * dispp = lv_display_get_default();
    lv_theme_t * theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED),
                                               false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    ui_DigitalScreen_screen_init();
 /*   ui_AnalogScreen_screen_init();
    
    ui_WeatherScreen1_screen_init();
    ui_WeatherScreen2_screen_init();
    ui_HealthScreen_screen_init();
    ui_MusicScreen_screen_init();
    ui_LPScreen_screen_init();*/
    

  //  create_screen_idle_home();
  //  create_screen_home();
    
   // create_a_screen(SCREEN_IDLE);
  //  create_a_screen(SCREEN_IDLE_HOME);
    create_a_screen(SCREEN_HOME);
    create_control_panel_screens();
    
    create_setting_screens();
    create_menu_screen();
    create_notify_screens();
    create_health_screens();
    create_weather_screens();

    //create_a_screen(SCREEN_FALL);
     create_screen_fall();
    //create_a_screen(SCREEN_CALLING_SOS);

    create_a_screen(SCREEN_3_2_1_A);
    //create_a_screen(SCREEN_3_2_2_A);
    create_a_screen(SCREEN_3_1_B);
    create_a_screen(SCREEN_3_2_B);
    create_a_screen(SCREEN_3_1_2);
    create_a_screen(SCREEN_3_1_3_A);
    create_a_screen(SCREEN_3_1_4);
    //create_a_screen(SCREEN_4_1_3);
   // create_a_screen(SCREEN_4_2);
   // create_a_screen(SCREEN_4_3_1);
   // create_a_screen(SCREEN_4_3_2);
    
   // create_a_screen(SCREEN_4_3_3);
    #if 0
    create_a_screen(SCREEN_4_4_1);
	create_a_screen(SCREEN_4_4_2);
	create_a_screen(SCREEN_4_4_3);
	create_a_screen(SCREEN_4_5);
	create_a_screen(SCREEN_4_6);
    #endif

    create_a_screen(SCREEN_3_3_3_A);

    create_test_screen();
    //create_screen_voice_memo_3_1b();
    //create_screen_voice_memo_4_1_3();
    create_screen_album_cover();
    create_a_screen(SCREEN_3_5_1);
    create_a_screen(SCREEN_3_5_2);
    create_a_screen(SCREEN_3_5_3);
    create_screen_6_1();
    create_screen_6_2();
   // create_screen_5_4();

   // create_screen_weather();
    create_screen_photo();  //!!!removed for exhibition only
    //create_screen_set_rtc();
	//create_screen_power_off();
	create_screen_power_off_confirm();
	
	//create_screen_firmware_update();
    create_screen_settings_spo2_bpm();
	//create_screen_hr_start();
	//create_screen_hr_measuring();
	//create_screen_hr_result();

	//create_screen_spo2_start();
	
	//create_screen_spo2_measuring();
	
	//create_screen_spo2_result();

	create_screen_device_info();
	create_screen_device_info_scroll();
	create_screen_health_data_scroll();
	create_screen_health_data_scroll_spo2();
	create_screen_entrance_data_report();
	create_screen_step_count();
	create_screen_cancel_memo_call();
	create_screen_new_photo();



	//create_a_screen(SCREEN_4_5_B);
	//create_a_screen(SCREEN_4_5_C);
	//create_a_screen(SCREEN_4_6);
	//create_a_screen(SCREEN_4_7_1);

	create_screen_charging();
	create_screen_triggering_emergency();
	create_screen_emergency_triggered();
	create_screen_fall_simulation();
	create_screen_sliders();
	create_screen_test_entrance();
	create_screen_grey_card_data_scroll();
	create_screen_light_leakage_data_scroll();
	create_screen_factory_reset();





#if 0
	create_a_screen(SCREEN_4_6_B);
	create_a_screen(SCREEN_4_8_B);
	create_a_screen(SCREEN_4_8_A);
	create_a_screen(SCREEN_4_9_A);
	create_a_screen(SCREEN_4_9_B);
	create_a_screen(SCREEN_4_9_C);
	create_a_screen(SCREEN_4_9_D);
#endif


    LV_LOG("All Screens created!\n");
    #ifdef USE_EVENT_SIMULATION
    lv_timer_create(chk_evt, 1000, NULL);
    #endif
    
    //lv_disp_load_scr(idle_screen);
        //current_screen_id = SCREEN_IDLE;
    lv_disp_load_scr(screens[SCREEN_HOME]);
    current_screen_id = SCREEN_HOME;


}





#if 0
/********************************************************************************

How to port source code of LVGL functions?

1. Update folder assets and screens
2. Update folder ui_evnet.c
3. Add to cm55 Makefile: SEARCH+=../modules


*********************************************************************************/
/******************************************************************************
 * File Name:    main_screens.c
 * Description:  This file implements home-screen functions including
 *
 * Author:       Breeze Ji
 * Creation Date:    July 25, 2025
 * Latest Update:    May 28,2026
 * Current Version:  v1.0.1
 * Version History:
 *     v1.0.0 - 2025-07-25 - Breeze Ji - Initial version with basic functions
 *     v1.0.1 - 2025-11-21 - Breeze Ji - almost align with figma UI spec.
 * Notes:
 *
 * Copyright Information: (Optional)
 * Copyright (c) HIA Life.studio.Co., Ltd. All rights reserved.
 *****************************************************************************/

/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "main_screens.h"
#include "fall_screen.h"
#include "control_panel.h"
#include "settings.h"
#include "notify.h"
#include "health_activity.h"
#include "weather.h"
#include "ui.h"
#include "assets.h"
#include "main_screens.h"
#include "main_tables.h"
#include "lv_port_indev.h"
#include "smartwatch_app.h"
#include "main.h"
#include "rtos.h"
#include "app_state_manager.h"  // 包含application_states_t定义
// #include "wifi_interface.h"//测试wifi指标数据
#include "healthwatch_version.h"  // 包含固件版本信息
#include "lsm6ds3tr_adapter.h"  // 包含LSM6DS3TR传感器接口
#include "lv_port_disp.h"
#include "watchdog_control.h"   /* 统一看门狗控制接口 */
#include "log_control.h"
#include "core_data_exchange_types.h"  /* IPC消息类型 */
#include "ipc_communication_cm55.h"    /* IPC通信 */
#include "core_data_exchange_cm55.h"   /* IPC数据交换 */
#include "cy_ipc_pipe.h"               /* IPC管道 */
#include "wifi_ui.h"//wifi与UI交互接口层
#include "wifi_service.h"
/* SRAM 传感器数据读取模块 - 用于从CM33-NS读取PPG数据 */
#include "sensor_data_reader_cm55.h"
#include "sensor_data_shared.h"
/* 步数历史数据读取模块 - 用于显示当日历史步数 */
#include "step_history_reader_cm55.h"
#include "utc_time_shared.h"
#include "sram_layout.h"
#include "factory_test_shared.h"
#include "wifi_factory_reset.h"
/* 屏幕关闭倒计时定时器控制（用于OTA等场景） */
extern void screen_timeout_timer_stop(void);
extern void screen_timeout_timer_start(void);
extern void stop_hr_result_timer(void);
extern void start_hr_result_timer(void);

void create_menu_screen(void);


/*********************
 *      DEFINES FOR DEBUG PRINTS
 *********************/

#define DEBUG_TOUCH_EVENTS 0  // Set to 1 to enable touch event prints, 0 to disable
#define DEBUG_SCREEN_NAVIGATION 0  // Set to 1 to enable screen navigation prints, 0 to disable
// 简洁的调试打印宏
#if DEBUG_TOUCH_EVENTS
#define TOUCH_PRINT(...) printf(__VA_ARGS__)
#else
#define TOUCH_PRINT(...)
#endif

#if DEBUG_SCREEN_NAVIGATION
#define NAV_PRINT(...) printf(__VA_ARGS__)
#else
#define NAV_PRINT(...)
#endif

#if defined(MTB_DISPLAY_CO5300)
#include "mtb_display_co5300.h"
#elif defined(W4P3INCH_DISP)
#include "mtb_disp_dsi_waveshare_4p3.h"
#endif
#if ENABLE_BQ25188_CHARGER
#include "bq25188.h"
#endif
#include "bq27426.h"  // 电量计驱动头文件

/* 包含健康历史数据头文件 (CM55 版本，从 SRAM 读取) */
//#include "pah831x_health_history_cm55.h"
/* 包含健康数据 Flash 读取接口 */
#include "health_data_reader_cm55.h"
#include <time.h>

int main_dsp(void);
/* 外部变量声明 */
extern volatile application_states_t active_state;  // 应用程序状态

/* 六轴传感器数据标签 */
extern lv_obj_t * accel_data_label;

/* 六轴传感器数据定时器 */
static lv_timer_t * imu_timer;
extern lv_timer_t * spo2_measuring_timer;
extern lv_timer_t * hr_measuring_timer;

/* 定时器句柄 - 用于保存 lv_timer_create 返回值 */
static lv_timer_t *wifi_timer_home_ms = NULL;
static lv_timer_t *hr_result_update_timer_ms = NULL;
static lv_timer_t *spo2_result_update_timer_ms = NULL;
static lv_timer_t *wifi_timer_ms = NULL;
static lv_timer_t *anim_cb_timer_ms = NULL;
static lv_timer_t *anim_cb1_timer_ms = NULL;
static lv_timer_t *update_time_timer_ms = NULL;
static lv_timer_t *chk_evt_timer_ms = NULL;

extern int current_progress;

/*********************
 *      DEFINES
 *********************/
#define RESET_VALUE                       (0U)

#define TREND_ICON        9
#define WEATHER_ICON    1

#define     SET_TREND_ICON(trend_idx)             lv_img_set_src( lv_obj_get_child(home_screen, TREND_ICON), \
                                                                              trend_list[trend_idx]);

#define     SET_WEATHER_ICON(weather_idx)    lv_img_set_src( lv_obj_get_child(home_screen, WEATHER_ICON),\
                                                                              weather_icon_list[weather_idx]);

#define USE_PIC_SRC_FOR_BUTTON  //Use image src(c file) for button
//#define DEBUG_SCREEN_NAVIGATOR

#define USE_EVENT_SIMULATION  //for test only, will be removed
//#define DEMO_MODE   1  //
#define DEMO_MODE   2  //normal
#define DBG_MODE
#define USE_INDEPENDENT_TAB_FILE

#define ICON_HEALTH_DATA_X     24
#define ICON_HEALTH_DATA_Y     332

#define LABEL_HEALTH_DATA_X     80
#define LABEL_HEALTH_DATA_Y     332

#define LABEL_HEALTH_DATA_VAL_X     210
#define LABEL_HEALTH_DATA_VAL_Y     332

void power_enter_hibernate_mode(void);







/*
github url:  https://github.com/breeze428lv/SmartWatch
Update to github: 
  1. WIN+R   D:   CD D:\backup\LT-based
  2. Check status to see if local repository is updated, if not, try step 2:
     git status

  3. submit to local git repository:
     git add .
	 git commit -m "new version xxxx"
     OR
     git add mtb_shared/
     git add PSOC_Edge_Graphics_SmartWatch_Lancens/

     git commit -m "new version xxxx"
  
  4. Push to remote repository:
     git push


Get remote repository link:  git remote -v
*/
/**********************
 *      TYPEDEFS
 **********************/
#ifdef USE_EVENT_SIMULATION
typedef struct{
    int counter;
    int event;

} VirtualEvent;

typedef enum{
        EVT_CALL_IN,
        EVT_MSG_IN

} EventType;

VirtualEvent v_evt = {0, EVT_CALL_IN};


typedef enum{
        WEAK,
        MODERATE,
        STRONG

} SignalStrengthType;

typedef struct{
    int battery;
    SignalStrengthType WiFiStrength;
    SignalStrengthType BleStrength;
} StatusType;

char* strength_tab[3] = {
                                        "Weak",
                                        "Moderate",
                                        "Strong"
};

StatusType sys_status = {
        86,
        STRONG,
        WEAK
};

#endif // USE_EVENT_SIMULATION
/**********************
 *  STATIC PROTOTYPES
 **********************/


/**********************
 *  DECLARATIONS
 **********************/
LV_IMAGE_DECLARE(bkg01);
LV_IMAGE_DECLARE(pic1);
LV_IMAGE_DECLARE(pic6);

//System
LV_IMAGE_DECLARE(low_batt);

//Health trend
LV_IMAGE_DECLARE(trend_green);
LV_IMAGE_DECLARE(trend_red);

//Weather
LV_IMAGE_DECLARE(sunny);
LV_IMAGE_DECLARE(cloudy);
LV_IMAGE_DECLARE(rainy);
LV_IMAGE_DECLARE(snowy);
LV_IMAGE_DECLARE(umbrella);

//Memo
LV_IMAGE_DECLARE(memo);
LV_IMAGE_DECLARE(memo_blue);
LV_IMAGE_DECLARE(record_memo);
LV_IMAGE_DECLARE(call);
LV_IMAGE_DECLARE(icon_charging);
LV_IMAGE_DECLARE(bell);
LV_IMAGE_DECLARE(green_phone);
LV_IMAGE_DECLARE(msg);
LV_IMAGE_DECLARE(respond);
LV_IMAGE_DECLARE(btn_read);
LV_IMAGE_DECLARE(red_batt);
LV_IMAGE_DECLARE(bad_wifi);
LV_IMAGE_DECLARE(tick);
LV_IMAGE_DECLARE(done);
LV_IMAGE_DECLARE(white_ok);
LV_IMAGE_DECLARE(view);
LV_IMAGE_DECLARE(I_fell);
LV_IMAGE_DECLARE(not_fell);
LV_IMAGE_DECLARE(btn2hrs);
LV_IMAGE_DECLARE(btn5hrs);

LV_IMAGE_DECLARE(mid_rect_green_button);
LV_IMAGE_DECLARE(up_rect_green_button);
//LV_IMAGE_DECLARE(up_rect_blue_button);
LV_IMAGE_DECLARE(next_contact);
LV_IMAGE_DECLARE(btn_play_again);

LV_IMAGE_DECLARE(lightning);

LV_IMAGE_DECLARE(step);
LV_IMAGE_DECLARE(sleeping);

lv_obj_t* icon_health_data;
lv_obj_t* label_health_data;
lv_obj_t* label_health_data_val;


//Album
/*
LV_IMAGE_DECLARE(pic1);
LV_IMAGE_DECLARE(pic2);
LV_IMAGE_DECLARE(pic3);
LV_IMAGE_DECLARE(pic4);
LV_IMAGE_DECLARE(pic5);
LV_IMAGE_DECLARE(pic6);
LV_IMAGE_DECLARE(pic7);*/
LV_IMAGE_DECLARE(camera);

//LV_IMAGE_DECLARE(app);
LV_IMAGE_DECLARE(btn_qr_code);
LV_IMAGE_DECLARE(off);
LV_IMAGE_DECLARE(off_icon);
LV_IMAGE_DECLARE(mid_rect_red_button);

//FOR TEST ONLY
LV_IMAGE_DECLARE(fall);

LV_IMAGE_DECLARE(bat_sta);
LV_IMAGE_DECLARE(wifi_sta);
LV_IMAGE_DECLARE(ble_sta);
LV_IMAGE_DECLARE(bpm);
LV_IMAGE_DECLARE(bpm_red);
LV_IMAGE_DECLARE(spo2);
LV_IMAGE_DECLARE(spo2_blue);

LV_IMAGE_DECLARE(btn_green);
LV_IMAGE_DECLARE(bat_red);
LV_IMAGE_DECLARE(wifi_green);
LV_IMAGE_DECLARE(double_excl);
LV_IMAGE_DECLARE(bedtime);
LV_IMAGE_DECLARE(charging);
LV_IMAGE_DECLARE(love);

#if 0
LV_IMAGE_DECLARE(pic1);
LV_IMAGE_DECLARE(pic2);
LV_IMAGE_DECLARE(pic3);
#endif


#ifdef USE_GIF
LV_IMAGE_DECLARE(blk_watch);
LV_IMAGE_DECLARE(all_watch);
LV_IMAGE_DECLARE(a_out_002);
LV_IMAGE_DECLARE(a_out_003);
LV_IMAGE_DECLARE(a_out_004);
LV_IMAGE_DECLARE(a_out_005);
LV_IMAGE_DECLARE(a_out_006);
LV_IMAGE_DECLARE(a_out_007);
LV_IMAGE_DECLARE(a_out_008);

//Animation for charging
LV_IMAGE_DECLARE(frame_0000);
LV_IMAGE_DECLARE(frame_0001);
LV_IMAGE_DECLARE(frame_0002);
LV_IMAGE_DECLARE(frame_0003);
LV_IMAGE_DECLARE(frame_0004);
LV_IMAGE_DECLARE(frame_0005);
LV_IMAGE_DECLARE(frame_0006);
LV_IMAGE_DECLARE(frame_0007);
LV_IMAGE_DECLARE(frame_0008);
LV_IMAGE_DECLARE(frame_0009);
LV_IMAGE_DECLARE(frame_0010);
LV_IMAGE_DECLARE(frame_0011);
LV_IMAGE_DECLARE(frame_0012);
LV_IMAGE_DECLARE(frame_0013);
LV_IMAGE_DECLARE(frame_0014);
LV_IMAGE_DECLARE(frame_0015);
LV_IMAGE_DECLARE(frame_0016);
LV_IMAGE_DECLARE(frame_0017);
LV_IMAGE_DECLARE(frame_0018);
LV_IMAGE_DECLARE(frame_0019);
LV_IMAGE_DECLARE(frame_0020);
LV_IMAGE_DECLARE(frame_0021);
LV_IMAGE_DECLARE(frame_0022);
LV_IMAGE_DECLARE(frame_0023);
LV_IMAGE_DECLARE(frame_0024);
LV_IMAGE_DECLARE(frame_0025);
LV_IMAGE_DECLARE(frame_0026);
LV_IMAGE_DECLARE(frame_0027);
LV_IMAGE_DECLARE(frame_0028);
LV_IMAGE_DECLARE(frame_0029);
LV_IMAGE_DECLARE(frame_0030);
LV_IMAGE_DECLARE(frame_0031);
LV_IMAGE_DECLARE(frame_0032);
LV_IMAGE_DECLARE(frame_0033);
LV_IMAGE_DECLARE(frame_0034);
LV_IMAGE_DECLARE(frame_0035);
LV_IMAGE_DECLARE(frame_0036);
LV_IMAGE_DECLARE(frame_0037);
LV_IMAGE_DECLARE(frame_0038);

static const lv_img_dsc_t *gif_frames[] = {
    &frame_0000,
    &frame_0001,
    &frame_0002,
    &frame_0003,
    &frame_0004,
    &frame_0005,
    &frame_0006,
    &frame_0007,
    &frame_0008,
    &frame_0009,
    &frame_0010,
    &frame_0011,
    &frame_0012,
    &frame_0013,
    &frame_0014,
    &frame_0015,
    &frame_0016,
    &frame_0017,
    &frame_0018,
    &frame_0019,
    &frame_0020,
    &frame_0021,
    &frame_0022,
    &frame_0023,
    &frame_0024,
    &frame_0025,
    &frame_0026,
    &frame_0027,
    &frame_0028,
    &frame_0029,
    &frame_0030,
    &frame_0031,
    &frame_0032,
    &frame_0033,
    &frame_0034,
    &frame_0035,
    &frame_0036,
    &frame_0037,
    &frame_0038,
};
static uint8_t frame_count = sizeof(gif_frames) / sizeof(gif_frames[0]);
static uint8_t current_frame = 0;
static uint8_t current_frame1 = 0;
static lv_obj_t *gif_img;
static lv_obj_t *gif_img1;
#else
/*
static const lv_img_dsc_t *gif_frames[] = {
    &a_out_001,
    &a_out_002,
    &a_out_003,
    &a_out_004,
    &a_out_005,
    &a_out_006,
    &a_out_007,
    &a_out_008,
};*/


#endif


/**********************
 *   GLOBAL VARIABLES
 **********************/
lv_obj_t *idle_screen;
lv_obj_t *idle_home_screen;
lv_obj_t *home_screen;

lv_obj_t * the_label;

screen_id_t current_screen_id = -1;
lv_obj_t *screens[SCREEN_COUNT];

int clicked_btn_id;

extern lv_obj_t *fall_screen;

extern char ui_version[];


char * names[10] = {"Stephanie", "Michael","John", "Tommy", "Bob", "Amanda", "#", "#", "#", "#"};
int memo_contact_idx = 0;
int call_contact_idx = 0;
char current_contact[20];

lv_obj_t * btn_memo_contact;
lv_obj_t * btn_call_contact;
lv_obj_t * btn_contact_list[3];

lv_obj_t * current_photo;

lv_obj_t * label_time;
lv_obj_t * label_am_pm;
lv_obj_t * label_date;
lv_obj_t * label_day;

bool all_btn_frozen = false;

lv_obj_t *lo_bat_img;
lv_obj_t *charging_img;
lv_obj_t * img_love;
lv_obj_t * bat_v_label;
lv_obj_t * bat_soc_label;  // 电量百分比标签
bool low_battery = false;
bool is_charging = false;

bool factory_rest = false;

/**********************
 *  STATIC VARIABLES
 **********************/

static lv_obj_t *label_time2;

// 电量更新定时器
static lv_timer_t *battery_update_timer;

static const lv_img_dsc_t *trend_list[]  = {
    &trend_green,
    &trend_red,
};

static const lv_img_dsc_t *weather_icon_list[]  = {
    &sunny,
    &cloudy,
    &rainy,
    &snowy,
};
#if 1
static lv_img_dsc_t *album_pages[]  = {
   // &pic1,
    //&pic2,
   // &pic3
   &bkg01,
   &pic1,
   &pic1,
};
static lv_img_dsc_t *album_cover[3];

int album_pointer = 0;
#endif

//For test only
static uint8_t trend_cnt = 0;
static uint8_t weather_cnt = 0;
extern uint8_t test_seconds_count;

uint8_t current_spo2 = 95;  // 初始血氧值（95%是正常范围）
uint16_t current_bpm = 70;   // 初始心率值（70 BPM是正常范围）


lv_obj_t *spo2_label;
lv_obj_t *bpm_label;
static lv_obj_t * designer_label;

bool HrIsOn = false;
bool Spo2IsOn = false;
uint8_t health_monitor_mode = 0;  // PPG的几个模式，0: idle, 1: hr measurement, 2: spo2 measurement



// 获取健康监测模式的描述
const char* get_health_monitor_mode_desc(void) {
    switch(health_monitor_mode) {
        case 0:
            return "IDLE";
        case 1:
            return "HR Measurement";
        case 2:
            return "SpO2 Measurement";
        default:
            return "UNKNOWN";
    }
}


extern void set_ppg_mode_by_health_monitor_with_param(uint8_t mode);
static uint8_t fall_event = 0;  //

lv_obj_t * auto_dial_img;



// 存储当前页面和页面对象
static lv_obj_t *page0;
static lv_obj_t *page1;
static lv_obj_t *page2;
static lv_obj_t *page3;

//
extern  lv_obj_t *page_test;

static lv_obj_t * warn_label;
static lv_obj_t * warn_bg;
static lv_obj_t * warn_icon;


#define DBG_SCREEN_NUMBER 24

 void create_screen_idle(void);
 void create_screen_idle_home(void);
 void create_screen_home(void);
 //void create_screen_weather(void);
 //void create_screen_weather_details(void);
 void create_screen_album_cover(void);


 //============================================


#ifdef USE_GIF

 // 更新时间的回调函数
static void anim_cb(lv_timer_t *timer)
{
    current_frame = (current_frame + 1) % frame_count;
    lv_img_set_src(gif_img, gif_frames[current_frame]);

}

static void anim_cb1(lv_timer_t *timer)
{
    current_frame1 = (current_frame1 + 1) % frame_count;
    lv_img_set_src(gif_img1, gif_frames[current_frame1]);

}

#endif // USE_GIF




char * get_txt_for_screen(int id)
 {

     if (id == 0)
     {
         char * result = "Halloween";
         return result;
     }
     else
     {
         char * result = "";
         return result;
     }
 }

 lv_obj_t * test_screen;
 lv_obj_t * create_btn(lv_obj_t * parent, int x, int y, ButtonBodyStyle btn_body_style_type,  ShadowStyle * shadow_group);
 void add_text( lv_obj_t * parent, char* text, int x, int y, const lv_font_t* font, lv_color_t color);


/*
  Get pointer of the screen from idx as screen id
  eg. get_screen(SCREEN_COUNT) returns the real screen pointer
*/
static lv_obj_t * get_screen(screen_id_t idx)
{
    if (idx < SCREEN_COUNT)
        return screens[idx];
}

/*
   Attach btn_id to button btn
   NOTICE: here the concept of 'button' is a
               generalized one and  can also include a screen
*/
void set_btn_id(lv_obj_t * btn, int btn_id)
{
    // Allocate memory for the data
    ButtonData *data = malloc(sizeof(ButtonData));
    if (data == NULL) return;
    data->btn_id = btn_id;

    // Bind data and btn together
    lv_obj_set_user_data(btn, data);

}

//FOR TEST ONLY
void change_weather(void)
{
        weather_cnt = (weather_cnt + 1) %  WEATHER_COUNT;
        SET_WEATHER_ICON(weather_cnt)
}


//FOR TEST ONLY
void clean_up_and_start_calling(void)
{
    del_auto_dial_timer();
    test_seconds_count = 3;
}

/**
 * @brief    Switch to a new screen
 * @param    data  data from old screen, must be deleted along with the screen itself
                   if the screen is a dynamic one
 * @param    target_screen_id  id of the new screen.  eg. HOME_SCREEN
 * @return   null
 * @note     
 */


void leave_and_goto_screen(ButtonData * data, screen_id_t target_screen_id)
{
        //Dynamic screen must be deleted before leaving
         if (scr_factory_tab[current_screen_id].is_static == 0)
         {
                printf("Breeze:                                     Screen %d is dynamic, deleting....\n", current_screen_id);
                lv_obj_del(screens[current_screen_id]);  //Delete current screen
                screens[current_screen_id] = NULL;       //Remove it form record
                if (data != NULL)
                {
                    free(data);  // Free Memory occupied by data
                    printf("Free Memory occupied by data for screen %d\n", current_screen_id);
                }
         }

        // Jump to next screen
        goto_screen(target_screen_id);
        NAV_PRINT("Breeze:                                               Switched to screen %d\n", current_screen_id);

}


/**
 * @brief    Switch to a new screen triggered by a physical button
 * @param    data  data from old screen, must be deleted along with the screen itself
                   if the screen is a dynamic one
 * @param    target_screen_id  id of the new screen.  eg. HOME_SCREEN
 * @return   null
 * @note     
 */

void leave_and_goto_screen_phy_btn(screen_id_t target_screen_id)
{
        //Dynamic screen must be deleted before leaving
         if (scr_factory_tab[current_screen_id].is_static == 0)
         {
                printf("Breeze:                             Screen %d is dynamic, deleting....\n", current_screen_id);
                if (screens[current_screen_id] != NULL)
                {
                    // Free user_data (ButtonData) of all children to prevent memory leak
                    uint32_t child_cnt = lv_obj_get_child_cnt(screens[current_screen_id]);
                    for (uint32_t i = 0; i < child_cnt; i++)
                    {
                        lv_obj_t *child = lv_obj_get_child(screens[current_screen_id], i);
                        if (child != NULL)
                        {
                            ButtonData *btn_data = (ButtonData *)lv_obj_get_user_data(child);
                            if (btn_data != NULL)
                            {
                                free(btn_data);
                            }
                        }
                    }
                    lv_obj_del(screens[current_screen_id]);  //Delete current screen
                    screens[current_screen_id] = NULL;       //Remove it form record
                }
         }

        // Jump to next screen
        goto_screen(target_screen_id);
        NAV_PRINT("Breeze:                                      Switched to screen %d\n", current_screen_id);

}


static bool handle_phy_btn_for_special_cases(screen_id_t scr, int btn)
{
	#if 0
    /* if ota is not started yet, phy-btn1 brings the screen back to the previous one */
    if ((scr == SCREEN_FIRMWARE_UPDATE) && (btn == EXTERNAL_PHY_BUTTON_1) && (!ota_started))
    {
        leave_and_goto_screen_phy_btn(SCREEN_SETTINGS);
        return true;   
    }
    #endif
    
    return false;

}

/*******************************************************************************
 * @fn          HandlePhyButtonPress(int btn_id)
 *******************************************************************************
 * @brief       处理物理按钮按下事件
 * @details     根据当前屏幕和按钮ID执行相应的动作和屏幕跳转
 *              - 在HIGH_PERFORMANCE_STATE状态下会关闭PPG测量
 *              - 查找buttonActions表中定义的动作和目标屏幕
 *              - 执行关联的动作函数并跳转到目标屏幕
 * @param[in]   btn_id  按钮ID
 * @param[out]  none
 * @return      none
 * @note        该函数用于处理物理按钮（如SW1、SW2）的按下事件
 * @warning     在HIGH_PERFORMANCE_STATE状态下会停止PPG测量
 * @par         示例
 * @code
 *              HandlePhyButtonPress(EXTERNAL_PHY_BUTTON_1);
 * @endcode
 * @see         buttonActions, leave_and_goto_screen_phy_btn
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void HandlePhyButtonPress(int btn_id)
{
    // 在HIGH_PERFORMANCE_STATE状态下，关闭PPG
    set_ppg_mode_by_health_monitor_with_param(0);

    if (handle_phy_btn_for_special_cases(current_screen_id, btn_id))
        return;

    if (current_screen_id < 0 || current_screen_id >= SCREEN_COUNT)
        return;

	ButtonAction action = buttonActions[current_screen_id][btn_id];
    printf("Breeze:                                       button %d has been pressed\n", btn_id);
    //Action needed
    if (action.action != NULL) {
        action.action();  // 传递参数
    }
    

    //Jump to next screen
    if (action.targetScreen != current_screen_id)
    {
        leave_and_goto_screen_phy_btn(action.targetScreen);
    }
}


void HandleSosPhyButtonPress(void)
{
	printf("SOS button triggered!/n");

	printf("sw2 long pressed, make an SOS call right away!\n");
	all_btn_frozen = true;
	
	rest_inactive_timer();
	if (SCREEN_TRIGGERING_EMERGENCY != current_screen_id)
    {
		start_emergency_trigger_timer();
        leave_and_goto_screen_phy_btn(SCREEN_TRIGGERING_EMERGENCY);
    }
	
}


void HandleButtonPress(lv_event_t *e) {
    // 在HIGH_PERFORMANCE_STATE状态下，关闭PPG
    // if (active_state == HIGH_PERFORMANCE_STATE) {
    //     set_ppg_mode_by_health_monitor_with_param(0);
    //     printf("[BUTTON] PPG task stopped in HIGH_PERFORMANCE_STATE\n\r");
    // }
	printf("Breeze:                                      button has been pressed\n");
	if (all_btn_frozen) return;
	if ( screen_wkp_evt == 1)
	{
		screen_wkp_evt = 0;
	}
	else
	{
	    lv_obj_t *btn = lv_event_get_target(e);  // 获取触发事件的按钮
	    ButtonData *data = lv_obj_get_user_data(btn);  // 获取关联的数据
	    if (data == NULL) return;
	    if (current_screen_id < 0 || current_screen_id >= SCREEN_COUNT)
	        return;
	    ButtonAction action = buttonActions[current_screen_id][data->btn_id];
	    printf("Breeze:                                      button %d has been pressed\n", data->btn_id);
	    // 检查是否是在心率或血氧测量相关屏幕点击了按钮
	    if (current_screen_id == SCREEN_HR_RESULT || current_screen_id == SCREEN_HR_MEASURING || current_screen_id == SCREEN_HR_START ||
	        current_screen_id == SCREEN_SPO2_RESULT || current_screen_id == SCREEN_SPO2_MEASURING || current_screen_id == SCREEN_SPO2_START) {
	        // 检查按钮是否是SCREEN_BUTTON_1 (Finish按钮)
	        if (data->btn_id == SCREEN_BUTTON_1) {
	            // 如果是点击Finish按钮，停止定时器并停止PPG，无论跳转到哪个界面
	            extern TimerHandle_t input_inactivity_timer;
	            if (input_inactivity_timer != NULL) {
	                xTimerStart(input_inactivity_timer, RESET_VALUE);
	                printf("HandleButtonPress Health Measurement: Re-enabled automatic deep sleep timer\n");
	            }
	            // 重置健康监测模式为idle并停止PPG模式
                set_ppg_mode_by_health_monitor_with_param(0);
	            printf("HandleButtonPress Health Measurement: Stopped PPG measurement\n");
	        }
	    }

	    //Action needed
	    if (action.action != NULL) {
	        action.action();  // 传递参数
	    }
	
	    //Jump to next screen
	   if (action.targetScreen != current_screen_id)
	   {
	       /*
	         //Dynamic screen must be deleted before leaving
	         if (scr_factory_tab[current_screen_id].is_static == 0)
	         {
	                printf("Breeze: Screen %d is dynamic, deleting....\n", current_screen_id);
	                if (data != NULL)
	                {
	                    free(data);  // 释放 user_data 结构体本身
	                    printf("Free Memory occupied by data for screen %d\n", current_screen_id);
	                }
	                lv_obj_del(screens[current_screen_id]);
	                screens[current_screen_id] = NULL;
	         }
	
	        // Jump to next screen
	        goto_screen(action.targetScreen);
	        printf("Breeze: Switched to screen %d\n", current_screen_id);
	        */
	        leave_and_goto_screen(data, action.targetScreen);
	    }
	}

}

int is_btn_in_screen(ButtonType btn, screen_id_t screen_id) {
    if (screen_id < 0 || screen_id >= SCREEN_COUNT)
        return 0;
	int size = sizeof(buttonActions[screen_id]) / sizeof(buttonActions[screen_id][0]);
    for (int i = 0; i < size; i++) {
        if (buttonActions[screen_id][i].button == btn) {
            return 1;  // 存在
        }
    }
    return 0;  // 不存在
}


#if 1
void ui_event_screen_swiping(lv_event_t * e)
{
/*
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_GESTURE &&  lv_indev_get_gesture_dir(lv_indev_active()) == LV_DIR_LEFT) {
        lv_indev_wait_release(lv_indev_active());
		TOUCH_PRINT("LEFT SLIDING FOUND\n");
		goto_screen(SCREEN_3_5_1);
		//goto_screen()
        //_ui_screen_change(&ui_MusicScreen, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_MusicScreen_screen_init);
    }  15/1/2
*/

	lv_event_code_t event_code = lv_event_get_code(e);
	lv_dir_t swip_dir = lv_indev_get_gesture_dir(lv_indev_active());
	//printf("screen swiped! event_code:%d     swip_dir:%d\n", event_code, swip_dir);



	if(event_code == LV_EVENT_GESTURE &&\
	  			((swip_dir == LV_DIR_LEFT) || (swip_dir == LV_DIR_RIGHT)))
	{
	    lv_indev_wait_release(lv_indev_active());
		TOUCH_PRINT("LEFT SLIDING FOUND\n");
		

		
		ButtonType btn = (swip_dir == LV_DIR_LEFT)?SCREEN_SLIDE_LEFT:SCREEN_SLIDE_RIGHT;

		if (current_screen_id < 0 || current_screen_id >= SCREEN_COUNT)
		    return;

		if (!is_btn_in_screen(btn, current_screen_id)) return;

		ButtonAction action = buttonActions[current_screen_id][btn];
		// ButtonAction action = buttonActions[current_screen_id][data->btn_id];
		TOUCH_PRINT("----->>>>interrupt No. %d\n", tp_int_counter);
		if (is_no_response_touch)
	    {
			TOUCH_PRINT("screen cliked, no response\n");
	    }
		else
		{
			if (screen_wkp_evt == 1)
			{
				screen_wkp_evt = 0;
			}
			else
			{
				tp_int_counter = 0;
				TOUCH_PRINT("screen cliked, handle event\n");
			    //Execute Callback
			    if (action.action != NULL) {
			        action.action();
			    }
				
				if (action.targetScreen == SCREEN_NULL) return;
			    // Jump to next screen
			    if (action.targetScreen != current_screen_id){
			        goto_screen(action.targetScreen);
			        NAV_PRINT("Breeze:                                       Switched to screen%d\n ", action.targetScreen);
			    }
			}
		}
	}

#if 0	
	if(event_code == LV_EVENT_GESTURE &&\
	  (lv_indev_get_gesture_dir(lv_indev_active()) == LV_DIR_LEFT) ||\
	  (lv_indev_get_gesture_dir(lv_indev_active()) == LV_DIR_RIGHT))
	{
	    lv_indev_wait_release(lv_indev_active());
		TOUCH_PRINT("LEFT SLIDING FOUND\n");
		//goto_screen(SCREEN_3_5_1);
		//goto_screen()
	    //_ui_screen_change(&ui_MusicScreen, LV_SCR_LOAD_ANIM_FADE_ON, 0, 0, &ui_MusicScreen_screen_init);
		//if
	    ButtonAction action = buttonActions[current_screen_id][SCREEN_SLIDE_LEFT];
		// ButtonAction action = buttonActions[current_screen_id][data->btn_id];
		TOUCH_PRINT("----->>>>interrupt No. %d\n", tp_int_counter);
		if (is_no_response_touch)
	    {
			TOUCH_PRINT("screen cliked, no response\n");
	    }
		else
		{
			if (screen_wkp_evt == 1)
			{
				screen_wkp_evt = 0;
			}
			else
			{
				tp_int_counter = 0;
				TOUCH_PRINT("screen cliked, handle event\n");
			    //Execute Callback
			    if (action.action != NULL) {
			        action.action();
			    }

			    // Jump to next screen
			   if (action.targetScreen != current_screen_id){
			        goto_screen(action.targetScreen);
			        NAV_PRINT("Breeze:                                       Switched to screen%d\n ", action.targetScreen);
			    }
			}
		}
	}
	#endif
}

#endif
typedef struct {
   // lv_obj_t *label;
    int counter;
} TimerData;

static lv_timer_t *s_btn_unfreeze_timer = NULL;

 // 将void*类型的user_data转换为具体结构体指针
void timer_callback(lv_timer_t *timer) {
    // 将void*类型的user_data转换为具体结构体指针
    TimerData *data = (TimerData *)lv_timer_get_user_data(timer);
    
    // 使用数据更新界面
    data->counter++;
    printf("Count: %d\n", data->counter);
    
    // 示例：条件满足时删除定时器并释放内存
    if (data->counter >= 5) {
        lv_timer_del(timer);
        free(data);  // 释放动态分配的user_data内存
		all_btn_frozen = false;
		printf("******************************all buttons unlocked\n", data->counter);
		s_btn_unfreeze_timer = NULL;
    }
}

void start_btn_unfreeze(void){
   // 若已有定时器，先删除并释放资源，防止重复创建导致泄漏
	if (s_btn_unfreeze_timer != NULL) {
	    TimerData *old_data = (TimerData *)lv_timer_get_user_data(s_btn_unfreeze_timer);
	    lv_timer_del(s_btn_unfreeze_timer);
	    free(old_data);
	    s_btn_unfreeze_timer = NULL;
	}

   // 创建定时器并传递user_data
	TimerData *data = malloc(sizeof(TimerData));  // 动态分配内存
	if (data == NULL) return;
	data->counter = 0;
	//data->label = lv_label_create(lv_scr_act());
	
	s_btn_unfreeze_timer = lv_timer_create(
	    timer_callback,   // 回调函数
	    10,             // 执行周期（毫秒）
	    data              // 传递user_data指针
	);
}


void HandleSosPhyButtonRelease(void)
{
	start_btn_unfreeze();
	
	rest_inactive_timer();
	if (SCREEN_TRIGGERING_EMERGENCY != current_screen_id)
    {
		start_emergency_trigger_timer();
        leave_and_goto_screen_phy_btn(SCREEN_TRIGGERING_EMERGENCY);
    }
	
}

//
void HandleSosBtnLongPressRelease(lv_event_t *e) {
    /*After release, there will be a waiting time buffer 
     before the next effective btn click is accepted: use an one-shot timer*/
	printf("-----------------------------Released from long press\n");
	start_btn_unfreeze();
	
}

void HandleSosBtnLongPress(lv_event_t *e) {

	printf("screen long pressed, make an SOS call right away!\n");
	all_btn_frozen = true;
	//start_call_sos();
	goto_screen(SCREEN_TRIGGERING_EMERGENCY);
}

void HandleScreenLongPress(lv_event_t *e) {

	printf("screen long pressed, make an SOS call right away!\n");
	//all_btn_frozen = true;
	start_emergency_trigger_timer();
	goto_screen(SCREEN_TRIGGERING_EMERGENCY);
}

void HandleScreenClick(lv_event_t *e) {
    // lv_obj_t *btn = lv_event_get_target(e);  // 获取触发事件的按钮
    // ButtonData *data = lv_obj_get_user_data(btn);  // 获取关联的数据
    //Read action data: callback and target screen
    if (current_screen_id < 0 || current_screen_id >= SCREEN_COUNT)
        return;
    ButtonAction action = buttonActions[current_screen_id][SCREEN_CLICK];
    // ButtonAction action = buttonActions[current_screen_id][data->btn_id];
   TOUCH_PRINT("----->>>>interrupt No. %d\n", tp_int_counter);
   if (is_no_response_touch)
   {
		TOUCH_PRINT("screen cliked, no response\n");
   }
	else
	{
		if ( screen_wkp_evt == 1)
		{
			screen_wkp_evt = 0;
		}
		else
		{
			tp_int_counter = 0;
			TOUCH_PRINT("screen cliked, handle event\n");
		    //Execute Callback
		    if (action.action != NULL) {
		        action.action();
		    }
		
		    // Jump to next screen
		   if (action.targetScreen != current_screen_id){
		        goto_screen(action.targetScreen);
		       NAV_PRINT("Breeze:                                       Switched to screen%d\n ", action.targetScreen);
		    }
		}
	}
}

lv_obj_t * get_nth_child(lv_obj_t * parent, int n) {
    lv_obj_t * child = NULL;
    for (int i = 0; i <= n; i++) {
        child = lv_obj_get_child(parent, ' ');
        if (child == NULL) break; // 超出子对象数量
    }
    return child; // 返回第 n 个子对象（从 0 开始），失败返回
}

void load_next_call_contact(void)
{
    call_contact_idx = (call_contact_idx + 1) % 10;
    if (names[call_contact_idx][0] == '#')
    {
        call_contact_idx = 0;
    }
    printf("current call contact: %s", names[call_contact_idx]);

    lv_label_set_text(btn_contact_list[CALL_CONTACT_IDX_IN_TYPE4], names[call_contact_idx]);
}

void load_next_memo_contact(void)
{
    memo_contact_idx = (memo_contact_idx + 1) % 10;
    if (names[memo_contact_idx][0] == '#')
    {
        memo_contact_idx = 0;
    }
    printf("current contact: %s", names[memo_contact_idx]);

    lv_label_set_text(btn_contact_list[MEMO_CONTACT_IDX_IN_TYPE4], names[memo_contact_idx]);
}


 void screen_data_preload(int id)
 {
     if (id == 0)
     {
        char * caller = "Michael";
        snprintf(txt00, sizeof(txt00), "Call from \n %s", caller);
     }
    else if (id == SCREEN_3_2_2_A)
     {
          sprintf(txt_3_2_2_a,  "Calling\n %s", names[call_contact_idx]);
     }
     else if (id == SCREEN_3_1_A)
     {
          snprintf(txt_3_1_a, sizeof(txt_3_1_a), "Record\n Voice Memo\n for %s", current_contact);
     }
    else if (id == SCREEN_3_1_1)
     {
          //sprintf(txt_3_1_1, "%s", current_contact);
          sprintf(txt_3_1_1, "%s", names[memo_contact_idx]);

     }
    else if (id == SCREEN_3_2_1_A)
     {
         sprintf(txt_3_2_1_a, "%s", names[memo_contact_idx]);
     }
 }

int get_data_idx_for_screen(int id)
{
    if (id <  SCREEN_2_5)                //type1
        return id - SCREEN_3_1_A;
    else if (id < SCREEN_3_1_B)      //type2
        return id - SCREEN_2_5;
    else if (id < SCREEN_3_2_1_A)  //type3
        return id -SCREEN_3_1_B;
    else if (id < SCREEN_3_5_1)      //type4
        return id - SCREEN_3_2_1_A;
    else if (id < SCREEN_3_3_3_A)      //type5
        return id - SCREEN_3_5_1;
    else
        return id - SCREEN_3_3_3_A;  //type6
}

 bool is_black_text(int id)
 {
    return (id == SCREEN_3_1_2) || (id == SCREEN_4_2) || (id == SCREEN_4_3_1)\
         ||(id == SCREEN_4_4_1) || (id == SCREEN_4_4_2) || (id == SCREEN_4_4_3)\
          ||(id == SCREEN_4_7_1) || (id == SCREEN_4_9_A) || (id == SCREEN_4_9_B)\
           ||(id == SCREEN_4_9_C) || (id == SCREEN_4_9_D)\
          ||(id == SCREEN_4_6_B) || (id == SCREEN_4_8_A);
 }

 void register_as_sos_trigger(lv_obj_t * obj, bool is_btn)
 {
	if (is_btn) // 
	{
		lv_obj_add_event_cb(obj,  HandleSosBtnLongPress, LV_EVENT_LONG_PRESSED, NULL);
		lv_obj_add_event_cb(obj,  HandleSosBtnLongPressRelease, LV_EVENT_RELEASED, NULL);
	}
	else //screen
	{
		//Add long-press event for the whole screen brz 2025-11-20
    	lv_obj_add_event_cb(obj,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);
	}
 }

 /*
    UXUI URL:
       https://www.figma.com/design/wHxzp1BVqI5AOdK6l6GJyo/%E2%9C%85-RFD--Health-Watch?node-id=309-350&p=f&t=UNXWFgOFZ4fTlWnk-0
   
    Screen number list for type1
		3_1_a
		3_2_a
		3_2_2_a
		3_1_2
		3_1_4
		4_1_1
		4_2
		4_3_1
		4_3_2
		4_4_1
		4_4_2
		4_4_3
		4_5
		4_6
		4_7_1
		5_1

 */
 void create_screen_type1(int id)
 {
     screen_data_preload(id);
     ScrLayOutType1 scr_layout = screen_data_frames_1[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;
    
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
#if 0
    // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_img_set_src(bg_img, &blk_watch); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, 0);
#endif
    // Icon
    if (scr_layout.top_icon_data.pic_src != NULL)
    {
	    lv_obj_t * icon = lv_img_create(this_screen); //1
	    
	    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
	    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);
	}
    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


    lv_label_set_text(label, scr_layout.mid_text_data.text); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, scr_layout.mid_text_data.x, scr_layout.mid_text_data.y);

    //Button
    #ifdef USE_PIC_SRC_FOR_BUTTON

    //Create a button
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // Set image source for btn
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //Button Size
    lv_obj_set_size(btn, SCREEN_TYPE1_BUTTON_SIZE); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    //Button text
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);
	printf("lv_label_set_text(%s)\n", scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    if (is_black_text(id))
    
        lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x000000), 0);
    else
         lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE1_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	
	//Add long-press even for btn, brz 2025-11-20
    lv_obj_add_event_cb(btn,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);

    

	//Add long-press even for the whole screen brz 2025-11-20
    lv_obj_add_event_cb(this_screen,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    #endif // USE_PIC_SRC_FOR_BUTTON

    // For debug only
    test_screen = this_screen;
 }




/*
	Screen number list for type2
		2_5
		3_5_2
		3_5_3

*/
 void create_screen_type2(int id)
 {
    screen_data_preload(id);
    ScrLayOutType2 scr_layout = screen_data_frames_2[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); 
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, scr_layout.top_text_data.text); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, scr_layout.top_text_data.x, scr_layout.top_text_data.y);
    

    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 147); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, scr_layout.mid_btn_data.x, scr_layout.mid_btn_data.y);
    lv_obj_t * btn_txt1 = lv_label_create(btn1);
    lv_label_set_text(btn_txt1, scr_layout.mid_btn_data.text);
    lv_obj_set_style_text_align(btn_txt1, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt1, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt1, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt1);

    // Add button 2
    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    
    lv_obj_t * btn_txt = lv_label_create(btn2);
    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE2_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);
    //Bind SCREEN_TYPE2_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    //Add click even for the whole screen
   // lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);


    test_screen = this_screen;
 }



/*
	Screen number list for type3

	3_1_b
	3_2_b
	3_1_3_a
	4_3_3

*/

 void create_screen_type3(int id)
 {
     screen_data_preload(id);
     ScrLayOutType3 scr_layout = screen_data_frames_3[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);



    //Button

    // Add button


    // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, scr_layout.btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 319, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.btn_data.x, scr_layout.btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

	register_as_sos_trigger(btn, true);
	register_as_sos_trigger(this_screen, false);

    test_screen = this_screen;
 }

void save_btn_txt_pointer(int id, lv_obj_t * btn_txt)
{
    int offset = id - START_SCREEN_OF_TYPE4;
    btn_contact_list[offset] = btn_txt;

}


 void create_screen_type4(int id)
 {
     screen_data_preload(id);
     ScrLayOutType4 scr_layout = screen_data_frames_4[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);



    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, scr_layout.mid_btn_data.x, scr_layout.mid_btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, scr_layout.mid_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    save_btn_txt_pointer(id, btn_txt);



    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    //Button text
    lv_obj_t * btn2_txt = lv_label_create(btn2);
    lv_label_set_text(btn2_txt, scr_layout.bottom_btn_data.text);
	//printf("lv_label_set_text(%s)\n", scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn2_txt, LV_TEXT_ALIGN_CENTER, 0);
    if (is_black_text(id))
        lv_obj_set_style_text_color(btn2_txt, lv_color_hex(0x000000), 0);
    else
         lv_obj_set_style_text_color(btn2_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn2_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn2_txt);


    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    test_screen = this_screen;
 }



 void create_screen_type5(int id)
 {
     screen_data_preload(id);
     ScrLayOutType5 scr_layout = screen_data_frames_5[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);



    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, scr_layout.mid_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, scr_layout.mid_btn_data.x, scr_layout.mid_btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, scr_layout.mid_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    test_screen = this_screen;
 }


 void create_screen_type6(int id)
 {
     screen_data_preload(id);
     ScrLayOutType6 scr_layout = screen_data_frames_6[get_data_idx_for_screen(id)];

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[id] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  scr_layout.top_icon_data.pic_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  scr_layout.top_icon_data.x, scr_layout.top_icon_data.y);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


    lv_label_set_text(label, scr_layout.mid_text_data.text); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, scr_layout.mid_text_data.x, scr_layout.mid_text_data.y);

    //Button
    #ifdef USE_PIC_SRC_FOR_BUTTON

    //Create a button
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // Set image source for btn
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //Button Size
    lv_obj_set_size(btn, SCREEN_TYPE1_BUTTON_SIZE); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, scr_layout.bottom_btn_data.y);
    
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE1_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);


    #else

    #endif // USE_PIC_SRC_FOR_BUTTON

    // For debug only
    test_screen = this_screen;
 }

 void create_a_screen(int id)
 {
     if (id < 6)
     {
         ScreenCreators[id]();
     }

     else if (id < SCREEN_3_1_A)
     {

     }
    else if (id < SCREEN_2_5)
        create_screen_type1(id);
    else if (id < SCREEN_3_1_B)
        create_screen_type2(id);
    else if (id < SCREEN_3_2_1_A)
        create_screen_type3(id);
    else if (id < SCREEN_3_5_1)
        create_screen_type4(id);
    else  if (id < SCREEN_3_3_3_A)
        create_screen_type5(id);
    else
        create_screen_type6(id);
 }

 /**********************
 *  STATIC FUNCTIONS
 **********************/


// FOR DEBUG ONLY: create random numbers (90~99)
static uint8_t generate_random_spo2(uint8_t base) {
    int delta = rand() % 7 - 3; // 生成 -3 到 +3 的随机偏移
    int new_val = base + delta;
    return (new_val < 90) ? 90 : (new_val > 99) ? 99 : (uint8_t)new_val; // 限制在 90~99%
}

// FOR DEBUG ONLY: create random numbers (50~120)
static uint16_t generate_random_bpm(uint16_t base) {
    int delta = rand() % 5 - 2; // 生成 -2 到 +2 的随机偏移
    int new_val = base + delta;
    return (new_val < 50) ? 50 : (new_val > 120) ? 120 : (uint16_t)new_val; // 限制在 50~120 BPM
}


 static void update_time_event_home_screen_cb(lv_timer_t *timer) {

    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    if (sensor_data_get_ppg(&ppg_data)) {
        /* 更新全局变量用于显示 */
        if (ppg_data.spo2_value > 0) {
            current_spo2 = ppg_data.spo2_value;
        }
        if (ppg_data.hr_value > 0) {
            current_bpm = ppg_data.hr_value;
        }
    }

    // Refresh labels
    char spo2_text[20];
    char bpm_text[30];
    snprintf(spo2_text, sizeof(spo2_text), "SpO2: %d%%", current_spo2);
    snprintf(bpm_text, sizeof(bpm_text), "Heart Rate: %d BPM", current_bpm);

    lv_label_set_text(spo2_label, spo2_text);
    lv_label_set_text(bpm_label, bpm_text);

    // Adjust color according to the value of real time data
    if (current_spo2 < 88) {
        lv_obj_set_style_text_color(spo2_label, lv_palette_main(LV_PALETTE_YELLOW), 0);
        fall_event = 1;
    } else {
        lv_obj_set_style_text_color(spo2_label, lv_palette_main(LV_PALETTE_BLUE), 0);
        if (current_spo2 > 94)
        {
            fall_event = 0;
        }
    }

    if (current_bpm > 100) {
        lv_obj_set_style_text_color(bpm_label, lv_palette_main(LV_PALETTE_RED), 0);

    }
    else {
        lv_obj_set_style_text_color(bpm_label, lv_palette_main(LV_PALETTE_GREEN), 0);
    }

}





static void btn_event_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e); // 获取触发事件的按钮

    lv_obj_t *page1_btn = lv_obj_get_child(home_screen, 8);
    if (page1_btn != NULL && btn == page1_btn) { // 如果点击的是 Page1 的按钮

        weather_cnt = (weather_cnt + 1) %  WEATHER_COUNT;
        SET_WEATHER_ICON(weather_cnt)

    }

}


/*******************************************************************************
 * @fn          goto_screen(screen_id_t idx)
 *******************************************************************************
 * @brief       切换到指定屏幕
 * @details     切换到指定的屏幕ID，并处理相关定时器的启停
 *              - 当离开使用IMU定时器的屏幕（SCREEN_IDLE或SCREEN_DEVICE_INFO_SCROLL）时，停止IMU定时器
 *              - 当进入使用IMU定时器的屏幕（SCREEN_IDLE或SCREEN_DEVICE_INFO_SCROLL）时，启动IMU定时器
 *              - 当离开系统状态屏幕（SCREEN_SYS_STATUS）时，可选择停止电池更新定时器
 * @param[in]   idx  目标屏幕ID
 * @param[out]  none
 * @return      none
 * @note        该函数会自动管理IMU定时器和电池更新定时器的生命周期
 * @warning     无
 * @par         示例
 * @code
 *              goto_screen(SCREEN_IDLE);
 * @endcode
 * @see         start_imu_timer, stop_imu_timer, stop_battery_update_timer
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void goto_screen(screen_id_t idx)
{
    //printf("DEBUG: goto_screen - current_screen_id=%d, idx=%d\n", current_screen_id, idx);

    // 在切换屏幕前，如果当前屏幕是idle屏幕或设备信息滚动屏幕且即将切换到非这些屏幕，则停止IMU定时器
    if ((current_screen_id == SCREEN_IDLE || current_screen_id == SCREEN_DEVICE_INFO_SCROLL) &&
        idx != SCREEN_IDLE && idx != SCREEN_DEVICE_INFO_SCROLL) {
        //printf("DEBUG: Leaving screen with IMU timer, stopping IMU timer\n");
        stop_imu_timer();  // 停止IMU定时器
    }

    // 如果目标屏幕是系统状态屏幕且当前不是系统状态屏幕，停止电池更新定时器（如果存在其他屏幕需要这样做）
    if (current_screen_id == SCREEN_SYS_STATUS && idx != SCREEN_SYS_STATUS) {
        // 如果需要在离开系统状态屏幕时停止电池更新定时器，可以取消下面的注释
        // stop_battery_update_timer();
    }

        // 如果目标屏幕是idle屏幕或设备信息滚动屏幕且当前不是这些屏幕，则启动IMU定时器
    if ((idx == SCREEN_IDLE || idx == SCREEN_DEVICE_INFO_SCROLL) &&
        current_screen_id != SCREEN_IDLE && current_screen_id != SCREEN_DEVICE_INFO_SCROLL) {
        //printf("DEBUG: Entering screen with IMU timer, starting IMU timer\n");
        start_imu_timer();
    } else {
        //printf("DEBUG: Condition not met - idx=%d, current_screen_id=%d\n", idx, current_screen_id);
    }

    if (scr_factory_tab[idx].is_static == 0)
    {
        if (screens[idx] == NULL)  //screen does not exist
        {
           printf("Create screen %d\n", idx);
           create_a_screen(idx);
        }
    }

    // 进入心率结果页时重新启动定时器（防止之前被清理后无法恢复）
    if (idx == SCREEN_HR_RESULT) {
        start_hr_result_timer();
    }

    // 离开心率结果页时停止后台定时器
    if (current_screen_id == SCREEN_HR_RESULT && idx != SCREEN_HR_RESULT) {
        stop_hr_result_timer();
    }

    lv_scr_load(get_screen(idx));
    NAV_PRINT("lv_scr_load... Done\n");
    current_screen_id = idx;
}

// URL for git
static void url_event_cb(lv_event_t * e) {
 
}

void create_test_screen(void)
{
    //create_screen_type_1(SCREEN_TEST, &snowy, "  Record\nVocie Memo\n   for...");
}

void add_text( lv_obj_t * parent, char* text, int x, int y, const lv_font_t* font, lv_color_t color)
{
    lv_obj_t * btn_txt = lv_label_create(parent);
    lv_label_set_text(btn_txt, text);
    lv_obj_set_style_text_color(btn_txt, color, 0);
    lv_obj_set_style_text_font(btn_txt, font, 0); // 使用大字体
    //lv_obj_center(btn_txt);
    lv_obj_align(btn_txt, LV_ALIGN_CENTER, x, y);
}

#ifdef USE_EVENT_SIMULATION
static void virtual_event_cb(lv_event_t * e)
{
    v_evt.counter = 3;
}
#endif // USE_EVENT_SIMULATOR
/*************************wifi指标测试开始***************************/
extern lv_obj_t * accel_data_label;
extern lv_obj_t * status_text_label;
extern lv_obj_t * rssi_text_label;
extern lv_obj_t * per_text_label;
extern lv_obj_t * band_text_label;
extern lv_obj_t * wifi_status_label;
extern lv_obj_t * wifi_rssi_label;
extern lv_obj_t * wifi_per_label;
extern lv_obj_t * wifi_band_label;
extern lv_obj_t * wifi_img;
extern lv_obj_t * wifi_mac_text_label;
extern lv_obj_t * mqtt_status_text_label;
extern lv_obj_t * bt_mac_text_label;
extern lv_obj_t * bt_status_text_label;



/*************************wifi指标测试结束***************************/

static void wifi_timer_home(lv_timer_t *timer) {
    bool is_connected = hia_interface_get_network_is_connected();
    int16_t rssi = 0;
    float per = 0.0f;
    uint8_t band = 0;
    hia_interface_get_wifi_signal_strength(&rssi);
    hia_interface_get_wifi_packet_error_rate(&per);
    hia_interface_get_wifi_band(&band);
    char status_text[32];
    char rssi_text[32];
    char per_text[32];
    char band_text[32];
    snprintf(status_text, sizeof(status_text), "Wifi Status: %s", is_connected ? "Connected" : "Disconnected");
    snprintf(rssi_text, sizeof(rssi_text), "RSSI: %d dBm", rssi);
    snprintf(per_text, sizeof(per_text), "PER: %.2f%%", per);
    snprintf(band_text, sizeof(band_text), "Band: %s", band == 1 ? "2.4G" : (band == 2 ? "5G" : "--"));
    lv_label_set_text(wifi_status_label, status_text);
    lv_label_set_text(wifi_rssi_label, rssi_text);
    lv_label_set_text(wifi_per_label, per_text);
    lv_label_set_text(wifi_band_label, band_text);
}

/*******************************************************************************
 * @fn          imu_timer_cb(lv_timer_t *timer)
 *******************************************************************************
 * @brief       六轴传感器数据定时器回调函数
 * @details     每秒更新一次加速度计和陀螺仪数据，并在界面上显示
 *              读取LSM6DS3TR传感器的原始数据并格式化显示
 * @param[in]   timer  LVGL定时器指针
 * @param[out]  none
 * @return      none
 * @note        该函数每1000ms被调用一次，用于更新传感器数据显示
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(imu_timer_cb, 1000, NULL);
 * @endcode
 * @see         start_imu_timer, stop_imu_timer
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void imu_timer_cb(lv_timer_t *timer) {
    // 读取六轴传感器数据
    int16_t acc[3] = {0};   /* 加速度计数据 [x, y, z] */
    //int16_t gyro[3] = {0};  /* 陀螺仪数据 [x, y, z] */
    //int16_t temp = 0;       /* 温度数据 */
    #if ENABLE_LSM6DS3TR_READ_DATA_IN_MAINSCREAN//开关在main.h
    // 调用LSM6DS3TR读取函数
    uint8_t result = lsm6ds3tr_c_hia_read_raw(acc);
    #endif
    // 更新加速度计数据显示
    char accel_text[64];
    snprintf(accel_text, sizeof(accel_text), "Acc: X=%d, Y=%d, Z=%d", acc[0], acc[1], acc[2]);
    lv_label_set_text(accel_data_label, accel_text);

    // 更新陀螺仪数据显示
    // char gyro_text[64];
    // snprintf(gyro_text, sizeof(gyro_text), "Gyr: X=%d, Y=%d, Z=%d", gyro[0], gyro[1], gyro[2]);
    // lv_label_set_text(gyro_data_label, gyro_text);

    // 打印到串口（可选）
    //printf("[LSM6DS3TR]:imu_timer_cb_%s\r\n", accel_text);
    //printf("[LSM6DS3TR]:imu_timer_cb_%s\r\n", gyro_text);
}

void create_screen_idle(void) {

    idle_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_IDLE] = idle_screen;

    lv_obj_set_style_bg_color(idle_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(idle_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Firmware Version
    lv_obj_t * firmware_version_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(firmware_version_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(firmware_version_label, lv_color_white(), 0);
    char firmware_version_str[80];
    snprintf(firmware_version_str, sizeof(firmware_version_str), "FW: %s", get_version());
    lv_label_set_text(firmware_version_label, firmware_version_str);
    lv_obj_align(firmware_version_label, LV_ALIGN_CENTER, 0, -170);

    //Build Time
    lv_obj_t * build_time_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(build_time_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(build_time_label, lv_color_white(), 0);
    char build_time_str[80];
    snprintf(build_time_str, sizeof(build_time_str), "Build: %s %s", __DATE__, __TIME__);
    lv_label_set_text(build_time_label, build_time_str);
    lv_obj_align(build_time_label, LV_ALIGN_CENTER, 0, -150);

    //Version
    lv_obj_t * version_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(version_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(version_label, lv_color_white(), 0);
    lv_label_set_text(version_label, ui_version);
    lv_obj_align(version_label, LV_ALIGN_CENTER, 0, -130);

    //Accelerometer Data
    accel_data_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(accel_data_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(accel_data_label, lv_color_white(), 0);
    lv_label_set_text(accel_data_label, "Acc: X=0, Y=0, Z=0");
    lv_obj_align(accel_data_label, LV_ALIGN_CENTER, 0, -110);

    //Gyroscope Data
    // gyro_data_label = lv_label_create(idle_screen);
    // lv_obj_set_style_text_font(gyro_data_label, &lv_font_montserrat_18, 0);
    // lv_obj_set_style_text_color(gyro_data_label, lv_color_white(), 0);
    // lv_label_set_text(gyro_data_label, "Gyr: X=0, Y=0, Z=0");
    // lv_obj_align(gyro_data_label, LV_ALIGN_CENTER, 0, -90);


/*************************wifi指标测试开始***************************/
    // wifi数据定时更新数据
    bool is_connected = hia_interface_get_network_is_connected();
    int16_t rssi = 0;
    float per = 0.0f;
    hia_interface_get_wifi_signal_strength(&rssi);
    hia_interface_get_wifi_packet_error_rate(&per);

    char status_text[32];
    char rssi_text[32];
    char per_text[32];
    
    snprintf(status_text, sizeof(status_text), "Wifi Status: %s", is_connected ? "Connected" : "Disconnected");
    snprintf(rssi_text, sizeof(rssi_text), "RSSI: %d dBm", rssi);
    snprintf(per_text, sizeof(per_text), "PER: %.2f%%", per);
    printf("%s, %s, %s\n", status_text, rssi_text, per_text);
    
    //Version
    status_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(status_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(status_text_label, lv_color_white(), 0);
    lv_label_set_text(status_text_label, status_text);
    lv_obj_align(status_text_label, LV_ALIGN_CENTER, 0, -60);
    //RSSI
    rssi_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(rssi_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(rssi_text_label, lv_color_white(), 0);
    lv_label_set_text(rssi_text_label, rssi_text);
    lv_obj_align(rssi_text_label, LV_ALIGN_CENTER, 0, -30);
    //PER
    per_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(per_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(per_text_label, lv_color_white(), 0);
    lv_label_set_text(per_text_label, per_text);
    lv_obj_align(per_text_label, LV_ALIGN_CENTER, 0, 30);
    //Band
    band_text_label = lv_label_create(idle_screen);
    lv_obj_set_style_text_font(band_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(band_text_label, lv_color_white(), 0);
    lv_label_set_text(band_text_label, "Band: --");
    lv_obj_align(band_text_label, LV_ALIGN_CENTER, 0, 60);

    //Create an 1s timer
   // lv_timer_create(wifi_timer, 2000, NULL);

    // 注意：IMU定时器不在这里创建，只在进入idle屏幕时创建
	/*************************wifi指标测试结束***************************/

#ifdef USE_GIT
    lv_obj_t * btn = lv_btn_create(idle_screen);
    lv_obj_set_size(btn, 80, 30);
    lv_obj_set_style_bg_color(btn, lv_palette_main(LV_PALETTE_GREEN), 0);
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, "Github");
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 150);
#endif

#if 0
    lv_obj_t * btn_evt = lv_btn_create(idle_screen);
    lv_obj_set_size(btn_evt, 100, 100);
    lv_obj_set_style_radius(btn_evt, 50, LV_PART_MAIN); // 左侧圆角
    lv_obj_set_style_bg_color(btn_evt, lv_palette_main(LV_PALETTE_RED), 0);
   // lv_obj_t * label_evt = lv_label_create(btn_evt);
  //  lv_label_set_text(label_evt, "Event");
    lv_obj_align(btn_evt, LV_ALIGN_CENTER, 0, 130);
    //Add click event for "Event" button
    lv_obj_add_event_cb(btn_evt, virtual_event_cb, LV_EVENT_CLICKED, NULL);

#endif // USE_EVENT_SIMULATION


    //Add click event for the whole screen
    lv_obj_add_event_cb(idle_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

#ifdef USE_GIT
    //Add click event for "Github" button
    lv_obj_add_event_cb(btn, url_event_cb, LV_EVENT_CLICKED, NULL);
#endif
/*

    // 1. 创建 GIF 对象
    lv_obj_t * gif = lv_gif_create(lv_scr_act());

    // 2. 设置 GIF 文件路径（支持本地文件系统或嵌入式存储）
    lv_gif_set_src(gif, "S:/path/to/your_animation.gif");  // 例如 SPI Flash 中的路径

    // 3. 可选：设置循环播放（默认 true）
    lv_gif_set_loop(gif, true);  // true = 循环播放，false = 播放一次

    // 4. 可选：调整 GIF 显示大小（按原始尺寸或缩放）
    lv_obj_set_size(gif, 200, 200);  // 缩放至 200x200
    lv_obj_center(gif);              // 居中显示
*/
#if 0
#ifdef USE_GIF

    // 2. 创建 GIF 对象
//ffmpeg -i fish.gif a_output_%03d.png
    gif_img = lv_img_create(idle_screen);
  //  lv_img_set_src(bg_img, &watch); // 设置图片源
    lv_img_set_src(gif_img, &gif_frames[0]); // 设置图片源
    lv_obj_align(gif_img,  LV_ALIGN_CENTER, 0, 70);

   lv_timer_create(anim_cb, 200, NULL);
#endif // USE_GIF
#endif // 0
# if (DEMO_MODE == 0)
    test_screen = idle_screen;
#endif
}



lv_obj_t * charging_label;
lv_timer_t *charging_timer;
static void charging_ui_timer(lv_timer_t *timer)
{
	static bool percentage_phase = false;
	char tmp[8];
	uint8_t bat_val = bq27426_get_soc();  /* 使用 SOC 寄存器值，与其他界面保持一致 */
    snprintf(tmp, sizeof(tmp), "%d%%", bat_val);

	if (percentage_phase)
	{
		lv_obj_set_style_text_font(charging_label, &lv_font_montserrat_48, 0);
		lv_label_set_text(charging_label, tmp);
		percentage_phase = false;
	}
	else
	{
		lv_obj_set_style_text_font(charging_label, &lv_font_montserrat_36, 0);
		lv_label_set_text(charging_label, "Charging...");
		percentage_phase = true;
	}
	
	
}

static bool is_charging_now = false;
void ui_start_charging(void)
{
	goto_screen(SCREEN_CHARGING); //!!!to be optimized, clean-up work needed
	lv_timer_resume(charging_timer);
	is_charging_now = true;
}

void ui_stop_charging(void)
{
	goto_screen(SCREEN_HOME); //!!!to be optimized, clean-up work needed
	lv_timer_pause(charging_timer);
	is_charging_now = false;
}

void flip_charging(void)
{
	if (is_charging_now) 
		ui_stop_charging();
	else
 		ui_start_charging();
	
}

void create_screen_charging(void)
 {

    lv_obj_t * this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_CHARGING] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	lv_obj_t *icon_bat_charging = lv_img_create(this_screen); //1

    lv_img_set_src(icon_bat_charging, &charging); // Set the image source
    lv_obj_align(icon_bat_charging, LV_ALIGN_CENTER,  0, -170);

    //
    charging_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(charging_label, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(charging_label, lv_color_white(), 0);

    lv_label_set_text(charging_label, "Charging...");
    lv_obj_align(charging_label, LV_ALIGN_CENTER, 0, 0);

 
    //Create an 2s timer
    charging_timer = lv_timer_create(charging_ui_timer, 2000, NULL);
	lv_timer_pause(charging_timer);

}


void create_screen_album_cover(void) {
	lv_obj_t * this_screen = lv_obj_create(NULL);
	screens[SCREEN_ALBUM_COVER] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_scroll_dir(this_screen, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    lv_obj_set_style_clip_corner(this_screen, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(this_screen, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）
    
    lv_obj_t *camera_icon = lv_img_create(this_screen); //1

    lv_img_set_src(camera_icon, &camera); // Set the image source
    lv_obj_align(camera_icon, LV_ALIGN_CENTER,  0, -170);

    int len = sizeof(album_pages)/sizeof(album_pages[0]);

    //printf("++++++++++++++++++++++++++++++++++++++++++++++len = %d\n", len);
    //load album cover
    album_cover[0] = (lv_img_dsc_t*)album_pages[album_pointer];
    album_cover[1] = (lv_img_dsc_t*)album_pages[(album_pointer + len - 1) % len];
    album_cover[2] = (lv_img_dsc_t*)album_pages[(album_pointer + 1) % len];

        // 2. 获取图片尺寸
    lv_image_header_t header;
    lv_img_dsc_t _pic1 = *album_cover[0];
    lv_img_dsc_t _pic2 = *album_cover[1];
    lv_img_dsc_t _pic3 = *album_cover[2];
    int gap = 15;

    int size1 = 200;
    int size2 = 200;
    int size3 = 200;
    int size_h = 168;
    int extra_zoom = 255;

    int pos2 = -(int)((size1 + size2) / 2) - gap;
    int pos3 = (int)((size1 + size3) / 2) + gap;


    // 2. 添加中间图片（正常显示）
    lv_obj_t * img_frame = lv_img_create(this_screen);
    lv_obj_set_size(img_frame, size1, size_h);
    lv_obj_center(img_frame);
    lv_obj_set_style_bg_color(img_frame, lv_color_hex(0x0), 0);
    lv_obj_set_style_radius(img_frame, 20, 0);

	lv_obj_set_scroll_dir(img_frame, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_style_clip_corner(img_frame, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(img_frame, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）


    lv_obj_t * img_center = lv_img_create(img_frame);
    lv_img_set_src(img_center, album_cover[0]);
    lv_img_set_zoom(img_center, 150);//130); // 中间图片较大
    lv_obj_align(img_center, LV_ALIGN_CENTER, 0, 0);


    lv_obj_t * img_frame_left = lv_img_create(this_screen);
    lv_obj_set_size(img_frame_left, size2, size_h);
    //lv_obj_center(img_frame_left);
     lv_obj_align(img_frame_left, LV_ALIGN_CENTER, pos2, 0);
    lv_obj_set_style_bg_color(img_frame_left, lv_color_hex(0x0), 0);
    lv_obj_set_style_radius(img_frame_left, 20, 0);

    lv_obj_set_scroll_dir(img_frame_left, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_style_clip_corner(img_frame_left, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(img_frame_left, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）

    // 3. 添加左侧图片（部分裁剪）
    lv_obj_t * img_left = lv_img_create(img_frame_left);//(album);
    lv_img_set_src(img_left, album_cover[1]);
    lv_img_set_zoom(img_left, extra_zoom); // 与中间图片同尺寸
    lv_obj_center(img_left);
   // lv_obj_align(img_left, LV_ALIGN_CENTER, pos2, 0); // 向左偏移，超出容器被裁剪

    lv_obj_t * img_frame_right = lv_img_create(this_screen);
    lv_obj_set_size(img_frame_right, size3, size_h);
    //lv_obj_center(img_frame_left);
     lv_obj_align(img_frame_right, LV_ALIGN_CENTER, pos3, 0);
    lv_obj_set_style_bg_color(img_frame_right, lv_color_hex(0x0), 0);
    lv_obj_set_style_radius(img_frame_right, 20, 0);


    lv_obj_set_scroll_dir(img_frame_right, LV_DIR_VER); // 仅允许垂直滚动（禁用水平滚动）
    // 关键：允许子对象溢出容器边界（模拟 overflow: hidden）
    lv_obj_set_style_clip_corner(img_frame_right, true, 0); // 启用裁剪
    lv_obj_set_scroll_snap_x(img_frame_right, LV_SCROLL_SNAP_NONE); // 禁用滚动（避免干扰）

    // 4. 添加右侧图片（部分裁剪）
    lv_obj_t * img_right = lv_img_create(img_frame_right);
    lv_img_set_src(img_right, album_cover[2]);
    lv_img_set_zoom(img_right, extra_zoom);
    //lv_obj_align(img_right, LV_ALIGN_CENTER, pos3, 0); // 向右偏移
    lv_obj_center(img_right);


    // Add button 'View Photos'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 150); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "View Photos");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);


    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    
    
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    
}


static void load_next_photo(void)
{

    album_pointer++;
    if (album_pointer >= sizeof(album_pages)/sizeof(album_pages[0]))
    {
        album_pointer = 0;
    }
    lv_img_set_src(current_photo, (lv_img_dsc_t*)album_pages[album_pointer]);

}



static void create_screen_photo(void) {

    lv_obj_t * this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_PHOTO] =this_screen;

    current_photo= lv_img_create(this_screen);
    lv_img_set_src(current_photo, (lv_img_dsc_t*)album_pages[album_pointer]); // Picture source
   // lv_obj_center(current_photo);
    lv_obj_align(current_photo, LV_ALIGN_CENTER, 0, -35);

    // Add button 'View Photos'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 143); //

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);
    
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Next Photo");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

}


void create_screen_new_photo(void) {

    lv_obj_t * this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_NEW_PHOTO] =this_screen;


    lv_obj_t *photo= lv_img_create(this_screen);
    lv_img_set_src(photo, &bkg01); // Picture source
   // lv_obj_center(current_photo);
    lv_obj_align(photo, LV_ALIGN_CENTER, 0, -35);

    // Add button "Send Love"
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 143); //

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);
   
    img_love = lv_img_create(img_btn);
    lv_img_set_src(img_love, &love);  
    lv_obj_align(img_love, LV_ALIGN_CENTER,  -110, 0);  
   
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Send Love");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    //lv_obj_center(btn_txt);
    lv_obj_align(btn_txt, LV_ALIGN_CENTER,  30, 0);  

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

}


#if 1
    #if 0
// home_screen
static void create_screen_home(void) {

    home_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_HOME] = home_screen;

    // Add a background image
    lv_obj_t *bg_img = lv_img_create(home_screen);  //0

    lv_img_set_src(bg_img, &blk_watch); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, 0);

    // Weather Icon and Temperature
    lv_obj_t *weather_icon = lv_img_create(home_screen); //1

     // Weather Icon
    SET_WEATHER_ICON(weather_cnt)
   // lv_img_set_src(weather_icon, weather_icon_list[SNOWY]); // Set the image source
    lv_obj_align(weather_icon, LV_ALIGN_CENTER,  -160, -180);

    //Temperature
    lv_obj_t * temp_label = lv_label_create(home_screen); //2
     lv_obj_set_style_text_font(temp_label,  &lv_font_montserrat_42, 0);
    lv_label_set_text(temp_label, "82 \u00B0F"); //" 82 ° F"
    lv_obj_set_style_text_color(temp_label, lv_color_white(), 0);
    lv_obj_align(temp_label, LV_ALIGN_CENTER, -60, -180);

   // Low battery Icon
    lv_obj_t *lo_bat_img = lv_img_create(home_screen);  //3
    lv_img_set_src(lo_bat_img, &low_batt);     // image source
    lv_obj_align(lo_bat_img, LV_ALIGN_CENTER,  120, -180);


#if 1
     // 创建血氧标签（第一行）
    spo2_label = lv_label_create(home_screen);  //4
    lv_obj_set_style_text_font(spo2_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(spo2_label, "SpO2: --%");
    lv_obj_align(spo2_label, LV_ALIGN_CENTER, 0, -140);

    // 创建心率标签（第二行）
    bpm_label = lv_label_create(home_screen);//5
    lv_obj_set_style_text_font(bpm_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(bpm_label, "Heart Rate: --- BPM");
     lv_obj_align(bpm_label, LV_ALIGN_CENTER, 0, -110);

     lv_obj_add_flag(spo2_label, LV_OBJ_FLAG_HIDDEN);
     lv_obj_add_flag(bpm_label, LV_OBJ_FLAG_HIDDEN);

#endif

    // 3. Time Label
    label_time = lv_label_create(home_screen);//6
    lv_obj_set_style_text_font(label_time, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_set_style_text_color(label_time, lv_color_white(), 0);
    lv_obj_align(label_time, LV_ALIGN_CENTER, 0, -40); // 向上偏移30像素


    // 4. 创建日期标签（底部，小字体）
    label_date = lv_label_create(home_screen);//7
    lv_obj_set_style_text_font(label_date, &lv_font_montserrat_24, 0); // 小字体
    lv_obj_set_style_text_color(label_date, lv_color_hex(0xAAAAAA), 0); // 灰色
    lv_obj_align(label_date, LV_ALIGN_CENTER, 0, 0); // 底部居中，上边距20
/*************************wifi指标测试开始***************************/
    // WiFi Status Label
    wifi_status_label = lv_label_create(home_screen);
    lv_obj_set_style_text_font(wifi_status_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(wifi_status_label, "Status: --");
    lv_obj_align(wifi_status_label, LV_ALIGN_CENTER, 0, 30);

    // WiFi RSSI Label
    wifi_rssi_label = lv_label_create(home_screen);
    lv_obj_set_style_text_font(wifi_rssi_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(wifi_rssi_label, "RSSI: -- dBm");
    lv_obj_align(wifi_rssi_label, LV_ALIGN_CENTER, 0, 60);

    // WiFi PER Label
    wifi_per_label = lv_label_create(home_screen);
    lv_obj_set_style_text_font(wifi_per_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(wifi_per_label, "PER: --%");
    lv_obj_align(wifi_per_label, LV_ALIGN_CENTER, 0, 90);
    // WiFi Band Label
    wifi_band_label = lv_label_create(home_screen);
    lv_obj_set_style_text_font(wifi_band_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(wifi_band_label, "Band: --");
    lv_obj_align(wifi_band_label, LV_ALIGN_CENTER, 0, 120);
    if (wifi_timer_home_ms != NULL) {
        lv_timer_del(wifi_timer_home_ms);
    }
    wifi_timer_home_ms = lv_timer_create(wifi_timer_home, 2000, NULL);
/*************************wifi指标测试结束***************************/
    #if 0
    // Add button FOR TEST ONLY
    lv_obj_t *btn = lv_btn_create(home_screen);//8
    lv_obj_remove_style_all(btn);
   // lv_obj_set_size(btn, 100, 50);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -100); // 底部居中

    lv_obj_t * img = lv_img_create(btn);
    //lv_img_set_src(img, &btn_view_alerts);
    lv_img_set_src(img, &fall);

    set_btn_id(btn, SCREEN_HOME_BUTTON_VIEW_ALERTS);

    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // 绑定点击事件
#endif
    // Health status trend-green icon
    lv_obj_t *trend_img = lv_img_create(home_screen);  //9
    lv_img_set_src(trend_img, &trend_green);     // image source
    lv_obj_align(trend_img, LV_ALIGN_BOTTOM_MID,  0, -160);
  //  lv_obj_add_flag(trend_img, LV_OBJ_FLAG_HIDDEN);  //hide the icon


#ifdef USE_GIF
    // Create an image
  /*  gif_img = lv_img_create(home_screen1);
    lv_img_set_src(gif_img, &gif_frames[0]); // image source
    lv_obj_align(gif_img,  LV_ALIGN_CENTER, 0, 70);*/
#endif // USE_GIF

    //Bind SCREEN_CLICK to this_screen
    //set_btn_id(home_screen, SCREEN_CLICK);

    //Add click even for the whole screen
     lv_obj_add_event_cb(home_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

   // lv_obj_add_event_cb(home_screen,  HandleButtonPress, LV_EVENT_CLICKED, NULL);


    //////////
   // start_auto_dial_prepare();
    /* auto_dial_timer = lv_timer_create(auto_dial_count_down_cb, 1000, NULL);
     lv_timer_pause(auto_dial_timer);
*/




# if (DEMO_MODE == 0)
    test_screen = home_screen;
#endif
}
   #endif

#endif


#if 0
/*
    Weather Screens
*/
//3.1.2
void create_screen_weather(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_WEATHER] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Weather Icon and Temperature
   /* lv_obj_t *icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon, img_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -180);
*/

    // weather_name

    lv_obj_t *label_weather_name = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_weather_name, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_weather_name, lv_color_white(), 0);
     lv_label_set_text(label_weather_name, weather_data.weather_name);
    lv_obj_align(label_weather_name, LV_ALIGN_CENTER, -100, 50); // 向上偏移30像素


     // Chance of rain/snow
    char rain_chance_text[8];
    snprintf(rain_chance_text, sizeof(rain_chance_text), "%d%%", weather_data.rain_chance);
    lv_obj_t *label_rain_chance = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_rain_chance, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_rain_chance, lv_color_white(), 0);
     lv_label_set_text(label_rain_chance, rain_chance_text);
    lv_obj_align(label_rain_chance, LV_ALIGN_CENTER, 80, -150); // 向上偏移30像素

    //umbrella
     lv_obj_t * umbrella_icon = lv_img_create(this_screen);
     lv_img_set_src(umbrella_icon, &umbrella);
     lv_obj_align(umbrella_icon, LV_ALIGN_CENTER,  150, -150);

    //Temperature
    lv_obj_t *label_temp = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_temp, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_set_style_text_color(label_temp, lv_color_white(), 0);
    lv_label_set_text(label_temp, weather_data.temperature);
    lv_obj_align(label_temp, LV_ALIGN_CENTER, -100, -40); // 向上偏移30像素
    //°F
    lv_obj_t *label_F = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_F, &lv_font_montserrat_24, 0); // 使用小字体
    lv_obj_set_style_text_color(label_F, lv_color_white(), 0);
    lv_label_set_text(label_F, " \u00B0F");
    lv_obj_align(label_F, LV_ALIGN_CENTER, -60, -32); // 向上偏移30像素

   //Temperature Range
    lv_obj_t * label_temp_range = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_temp_range, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_temp_range, lv_color_hex(0xAAAAAA), 0); // 灰色
    lv_label_set_text(label_temp_range, weather_data.temp_range);
    lv_obj_align(label_temp_range, LV_ALIGN_CENTER, 100, 50);// 向上偏移30像素


    //weather_icon

    lv_obj_t *weather_icon = lv_img_create(this_screen);
    lv_img_set_src(weather_icon, weather_icon_list[ weather_data.weather_id]);
    lv_obj_align(weather_icon, LV_ALIGN_CENTER,  -100, -150);


    // Add button 'Learn More'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -100); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    //lv_img_set_src(img_btn, &small_rect_black_button);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Learn More");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add click even for the whole screen
    lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

# if (DEMO_MODE == 0)
    test_screen = this_screen;
#endif
}



//
void create_screen_weather_details(void)
{
    // Create an LVGL screen object not attached to the current lv_scr_act().
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_WEATHER_DETAILS] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Weather Icon and Temperature
   /* lv_obj_t *icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon, img_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -180);
*/

    // Label

    lv_obj_t *label_weather_name = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_weather_name, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_weather_name, lv_color_white(), 0);
     lv_label_set_text(label_weather_name, weather_data.weather_name);
    lv_obj_align(label_weather_name, LV_ALIGN_CENTER, -100, -150); // 向上偏移30像素


     // Refresh labels
    char rain_chance_text[8];
    snprintf(rain_chance_text, sizeof(rain_chance_text), "%d%%", weather_data.rain_chance);
    lv_obj_t *label_rain_chance = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_rain_chance, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_rain_chance, lv_color_white(), 0);
     lv_label_set_text(label_rain_chance, rain_chance_text);
    lv_obj_align(label_rain_chance, LV_ALIGN_CENTER, 80, -150); // 向上偏移30像素

    //umbrella
     lv_obj_t * umbrella_icon = lv_img_create(this_screen);
     lv_img_set_src(umbrella_icon, &umbrella);
     lv_obj_align(umbrella_icon, LV_ALIGN_CENTER,  150, -150);


    lv_obj_t *label_temp_list[4];
    char temp_txt[10];
    for (int i = 0; i < 4; i++)
    {

        snprintf(temp_txt, sizeof(temp_txt),  "%d \u00B0F",\
                           weather_data.temp_f[i].temperature);

        label_temp_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_temp_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_temp_list[i], lv_color_white(), 0);
        lv_label_set_text(label_temp_list[i], temp_txt);
        lv_obj_align(label_temp_list[i], LV_ALIGN_CENTER, -75, -30 + 60 * i); // 向上偏移30像素

    }


    lv_obj_t *label_hour_list[4];
    for (int i = 0; i < 4; i++)
    {
        label_hour_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_hour_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_hour_list[i], lv_color_white(), 0);
        lv_label_set_text(label_hour_list[i], weather_data.temp_f[i].hour);
        lv_obj_align(label_hour_list[i], LV_ALIGN_CENTER, 100, -30 + 60 * i);// 向上偏移30像素
    }


    //weather_icon_lis
     lv_obj_t *weather_icons[4];
     for (int i = 0; i < 4; i++)
     {
          weather_icons[i] = lv_img_create(this_screen);
         lv_img_set_src(weather_icons[i], weather_icon_list[ weather_data.temp_f[i].weather_id]);
         lv_obj_align(weather_icons[i], LV_ALIGN_CENTER,  -160, -30 + i * 60);
     }


    //Add click even for the whole screen
    lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

# if (DEMO_MODE == 0)
    test_screen = this_screen;
#endif
}
#endif


#if 0
/*
    Weather Screens
*/
//3.1.2
void create_screen_weather(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_WEATHER] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Weather Icon and Temperature
   /* lv_obj_t *icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon, img_src); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -180);
*/

    // weather_name

    lv_obj_t *label_weather_name = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_weather_name, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_weather_name, lv_color_white(), 0);
     lv_label_set_text(label_weather_name, weather_data.weather_name);
    lv_obj_align(label_weather_name, LV_ALIGN_CENTER, -100, 50); // 向上偏移30像素


     // Chance of rain/snow
    char rain_chance_text[8];
    snprintf(rain_chance_text, sizeof(rain_chance_text), "%d%%", weather_data.rain_chance);
    lv_obj_t *label_rain_chance = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_rain_chance, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_rain_chance, lv_color_white(), 0);
     lv_label_set_text(label_rain_chance, rain_chance_text);
    lv_obj_align(label_rain_chance, LV_ALIGN_CENTER, 80, -150); // 向上偏移30像素

    //umbrella
     lv_obj_t * umbrella_icon = lv_img_create(this_screen);
     lv_img_set_src(umbrella_icon, &umbrella);
     lv_obj_align(umbrella_icon, LV_ALIGN_CENTER,  150, -150);

    //Temperature
    lv_obj_t *label_temp = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_temp, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_set_style_text_color(label_temp, lv_color_white(), 0);
    lv_label_set_text(label_temp, weather_data.temperature);
    lv_obj_align(label_temp, LV_ALIGN_CENTER, -100, -40); // 向上偏移30像素
    //°F
    lv_obj_t *label_F = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_F, &lv_font_montserrat_24, 0); // 使用小字体
    lv_obj_set_style_text_color(label_F, lv_color_white(), 0);
    lv_label_set_text(label_F, " \u00B0F");
    lv_obj_align(label_F, LV_ALIGN_CENTER, -60, -32); // 向上偏移30像素

   //Temperature Range
    lv_obj_t * label_temp_range = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_temp_range, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_temp_range, lv_color_hex(0xAAAAAA), 0); // 灰色
    lv_label_set_text(label_temp_range, weather_data.temp_range);
    lv_obj_align(label_temp_range, LV_ALIGN_CENTER, 100, 50);// 向上偏移30像素


    //weather_icon

    lv_obj_t *weather_icon = lv_img_create(this_screen);
    lv_img_set_src(weather_icon, weather_icon_list[ weather_data.weather_id]);
    lv_obj_align(weather_icon, LV_ALIGN_CENTER,  -100, -150);


    // Add button 'Learn More'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    //lv_img_set_src(img_btn, &small_rect_black_button);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Learn More");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

	//lv_obj_add_event_cb(this_screen, ui_event_screen_weather, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    //Add click even for the whole screen
    //lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

# if (DEMO_MODE == 0)
    test_screen = this_screen;
#endif
}
#endif

#if 0
void create_screen_weather_details(void)
{
    // Create an LVGL screen object not attached to the current lv_scr_act().
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_WEATHER_DETAILS] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

/*
  // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
     lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    lv_obj_t * parent = lv_obj_create(container);
    lv_obj_set_style_bg_opa(parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(parent, 0, 0);
    lv_obj_set_size(parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
*/
    // Label

    lv_obj_t *label_weather_name = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_weather_name, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_weather_name, lv_color_white(), 0);
     lv_label_set_text(label_weather_name, weather_data.weather_name);
    lv_obj_align(label_weather_name, LV_ALIGN_CENTER, -100, -150); // 向上偏移30像素


     // Refresh labels
    char rain_chance_text[8];
    snprintf(rain_chance_text, sizeof(rain_chance_text), "%d%%", weather_data.rain_chance);
    lv_obj_t *label_rain_chance = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_rain_chance, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_set_style_text_color(label_rain_chance, lv_color_white(), 0);
     lv_label_set_text(label_rain_chance, rain_chance_text);
    lv_obj_align(label_rain_chance, LV_ALIGN_CENTER, 80, -150); // 向上偏移30像素

    //umbrella
     lv_obj_t * umbrella_icon = lv_img_create(this_screen);
     lv_img_set_src(umbrella_icon, &umbrella);
     lv_obj_align(umbrella_icon, LV_ALIGN_CENTER,  150, -150);


    lv_obj_t *label_temp_list[4];
    char temp_txt[10];
    for (int i = 0; i < 4; i++)
    {

        snprintf(temp_txt, sizeof(temp_txt),  "%d \u00B0F",\
                           weather_data.temp_f[i].temperature);

        label_temp_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_temp_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_temp_list[i], lv_color_white(), 0);
        lv_label_set_text(label_temp_list[i], temp_txt);
        lv_obj_align(label_temp_list[i], LV_ALIGN_CENTER, -65, -30 + 60 * i); // 向上偏移30像素

    }


    lv_obj_t *label_hour_list[4];
    for (int i = 0; i < 4; i++)
    {
        label_hour_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_hour_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_hour_list[i], lv_color_white(), 0);
        lv_label_set_text(label_hour_list[i], weather_data.temp_f[i].hour);
        lv_obj_align(label_hour_list[i], LV_ALIGN_CENTER, 100, -30 + 60 * i);// 向上偏移30像素
    }


    //weather_icon_lis
     lv_obj_t *weather_icons[4];
     for (int i = 0; i < 4; i++)
     {
          weather_icons[i] = lv_img_create(this_screen);
         lv_img_set_src(weather_icons[i], weather_icon_list[ weather_data.temp_f[i].weather_id]);
         lv_obj_align(weather_icons[i], LV_ALIGN_CENTER,  -145, -40 + i * 60);
     }


# if (DEMO_MODE == 0)
    test_screen = this_screen;
#endif
}
#endif
#if 0
void create_screen_weather_details(void) {
    // 创建屏幕
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_WEATHER_DETAILS] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
    
       // Label

    lv_obj_t *label_weather_name = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_weather_name, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_weather_name, lv_color_white(), 0);
     lv_label_set_text(label_weather_name, weather_data.weather_name);
    lv_obj_align(label_weather_name, LV_ALIGN_CENTER, -100, -200); // 向上偏移30像素


     // Refresh labels
    char rain_chance_text[8];
    snprintf(rain_chance_text, sizeof(rain_chance_text), "%d%%", weather_data.rain_chance);
    lv_obj_t *label_rain_chance = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_rain_chance, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_rain_chance, lv_color_white(), 0);
     lv_label_set_text(label_rain_chance, rain_chance_text);
    lv_obj_align(label_rain_chance, LV_ALIGN_CENTER, 80, -200); // 向上偏移30像素

    //umbrella
     lv_obj_t * umbrella_icon = lv_img_create(this_screen);
     lv_img_set_src(umbrella_icon, &umbrella);
     lv_obj_align(umbrella_icon, LV_ALIGN_CENTER,  150, -200);

	// 创建滚动容器（填充屏幕）
	lv_obj_t *scroll_container = lv_obj_create(this_screen);
	lv_obj_set_size(scroll_container, LV_HOR_RES, LV_VER_RES-150);
	lv_obj_set_scroll_dir(scroll_container, LV_DIR_VER);
	lv_obj_set_flex_flow(scroll_container, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_scrollbar_mode(scroll_container, LV_SCROLLBAR_MODE_OFF);
	
	    lv_obj_set_style_border_width(scroll_container, 0, LV_PART_MAIN);  // 边框宽度设为 0
	lv_obj_set_style_pad_row(scroll_container, 0, 0);  // 关键：行间距设为 0
	lv_obj_set_style_bg_color(scroll_container, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(scroll_container, LV_OPA_COVER, LV_PART_MAIN);
	lv_obj_align(scroll_container, LV_ALIGN_BOTTOM_MID, 0, -60);  // 底部居中，留 10px 边距

// 创建 7 行数据
for (int i = 0; i < 7; i++) {
    lv_obj_t *row = lv_obj_create(scroll_container);
    lv_obj_set_size(row, LV_HOR_RES - 40, 80);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    
    // 关键：显式禁用边框和背景
    lv_obj_set_style_border_width(row, 0, LV_PART_MAIN);  // 边框宽度设为 0
    lv_obj_set_style_pad_all(row, 0, LV_PART_MAIN);       // 内边距设为 0
    lv_obj_set_style_bg_color(row, lv_color_black(), LV_PART_MAIN);  // 背景设为纯黑
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_PART_MAIN);

    // 添加天气图标
    lv_obj_t *icon = lv_img_create(row);
    lv_img_set_src(icon, weather_icon_list[weather_data.temp_f[i].weather_id]);
    //lv_obj_set_size(icon, 40, 40);


    // 添加温度（右侧）
    lv_obj_t *label_temp = lv_label_create(row);
    char temp_txt[20];
    snprintf(temp_txt, sizeof(temp_txt), "%d°F", weather_data.temp_f[i].temperature);
    lv_label_set_text(label_temp, temp_txt);
    lv_obj_set_style_text_font(label_temp, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(label_temp, lv_color_white(), 0);
    
    // 添加时间（左侧）
    lv_obj_t *label_hour = lv_label_create(row);
    lv_label_set_text(label_hour, weather_data.temp_f[i].hour);
    lv_obj_set_style_text_font(label_hour, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(label_hour, lv_color_white(), 0);


}}

#endif

#if 0
void create_screen_power_off(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_POWER_OFF] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &off_icon); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);


   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Shut\nDown");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

#if 0
    // Add button 'OFF'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &off);


    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.btn_data.x, scr_layout.btn_data.y);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, scr_layout.btn_data.text);
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add click even for the whole screen
    //lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);
#endif


}
#endif

void create_screen_fall_simulation(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_FALL_SIMULATION] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
#if 0
	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &off_icon); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);
#endif

   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Fall\nSimulation");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);




}


void create_screen_power_off_confirm(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_POWER_OFF_CONFIRM] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &off_icon); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);


   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_red_button, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Tap Again\nTo Shut\nDown");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
}


static void switch_hr_event_cb(lv_event_t * e) {
    lv_obj_t * obj = lv_event_get_target(e);
    bool is_on = lv_obj_has_state(obj, LV_STATE_CHECKED);
    if (is_on) {
		HrIsOn = true;
        printf("Switch heart rate is ON\n");  // 实际项目中可替换为控制硬件的代码
    } else {
		HrIsOn = false;
        printf("Switch heart rate is OFF\n");
    }
}

static void switch_spo2_event_cb(lv_event_t * e) {
    lv_obj_t * obj = lv_event_get_target(e);
    bool is_on = lv_obj_has_state(obj, LV_STATE_CHECKED);
    if (is_on) {
        Spo2IsOn = true;
        printf("Switch SPO2 is ON\n");  // 实际项目中可替换为控制硬件的代码
    } else {
		Spo2IsOn = false;
        printf("Switch SPO2 is OFF\n");
    }
}

#if 0
void create_screen_settings(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_SETTINGS] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


    lv_obj_t * txt1 = lv_label_create(this_screen);
    lv_label_set_text(txt1, "Settings");
    lv_obj_align(txt1, LV_ALIGN_CENTER, 0, -140);

    lv_obj_set_style_text_color(txt1, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt1, &lv_font_montserrat_42, 0); // 使用大字体

    /*

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);*/

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &icon_watch); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -190);

#if 0
   // 创建图片按钮
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn0, 320, 112); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -20);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Bpm/Spo2");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_center(btn_txt0);

#endif
   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 112); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Firmware\nUpdate");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
   // set_btn_id(btn, SCREEN_BUTTON_2);
	//lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}
#endif

//spo2/bpm
void create_screen_settings_spo2_bpm(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_SETTINGS_SPO2_BPM] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	lv_obj_t * label1 = lv_label_create(this_screen); //2
	lv_obj_set_style_text_font(label1,  &lv_font_montserrat_24, 0);
	lv_obj_set_style_text_align(label1, LV_TEXT_ALIGN_CENTER, 0);
	
	lv_label_set_text(label1, "HR"); //
	lv_obj_set_style_text_color(label1, lv_color_white(), 0);
	lv_obj_align(label1, LV_ALIGN_CENTER, -120, -120);

	lv_obj_t * label2 = lv_label_create(this_screen); //2
	lv_obj_set_style_text_font(label2,  &lv_font_montserrat_24, 0);
	lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_CENTER, 0);
	
	lv_label_set_text(label2, "SPO2"); //
	lv_obj_set_style_text_color(label2, lv_color_white(), 0);
	lv_obj_align(label2, LV_ALIGN_CENTER, -120, 0);


 	lv_obj_t * switch_obj_hr = lv_switch_create(this_screen);
	lv_obj_set_size(switch_obj_hr, 200, 80);
    lv_obj_align(switch_obj_hr, LV_ALIGN_CENTER, 60, -120);  // 居中对齐

    // 添加事件回调
    lv_obj_add_event_cb(switch_obj_hr, switch_hr_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    // 可选：自定义样式（示例：设置指示器颜色）
    lv_obj_set_style_bg_color(switch_obj_hr, lv_color_hex(0xFF0000), LV_STATE_DEFAULT | LV_PART_INDICATOR);  // 关闭时红色
    lv_obj_set_style_bg_color(switch_obj_hr, lv_color_hex(0x00A2E8), LV_STATE_CHECKED | LV_PART_INDICATOR);  // 开启时绿色

	lv_obj_t * switch_obj_spo2 = lv_switch_create(this_screen);
	lv_obj_set_size(switch_obj_spo2, 200, 80);
    lv_obj_align(switch_obj_spo2, LV_ALIGN_CENTER, 60, 0);  // 居中对齐

    // 添加事件回调
    lv_obj_add_event_cb(switch_obj_spo2, switch_spo2_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    // 可选：自定义样式（示例：设置指示器颜色）
    lv_obj_set_style_bg_color(switch_obj_spo2, lv_color_hex(0xFF0000), LV_STATE_DEFAULT | LV_PART_INDICATOR);  // 关闭时红色
    lv_obj_set_style_bg_color(switch_obj_spo2, lv_color_hex(0x00A2E8), LV_STATE_CHECKED | LV_PART_INDICATOR);  // 开启时绿色

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
	//lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}




#if 0

void ui_refresh_ota_progress_bar(uint8_t current_progress)
{
	 if(current_progress > 100) {
        current_progress = 100;
        
        lv_label_set_text(status_label, "Update Done!");
        lv_label_set_text(btn_label, "Exit");
        lv_obj_clear_flag(start_btn, LV_OBJ_FLAG_HIDDEN);
		fw_update_done = true;

    }

    // 更新进度条
    lv_bar_set_value(progress_bar, current_progress, LV_ANIM_ON);

    // 更新状态文本
    char buf[64];
    lv_snprintf(buf, sizeof(buf), "Updating: %d%%", current_progress);
    lv_label_set_text(status_label, buf);
   // refresh_screen_form_outside();
}

#endif

#if 0
// 模拟OTA进度更新
static void ota_progress_simulator(lv_timer_t *timer) {
    LV_UNUSED(timer);

    if (current_progress == -1)
    {
        lv_label_set_text(status_label, "Download Failed!");
        lv_timer_del(progress_timer); // 停止定时器
        return;
    }
    if(current_progress > 100) {
        current_progress = 100;
        lv_timer_del(progress_timer); // 停止定时器
        lv_label_set_text(status_label, "Installing...");
       // lv_label_set_text(btn_label, "Exit");
       // lv_obj_clear_flag(start_btn, LV_OBJ_FLAG_HIDDEN);
		fw_update_done = true;

    }

    // 更新进度条
    lv_bar_set_value(progress_bar, current_progress, LV_ANIM_ON);

    // 更新状态文本
    char buf[64];
    lv_snprintf(buf, sizeof(buf), "Updating: %d%%", current_progress);
    lv_label_set_text(status_label, buf);
     
}


// 开始OTA模拟
static void start_ota_simulation(void) {
    current_progress = 0;
	
   // lv_bar_set_value(progress_bar, 0, LV_ANIM_OFF);
    lv_label_set_text(status_label, "Start Updating...");

    // 创建定时器模拟进度更新 (每10000ms更新一次)
    progress_timer = lv_timer_create(ota_progress_simulator, 10000, NULL);
}
#endif
/* 发送IPC消息给CM33NS（简化版） */
static void send_ipc_to_cm33ns(uint8_t cmd, uint32_t data)
{
    uint32_t msg[2];
    ipc_pack_msg(msg, CM33_IPC_CLIENT_ID, CY_IPC_CYPIPE_CHAN_MASK_EP2, cmd, data);
    Cy_IPC_Pipe_SendMessage(CM33_IPC_EP_ADDR, CM55_IPC_EP_ADDR, (void *)msg, NULL);
}

#if 0

static bool is_on_charging_cradle(void)
{

	if (!charge_is_going_on())
	{
		lv_label_set_text(status_label, "Please put the watch \non the charging cradle");
		return false;
	}
	return true;
	
}

static bool battery_is_low(void)
{
    uint16_t soc = bq27426_get_soc();
    
    /* 检查电量读取是否有效 */
    if (soc == 0xFFFF) {

        //LV_LOG_WARN("[OTA] Failed to read battery SOC\n");

        /* 读取失败时保守处理，认为电量不足 */
        lv_label_set_text(status_label, "Battery status unknown!");
        return true;
    }

    //LV_LOG_INFO("[OTA] Battery SOC = %d%%\n", soc);

    
    if (soc < 50)
    {
        lv_label_set_text(status_label, "Battery is too low!");
        return true;
    }
     
    return false;
}
#endif
//ota事件回调，临时放这里
void ota_event_callback(OTA_UI_EVENT event, int progress)
{
    switch(event)
    {
        case OTA_UI_EVENT_IDLE:
            printf("[ota_event_callback] OTA_UI_EVENT_IDLE\n");
            break;
        case OTA_UI_EVENT_CHECKING:
            printf("[ota_event_callback] OTA_UI_EVENT_CHECKING\n");
            //UI显示“检查中”
            //lv_label_set_text(status_label, "Checking...");
            break;
        case OTA_UI_EVENT_CHECK_FAILED:
            printf("[ota_event_callback] OTA_UI_EVENT_CHECK_FAILED\n");
            //UI显示“检查失败”
            //lv_label_set_text(status_label, "Check Failed!");
            break;
        case OTA_UI_EVENT_DOWNLOADING:
            // printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOADING\n");
            //UI显示“下载中”
            //lv_label_set_text(status_label, "Downloading...");

            //更新进度条
           // ui_refresh_ota_progress_bar(progress);
            current_progress = progress;
            // printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOADING progress=%d\n", progress); //当前下载进度，OTA每10%更新一次进度
            break;
        case OTA_UI_EVENT_DOWNLOAD_FAILED:
            printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOAD_FAILED\n");
            current_progress = -1;
            //UI显示“下载失败”
            //lv_label_set_text(status_label, "Download Failed!");
            break;
        case OTA_UI_EVENT_DOWNLOAD_SUCCESS:
            printf("[ota_event_callback] OTA_UI_EVENT_DOWNLOAD_SUCCESS\n");
            //UI显示“下载成功”
            //lv_label_set_text(status_label, "Download Success!");
            break;
        case OTA_UI_EVENT_INSTALLING:
            printf("[ota_event_callback] OTA_UI_EVENT_INSTALLING\n");
            //UI显示“安装中”
            // lv_label_set_text(status_label, "Installing...");
            break;
        default:
            printf("unknown event\n");
            break;
    }

    
}

#if 0

static void start_btn_event_cb(lv_event_t *e) {
    if (fw_update_done == false)
    {
        bool net_ok = hia_interface_get_network_is_connected();
        bool mqtt_ok = hia_interface_get_mqtt_is_connected();
         if (!net_ok && !mqtt_ok&&!is_on_charging_cradle()&&battery_is_low())  return;
        // if (net_ok && mqtt_ok&&is_on_charging_cradle()&&!battery_is_low())
        // {
        //     // printf("[OTA] WDOG_PAUSE\n");
        //     // /* CM55侧暂停心跳，并通过IPC通知CM33NS暂停看门狗 */
        //     // watchdog_control_pause_all_cm55();
        //     /* 停止屏幕关闭倒计时，防止OTA过程中屏幕关闭 */
        //     screen_timeout_timer_stop();

        // }
        // else
        // {
        //     printf("[OTA] WARN: NET=%s MQTT=%s\n",
        //            net_ok ? "OK" : "NG",
        //            mqtt_ok ? "OK" : "NG");
        //     return;
        // }

  
      
        ota_started = true;
        start_ota_simulation();
        hia_interface_ota_start_request();
        lv_obj_t *btn = lv_event_get_target(e);
        lv_obj_add_flag(btn, LV_OBJ_FLAG_HIDDEN);
    }
    else 
    {
        fw_update_done = false;
        goto_screen(SCREEN_HOME);
    }
}
#endif

#if 0
static void firmware_update_screen_loaded_cb(lv_event_t *e) {
    // 重置内部状态
    fw_update_done = false;
    current_progress = 0;

    // 重置 Start 按钮
    if (start_btn != NULL) {
        lv_obj_clear_flag(start_btn, LV_OBJ_FLAG_HIDDEN);
        if (btn_label != NULL) {
             lv_label_set_text(btn_label, "Start");
        }
    }

    // 重置状态标签
    if (status_label != NULL) {
        lv_label_set_text(status_label, "Ready to start...");
    }

    // 重置进度条
    if (progress_bar != NULL) {
        lv_bar_set_value(progress_bar, 0, LV_ANIM_OFF);
    }
}
#endif

#if 0
void create_screen_firmware_update(void){

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_FIRMWARE_UPDATE] = this_screen;

    lv_obj_add_event_cb(this_screen, firmware_update_screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // 创建主容器
    lv_obj_t *cont = lv_obj_create(this_screen);
    lv_obj_set_size(cont, lv_pct(90), lv_pct(90));
    lv_obj_center(cont);
   // lv_obj_set_style_bg_color(cont, lv_color_hex(0x2c3e50), 0);
    lv_obj_set_style_bg_opa(cont, LV_OPA_TRANSP, 0);

   // lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(cont, lv_color_black(), 0);
    lv_obj_set_style_border_width(cont, 0, 0);
 //   lv_obj_set_style_radius(cont, 10, 0);
  //  lv_obj_set_style_pad_all(cont, 20, 0);

    // 创建标题
    lv_obj_t *title = lv_label_create(cont);
    lv_label_set_text(title, "Firmware Update");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 0);


    // 创建进度条
    progress_bar = lv_bar_create(cont);
    lv_obj_set_size(progress_bar, lv_pct(90), 20);
    lv_obj_align(progress_bar, LV_ALIGN_CENTER, 0, -30);
    lv_bar_set_range(progress_bar, 0, 100);
    lv_bar_set_value(progress_bar, 0, LV_ANIM_OFF);

    // 设置进度条样式
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x34495e), LV_PART_MAIN);
    lv_obj_set_style_radius(progress_bar, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x3498db), LV_PART_INDICATOR);
    lv_obj_set_style_radius(progress_bar, 10, LV_PART_INDICATOR);

    // 创建状态标签
    status_label = lv_label_create(cont);
    lv_label_set_text(status_label, "Ready to start...");
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(status_label, lv_color_white(), 0);
    lv_obj_align(status_label, LV_ALIGN_CENTER, 0, 0);

    // 创建开始按钮
    start_btn = lv_btn_create(cont);
    lv_obj_remove_style_all(start_btn);

    lv_obj_align(start_btn, LV_ALIGN_BOTTOM_MID, 0, -40); // 底部居中

    lv_obj_t * img_btn = lv_img_create(start_btn);
    lv_img_set_src(img_btn, &btn_black);
    lv_obj_add_event_cb(start_btn, start_btn_event_cb, LV_EVENT_CLICKED, NULL);

    btn_label = lv_label_create(start_btn);
    lv_label_set_text(btn_label, "Start");
	lv_obj_set_style_text_color(btn_label, lv_color_hex(0xFFFFFF), 0);
	lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_48, 0); 
    lv_obj_center(btn_label);

/*
     // Add button 'Finish'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Finish");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);*/
}

#endif

#if 0
int hr_timeout_counter = 30;
static void start_hr_measure_simulation(lv_event_t *e) {
    set_ppg_mode_by_health_monitor_with_param(1);
    //printf("HR Measurement: Started PPG HR measurement\n");
    // 在开始心率测量时，停止 input_inactivity_timer 定时器，防止自动进入 DEEP_SLEEP_STATE
    extern TimerHandle_t input_inactivity_timer;
    if (input_inactivity_timer != NULL) {
        xTimerStop(input_inactivity_timer, RESET_VALUE);
        printf("HR Measurement: Disabled automatic deep sleep timer\n");
    }
    lv_timer_resume(hr_measuring_timer);
    hr_timeout_counter = 30;
   
    printf("                                         goto_screen(SCREEN_HR_MEASURING);\n");
	goto_screen(SCREEN_HR_MEASURING);
}

void create_screen_hr_start(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HR_START] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &bpm); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);
	
   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_blue_big_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_blue_big_button, LV_STATE_PRESSED | LV_PART_MAIN);


    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Measure\nHeart\nRate");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, start_hr_measure_simulation, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}



// 心率测量检查定时器回调函数，当检测到有效心率值时跳转到结果屏幕
static void hr_measurement_check_timer_cb(lv_timer_t *timer) {
    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    uint8_t latest_hr = 0;
    uint8_t hr_quality = 0;
    bool data_valid = false;
    
    // 读取PPG数据，包括心率值和质量
    bool read_ok = sensor_data_get_ppg(&ppg_data);
    if (read_ok) {
        latest_hr = ppg_data.hr_value;
        hr_quality = ppg_data.hr_quality;
        data_valid = true;
        printf("[HR_MEASURE] SRAM read OK: hr=%d, spo2=%d, quality=%d, ts=%lu\n",
               ppg_data.hr_value, ppg_data.spo2_value, ppg_data.hr_quality,
               ppg_data.timestamp_ms);
    } else {
        printf("[HR_MEASURE] SRAM read FAILED!\n");
    }

    // 调试打印：显示当前状态
    printf("[HR_MEASURE] counter=%d, hr=%d, quality=%d, data_valid=%d, read_ok=%d\n", 
           hr_timeout_counter, latest_hr, hr_quality, data_valid, read_ok);
    
    // 定义有效心率的标准：心率值>0 且 信任等级>=2（可根据需要调整）
    // 信任等级范围：0-4（0=无效，1=低，2=中，3=高，4=很高）
    #define HR_TRUST_LEVEL_THRESHOLD 2
    bool hr_valid = (latest_hr > 0) && (hr_quality >= HR_TRUST_LEVEL_THRESHOLD);
    
    // 如果检测到有效心率，立即跳转到结果页面
    if (hr_valid) {
        printf("[HR_MEASURE] Valid HR detected! hr=%d, quality=%d -> goto result\n", 
               latest_hr, hr_quality);
        lv_timer_pause(timer);
        goto_screen(SCREEN_HR_RESULT);
        return;
    }
    
    // 倒计时递减
    if (hr_timeout_counter > 0) {
        hr_timeout_counter--;
    }
    
    // 如果倒计时结束（即使心率无效），也跳转到结果页面
    if (hr_timeout_counter == 0) {
        printf("[HR_MEASURE] Timeout! hr=%d, quality=%d -> goto result\n", 
               latest_hr, hr_quality);
        lv_timer_pause(timer);
        goto_screen(SCREEN_HR_RESULT);
    }
}

void create_screen_hr_measuring(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HR_MEASURING] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &bpm_red); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);


    lv_obj_t * txt1 = lv_label_create(this_screen);
    lv_label_set_text(txt1, "Be still");
    lv_obj_align(txt1, LV_ALIGN_CENTER, 0, -100);

    lv_obj_set_style_text_color(txt1, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt1, &lv_font_montserrat_42, 0); // 使用大字体

    lv_obj_t * txt2 = lv_label_create(this_screen);
    lv_label_set_text(txt2, "Measuring\nHeart Rate");
    lv_obj_align(txt2, LV_ALIGN_CENTER, 0, -20);

    lv_obj_set_style_text_color(txt2, lv_color_hex(0xaaaaaa), 0);
    lv_obj_set_style_text_font(txt2, &lv_font_montserrat_36, 0); // 使用大字体
#if 0
    lv_obj_t * txt3 = lv_label_create(this_screen);
    lv_label_set_text(txt3, "00:10");
    lv_obj_align(txt3, LV_ALIGN_CENTER, 0, 100);

    lv_obj_set_style_text_color(txt3, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt3, &lv_font_montserrat_36, 0); // 使用大字体
#endif

    // 创建定时器，检查心率值，当检测到有效值时跳转到结果屏幕
    hr_measuring_timer = lv_timer_create(hr_measurement_check_timer_cb, 1000, this_screen);  // 每1秒检查一次
 	lv_timer_pause(hr_measuring_timer);
}
// 全局变量存储心率结果显示标签，用于持续更新
static lv_obj_t *hr_result_label = NULL;

// 全局变量存储血氧结果显示标签，用于持续更新
static lv_obj_t *spo2_result_label = NULL;

//int spo2_timeout_counter = 30;



// 定时器回调函数，用于更新心率结果界面的心率值
static void hr_result_update_timer_cb(lv_timer_t *timer) {
    // 只有当当前屏幕是 HR 结果页面时才更新，避免不必要的刷新
    extern screen_id_t current_screen_id;
    if (current_screen_id != SCREEN_HR_RESULT) {
        return;  // 不在目标页面，直接返回
    }
    
    if (hr_result_label != NULL) {
        // 从SRAM共享区读取CM33-NS上报的PPG数据
        ppg_sensor_data_t ppg_data;
        uint8_t latest_hr = 0;
        
        if (sensor_data_get_ppg(&ppg_data)) {
            latest_hr = ppg_data.hr_value;
        }

        // 如果读取到有效值则使用，否则显示0
        if(latest_hr == 0) {
            lv_label_set_text(hr_result_label, "--");
        } else {
            char hr_text[10];
            snprintf(hr_text, sizeof(hr_text), "%d BPM", latest_hr);
            lv_label_set_text(hr_result_label, hr_text);
        }
    }
}




void create_screen_hr_result(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HR_RESULT] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &bpm_red); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);

    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    uint8_t latest_hr = 0;
    
    if (sensor_data_get_ppg(&ppg_data)) {
        latest_hr = ppg_data.hr_value;
    }

    hr_result_label = lv_label_create(this_screen);

    // 如果读取到有效值则使用，否则显示0
    if(latest_hr == 0) {
        lv_label_set_text(hr_result_label, "--");
    } else {
        char hr_text[10];
        snprintf(hr_text, sizeof(hr_text), "%d BPM", latest_hr);
        lv_label_set_text(hr_result_label, hr_text);
    }

    lv_obj_align(hr_result_label, LV_ALIGN_CENTER, 0, -100);

    lv_obj_set_style_text_color(hr_result_label, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(hr_result_label, &lv_font_montserrat_42, 0); // 使用大字体

     // Add button 'Finish'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Finish");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);

    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    // 创建定时器，每1000毫秒更新一次心率值
    if (hr_result_update_timer_ms != NULL) {
        lv_timer_del(hr_result_update_timer_ms);
    }
    hr_result_update_timer_ms = lv_timer_create(hr_result_update_timer_cb, 1000, NULL);
}

#endif

#if 0
void create_screen_spo2_start(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SPO2_START] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &spo2); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -170);

   // 创建图片按钮
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn, &mid_rect_blue_big_button, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &mid_rect_blue_big_button, LV_STATE_PRESSED | LV_PART_MAIN);

    // 设置按钮大小（与图片尺寸一致）
    lv_obj_set_size(btn, 320, 296); // 根据实际图片尺寸调整

    // 对齐按钮（例如居中）
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Measure\nBlood\nOxygen");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

	lv_obj_add_event_cb(btn, start_spo2_measure_simulation, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}

void create_screen_spo2_measuring(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SPO2_MEASURING] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &spo2_blue); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -170);

    lv_obj_t * txt1 = lv_label_create(this_screen);
    lv_label_set_text(txt1, "Be still");
    lv_obj_align(txt1, LV_ALIGN_CENTER, 0, -100);

    lv_obj_set_style_text_color(txt1, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt1, &lv_font_montserrat_42, 0); // 使用大字体

    lv_obj_t * txt2 = lv_label_create(this_screen);
    lv_label_set_text(txt2, "  Measuring\nBlood Oxygen");
    lv_obj_align(txt2, LV_ALIGN_CENTER, 0, -20);

    lv_obj_set_style_text_color(txt2, lv_color_hex(0xaaaaaa), 0);
    lv_obj_set_style_text_font(txt2, &lv_font_montserrat_36, 0); // 使用大字体

/*
    lv_obj_t * txt3 = lv_label_create(this_screen);
    lv_label_set_text(txt3, "00:10");
    lv_obj_align(txt3, LV_ALIGN_CENTER, 0, 100);

    lv_obj_set_style_text_color(txt3, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt3, &lv_font_montserrat_36, 0); // 使用大字体
*/
    // 创建定时器，检查血氧值，当检测到有效值时跳转到结果屏幕
    spo2_measuring_timer = lv_timer_create(spo2_measurement_check_timer_cb, 1000, this_screen);  // 每1秒检查一次
	lv_timer_pause(spo2_measuring_timer);
}

void create_screen_spo2_result(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SPO2_RESULT] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &spo2_blue); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -170);

    // 从PPG传感器获取最新血氧值
   // extern uint8_t pah831x_get_latest_spo2_value(void);
   // uint8_t latest_spo2 = pah831x_get_latest_spo2_value();

    spo2_result_label = lv_label_create(this_screen);
/*
    // 如果读取到有效值则使用，否则显示0
    if(latest_spo2 == 0) {
        lv_label_set_text(spo2_result_label, "0%");
    } else {
        char spo2_text[10];
        snprintf(spo2_text, sizeof(spo2_text), "%d%%", latest_spo2);
        lv_label_set_text(spo2_result_label, spo2_text);
    }*/
    lv_label_set_text(spo2_result_label, "");

    lv_obj_align(spo2_result_label, LV_ALIGN_CENTER, 0, -100);

    lv_obj_set_style_text_color(spo2_result_label, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(spo2_result_label, &lv_font_montserrat_42, 0); // 使用大字体

        lv_obj_t * txt2 = lv_label_create(this_screen);
    lv_label_set_text(txt2, "Blood Oxygen\n       Level");
    lv_obj_align(txt2, LV_ALIGN_CENTER, 0, -20);

    lv_obj_set_style_text_color(txt2, lv_color_hex(0xaaaaaa), 0);
    lv_obj_set_style_text_font(txt2, &lv_font_montserrat_36, 0); // 使用大字体

     // Add button 'Finish'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Finish");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
    
    // 创建定时器，每1000毫秒更新一次血氧值（与HR结果页面保持一致）
    if (spo2_result_update_timer_ms != NULL) {
        lv_timer_del(spo2_result_update_timer_ms);
    }
    spo2_result_update_timer_ms = lv_timer_create(spo2_result_update_timer_cb, 1000, NULL);
}
#endif
//----------------

/*******************************************************************************
 * @fn          battery_update_timer_cb(lv_timer_t *timer)
 *******************************************************************************
 * @brief       电量更新定时器回调函数
 * @details     每隔一定时间从bq27426电量计获取实时电量值，并更新显示标签
 *              根据电量值动态改变显示颜色：低于20%显示红色，20%-49%显示黄色，50%以上显示绿色
 * @param[in]   timer  LVGL定时器指针，包含标签对象作为用户数据
 * @param[out]  none
 * @return      none
 * @note        该函数每5000ms被调用一次，用于更新电量显示
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(battery_update_timer_cb, 5000, label_bat_val);
 * @endcode
 * @see         create_screen_sys_status, bq27426_get_soc
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void battery_update_timer_cb(lv_timer_t *timer)
{
    // 获取实时电量值
    uint16_t soc = bq27426_get_soc();

    // 从定时器获取用户数据（标签指针）
    lv_obj_t *bat_label = (lv_obj_t *)lv_timer_get_user_data(timer);
    if (bat_label != NULL) {
        char buff[10];
        sprintf(buff, "%d%%", soc);
        lv_label_set_text(bat_label, buff);

        // 根据电量值改变颜色
        if (soc < 20) {
            lv_obj_set_style_text_color(bat_label, lv_palette_main(LV_PALETTE_RED), 0);
        } else if (soc < 50) {
            lv_obj_set_style_text_color(bat_label, lv_palette_main(LV_PALETTE_YELLOW), 0);
        } else {
            lv_obj_set_style_text_color(bat_label, lv_palette_main(LV_PALETTE_GREEN), 0);
        }
    }
}

#if 0
lv_obj_t * label_bat_val;
lv_obj_t * label_wifi_val;
lv_obj_t * label_ble_val;

void create_screen_sys_status(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SYS_STATUS] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &icon_watch); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);

    // Icon battery

    lv_obj_t * icon_bat = lv_img_create(this_screen); //1
    lv_img_set_src(icon_bat,  &bat_sta); // Set the image source
 
    lv_obj_align(icon_bat, LV_ALIGN_LEFT_MID,  50, -50);
    //Text
    lv_obj_t * label1= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label1,  &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(label1, LV_TEXT_ALIGN_LEFT, 0);

    lv_label_set_text(label1, "Battery"); //

    lv_obj_set_style_text_color(label1, lv_color_white(), 0);
    lv_obj_align(label1, LV_ALIGN_LEFT_MID, 120, -50);

    label_bat_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_bat_val,  &lv_font_montserrat_30, 0);
    lv_obj_set_style_text_align(label_bat_val, LV_TEXT_ALIGN_RIGHT, 0);

    // 获取实时电量值
    uint16_t soc = bq27426_get_soc();
    char buff[10];
    sprintf(buff, "%d%%", soc);
    lv_label_set_text(label_bat_val, buff); //

    // 根据电量值设置初始颜色
    if (soc < 20) {
        lv_obj_set_style_text_color(label_bat_val, lv_palette_main(LV_PALETTE_RED), 0);
    } else if (soc < 50) {
        lv_obj_set_style_text_color(label_bat_val, lv_palette_main(LV_PALETTE_YELLOW), 0);
    } else {
        lv_obj_set_style_text_color(label_bat_val, lv_color_hex(0xaaaaaa), 0);
    }
    lv_obj_align(label_bat_val, LV_ALIGN_RIGHT_MID, -50, -50);

    //WiFi
    // Icon Wifi

    lv_obj_t * icon_wifi = lv_img_create(this_screen); //1
    lv_img_set_src(icon_wifi,  &wifi_sta); // Set the image source
    lv_obj_align(icon_wifi, LV_ALIGN_LEFT_MID,  50, 0);

    lv_obj_t * label2= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label2,  &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_RIGHT, 0);

    lv_label_set_text(label2, "WiFi"); //

    lv_obj_set_style_text_color(label2, lv_color_white(), 0);
    lv_obj_align(label2, LV_ALIGN_LEFT_MID, 120, 0);

    label_wifi_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_wifi_val,  &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(label_wifi_val, LV_TEXT_ALIGN_RIGHT, 0);

    lv_label_set_text(label_wifi_val, strength_tab[sys_status.WiFiStrength]); //

    lv_obj_set_style_text_color(label_wifi_val, lv_color_hex(0xaaaaaa), 0);
    lv_obj_align(label_wifi_val, LV_ALIGN_RIGHT_MID, -50, 0);


    // Icon BLE
    lv_obj_t * icon_ble = lv_img_create(this_screen); //1
    lv_img_set_src(icon_ble,  &ble_sta); // Set the image source
   // lv_obj_set_size(icon_bat, 47, 35);
    lv_obj_align(icon_ble, LV_ALIGN_LEFT_MID,  50, 50);

    lv_obj_t * label3= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label3,  &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(label3, LV_TEXT_ALIGN_CENTER, 0);

    lv_label_set_text(label3, "BLE"); //

    lv_obj_set_style_text_color(label3, lv_color_white(), 0);
    lv_obj_align(label3, LV_ALIGN_LEFT_MID, 120, 50);

    label_ble_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_ble_val,  &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(label_ble_val, LV_TEXT_ALIGN_RIGHT, 0);

    lv_label_set_text(label_ble_val, strength_tab[sys_status.BleStrength]); //
	
    lv_obj_set_style_text_color(label_ble_val, lv_color_hex(0xaaaaaa), 0);
    lv_obj_align(label_ble_val, LV_ALIGN_RIGHT_MID, -50, 50);


    // Add button 'Device Info'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Device Info");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_center(btn_txt);

    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add click even for the whole screen
    //lv_obj_add_event_cb(this_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    // 启动电量更新定时器，每5秒更新一次
    if (battery_update_timer == NULL) {
        battery_update_timer = lv_timer_create(battery_update_timer_cb, 5000, label_bat_val);
    }

}
#endif
void create_screen_device_info(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_DEVICE_INFO] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


}
/*
Device name Lifeline Health Watch vl
Serial number HW928-421-418 Activation date Nov 25, 2025

eral numer
HW928-421-418 Activation date Nov 25,2025 Warranty expires
Nov 25, 2027 Hardware ver. A4280
*/
// 3. 定义段落数据
char * paragraphs[] = {
    "Device name", "Lifeline Health\nWatch v1",
    "Serial number", "HW928-421-418",
    "Activation date", "Nov 25, 2025",

    "Warranty expires", "Nov 25, 2027",
    "Hardware ver.", "A4280",

};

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
void stop_battery_update_timer(void)
{
    if (battery_update_timer != NULL) {
        lv_timer_del(battery_update_timer);
        battery_update_timer = NULL;
    }
}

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
void stop_imu_timer(void)
{
    if (imu_timer != NULL) {
        lv_timer_del(imu_timer);
        imu_timer = NULL;
    }
}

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
void start_imu_timer(void)
{
    // 如果定时器已经存在，先停止它
    if (imu_timer != NULL) {
        lv_timer_del(imu_timer);
    }
    imu_timer = lv_timer_create(imu_timer_cb, 1000, NULL);
}

//original
#if 0  
void create_screen_device_info_scroll(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_DEVICE_INFO_SCROLL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

  // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
     lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    lv_obj_t * parent = lv_obj_create(container);
    lv_obj_set_style_bg_opa(parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(parent, 0, 0);
    lv_obj_set_size(parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);


    // 4. 动态创建段落
    for (int i = 0; i < sizeof(paragraphs) / sizeof(paragraphs[0]); i += 2) {
        // 第一行（白色）
        lv_obj_t * line1 = lv_label_create(parent);
		lv_obj_set_style_text_font(line1, &lv_font_montserrat_36, 0); 
        lv_label_set_text(line1, paragraphs[i]);
        lv_obj_set_style_text_color(line1, lv_color_white(), 0);
        lv_obj_set_width(line1, lv_pct(90));

        // 第二行（灰色）
        lv_obj_t * line2 = lv_label_create(parent);
		lv_obj_set_style_text_font(line2, &lv_font_montserrat_36, 0); 
        lv_label_set_text(line2, paragraphs[i + 1]);
        lv_obj_set_style_text_color(line2, lv_color_hex(0x009900), 0);
        lv_obj_set_width(line2, lv_pct(90));

        // 段间空行（除非是最后一段）
        if (i + 2 < sizeof(paragraphs) / sizeof(paragraphs[0])) {
            lv_obj_t * space = lv_label_create(parent);
            lv_label_set_text(space, "");
            lv_obj_set_height(space, 10); // 空行高度
        }
    }

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
 }
#endif

#if 0
void create_screen_device_info_scroll(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_DEVICE_INFO_SCROLL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Firmware Version
    lv_obj_t * firmware_version_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(firmware_version_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(firmware_version_label, lv_color_white(), 0);
    char firmware_version_str[80];
    snprintf(firmware_version_str, sizeof(firmware_version_str), "FW: %s", get_version());
    lv_label_set_text(firmware_version_label, firmware_version_str);
    lv_obj_align(firmware_version_label, LV_ALIGN_LEFT_MID, 20, -170);

    //Build Time
    lv_obj_t * build_time_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(build_time_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(build_time_label, lv_color_white(), 0);
    char build_time_str[80];
    snprintf(build_time_str, sizeof(build_time_str), "Build: %s %s", __DATE__, __TIME__);
    lv_label_set_text(build_time_label, build_time_str);
    lv_obj_align(build_time_label, LV_ALIGN_LEFT_MID, 20, -150);

    //Version
    lv_obj_t * version_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(version_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(version_label, lv_color_white(), 0);
    lv_label_set_text(version_label, version);
    lv_obj_align(version_label, LV_ALIGN_LEFT_MID, 20, -130);

    //Accelerometer Data
    accel_data_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(accel_data_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(accel_data_label, lv_color_white(), 0);
    lv_label_set_text(accel_data_label, "Acc: X=0, Y=0, Z=0");
    lv_obj_align(accel_data_label, LV_ALIGN_LEFT_MID, 20, -110);

    //Gyroscope Data
    // gyro_data_label = lv_label_create(this_screen);
    // lv_obj_set_style_text_font(gyro_data_label, &lv_font_montserrat_18, 0);
    // lv_obj_set_style_text_color(gyro_data_label, lv_color_white(), 0);
    // lv_label_set_text(gyro_data_label, "Gyr: X=0, Y=0, Z=0");
    // lv_obj_align(gyro_data_label, LV_ALIGN_LEFT_MID, 20, -90);


/*************************wifi指标测试开始***************************/
    // wifi数据定时更新数据
    bool network_is_connected = hia_interface_get_network_is_connected();
    bool mqtt_is_connected = hia_interface_get_mqtt_is_connected();
    int16_t rssi = 0;
    float per = 0.0f;
    hia_interface_get_wifi_signal_strength(&rssi);
    hia_interface_get_wifi_packet_error_rate(&per);

    char network_status_text[32];
    char mqtt_status_text[32];
    char rssi_text[32];
    char per_text[32];
    char band_text[32];
    
    snprintf(network_status_text, sizeof(network_status_text), "Wifi Status: %s", network_is_connected ? "Connected" : "Disconnected");
    snprintf(mqtt_status_text, sizeof(mqtt_status_text), "Service Status: %s", mqtt_is_connected ? "Connected" : "Disconnected");
    snprintf(rssi_text, sizeof(rssi_text), "RSSI: %d dBm", rssi);
    snprintf(per_text, sizeof(per_text), "PER: %.2f%%", per);
    printf("%s, %s, %s\n", network_status_text, mqtt_status_text, rssi_text, per_text);
    

    //wifi连接状态
    status_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(status_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(status_text_label, lv_color_white(), 0);
    lv_label_set_text(status_text_label, network_status_text);
    lv_obj_align(status_text_label, LV_ALIGN_LEFT_MID, 20, -70);
    //RSSI
    rssi_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(rssi_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(rssi_text_label, lv_color_white(), 0);
    lv_label_set_text(rssi_text_label, rssi_text);
    lv_obj_align(rssi_text_label, LV_ALIGN_LEFT_MID, 20, -50);
    //PER
    per_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(per_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(per_text_label, lv_color_white(), 0);
    lv_label_set_text(per_text_label, per_text);
    lv_obj_align(per_text_label, LV_ALIGN_LEFT_MID, 20, -30);
    //Band
    band_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(band_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(band_text_label, lv_color_white(), 0);
    lv_label_set_text(band_text_label, "Band: --");
    lv_obj_align(band_text_label, LV_ALIGN_LEFT_MID, 20, -10);
    //wifi mac
    wifi_mac_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(wifi_mac_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(wifi_mac_text_label, lv_color_white(), 0);
    lv_label_set_text(wifi_mac_text_label, "wifi mac: ");  
    lv_obj_align(wifi_mac_text_label, LV_ALIGN_LEFT_MID, 20, 10);
    //mqtt服务连接状态
    mqtt_status_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(mqtt_status_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(mqtt_status_text_label, lv_color_white(), 0);
    lv_label_set_text(mqtt_status_text_label, mqtt_status_text);
    lv_obj_align(mqtt_status_text_label, LV_ALIGN_LEFT_MID, 20, 30);
    //bt mac
    bt_mac_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(bt_mac_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(bt_mac_text_label, lv_color_white(), 0);
    lv_label_set_text(bt_mac_text_label, "bt mac: ");  
    lv_obj_align(bt_mac_text_label, LV_ALIGN_LEFT_MID, 20, 50);

    //bt status
    bt_status_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(bt_status_text_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(bt_status_text_label, lv_color_white(), 0);
    lv_label_set_text(bt_status_text_label, "BT Status: ");  
    lv_obj_align(bt_status_text_label, LV_ALIGN_LEFT_MID, 20, 70);

    //Create an 1s timer
    if (wifi_timer_ms != NULL) {
        lv_timer_del(wifi_timer_ms);
    }
    wifi_timer_ms = lv_timer_create(wifi_timer, 2000, NULL);

    // 注意：IMU定时器不在这里创建，只在进入相关屏幕时创建
	/*************************wifi指标测试结束***************************/

#ifdef USE_GIT
    lv_obj_t * btn = lv_btn_create(idle_screen);
    lv_obj_set_size(btn, 80, 30);
    lv_obj_set_style_bg_color(btn, lv_palette_main(LV_PALETTE_GREEN), 0);
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, "Github");
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 150);
#endif

#if 0
    lv_obj_t * btn_evt = lv_btn_create(idle_screen);
    lv_obj_set_size(btn_evt, 100, 100);
    lv_obj_set_style_radius(btn_evt, 50, LV_PART_MAIN); // 左侧圆角
    lv_obj_set_style_bg_color(btn_evt, lv_palette_main(LV_PALETTE_RED), 0);
   // lv_obj_t * label_evt = lv_label_create(btn_evt);
  //  lv_label_set_text(label_evt, "Event");
    lv_obj_align(btn_evt, LV_ALIGN_CENTER, 0, 130);
    //Add click event for "Event" button
    lv_obj_add_event_cb(btn_evt, virtual_event_cb, LV_EVENT_CLICKED, NULL);

#endif // USE_EVENT_SIMULATION




#ifdef USE_GIT
    //Add click event for "Github" button
    lv_obj_add_event_cb(btn, url_event_cb, LV_EVENT_CLICKED, NULL);
#endif
/*

    // 1. 创建 GIF 对象
    lv_obj_t * gif = lv_gif_create(lv_scr_act());

    // 2. 设置 GIF 文件路径（支持本地文件系统或嵌入式存储）
    lv_gif_set_src(gif, "S:/path/to/your_animation.gif");  // 例如 SPI Flash 中的路径

    // 3. 可选：设置循环播放（默认 true）
    lv_gif_set_loop(gif, true);  // true = 循环播放，false = 播放一次

    // 4. 可选：调整 GIF 显示大小（按原始尺寸或缩放）
    lv_obj_set_size(gif, 200, 200);  // 缩放至 200x200
    lv_obj_center(gif);              // 居中显示
*/
#if 0
#ifdef USE_GIF

    // 2. 创建 GIF 对象
//ffmpeg -i fish.gif a_output_%03d.png
    gif_img = lv_img_create(idle_screen);
  //  lv_img_set_src(bg_img, &watch); // 设置图片源
    lv_img_set_src(gif_img, &gif_frames[0]); // 设置图片源
    lv_obj_align(gif_img,  LV_ALIGN_CENTER, 0, 70);

   lv_timer_create(anim_cb, 200, NULL);
#endif // USE_GIF
#endif // 0


 }

#endif
void create_screen_entrance_data_report(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_ENTRANCE_DATA_REPORT] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Button

    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn0, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -130);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "SPO2");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt0);
    
    
    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "HR");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 130);
    
    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "Step \nCounter");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);

 
    //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_0);
    
    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);
    
    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    

	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

    test_screen = this_screen;

}

// Heath Data - 动态从健康历史数据获取
// 定义全局或静态数组存储标签指针
#define MAX_LINES 100  // 支持更多行数据（24条心率数据 × 4行 = 96行）
static lv_obj_t *label_lines[MAX_LINES] = {NULL};
static int line_count = 0;
static lv_obj_t *current_parent = NULL; // 保存父容器以便重新创建标签

/*******************************************************************************
 * @fn          update_health_data_labels
 *******************************************************************************
 * @brief       更新心率历史数据显示标签
 * @details     清理现有标签并根据心率历史数据创建新的显示标签
 *              - 获取心率历史数据并转换为可读格式
 *              - 为每条数据创建时间戳、平均心率、最小心率和最大心率标签
 *              - 处理无数据情况的提示信息显示
 * @param[in]   parent  父容器对象指针
 * @param[out]  none
 * @return      none
 * @note        该函数会清理现有标签并重新创建，以显示最新的心率历史数据
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels(parent_container);
 * @endcode
 * @see         health_history_get_hr_entries
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void update_health_data_labels(lv_obj_t *parent) {
    // 清理现有标签
    for (int i = 0; i < MAX_LINES; i++) {
        if (label_lines[i] != NULL) {
            lv_obj_del(label_lines[i]);
            label_lines[i] = NULL;
        }
    }
    line_count = 0;

    /* 【SRAM 快速读取】直接从 SRAM 读取历史数据，无需 Flash 操作 */
    printf("[HR_SCREEN] Reading heart rate history from SRAM (fast)...\n");
    
    // 获取心率历史数据（从 SRAM 读取，最多30条）
    uint8_t count = 30; // SRAM 中最多存储30条
    sram_hr_entry_t buffer[30];

    cy_rslt_t result = health_data_get_hr_from_sram(buffer, &count);
    printf("[HR_SCREEN] Got %d heart rate entries from SRAM, result=%d\n", count, result);

    if (result == CY_RSLT_SUCCESS && count > 0) {
        printf("[HR_SCREEN] Processing %d heart rate history entries\n", count);
        // 动态创建段落 - 每条数据包含4行：日期时间、平均心率、最小心率、最大心率
        for (int i = 0; i < count && line_count < MAX_LINES; i++) {
            // 使用 UTC 秒 + 时区偏移格式化为本地时间
            char time_str[32];
            sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
            int16_t tz_offset = utc_time_get_timezone_offset(utc);
            time_t t = (time_t)((int64_t)buffer[i].utc_sec + tz_offset);
            struct tm *tm_info = gmtime(&t);
            if (tm_info != NULL) {
                snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d",
                         tm_info->tm_year + 1900, tm_info->tm_mon + 1,
                         tm_info->tm_mday, tm_info->tm_hour, tm_info->tm_min);
            } else {
                snprintf(time_str, sizeof(time_str), "Invalid Time");
            }

            // 第一行：日期时间（白色）
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_30, 0);
                lv_label_set_text(label_lines[line_count], time_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_white(), 0);
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                printf("[HR_SCREEN] Created time label: %s at index %d\n", time_str, line_count);
            } else {
                printf("[HR_SCREEN] Failed to create time label at index %d\n", line_count);
            }
            line_count++;
            
            /* 每创建8个标签让出CPU一次，避免阻塞UI（8个标签=2条完整数据）*/
            if (line_count % 8 == 0) {
                lv_task_handler();
                vTaskDelay(pdMS_TO_TICKS(5));
            }

            // 第二行：平均心率（绿色）
            char hr_str[32];
            snprintf(hr_str, sizeof(hr_str), "HR avg:%d", buffer[i].avg_hr);
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines[line_count], hr_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_hex(0x00FF00), 0); // 绿色
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                //printf("[HR_SCREEN] Created HR label: %s at index %d\n", hr_str, line_count);
            } else {
                //printf("[HR_SCREEN] Failed to create HR label at index %d\n", line_count);
            }
            line_count++;

            // 第三行：最小心率（浅绿色）
            char min_hr_str[32];
            snprintf(min_hr_str, sizeof(min_hr_str), "HR min:%d", buffer[i].min_hr);
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines[line_count], min_hr_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_hex(0x90EE90), 0); // 浅绿色
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                //printf("[HR_SCREEN] Created min HR label: %s at index %d\n", min_hr_str, line_count);
            } else {
                //printf("[HR_SCREEN] Failed to create min HR label at index %d\n", line_count);
            }
            line_count++;

            // 第四行：最大心率（深绿色）
            char max_hr_str[32];
            snprintf(max_hr_str, sizeof(max_hr_str), "HR max:%d", buffer[i].max_hr);
            label_lines[line_count] = lv_label_create(parent);
            if (label_lines[line_count] != NULL) {
                lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines[line_count], max_hr_str);
                lv_obj_set_style_text_color(label_lines[line_count], lv_color_hex(0x006400), 0); // 深绿色
                lv_obj_set_width(label_lines[line_count], lv_pct(90));
                //printf("[HR_SCREEN] Created max HR label: %s at index %d\n", max_hr_str, line_count);
            } else {
                //printf("[HR_SCREEN] Failed to create max HR label at index %d\n", line_count);
            }
            line_count++;

            // 段间空行（除非是最后一段）
            if (i + 1 < count && line_count < MAX_LINES) {
                label_lines[line_count] = lv_label_create(parent);
                lv_label_set_text(label_lines[line_count], "");
                lv_obj_set_height(label_lines[line_count], 10); // 空行高度
                line_count++;
            }
        }
    } else {
        // 如果没有历史数据，显示提示信息
        label_lines[line_count] = lv_label_create(parent);
        lv_obj_set_style_text_font(label_lines[line_count], &lv_font_montserrat_42, 0);
        lv_label_set_text(label_lines[line_count], "No HR data available");
        lv_obj_set_style_text_color(label_lines[line_count], lv_color_white(), 0);
        lv_obj_set_width(label_lines[line_count], lv_pct(90));
        line_count++;
    }

    // 确保所有创建的标签都是可见的，并隐藏多余的标签
    for (int j = 0; j < line_count; j++) {
        if (label_lines[j] != NULL) {
            lv_obj_clear_flag(label_lines[j], LV_OBJ_FLAG_HIDDEN); // 确保创建的标签可见
        }
    }

    // 隐藏多余的标签
    for (int j = line_count; j < MAX_LINES; j++) {
        if (label_lines[j] != NULL) {
            lv_obj_add_flag(label_lines[j], LV_OBJ_FLAG_HIDDEN); // 隐藏多余的标签
        }
    }
}



/*******************************************************************************
 * @fn          health_data_update_timer_cb
 *******************************************************************************
 * @brief       心率健康数据更新定时器回调函数
 * @details     定期清理并重新创建心率健康数据标签，以更新显示的心率历史数据
 *              - 检查全局父容器指针是否为空
 *              - 调用实际的心率数据更新函数
 * @param[in]   timer  LVGL定时器指针
 * @param[out]  none
 * @return      none
 * @note        该函数通过检查current_parent是否为空来决定是否更新标签
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(health_data_update_timer_cb, 30000, NULL);
 * @endcode
 * @see         update_health_data_labels
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void health_data_update_timer_cb(lv_timer_t *timer) {
    // 定时器已禁用：只在进入页面时读取一次Flash
    // 如需刷新，可通过 update_health_data_labels_wrapper() 手动调用
    (void)timer;
}

/*******************************************************************************
 * @fn          create_screen_health_data_scroll
 *******************************************************************************
 * @brief       创建心率历史数据滚动屏幕
 * @details     创建显示心率历史数据的滚动屏幕，包含时间戳、平均心率、最小心率和最大心率
 *              - 创建滚动容器和垂直布局
 *              - 初始化心率历史数据标签
 *              - 设置30秒定时器自动更新数据
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该屏幕显示心率历史数据，每30秒自动更新一次
 * @warning     无
 * @par         示例
 * @code
 *              create_screen_health_data_scroll();
 * @endcode
 * @see         update_health_data_labels, health_data_update_timer_cb
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void create_screen_health_data_scroll(void)
{
    // 重置标签计数器，确保从索引0开始
    line_count = 0;

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HEALTH_DATA_SCROLL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    current_parent = lv_obj_create(container);
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

    // 初始化并创建标签（只在进入页面时读取一次Flash）
    update_health_data_labels(current_parent);

    // 移除定时器：只在进入页面时读取一次，不自动刷新
    // lv_timer_create(health_data_update_timer_cb, 30000, NULL);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

/*******************************************************************************
 * @fn          update_health_data_labels_wrapper
 *******************************************************************************
 * @brief       心率历史数据更新包装函数
 * @details     包装函数，用于在状态表中调用心率历史数据更新功能
 *              - 检查全局父容器指针是否为空
 *              - 调用实际的心率数据更新函数
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该函数主要用于在状态表中调用心率数据更新功能
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels_wrapper();
 * @endcode
 * @see         update_health_data_labels
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void update_health_data_labels_wrapper(void) {
    // 使用全局的 current_parent 参数调用原函数
    if (current_parent != NULL) {
        update_health_data_labels(current_parent);
    }
}


 

// 定义全局或静态数组存储标签指针
static lv_obj_t *label_lines_spo2[MAX_LINES] = {NULL};
static int line_count_spo2 = 0;
static lv_obj_t *current_parent_spo2 = NULL; // 保存父容器以便重新创建标签

/*******************************************************************************
 * @fn          update_health_data_labels_spo2
 *******************************************************************************
 * @brief       更新血氧历史数据显示标签
 * @details     清理现有标签并根据血氧历史数据创建新的显示标签
 *              - 获取血氧历史数据并转换为可读格式
 *              - 为每条数据创建时间戳和平均血氧值标签
 *              - 处理无数据情况的提示信息显示
 * @param[in]   parent  父容器对象指针
 * @param[out]  none
 * @return      none
 * @note        该函数会清理现有标签并重新创建，以显示最新的血氧历史数据
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels_spo2(parent_container);
 * @endcode
 * @see         health_history_get_spo2_entries
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void update_health_data_labels_spo2(lv_obj_t *parent) {
    // 清理现有标签
    for (int i = 0; i < MAX_LINES; i++) {
        if (label_lines_spo2[i] != NULL) {
            lv_obj_del(label_lines_spo2[i]);
            label_lines_spo2[i] = NULL;
        }
    }
    line_count_spo2 = 0;

    /* 【SRAM 快速读取】直接从 SRAM 读取历史数据，无需 Flash 操作 */
    LOG_INFO("[SPO2_SCREEN] Reading SpO2 history from SRAM (fast)...\n");
    
    // 获取血氧历史数据（从 SRAM 读取，最多48条）
    uint8_t count = 30; // 最多显示30条
    sram_spo2_entry_t buffer[30];

    cy_rslt_t result = health_data_get_spo2_from_sram(buffer, &count);
    LOG_INFO("[SPO2_SCREEN] Got %d SpO2 entries from SRAM, result=%d\n", count, result);

    if (result == CY_RSLT_SUCCESS && count > 0) {
        LOG_INFO("[SPO2_SCREEN] Processing %d SpO2 history entries\n", count);
        // 动态创建段落 - 每条数据包含2行：日期时间、血氧值
        for (int i = 0; i < count && line_count_spo2 < MAX_LINES; i++) {
            // 使用 UTC 秒 + 时区偏移格式化为本地时间
            char time_str[32];
            sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
            int16_t tz_offset = utc_time_get_timezone_offset(utc);
            time_t t = (time_t)((int64_t)buffer[i].utc_sec + tz_offset);
            struct tm *tm_info = gmtime(&t);
            if (tm_info != NULL) {
                snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d",
                         tm_info->tm_year + 1900, tm_info->tm_mon + 1,
                         tm_info->tm_mday, tm_info->tm_hour, tm_info->tm_min);
            } else {
                snprintf(time_str, sizeof(time_str), "Invalid Time");
            }

            // 第一行：日期时间（白色）
            label_lines_spo2[line_count_spo2] = lv_label_create(parent);
            if (label_lines_spo2[line_count_spo2] != NULL) {
                lv_obj_set_style_text_font(label_lines_spo2[line_count_spo2], &lv_font_montserrat_30, 0);
                lv_label_set_text(label_lines_spo2[line_count_spo2], time_str);
                lv_obj_set_style_text_color(label_lines_spo2[line_count_spo2], lv_color_white(), 0);
                lv_obj_set_width(label_lines_spo2[line_count_spo2], lv_pct(90));
                LOG_INFO("[SPO2_SCREEN] Created time label: %s at index %d\n", time_str, line_count_spo2);
            } else {
                LOG_ERROR("[SPO2_SCREEN] Failed to create time label at index %d\n", line_count_spo2);
            }
            line_count_spo2++;

            // 第二行：血氧值（绿色）- 显示单次测量值
            char spo2_str[32];
            snprintf(spo2_str, sizeof(spo2_str), "SPO2:%d%%", buffer[i].spo2_value);
            label_lines_spo2[line_count_spo2] = lv_label_create(parent);
            if (label_lines_spo2[line_count_spo2] != NULL) {
                lv_obj_set_style_text_font(label_lines_spo2[line_count_spo2], &lv_font_montserrat_42, 0);
                lv_label_set_text(label_lines_spo2[line_count_spo2], spo2_str);
                lv_obj_set_style_text_color(label_lines_spo2[line_count_spo2], lv_color_hex(0x00FF00), 0); // 绿色
                lv_obj_set_width(label_lines_spo2[line_count_spo2], lv_pct(90));
                //printf("[SPO2_SCREEN] Created SPO2 label: %s at index %d\n", spo2_str, line_count_spo2);
            } else {
                //printf("[SPO2_SCREEN] Failed to create SPO2 label at index %d\n", line_count_spo2);
            }
            line_count_spo2++;
            
            /* 每创建6个标签让出CPU一次，避免阻塞UI（6个标签=2条完整数据）*/
            if (line_count_spo2 % 6 == 0) {
                lv_task_handler();
                vTaskDelay(pdMS_TO_TICKS(5));
            }

            // 段间空行（除非是最后一段）
            if (i + 1 < count && line_count_spo2 < MAX_LINES) {
                label_lines_spo2[line_count_spo2] = lv_label_create(parent);
                lv_label_set_text(label_lines_spo2[line_count_spo2], "");
                lv_obj_set_height(label_lines_spo2[line_count_spo2], 10); // 空行高度
                line_count_spo2++;
            }
        }
    } else {
        // 如果没有历史数据，显示提示信息
        label_lines_spo2[line_count_spo2] = lv_label_create(parent);
        lv_obj_set_style_text_font(label_lines_spo2[line_count_spo2], &lv_font_montserrat_42, 0);
        lv_label_set_text(label_lines_spo2[line_count_spo2], "No SPO2 data available");
        lv_obj_set_style_text_color(label_lines_spo2[line_count_spo2], lv_color_white(), 0);
        lv_obj_set_width(label_lines_spo2[line_count_spo2], lv_pct(90));
        line_count_spo2++;
    }

    // 确保所有创建的标签都是可见的，并隐藏多余的标签
    for (int j = 0; j < line_count_spo2; j++) {
        if (label_lines_spo2[j] != NULL) {
            lv_obj_clear_flag(label_lines_spo2[j], LV_OBJ_FLAG_HIDDEN); // 确保创建的标签可见
        }
    }

    // 隐藏多余的标签
    for (int j = line_count_spo2; j < MAX_LINES; j++) {
        if (label_lines_spo2[j] != NULL) {
            lv_obj_add_flag(label_lines_spo2[j], LV_OBJ_FLAG_HIDDEN); // 隐藏多余的标签
        }
    }
}



/*******************************************************************************
 * @fn          health_data_update_timer_spo2_cb
 *******************************************************************************
 * @brief       血氧健康数据更新定时器回调函数
 * @details     定期清理并重新创建血氧健康数据标签，以更新显示的血氧历史数据
 * @param[in]   timer  LVGL定时器指针
 * @param[out]  none
 * @return      none
 * @note        该函数通过检查current_parent_spo2是否为空来决定是否更新标签
 * @warning     无
 * @par         示例
 * @code
 *              // 通常由LVGL定时器系统自动调用
 *              lv_timer_create(health_data_update_timer_spo2_cb, 30000, NULL);
 * @endcode
 * @see         update_health_data_labels_spo2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

static void health_data_update_timer_spo2_cb(lv_timer_t *timer) {
    // 定时器已禁用：只在进入页面时读取一次Flash
    // 如需刷新，可通过 update_health_data_labels_spo2_wrapper() 手动调用
    (void)timer;
}

/*******************************************************************************
 * @fn          create_screen_health_data_scroll_spo2
 *******************************************************************************
 * @brief       创建血氧历史数据滚动屏幕
 * @details     创建显示血氧历史数据的滚动屏幕，包含时间戳和平均血氧值
 *              - 创建滚动容器和垂直布局
 *              - 初始化血氧历史数据标签
 *              - 设置30秒定时器自动更新数据
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该屏幕显示血氧历史数据，每30秒自动更新一次
 * @warning     无
 * @par         示例
 * @code
 *              create_screen_health_data_scroll_spo2();
 * @endcode
 * @see         update_health_data_labels_spo2, health_data_update_timer_spo2_cb
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void create_screen_health_data_scroll_spo2(void)
{
    // 重置标签计数器，确保从索引0开始
    line_count_spo2 = 0;

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HEALTH_DATA_SCROLL_SPO2] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 440);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    current_parent_spo2 = lv_obj_create(container);
    lv_obj_set_style_bg_opa(current_parent_spo2, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent_spo2, 0, 0);
    lv_obj_set_size(current_parent_spo2, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent_spo2, LV_FLEX_FLOW_COLUMN); // 垂直排列
    lv_obj_set_flex_align(current_parent_spo2, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

    // 初始化并创建标签（只在进入页面时读取一次Flash）
    update_health_data_labels_spo2(current_parent_spo2);

    // 移除定时器：只在进入页面时读取一次，不自动刷新
    // lv_timer_create(health_data_update_timer_spo2_cb, 30000, NULL);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

/*******************************************************************************
 * @fn          update_health_data_labels_spo2_wrapper
 *******************************************************************************
 * @brief       血氧历史数据更新包装函数
 * @details     包装函数，用于在状态表中调用血氧历史数据更新功能
 *              - 检查全局父容器指针是否为空
 *              - 调用实际的血氧数据更新函数
 * @param[in]   none
 * @param[out]  none
 * @return      none
 * @note        该函数主要用于在状态表中调用血氧数据更新功能
 * @warning     无
 * @par         示例
 * @code
 *              update_health_data_labels_spo2_wrapper();
 * @endcode
 * @see         update_health_data_labels_spo2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-24
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void update_health_data_labels_spo2_wrapper(void) {
    // 使用全局的 current_parent_spo2 参数调用原函数
    if (current_parent_spo2 != NULL) {
        update_health_data_labels_spo2(current_parent_spo2);
    }
}

int step_count = 10000;
lv_obj_t * label_step_count;
static lv_timer_t * step_count_timer = NULL;

/* Step Counter 界面定时器回调 - 每2秒更新步数 */
static void step_count_timer_cb(lv_timer_t * timer)
{
    (void)timer;
    
    if (label_step_count == NULL) {
        return;
    }
    
    /* 检查 Step Counter 界面是否可见 */
    lv_obj_t * screen = lv_obj_get_parent(label_step_count);
    if (screen == NULL || !lv_obj_is_visible(screen)) {
        return;
    }
    
    char tmp[16];
    uint32_t steps;
    
    /* CM55 独占管理步数历史，直接读取今日总步数 */
    steps = step_history_get_today_steps();
    
    snprintf(tmp, sizeof(tmp), "%lu", (unsigned long)steps);
    lv_label_set_text(label_step_count, tmp);
    
    
    
    /* 同步更新主界面步数标签 */
    ui_step_cb(steps);
}

void load_step_count(void)
{
    char tmp[16];
    uint32_t steps;
    
    /* CM55 独占管理步数历史，直接读取今日总步数 */
    steps = step_history_get_today_steps();
    
    snprintf(tmp, sizeof(tmp), "%lu", (unsigned long)steps);
    lv_label_set_text(label_step_count, tmp);
    
    /* Refresh step count on health activity screen */
    refresh_step_count_scr_ha(steps);
    /* 创建定时器，每2秒更新一次步数（如果还没有创建） */
    if (step_count_timer == NULL) {
        step_count_timer = lv_timer_create(step_count_timer_cb, 2000, NULL);
    }
}
void create_screen_step_count(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_STEP_COUNT] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	//Title
    lv_obj_t * title_label = lv_label_create(this_screen); //2
    
    lv_obj_set_style_text_font(title_label,  &lv_font_montserrat_30, 0);
    lv_label_set_text(title_label, "Current Step Count"); //" 82 ° F"
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_align(title_label, LV_ALIGN_CENTER, 0, -150);
	
    // Step count Label
    label_step_count = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_step_count, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(label_step_count, lv_color_white(), 0);
    lv_obj_align(label_step_count, LV_ALIGN_CENTER, 0, -10); // 向上偏移30像素
    lv_label_set_text(label_step_count, "12047");
}

void create_screen_cancel_memo_call(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_CANCEL_MEMO_CALL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t * label = lv_label_create(this_screen); 
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(label, "Cancel Memo?"); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, -150);



    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "Yes, Cancel");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn2);

    // Set image source of the button
    lv_obj_set_style_bg_img_src(btn2, &btn_blue, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn2, &btn_blue, LV_STATE_PRESSED | LV_PART_MAIN);


    //
    lv_obj_set_size(btn2, 320, 147); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 130);
    
    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "No, Record");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_2);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    test_screen = this_screen;
}



char screen_6_1_txt[10] = "62%";
 void create_screen_6_1(void)
 {
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_6_1] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &icon_charging); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
     lv_obj_set_style_text_font(label,  &lv_font_montserrat_48, 0);
     lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


      lv_label_set_text(label, screen_6_1_txt); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);


    // For debug only
    test_screen = this_screen;
 }

void create_screen_6_2(void)
 {
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_6_2] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &icon_charging); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -150);

    //Text
    lv_obj_t * label = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label,  &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);


    lv_label_set_text(label, "Updating...\nKeep On\nCharger"); //

    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

#ifdef USE_GIF
    gif_img = lv_img_create(this_screen);
    lv_img_set_src(gif_img, &gif_frames[0]); // 设置图片源
    lv_obj_align(gif_img,  LV_ALIGN_CENTER, 0, 150);

    if (anim_cb_timer_ms != NULL) {
        lv_timer_del(anim_cb_timer_ms);
    }
    anim_cb_timer_ms = lv_timer_create(anim_cb, 40, NULL);
#endif // USE_GIF

    // For debug only
    test_screen = this_screen;
}


void create_screen_5_4(void)
 {
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_5_4] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);



#ifdef USE_GIF
//gif_img
    gif_img1 = lv_img_create(this_screen);
    lv_img_set_src(gif_img1, &gif_frames[0]); // 设置图片源
    lv_obj_align(gif_img1,  LV_ALIGN_CENTER, 0, 0);

    if (anim_cb1_timer_ms != NULL) {
        lv_timer_del(anim_cb1_timer_ms);
    }
    anim_cb1_timer_ms = lv_timer_create(anim_cb1, 40, NULL);
#endif // USE_GIF

    // For debug only
    test_screen = this_screen;
}


//#include "../../lv_examples.h"
//#if LV_USE_LIST && LV_BUILD_EXAMPLES
static lv_obj_t * list1;


static void contact_sel_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target_obj(e);
    if(code == LV_EVENT_CLICKED) {
        LV_UNUSED(obj);
        snprintf(current_contact, sizeof(current_contact), "%s", lv_list_get_button_text(list1, obj));
        LV_LOG_USER("Clicked: %s", lv_list_get_button_text(list1, obj));

         snprintf(txt_3_1_a, sizeof(txt_3_1_a), "Record\n Voice Memo\n for %s",current_contact);


        goto_screen(SCREEN_3_1_A);
        NAV_PRINT("Breeze:                                          Switched to screen %d\n", current_screen_id);

        printf("current_contact: %s", current_contact);
    }
}


void get_pic_size(lv_img_dsc_t * pic, int * pic_size)
{
            // 2. 获取图片尺寸
    lv_image_header_t header;
    lv_img_dsc_t _pic = *pic;

    pic_size[0] = _pic.header.w;
    pic_size[1] = _pic.header.h;
}
void add_img_to_btn(lv_obj_t * btn, lv_img_dsc_t * pic)
{

    lv_obj_remove_style_all(btn);

    lv_obj_set_style_bg_img_src(btn, pic, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, pic, LV_STATE_PRESSED | LV_PART_MAIN);

   int pic_size[2];
   get_pic_size(&memo, pic_size);
    // Button Size
    lv_obj_set_size(btn, pic_size[0], pic_size[1]);

}
#ifdef  USE_TOP_MENU
// Create Main Screen（Black bg + 4 buttons）
static void create_screen_top_menu(void) {

     lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_TOP_MENU] = this_screen;
        // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_img_set_src(bg_img, &blk_watch); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, 0);

    // 创建 4 个按钮（2x2 网格布局）
    lv_obj_t * btn1 = lv_btn_create(this_screen);
    lv_obj_t * btn2 = lv_btn_create(this_screen);
    lv_obj_t * btn3 = lv_btn_create(this_screen);
    lv_obj_t * btn4 = lv_btn_create(this_screen);

    // 设置按钮位置（2x2 网格）
    lv_obj_set_size(btn1, 100, 100);
    lv_obj_set_size(btn2, 100, 100);
    lv_obj_set_size(btn3, 100, 100);
    lv_obj_set_size(btn4, 100, 100);

    add_img_to_btn(btn1, &memo);


    lv_obj_align(btn1, LV_ALIGN_CENTER, -60, -60);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 60, -60);
    lv_obj_align(btn3, LV_ALIGN_CENTER, -60, 60);
    lv_obj_align(btn4, LV_ALIGN_CENTER, 60, 60);

/*
    // 添加按钮图标（使用 LVGL 内置符号）
    lv_obj_t * label1 = lv_label_create(btn1);
    lv_label_set_text(label1, LV_SYMBOL_CALL " App1");
    lv_obj_center(label1);
*/
    lv_obj_t * label2 = lv_label_create(btn2);
    lv_label_set_text(label2, LV_SYMBOL_WIFI " App2");
    lv_obj_center(label2);

    lv_obj_t * label3 = lv_label_create(btn3);
    lv_label_set_text(label3, LV_SYMBOL_SETTINGS " App3");
    lv_obj_center(label3);

    lv_obj_t * label4 = lv_label_create(btn4);
    lv_label_set_text(label4, LV_SYMBOL_BLUETOOTH " App4");
    lv_obj_center(label4);

    set_btn_id(btn1, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    /*
    // 绑定按钮点击事件
    lv_obj_add_event_cb(btn1, [](lv_event_t * e) {
        lv_scr_load_anim(app1_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app1_page;
    }, LV_EVENT_CLICKED,);

    lv_obj_add_event_cb(btn2, [](lv_event_t * e) {
        lv_scr_load_anim(app2_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app2_page;
    }, LV_EVENT_CLICKED,);

    lv_obj_add_event_cb(btn3, [](lv_event_t * e) {
        lv_scr_load_anim(app3_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app3_page;
    }, LV_EVENT_CLICKED,);

    lv_obj_add_event_cb(btn4, [](lv_event_t * e) {
        lv_scr_load_anim(app4_page, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, false);
        current_page = app4_page;
    }, LV_EVENT_CLICKED,);
    */
}

#endif
void lvgl_test(void)
{


}

int slider_counter = 0;
static void slider_timer_cb(lv_timer_t *timer) {

        printf("%d\n", slider_counter);

         if (slider_counter < 6)
         {
              lv_scr_load(get_screen(slider_counter));
              current_screen_id = slider_counter;
         }
        else if ((slider_counter >= 6) && (slider_counter < SCREEN_3_1_A)) //invalid
         {

         }
        else //type1,2,3
        {
             lv_scr_load(get_screen(slider_counter + 11));
             current_screen_id = slider_counter + 11;

        }
        printf("%d\n", current_screen_id);
        slider_counter ++;
        if (current_screen_id  >= SCREEN_COUNT - 1)
        {
            slider_counter = 0;
        }

}



void ui_data_init(void)
{
   // sprintf(current_contact, "%s", names[0]);
}

int is_static(screen_id_t id)
{
    for (int i=0; i < STATIC_SCREEN_COUNT; i++)
    {
        if (static_screens[i] == id)
            return 1;
    }
    return 0;
}
#ifdef USE_EVENT_SIMULATION

#define EVENT       0        //0:Fall   1:Call in
static void chk_evt(lv_timer_t *timer)
{
    if (v_evt.counter)
    {
        v_evt.counter--;
        if (v_evt.counter == 0)
        {
            printf("Event: %d occurs\n", v_evt.event);
            if (v_evt.event == EVT_CALL_IN)
            {
#if (EVENT== 0)
                start_auto_dial_prepare();

                goto_screen(SCREEN_FALL);
#endif

#if (EVENT== 1)

                goto_screen(SCREEN_4_2);  //Call in
#endif
            }

        }
    }
    
   

}
#endif // USE_EVENT_SIMULATION









static void btn_event_cb_brz(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target_obj(e);
    printf("---------------------------------*****************************\n");
    if(code == LV_EVENT_CLICKED) {
		 printf("***********************************\n");
        static uint8_t cnt = 0;
        cnt++;
		printf("Button: %d\n", cnt);
        /*Get the first child of the button which is the label and change its text*/
       // lv_obj_t * label = lv_obj_get_child(btn, 0);
       // lv_label_set_text_fmt(the_label, "Button: %d", cnt);
       lv_scr_load(home_screen);
    }
}

/**
 * Create a button with a label and react on click event.
 */
void create_screen_idle_home(void)
{
    idle_home_screen  = lv_obj_create(NULL);    /*Add a button the current screen*/
    screens[SCREEN_IDLE_HOME] = idle_home_screen;

	//lv_obj_set_style_bg_color(idle_home_screen, lv_color_black(), LV_PART_MAIN);  
	//lv_obj_set_style_bg_opa(idle_home_screen, LV_OPA_COVER, LV_PART_MAIN);
    
    #if 1
    // Add a background image
    lv_obj_t *bg_img = lv_img_create(idle_home_screen);  //0

    lv_img_set_src(bg_img, &bkg01); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, -35);
    
   // the_label = lv_label_create(ui_StartScreenBrz);          /*Add a label to the button*/
    //lv_label_set_text(the_label, "Button");                     /*Set the labels text*/
  
    //lv_obj_align(the_label, LV_ALIGN_CENTER, 0, -50);
    #endif
    
    #if 0
    lv_obj_t *btn = ui_Button_create(idle_home_screen);
    
    lv_obj_remove_style_all(btn);
       // lv_obj_set_pos(btn, 10, 10);                            /*Set its position*/
    lv_obj_set_size(btn, 321, 116);                          /*Set its size*/

    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 143); //

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_next_photo);
    
    lv_obj_add_event_cb(btn, btn_event_cb_brz, LV_EVENT_ALL, NULL);
	#endif
	//lv_obj_add_event_cb(idle_home_screen, btn_event_cb_brz, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(idle_home_screen, HandleScreenClick, LV_EVENT_CLICKED, NULL);
    
    #if 0
    lv_obj_set_pos(btn, 10, 10);                            /*Set its position*/
    lv_obj_set_size(btn, 250, 120);                          /*Set its size*/
    
    
    
    lv_obj_add_event_cb(btn, btn_event_cb_brz, LV_EVENT_ALL, NULL);           /*Assign a callback to the button*/

    the_label = lv_label_create(btn);          /*Add a label to the button*/
    lv_label_set_text(the_label, "Button");                     /*Set the labels text*/
    lv_obj_center(the_label);
    #endif
}

void check_alert(lv_event_t *e) 
{
	goto_screen(SCREEN_4_1_1);

}


void show_love(void)
{
	// Set recolor
	lv_obj_set_style_img_recolor(img_love, lv_color_hex(0xFFC0CB), 0);  // 0 表示默认状态
	
	// Set transparency
	lv_obj_set_style_img_recolor_opa(img_love, LV_OPA_COVER, 0);
	
}


void cancel_love(void)
{
	// Set recolor
	lv_obj_set_style_img_recolor(img_love, lv_color_hex(0xFFFFFF), 0);  // 0 表示默认状态
	
	// Set transparency
	lv_obj_set_style_img_recolor_opa(img_love, LV_OPA_COVER, 0);
	
}


static void slider1_event_cb(lv_event_t * e) {
    lv_obj_t * slider = lv_event_get_target(e);
    int val = (int)lv_slider_get_value(slider);
    // 此处调用你的驱动函数，如：set_brightness(val);
     mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(val));
    printf("Brightness: %d\n", val);
}

static void slider2_event_cb(lv_event_t * e) {
    lv_obj_t * slider = lv_event_get_target(e);
    int val = (int)lv_slider_get_value(slider);
    // 此处调用你的驱动函数，如：set_brightness(val);
    printf("Volume: %d\n", val);
}

void create_screen_sliders(void) 
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SLIDERS] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	//Brightness
	lv_obj_t *label1 = lv_label_create(this_screen); 

    lv_obj_set_style_text_font(label1,  &lv_font_montserrat_24, 0);
    lv_label_set_text(label1, "Brightness"); 
    lv_obj_set_style_text_color(label1, lv_color_white(), 0);
    lv_obj_align(label1, LV_ALIGN_CENTER, -80, -200);
	
    /* 创建滑块容器或直接在屏幕上创建 */
    lv_obj_t * slider1 = lv_slider_create(this_screen);
 
    lv_obj_set_size(slider1, 60, 250);      // 长条形布局
    //lv_obj_center(slider);  
    lv_obj_align(slider1, LV_ALIGN_CENTER, -80, 0);               // 居中显示
    
    /* 设置范围与初始值 */
    lv_slider_set_range(slider1, 0, 100);
    lv_slider_set_value(slider1, DEFAULT_BRIGHTNESS_LEVEL, LV_ANIM_OFF);

    /* 绑定回调函数 */
    lv_obj_add_event_cb(slider1, slider1_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* 进阶：修改背景和旋钮颜色 */
    lv_obj_set_style_bg_color(slider1, lv_palette_main(LV_PALETTE_BLUE), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider1, lv_palette_main(LV_PALETTE_GREY), LV_PART_MAIN);
    
    //Volume
    lv_obj_t *label2 = lv_label_create(this_screen); 
   
    lv_obj_set_style_text_font(label2,  &lv_font_montserrat_24, 0);
    lv_label_set_text(label2, "Volume"); 
    lv_obj_set_style_text_color(label2, lv_color_white(), 0);
    lv_obj_align(label2, LV_ALIGN_CENTER, 80, -200);
        /* 创建滑块容器或直接在屏幕上创建 */
    lv_obj_t * slider2 = lv_slider_create(this_screen);
    lv_obj_set_size(slider2, 60, 250);      // 长条形布局
    //lv_obj_center(slider);  
    lv_obj_align(slider2, LV_ALIGN_CENTER, 80, 0);               // 居中显示
    
    /* 设置范围与初始值 */
    lv_slider_set_range(slider2, 0, 100);
    lv_slider_set_value(slider2, 50, LV_ANIM_OFF);

    /* 绑定回调函数 */
    lv_obj_add_event_cb(slider2, slider2_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    /* 进阶：修改背景和旋钮颜色 */
    lv_obj_set_style_bg_color(slider2, lv_palette_main(LV_PALETTE_RED), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider2, lv_palette_main(LV_PALETTE_GREY), LV_PART_MAIN);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}





#define CIRCLE_X     -25
#define CIRCLE_Y     164
#define CIRCLE_GAP  25

#define WEATHER_ICON    0
#define     SET_WEATHER_ICON(weather_idx)    lv_img_set_src( lv_obj_get_child(home_screen, WEATHER_ICON),\
                                                                              weather_icon_list[weather_idx]);

static lv_obj_t* circle_array[3];
static int current_page_idx = 0;
static int x_pos[3] = {CIRCLE_X, 0, CIRCLE_GAP};
static int circle_array_layout[3] = {0, 1, 2};



static void shift_circle_array(int idx)
{
    int partner;
    if (circle_array_layout[0] == idx) return;

    if (circle_array_layout[1] == idx)
    {
        partner = 1;
    }
    else  if (circle_array_layout[2] == idx)
    {
        partner = 2;
    }
    else{
        return;
    }

    circle_array_layout[partner] = circle_array_layout[0] ;
    circle_array_layout[0] = idx;
    printf("%d   %d    %d\n", circle_array_layout[0], circle_array_layout[1], circle_array_layout[2]);
}

static void show_indicator_for_new_page(int idx)
{
        shift_circle_array(idx);
        for (int i = 0; i <3; i++)
        {
            lv_obj_set_pos( circle_array[i], x_pos[circle_array_layout[i]], CIRCLE_Y);
        }
}

static void refresh_circle_array(PageDir dir)
{
	
	if ((dir == NEXT) && (current_page_idx < 2))
	{
		current_page_idx = current_page_idx + 1;
	}
	else if ((dir == PREVIOUS) && (current_page_idx > 0))
	{
		current_page_idx = current_page_idx - 1;
	}
	show_indicator_for_new_page(current_page_idx);
	
    
}
const lv_img_dsc_t *icon_list[]  = {
    &sunny,
    &cloudy,
    &rainy,
};

typedef struct{
    lv_img_dsc_t * icon;
    char name[8];
    char val[8];

} HealthInfoUnit;

HealthInfoUnit  health_info_list[3] = {
        {&bpm_red, "HR", "73 BPM"},
        {&step,        "Steps", "7056"},
        {&sleeping, "Sleep", "9h 24m"},

};


static void load_health_info(uint8_t idx)
{
    lv_img_set_src(icon_health_data,  health_info_list[idx].icon);
    lv_label_set_text(label_health_data, health_info_list[idx].name);
    lv_label_set_text(label_health_data_val, health_info_list[idx].val);
}

 static void add_commas(char *str, size_t max_len) {
    int len = strlen(str);
    int comma_pos = len - 3; // Insert comma every 3 digits from the right

    while (comma_pos > 0) {
        if ((size_t)(len + 2) > max_len) {
            break; // Target buffer too small, stop adding commas
        }
        memmove(str + comma_pos + 1, str + comma_pos, len - comma_pos + 1);
        str[comma_pos] = ',';
        len++;
        comma_pos -= 3;
    }
}

void refresh_step_home_scr(uint32_t val)
{

	snprintf(health_info_list[1].val, sizeof(health_info_list[1].val), "%d", val);
    add_commas(health_info_list[1].val, sizeof(health_info_list[1].val));
    
    if (current_page_idx == 1) load_health_info(1);
	
}

void switch_to_next_health_info(void)
{

	refresh_circle_array(NEXT);
	load_health_info(current_page_idx);
	
}

void switch_to_previous_health_info(void)
{

	refresh_circle_array(PREVIOUS);
	load_health_info(current_page_idx);
	
}

static void create_circle_array(lv_obj_t* scr, int idx)
{
   for (int i = 0; i <3; i++)
   {
          //3 circles
        lv_obj_t * circle = lv_obj_create(scr);
        if (i == idx)
        {
            lv_obj_set_size(circle, 18, 18);                    // 直径10（半径5）
            lv_obj_set_style_radius(circle, 9, 0);              // 圆角=半径，形成正圆
            lv_obj_set_style_bg_color(circle, lv_color_hex(0xffffff), 0);  //
            /* 新增：关键修复 */
            lv_obj_set_style_pad_all(circle, 0, 0);           // 移除所有内边距
            lv_obj_clear_flag(circle, LV_OBJ_FLAG_SCROLLABLE); // 禁用滚动条


        }
        else
        {
            lv_obj_set_size(circle, 10, 10);                    // 直径10（半径5）
            lv_obj_set_style_radius(circle, 5, 0);              // 圆角=半径，形成正圆
            lv_obj_set_style_bg_color(circle, lv_color_hex(0x808080), 0);  // 灰色填充
        }

        lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);   // 不透明
        lv_obj_set_style_border_width(circle, 0, 0);
        lv_obj_align(circle, LV_ALIGN_CENTER, CIRCLE_X + CIRCLE_GAP * i, CIRCLE_Y);
      //  lv_obj_set_pos(circle, CIRCLE_X + i * CIRCLE_GAP, CIRCLE_Y);


         circle_array[i] = circle;
   }


}



// home_screen
void create_screen_home(void) {

    home_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_HOME] = home_screen;
  
    lv_obj_set_style_bg_color(home_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(home_screen, LV_OPA_COVER, LV_PART_MAIN);


	//battery level(%)
	bat_v_label = lv_label_create(home_screen); //2

    lv_obj_set_style_text_font(bat_v_label,  &lv_font_montserrat_24, 0);
    lv_label_set_text(bat_v_label, ""); //
    lv_obj_set_style_text_color(bat_v_label, lv_color_white(), 0);
    lv_obj_align(bat_v_label, LV_ALIGN_CENTER, 120, -220);
    lv_obj_add_flag(bat_v_label, LV_OBJ_FLAG_HIDDEN);
    

    //battery SOC (State of Charge)
    bat_soc_label = lv_label_create(home_screen); // New label for battery percentage

    lv_obj_set_style_text_font(bat_soc_label, &lv_font_montserrat_24, 0);
    lv_label_set_text(bat_soc_label, ""); // Will be updated by timer
    lv_obj_set_style_text_color(bat_soc_label, lv_color_white(), 0);
    lv_obj_align(bat_soc_label, LV_ALIGN_CENTER, 40, -220); // Positioned next to voltage label
	lv_obj_add_flag(bat_soc_label, LV_OBJ_FLAG_HIDDEN);

    // Weather Icon and Temperature
    lv_obj_t *weather_icon = lv_img_create(home_screen); //1

     // Weather Icon
   // SET_WEATHER_ICON(weather_cnt)
    lv_img_set_src(weather_icon, &umbrella); // Set the image source
    lv_obj_align(weather_icon, LV_ALIGN_CENTER,  -140, -160);

    //Temperature
    lv_obj_t * temp_label = lv_label_create(home_screen); //2
    
     lv_obj_set_style_text_font(temp_label,  &lv_font_montserrat_bold_42, 0);
    lv_label_set_text(temp_label, "82 \u00B0F"); //" 82 ° F"
    lv_obj_set_style_text_color(temp_label, lv_color_white(), 0);
    lv_obj_align(temp_label, LV_ALIGN_CENTER, -40, -180);

#if 1
    //Wi-Fi Icon
    wifi_img = lv_img_create(home_screen);  //3
    lv_img_set_src(wifi_img, &wifi_green);     // image source
    lv_img_set_zoom(wifi_img, 180);
    
    lv_obj_align(wifi_img, LV_ALIGN_CENTER,  -100, -230);
	lv_obj_add_flag(wifi_img, LV_OBJ_FLAG_HIDDEN);

    //BLE Icon
    lv_obj_t *ble_img = lv_img_create(home_screen);  //3
    lv_img_set_src(ble_img, &ble_sta);     // image source
    lv_img_set_zoom(ble_img, 180);
    lv_obj_align(ble_img, LV_ALIGN_CENTER,  -40, -230);
	lv_obj_add_flag(ble_img, LV_OBJ_FLAG_HIDDEN);

   // lightning Icon
    charging_img = lv_img_create(home_screen);  //3
    lv_img_set_src(charging_img, &lightning);     // image source
    lv_img_set_zoom(charging_img, 500);
    lv_obj_align(charging_img, LV_ALIGN_CENTER,  20, -230);
	lv_obj_add_flag(charging_img, LV_OBJ_FLAG_HIDDEN);

   // Low battery Icon
    lo_bat_img = lv_img_create(home_screen);  //3
    lv_img_set_src(lo_bat_img, &low_batt);     // image source
    lv_obj_align(lo_bat_img, LV_ALIGN_CENTER,  120, -180);
	lv_obj_add_flag(lo_bat_img, LV_OBJ_FLAG_HIDDEN);

     // 创建血氧标签（第一行）
    spo2_label = lv_label_create(home_screen);  //4
    lv_obj_set_style_text_font(spo2_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(spo2_label,  lv_palette_main(LV_PALETTE_BLUE), 0); //lv_color_hex(0xffffff), 0);
    lv_label_set_text(spo2_label, "SpO2: 99%");
    lv_obj_align(spo2_label, LV_ALIGN_CENTER, 0, -120);
    lv_obj_add_flag(spo2_label, LV_OBJ_FLAG_HIDDEN);

    // 创建心率标签（第二行）
    bpm_label = lv_label_create(home_screen);//5
    lv_obj_set_style_text_font(bpm_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(bpm_label, lv_palette_main(LV_PALETTE_GREEN), 0); //lv_color_hex(0xffffff), 0);
    lv_label_set_text(bpm_label, "Heart Rate: 72 BPM");
    lv_obj_align(bpm_label, LV_ALIGN_CENTER, 0, -90);
	lv_obj_add_flag(bpm_label, LV_OBJ_FLAG_HIDDEN);

#endif

    // 3. Time Label
    label_time = lv_label_create(home_screen);//6
    //lv_obj_set_style_text_font(label_time, &ui_font_Number_big, 0); // 使用大字体
    lv_obj_set_style_text_font(label_time, &lv_font_montserrat_extrabold92, 0); // 使用大字体
    lv_obj_set_style_text_color(label_time, lv_color_white(), 0);
    //lv_obj_align(label_time, LV_ALIGN_CENTER, -30, -10); // 向上偏移30像素
    lv_obj_set_pos(label_time, 30, 166);
    lv_label_set_text(label_time, "12:00");
    
    
    
    label_am_pm = lv_label_create(home_screen);//6
    lv_obj_set_style_text_font(label_am_pm, &lv_font_montserrat_bold_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_am_pm, lv_color_white(), 0);
    //lv_obj_align(label_am_pm, LV_ALIGN_CENTER, 165, -40); // 向上偏移30像素
    lv_obj_set_pos(label_am_pm, 310, 202);
    lv_label_set_text(label_am_pm, "PM");    
     
     //
    label_day = lv_label_create(home_screen);//7
    lv_obj_set_style_text_font(label_day, &lv_font_montserrat_bold_42, 0); // 小字体
    lv_obj_set_style_text_color(label_day, lv_color_hex(0xFFFFFF), 0); // 灰色
    lv_obj_align(label_day, LV_ALIGN_CENTER, -125, 30); // 底部居中，上边距20
    lv_label_set_text(label_day, "Thu");

    // 4. 创建日期标签（底部，小字体）
    label_date = lv_label_create(home_screen);//7
    lv_obj_set_style_text_font(label_date, &lv_font_montserrat_medium_42, 0); // 小字体
    lv_obj_set_style_text_color(label_date, lv_color_hex(0xC6C6CC), 0); // 灰色
    lv_obj_align(label_date, LV_ALIGN_CENTER, 55, 30); 
    lv_label_set_text(label_date, "Dec 16, '25");
  
 
   // Icon health data
    icon_health_data = lv_img_create(home_screen); //1
   // lv_img_set_src(icon_health_data,  &bpm_red);
    lv_obj_set_pos(icon_health_data, ICON_HEALTH_DATA_X, ICON_HEALTH_DATA_Y);




    //Text
    label_health_data= lv_label_create(home_screen); //2
    lv_obj_set_style_text_font(label_health_data,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label_health_data, LV_TEXT_ALIGN_LEFT, 0);

  //  lv_label_set_text(label_health_data, "HR");

    lv_obj_set_style_text_color(label_health_data, lv_color_white(), 0);
    lv_obj_set_pos(label_health_data, LABEL_HEALTH_DATA_X, LABEL_HEALTH_DATA_Y);

   //
    label_health_data_val= lv_label_create(home_screen); //2
    lv_obj_set_style_text_font(label_health_data_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_health_data_val, LV_TEXT_ALIGN_LEFT, 0);


    lv_obj_set_style_text_color(label_health_data_val, lv_color_hex(0xC6C6CC), 0); // 灰色
    lv_obj_set_pos(label_health_data_val, LABEL_HEALTH_DATA_VAL_X, LABEL_HEALTH_DATA_VAL_Y);

    load_health_info(0);
    create_circle_array(home_screen, 0);
    
    lv_obj_add_event_cb(home_screen, ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);



    //Bind SCREEN_CLICK to this_screen
    set_btn_id(home_screen, SCREEN_CLICK);

    //Add click even for the whole screen
    //lv_obj_add_event_cb(home_screen,  HandleScreenClick, LV_EVENT_CLICKED, NULL);

	//Add long-press even for the whole screen brz 2025-11-20
	register_as_sos_trigger(home_screen, false);
	
	//register_as_sos_trigger(EXTERNAL_PHY_BUTTON_2, true);


	//Create an 1s timer
    if (update_time_timer_ms != NULL) {
        lv_timer_del(update_time_timer_ms);
    }
    update_time_timer_ms = lv_timer_create(update_time_event_home_screen_cb, 1000, NULL);


    //lv_obj_add_event_cb(home_screen,  HandleScreenLongPress, LV_EVENT_LONG_PRESSED, NULL);

	//lv_obj_add_event_cb(home_screen,  HandleScreenLongPressRelease, LV_EVENT_RELEASED, NULL);


    //////////
   // start_auto_dial_prepare();
    /* auto_dial_timer = lv_timer_create(auto_dial_count_down_cb, 1000, NULL);
     lv_timer_pause(auto_dial_timer);
*/

}


int real_year = 2000;
int real_month = 1;
int real_day = 1;


int year;
int month;
int day;
int hour;
int minute;
int idx = 0;

lv_obj_t *year_label;
lv_obj_t *month_label;
lv_obj_t *day_label;
lv_obj_t *hour_label;
lv_obj_t *minute_label;

bool validRTC(void)
{
	
	return (month > 0) && (month <= 12) && (day > 0) && (day <=31) && (hour < 24) && (minute<60);
}

void set_RTC(void)
{
	if (validRTC())
	{
		
		cy_stc_rtc_config_t RTC_set_data =
		{
		    .sec = 0U,
		    .min = 0,
		    .hour = 11,
		    .amPm = CY_RTC_AM,
		    .hrFormat = CY_RTC_24_HOURS,
		    .dayOfWeek = CY_RTC_MONDAY,
		    .date = 1,
		    .month = 4,
		    .year = 24,
		};
		
		RTC_set_data.min = minute;
		RTC_set_data.hour = hour;
		Cy_RTC_SetDateAndTime(&RTC_set_data);
		
		//to be replaced later
		real_year = year;
		real_month = month;
		real_day = day;
	}
	//Cy_RTC_SetDateAndTimeDirect(0, 1, 14, 1, 4, 24);
}





void rtc_val_init(void)
{
    year =2000;
    month = 0;
    day = 0;
    hour = 0;
    minute = 0;
    idx = 0;

}
static void set_rtc_element(int val, int i)
{
    int k;
    char tmp[20];
    if (i % 2 == 0)
    {
        k = 10;
    }
    else
    {
        k = 1;
    }
    if (i < 2)
    {
        year += k * val;
        if (i % 2 == 0)
        {
			sprintf(tmp,  "%d*-", (int)(year / 10));
		}
        else
        {
			sprintf(tmp,  "%d-", year);
		}
        
        lv_label_set_text(year_label, tmp);
    }
    else  if (i < 4)
    {
        month += k * val;
        if (i % 2 == 0)
        {
			sprintf(tmp,  "%d*-", (int)(month / 10));
		}
        else
        {
			sprintf(tmp,  "%02d-", month);
		}
        lv_label_set_text(month_label, tmp);
    }
    else  if (i < 6)
    {
        day += k * val;
        if (i % 2 == 0)
        	sprintf(tmp,  "%d*    ", (int)(day / 10));
        else
 			sprintf(tmp,  "%02d    ", day);
        lv_label_set_text(day_label, tmp);
    }
    else  if (i < 8)
    {
        hour += k * val;
        if (i % 2 == 0)
        	sprintf(tmp,  "%d* : ", (int)(hour / 10));
        else
 			sprintf(tmp,  "%02d : ", hour);
        lv_label_set_text(hour_label, tmp);
    }
    else  if (i < 10)
    {
        minute += k * val;
        if (i % 2 == 0)
        	sprintf(tmp,  "%d*", (int)(minute / 10));
        else
 			sprintf(tmp,  "%02d", minute);
        lv_label_set_text(minute_label, tmp);
    }
}

static void clear_date_time(void)
{
	idx = 0;
	lv_label_set_text(year_label, "");
	lv_label_set_text(month_label, "");
	lv_label_set_text(day_label, "");
	lv_label_set_text(hour_label, "");
	lv_label_set_text(minute_label, "");
}

static void kb_event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target_obj(e);
    if(code == LV_EVENT_VALUE_CHANGED) {
        uint32_t id = lv_buttonmatrix_get_selected_button(obj);
        const char * txt = lv_buttonmatrix_get_button_text(obj, id);

        set_rtc_element((id + 1) % 10, idx);
         idx++;
        LV_UNUSED(txt);
        //printf("%s was pressed, id = %d\n", txt, id);
        if (id == 10)
        {
			set_RTC();
			clear_date_time();
            lv_disp_load_scr(home_screen);
            current_screen_id = SCREEN_HOME;
            
          //  printf("%d-%02d-%02d %2d:%02d\n", year, month, day, hour, minute);
        }
        else if (id == 11)
        {
			clear_date_time();
            lv_disp_load_scr(home_screen);
            current_screen_id = SCREEN_HOME;
            
           // printf("Breeze: Switched to screen %d\n", current_screen_id);
            //printf("%d-%02d-%02d %2d:%02d\n", year, month, day, hour, minute);
        }
    }
}



//#define SLIDE_MODE
#ifdef SLIDE_MODE
#define SLIDE_TASK_DELAY_MS      (1000U)
int scr_idx_for_show = 0;
screen_id_t slide_tab[4] = {

		SCREEN_3_2_1_A,
		SCREEN_IDLE_HOME,
		SCREEN_HOME,
	    SCREEN_SET_RTC, 

		
	};
	

void screen_slide_action(void)
{
	
	lv_scr_load(get_screen(slide_tab[scr_idx_for_show]));
	current_screen_id = slide_tab[scr_idx_for_show];
	
	printf("scr_idx_for_show = %d\n", scr_idx_for_show);
	
}
#endif

#if 0
#define USE_TEST_EVT_SIMULATION
 #ifdef USE_TEST_EVT_SIMULATION
 #define TEST_RESULT

typedef enum{
        TEST_START,
        TEST_DONE,
        TEST_FAIL

} TEST_INFO_ID_T;
 //#define TEST_END TEST_FAIL
//#define TEST_END TEST_DONE
 const char* info_list[3] = {
                                                "Test started",
                                                "Test done",
                                                "Test failed"

 };

 void show_test_info(TEST_INFO_ID_T info_id)
 {
    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, info_list[info_id]);
 }

  void one_shot_timer_gc_cb(lv_timer_t* timer)
 {
     printf("Grey card test done!\n");
     lv_timer_del(timer);
   //  show_test_info(TEST_END);
    show_test_info(TEST_FAIL);
 }
void one_shot_timer_ll_cb(lv_timer_t* timer)
 {
    // printf("Grey card test done!\n");
     lv_timer_del(timer);
     show_test_info(TEST_DONE);
 }
 #endif
 void start_grey_card_test(lv_event_t *e) {

    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, "Test grey card");
    
    //小虎：此处调用“启动灰卡测试”API， 结果存入data_buff数组

 #ifdef USE_TEST_EVT_SIMULATION
    lv_timer_t * timer = lv_timer_create(one_shot_timer_gc_cb, 2000, NULL);
#endif
 }

  void start_leakage_test(lv_event_t *e) {

    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, "Test leakage");
    //小虎：此处调用“启动漏光测试”API， 结果存入data_buff2数组
    
 #ifdef USE_TEST_EVT_SIMULATION
    lv_timer_t * timer = lv_timer_create(one_shot_timer_ll_cb, 2000, NULL);
#endif
 }
 
 /*******************************************************************************
 * @brief 点击 Test Result 按钮，跳转到测试结果页面
 * @details 从 SRAM 读取工厂测试结果，更新 UI，然后跳转到灰卡结果页
 ******************************************************************************/
void show_test_result_page(lv_event_t *e)
{
    (void)e;
    
//     printf("[UI_FACTORY] show_test_result_page entered\r\n");
    
    /* 从 SRAM 读取并更新灰卡/漏光 UI */
//     printf("[UI_FACTORY] calling update_grey_card\r\n");
    factory_test_update_grey_card_ui();
//     printf("[UI_FACTORY] update_grey_card done\r\n");
    
//     printf("[UI_FACTORY] calling update_leakage\r\n");
    factory_test_update_leakage_ui();
//     printf("[UI_FACTORY] update_leakage done\r\n");
    
    /* 跳转到灰卡结果页面（可左右滑动切换到漏光页面） */
//     printf("[UI_FACTORY] goto_screen SCREEN_GREY_CARD_DATA_SCROLL\r\n");
    goto_screen(SCREEN_GREY_CARD_DATA_SCROLL);
//     printf("[UI_FACTORY] goto_screen done\r\n");
}

 void clean_screen_test_entrance(void)
 {
    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, "Test Entrance");
 }




void create_screen_test_entrance(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_TEST_ENTRANCE] = this_screen;
    lv_obj_t * screen_test_entrance = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Title
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Test Entrance");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -230);

    //Buttons
    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);

    // Button Size
    lv_obj_set_size(btn0, 320, 80); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -160);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Factory Reset");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_center(btn_txt0);


    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);


    // Button Size
    lv_obj_set_size(btn1, 320, 80); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, -60);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "Grey Card");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);


    lv_obj_set_size(btn2, 320, 80); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 40);

    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "Light Leakage");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);


    // Add button 3
    // Create a button
    lv_obj_t *btn3 = lv_btn_create(this_screen);

    //
    lv_obj_set_size(btn3, 320, 80); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn3, LV_ALIGN_CENTER, 0, 140);

    lv_obj_t * btn_txt3 = lv_label_create(btn3);
    lv_label_set_text(btn_txt3, "Test Result");
    lv_obj_set_style_text_align(btn_txt3, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt3, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt3, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt3);

    // Add button 4 - Clear UID
    lv_obj_t *btn4 = lv_btn_create(this_screen);
    lv_obj_set_size(btn4, 320, 80);
    lv_obj_align(btn4, LV_ALIGN_CENTER, 0, 240);
    lv_obj_t * btn_txt4 = lv_label_create(btn4);
    lv_label_set_text(btn_txt4, "Clear UID");
    lv_obj_set_style_text_align(btn_txt4, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt4, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt4, &lv_font_montserrat_42, 0);
    lv_obj_center(btn_txt4);

   //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_2);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_3);

    //Bind SCREEN_TYPE4_BUTTON_3 to btn3
    set_btn_id(btn3, SCREEN_BUTTON_4);

    //Bind Clear UID button
    set_btn_id(btn4, SCREEN_BUTTON_0);

    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, start_grey_card_test, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, start_leakage_test, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn3
    lv_obj_add_event_cb(btn3, show_test_result_page, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn4 (Clear UID)
    lv_obj_add_event_cb(btn4, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}



#define NBR_OF_LINES_GREY_CARD    19
#define NBR_OF_LINES_LEAKAGE      14

//小虎：灰卡测试结果存在以下数组
//Grey card test result should be put here
float data_buff[NBR_OF_LINES_GREY_CARD][2] = {
                                             {1.76, 15.1},
                                            {1.89, 15.2},
                                            {1.85, 15.2},
                                            {1.89, 15.1},
                                            {1.83, 15.2},
                                            {1.81, 15.1},
                                            {1.84, 15.1},
                                            {1.86, 15.2},
                                            {1.9, 15.2},
                                            {1.83, 15.2},
                                            {1.84, 15.1},
                                            {1.87, 15.1},
                                            {1.87, 15.2},
                                            {1.86, 15.2},
                                            {1.82, 15.1},
                                            {1.83, 15.1},
                                            {1.86, 15.1},
                                            {1.83, 15.1},
                                            {1.82, 15.1},

};

//小虎：漏光测试结果存在以下数组
//light leakage test result should be put here
float data_buff2[NBR_OF_LINES_LEAKAGE][2] = {
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f},
};

lv_obj_t* grey_card_data_labels[NBR_OF_LINES_GREY_CARD][2];
lv_obj_t* light_leakage_data_labels[NBR_OF_LINES_LEAKAGE][2];

lv_obj_t* parent_gc;
lv_obj_t* parent_ll;
/*******************************************************************************
 * 工厂测试结果标签名定义
 ******************************************************************************/
static const char* grey_card_label_names[NBR_OF_LINES_GREY_CARD] = {
    "CH_T", "CHA1", "CHA2", "CHB1", "CHB2", "CHC1", "CHC2",
    "SA", "CHD1", "CHD2", "CHE1", "CHE2", "CHF1", "CHF2",
    "SB", "Time", "Date", "Rsv", "Rsv"
};

static const char* leakage_label_names[NBR_OF_LINES_LEAKAGE] = {
    "CH_T", "CHA1", "CHA2", "CHB1", "CHB2", "CHC1", "CHC2",
    "CHD1", "CHD2", "CHE1", "CHE2", "CHF1", "CHF2", "Overall"
};

/*******************************************************************************
 * 从 SRAM 读取工厂测试结果并更新灰卡显示
 ******************************************************************************/
void factory_test_update_grey_card_ui(void)
{
    /* 确保从 SRAM 读取到 CM33-NS 写入的最新数据 */
    __DSB();
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
//     printf("[UI_FACTORY] update_grey_card: ptr=%p, completed=%d\r\n",
//            (void*)sram, sram->grey_card_completed);
    
    /* 有效性检查：completed 只能是 0 或 1，否则是脏数据 */
    if (sram->grey_card_completed != 0 && sram->grey_card_completed != 1) {
//         printf("[UI_FACTORY] grey_card dirty data (%d), clear and skip\r\n",
//                sram->grey_card_completed);
        sram->grey_card_completed = 0;
        return;
    }
    
    if (sram->grey_card_completed == 0) {
//         printf("[UI_FACTORY] grey_card not completed, skip\r\n");
        return;  /* 灰卡测试未完成，不更新 */
    }
    
    char buf_right[48];
    
    for (int i = 0; i < NBR_OF_LINES_GREY_CARD; i++) {
        bool is_fail = FACTORY_TEST_IS_ROW_FAIL(sram->grey_card_row_result, i);
        lv_color_t color = is_fail ? lv_color_hex(0xFF0000) : lv_color_hex(0x00FF00);
        
        /* 左列标签名 */
        lv_label_set_text(grey_card_data_labels[i][0], grey_card_label_names[i]);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], color, 0);
        
        /* 右列：结果 + 换行 + 数值（只显示差值，避免过宽导致换行） */
        if (i == 7 || i == 14) {
            /* SideA/SideB 结果行 */
            sprintf(buf_right, "%s\n%s", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0] > 0.5f ? "PASS" : "FAIL");
        } else if (i == 15) {
            sprintf(buf_right, "%s\n%02.0f:%02.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0], sram->grey_card_data[i][1]);
        } else if (i == 16) {
            sprintf(buf_right, "%s\n%02.0f/%02.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0], sram->grey_card_data[i][1]);
        } else {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0]);
        }
        lv_label_set_text(grey_card_data_labels[i][1], buf_right);
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], color, 0);
    }
}

void ui_update_grey_card_data_labels(void)
{
    factory_test_update_grey_card_ui();
}

/*******************************************************************************
 * 从 SRAM 读取工厂测试结果并更新漏光显示
 ******************************************************************************/
void factory_test_update_leakage_ui(void)
{
    /* 确保从 SRAM 读取到 CM33-NS 写入的最新数据 */
    __DSB();
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
//     printf("[UI_FACTORY] update_leakage: ptr=%p, completed=%d\r\n",
//            (void*)sram, sram->leakage_completed);
    
    /* 有效性检查：completed 只能是 0 或 1，否则是脏数据 */
    if (sram->leakage_completed != 0 && sram->leakage_completed != 1) {
//         printf("[UI_FACTORY] leakage dirty data (%d), clear and skip\r\n",
//                sram->leakage_completed);
        sram->leakage_completed = 0;
        return;
    }
    
    if (sram->leakage_completed == 0) {
//         printf("[UI_FACTORY] leakage not completed, skip\r\n");
        return;  /* 漏光测试未完成，不更新 */
    }
    
    char buf_right[48];
    
    for (int i = 0; i < NBR_OF_LINES_LEAKAGE; i++) {
//         printf("[UI_FACTORY] leak row%d start\r\n", i);
        
        bool is_fail = FACTORY_TEST_IS_ROW_FAIL(sram->leakage_row_result, i);
        lv_color_t color = is_fail ? lv_color_hex(0xFF0000) : lv_color_hex(0x00FF00);
        
        /* 左列标签名 */
//         printf("[UI_FACTORY] leak row%d left txt=%s\r\n", i, leakage_label_names[i]);
        lv_label_set_text(light_leakage_data_labels[i][0], leakage_label_names[i]);
//         printf("[UI_FACTORY] leak row%d left color\r\n", i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][0], color, 0);
        
        /* 右列：结果 + 换行 + 数值（只显示差值，避免过宽导致换行） */
//         printf("[UI_FACTORY] leak row%d sprintf data0=%.0f\r\n", i, sram->leakage_data[i][0]);
        if (i == LEAKAGE_ROW_TOUCH) {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0]);
        } else if (i == LEAKAGE_ROW_OVERALL) {
            /* Overall 行：显示 PASS/FAIL，不显示数值 */
            sprintf(buf_right, "%s\n%s", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0] > 0.5f ? "PASS" : "FAIL");
        } else {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0]);
        }
//         printf("[UI_FACTORY] leak row%d right txt=%s\r\n", i, buf_right);
        lv_label_set_text(light_leakage_data_labels[i][1], buf_right);
//         printf("[UI_FACTORY] leak row%d right color\r\n", i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][1], color, 0);
        
//         printf("[UI_FACTORY] leak row%d done\r\n", i);
    }
//     printf("[UI_FACTORY] update_leakage all done\r\n");
}

void ui_update_leakage_data_labels(void)
{
    factory_test_update_leakage_ui();
}

void create_grey_card_data_labels(lv_obj_t *parent)
{
    char buf[NBR_OF_LINES_GREY_CARD];
    //Create labels
    for (int i = 0; i < NBR_OF_LINES_GREY_CARD; i++) {
        grey_card_data_labels[i][0] = lv_label_create(parent);

        sprintf(buf,  "%0.2f", 0.0);
        lv_label_set_text_fmt(grey_card_data_labels[i][0], buf, i);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][0], &lv_font_montserrat_36, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][0], 10, 0);

        grey_card_data_labels[i][1] = lv_label_create(parent);

        sprintf(buf,  "%0.2f", 0.0);
        lv_label_set_text_fmt(grey_card_data_labels[i][1], buf, i);
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][1], &lv_font_montserrat_36, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][1], 10, 0);
    }
 }
 
void create_light_leakage_data_labels(lv_obj_t *parent)
{
    char buf[NBR_OF_LINES_LEAKAGE];

    for (int i = 0; i < NBR_OF_LINES_LEAKAGE; i++) {
        light_leakage_data_labels[i][0] = lv_label_create(parent);
        sprintf(buf,  "%0.2f", data_buff2[i][0]);
        lv_label_set_text_fmt(light_leakage_data_labels[i][0], buf, i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(light_leakage_data_labels[i][0], &lv_font_montserrat_36, 0);
        lv_obj_set_style_pad_all(light_leakage_data_labels[i][0], 10, 0);

        light_leakage_data_labels[i][1] = lv_label_create(parent);
        sprintf(buf,  "%0.1f", data_buff2[i][1]);
        lv_label_set_text_fmt(light_leakage_data_labels[i][1], buf, i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(light_leakage_data_labels[i][1], &lv_font_montserrat_36, 0);
        lv_obj_set_style_pad_all(light_leakage_data_labels[i][1], 10, 0);
    }
	//lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
 }

void create_screen_grey_card_data_scroll(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_GREY_CARD_DATA_SCROLL] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


      //Headers
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Grey Card Test");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 380);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    lv_obj_t *current_parent = lv_obj_create(container);
    parent_gc = current_parent;
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent,  LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

    // 设置行间距（垂直方向）
    lv_obj_set_style_pad_row(current_parent, 5, 0);

    // 设置列间距（水平方向）
    lv_obj_set_style_pad_column(current_parent, 100, 0);

    // 初始化并创建标签
    create_grey_card_data_labels(current_parent);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
        
}


void create_screen_light_leakage_data_scroll(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_LIGHT_LEAKAGE_DATA_SCROLL] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      //Headers
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Light Leakage Test");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    // Create a scrollable container
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 380);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // Create a vertical layout (for automatically arranging paragraphs)
    lv_obj_t *current_parent = lv_obj_create(container);
    parent_ll = current_parent;
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent,  LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

    // Set line spacing (vertically)
    lv_obj_set_style_pad_row(current_parent, 5, 0);

    // Set column spacing (horizontally)
    lv_obj_set_style_pad_column(current_parent, 100, 0);


    //Initialize data lables
    create_light_leakage_data_labels(current_parent);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

/*
static void wifi_factory_reset_cb(lv_timer_t* timer)
{
	//wifi_factory_reset_clear_wifi_data();
	lv_timer_del(timer);
	
}

*/
void factory_reset(void)
{
    if (screens[SCREEN_FACTORY_RESET] == NULL) return;
    lv_obj_t* msg = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 0);
    if (msg == NULL) return;
    lv_obj_t* btn1 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 1);
    if (btn1 == NULL) return;
    lv_obj_t* btn2 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 2);
    if (btn2 == NULL) return;
    //Put factory reset function here
    //factory_reset_cb();
    lv_label_set_text(msg, "Factory reset done!");
    lv_obj_set_pos(msg, 0, 0);
    lv_obj_add_flag(btn1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(btn2, LV_OBJ_FLAG_HIDDEN);
    factory_rest = true;
    
   // lv_timer_t* timer = lv_timer_create(wifi_factory_reset_cb, 50, NULL);
    //lv_timer_set_repeat_count(timer, 1);
    
   // 
}

static void clear_uid_timer_cb(lv_timer_t* timer)
{
    hia_interface_clear_uid();  //清空UID
    printf("[CLEAR UID]: uid has been cleared, rebooting...\n");
    lv_timer_del(timer);
    NVIC_SystemReset();
}
void clear_uid_action(void)
{
    lv_timer_t* timer = lv_timer_create(clear_uid_timer_cb, 500, NULL);
    lv_timer_set_repeat_count(timer, 1);
}

void escape_factory_reset_screen(void)
{
    if (screens[SCREEN_FACTORY_RESET] == NULL) return;
    lv_obj_t* msg = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 0);
    if (msg == NULL) return;
    lv_obj_t* btn1 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 1);
    if (btn1 == NULL) return;
    lv_obj_t* btn2 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 2);
    if (btn2 == NULL) return;
    lv_label_set_text(msg, "Are you sure?");
    lv_obj_set_pos(msg, 0, -200);
    lv_obj_clear_flag(btn1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(btn2, LV_OBJ_FLAG_HIDDEN);
    
    clean_screen_test_entrance();
}




void create_screen_factory_reset(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_FACTORY_RESET] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

  //Title
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Are you sure?");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    //Button

    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);


    // Button Size
    lv_obj_set_size(btn0, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -60);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Yes");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt0);


    //Button

    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);

    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);

    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 120);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "No");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);


    //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_2);

    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);

}
#endif

#define USE_TEST_EVT_SIMULATION
 #ifdef USE_TEST_EVT_SIMULATION
 #define TEST_RESULT

typedef enum{
        TEST_START,
        TEST_PASS,
        TEST_FAIL

} TEST_INFO_ID_T;
 const char* info_list[3] = {
                                                "Test started",
                                                "Test Pass",
                                                "Test failed"

 };

 void show_test_info(TEST_INFO_ID_T info_id)
 {
    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, info_list[info_id]);
 }

void one_shot_timer_gc_cb(lv_timer_t* timer)
{
    lv_timer_del(timer);
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
    bool pass = (sram->grey_card_overall_result == 0);  /* 0=PASS */
//     printf("Grey card test done! result=%s\n", pass ? "PASS" : "FAIL");
    show_test_info(pass ? TEST_PASS : TEST_FAIL);
}
void one_shot_timer_ll_cb(lv_timer_t* timer)
{
    lv_timer_del(timer);
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
    bool pass = (sram->leakage_overall_result == 0);  /* 0=PASS */
//     printf("Light leak test done! result=%s\n", pass ? "PASS" : "FAIL");
    show_test_info(pass ? TEST_PASS : TEST_FAIL);
}
 #endif
 void start_grey_card_test(lv_event_t *e) {

    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, "Test grey card");
    
    /* 通过 IPC 通知 CM33NS 执行灰卡测试 */
    core_data_exchange_cm55_send_factory_test(FACTORY_TEST_CMD_GREY_CARD);

 #ifdef USE_TEST_EVT_SIMULATION
    lv_timer_t * timer = lv_timer_create(one_shot_timer_gc_cb, 2000, NULL);
#endif
 }

  void start_leakage_test(lv_event_t *e) {

    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, "Test leakage");
    
    /* 通过 IPC 通知 CM33NS 执行漏光测试 */
    core_data_exchange_cm55_send_factory_test(FACTORY_TEST_CMD_LEAKAGE);
    
 #ifdef USE_TEST_EVT_SIMULATION
    lv_timer_t * timer = lv_timer_create(one_shot_timer_ll_cb, 2000, NULL);
#endif
 }

/*******************************************************************************
 * @brief 点击 Test Result 按钮，跳转到测试结果页面
 * @details 从 SRAM 读取工厂测试结果，更新 UI，然后跳转到灰卡结果页
 ******************************************************************************/
void show_test_result_page(lv_event_t *e)
{
    (void)e;
    
//     printf("[UI_FACTORY] show_test_result_page entered\r\n");
    
    /* 从 SRAM 读取并更新灰卡/漏光 UI */
//     printf("[UI_FACTORY] calling update_grey_card\r\n");
    factory_test_update_grey_card_ui();
//     printf("[UI_FACTORY] update_grey_card done\r\n");
    
//     printf("[UI_FACTORY] calling update_leakage\r\n");
    factory_test_update_leakage_ui();
//     printf("[UI_FACTORY] update_leakage done\r\n");
    
    /* 跳转到灰卡结果页面（可左右滑动切换到漏光页面） */
//     printf("[UI_FACTORY] goto_screen SCREEN_GREY_CARD_DATA_SCROLL\r\n");
    goto_screen(SCREEN_GREY_CARD_DATA_SCROLL);
//     printf("[UI_FACTORY] goto_screen done\r\n");
}

 void clean_screen_test_entrance(void)
 {
    if (screens[SCREEN_TEST_ENTRANCE] == NULL) return;
    lv_obj_t* title = lv_obj_get_child(screens[SCREEN_TEST_ENTRANCE] , 0);
    if (title == NULL) return;
    lv_label_set_text(title, "Test Entrance");
 }



void create_screen_test_entrance(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_TEST_ENTRANCE] = this_screen;
    lv_obj_t * screen_test_entrance = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Title
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Test Entrance");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -230);

    //Buttons
    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);

    // Button Size
    lv_obj_set_size(btn0, 320, 80); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -160);

    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Factory Reset");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_center(btn_txt0);


    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);


    // Button Size
    lv_obj_set_size(btn1, 320, 80); // 根据实际图片尺寸调整

    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, -60);

    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "Grey Card");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);

    // Add button 2


    // Create a button
    lv_obj_t *btn2 = lv_btn_create(this_screen);


    lv_obj_set_size(btn2, 320, 80); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn2, LV_ALIGN_CENTER, 0, 40);

    lv_obj_t * btn_txt2 = lv_label_create(btn2);
    lv_label_set_text(btn_txt2, "Light Leakage");
    lv_obj_set_style_text_align(btn_txt2, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt2, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt2, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt2);


    // Add button 3
    // Create a button
    lv_obj_t *btn3 = lv_btn_create(this_screen);

    //
    lv_obj_set_size(btn3, 320, 80); // 根据实际图片尺寸调整

    //Alignment
    lv_obj_align(btn3, LV_ALIGN_CENTER, 0, 140);

    lv_obj_t * btn_txt3 = lv_label_create(btn3);
    lv_label_set_text(btn_txt3, "Test Result");
    lv_obj_set_style_text_align(btn_txt3, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt3, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt3, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt3);

    // Add button 4 - Clear UID
    lv_obj_t *btn4 = lv_btn_create(this_screen);
    lv_obj_set_size(btn4, 320, 80);
    lv_obj_align(btn4, LV_ALIGN_CENTER, 0, 240);
    lv_obj_t * btn_txt4 = lv_label_create(btn4);
    lv_label_set_text(btn_txt4, "Clear UID");
    lv_obj_set_style_text_align(btn_txt4, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt4, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt4, &lv_font_montserrat_42, 0);
    lv_obj_center(btn_txt4);

   //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_1);

    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_2);

    //Bind SCREEN_TYPE4_BUTTON_2 to btn2
    set_btn_id(btn2, SCREEN_BUTTON_3);

    //Bind SCREEN_TYPE4_BUTTON_3 to btn3
    set_btn_id(btn3, SCREEN_BUTTON_4);

    //Bind Clear UID button
    set_btn_id(btn4, SCREEN_BUTTON_0);

    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, start_grey_card_test, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn2
    lv_obj_add_event_cb(btn2, start_leakage_test, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn3
    lv_obj_add_event_cb(btn3, show_test_result_page, LV_EVENT_CLICKED, NULL);

    //Add a click event to btn4 (Clear UID)
    lv_obj_add_event_cb(btn4, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}




#define NBR_OF_LINES_GREY_CARD    19
#define NBR_OF_LINES_LEAKAGE      14

//小虎：灰卡测试结果存在以下数组
//Grey card test result should be put here
float data_buff[NBR_OF_LINES_GREY_CARD][2] = {
                                             {1.76, 15.1},
                                            {1.89, 15.2},
                                            {1.85, 15.2},
                                            {1.89, 15.1},
                                            {1.83, 15.2},
                                            {1.81, 15.1},
                                            {1.84, 15.1},
                                            {1.86, 15.2},
                                            {1.9, 15.2},
                                            {1.83, 15.2},
                                            {1.84, 15.1},
                                            {1.87, 15.1},
                                            {1.87, 15.2},
                                            {1.86, 15.2},
                                            {1.82, 15.1},
                                            {1.83, 15.1},
                                            {1.86, 15.1},
                                            {1.83, 15.1},
                                            {1.82, 15.1},

};

//小虎：漏光测试结果存在以下数组
//light leakage test result should be put here
float data_buff2[NBR_OF_LINES_LEAKAGE][2] = {
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f},
    {0.0f, 0.0f}, {0.0f, 0.0f},
};

lv_obj_t* grey_card_data_labels[NBR_OF_LINES_GREY_CARD][2];
lv_obj_t* light_leakage_data_labels[NBR_OF_LINES_LEAKAGE][2];

lv_obj_t* parent_gc;
lv_obj_t* parent_ll;
/*******************************************************************************
 * 工厂测试结果标签名定义
 ******************************************************************************/
static const char* grey_card_label_names[NBR_OF_LINES_GREY_CARD] = {
    "CH_T", "CHA1", "CHA2", "CHB1", "CHB2", "CHC1", "CHC2",
    "SA", "CHD1", "CHD2", "CHE1", "CHE2", "CHF1", "CHF2",
    "SB", "Time", "Date", "Rsv", "Rsv"
};

static const char* leakage_label_names[NBR_OF_LINES_LEAKAGE] = {
    "CH_T", "CHA1", "CHA2", "CHB1", "CHB2", "CHC1", "CHC2",
    "CHD1", "CHD2", "CHE1", "CHE2", "CHF1", "CHF2", "Overall"
};

/*******************************************************************************
 * 从 SRAM 读取工厂测试结果并更新灰卡显示
 ******************************************************************************/
void factory_test_update_grey_card_ui(void)
{
    /* 确保从 SRAM 读取到 CM33-NS 写入的最新数据 */
    __DSB();
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
//     printf("[UI_FACTORY] update_grey_card: ptr=%p, completed=%d\r\n",
//            (void*)sram, sram->grey_card_completed);
    
    /* 有效性检查：completed 只能是 0 或 1，否则是脏数据 */
    if (sram->grey_card_completed != 0 && sram->grey_card_completed != 1) {
//         printf("[UI_FACTORY] grey_card dirty data (%d), clear and skip\r\n",
//                sram->grey_card_completed);
        sram->grey_card_completed = 0;
        return;
    }
    
    if (sram->grey_card_completed == 0) {
//         printf("[UI_FACTORY] grey_card not completed, skip\r\n");
        return;  /* 灰卡测试未完成，不更新 */
    }
    
    char buf_right[48];
    
    for (int i = 0; i < NBR_OF_LINES_GREY_CARD; i++) {
        bool is_fail = FACTORY_TEST_IS_ROW_FAIL(sram->grey_card_row_result, i);
        lv_color_t color = is_fail ? lv_color_hex(0xFF0000) : lv_color_hex(0x00FF00);
        
        /* 左列标签名 */
        lv_label_set_text(grey_card_data_labels[i][0], grey_card_label_names[i]);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], color, 0);
        
        /* 右列：结果 + 换行 + 数值（只显示差值，避免过宽导致换行） */
        if (i == 7 || i == 14) {
            /* SideA/SideB 结果行 */
            sprintf(buf_right, "%s\n%s", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0] > 0.5f ? "PASS" : "FAIL");
        } else if (i == 15) {
            sprintf(buf_right, "%s\n%02.0f:%02.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0], sram->grey_card_data[i][1]);
        } else if (i == 16) {
            sprintf(buf_right, "%s\n%02.0f/%02.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0], sram->grey_card_data[i][1]);
        } else {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->grey_card_data[i][0]);
        }
        lv_label_set_text(grey_card_data_labels[i][1], buf_right);
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], color, 0);
    }
}

void ui_update_grey_card_data_labels(void)
{
    factory_test_update_grey_card_ui();
}

/*******************************************************************************
 * 从 SRAM 读取工厂测试结果并更新漏光显示
 ******************************************************************************/
void factory_test_update_leakage_ui(void)
{
    /* 确保从 SRAM 读取到 CM33-NS 写入的最新数据 */
    __DSB();
    
    factory_test_shared_result_t *sram = FACTORY_TEST_RESULT_PTR;
//     printf("[UI_FACTORY] update_leakage: ptr=%p, completed=%d\r\n",
//            (void*)sram, sram->leakage_completed);
    
    /* 有效性检查：completed 只能是 0 或 1，否则是脏数据 */
    if (sram->leakage_completed != 0 && sram->leakage_completed != 1) {
//         printf("[UI_FACTORY] leakage dirty data (%d), clear and skip\r\n",
//                sram->leakage_completed);
        sram->leakage_completed = 0;
        return;
    }
    
    if (sram->leakage_completed == 0) {
//         printf("[UI_FACTORY] leakage not completed, skip\r\n");
        return;  /* 漏光测试未完成，不更新 */
    }
    
    char buf_right[48];
    
    for (int i = 0; i < NBR_OF_LINES_LEAKAGE; i++) {
//         printf("[UI_FACTORY] leak row%d start\r\n", i);
        
        bool is_fail = FACTORY_TEST_IS_ROW_FAIL(sram->leakage_row_result, i);
        lv_color_t color = is_fail ? lv_color_hex(0xFF0000) : lv_color_hex(0x00FF00);
        
        /* 左列标签名 */
//         printf("[UI_FACTORY] leak row%d left txt=%s\r\n", i, leakage_label_names[i]);
        lv_label_set_text(light_leakage_data_labels[i][0], leakage_label_names[i]);
//         printf("[UI_FACTORY] leak row%d left color\r\n", i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][0], color, 0);
        
        /* 右列：结果 + 换行 + 数值（只显示差值，避免过宽导致换行） */
//         printf("[UI_FACTORY] leak row%d sprintf data0=%.0f\r\n", i, sram->leakage_data[i][0]);
        if (i == LEAKAGE_ROW_TOUCH) {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0]);
        } else if (i == LEAKAGE_ROW_OVERALL) {
            /* Overall 行：显示 PASS/FAIL，不显示数值 */
            sprintf(buf_right, "%s\n%s", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0] > 0.5f ? "PASS" : "FAIL");
        } else {
            sprintf(buf_right, "%s\n%.0f", is_fail ? "FAIL" : "PASS",
                    sram->leakage_data[i][0]);
        }
//         printf("[UI_FACTORY] leak row%d right txt=%s\r\n", i, buf_right);
        lv_label_set_text(light_leakage_data_labels[i][1], buf_right);
//         printf("[UI_FACTORY] leak row%d right color\r\n", i);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][1], color, 0);
        
//         printf("[UI_FACTORY] leak row%d done\r\n", i);
    }
//     printf("[UI_FACTORY] update_leakage all done\r\n");
}

void ui_update_leakage_data_labels(void)
{
    factory_test_update_leakage_ui();
}
 
#if 0
static void copy_grey_card_data_to_data_buff(void)
{
	//LT should write code to replace the following
	for (int i = 0; i < 19; i++)
	{
		data_buff[i][0] = 1.8 + 0.01 * i;
		data_buff[i][1] = 15.0  + 0.1 * i;
	}
	
	
}

void update_grey_card_data_labels(void)
{

    char buf[10];
    copy_grey_card_data_to_data_buff();
    // 添加标签
    for (int i = 0; i < 10; i++) {
        sprintf(buf,  "%0.2f", data_buff[i][0]);
        lv_label_set_text_fmt(grey_card_data_labels[i][0], buf, i);

        sprintf(buf,  "%0.1f", data_buff[i][1]);
        lv_label_set_text_fmt(grey_card_data_labels[i][1], buf, i);

    }
	//lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
 }




void create_grey_card_data_labels(lv_obj_t *parent)
{
    char buf[10];
    // 添加标签
    for (int i = 0; i < 10; i++) {
        grey_card_data_labels[i][0] = lv_label_create(parent);
        sprintf(buf,  "%0.2f", data_buff[i][0]);
        lv_label_set_text_fmt(grey_card_data_labels[i][0], buf, i);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][0], &lv_font_montserrat_36, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][0], 10, 0);

        grey_card_data_labels[i][1] = lv_label_create(parent);
        sprintf(buf,  "%0.1f", data_buff[i][1]);
        lv_label_set_text_fmt(grey_card_data_labels[i][1], buf, i);
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][1], &lv_font_montserrat_36, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][1], 10, 0);
    }
	//lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
 }
#endif

void create_grey_card_data_labels(lv_obj_t *parent)
{
    for (int i = 0; i < NBR_OF_LINES_GREY_CARD; i++) {
        /* 左列：标签名，固定宽度 */
        grey_card_data_labels[i][0] = lv_label_create(parent);
        lv_label_set_text(grey_card_data_labels[i][0], grey_card_label_names[i]);
        lv_obj_set_style_text_color(grey_card_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][0], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][0], 2, 0);
        lv_obj_set_width(grey_card_data_labels[i][0], 80);
        lv_label_set_long_mode(grey_card_data_labels[i][0], LV_LABEL_LONG_CLIP);

        /* 右列：结果+数值，固定宽度让内部换行 */
        grey_card_data_labels[i][1] = lv_label_create(parent);
        lv_label_set_text(grey_card_data_labels[i][1], "-");
        lv_obj_set_style_text_color(grey_card_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(grey_card_data_labels[i][1], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(grey_card_data_labels[i][1], 2, 0);
        lv_obj_set_width(grey_card_data_labels[i][1], 270);
        lv_label_set_long_mode(grey_card_data_labels[i][1], LV_LABEL_LONG_CLIP);
    }
 }
 
void create_light_leakage_data_labels(lv_obj_t *parent)
{
    for (int i = 0; i < NBR_OF_LINES_LEAKAGE; i++) {
        /* 左列：标签名，固定宽度 */
        light_leakage_data_labels[i][0] = lv_label_create(parent);
        lv_label_set_text(light_leakage_data_labels[i][0], leakage_label_names[i]);
        lv_obj_set_style_text_color(light_leakage_data_labels[i][0], lv_color_white(), 0);
        lv_obj_set_style_text_font(light_leakage_data_labels[i][0], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(light_leakage_data_labels[i][0], 2, 0);
        lv_obj_set_width(light_leakage_data_labels[i][0], 80);
        lv_label_set_long_mode(light_leakage_data_labels[i][0], LV_LABEL_LONG_CLIP);

        /* 右列：结果+数值，固定宽度让内部换行 */
        light_leakage_data_labels[i][1] = lv_label_create(parent);
        lv_label_set_text(light_leakage_data_labels[i][1], "-");
        lv_obj_set_style_text_color(light_leakage_data_labels[i][1], lv_color_white(), 0);
        lv_obj_set_style_text_font(light_leakage_data_labels[i][1], &lv_font_montserrat_24, 0);
        lv_obj_set_style_pad_all(light_leakage_data_labels[i][1], 2, 0);
        lv_obj_set_width(light_leakage_data_labels[i][1], 270);
        lv_label_set_long_mode(light_leakage_data_labels[i][1], LV_LABEL_LONG_CLIP);
    }
 }

void create_screen_grey_card_data_scroll(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_GREY_CARD_DATA_SCROLL] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


      //Headers
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Grey Card Test");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    // 1. 创建滚动容器
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 380);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_style_pad_all(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // 2. 创建垂直布局（用于自动排列段落）
    lv_obj_t *current_parent = lv_obj_create(container);
    parent_gc = current_parent;
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_style_pad_all(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent,  LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    // 设置行间距（垂直方向）
    lv_obj_set_style_pad_row(current_parent, 5, 0);

    // 设置列间距（水平方向）
    lv_obj_set_style_pad_column(current_parent, 5, 0);

    // 整体内容向右偏移
    lv_obj_set_style_pad_left(current_parent, 20, 0);

    // 初始化并创建标签
    create_grey_card_data_labels(current_parent);
    
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
        
}


void create_screen_light_leakage_data_scroll(void)
{

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_LIGHT_LEAKAGE_DATA_SCROLL] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

      //Headers
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Light Leakage Test");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);

    // Create a scrollable container
    lv_obj_t * container = lv_obj_create(this_screen);
    lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
    lv_obj_set_size(container, 380, 380);
    lv_obj_align(container, LV_ALIGN_CENTER, 0, 40);
    lv_obj_set_style_bg_color(container, lv_color_black(), 0);
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_style_pad_all(container, 0, 0);
    lv_obj_set_scroll_dir(container, LV_DIR_VER); // 垂直滚动
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);

    // Create a vertical layout (for automatically arranging paragraphs)
    lv_obj_t *current_parent = lv_obj_create(container);
    parent_ll = current_parent;
    lv_obj_set_style_bg_opa(current_parent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(current_parent, 0, 0);
    lv_obj_set_style_pad_all(current_parent, 0, 0);
    lv_obj_set_size(current_parent, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(current_parent,  LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(current_parent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    // Set line spacing (vertically)
    lv_obj_set_style_pad_row(current_parent, 5, 0);

    // Set column spacing (horizontally)
    lv_obj_set_style_pad_column(current_parent, 5, 0);

    // 整体内容向右偏移
    lv_obj_set_style_pad_left(current_parent, 20, 0);

    //Initialize data lables
    create_light_leakage_data_labels(current_parent);

    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);
}

void factory_reset(void)
{
    if (screens[SCREEN_FACTORY_RESET] == NULL) return;
    lv_obj_t* msg = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 0);
    if (msg == NULL) return;
    lv_obj_t* btn1 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 1);
    if (btn1 == NULL) return;
    lv_obj_t* btn2 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 2);
    if (btn2 == NULL) return;
    //Put factory reset function here
    //factory_reset_cb();
    lv_label_set_text(msg, "Factory reset done!");
    lv_obj_set_pos(msg, 0, 0);
    lv_obj_add_flag(btn1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(btn2, LV_OBJ_FLAG_HIDDEN);
    factory_rest = true;
    
   // lv_timer_t* timer = lv_timer_create(wifi_factory_reset_cb, 50, NULL);
    //lv_timer_set_repeat_count(timer, 1);
    
   // 
}

static void clear_uid_timer_cb(lv_timer_t* timer)
{
    hia_interface_clear_uid();  //清空UID
    printf("[CLEAR UID]: uid has been cleared, rebooting...\n");
    lv_timer_del(timer);
    NVIC_SystemReset();
}
void clear_uid_action(void)
{
    lv_timer_t* timer = lv_timer_create(clear_uid_timer_cb, 500, NULL);
    lv_timer_set_repeat_count(timer, 1);
}
void escape_factory_reset_screen(void)
{
    if (screens[SCREEN_FACTORY_RESET] == NULL) return;
    lv_obj_t* msg = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 0);
    if (msg == NULL) return;
    lv_obj_t* btn1 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 1);
    if (btn1 == NULL) return;
    lv_obj_t* btn2 = lv_obj_get_child(screens[SCREEN_FACTORY_RESET], 2);
    if (btn2 == NULL) return;
    lv_label_set_text(msg, "Are you sure?");
    lv_obj_set_pos(msg, 0, -200);
    lv_obj_clear_flag(btn1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(btn2, LV_OBJ_FLAG_HIDDEN);
}
void create_screen_factory_reset(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_FACTORY_RESET] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
  //Title
    lv_obj_t * title = lv_label_create(this_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ff00), 0);
    lv_label_set_text(title, "Are you sure?");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -200);
    //Button
    // Add button 0
    // Create a button
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);
    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn0, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);
    // Button Size
    lv_obj_set_size(btn0, 320, 184); // 根据实际图片尺寸调整
    // Alignment: center
    lv_obj_align(btn0, LV_ALIGN_CENTER, 0, -60);
    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Yes");
    lv_obj_set_style_text_align(btn_txt0, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt0);
    //Button
    // Add button 1
    // Create a button
    lv_obj_t *btn1 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn1);
    // 设置默认和按下状态的图片
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn1, &btn_black, LV_STATE_PRESSED | LV_PART_MAIN);
    // Button Size
    lv_obj_set_size(btn1, 320, 184); // 根据实际图片尺寸调整
    // Alignment: center
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 120);
    lv_obj_t * btn_txt = lv_label_create(btn1);
    lv_label_set_text(btn_txt, "No");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // 使用大字体
    lv_obj_center(btn_txt);
    //Bind SCREEN_TYPE4_BUTTON_0 to btn0
    set_btn_id(btn0, SCREEN_BUTTON_1);
    //Bind SCREEN_TYPE4_BUTTON_1 to btn1
    set_btn_id(btn1, SCREEN_BUTTON_2);
    //Add a click event to btn0
    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    //Add a click event to btn1
    lv_obj_add_event_cb(btn1, HandleButtonPress, LV_EVENT_CLICKED, NULL);
}


void create_home_screens(void)
{
    LV_EVENT_GET_COMP_CHILD = lv_event_register_id();

    lv_disp_t * dispp = lv_display_get_default();
    lv_theme_t * theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED),
                                               false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    ui_DigitalScreen_screen_init();
 /*   ui_AnalogScreen_screen_init();
    
    ui_WeatherScreen1_screen_init();
    ui_WeatherScreen2_screen_init();
    ui_HealthScreen_screen_init();
    ui_MusicScreen_screen_init();
    ui_LPScreen_screen_init();*/
    

  //  create_screen_idle_home();
  //  create_screen_home();
    
   // create_a_screen(SCREEN_IDLE);
  //  create_a_screen(SCREEN_IDLE_HOME);
    create_a_screen(SCREEN_HOME);
    create_control_panel_screens();
    
    create_setting_screens();
    create_menu_screen();
    create_notify_screens();
    create_health_screens();
    create_weather_screens();

    //create_a_screen(SCREEN_FALL);
     create_screen_fall();
    //create_a_screen(SCREEN_CALLING_SOS);

    create_a_screen(SCREEN_3_2_1_A);
    //create_a_screen(SCREEN_3_2_2_A);
    create_a_screen(SCREEN_3_1_B);
    create_a_screen(SCREEN_3_2_B);
    create_a_screen(SCREEN_3_1_2);
    create_a_screen(SCREEN_3_1_3_A);
    create_a_screen(SCREEN_3_1_4);
    //create_a_screen(SCREEN_4_1_3);
   // create_a_screen(SCREEN_4_2);
   // create_a_screen(SCREEN_4_3_1);
   // create_a_screen(SCREEN_4_3_2);
    
   // create_a_screen(SCREEN_4_3_3);
    #if 0
    create_a_screen(SCREEN_4_4_1);
	create_a_screen(SCREEN_4_4_2);
	create_a_screen(SCREEN_4_4_3);
	create_a_screen(SCREEN_4_5);
	create_a_screen(SCREEN_4_6);
    #endif

    create_a_screen(SCREEN_3_3_3_A);

    create_test_screen();
    //create_screen_voice_memo_3_1b();
    //create_screen_voice_memo_4_1_3();
    create_screen_album_cover();
    create_a_screen(SCREEN_3_5_1);
    create_a_screen(SCREEN_3_5_2);
    create_a_screen(SCREEN_3_5_3);
    create_screen_6_1();
    create_screen_6_2();
   // create_screen_5_4();

   // create_screen_weather();
    create_screen_photo();  //!!!removed for exhibition only
    //create_screen_set_rtc();
	//create_screen_power_off();
	create_screen_power_off_confirm();
	
	//create_screen_firmware_update();
    create_screen_settings_spo2_bpm();
	//create_screen_hr_start();
	//create_screen_hr_measuring();
	//create_screen_hr_result();

	//create_screen_spo2_start();
	
	//create_screen_spo2_measuring();
	
	//create_screen_spo2_result();

	create_screen_device_info();
	create_screen_device_info_scroll();
	create_screen_health_data_scroll();
	create_screen_health_data_scroll_spo2();
	create_screen_entrance_data_report();
	create_screen_step_count();
	create_screen_cancel_memo_call();
	create_screen_new_photo();



	//create_a_screen(SCREEN_4_5_B);
	//create_a_screen(SCREEN_4_5_C);
	//create_a_screen(SCREEN_4_6);
	//create_a_screen(SCREEN_4_7_1);

	create_screen_charging();
	create_screen_triggering_emergency();
	create_screen_emergency_triggered();
	create_screen_fall_simulation();
	create_screen_sliders();
	create_screen_test_entrance();
	create_screen_grey_card_data_scroll();
	create_screen_light_leakage_data_scroll();
	create_screen_factory_reset();





#if 0
	create_a_screen(SCREEN_4_6_B);
	create_a_screen(SCREEN_4_8_B);
	create_a_screen(SCREEN_4_8_A);
	create_a_screen(SCREEN_4_9_A);
	create_a_screen(SCREEN_4_9_B);
	create_a_screen(SCREEN_4_9_C);
	create_a_screen(SCREEN_4_9_D);
#endif


    LV_LOG("All Screens created!\n");
    #ifdef USE_EVENT_SIMULATION
    if (chk_evt_timer_ms != NULL) {
        lv_timer_del(chk_evt_timer_ms);
    }
    chk_evt_timer_ms = lv_timer_create(chk_evt, 1000, NULL);
    #endif
    
    //lv_disp_load_scr(idle_screen);
        //current_screen_id = SCREEN_IDLE;
    lv_disp_load_scr(screens[SCREEN_HOME]);
    current_screen_id = SCREEN_HOME;


}
#endif


