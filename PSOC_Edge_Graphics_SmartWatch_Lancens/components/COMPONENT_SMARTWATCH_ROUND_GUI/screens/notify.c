/*********************
 *      INCLUDES
 *********************/
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "ui.h"
#include "main_screens.h"


LV_IMAGE_DECLARE(btn_white);
LV_IMAGE_DECLARE(del_circle);
LV_IMAGE_DECLARE(bell);
LV_IMAGE_DECLARE(done);
LV_IMAGE_DECLARE(red_batt);
LV_IMAGE_DECLARE(red_ok);
LV_IMAGE_DECLARE(bad_wifi);
LV_IMAGE_DECLARE(btn_read);
LV_IMAGE_DECLARE(red_batt);
LV_IMAGE_DECLARE(bad_wifi);
LV_IMAGE_DECLARE(tick);
LV_IMAGE_DECLARE(done);
LV_IMAGE_DECLARE(white_ok);
LV_IMAGE_DECLARE(view);
LV_IMAGE_DECLARE(bat_red);
LV_IMAGE_DECLARE(btn_red);
LV_IMAGE_DECLARE(wifi_green);
LV_IMAGE_DECLARE(btn_green);
LV_IMAGE_DECLARE(btn_black);
LV_IMAGE_DECLARE(icon_watch);
LV_IMAGE_DECLARE(double_excl);



#define MAX_LEN_CIRCLE_ARR   10
const uint32_t color_list[2] = {0x000000, 0xffffff};
typedef enum{
    BLACK,
    WHITE,
} BtnTxtColor;

typedef struct {
    int available;
    int x;
    int y;
    lv_img_dsc_t * pic_src;
 } ScrIconData;

   typedef struct {
    int available;
    int x;
    int y;
    char* text;
 } ScrTextData;

    typedef struct {
    int available;
    int x;
    int y;
    lv_img_dsc_t * pic_src_deault;
    lv_img_dsc_t * pic_src_pressed;
    char* text;
    BtnTxtColor btn_txt_color;

 } ScrBtnData;

 typedef struct {
    ScrIconData top_icon_data;
    ScrTextData mid_text_data;
    ScrBtnData bottom_btn_data;

 } ScrLayOutTypeNotify;
 char txt_5_2_a[30] = "Drink water";
const ScrLayOutTypeNotify screen_layout_5_2_a = {
            {1,0,-150,&bell},
            {1,0,0,txt_5_2_a},
            {1,0,150, &btn_white, &btn_white,"Done", BLACK},

};
char txt_5_2_b[30] = "Message";
const ScrLayOutTypeNotify screen_layout_5_2_b = {
            {1,0,-150,&bell},
            {1,0,0,txt_5_2_b},
            {1,0,150, &btn_white, &btn_white,"Done",BLACK},
};


char txt_5_3[30] = "Connection\nLost";
const ScrLayOutTypeNotify screen_layout_5_3 = {
            {1,0,-150,&bad_wifi},
            {1,0,0,txt_5_3},
            {1,0,150, &btn_red, &btn_red,"OK",WHITE},
};
char txt_5_4[30] = "5 Hours of\nBattery\nLeft";
const ScrLayOutTypeNotify screen_layout_5_4 = {
            {1,0,-150,&red_batt},
            {1,0,0,txt_5_4},
            {1,0,150, &btn_red, &btn_red,"OK",WHITE},
};


char txt_5_4_b[30] = " 20% of\n Battery Left  ";
const ScrLayOutTypeNotify screen_layout_5_4_b = {
            {1,0,-150,&bat_red},
            {1,0,0,txt_5_4_b},
            {1,0,150, &btn_red, &btn_red,"OK",WHITE},
};

char txt_5_4_c[30] = " 5% of Battery\nLeft  ";
const ScrLayOutTypeNotify screen_layout_5_4_c = {
            {1,0,-150,&bat_red},
            {1,0,0,txt_5_4_c},
            {1,0,150, &btn_red, &btn_red,"OK",WHITE},
};


char txt_5_5[30] = "Connection\nRegained";
const ScrLayOutTypeNotify screen_layout_5_5 = {
            {1,0,-150,&wifi_green},
            {1,0,0,txt_5_5},
            {1,0,130, &btn_green, &btn_green,"OK",BLACK},
};

char txt_5_6_a[30] = "Open Your\nDoor?";
const ScrLayOutTypeNotify screen_layout_5_6_a = {
            {1,0,-150,&double_excl},
            {1,0,0,txt_5_6_a},
            {1,0,130, &btn_green, &btn_green,"Unlock",BLACK},
};

char txt_5_6_b[30] = "Door\nUnlocked";
const ScrLayOutTypeNotify screen_layout_5_6_b = {
            {1,0,-150,&tick},
            {1,0,0,txt_5_6_b},
            {1,0,130, &btn_black, &btn_black,"OK",WHITE},
};
char txt_5_7[30] = "New Update\nAvailabled";
const ScrLayOutTypeNotify screen_layout_5_7 = {
            {1,0,-150,&icon_watch},
            {1,0,0,txt_5_7},
            {1,0,130, &btn_green, &btn_green,"OK",BLACK},
};


 const ScrLayOutTypeNotify notify_screen_data_frames[] = {
             screen_layout_5_2_a,
             screen_layout_5_2_b,
             screen_layout_5_4,
             screen_layout_5_3,
             screen_layout_5_4_b,
             screen_layout_5_4_c,
             screen_layout_5_5,
             screen_layout_5_6_b,
             screen_layout_5_6_a,
             screen_layout_5_7,
 };


static lv_obj_t* circle_array[MAX_LEN_CIRCLE_ARR];

uint8_t nbr_of_circle = 7;
uint8_t idx_selected_circle = 2;


static void create_circle_array(lv_obj_t* scr, int idx)
{
   for (int i = 0; i <nbr_of_circle; i++)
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
        lv_obj_align(circle, LV_ALIGN_LEFT_MID, 50 + 30 * i, -200);

         circle_array[i] = circle;
   }


}

void refresh_cirle_array_next(void)
{
    for (uint8_t i = 0; i < nbr_of_circle; i++)
    {
        if (i == idx_selected_circle)
        {
            lv_obj_set_size(circle_array[i], 18, 18);                    // ֱ��10���뾶5��
            lv_obj_set_style_radius(circle_array[i], 9, 0);              // Բ��=�뾶���γ���Բ
            lv_obj_set_style_bg_color(circle_array[i], lv_color_hex(0xffffff), 0);  //
        }
        else
        {
            lv_obj_set_size(circle_array[i], 10, 10);                    // ֱ��10���뾶5��
            lv_obj_set_style_radius(circle_array[i], 5, 0);              // Բ��=�뾶���γ���Բ
            lv_obj_set_style_bg_color(circle_array[i], lv_color_hex(0x808080), 0);  //
        }
    }
}


void delete_all_notify_records(void)
{
    lv_obj_t * p = screens[SCREEN_NOTIFY];
    if (p == NULL) return;
    uint32_t cnt = lv_obj_get_child_cnt(p);
    if (cnt < 2) return;

    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t * child = lv_obj_get_child(p, i);
        lv_obj_update_flag(child, LV_OBJ_FLAG_HIDDEN, i != cnt - 2);
    }
    lv_obj_t * txt = lv_obj_get_child(p, cnt - 2);
    lv_label_set_text(txt, "No New \nNotifications");
}

void show_all_notify_children(void)
{
    lv_obj_t * p = screens[SCREEN_NOTIFY];
    if (p == NULL) return;
    uint32_t cnt = lv_obj_get_child_cnt(p);
    if (cnt < 2) return;

    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t * child = lv_obj_get_child(p, i);
        lv_obj_clear_flag(child, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_t * txt = lv_obj_get_child(p, cnt - 2);
    lv_label_set_text(txt, "Drink water");

    idx_selected_circle = 0;
    nbr_of_circle  = 7;
    refresh_cirle_array_next();
}

void delete_a_notify_record(void)
{
    if (nbr_of_circle == 1)
    {
        delete_all_notify_records();
        return;
    }
    nbr_of_circle--;

    lv_obj_add_flag(circle_array[nbr_of_circle], LV_OBJ_FLAG_HIDDEN);

    if (idx_selected_circle >= nbr_of_circle)
    {
        idx_selected_circle--;
    }
    refresh_cirle_array_next();

}

void switch_to_next_notify_passed(void)
{
    if (idx_selected_circle >=  nbr_of_circle - 1)
    {
		printf("goto_screen(SCREEN_5_2_A); \n ");

		goto_screen(SCREEN_5_2_A);
		return;
	} 
    idx_selected_circle = idx_selected_circle + 1;
    refresh_cirle_array_next();

}

void switch_to_previous_notify_passed(void)
{
    if (idx_selected_circle == 0) return;
    idx_selected_circle = idx_selected_circle - 1;
    refresh_cirle_array_next();

}

#if 0
 void create_screen_notify_passed(void)
 {
	lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_NOTIFY] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    create_circle_array(this_screen, 0);

	// ========== 添加按钮 ==========
	lv_obj_t *btn0 = lv_btn_create(this_screen);
	lv_obj_remove_style_all(btn0);
	
	lv_obj_align(btn0, LV_ALIGN_LEFT_MID, 360, -200);
	
	// 按钮图片
	lv_obj_t *img_btn0 = lv_img_create(btn0);
	lv_img_set_src(img_btn0, &del_circle);
	lv_obj_center(img_btn0);  // 图片在按钮中居中

    // Add button 'Done'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // �ײ�����

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_white);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Done");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // ʹ�ô�����
    lv_obj_center(btn_txt);

    set_btn_id(btn0, SCREEN_BUTTON_2);
    set_btn_id(btn, SCREEN_BUTTON_1);


    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);


    //Add swiping event for the screen
   	//lv_obj_add_event_cb(slide_area, ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);
   	lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_ALL, NULL);


 }
 
 #endif

 
 #if 0
 
 // ✅ 回调（超简单！）
static void screen_swiping_cb(lv_event_t * e)
{
    //lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
    lv_obj_t * target = lv_event_get_target(e);
    // ✅✅✅ 关键！只处理 black_container 的事件！
    if(target != black_container) {
		printf("wrong target\n");
        return;  // ✅ btn0、圆点、txt、btn 全部过滤！
    }
    	lv_event_code_t event_code = lv_event_get_code(e);
	lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
	printf("screen swiped! event_code:%d     swip_dir:%d\n", event_code, dir);
    
    if(dir == LV_DIR_LEFT)  {printf("← 左滑\n"); goto_screen(SCREEN_5_2_A);}
    if(dir == LV_DIR_RIGHT) {printf("→ 右滑\n"); goto_screen(SCREEN_5_2_B);}
   // if(dir == LV_DIR_UP)    printf("↑ 上滑\n");
  //
   // if(dir == LV_DIR_DOWN)  printf("↓ 下滑\n");
}

 
 void create_screen_notify_passed(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_NOTIFY] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    // ✅✅✅ 圆点放在顶部（this_screen上，y<150区域）
    create_circle_array(this_screen, 0);

    // ✅✅✅ btn0放在顶部（this_screen上，y<150区域）
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);
    lv_obj_align(btn0, LV_ALIGN_LEFT_MID, 360, -200);  // ✅ 原位置不变
    
    lv_obj_t *img_btn0 = lv_img_create(btn0);
    lv_img_set_src(img_btn0, &del_circle);
    lv_obj_center(img_btn0);

    // ✅✅✅ 创建黑色容器（从y=150开始，占满剩余区域）
    black_container = lv_obj_create(this_screen);
    lv_obj_set_size(black_container, lv_disp_get_hor_res(NULL), 
                    lv_disp_get_ver_res(NULL) - 150);
    lv_obj_set_style_bg_color(black_container, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(black_container, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(black_container, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(black_container, 0, LV_PART_MAIN);
    lv_obj_align(black_container, LV_ALIGN_BOTTOM_LEFT, 0, 0);  // ✅ 贴底部

    // ✅✅✅ 文字标签和Done按钮放在 black_container 上
    lv_obj_t *txt = lv_label_create(black_container);
    lv_label_set_text(txt, "Drink water");
    lv_obj_align(txt, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_color(txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_align(txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t *btn = lv_btn_create(black_container);
    lv_obj_remove_style_all(btn);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70);

    lv_obj_t *img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_white);

    lv_obj_t *btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Done");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0);
    lv_obj_center(btn_txt);

    set_btn_id(btn0, SCREEN_BUTTON_2);
    set_btn_id(btn, SCREEN_BUTTON_1);

    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);

    // ✅✅✅ 大胆用 GESTURE！只监听 black_container
    lv_obj_add_event_cb(black_container, screen_swiping_cb, 
                        LV_EVENT_ALL, NULL);
}
#endif

void event_screen_swiping(lv_event_t * e);

void create_screen_notify_passed(void)
{
    lv_obj_t * this_screen = lv_obj_create(NULL);
    screens[SCREEN_NOTIFY] = this_screen;
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

   create_circle_array(this_screen, 0);

    // Add button 'del circle'
   // Add button 'del circle'
    lv_obj_t *btn0 = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn0);

  /*
    lv_obj_align(btn0, LV_ALIGN_BOTTOM_MID, 0, -180); // 底部居中

    lv_obj_t * img_btn0 = lv_img_create(btn0);
    lv_img_set_src(img_btn0, &btn_red);
    lv_obj_t * btn_txt0 = lv_label_create(btn0);
    lv_label_set_text(btn_txt0, "Delete");
    lv_obj_set_style_text_color(btn_txt0, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(btn_txt0, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt0);
    */

    lv_obj_align(btn0,  LV_ALIGN_LEFT_MID, 300, -200);

    lv_obj_t * img_btn0 = lv_img_create(btn0);
    lv_img_set_src(img_btn0, &del_circle);


    lv_obj_t * txt = lv_label_create(this_screen);
    lv_label_set_text(txt, "Drink water");
    lv_obj_align(txt, LV_ALIGN_CENTER, 0, -80);

    lv_obj_set_style_text_color(txt, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_text_font(txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_set_style_text_align(txt, LV_TEXT_ALIGN_CENTER, 0);

    // Add button 'Done'
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); // 底部居中

    lv_obj_t * img_btn = lv_img_create(btn);
    lv_img_set_src(img_btn, &btn_white);

    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Done");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x0), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    set_btn_id(btn0, SCREEN_BUTTON_2);
    set_btn_id(btn, SCREEN_BUTTON_1);


    lv_obj_add_event_cb(btn0, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);
    // ✅✅✅ 现在 black_container 可以自由监听了！
    lv_obj_add_event_cb(this_screen, ui_event_screen_swiping, LV_EVENT_GESTURE, NULL);
}

// ✅✅✅ 简单的滑动检测
void event_screen_swiping(lv_event_t * e)
{
    static lv_point_t last_point = {0, 0};
    
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_PRESSED) {
        lv_indev_get_point(lv_indev_get_act(), &last_point);
    }
    else if(code == LV_EVENT_RELEASED) {
        lv_point_t cur_point;
        lv_indev_get_point(lv_indev_get_act(), &cur_point);
        
        int16_t diff_x = cur_point.x - last_point.x;
        int16_t diff_y = cur_point.y - last_point.y;
        
        if(llabs(diff_x) > 50 && llabs(diff_x) > llabs(diff_y) * 2) {
            if(diff_x > 0) printf("→ 右滑\n");
            else printf("← 左滑\n");
        }
    }
    else if(code == LV_EVENT_SCROLL) {
        lv_indev_t * indev = lv_indev_get_act();
        lv_point_t vect;
        lv_indev_get_vect(indev, &vect);
        
        if(llabs(vect.x) > 20) {
            if(vect.x > 0) printf("→ 右滑\n");
            else printf("← 左滑\n");
        }
    }
}




 #define OFFSET_OF_NOTIFY_SCREENS   SCREEN_5_2_A
 #define IDX_IN_DATA_FRAME_LIST(id)   id - OFFSET_OF_NOTIFY_SCREENS
#define create_screen_pair create_screen_notify_present
 void create_screen_notify_present(int id)
 {
     ScrLayOutTypeNotify scr_layout = notify_screen_data_frames[IDX_IN_DATA_FRAME_LIST(id)];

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

    //Create a button
    lv_obj_t *btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(btn);

    // Set image source for btn
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_deault, LV_PART_MAIN);
    lv_obj_set_style_bg_img_src(btn, scr_layout.bottom_btn_data.pic_src_pressed, LV_STATE_PRESSED | LV_PART_MAIN);


    //Button Size
    lv_obj_set_size(btn, SCREEN_TYPE1_BUTTON_SIZE); // ����ʵ��ͼƬ�ߴ����

    //Alignment
   // lv_obj_align(btn, LV_ALIGN_CENTER, scr_layout.bottom_btn_data.x, 100);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -70); 

    lv_obj_t * btn_txt = lv_label_create(btn);

    lv_label_set_text(btn_txt, scr_layout.bottom_btn_data.text);

    lv_obj_set_style_text_align(btn_txt, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_set_style_text_color(btn_txt, lv_color_hex(color_list[scr_layout.bottom_btn_data.btn_txt_color]), 0);

    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_42, 0); // ʹ�ô�����
    lv_obj_center(btn_txt);
    set_btn_id(btn, SCREEN_BUTTON_1);


    //Add a click event to btn
    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL);


    //Bind SCREEN_CLICK to this_screen
    set_btn_id(this_screen, SCREEN_CLICK);

    //Add swiping event for the screen
   	lv_obj_add_event_cb(this_screen,  ui_event_screen_swiping, LV_EVENT_ALL, NULL);

 }


void create_notify_screens(void)
{
    create_screen_notify_passed();
    create_screen_notify_present(SCREEN_5_2_A);
    create_screen_notify_present(SCREEN_5_2_B);
    create_screen_notify_present(SCREEN_5_3);
    create_screen_notify_present(SCREEN_5_4);
    create_screen_notify_present(SCREEN_5_4_B);
    create_screen_notify_present(SCREEN_5_4_C);
    create_screen_notify_present(SCREEN_5_5);
    create_screen_notify_present(SCREEN_5_6_A);
    create_screen_notify_present(SCREEN_5_6_B);
    create_screen_notify_present(SCREEN_5_7);

}
