/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"
#include "main_screens.h"

extern lv_obj_t* home_screen;


/**********************
 *  DECLARATIONS
 **********************/
//Weather
LV_IMAGE_DECLARE(sunny);
LV_IMAGE_DECLARE(cloudy);
LV_IMAGE_DECLARE(rainy);
LV_IMAGE_DECLARE(snowy);
LV_IMAGE_DECLARE(umbrella);
//LV_IMAGE_DECLARE(small_rect_black_button);

/**********************
 *  STATIC VARIABLES
 **********************/
const lv_img_dsc_t *weather_icon_list[]  = {
    &sunny,
    &cloudy,
    &rainy,
    &snowy,
};

static uint8_t weather_cnt = 0;

typedef struct{
    weather_t weather_id;
    int temperature;
    char hour[6];
} TemperatureHourly;

typedef struct{
    weather_t weather_id;
    int temperature;
    char day[6];
} TemperatureDaily;

typedef struct {
    char weather_name[8];
    weather_t weather_id;
    char temperature[10];
    char temp_range[16];
    int rain_chance;
    TemperatureHourly temp_f[4];
    TemperatureDaily temp_d_f[5];

} WeatherData;

WeatherData weather_data =
{
    "Sunny",
     SUNNY,
     "82",
     "64-84  \u00B0F",
     5,
    {
            {SUNNY,  82, "7 am"},
            {SNOWY, 20, "11 am"},
            {CLOUDY,69, "3 pm"},
            {RAINY,    52, "8 pm"},
    },
    {
            {SUNNY,  82, "Today"},
            {RAINY,    52, "Tue"},
            {SNOWY, 20, "Wed"},
            {CLOUDY,69, "Thu"},
            {SNOWY, 25, "Fri"},
    }
 };




static lv_obj_t* circle_array[3];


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
void create_screen_weather(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL); // Create an LVGL screen object not attached to the current lv_scr_act().
    screens[SCREEN_WEATHER] = this_screen;

    // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	create_circle_array(this_screen, 0);

    // weather_name

    lv_obj_t *label_weather_name = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_weather_name, &lv_font_montserrat_bold_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_weather_name, lv_color_white(), 0);
     lv_label_set_text(label_weather_name, weather_data.weather_name);
    lv_obj_align(label_weather_name, LV_ALIGN_CENTER, -100, 50); // 向上偏移30像素


     // Chance of rain/snow
    char rain_chance_text[8];
    snprintf(rain_chance_text, sizeof(rain_chance_text), "%d%%", weather_data.rain_chance);
    lv_obj_t *label_rain_chance = lv_label_create(this_screen);//6
    lv_obj_set_style_text_font(label_rain_chance, &lv_font_montserrat_bold_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_rain_chance, lv_color_white(), 0);
     lv_label_set_text(label_rain_chance, rain_chance_text);
    lv_obj_align(label_rain_chance, LV_ALIGN_CENTER, 80, -150); // 向上偏移30像素

    //umbrella
     lv_obj_t * umbrella_icon = lv_img_create(this_screen);
     lv_img_set_src(umbrella_icon, &umbrella);
     lv_obj_align(umbrella_icon, LV_ALIGN_CENTER,  150, -150);

    //Temperature
    lv_obj_t *label_temp = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_temp, &lv_font_montserrat_extrabold92, 0); // 使用大字体
    lv_obj_set_style_text_color(label_temp, lv_color_white(), 0);
    lv_label_set_text(label_temp, weather_data.temperature);
    lv_obj_align(label_temp, LV_ALIGN_CENTER, -100, -40); // 向上偏移30像素
    //°F
    lv_obj_t *label_F = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_F, &lv_font_montserrat_bold_42, 0); // 使用小字体
    lv_obj_set_style_text_color(label_F, lv_color_white(), 0);
    lv_label_set_text(label_F, " \u00B0F");
    lv_obj_align(label_F, LV_ALIGN_CENTER, -20, -25); // 向上偏移30像素

   //Temperature Range
    lv_obj_t * label_temp_range = lv_label_create(this_screen);
    lv_obj_set_style_text_font(label_temp_range, &lv_font_montserrat_medium_42, 0); // 使用大字体
    lv_obj_set_style_text_color(label_temp_range, lv_color_hex(0xAAAAAA), 0); // 灰色
    lv_label_set_text(label_temp_range, weather_data.temp_range);
    lv_obj_align(label_temp_range, LV_ALIGN_CENTER, 100, 50);// 向上偏移30像素


    //weather_icon

    lv_obj_t *weather_icon = lv_img_create(this_screen);
    lv_img_set_src(weather_icon, weather_icon_list[ weather_data.weather_id]);
    lv_obj_align(weather_icon, LV_ALIGN_CENTER,  -100, -150);
    
    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);




}



//
void create_screen_weather_details(void)
{
    // Create an LVGL screen object not attached to the current lv_scr_act().
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_WEATHER_DETAILS] = this_screen;

    // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	create_circle_array(this_screen,1);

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
        lv_obj_align(label_temp_list[i], LV_ALIGN_CENTER, -75, -120 + 60 * i); // 向上偏移30像素

    }


    lv_obj_t *label_hour_list[4];
    for (int i = 0; i < 4; i++)
    {
        label_hour_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_hour_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_hour_list[i], lv_color_white(), 0);
        lv_label_set_text(label_hour_list[i], weather_data.temp_f[i].hour);
        lv_obj_align(label_hour_list[i], LV_ALIGN_CENTER, 100, -120 + 60 * i);// 向上偏移30像素
    }


    //weather_icon_lis
     lv_obj_t *weather_icons[4];
     for (int i = 0; i < 4; i++)
     {
          weather_icons[i] = lv_img_create(this_screen);
         lv_img_set_src(weather_icons[i], weather_icon_list[ weather_data.temp_f[i].weather_id]);
         lv_obj_align(weather_icons[i], LV_ALIGN_CENTER,  -160, -120 + i * 60);
     }

    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}

void create_screen_weather_details_plus(void)
 {


    // Create an LVGL screen object not attached to the current lv_scr_act().
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_WEATHER_DETAILS_PLUS] = this_screen;

    // Add a background image
    lv_obj_t *bg_img = lv_img_create(this_screen);  //0

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    create_circle_array(this_screen, 2);

    lv_obj_t *label_temp_list[5];
    char temp_txt[10];
    for (int i = 0; i < 5; i++)
    {

        snprintf(temp_txt, sizeof(temp_txt),  "%d \u00B0F",\
                           weather_data.temp_f[i].temperature);

        label_temp_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_temp_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_temp_list[i], lv_color_white(), 0);
        lv_label_set_text(label_temp_list[i], temp_txt);
        lv_obj_align(label_temp_list[i], LV_ALIGN_CENTER, -75, -120 + 60 * i); // 向上偏移30像素

    }


    lv_obj_t *label_day_list[5];
    for (int i = 0; i < 5; i++)
    {
        label_day_list[i] = lv_label_create(this_screen);//6
        lv_obj_set_style_text_font(label_day_list[i], &lv_font_montserrat_36, 0); // 使用大字体
        lv_obj_set_style_text_color(label_day_list[i], lv_color_white(), 0);
        lv_label_set_text(label_day_list[i], weather_data.temp_d_f[i].day);
        lv_obj_align(label_day_list[i], LV_ALIGN_CENTER, 100, -120 + 60 * i);// 向上偏移30像素
    }


    //weather_icon_lis
     lv_obj_t *weather_icons[5];
     for (int i = 0; i < 5; i++)
     {
          weather_icons[i] = lv_img_create(this_screen);
         lv_img_set_src(weather_icons[i], weather_icon_list[ weather_data.temp_f[i].weather_id]);
         lv_obj_align(weather_icons[i], LV_ALIGN_CENTER,  -160, -120 + i * 60);
     }

     lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

}


 void create_weather_screens(void)
 {
	 create_screen_weather();
	 create_screen_weather_details();		
	 create_screen_weather_details_plus();
 }
