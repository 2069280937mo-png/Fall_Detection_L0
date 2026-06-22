/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"
#include "main_screens.h"
#include "healthwatch_version.h" 
#include "wifi_ui.h"//wifi与UI交互接口层
#include "bt_ui.h"
#include "wifi_service.h"
#include "bq25188.h"
#include "bq27426.h"
#include "smartwatch_app.h"


extern void screen_timeout_timer_stop(void);

/*********************
 *     DEFINES
 *********************/

LV_IMAGE_DECLARE(sta_bat_chg);
LV_IMAGE_DECLARE(sta_bat_grn);
LV_IMAGE_DECLARE(sta_bat_red);
LV_IMAGE_DECLARE(sta_bat_yel);
LV_IMAGE_DECLARE(sta_ble_brk);
LV_IMAGE_DECLARE(sta_ble_grn);
LV_IMAGE_DECLARE(sta_ble_red);
LV_IMAGE_DECLARE(sta_ble_yel);
LV_IMAGE_DECLARE(sta_wifi_brk);
LV_IMAGE_DECLARE(sta_wifi_grn);
LV_IMAGE_DECLARE(sta_wifi_red);
LV_IMAGE_DECLARE(sta_wifi_yel);
LV_IMAGE_DECLARE(low_batt);

LV_IMAGE_DECLARE(wifi_green);
LV_IMAGE_DECLARE(bad_wifi);


LV_IMAGE_DECLARE(btn_black);
LV_IMAGE_DECLARE(but_bel);
LV_IMAGE_DECLARE(but_bel_mute);
LV_IMAGE_DECLARE(shut_down);
LV_IMAGE_DECLARE(btn_start_ota);
LV_IMAGE_DECLARE(btn_turn_off);
LV_IMAGE_DECLARE(off_icon);
LV_IMAGE_DECLARE(btn_start_ota);

lv_obj_t * label_bat_val;
lv_obj_t * label_wifi_val;
lv_obj_t * label_ble_val;

// 全局变量
static lv_obj_t *progress_bar;
static lv_obj_t *status_label;
static lv_timer_t *progress_timer;
static lv_timer_t *wifi_timer_cp = NULL;
int current_progress = 0;
static lv_obj_t *start_btn;
static lv_obj_t *btn_label;
static bool fw_update_done = false;

bool ota_started = false;

typedef enum{
        WEAK,
        MODERATE,
        STRONG,
        EXTRA

} SignalStrength;

#define BROKEN        EXTRA
#define CHARGING    EXTRA
typedef struct{
        int bat_level;
        SignalStrength wifi_strength;
        SignalStrength ble_strength;

} SysStaData;

SysStaData sys_sta_data =  {100, STRONG, STRONG};

SysStaData sys_sta_data_group[6] = {
        {30, STRONG, WEAK},
        {50, WEAK, WEAK},
        {70, MODERATE, WEAK},
        {97, STRONG, STRONG},
        {155, EXTRA, STRONG},
         {255, WEAK, BROKEN},
};


typedef enum {
    BAT,
    WIFI,
    BLE,
    SYS_STA_NBR
} SYS_STA_IDX;

typedef struct{
    lv_obj_t* icon;
    lv_obj_t* val;
} SysItem;

SysItem system_status[SYS_STA_NBR];

const lv_img_dsc_t * img_src[3][4] = {
    {&sta_bat_red, &sta_bat_yel, &sta_bat_grn, &sta_bat_chg},
    {&sta_wifi_red, &sta_wifi_yel, &sta_wifi_grn, &sta_wifi_brk},
    {&sta_ble_red, &sta_ble_yel, &sta_ble_grn, &sta_ble_brk},
};

char* val_strs[4] = {
        "Weak",
        "Moderate",
        "Strong",
        "--"

};

lv_obj_t *btn_alarm;
/* 六轴传感器数据标签 */
lv_obj_t * accel_data_label;
lv_obj_t * status_text_label;
lv_obj_t * rssi_text_label;
lv_obj_t * per_text_label;
lv_obj_t * band_text_label;
lv_obj_t * wifi_status_label;
lv_obj_t * wifi_rssi_label;
lv_obj_t * wifi_per_label;
lv_obj_t * wifi_band_label;
lv_obj_t * wifi_img;
lv_obj_t * wifi_mac_text_label;
lv_obj_t * mqtt_status_text_label;
lv_obj_t * bt_mac_text_label;
lv_obj_t * bt_status_text_label;


char ui_version[] = "UI_Ver:26-05-29A";

static void init_sys_sta(lv_obj_t* icon, lv_obj_t* val, SYS_STA_IDX idx)
{
    system_status[idx].icon = icon;
    system_status[idx].val = val;
}

static int bat_level2grade(int level)
{
    if (level < 30) return WEAK;
    if (level < 80) return MODERATE;
    if (level <= 100) return STRONG;
    return CHARGING;
}

static void refresh_home_screen_warning_icon(SysStaData data)
{
	
	bool show_warning = true;
	if (data.bat_level < 30)
	{
		lv_img_set_src(lo_bat_img, &low_batt); 
	}
	else if (data.wifi_strength == BROKEN)
	{
		lv_img_set_src(lo_bat_img, &sta_wifi_brk); 
	}	
	else if (data.ble_strength == BROKEN)
	{
		lv_img_set_src(lo_bat_img, &sta_ble_brk); 
	}	
	else 
	{
		show_warning = false;
	}
	if (show_warning)
	{
		lv_obj_clear_flag(lo_bat_img, LV_OBJ_FLAG_HIDDEN);
	}
	else 
	{
		lv_obj_add_flag(lo_bat_img, LV_OBJ_FLAG_HIDDEN);
	}
	//lv_img_set_src(lo_bat_img, &low_batt); 
}

static void render_with_sys_data(SysStaData data)
{
        lv_img_set_src(system_status[BAT].icon,  img_src[BAT][bat_level2grade(data.bat_level)]);
        lv_img_set_src(system_status[WIFI].icon,  img_src[WIFI][data.wifi_strength]);
        lv_img_set_src(system_status[BLE].icon,  img_src[BLE][data.ble_strength]);

        char buff[10];
         data.bat_level =  (data.bat_level > 100)? data.bat_level % 100: data.bat_level;
        snprintf(buff, sizeof(buff), "%d%%", data.bat_level);
        lv_label_set_text(system_status[BAT].val,  buff);
        lv_label_set_text(system_status[WIFI].val,  val_strs[data.wifi_strength]);
        lv_label_set_text(system_status[BLE].val,  val_strs[data.ble_strength]);
        
        refresh_home_screen_warning_icon(data);
}


void ui_refresh(uint8_t bat_level)
{
	sys_sta_data.bat_level = bat_level;
	render_with_sys_data(sys_sta_data);
	
}


 static void wifi_timer(lv_timer_t *timer) {

    // wifi数据定时更新数据
    bool network_is_connected = hia_interface_get_network_is_connected();                 
    bool mqtt_is_connected = hia_interface_get_mqtt_is_connected();
    int16_t rssi = 0;
    float per = 0.0f;
    uint8_t band = 0;
    hia_interface_get_wifi_signal_strength(&rssi);
    hia_interface_get_wifi_packet_error_rate(&per);
    hia_interface_get_wifi_band(&band);
    char wifi_mac[18];
    //hia_interface_get_mac(wifi_mac);
    hia_service_get_mac(wifi_mac);
    char bt_mac[18];
    hia_interface_get_bt_mac(bt_mac);
    bool bt_is_connected = hia_interface_get_bt_is_connected();

    char network_status_text[32];
    char mqtt_status_text[32];
    char rssi_text[32];
    char per_text[32];
    char band_text[32];
    char wifi_mac_text[32];
    char bt_mac_text[32];
    char bt_status_text[32];

    snprintf(network_status_text, sizeof(network_status_text), "Wifi Status: %s", network_is_connected ? "Connected" : "Disconnected");
    snprintf(mqtt_status_text, sizeof(mqtt_status_text), "Service Status: %s", mqtt_is_connected ? "Connected" : "Disconnected");
    snprintf(rssi_text, sizeof(rssi_text), "RSSI: %d dBm", rssi);
    snprintf(per_text, sizeof(per_text), "PER: %.2f%%", per);
    snprintf(band_text, sizeof(band_text), "Band: %s", band == 1 ? "2.4G" : (band == 2 ? "5G" : "--"));
    snprintf(wifi_mac_text, sizeof(wifi_mac_text), "wifi mac: %s", wifi_mac);
    snprintf(bt_mac_text, sizeof(bt_mac_text), "bt mac: %s", bt_mac);
    snprintf(bt_status_text, sizeof(bt_status_text), "BT Status: %s", bt_is_connected ? "Connected" : "Disconnected");
    //printf("%s, %s, %s\n", network_status_text, rssi_text, per_text);
    //printf("wifi_mac: %s, bt_mac: %s\n", wifi_mac, bt_mac);

    //wifi连接状态
    lv_label_set_text(status_text_label, network_status_text);
    //RSSI
    lv_label_set_text(rssi_text_label, rssi_text);
    //PER
    lv_label_set_text(per_text_label, per_text);
    lv_label_set_text(band_text_label, band_text);
    lv_label_set_text(wifi_mac_text_label, wifi_mac_text);
    //mqtt连接状态
    lv_label_set_text(mqtt_status_text_label, mqtt_status_text);
    //bluetooth mac
    lv_label_set_text(bt_mac_text_label, bt_mac_text);
    //BT连接状态
    lv_label_set_text(bt_status_text_label, bt_status_text);
    if (network_is_connected)
    {
    		lv_img_set_src(wifi_img, &wifi_green);  
    		sys_sta_data.wifi_strength = STRONG;
    		
    	}
	else
	{
 		lv_img_set_src(wifi_img, &bad_wifi);
 		sys_sta_data.wifi_strength = BROKEN;
 	}
 	
 	sys_sta_data.ble_strength = bt_is_connected?STRONG:BROKEN;
 	
 	render_with_sys_data(sys_sta_data);
  }
  


static void event_handler(lv_event_t* e) {
  //  if (event == LV_EVENT_CLICKED) { // ������¼�
  static int idx = 0;
  if (lv_event_get_code(e) == LV_EVENT_CLICKED)
  {
        //render_with_sys_data(sys_sta_data_group[idx]);

        lv_obj_t *alarm_icon = lv_obj_get_child(btn_alarm, 0);
        if (alarm_icon != NULL)
        {
            if (idx % 2 == 0)
                lv_img_set_src(alarm_icon, &but_bel_mute);
            else
                lv_img_set_src(alarm_icon, &but_bel);
        }

        idx = (idx + 1) % 6;
        
        //test only!!!
      //  if (idx % 2 == 0) turn_on_the_screen();
      //  else              turn_off_the_screen();
        
    }
}
#define ROW0_Y            -120
#define ROW_GAP          75
static int positions[9][2] = {
    {40, ROW0_Y                       },  {100, ROW0_Y}, {-30, ROW0_Y},
    {40,   ROW0_Y + ROW_GAP},  {100,  ROW0_Y + ROW_GAP}, {-30, ROW0_Y + ROW_GAP},
    {40,  ROW0_Y + ROW_GAP * 2}, {100,   ROW0_Y + ROW_GAP * 2}, {-30,   ROW0_Y + ROW_GAP * 2},
};



static lv_obj_t* circle_array[3];
/*
static int current_page_idx = 0;
static int new_page_idx = 1;
static int x_pos[3] = {-30, 0, 30};
static int circle_array_layout[3] = {0, 1, 2};

*/


static void create_circle_array(lv_obj_t* scr, int idx)
{
   for (int i = 0; i <3; i++)
   {
          //3 circles
        lv_obj_t * circle = lv_obj_create(scr);
        if (i == idx)
        {
            lv_obj_set_size(circle, 18, 18);                    // ֱ��10���뾶5��
            lv_obj_set_style_radius(circle, 9, 0);              // Բ��=�뾶���γ���Բ
            lv_obj_set_style_bg_color(circle, lv_color_hex(0xffffff), 0);  //
            /* �������ؼ��޸� */
            lv_obj_set_style_pad_all(circle, 0, 0);           // �Ƴ������ڱ߾�
            lv_obj_clear_flag(circle, LV_OBJ_FLAG_SCROLLABLE); // ���ù�����


        }
        else
        {
            lv_obj_set_size(circle, 10, 10);                    // ֱ��10���뾶5��
            lv_obj_set_style_radius(circle, 5, 0);              // Բ��=�뾶���γ���Բ
            lv_obj_set_style_bg_color(circle, lv_color_hex(0x808080), 0);  // ��ɫ���
        }

        lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);   // ��͸��
        lv_obj_set_style_border_width(circle, 0, 0);
        lv_obj_align(circle, LV_ALIGN_CENTER, -30 + 30 * i, -200);

         circle_array[i] = circle;
   }


}
#if 1
void create_screen_sys_status(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_SYS_STATUS] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    create_circle_array(this_screen, 0);


    // Icon battery

    lv_obj_t * icon_bat = lv_img_create(this_screen); //1
    lv_img_set_src(icon_bat,  &sta_bat_grn); // Set the image source
    lv_obj_align(icon_bat, LV_ALIGN_LEFT_MID, positions[0][0], positions[0][1]);
    //Text
    lv_obj_t * label1= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label1,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label1, LV_TEXT_ALIGN_LEFT, 0);

    lv_label_set_text(label1, "Battery"); //

    lv_obj_set_style_text_color(label1, lv_color_white(), 0);
    lv_obj_align(label1, LV_ALIGN_LEFT_MID, positions[1][0], positions[1][1]);

    label_bat_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_bat_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_bat_val, LV_TEXT_ALIGN_RIGHT, 0);
    init_sys_sta(icon_bat, label_bat_val, BAT);
    // ��ȡʵʱ����ֵ
    uint16_t soc = 100; //bq27426_get_soc();
    char buff[10];
    snprintf(buff, sizeof(buff), "%d%%", soc);
    lv_label_set_text(label_bat_val, buff); //

    // ���ݵ���ֵ���ó�ʼ��ɫ
    if (soc < 20) {
        lv_obj_set_style_text_color(label_bat_val, lv_palette_main(LV_PALETTE_RED), 0);
    } else if (soc < 50) {
        lv_obj_set_style_text_color(label_bat_val, lv_palette_main(LV_PALETTE_YELLOW), 0);
    } else {
        lv_obj_set_style_text_color(label_bat_val, lv_color_hex(0xaaaaaa), 0);
    }
    lv_obj_align(label_bat_val, LV_ALIGN_RIGHT_MID, positions[2][0], positions[2][1]);

    //WiFi
    // Icon Wifi

    lv_obj_t * icon_wifi = lv_img_create(this_screen); //1
    lv_img_set_src(icon_wifi,  &sta_wifi_red); // Set the image source
    lv_obj_align(icon_wifi, LV_ALIGN_LEFT_MID,  positions[3][0], positions[3][1]);

    lv_obj_t * label2= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label2,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label2, LV_TEXT_ALIGN_RIGHT, 0);

    lv_label_set_text(label2, "WiFi"); //

    lv_obj_set_style_text_color(label2, lv_color_white(), 0);
    lv_obj_align(label2, LV_ALIGN_LEFT_MID, positions[4][0], positions[4][1]);

    label_wifi_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_wifi_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_wifi_val, LV_TEXT_ALIGN_RIGHT, 0);

   // lv_label_set_text(label_wifi_val, strength_tab[sys_status.WiFiStrength]); //
    lv_label_set_text(label_wifi_val,"Strong");

    lv_obj_set_style_text_color(label_wifi_val, lv_color_hex(0xaaaaaa), 0);
    lv_obj_align(label_wifi_val, LV_ALIGN_RIGHT_MID, positions[5][0], positions[5][1]);
    init_sys_sta(icon_wifi, label_wifi_val, WIFI);

    // Icon BLE
    lv_obj_t * icon_ble = lv_img_create(this_screen); //1
    lv_img_set_src(icon_ble,  &sta_ble_yel); // Set the image source
   // lv_obj_set_size(icon_bat, 47, 35);
    lv_obj_align(icon_ble, LV_ALIGN_LEFT_MID,  positions[6][0], positions[6][1]);
    lv_obj_t * label3= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label3,  &lv_font_montserrat_bold_42, 0);
    lv_obj_set_style_text_align(label3, LV_TEXT_ALIGN_CENTER, 0);

    lv_label_set_text(label3, "BLE"); //

    lv_obj_set_style_text_color(label3, lv_color_white(), 0);
    lv_obj_align(label3, LV_ALIGN_LEFT_MID, positions[7][0], positions[7][1]);

    label_ble_val= lv_label_create(this_screen); //2
    lv_obj_set_style_text_font(label_ble_val,  &lv_font_montserrat_medium_42, 0);
    lv_obj_set_style_text_align(label_ble_val, LV_TEXT_ALIGN_RIGHT, 0);

   // lv_label_set_text(label_ble_val, strength_tab[sys_status.BleStrength]); //
    lv_label_set_text(label_ble_val, "Strong"); //

    lv_obj_set_style_text_color(label_ble_val, lv_color_hex(0xaaaaaa), 0);
    lv_obj_align(label_ble_val, LV_ALIGN_RIGHT_MID, positions[8][0], positions[8][1]);
    init_sys_sta(icon_ble, label_ble_val, BLE);

    // Add button 'Alarm'
    btn_alarm = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn_alarm);

    lv_obj_align(btn_alarm, LV_ALIGN_BOTTOM_MID, -80, -70); // �ײ�����

    lv_obj_t * img_btn = lv_img_create(btn_alarm);
    lv_img_set_src(img_btn, &but_bel);


    // Add button 'Shut down'
    lv_obj_t* btn_shut_down = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn_shut_down);

    lv_obj_align(btn_shut_down, LV_ALIGN_BOTTOM_MID, 100, -70); //bottom-right

    lv_obj_t * img_btn2 = lv_img_create(btn_shut_down);
    lv_img_set_src(img_btn2, &shut_down);

    
    //Add swiping even for the whole screen
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);


    //Bind btn and btn id together
    set_btn_id(btn_alarm, SCREEN_BUTTON_1);
    set_btn_id(btn_shut_down, SCREEN_BUTTON_2);
    
    lv_obj_add_event_cb(btn_alarm,  event_handler, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(btn_shut_down, HandleButtonPress, LV_EVENT_CLICKED, NULL);

/*
    // �����������¶�ʱ����ÿ5�����һ��
    if (battery_update_timer == NULL) {
        battery_update_timer = lv_timer_create(battery_update_timer_cb, 5000, label_bat_val);
    }
*/
}
#endif


static bool is_on_charging_cradle(void)
{

	if (!charge_is_going_on())
	{
		//lv_label_set_text(status_label, "Please put the watch \non the charging cradle");
		lv_label_set_text(status_label, "Put the watch\non charger");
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


static lv_obj_t* start_btn;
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

static void refresh_ota_status(void)
{
    static bool ota_available = false;
    if (ota_available)
    {
        //lv_label_set_text(status_label, "  Update\nAvailable");
        lv_label_set_text(status_label, "Put the watch\non charger");
        lv_obj_clear_flag(start_btn, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_label_set_text(status_label, "No Software\n    Update\n  Available");
        lv_obj_add_flag(start_btn, LV_OBJ_FLAG_HIDDEN);
    }
    ota_available = !ota_available;
}
void screen_click_cb(lv_event_t* e)
{
    refresh_ota_status();
}


// 模拟OTA进度更新
static void ota_progress_simulator(lv_timer_t *timer) {
    LV_UNUSED(timer);
    
   // printf("-----------------------------------------current_progress = %d\n", current_progress);
	//current_progress += 10;//DEBUG ONLY!!!
    if (current_progress == -1)
    {
        lv_label_set_text(status_label, "Download Failed!");
        if (progress_timer != NULL)
        {
            lv_timer_del(progress_timer); // 停止定时器
            progress_timer = NULL;
        }
        return;
    }
    if(current_progress > 100) {
        current_progress = 100;
        if (progress_timer != NULL)
        {
            lv_timer_del(progress_timer); // 停止定时器
            progress_timer = NULL;
        }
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

#if 0
//#define SIMULATION_ONLY
static void start_btn_event_cb(lv_event_t *e) {
    if (fw_update_done == false)
    {
        bool net_ok = hia_interface_get_network_is_connected();
        bool mqtt_ok = hia_interface_get_mqtt_is_connected();
#ifndef SIMULATION_ONLY  
        if (!net_ok && !mqtt_ok&&!is_on_charging_cradle()&&battery_is_low())  return;
#endif  
        ota_started = true;
        start_ota_simulation();
        
#ifndef SIMULATION_ONLY        
        hia_interface_ota_start_request();
 #endif       
        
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
static void start_btn_event_cb(lv_event_t *e) {
    if (fw_update_done == false)
    {
        bool net_ok = hia_interface_get_network_is_connected();
        bool mqtt_ok = hia_interface_get_mqtt_is_connected();
        //  if (net_ok && mqtt_ok&&is_on_charging_cradle()&&!battery_is_low())  return;
        if (net_ok && mqtt_ok&&is_on_charging_cradle()&&!battery_is_low())
        {
            // printf("[OTA] WDOG_PAUSE\n");
            // /* CM55侧暂停心跳，并通过IPC通知CM33NS暂停看门狗 */
            // watchdog_control_pause_all_cm55();
            /* 停止屏幕关闭倒计时，防止OTA过程中屏幕关闭 */
            screen_timeout_timer_stop();
        }
        else
        {
            printf("[OTA] WARN: NET=%s MQTT=%s\n",
                   net_ok ? "OK" : "NG",
                   mqtt_ok ? "OK" : "NG");
            return;
        }
  
      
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
void create_screen_firmware_update(void){

    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_FIRMWARE_UPDATE] = this_screen;


    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    create_circle_array(this_screen, 1);

    // 创建进度条
    progress_bar = lv_bar_create(this_screen);
    lv_obj_set_size(progress_bar, lv_pct(90), 20);
    lv_obj_align(progress_bar, LV_ALIGN_CENTER, 0, -60);
    lv_bar_set_range(progress_bar, 0, 100);
    lv_bar_set_value(progress_bar, 0, LV_ANIM_OFF);

    // 设置进度条样式
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x34495e), LV_PART_MAIN);
    lv_obj_set_style_radius(progress_bar, 10, LV_PART_MAIN);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x3498db), LV_PART_INDICATOR);
    lv_obj_set_style_radius(progress_bar, 10, LV_PART_INDICATOR);



    // ����״̬��ǩ
    status_label = lv_label_create(this_screen);
    lv_label_set_text(status_label, "  Update\nAvailable");
   // lv_label_set_text(status_label, "Put the watch\n  on charger");
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_color(status_label, lv_color_white(), 0);
    lv_obj_align(status_label, LV_ALIGN_CENTER, 0, -30);

    // ������ʼ��ť
    start_btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(start_btn);

    lv_obj_align(start_btn, LV_ALIGN_BOTTOM_MID, 0, -70); // �ײ�����

    lv_obj_t * img_btn = lv_img_create(start_btn);
    lv_img_set_src(img_btn, &btn_start_ota);
    lv_obj_add_event_cb(start_btn, start_btn_event_cb, LV_EVENT_CLICKED, NULL);
  // lv_obj_add_event_cb(start_btn,  screen_click_cb, LV_EVENT_CLICKED, NULL);
        
    //Add swiping even for the whole screen
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);



}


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

    // TURN OFF
    lv_obj_t* label = lv_label_create(this_screen);
    lv_label_set_text(label, "  Turn Off?");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

   // ����ͼƬ��ť
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // ����Ĭ�ϺͰ���״̬��ͼƬ
    lv_obj_set_style_bg_img_src(btn, &btn_turn_off, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, &btn_turn_off,  LV_STATE_PRESSED | LV_PART_MAIN);


    // ���ð�ť��С����ͼƬ�ߴ�һ�£�
    lv_obj_set_size(btn, 320, 112); // ����ʵ��ͼƬ�ߴ����

    // ���밴ť��������У�
    lv_obj_align(btn,  LV_ALIGN_BOTTOM_MID, 0, -70); // �ײ�����
/*
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Shut\nDown");
    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // ʹ�ô�����
    lv_obj_center(btn_txt);
*/

#ifndef USE_SIMULATOR
    //Bind SCREEN_TYPE3_BUTTON to btn
    set_btn_id(btn, SCREEN_BUTTON_1);
	lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
#endif


}

void create_screen_device_info_scroll(void)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_DEVICE_INFO_SCROLL] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	create_circle_array(this_screen, 2);

    //Firmware Version
    lv_obj_t * firmware_version_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(firmware_version_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(firmware_version_label, lv_color_white(), 0);
    char firmware_version_str[80];
    snprintf(firmware_version_str, sizeof(firmware_version_str), "FW: %s", get_version());
    lv_label_set_text(firmware_version_label, firmware_version_str);
    lv_obj_align(firmware_version_label, LV_ALIGN_LEFT_MID, 20, -170);

    //Build Time
    lv_obj_t * build_time_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(build_time_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(build_time_label, lv_color_white(), 0);
    char build_time_str[80];
    snprintf(build_time_str, sizeof(build_time_str), "Build: %s %s", __DATE__, __TIME__);
    lv_label_set_text(build_time_label, build_time_str);
    lv_obj_align(build_time_label, LV_ALIGN_LEFT_MID, 20, -150);

    //Version
    lv_obj_t * version_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(version_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(version_label, lv_color_white(), 0);
    lv_label_set_text(version_label, ui_version);
    lv_obj_align(version_label, LV_ALIGN_LEFT_MID, 20, -130);

    //Accelerometer Data
    accel_data_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(accel_data_label, &lv_font_montserrat_14, 0);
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
    lv_obj_set_style_text_font(status_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(status_text_label, lv_color_white(), 0);
    lv_label_set_text(status_text_label, network_status_text);
    lv_obj_align(status_text_label, LV_ALIGN_LEFT_MID, 20, -70);
    //RSSI
    rssi_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(rssi_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(rssi_text_label, lv_color_white(), 0);
    lv_label_set_text(rssi_text_label, rssi_text);
    lv_obj_align(rssi_text_label, LV_ALIGN_LEFT_MID, 20, -50);
    //PER
    per_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(per_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(per_text_label, lv_color_white(), 0);
    lv_label_set_text(per_text_label, per_text);
    lv_obj_align(per_text_label, LV_ALIGN_LEFT_MID, 20, -30);
    //Band
    band_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(band_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(band_text_label, lv_color_white(), 0);
    lv_label_set_text(band_text_label, "Band: --");
    lv_obj_align(band_text_label, LV_ALIGN_LEFT_MID, 20, -10);
    //wifi mac
    wifi_mac_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(wifi_mac_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(wifi_mac_text_label, lv_color_white(), 0);
    lv_label_set_text(wifi_mac_text_label, "wifi mac: ");  
    lv_obj_align(wifi_mac_text_label, LV_ALIGN_LEFT_MID, 20, 10);
    //mqtt服务连接状态
    mqtt_status_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(mqtt_status_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(mqtt_status_text_label, lv_color_white(), 0);
    lv_label_set_text(mqtt_status_text_label, mqtt_status_text);
    lv_obj_align(mqtt_status_text_label, LV_ALIGN_LEFT_MID, 20, 30);
    //bt mac
    bt_mac_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(bt_mac_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bt_mac_text_label, lv_color_white(), 0);
    lv_label_set_text(bt_mac_text_label, "bt mac: ");  
    lv_obj_align(bt_mac_text_label, LV_ALIGN_LEFT_MID, 20, 50);

    //bt status
    bt_status_text_label = lv_label_create(this_screen);
    lv_obj_set_style_text_font(bt_status_text_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bt_status_text_label, lv_color_white(), 0);
    lv_label_set_text(bt_status_text_label, "BT Status: ");  
    lv_obj_align(bt_status_text_label, LV_ALIGN_LEFT_MID, 20, 70);

    //Create an 1s timer
    if (wifi_timer_cp != NULL) {
        lv_timer_del(wifi_timer_cp);
    }
    wifi_timer_cp = lv_timer_create(wifi_timer, 2000, NULL);

	//Add swiping even for the whole screen
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);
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



void create_control_panel_screens(void)
{
	create_screen_sys_status();
	create_screen_firmware_update();
	create_screen_power_off();
	create_screen_device_info_scroll();
	
	
}
