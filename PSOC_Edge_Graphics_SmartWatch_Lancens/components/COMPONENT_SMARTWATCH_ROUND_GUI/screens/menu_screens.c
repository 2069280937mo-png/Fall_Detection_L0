/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"
#include "notify.h"
#include "settings.h"

#include "main_screens.h"
//#include "screen_manager.h"
//#include "../fall_screen/fall_screen.h"
//#include "notify.h"


void leave_and_goto_screen(ButtonData * data, screen_id_t target_screen_id);

LV_IMAGE_DECLARE(hlth_act);
LV_IMAGE_DECLARE(settings);
LV_IMAGE_DECLARE(ntf);
LV_IMAGE_DECLARE(bld_oxg);
LV_IMAGE_DECLARE(weather);

 typedef struct{
    lv_img_dsc_t * icon_src;
    screen_id_t targetScreen;
    void (*action)();
} MenuLine;

const MenuLine menu_page[] = {

        {&hlth_act, SCREEN_HEALTH_ACTIVITY, load_step_count},
        {&settings, SCREEN_SETTINGS_VOL, NULL},
        {&ntf, SCREEN_NOTIFY , refresh_cirle_array_next},
   //     {&bld_oxg, SCREEN_HOME, NULL},
        {&weather, SCREEN_WEATHER, NULL},
};


void handle_menu_btn(lv_event_t *e)
{
        lv_obj_t *btn = lv_event_get_target(e);  // ��ȡ�����¼��İ�ť
	    ButtonData *data = lv_obj_get_user_data(btn);  // ��ȡ����������
	    if (data != NULL && menu_page[data->btn_id].action != NULL)
             menu_page[data->btn_id].action();
	  //  ButtonAction action = buttonActions[current_screen_id][data->btn_id];
	    printf("Breeze:                                      button %d has been pressed\n", data->btn_id);

        leave_and_goto_screen(data, menu_page[data->btn_id].targetScreen);
}

void create_menu_screen(void)
 {
        lv_obj_t * this_screen = lv_obj_create(NULL);
        screens[SCREEN_MENU] = this_screen;

        lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

        // 1. ������������
        lv_obj_t * container = lv_obj_create(this_screen);
        lv_obj_set_style_bg_opa(container, LV_OPA_TRANSP, 0);
        lv_obj_set_size(container, 380, 440);
        lv_obj_align(container, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_style_bg_color(container, lv_color_black(), 0);
         lv_obj_set_style_border_width(container, 0, 0);
        lv_obj_set_scroll_dir(container, LV_DIR_VER); // ��ֱ����
        lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);


       for (int i = 0; i < 4; i ++) {
            // ��һ�У���ɫ��

            // Create a button
            lv_obj_t *btn1 = lv_btn_create(container);
            lv_obj_remove_style_all(btn1);

            // ����Ĭ�ϺͰ���״̬��ͼƬ
            lv_obj_set_style_bg_img_src(btn1, menu_page[i].icon_src, LV_PART_MAIN);
            lv_obj_set_style_bg_img_src(btn1, menu_page[i].icon_src, LV_STATE_PRESSED | LV_PART_MAIN);
            lv_obj_set_size(btn1, 320, 112);
             lv_obj_align(btn1, LV_ALIGN_TOP_MID,  0, 20 + i * 120);

             set_btn_id(btn1, i);
            //Add a click event to btn
            lv_obj_add_event_cb(btn1, handle_menu_btn, LV_EVENT_CLICKED, NULL);


        }

	//lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);
 }

