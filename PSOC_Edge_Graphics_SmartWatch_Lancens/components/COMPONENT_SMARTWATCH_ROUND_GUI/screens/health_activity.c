/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"
#include "main.h"
#include "main_screens.h"
/* SRAM 传感器数据读取模块 - 用于从CM33-NS读取PPG数据 */
#include "sensor_data_reader_cm55.h"
#include "sensor_data_shared.h"
/*********************
 *     DEFINES
 *********************/

LV_IMAGE_DECLARE(health_insight);
LV_IMAGE_DECLARE(hr);
LV_IMAGE_DECLARE(sleeping);
LV_IMAGE_DECLARE(step);

LV_IMAGE_DECLARE(btn_red);
LV_IMAGE_DECLARE(btn_blue);
LV_IMAGE_DECLARE(btn_black);
LV_IMAGE_DECLARE(spo2);
LV_IMAGE_DECLARE(spo2_blue);

LV_IMAGE_DECLARE(cross);


LV_IMAGE_DECLARE(tick_blk);
LV_IMAGE_DECLARE(btn_white);

LV_IMAGE_DECLARE(bpm);
LV_IMAGE_DECLARE(bpm_red);

LV_IMAGE_DECLARE(mid_rect_blue_big_button);

#define RESET_VALUE                       (0U)

extern void set_ppg_mode_by_health_monitor_with_param(uint8_t mode);

lv_obj_t* label_hr_val;
lv_obj_t* label_step_val;
lv_obj_t* label_sleep_val;

//lv_obj_t* spo2_result_label;

lv_timer_t * spo2_measuring_timer;
lv_timer_t * hr_measuring_timer;

/* SpO2 平均值收集状态 */
static bool spo2_avg_collecting = false;
static uint8_t spo2_avg_values[SPO2_MANUAL_MAX_SAMPLES] = {0};
static uint8_t spo2_avg_count = 0;
static uint8_t spo2_avg_countdown = 0;
static uint8_t spo2_final_avg = 0;
static uint8_t spo2_result_opt_flag = 0;    /* SpO2结果页用：最后一次的opt_flag */
static uint8_t spo2_first_valid_opt_flag = 0; /* 缓存首次有效SpO2时的opt_flag */
static lv_obj_t *spo2_measuring_remain_label = NULL;
static uint8_t spo2_touch_lost_counter = 0;
static uint8_t spo2_startup_grace_counter = 0;   /* 启动宽限期：前N秒不累计touch lost */
static uint8_t spo2_opt_flag_fail_counter = 0;   /* opt_flag>=3 连续秒数计数 */
static uint8_t spo2_pause_timeout_counter = 0;
static lv_obj_t *spo2_measuring_hint_label = NULL;
static lv_timer_t *spo2_auto_return_timer = NULL;  /* 血氧结果页自动跳转定时器句柄 */

/* HR 测量状态 */
static uint8_t hr_touch_lost_counter = 0;
static uint8_t hr_startup_grace_counter = 0;   /* 启动宽限期：前N秒不累计touch lost */
static uint8_t hr_final_result = 0;
static uint8_t hr_fail_reason = 0;      /* 0=success, 1=touch lost, 2=timeout */
static lv_obj_t *hr_result_hint_label = NULL;
static lv_obj_t *hr_measuring_hint_label = NULL;
static lv_obj_t *hr_result_finish_btn = NULL;
static lv_obj_t *spo2_result_finish_btn = NULL;
static lv_timer_t *hr_auto_return_timer = NULL;  /* 心率结果页自动跳转定时器句柄 */
static lv_timer_t *hr_result_update_timer_ha = NULL;

static void goto_hr_result_screen(void);
static void goto_spo2_result_screen(void);
static void hr_auto_return_timer_cb(lv_timer_t *timer);
static void spo2_auto_return_timer_cb(lv_timer_t *timer);




// 全局变量存储心率结果显示标签，用于持续更新
//lv_obj_t *hr_result_label = NULL;

// 全局变量存储血氧结果显示标签，用于持续更新
//lv_obj_t *spo2_result_label = NULL;
// 全局变量存储心率结果显示标签，用于持续更新
static lv_obj_t *hr_result_label = NULL;
// 全局变量存储血氧结果显示标签，用于持续更新
static lv_obj_t *spo2_result_label = NULL;
// 全局变量存储血氧结果提示标签（超时/无效时显示）
static lv_obj_t *spo2_result_hint_label = NULL;


int spo2_timeout_counter = SPO2_MANUAL_MEASUREMENT_TIMEOUT_SECONDS;

uint8_t hr_val = 75;
uint16_t step_val = 30815;
uint16_t sleep_min_val = 499;
#define ROW0_Y            -120
#define ROW_GAP          75
static int positions[9][2] = {
    {20, ROW0_Y                       },  {90, ROW0_Y}, {-30, ROW0_Y},
    {20,   ROW0_Y + ROW_GAP},  {90,  ROW0_Y + ROW_GAP}, {-30, ROW0_Y + ROW_GAP},
    {20,  ROW0_Y + ROW_GAP * 2}, {90,   ROW0_Y + ROW_GAP * 2}, {-30,   ROW0_Y + ROW_GAP * 2},
};


#if 0
//用于更新血氧结果界面的血氧值
static void spo2_result_update(uint8_t spo2) {
    if (spo2_result_label != NULL) {

        // 如果读取到有效值则使用，否则显示0
        if(spo2 == 0) {
            lv_label_set_text(spo2_result_label, "--");
        } else {
            char spo2_text[10];
            snprintf(spo2_text, sizeof(spo2_text), "%d%%", spo2);
            lv_label_set_text(spo2_result_label, spo2_text);
        }
    }
}
#endif

#if 0
// 定时器回调函数，用于更新血氧结果界面的血氧值
static void spo2_result_update_timer_cb(lv_timer_t *timer) {
    // 只有当当前屏幕是 SpO2 结果页面时才更新，避免不必要的刷新
    extern screen_id_t current_screen_id;
    if (current_screen_id != SCREEN_SPO2_RESULT) {
        return;  // 不在目标页面，直接返回
    }
    
    if (spo2_result_label != NULL) {
        // 从SRAM共享区读取CM33-NS上报的PPG数据
        ppg_sensor_data_t ppg_data;
        uint8_t latest_spo2 = 0;
        
        if (sensor_data_get_ppg(&ppg_data)) {
            latest_spo2 = ppg_data.spo2_value;
        }

        // 如果读取到有效值则使用，否则显示"--"
        if(latest_spo2 == 0) {
            lv_label_set_text(spo2_result_label, "--");
        } else {
            char spo2_text[10];
            snprintf(spo2_text, sizeof(spo2_text), "%d%%", latest_spo2);
            lv_label_set_text(spo2_result_label, spo2_text);
        }
    }
}
#endif


/*

*/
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

void refresh_step_count_scr_ha(uint32_t val)
{
    char buff[16];
    snprintf(buff, sizeof(buff), "%d", val);
    add_commas(buff, sizeof(buff));
    lv_label_set_text(label_step_val, buff); 	
	
}

// 定时器回调函数，用于更新血氧结果界面的血氧值（固定显示平均值，不持续读取最新值）
static void spo2_result_update_timer_cb(lv_timer_t *timer) {
    // 只有当当前屏幕是 SpO2 结果页面时才更新，避免不必要的刷新
    extern screen_id_t current_screen_id;
    if (current_screen_id != SCREEN_SPO2_RESULT) {
        return;  // 不在目标页面，直接返回
    }
    
    /* SpO2结果页只显示测量计算出的平均值，不持续更新 */
    if (spo2_result_label != NULL) {
        if (spo2_final_avg == 0) {
            lv_label_set_text(spo2_result_label, "Failed");
        } else {
            char spo2_text[10];
            snprintf(spo2_text, sizeof(spo2_text), "%d%%", spo2_final_avg);
            lv_label_set_text(spo2_result_label, spo2_text);
        }
    }
}


//用于更新血氧结果界面的血氧值
static void spo2_result_update(uint8_t spo2, uint8_t opt_flag) {
    if (spo2_result_label != NULL) {
        if(spo2 == 0) {
            /* 无效/超时：显示 Failed 并根据 opt_flag 展示精准佩戴提示 */
            lv_label_set_text(spo2_result_label, "Failed");
            lv_obj_set_style_text_color(spo2_result_label, lv_palette_main(LV_PALETTE_RED), 0);
            if (spo2_result_hint_label != NULL) {
                const char *hint_text;
                switch (opt_flag) {
                    case 4:  hint_text = "Please keep still\nand try again";      break;
                    case 3:  hint_text = "Please wear tighter\nand try again";    break;
                    case 5:  hint_text = "Please re-wear the device\nand try again"; break;
                    default: hint_text = "Please re-wear the device\nand try again"; break;
                }
                lv_label_set_text(spo2_result_hint_label, hint_text);
                lv_obj_clear_flag(spo2_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
        } else {
            char spo2_text[10];
            snprintf(spo2_text, sizeof(spo2_text), "%d%%", spo2);
            lv_label_set_text(spo2_result_label, spo2_text);
            lv_obj_set_style_text_color(spo2_result_label, lv_color_hex(0xffffff), 0);
            if (spo2_result_hint_label != NULL) {
                lv_obj_add_flag(spo2_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
}
#if 0
// 血氧测量检查定时器回调函数，当检测到有效的血氧值时跳转到结果屏幕
static void spo2_measurement_check_timer_cb(lv_timer_t *timer) {
    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    uint8_t latest_spo2 = 0;
    
    if (sensor_data_get_ppg(&ppg_data)) {
        latest_spo2 = ppg_data.spo2_value;
    }

    if (spo2_timeout_counter > 0)
    {
		spo2_timeout_counter--;

	}
	printf("                             ***latest spo2 = %d\n", latest_spo2);
    // 如果读取到有效的血氧值（大于0），则跳转到结果屏幕
    if (((latest_spo2 > 0) && (spo2_timeout_counter < 27))\
     || (spo2_timeout_counter == 0)) {
        // 停止当前定时器
        //lv_timer_del(timer);
        lv_timer_pause(timer);
        spo2_result_update(latest_spo2);
        // 跳转到血氧结果屏幕
        goto_screen(SCREEN_SPO2_RESULT);
    }
    
}
#endif
// 血氧测量检查定时器回调函数，分三阶段：等首值 -> 收集N秒 -> 计算平均值跳转
static void spo2_measurement_check_timer_cb(lv_timer_t *timer) {
    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    uint8_t latest_spo2 = 0;
    uint8_t touch_flag = 0;
    uint16_t touch_value = 0;
    spo2_result_opt_flag = 0;
    if (sensor_data_get_ppg(&ppg_data)) {
        latest_spo2 = ppg_data.spo2_value;
        touch_flag = ppg_data.touch_flag;
        touch_value = ppg_data.touch_value;
        spo2_result_opt_flag = ppg_data.spo2_opt_flag;
    }
    printf("[SPO2_STATE] screen=%d, collecting=%d, timeout=%d, avg_count=%d, countdown=%d, latest_spo2=%d, touch=%d(%d), lost=%d, opt=%d\n",
           current_screen_id, spo2_avg_collecting, spo2_timeout_counter, spo2_avg_count, spo2_avg_countdown, latest_spo2, touch_flag, touch_value, spo2_touch_lost_counter, spo2_result_opt_flag);
    /* ===== 启动宽限期递减（独立于touch_flag，确保宽限期正常结束）===== */
    if (spo2_startup_grace_counter > 0) {
        spo2_startup_grace_counter--;
        if (touch_flag != 1) {
            printf("[TOUCH] SPO2: grace period, remaining=%ds, touch=%d(%d), skip check\n",
                   spo2_startup_grace_counter, touch_flag, touch_value);
            /* 宽限期内未佩戴，不减倒计时、不收集数据 */
            return;
        }
    }
    /* ===== 佩戴检测（基于硬件 touch_flag 二值判断） ===== */
    if (touch_flag == 1) {
        printf("[TOUCH] SPO2: touch ON, counter reset\n");
        /* 佩戴正常，清零丢失计数器 */
        spo2_touch_lost_counter = 0;
    } else {
        printf("[TOUCH] SPO2: touch OFF, counter=%d/2\n", spo2_touch_lost_counter);
        /* 未佩戴，累计容忍时间（每秒+1，2秒触发Fail） */
        spo2_touch_lost_counter++;
        printf("[SPO2_AVG] touch lost, counter=%d/2\n", spo2_touch_lost_counter);
        if (spo2_touch_lost_counter >= 2) {
            printf("[SPO2_AVG] TOUCH LOST for 2s, goto result screen\n");
            lv_timer_pause(timer);
            spo2_final_avg = 0;
            spo2_result_update(0, spo2_result_opt_flag);
            spo2_avg_collecting = false;
            spo2_touch_lost_counter = 0;
            sensor_data_set_ppg_manual_discard_request(2);  /* 2 = SpO2 */
            set_ppg_mode_by_health_monitor_with_param(0);
            extern TimerHandle_t input_inactivity_timer;
            if (input_inactivity_timer != NULL) {
                xTimerStart(input_inactivity_timer, RESET_VALUE);
                printf("[SPO2_AVG] Re-enabled automatic deep sleep timer (touch lost)\n");
            }
            goto_spo2_result_screen();
            return;
        }
        /* 容忍期间不减倒计时、不收集数据 */
        return;
    }
    /* ===== opt_flag 信号质量检测（仅 SpO2，宽限期过后生效） ===== */
    if (spo2_startup_grace_counter == 0 && spo2_result_opt_flag >= 3) {
        if (spo2_timeout_counter >= (SPO2_MANUAL_MEASUREMENT_TIMEOUT_SECONDS - 5)) {
            /* 测量开始后5秒内：容错模式，连续2秒才 fail */
            spo2_opt_flag_fail_counter++;
            printf("[SPO2_AVG] opt_flag=%d bad quality, fail_counter=%d/2 (within 5s)\n",
                   spo2_result_opt_flag, spo2_opt_flag_fail_counter);
            if (spo2_opt_flag_fail_counter >= 2) {
                printf("[SPO2_AVG] opt_flag bad for 2s, goto result screen\n");
                lv_timer_pause(timer);
                spo2_final_avg = 0;
                spo2_result_update(0, spo2_result_opt_flag);
                spo2_avg_collecting = false;
                spo2_touch_lost_counter = 0;
                spo2_opt_flag_fail_counter = 0;
                sensor_data_set_ppg_manual_discard_request(2);  /* 2 = SpO2 */
                set_ppg_mode_by_health_monitor_with_param(0);
                extern TimerHandle_t input_inactivity_timer;
                if (input_inactivity_timer != NULL) {
                    xTimerStart(input_inactivity_timer, RESET_VALUE);
                    printf("[SPO2_AVG] Re-enabled automatic deep sleep timer (opt_flag fail)\n");
                }
                goto_spo2_result_screen();
                return;
            }
            /* 容忍期间不减倒计时、不收集数据 */
            return;
        } else {
            /* 第6秒后：严格模式，立即 fail，不容错 */
            printf("[SPO2_AVG] opt_flag=%d bad quality after 5s, immediate fail\n",
                   spo2_result_opt_flag);
            lv_timer_pause(timer);
            spo2_final_avg = 0;
            spo2_result_update(0, spo2_result_opt_flag);
            spo2_avg_collecting = false;
            spo2_touch_lost_counter = 0;
            spo2_opt_flag_fail_counter = 0;
            sensor_data_set_ppg_manual_discard_request(2);  /* 2 = SpO2 */
            set_ppg_mode_by_health_monitor_with_param(0);
            extern TimerHandle_t input_inactivity_timer;
            if (input_inactivity_timer != NULL) {
                xTimerStart(input_inactivity_timer, RESET_VALUE);
                printf("[SPO2_AVG] Re-enabled automatic deep sleep timer (opt_flag fail after 5s)\n");
            }
            goto_spo2_result_screen();
            return;
        }
    } else {
        if (spo2_opt_flag_fail_counter > 0) {
            printf("[SPO2_AVG] opt_flag recovered to %d, counter reset\n", spo2_result_opt_flag);
        }
        spo2_opt_flag_fail_counter = 0;
    }
    /* 倒计时递减（只在正常佩戴时执行） */
    if (spo2_timeout_counter > 0) {
        spo2_timeout_counter--;
    }
    if (!spo2_avg_collecting) {
        /* 阶段1：等待第一个有效血氧值 */
        if (latest_spo2 > 0) {
            /* 检测到第一个有效值，开始收集 */
            spo2_avg_collecting = true;
            spo2_first_valid_opt_flag = spo2_result_opt_flag;
            spo2_avg_count = 0;
            spo2_avg_countdown = SPO2_MANUAL_AVG_COLLECTION_SECONDS;
            memset(spo2_avg_values, 0, sizeof(spo2_avg_values));
            if (spo2_avg_count < SPO2_MANUAL_MAX_SAMPLES) {
                spo2_avg_values[spo2_avg_count++] = latest_spo2;
            }
            /* 更新倒计时显示 */
            if (spo2_measuring_remain_label != NULL) {
                char remain_text[32];
                snprintf(remain_text, sizeof(remain_text), "Remaining: %ds", spo2_avg_countdown);
                lv_label_set_text(spo2_measuring_remain_label, remain_text);
            }
            printf("[SPO2_AVG] First valid SpO2=%d, start %ds collection\n",
                   latest_spo2, SPO2_MANUAL_AVG_COLLECTION_SECONDS);
        } else if (spo2_timeout_counter == 0) {
            /* 超时仍未检测到有效值 */
            printf("[SPO2_AVG] TIMEOUT! No valid SpO2 within %ds, goto result screen\n", SPO2_MANUAL_MEASUREMENT_TIMEOUT_SECONDS);
            lv_timer_pause(timer);
            spo2_final_avg = 0;
            spo2_result_update(0, spo2_result_opt_flag);
            spo2_avg_collecting = false;
            spo2_touch_lost_counter = 0;
            sensor_data_set_ppg_manual_discard_request(2);  /* 2 = SpO2 */
            set_ppg_mode_by_health_monitor_with_param(0);
            extern TimerHandle_t input_inactivity_timer;
            if (input_inactivity_timer != NULL) {
                xTimerStart(input_inactivity_timer, RESET_VALUE);
                printf("[SPO2_AVG] Re-enabled automatic deep sleep timer (timeout)\n");
            }
            goto_spo2_result_screen();
            return;
        }
    } else {
        /* 阶段2：收集数据 */
        if (latest_spo2 > 0 && spo2_avg_count < SPO2_MANUAL_MAX_SAMPLES) {
            spo2_avg_values[spo2_avg_count++] = latest_spo2;
        }
        spo2_avg_countdown--;
        /* 更新倒计时显示 */
        if (spo2_measuring_remain_label != NULL) {
            char remain_text[32];
            snprintf(remain_text, sizeof(remain_text), "Remaining: %ds", spo2_avg_countdown);
            lv_label_set_text(spo2_measuring_remain_label, remain_text);
        }
        printf("[SPO2_AVG] Collected[%d]=%d, countdown=%d\n",
               spo2_avg_count - 1, latest_spo2, spo2_avg_countdown);
        /* 阶段3：收集结束，计算平均值并跳转 */
        if (spo2_avg_countdown == 0) {
            lv_timer_pause(timer);
            uint32_t sum = 0;
            uint8_t valid_count = 0;
            for (int i = 0; i < spo2_avg_count; i++) {
                if (spo2_avg_values[i] > 0) {
                    sum += spo2_avg_values[i];
                    valid_count++;
                }
            }
            if (valid_count > 0) {
                spo2_final_avg = (uint8_t)((sum + valid_count / 2) / valid_count);
            } else {
                spo2_final_avg = 0;
            }
            printf("[SPO2_AVG] %ds complete, avg=%d (samples=%d)\n",
                   SPO2_MANUAL_AVG_COLLECTION_SECONDS, spo2_final_avg, valid_count);
            spo2_result_update(spo2_final_avg, spo2_first_valid_opt_flag);
            spo2_avg_collecting = false;
            spo2_touch_lost_counter = 0;
            /* 清空倒计时显示 */
            if (spo2_measuring_remain_label != NULL) {
                lv_label_set_text(spo2_measuring_remain_label, "");
            }
            /* 停止PPG */
            set_ppg_mode_by_health_monitor_with_param(0);
            extern TimerHandle_t input_inactivity_timer;
            if (input_inactivity_timer != NULL) {
                xTimerStart(input_inactivity_timer, RESET_VALUE);
                printf("[SPO2_AVG] Re-enabled automatic deep sleep timer (complete)\n");
            }
            goto_spo2_result_screen();
        }
    }
}


#if 0
static void start_spo2_measure_simulation(lv_event_t *e) {
    printf("SpO2 Measurement: Starting blood oxygen measurement...\n");
    set_ppg_mode_by_health_monitor_with_param(2);
    // 在开始spo2测量时，停止 input_inactivity_timer 定时器，防止自动进入 DEEP_SLEEP_STATE
    extern TimerHandle_t input_inactivity_timer;
    if (input_inactivity_timer != NULL) {
        xTimerStop(input_inactivity_timer, RESET_VALUE);
        printf("SpO2 Measurement: Disabled automatic deep sleep timer\n");
    }
    lv_timer_resume(spo2_measuring_timer);
    spo2_timeout_counter = 30;
	goto_screen(SCREEN_SPO2_MEASURING);
}
#endif

static void start_spo2_measure_simulation(lv_event_t *e) {
    printf("[UI] User clicked Start Measure (SpO2)\n");
    sensor_data_set_ppg_manual_discard_request(0);  /* 强制清除残留标志 */
    set_ppg_mode_by_health_monitor_with_param(2);
    // 在开始spo2测量时，停止 input_inactivity_timer 定时器，防止自动进入 DEEP_SLEEP_STATE
    extern TimerHandle_t input_inactivity_timer;
    if (input_inactivity_timer != NULL) {
        xTimerStop(input_inactivity_timer, RESET_VALUE);
        printf("SpO2 Measurement: Disabled automatic deep sleep timer\n");
    }
    /* 重置SpO2平均值收集状态 */
    spo2_avg_collecting = false;
    spo2_avg_count = 0;
    spo2_avg_countdown = 0;
    spo2_final_avg = 0;
    spo2_touch_lost_counter = 0;
    spo2_opt_flag_fail_counter = 0;
    spo2_first_valid_opt_flag = 0;
    spo2_startup_grace_counter = 4;   /* 启动后前3秒给PPG初始化留宽限期 */
    spo2_pause_timeout_counter = 0;
    memset(spo2_avg_values, 0, sizeof(spo2_avg_values));
    /* 重置倒计时显示 */
    if (spo2_measuring_remain_label != NULL) {
        lv_label_set_text(spo2_measuring_remain_label, "");
    }
    lv_timer_resume(spo2_measuring_timer);
    spo2_timeout_counter = SPO2_MANUAL_MEASUREMENT_TIMEOUT_SECONDS;
    printf("[SPO2_START] timer resumed, timeout_counter=45\n");
    goto_screen(SCREEN_SPO2_MEASURING);
}



void create_screen_health_activity(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_HEALTH_ACTIVITY] = this_screen;

#ifdef USE_SIMULATOR
        // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_img_set_src(bg_img, &blk_watch); // Set the image source
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, 0);
#else
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
#endif
    // Icon health insight
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &health_insight); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -200);


    // Icon HR

    lv_obj_t * icon_hr = lv_img_create(this_screen); //1
    lv_img_set_src(icon_hr,  &hr); // Set the image source
    lv_obj_align(icon_hr, LV_ALIGN_LEFT_MID, positions[0][0], positions[0][1]);
    //Text
    lv_obj_t * label1= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label1,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label1, LV_TEXT_ALIGN_LEFT, 0);

    lv_label_set_text(label1, "HR"); //

    lv_obj_set_style_text_color(label1, lv_color_white(), 0);
    lv_obj_align(label1, LV_ALIGN_LEFT_MID, positions[1][0], positions[1][1]);

    label_hr_val = lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_hr_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_hr_val, LV_TEXT_ALIGN_RIGHT, 0);


    char buff1[10];
    sprintf(buff1, "%d BPM", hr_val);
    lv_label_set_text(label_hr_val, buff1); //

    lv_obj_set_style_text_color(label_hr_val, lv_color_hex(0xaaaaaa), 0);

    lv_obj_align(label_hr_val, LV_ALIGN_RIGHT_MID, positions[2][0], positions[2][1]);

    //Steps
    // Icon step

    lv_obj_t * icon_step = lv_img_create(this_screen); //1
    lv_img_set_src(icon_step,  &step); // Set the image source
    lv_obj_align(icon_step, LV_ALIGN_LEFT_MID,  positions[3][0], positions[3][1]);

    lv_obj_t * label2= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label2,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_RIGHT, 0);

    lv_label_set_text(label2, "Steps"); //

    lv_obj_set_style_text_color(label2, lv_color_white(), 0);
    lv_obj_align(label2, LV_ALIGN_LEFT_MID, positions[4][0], positions[4][1]);

    label_step_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_step_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_step_val, LV_TEXT_ALIGN_RIGHT, 0);

    char buff2[16];
    snprintf(buff2, sizeof(buff2), "%d", step_val);
    add_commas(buff2, sizeof(buff2));
    lv_label_set_text(label_step_val, buff2); //

    lv_obj_set_style_text_color(label_step_val, lv_color_hex(0xaaaaaa), 0);
    lv_obj_align(label_step_val, LV_ALIGN_RIGHT_MID, positions[5][0], positions[5][1]);


    // Icon sleep length
    lv_obj_t * icon_sleep = lv_img_create(this_screen); //1
    lv_img_set_src(icon_sleep,  &sleeping); // Set the image source

    lv_obj_align(icon_sleep, LV_ALIGN_LEFT_MID,  positions[6][0], positions[6][1]);
    lv_obj_t * label3= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label3,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label3, LV_TEXT_ALIGN_CENTER, 0);

    lv_label_set_text(label3, "Sleep"); //

    lv_obj_set_style_text_color(label3, lv_color_white(), 0);
    lv_obj_align(label3, LV_ALIGN_LEFT_MID, positions[7][0], positions[7][1]);

    label_sleep_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_sleep_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_sleep_val, LV_TEXT_ALIGN_RIGHT, 0);

    char buff3[10];
    if (sleep_min_val % 60)
        sprintf(buff3, "%dh %dm", sleep_min_val / 60, sleep_min_val % 60);
    else
        sprintf(buff3, "%dh", sleep_min_val / 60);

    lv_label_set_text(label_sleep_val, buff3); //

    lv_obj_set_style_text_color(label_sleep_val, lv_color_hex(0xaaaaaa), 0);
    lv_obj_align(label_sleep_val, LV_ALIGN_RIGHT_MID, positions[8][0], positions[8][1]);

     //��View more insights in the app��
    lv_obj_t * label4= lv_label_create(this_screen); //2
    lv_obj_set_style_text_color(label4, lv_color_hex(0xaaaaaa), 0);
    lv_obj_set_style_text_font(label4,  &lv_font_montserrat_30, 0);
    lv_obj_set_style_text_align(label4, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(label4, LV_ALIGN_CENTER,  0, 140);
    lv_label_set_text(label4, "View more insights in\nthe app");
    
    	//Add swiping even for the whole screen
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);



}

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
#endif

int hr_timeout_counter = HR_MANUAL_MEASUREMENT_TIMEOUT_SECONDS;
static void start_hr_measure_simulation(lv_event_t *e) {
    printf("[UI] User clicked Start Measure (HR)\n");
    sensor_data_set_ppg_manual_discard_request(0);  /* 强制清除残留标志 */
    set_ppg_mode_by_health_monitor_with_param(1);
    //printf("HR Measurement: Started PPG HR measurement\n");
    // 在开始心率测量时，停止 input_inactivity_timer 定时器，防止自动进入 DEEP_SLEEP_STATE
    extern TimerHandle_t input_inactivity_timer;
    if (input_inactivity_timer != NULL) {
        xTimerStop(input_inactivity_timer, RESET_VALUE);
        printf("HR Measurement: Disabled automatic deep sleep timer\n");
    }
    lv_timer_resume(hr_measuring_timer);
    hr_timeout_counter = HR_MANUAL_MEASUREMENT_TIMEOUT_SECONDS;
    hr_final_result = 0;
    hr_touch_lost_counter = 0;
    hr_startup_grace_counter = 4;   /* 启动后前3秒给PPG初始化留宽限期 */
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


#if 0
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

#endif
static void hr_measurement_check_timer_cb(lv_timer_t *timer) {
    // 从SRAM共享区读取CM33-NS上报的PPG数据
    ppg_sensor_data_t ppg_data;
    uint8_t latest_hr = 0;
    uint8_t hr_quality = 0;
    uint8_t touch_flag = 0;
    uint16_t touch_value = 0;
    bool data_valid = false;
    
    // 读取PPG数据，包括心率值和质量
    bool read_ok = sensor_data_get_ppg(&ppg_data);
    if (read_ok) {
        latest_hr = ppg_data.hr_value;
        hr_quality = ppg_data.hr_quality;
        touch_flag = ppg_data.touch_flag;
        touch_value = ppg_data.touch_value;
        data_valid = true;
        printf("[HR_MEASURE] SRAM read OK: hr=%d, spo2=%d, quality=%d, touch=%d(%d), ts=%lu\n",
               ppg_data.hr_value, ppg_data.spo2_value, ppg_data.hr_quality, touch_flag, touch_value,
               ppg_data.timestamp_ms);
    } else {
        printf("[HR_MEASURE] SRAM read FAILED!\n");
    }
    // 调试打印：显示当前状态
    printf("[HR_MEASURE] counter=%d, hr=%d, quality=%d, touch=%d(%d), lost=%d, data_valid=%d, read_ok=%d\n",
           hr_timeout_counter, latest_hr, hr_quality, touch_flag, touch_value, hr_touch_lost_counter, data_valid, read_ok);
    /* ===== 启动宽限期递减（独立于touch_flag，确保宽限期正常结束）===== */
    if (hr_startup_grace_counter > 0) {
        hr_startup_grace_counter--;
        if (touch_flag != 1) {
            printf("[TOUCH] HR: grace period, remaining=%ds, touch=%d(%d), skip check\n",
                   hr_startup_grace_counter, touch_flag, touch_value);
            /* 宽限期内未佩戴，不减倒计时、不检查心率 */
            return;
        }
    }
    /* ===== 佩戴检测（基于硬件 touch_flag 二值判断） ===== */
    if (touch_flag == 1) {
        /* 佩戴正常，清零丢失计数器 */
        printf("[TOUCH] HR: touch ON, counter reset\n");
        hr_touch_lost_counter = 0;
    } else {
        printf("[TOUCH] HR: touch OFF, counter=%d/2\n", hr_touch_lost_counter);
        /* 未佩戴，累计容忍时间（每秒+1，2秒触发Fail） */
        hr_touch_lost_counter++;
        printf("[HR_MEASURE] touch lost, counter=%d/2\n", hr_touch_lost_counter);
        if (hr_touch_lost_counter >= 2) {
            printf("[HR_MEASURE] TOUCH LOST for 2s, goto result screen\n");
            lv_timer_pause(timer);
            hr_final_result = 0;
            hr_fail_reason = 1;     /* 未佩戴 */
            hr_touch_lost_counter = 0;
            sensor_data_set_ppg_manual_discard_request(1);  /* 1 = HR */
            set_ppg_mode_by_health_monitor_with_param(0);
            extern TimerHandle_t input_inactivity_timer;
            if (input_inactivity_timer != NULL) {
                xTimerStart(input_inactivity_timer, RESET_VALUE);
                printf("[HR_MEASURE] Re-enabled automatic deep sleep timer (touch lost)\n");
            }
            goto_hr_result_screen();
            return;
        }
        /* 容忍期间不减倒计时、不检查心率 */
        return;
    }
    
    // 定义有效心率的标准：心率值>0 且 信任等级>=2（可根据需要调整）
    // 信任等级范围：0-4（0=无效，1=低，2=中，3=高，4=很高）
    #define HR_TRUST_LEVEL_THRESHOLD 2
    bool hr_valid = (latest_hr > 0) && (hr_quality >= HR_TRUST_LEVEL_THRESHOLD);
    
    // Manual HR mode: auto-jump to result screen when valid HR is detected
    if (hr_valid) {
        printf("[HR_MEASURE] Valid HR detected! hr=%d, quality=%d -> goto result\n",
               latest_hr, hr_quality);
        lv_timer_pause(timer);
        hr_final_result = latest_hr;
        hr_fail_reason = 0;     /* success */
        extern TimerHandle_t input_inactivity_timer;
        if (input_inactivity_timer != NULL) {
            xTimerStart(input_inactivity_timer, RESET_VALUE);
            printf("[HR_MEASURE] Re-enabled automatic deep sleep timer (valid hr)\n");
        }
        goto_hr_result_screen();
        return;
    }
    
    // 倒计时递减（只在正常佩戴时执行）
    if (hr_timeout_counter > 0) {
        hr_timeout_counter--;
    }
    
    // 如果倒计时结束，跳转到结果页面
    if (hr_timeout_counter == 0) {
        lv_timer_pause(timer);
        if (hr_final_result > 0) {
            // 超时前已获取有效心率，视为成功，显示最后有效值
            printf("[HR_MEASURE] Timeout with valid HR! hr=%d -> goto result (success)\n",
                   hr_final_result);
            hr_fail_reason = 0;     /* 成功 */
        } else {
            // 超时且从未获取有效心率，视为失败
            printf("[HR_MEASURE] Timeout! hr=%d, quality=%d -> goto result (fail)\n",
                   latest_hr, hr_quality);
            hr_final_result = 0;
            hr_fail_reason = 2;     /* 超时 */
            sensor_data_set_ppg_manual_discard_request(1);  /* 1 = HR */
        }
        extern TimerHandle_t input_inactivity_timer;
        set_ppg_mode_by_health_monitor_with_param(0);
        if (input_inactivity_timer != NULL) {
            xTimerStart(input_inactivity_timer, RESET_VALUE);
            printf("[HR_MEASURE] Re-enabled automatic deep sleep timer (timeout)\n");
        }
        goto_hr_result_screen();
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




/* 跳转到HR结果页：先更新旧缓存页面的标签内容，避免显示上次的"Failed"残留 */
static void goto_hr_result_screen(void)
{
    printf("[UI] goto_hr_result_screen: result=%d, fail_reason=%d\n", hr_final_result, hr_fail_reason);
    if (screens[SCREEN_HR_RESULT] != NULL && hr_result_label != NULL) {
        if (hr_final_result == 0) {
            lv_label_set_text(hr_result_label, "Failed");
            lv_obj_set_style_text_color(hr_result_label, lv_palette_main(LV_PALETTE_RED), 0);
            if (hr_result_hint_label != NULL) {
                const char *hint_text;
                switch (hr_fail_reason) {
                    case 1:  hint_text = "Please re-wear the device\nand try again"; break;
                    case 2:  hint_text = "Please keep still\nand try again"; break;
                    default: hint_text = "Please re-wear the device\nand try again"; break;
                }
                lv_label_set_text(hr_result_hint_label, hint_text);
                lv_obj_clear_flag(hr_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
            /* 失败时禁用 Finish 按钮 */
            if (hr_result_finish_btn != NULL) {
                printf("[UI] HR_RESULT: Finish button DISABLED (Fail)\n");
                lv_obj_add_state(hr_result_finish_btn, LV_STATE_DISABLED);
                lv_obj_clear_flag(hr_result_finish_btn, LV_OBJ_FLAG_CLICKABLE);
            }
            /* 2秒后自动跳转回心率测量页 */
            printf("[TIMER] Created HR auto-return timer (2000ms)\n");
            if (hr_auto_return_timer != NULL) {
                lv_timer_del(hr_auto_return_timer);
                hr_auto_return_timer = NULL;
            }
            hr_auto_return_timer = lv_timer_create(hr_auto_return_timer_cb, 2000, NULL);
        } else {
            char hr_text[10];
            snprintf(hr_text, sizeof(hr_text), "%d BPM", hr_final_result);
            lv_label_set_text(hr_result_label, hr_text);
            lv_obj_set_style_text_color(hr_result_label, lv_color_hex(0xffffff), 0);
            if (hr_result_hint_label != NULL) {
                lv_label_set_text(hr_result_hint_label, "");
                lv_obj_add_flag(hr_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
            /* 成功时启用 Finish 按钮 */
            if (hr_result_finish_btn != NULL) {
                printf("[UI] HR_RESULT: Finish button ENABLED (Success)\n");
                lv_obj_clear_state(hr_result_finish_btn, LV_STATE_DISABLED);
                lv_obj_add_flag(hr_result_finish_btn, LV_OBJ_FLAG_CLICKABLE);
            }
        }
    }
    goto_screen(SCREEN_HR_RESULT);
}

/* 跳转到SpO2结果页：先更新旧缓存页面的标签内容 */
static void goto_spo2_result_screen(void)
{
    printf("[UI] goto_spo2_result_screen: avg=%d, opt_flag=%d\n", spo2_final_avg, spo2_result_opt_flag);
    if (screens[SCREEN_SPO2_RESULT] != NULL && spo2_result_label != NULL) {
        if (spo2_final_avg == 0) {
            lv_label_set_text(spo2_result_label, "Failed");
            lv_obj_set_style_text_color(spo2_result_label, lv_palette_main(LV_PALETTE_RED), 0);
            if (spo2_result_hint_label != NULL) {
                const char *hint_text;
                switch (spo2_result_opt_flag) {
                    case 4:  hint_text = "Please keep still\nand try again"; break;
                    case 3:  hint_text = "Please wear tighter\nand try again"; break;
                    case 5:  hint_text = "Please re-wear the device\nand try again"; break;
                    default: hint_text = "Please re-wear the device\nand try again"; break;
                }
                lv_label_set_text(spo2_result_hint_label, hint_text);
                lv_obj_clear_flag(spo2_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
            /* 失败时禁用 Finish 按钮 */
            if (spo2_result_finish_btn != NULL) {
                printf("[UI] SPO2_RESULT: Finish button DISABLED (Fail)\n");
                lv_obj_add_state(spo2_result_finish_btn, LV_STATE_DISABLED);
                lv_obj_clear_flag(spo2_result_finish_btn, LV_OBJ_FLAG_CLICKABLE);
            }
            /* 2秒后自动跳转回血氧测量页 */
            printf("[TIMER] Created SpO2 auto-return timer (2000ms)\n");
            if (spo2_auto_return_timer != NULL) {
                lv_timer_del(spo2_auto_return_timer);
                spo2_auto_return_timer = NULL;
            }
            spo2_auto_return_timer = lv_timer_create(spo2_auto_return_timer_cb, 2000, NULL);
        } else {
            char spo2_text[10];
            snprintf(spo2_text, sizeof(spo2_text), "%d%%", spo2_final_avg);
            lv_label_set_text(spo2_result_label, spo2_text);
            lv_obj_set_style_text_color(spo2_result_label, lv_color_hex(0xffffff), 0);
            if (spo2_result_hint_label != NULL) {
                lv_obj_add_flag(spo2_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
            /* 成功时启用 Finish 按钮 */
            if (spo2_result_finish_btn != NULL) {
                printf("[UI] SPO2_RESULT: Finish button ENABLED (Success)\n");
                lv_obj_clear_state(spo2_result_finish_btn, LV_STATE_DISABLED);
                lv_obj_add_flag(spo2_result_finish_btn, LV_OBJ_FLAG_CLICKABLE);
            }
        }
    }
    goto_screen(SCREEN_SPO2_RESULT);
}
/* 心率结果页自动跳转定时器回调：2秒后返回心率测量开始页 */
static void hr_auto_return_timer_cb(lv_timer_t *timer)
{
    printf("[TIMER] hr_auto_return_timer_cb triggered, current_screen=%d\n", current_screen_id);
    lv_timer_del(timer);
    hr_auto_return_timer = NULL;
    /* 仅当用户仍在结果页时才自动跳转 */
    if (current_screen_id == SCREEN_HR_RESULT) {
        hr_final_result = 0;
        hr_fail_reason = 0;
        hr_touch_lost_counter = 0;
        goto_screen(SCREEN_HR_START);
    }
}

/* 血氧结果页自动跳转定时器回调：2秒后返回血氧测量开始页 */
static void spo2_auto_return_timer_cb(lv_timer_t *timer)
{
    printf("[TIMER] spo2_auto_return_timer_cb triggered, current_screen=%d\n", current_screen_id);
    lv_timer_del(timer);
    spo2_auto_return_timer = NULL;
    /* 仅当用户仍在结果页时才自动跳转 */
    if (current_screen_id == SCREEN_SPO2_RESULT) {
        spo2_final_avg = 0;
        spo2_result_opt_flag = 0;
        spo2_first_valid_opt_flag = 0;
        spo2_touch_lost_counter = 0;
        spo2_opt_flag_fail_counter = 0;
        goto_screen(SCREEN_SPO2_START);
    }
}

#if 0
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
#endif

// 定时器回调函数，用于更新心率结果界面的心率值（持续读取SRAM最新值）
static void hr_result_update_timer_cb(lv_timer_t *timer) {
    // 只有当当前屏幕是 HR 结果页面时才更新，避免不必要的刷新
    extern screen_id_t current_screen_id;
    if (current_screen_id != SCREEN_HR_RESULT) {
        return;  // 不在目标页面，直接返回
    }
    /* 从SRAM读取最新心率值 */
    ppg_sensor_data_t ppg_data;
    uint8_t latest_hr = 0;
    if (sensor_data_get_ppg(&ppg_data)) {
        latest_hr = ppg_data.hr_value;
    }
    
    if (hr_result_label != NULL) {
        if (hr_final_result == 0) {
            lv_label_set_text(hr_result_label, "Failed");
            lv_obj_set_style_text_color(hr_result_label, lv_palette_main(LV_PALETTE_RED), 0);
            if (hr_result_hint_label != NULL) {
                const char *hint_text;
                switch (hr_fail_reason) {
                    case 1:  hint_text = "Please re-wear the device\nand try again"; break;
                    case 2:  hint_text = "Please keep still\nand try again"; break;
                    default: hint_text = "Please re-wear the device\nand try again"; break;
                }
                lv_label_set_text(hr_result_hint_label, hint_text);
                lv_obj_clear_flag(hr_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
        } else {
            /* 使用SRAM最新值，实现持续更新 */
            uint8_t display_hr = (latest_hr > 0) ? latest_hr : hr_final_result;
            char hr_text[10];
            snprintf(hr_text, sizeof(hr_text), "%d BPM", display_hr);
            lv_label_set_text(hr_result_label, hr_text);
            lv_obj_set_style_text_color(hr_result_label, lv_color_hex(0xffffff), 0);
            if (hr_result_hint_label != NULL) {
                lv_obj_add_flag(hr_result_hint_label, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
}


#if 0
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
    if (hr_result_update_timer_ha != NULL) {
        lv_timer_del(hr_result_update_timer_ha);
    }
    hr_result_update_timer_ha = lv_timer_create(hr_result_update_timer_cb, 1000, NULL);
}
#endif
void create_screen_hr_result(void)
{
    printf("[UI] Enter SCREEN_HR_RESULT\n");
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
    // 根据最终结果显示：0=Failed，>0=心率值
    if (hr_final_result == 0) {
        lv_label_set_text(hr_result_label, "Failed");
        lv_obj_set_style_text_color(hr_result_label, lv_palette_main(LV_PALETTE_RED), 0);
    } else {
        char hr_text[10];
        snprintf(hr_text, sizeof(hr_text), "%d BPM", hr_final_result);
        lv_label_set_text(hr_result_label, hr_text);
        lv_obj_set_style_text_color(hr_result_label, lv_color_hex(0xffffff), 0);
    }
    lv_obj_align(hr_result_label, LV_ALIGN_CENTER, 0, -100);
    lv_obj_set_style_text_font(hr_result_label, &lv_font_montserrat_42, 0); // 使用大字体
    /* 失败提示标签 - 根据失败原因显示不同提示 */
    printf("[HR_RESULT] result=%d, fail_reason=%d\n", hr_final_result, hr_fail_reason);
    hr_result_hint_label = lv_label_create(this_screen);
    lv_obj_set_style_text_color(hr_result_hint_label, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(hr_result_hint_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(hr_result_hint_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(hr_result_hint_label, LV_ALIGN_CENTER, 0, 20);
    if (hr_final_result == 0) {
        const char *hint_text;
        switch (hr_fail_reason) {
            case 1:
                hint_text = "Please re-wear the device\nand try again";
                printf("[HR_RESULT] Show hint: touch lost (not worn)\n");
                break;
            case 2:
                hint_text = "Please keep still\nand try again";
                printf("[HR_RESULT] Show hint: timeout (keep still)\n");
                break;
            default:
                hint_text = "Please re-wear the device\nand try again";
                printf("[HR_RESULT] Show hint: default (reason=%d)\n", hr_fail_reason);
                break;
        }
        lv_label_set_text(hr_result_hint_label, hint_text);
    } else {
        lv_label_set_text(hr_result_hint_label, "");
        lv_obj_add_flag(hr_result_hint_label, LV_OBJ_FLAG_HIDDEN);
        printf("[HR_RESULT] Hide hint label (valid result)\n");
    }
     // Add button 'Finish'
    hr_result_finish_btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(hr_result_finish_btn);
    lv_obj_align(hr_result_finish_btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中
    lv_obj_t * img_btn = lv_img_create(hr_result_finish_btn);
    lv_img_set_src(img_btn, &btn_black);
    lv_obj_t * btn_txt = lv_label_create(hr_result_finish_btn);
    lv_label_set_text(btn_txt, "Finish");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);
    //Bind btn and btn id together
    set_btn_id(hr_result_finish_btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(hr_result_finish_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    // 创建定时器，每1000毫秒更新一次心率值
    if (hr_result_update_timer_ha != NULL) {
        lv_timer_del(hr_result_update_timer_ha);
    }
    hr_result_update_timer_ha = lv_timer_create(hr_result_update_timer_cb, 1000, NULL);
}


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

     //��Blood Oxygen��
     lv_obj_t * label= lv_label_create(this_screen); //2
     lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
     lv_obj_set_style_text_font(label,  &lv_font_montserrat_48, 0);
      lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
     lv_obj_align(label, LV_ALIGN_CENTER,  0, 0);
     lv_label_set_text(label, "Blood\nOxygen");

   // ����ͼƬ��ť
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // ����Ĭ�ϺͰ���״̬��ͼƬ
    lv_obj_set_style_bg_img_src(btn, &btn_blue, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &btn_blue,  LV_STATE_PRESSED | LV_PART_MAIN);

    // ���ð�ť��С����ͼƬ�ߴ�һ�£�
    lv_obj_set_size(btn, 320, 112); // ����ʵ��ͼƬ�ߴ����

    // ���밴ť��������У�
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 130);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Measure");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // ʹ�ô�����
    lv_obj_center(btn_txt);

#ifndef USE_SIMULATOR
    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);

	lv_obj_add_event_cb(btn, start_spo2_measure_simulation, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
#endif
}
#endif
void create_screen_spo2_start(void)
{
    printf("[UI] Enter SCREEN_SPO2_START\n");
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
    lv_obj_set_style_text_font(txt1, &lv_font_montserrat_42, 0); // ʹ�ô�����


    lv_obj_t * txt2 = lv_label_create(this_screen);
    lv_label_set_text(txt2, "  Measuring\nBlood Oxygen");
    lv_obj_align(txt2, LV_ALIGN_CENTER, 0, -20);

    lv_obj_set_style_text_color(txt2, lv_color_hex(0xaaaaaa), 0);
    lv_obj_set_style_text_font(txt2, &lv_font_montserrat_36, 0); // ʹ�ô�����

    spo2_measuring_remain_label = lv_label_create(this_screen);
    lv_label_set_text(spo2_measuring_remain_label, "");
    lv_obj_set_style_text_color(spo2_measuring_remain_label, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(spo2_measuring_remain_label, &lv_font_montserrat_36, 0); // 使用大字体
    lv_obj_align(spo2_measuring_remain_label, LV_ALIGN_CENTER, 0, 100);

#ifndef USE_SIMULATOR
    // ������ʱ�������Ѫ��ֵ������⵽��Чֵʱ��ת�������Ļ
    spo2_measuring_timer = lv_timer_create(spo2_measurement_check_timer_cb, 1000, this_screen);  // ÿ1����һ��
	lv_timer_pause(spo2_measuring_timer);
#endif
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

    // ��PPG��������ȡ����Ѫ��ֵ
   // extern uint8_t pah831x_get_latest_spo2_value(void);
   // uint8_t latest_spo2 = pah831x_get_latest_spo2_value();

    spo2_result_label = lv_label_create(this_screen);
/*
    // �����ȡ����Чֵ��ʹ�ã�������ʾ0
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
    lv_obj_set_style_text_font(spo2_result_label, &lv_font_montserrat_42, 0); // ʹ�ô�����

    lv_obj_t * txt2 = lv_label_create(this_screen);
    lv_label_set_text(txt2, "Blood Oxygen");
    lv_obj_align(txt2, LV_ALIGN_CENTER, 0, 20);

    lv_obj_set_style_text_color(txt2, lv_color_hex(0xaaaaaa), 0);
    lv_obj_set_style_text_font(txt2, &lv_font_montserrat_36, 0); // ʹ�ô�����

     // Add button 'Finish'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // �ײ�����

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_black);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "OK");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // ʹ�ô�����
    lv_obj_center(btn_txt);

#ifndef USE_SIMULATOR
    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
#endif
}



void create_screen_spo2_failed(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SPO2_FAILED] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);


	// Icon
    lv_obj_t * icon = lv_img_create(this_screen); //1
    lv_img_set_src(icon,  &cross); // Set the image source
    lv_obj_align(icon, LV_ALIGN_CENTER,  0, -170);


    lv_obj_t * txt2 = lv_label_create(this_screen);
    lv_label_set_text(txt2, "Measure Failed,\nCheck Strap and\nTry Again");
    lv_obj_align(txt2, LV_ALIGN_CENTER, 0, -20);

    lv_obj_set_style_text_color(txt2, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt2, &lv_font_montserrat_36, 0); // ʹ�ô�����
    lv_obj_set_style_text_align(txt2, LV_TEXT_ALIGN_CENTER, 0);

    #if 1
     // Add button 'Try Again'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -40); // �ײ�����

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_red);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Try Again");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // ʹ�ô�����
   // lv_obj_align_to(btn_txt, btn, LV_ALIGN_CENTER, 20, 0);
    lv_obj_center(btn_txt);
#else
     // Add button 'Try Again'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -40); // �ײ�����

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_white);

    // Icon tick
    lv_obj_t * icon_tick = lv_img_create(btn); //1
    lv_img_set_src(icon_tick,  &tick_blk); // Set the image source
    lv_obj_align_to(icon_tick, btn, LV_ALIGN_CENTER, -100, 0);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Normal");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // ʹ�ô�����
    lv_obj_align_to(btn_txt, btn, LV_ALIGN_CENTER, 20, 0);
#endif
#ifndef USE_SIMULATOR
    //Bind btn and btn id together
    set_btn_id(btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
#endif
}

void create_health_screens(void)
{
	 create_screen_health_activity();
	 create_screen_hr_start();
	 create_screen_hr_measuring();
	 create_screen_hr_result();
	 create_screen_spo2_start();
	 create_screen_spo2_measuring();
	 create_screen_spo2_result();
	 create_screen_spo2_failed();

	
}

void start_hr_result_timer(void)
{
    if (hr_result_update_timer_ha == NULL) {
        hr_result_update_timer_ha = lv_timer_create(hr_result_update_timer_cb, 1000, NULL);
    }
}

void stop_hr_result_timer(void)
{
    if (hr_result_update_timer_ha != NULL) {
        lv_timer_del(hr_result_update_timer_ha);
        hr_result_update_timer_ha = NULL;
    }
}
