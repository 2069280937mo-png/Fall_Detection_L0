/*
 * ui_events.c
 *
 *  Created on: 05-Jun-2024
 *      Author: Breeze Ji
 */


#include "ui.h"
#include "stdlib.h"
#include "cy_rtc.h"
#include "main_screens.h"
#include "main.h"
#if ENABLE_BQ25175_CHARGER
#include "bq25175.h"
#endif
#if ENABLE_BQ25188_CHARGER
#include "bq25188.h"
#endif
#include "bq27426.h"

#include <math.h>
#include "control_panel.h"
#include "step_history_reader_cm55.h"


#if 0
extern  bool starve_dog;
#endif
uint16_t bq27426_get_voltage(void);
//uint16_t bq27426_get_soc(void);
void refresh_step_home_scr(uint32_t val);


void ui_time_cb(cy_stc_rtc_config_t rtc_date_time)
{
	static uint8_t bat_effective_cnt = 10;
    /* Variable used for storing days in the week */
    const char day_str[CY_RTC_DAYS_PER_WEEK][4] = {
            "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

    /* Variable used for storing months */
    const char month_str[CY_RTC_MONTHS_PER_YEAR][4] = {
            "Jan", "Feb", "Mar", "Apr", "May", "Jun",
            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
            
    if (bat_effective_cnt > 0) bat_effective_cnt--;

  
    if (lv_obj_is_visible(home_screen))
    {


        lv_label_set_text_fmt(label_time, "%02u:%02u", (unsigned int) rtc_date_time.hour, (unsigned int) rtc_date_time.min);
        lv_label_set_text_fmt(label_date, "%s %02u,'%u", 
									               month_str[rtc_date_time.month - 1],
									               (unsigned int) rtc_date_time.date,
									               (unsigned int) rtc_date_time.year);
        lv_label_set_text_fmt(label_day, "%s", day_str[rtc_date_time.dayOfWeek - 1]);
						             							               
    }
    
    
    if (rtc_date_time.sec % 5 == 0)
    {


		uint16_t  volt = bq27426_get_voltage();
        // 使用 SOC 寄存器值替代手动计算，与 Device Info 保持一致
        uint16_t bat_percentage = bq27426_get_soc();
	    //printf("--------------------------------------Battery Voltage: %d\n", volt);
		char buf[8];  // 确保缓冲区足够大
		
		/*To avoid wrong lo-bat warning icon at power-up, hide the icon at the 1st 10s*/
		if (bat_effective_cnt == 0) ui_refresh(bat_percentage);
		
		    uint32_t steps;
    
        /* Every 5s, refresh display-buffer with HR, step counts and sleep data.
           and update the display only for the current health-info page
        
           Say, for health-info page0, output HR to the screen
           */
		    /* CM55 独占管理步数历史，直接读取今日总步数 */
		    steps = step_history_get_today_steps();
		    refresh_step_home_scr(steps);
		
#if 0
    		//snprintf(buf, sizeof(buf), "%.1fv", volt / 1000.0);
        snprintf(buf, sizeof(buf), "%d%%", bat_percentage);

		lv_label_set_text(bat_v_label, buf);
	   // if (bat_percentage <= 10) //((volt < 3536) && (low_battery == false))
	   
	    if (bat_effective_cnt == 0)
	    {
			if ((bat_percentage <= 10) && (low_battery == false))
		    {
				low_battery = true;
				lv_obj_clear_flag(lo_bat_img, LV_OBJ_FLAG_HIDDEN);
			}
			//else if ((volt > 3638) && (low_battery == true))
	        else if ((bat_percentage > 12) && (low_battery == true))
		    {
				low_battery = false;
				lv_obj_add_flag(lo_bat_img, LV_OBJ_FLAG_HIDDEN);
			}
		}
#endif
	}
	
	#if 1
	//!!!removed for UI debugging on 5-18
	//if (rtc_date_time.sec % 3 == 0)
	{
#if ENABLE_BQ25188_CHARGER
        bool latest_charging_status = bq25188_is_charging();
#elif ENABLE_BQ25175_CHARGER
        bool latest_charging_status = bq25175_is_charging();
#else
        bool latest_charging_status = false;  // 默认为非充电状态
#endif

		if (current_screen_id != SCREEN_FIRMWARE_UPDATE)  //OTA screen is an exception
		{
		    if ((latest_charging_status == false) && (is_charging == true))
		    {
				is_charging = false;
				ui_stop_charging();
				lv_obj_add_flag(charging_img, LV_OBJ_FLAG_HIDDEN);
			}
			else if ((latest_charging_status == true) && (is_charging == false))
		    {
				is_charging = true;
				ui_start_charging();
				lv_obj_clear_flag(charging_img, LV_OBJ_FLAG_HIDDEN);
			}
		}
		
        if (HrIsOn)
		{
			lv_obj_clear_flag(bpm_label, LV_OBJ_FLAG_HIDDEN);

		}
		else {
			lv_obj_add_flag(bpm_label, LV_OBJ_FLAG_HIDDEN);
		}

       if (Spo2IsOn)
		{
			lv_obj_clear_flag(spo2_label, LV_OBJ_FLAG_HIDDEN);

		}
		else {
			lv_obj_add_flag(spo2_label, LV_OBJ_FLAG_HIDDEN);
		}
		
	}
	
	#endif
	
	#if 0
    /*Watchdog feeding*/
    /* Unlock Watchdog */
    if (starve_dog == false)
    {
	    Cy_WDT_Unlock();
	
	    /* Clear Watchdog to prevent Reset */
	    Cy_WDT_ClearWatchdog();
	
	    /* Lock Watchdog configuration */
	    Cy_WDT_Lock();
    }
    #endif
 
 
}


void ui_step_cb(uint32_t count)
{
    if (lv_obj_is_visible(ui_LPScreen))
    {
        lv_label_set_text_fmt(ui_LPScreenStepsLabel, "%u", (unsigned int) count);
    }
    else if (lv_obj_is_visible(ui_DigitalScreen))
    {
        lv_label_set_text_fmt(ui_DigiScreenStepsCountLabel, "%u", (unsigned int) count);
    }
    else if (lv_obj_is_visible(ui_AnalogScreen))
    {
        lv_label_set_text_fmt(ui_AnalogScreenStepsCountLabel, "%u", (unsigned int) count);
    }
}


void ui_health_screen_cb(void)
{
    int sys_bp;
    int dia_bp;
    int heart_rate;

    if (lv_obj_is_visible(ui_HealthScreen))
    {
        /* Systolic bp value between 120 - 140 mmhg */
        sys_bp = 120 + (rand() % (140 - 120 + 1));

        /* Diastolic  bp value between 65 - 80 mmhg */
        dia_bp = 65 + (rand() % (80 - 65 + 1));

        lv_label_set_text_fmt(ui_BloodPressureSYSValueLabel, "%ld", (long int)sys_bp);

        lv_label_set_text_fmt(ui_BloodPressureDIAValueLabel, "%ld", (long int)dia_bp);

        /* Heart rate value between 60 - 100 bpm */
        heart_rate = 60 + (rand() % (100 - 60 + 1));

        lv_label_set_text_fmt(ui_HeartBeatValueLabel, "%ld", (long int)heart_rate);
    }
}
