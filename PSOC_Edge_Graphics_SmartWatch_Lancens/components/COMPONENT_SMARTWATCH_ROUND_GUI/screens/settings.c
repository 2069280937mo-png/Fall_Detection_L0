/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"
#include "main_screens.h"
#include "smartwatch_app.h"
#include "mtb_display_co5300.h"
/*********************
 *     DEFINES
 *********************/


LV_IMAGE_DECLARE(btn_black);
LV_IMAGE_DECLARE(btn_white);
LV_IMAGE_DECLARE(tick_blk);
LV_IMAGE_DECLARE(tick_white);

void set_vol_normal(lv_event_t* e);
void set_vol_mute(lv_event_t* e);
void set_vib_normal(lv_event_t* e); 
void set_vib_strong(lv_event_t* e);
void set_brt_dim(lv_event_t* e);
void set_brt_normal(lv_event_t* e);

typedef enum{
    SETTING_VOL,
    SETTING_VIB,
    SETTING_BRT
} SettingsScrType;

typedef enum{
    VAL_NORMAL,
    VAL_SPECIAL
} SettingsBtnType;

typedef struct{
    SettingsBtnType btn_type;
    char btn_name[10];
} SettingsBtnData;

typedef struct{
    uint8_t page_idx;
    char title[15];
    SettingsBtnData btn_data1;
    SettingsBtnData btn_data2;
    void (*callback1)(lv_event_t* e); 
    void (*callback2)(lv_event_t* e); 
    
} SettingsScrData;

SettingsScrData setting_screens[3] = {
    {0, "Volume"     , {VAL_SPECIAL, "Mute"},  {VAL_NORMAL, ""         }, set_vol_mute, set_vol_normal},
    {1, "Vibration"  , {VAL_NORMAL, ""       },  {VAL_SPECIAL, "Strong"}, set_vib_normal, set_vib_strong},
    {2, "Brightness", {VAL_SPECIAL, "Dim"  },  {VAL_NORMAL, ""         }, set_brt_dim, set_brt_normal},
};

static screen_id_t scr_id_tab[3] = {
                                                                SCREEN_SETTINGS_VOL,
                                                                SCREEN_SETTINGS_VIB,
                                                                SCREEN_SETTINGS_BRT,
};

static uint8_t btn_pos_y[2] = {
                                                    0,
                                                    130

};

static lv_obj_t* circle_array[3];

static void clear_all_ticks( lv_obj_t * scr)
{
    for (uint8_t i = 4; i < 6; i++)
    {
        lv_obj_t* btn = lv_obj_get_child(scr, i);
        if (btn == NULL) continue;
        lv_obj_t* tick = lv_obj_get_child(btn, 1);
        if (tick != NULL)
        {
            lv_obj_add_flag(tick, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void btn_callback(lv_event_t* e)
{
    lv_obj_t * screen = (lv_obj_t *)lv_event_get_user_data(e);
    clear_all_ticks(screen);
    lv_obj_t* btn = lv_event_get_target(e);
    lv_obj_t* tick = lv_obj_get_child(btn, 1);
    if (tick != NULL)
    {
        lv_obj_clear_flag(tick, LV_OBJ_FLAG_HIDDEN);
    }
    
   // if (screen == screens[SCREEN_SETTINGS_BRT]) printf("");
}


void set_vol_normal(lv_event_t* e)
{
	btn_callback(e);
	printf("set_vol_normal\n");
}


void set_vol_mute(lv_event_t* e)
{
	btn_callback(e);
	printf("set_vol_mute\n");
}

void set_vib_normal(lv_event_t* e)
{
	btn_callback(e);
	printf("set_vib_normal\n");
	
}


void set_vib_strong(lv_event_t* e)
{
	btn_callback(e);
	printf("set_vib_strong\n");
}

void set_brt_normal(lv_event_t* e)
{
	btn_callback(e);
	printf("set_brt_normal\n");
	mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(70));
}


void set_brt_dim(lv_event_t* e)
{
	btn_callback(e);
	printf("set_brt_dim\n");
	mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(20));
}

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








static lv_obj_t* create_a_btn(lv_obj_t* parent, SettingsBtnType btn_type, char* btn_name, uint8_t btn_idx)
{
    // Add a button
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, btn_pos_y[btn_idx]); // 底部居中
    lv_obj_t * img_btn = lv_img_create(btn);

    if (btn_type == VAL_NORMAL)
    {
        lv_img_set_src(img_btn, &btn_white);

        // Icon tick
        lv_obj_t * icon_tick = lv_img_create(btn); //1
        lv_img_set_src(icon_tick,  &tick_blk); // Set the image source
        lv_obj_align_to(icon_tick, btn, LV_ALIGN_CENTER, -100, 0);

        lv_obj_t * btn_txt = lv_label_create(btn);
        lv_label_set_text(btn_txt, "Normal");
        lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
        lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_bold_42, 0); // 使用大字体
        lv_obj_align_to(btn_txt, btn, LV_ALIGN_CENTER, 20, 0);
    }
    else
    {
        lv_img_set_src(img_btn, &btn_black);

        // Icon tick
        lv_obj_t * icon_tick = lv_img_create(btn); //1
        lv_img_set_src(icon_tick,  &tick_white); // Set the image source
        lv_obj_align_to(icon_tick, btn, LV_ALIGN_CENTER, -100, 0);
        lv_obj_add_flag(icon_tick, LV_OBJ_FLAG_HIDDEN);


        lv_obj_t * btn_txt = lv_label_create(btn);
        lv_label_set_text(btn_txt, btn_name);
        lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xffffff), 0);
        lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_bold_42, 0); // 使用大字体
        lv_obj_align_to(btn_txt, btn, LV_ALIGN_CENTER, 20, 0);

    }
    return btn;
}

void create_screen_settings(SettingsScrType scr_type)
{
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[scr_id_tab[scr_type]] = this_screen;

    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    create_circle_array(this_screen, setting_screens[scr_type].page_idx);

    lv_obj_t * txt = lv_label_create(this_screen);
    lv_label_set_text(txt, setting_screens[scr_type].title);
    lv_obj_align(txt, LV_ALIGN_CENTER, 0, -150);

    lv_obj_set_style_text_color(txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_set_style_text_align(txt, LV_TEXT_ALIGN_CENTER, 0);


    lv_obj_t* btn1 = create_a_btn(this_screen, setting_screens[scr_type].btn_data1.btn_type, setting_screens[scr_type].btn_data1.btn_name, 0);
    lv_obj_t* btn2 = create_a_btn(this_screen, setting_screens[scr_type].btn_data2.btn_type, setting_screens[scr_type].btn_data2.btn_name, 1);

    set_btn_id(btn1, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(btn1, setting_screens[scr_type].callback1, LV_EVENT_CLICKED, this_screen);

    set_btn_id(btn2, SCREEN_BUTTON_2);
    lv_obj_add_event_cb(btn2, setting_screens[scr_type].callback2, LV_EVENT_CLICKED, this_screen);

    lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
    

}




void create_screen_settings_vol(void)
{
    create_screen_settings(SETTING_VOL);
}

void create_screen_settings_vib(void)
{
    create_screen_settings(SETTING_VIB);
}

void create_screen_settings_brt(void)
{
    create_screen_settings(SETTING_BRT);
}

void create_setting_screens(void)
{
	create_screen_settings_vol();
	create_screen_settings_vib();
	create_screen_settings_brt();
	
	
	
}
