
/**
 * @file fall_screen.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
 #include <stdlib.h>
#include <stdio.h>
//#include <unistd.h>
//#include "lvgl/lvgl.h"
//#include <time.h>
#include "fall_screen.h"
#include "main_screens.h"
#include "assets.h"

/**********************
 *  DECLARATIONS
 **********************/

//LV_IMAGE_DECLARE(blk_watch);
//LV_IMAGE_DECLARE(blk_watch_frm);
LV_IMAGE_DECLARE(fall);

LV_IMAGE_DECLARE(call);
//LV_IMAGE_DECLARE(btn_end_call);
LV_IMAGE_DECLARE(btn_black);

#if 0
LV_IMAGE_DECLARE(call_sos0);
LV_IMAGE_DECLARE(call_sos1);
LV_IMAGE_DECLARE(call_sos2);
LV_IMAGE_DECLARE(call_sos3);
/*
LV_IMAGE_DECLARE(call_sos4);
LV_IMAGE_DECLARE(call_sos5);
LV_IMAGE_DECLARE(call_sos6);
LV_IMAGE_DECLARE(call_sos7);
LV_IMAGE_DECLARE(call_sos8);
LV_IMAGE_DECLARE(call_sos9);*/

LV_IMAGE_DECLARE(call_sos_n3);
LV_IMAGE_DECLARE(call_sos_n2);
LV_IMAGE_DECLARE(call_sos_n1);
LV_IMAGE_DECLARE(call_sos10);
#endif
/**********************
 *   GLOBAL VARIABLES
 **********************/
lv_obj_t *fall_screen;
lv_timer_t *auto_dial_timer;
lv_timer_t *emergency_trigger_timer;
lv_obj_t *indicator;
lv_obj_t *emergency_trigger_indicator;
lv_timer_t *emergency_triggering_timer;
lv_timer_t *emergency_triggered_timer;

uint32_t seconds_count = 0;
uint32_t emergency_triggered_seconds_count = 0;

uint8_t test_seconds_count = 0;
lv_timer_t *calling_timer;
static lv_timer_t *test_calling_timer = NULL;

//extern int clicked_btn_id;
//extern lv_obj_t * auto_dial_img;


/**********************
 *   STATIC VARIABLES
 **********************/
static int auto_dial_cnt = 0;

static int emergency_trigger_cnt = 0;
#if 0
static const lv_img_dsc_t *bar_frames[] = {
    &call_sos0,
    &call_sos1,
    &call_sos2,
    &call_sos3,
    /*
    &call_sos4,
    &call_sos5,
    &call_sos6,
    &call_sos7,
    &call_sos8,
    &call_sos9,
    */
    &call_sos_n3,  //31~4
    &call_sos_n2, //32~5
    &call_sos_n1,
    &call_sos10,
};

static const lv_img_dsc_t *bar_frames[] = {
    &call_sos0,
    &call_sos1,
    &call_sos2,
    &call_sos3,
    /*
    &call_sos4,
    &call_sos5,
    &call_sos6,
    &call_sos7,
    &call_sos8,
    &call_sos9,*/

};
#endif

static int32_t red_percent = 30;
static lv_timer_t * animation_timer = NULL;

static lv_obj_t * rect;
/**********************
 *   GLOBAL FUNCTIONS
 **********************/
 void start_call_sos(void)
 {
   clean_up_and_start_calling();
   goto_screen(SCREEN_CALLING_SOS);	

 }
/*
     Callback for auto_dial_timer: show progress bar of
     10 s count-down before auto-dialing, if there is no response
     from user for 10 seconds, start auto-dialing
*/

void auto_dial_count_down_cb(lv_timer_t *timer) {

   auto_dial_cnt++;   //0~34
   printf("dial_cnt: %d\n", auto_dial_cnt);
   if (auto_dial_cnt > 34)
   {

       clean_up_and_start_calling();
       goto_screen(SCREEN_CALLING_SOS);

   }
   else
   {
        uint32_t width = (320 * auto_dial_cnt) / 34;;
        if (width < 40) width = 40;

        lv_obj_set_width(indicator, width);
     //   lv_obj_set_x(indicator, 0); // 始终左对齐
      //  lv_obj_invalidate(indicator); // 强制重绘
       /*
       if (auto_dial_cnt <= 3)
       {
           lv_img_set_src(auto_dial_img, bar_frames[auto_dial_cnt]);

       }
       else if  (auto_dial_cnt >= 31)
       {
            lv_img_set_src(auto_dial_img, bar_frames[auto_dial_cnt - 27]);
       }
      else
      {
          printf("dial_cnt3: %d\n", auto_dial_cnt);
          lv_obj_set_size(rect, (int)((auto_dial_cnt - 3) * 11) , 160);
          printf("dial_cnt3--: %d\n", auto_dial_cnt);
      }
        */
   }



}



void start_auto_dial_prepare(void)
{
   auto_dial_timer = lv_timer_create(auto_dial_count_down_cb, 300, NULL);
   //printf("auto_dial_timer created\n");
}

void del_auto_dial_timer(void)
{
    auto_dial_cnt = 0;
  //  lv_img_set_src(auto_dial_img, bar_frames[auto_dial_cnt]);

    //lv_obj_set_size(rect, 0, 160);

    if (auto_dial_timer != NULL)
    {
        lv_timer_pause(auto_dial_timer);
        lv_timer_del(auto_dial_timer);
    }
}


void del_emergency_trigger_timer(void)
{
    emergency_trigger_cnt = 0;
    if (emergency_trigger_timer != NULL)
    {
        lv_timer_pause(emergency_trigger_timer);
        lv_timer_del(emergency_trigger_timer);
        emergency_trigger_timer = NULL;
    }
}

 void start_answer_call(void)
 {
   del_emergency_trigger_timer();
   if (emergency_triggered_timer != NULL) {
       lv_timer_resume(emergency_triggered_timer);
   }
   goto_screen(SCREEN_EMERGENCY_TRIGGERED);	

 }
 
void del_emergency_triggered_timer(void)
{
    printf("lv_timer_pause(emergency_triggered_timer);\n");
    emergency_triggered_seconds_count = 0;
    if (emergency_triggered_timer != NULL)
    {
        lv_timer_pause(emergency_triggered_timer);
        lv_timer_del(emergency_triggered_timer);
        emergency_triggered_timer = NULL;
    }
}
/*
     Callback for auto_dial_timer: show progress bar of
     10 s count-down before auto-dialing, if there is no response
     from user for 10 seconds, start auto-dialing
*/

void emergency_trigger_count_down_cb(lv_timer_t *timer) {

   emergency_trigger_cnt++;   //0~34

   if (emergency_trigger_cnt > 68)
   {

		start_answer_call();

   }
   else
   {
        uint32_t width = ((320 * emergency_trigger_cnt) / 34) % 320;
        if (width < 40) width = 40;

        lv_obj_set_width(emergency_trigger_indicator, width);
 
   
   }



}

void start_emergency_trigger_timer(void)
{
   emergency_trigger_timer = lv_timer_create(emergency_trigger_count_down_cb, 300, NULL);
}


/**********************
 *   STATIC FUNCTIONS
 **********************/
/*
static void tap_event_fall_screen_cb(lv_event_t *e) {

    switch_screen();
}
*/
static lv_obj_t * create_base_fall_screen(void)
 {
     lv_obj_t * scr = lv_obj_create(NULL);
     lv_obj_set_size(scr, lv_disp_get_hor_res(NULL), lv_disp_get_ver_res(NULL));
     return scr;
 }

 void test_cb(lv_event_t *e) {
    goto_screen(SCREEN_CALLING_SOS);
 }
 
 
 static void add_red_border(lv_obj_t * screen) 
 {

    // 创建覆盖整个屏幕的矩形对象  
    lv_obj_t *border = lv_obj_create(screen);  
    lv_obj_set_size(border, 368, 448);  // 100%宽高  
    lv_obj_align(border, LV_ALIGN_CENTER, 9, -32);
      
    // 设置边框属性  
    lv_obj_set_style_border_color(border, lv_color_hex(0x440000), LV_STATE_DEFAULT);  // 红色边框  
    lv_obj_set_style_border_width(border, 10, LV_STATE_DEFAULT);  // 边框宽度5像素  
    lv_obj_set_style_radius(border, 56, LV_STATE_DEFAULT);  // 圆角半径20像素  
      
    // 确保边框在顶层显示  
    lv_obj_set_style_bg_opa(border, LV_OPA_TRANSP, 0);  // 透明填充  
    lv_obj_clear_flag(border, LV_OBJ_FLAG_CLICKABLE);  // 不可交互  
      
    // 刷新显示  
   // lv_obj_invalidate(border);  
}


void create_screen_fall(void)
 {
        lv_obj_t *this_screen = lv_obj_create(NULL);

        screens[SCREEN_FALL] = this_screen;
        
	    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
		lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
		
		add_red_border(this_screen);
		
		lv_obj_t *fall_img = lv_img_create(this_screen);
        lv_img_set_src(fall_img, &fall); // 设置图片源
        lv_obj_align(fall_img, LV_ALIGN_TOP_MID, 0, 30);
         // 创建圆角按钮容器
        lv_obj_t *dial_btn = lv_btn_create(this_screen);
        
        lv_obj_remove_style_all(dial_btn);
        lv_obj_align(dial_btn, LV_ALIGN_BOTTOM_MID, 0, -280); // 居中
        
    	lv_obj_t * dial_btn_img = lv_img_create(dial_btn);
    	lv_img_set_src(dial_btn_img, &btn_red);
    	
        
        /*
        lv_obj_set_size(dial_btn, 320, 112);
        lv_obj_set_style_radius(dial_btn, 32, 0); // 统一圆角
        lv_obj_set_style_bg_color(dial_btn, lv_color_hex(0xFF0000), 0);
        lv_obj_set_style_bg_opa(dial_btn, LV_OPA_COVER, 0);*/

        // 创建动态进度指示器（初始位置在左侧）
        indicator = lv_obj_create(dial_btn);
        lv_obj_set_size(indicator, 40, 108); // 初始宽度50%
        lv_obj_set_style_radius(indicator, 32, LV_PART_MAIN); // 左侧圆角
        lv_obj_set_style_bg_color(indicator, lv_color_hex(0x550000), 0); // 红色
        lv_obj_set_style_clip_corner(indicator, true, 0); // 启用圆角裁剪
        lv_obj_align(indicator, LV_ALIGN_TOP_LEFT, 0, 0);  // 相对于父容器左上角对齐
      //  lv_obj_set_width(indicator, 60);


       lv_obj_t * text = lv_label_create(dial_btn);
       lv_obj_set_style_text_color(text, lv_color_hex(0xFFFFFF), 0);
       lv_obj_set_style_text_font(text, &lv_font_montserrat_48, 0);
       lv_obj_center(text);
       lv_label_set_text(text, "Need Help");



   //I'm OK Button
    lv_obj_t * cancel_btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(cancel_btn);
    lv_obj_t * img = lv_img_create(cancel_btn);
    lv_img_set_src(img, &btn_white);

     lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -100); // 底部居中
     
    lv_obj_t * btn_txt = lv_label_create(cancel_btn);
    lv_label_set_text(btn_txt, "I'm OK");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0x000000), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);


    set_btn_id(dial_btn, SCREEN_BUTTON_1);
    lv_obj_add_event_cb(dial_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // 绑定点击事件


    set_btn_id(cancel_btn, SCREEN_BUTTON_2);
    lv_obj_add_event_cb(cancel_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // 绑定点击事件


 }
 

void create_screen_triggering_emergency(void)
{
    lv_obj_t *this_screen = lv_obj_create(NULL);

    screens[SCREEN_TRIGGERING_EMERGENCY] = this_screen;
    
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
	
	add_red_border(this_screen);

    lv_obj_t * text_sos = lv_label_create(this_screen);
    lv_obj_set_style_text_color(text_sos, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_text_font(text_sos, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(text_sos, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(text_sos, "SOS");
  //  lv_obj_set_style_text_color(text_sos, lv_color_red(), 0);
    lv_obj_align(text_sos, LV_ALIGN_CENTER, 0, -150);
    
    lv_obj_t * text_center = lv_label_create(this_screen);
    lv_obj_set_style_text_color(text_center, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(text_center, &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_align(text_center, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(text_center, "Triggering\nEmergency");
  //  lv_obj_set_style_text_color(text_sos, lv_color_red(), 0);
    lv_obj_align(text_center, LV_ALIGN_CENTER, 0, -30);
   
     // 创建圆角按钮容器
    lv_obj_t *dial_btn = lv_btn_create(this_screen);
    
    lv_obj_remove_style_all(dial_btn);
    lv_obj_align(dial_btn, LV_ALIGN_BOTTOM_MID, 0, -100); // 居中
    
    	lv_obj_t * dial_btn_img = lv_img_create(dial_btn);
    	lv_img_set_src(dial_btn_img, &btn_red);

    // 创建动态进度指示器（初始位置在左侧）
    emergency_trigger_indicator = lv_obj_create(dial_btn);
    lv_obj_set_size(emergency_trigger_indicator, 40, 108); // 初始宽度50%
    lv_obj_set_style_radius(emergency_trigger_indicator, 32, LV_PART_MAIN); // 左侧圆角
    lv_obj_set_style_bg_color(emergency_trigger_indicator, lv_color_hex(0x550000), 0); // 红色
    lv_obj_set_style_clip_corner(emergency_trigger_indicator, true, 0); // 启用圆角裁剪
    lv_obj_align(emergency_trigger_indicator, LV_ALIGN_TOP_LEFT, 0, 0);  // 相对于父容器左上角对齐


   lv_obj_t * text = lv_label_create(dial_btn);
   lv_obj_set_style_text_color(text, lv_color_hex(0xFFFFFF), 0);
   lv_obj_set_style_text_font(text, &lv_font_montserrat_42, 0);
   lv_obj_center(text);
   lv_label_set_text(text, "Request Help");

   //emergency_triggering_timer = lv_timer_create(calling_timer_cb, 1000, NULL); 


/*
    set_btn_id(dial_btn, SCREEN_FALL_BUTTON_CALL_SOS);
    lv_obj_add_event_cb(dial_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // 绑定点击事件


    set_btn_id(cancel_btn, SCREEN_FALL_BUTTON_IM_OK);
    lv_obj_add_event_cb(cancel_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // 绑定点击事件
*/

 }

#if 0
void create_screen_fall(void)
 {

    lv_obj_t *this_screen = lv_obj_create(NULL);

    screens[SCREEN_FALL] = this_screen;

    printf("Creating screnn_fall\n");
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);
    // 2. ��ӱ���ͼƬ
    #if 0
    lv_obj_t *bg_img = lv_img_create(this_screen);
  //  lv_img_set_src(bg_img, &watch); // ����ͼƬԴ
    lv_img_set_src(bg_img, &blk_watch_frm); // ����ͼƬԴ
    lv_obj_align(bg_img, LV_ALIGN_CENTER, 0, 0);
#endif
    lv_obj_t *fall_img = lv_img_create(this_screen);
  //  lv_img_set_src(bg_img, &watch); // ����ͼƬԴ
    lv_img_set_src(fall_img, &fall); // ����ͼƬԴ
    lv_obj_align(fall_img, LV_ALIGN_TOP_MID, 0, 130);



    // Call SOS Button
    lv_obj_t * dial_btn = lv_btn_create(this_screen);

    lv_obj_remove_style_all(dial_btn);  // �Ƴ�����Ĭ����ʽ����������߿�
    lv_obj_align(dial_btn, LV_ALIGN_BOTTOM_MID, 0, -280); // �ײ�����

   auto_dial_img = lv_img_create(dial_btn);
  // lv_img_set_src(auto_dial_img, &call_sos0);

   //For test only
    rect = lv_obj_create(dial_btn);
    lv_obj_set_size(rect, 0, 160);
    lv_obj_set_style_radius(rect, 0, 0);
    lv_obj_align(rect, LV_ALIGN_LEFT_MID, 34, 2);
   lv_obj_set_style_bg_color(rect, lv_color_hex(0x6F1D11), 0);  //(0x7A052C), 0);
   lv_obj_set_style_border_width(rect, 0, 0);
   //

   lv_obj_t * text = lv_label_create(dial_btn);
   lv_obj_set_style_text_color(text, lv_color_hex(0xFFFFFF), 0);
   lv_obj_set_style_text_font(text, &lv_font_montserrat_48, 0);
   lv_obj_center(text);
   lv_label_set_text(text, "Call SOS");



   //I'm OK Button
    lv_obj_t * cancel_btn = lv_btn_create(this_screen);
    lv_obj_remove_style_all(cancel_btn);
    lv_obj_t * img = lv_img_create(cancel_btn);
    lv_img_set_src(img, &btn_black);//&im_ok);

     lv_obj_align(cancel_btn, LV_ALIGN_BOTTOM_MID, 0, -100); // �ײ�����


    set_btn_id(dial_btn, SCREEN_FALL_BUTTON_CALL_SOS);
    lv_obj_add_event_cb(dial_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // �󶨵���¼�


    set_btn_id(cancel_btn, SCREEN_FALL_BUTTON_IM_OK);
    lv_obj_add_event_cb(cancel_btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // �󶨵���¼�

}
#endif





static void update_calling_time_display(void)
{
    if (screens[SCREEN_CALLING_SOS] == NULL) return;

    uint32_t minutes = seconds_count / 60;
    uint32_t seconds = seconds_count % 60;

    char time_str[6]; // "MM:SS\0" ��Ҫ 6 �ֽ�
    snprintf(time_str, sizeof(time_str), "%02lu:%02lu", minutes, seconds);

    lv_obj_t *time_label = lv_obj_get_child(screens[SCREEN_CALLING_SOS], 2);
    if (time_label == NULL) return;
    lv_label_set_text(time_label, time_str);
}

static void update_emergency_triggered_time_display(void)
{
    if (screens[SCREEN_EMERGENCY_TRIGGERED] == NULL) return;

    uint32_t minutes = emergency_triggered_seconds_count / 60;
    uint32_t seconds = emergency_triggered_seconds_count % 60;

    char time_str[6]; // "MM:SS\0" ��Ҫ 6 �ֽ�
    snprintf(time_str, sizeof(time_str), "%02lu:%02lu", minutes, seconds);

    lv_obj_t *time_label = lv_obj_get_child(screens[SCREEN_EMERGENCY_TRIGGERED], 2);
    if (time_label == NULL) return;
    lv_label_set_text(time_label, time_str);
}

static void calling_timer_cb(lv_timer_t *timer) {
    seconds_count++;
    update_calling_time_display();
}


static void emergency_triggered_timer_cb(lv_timer_t *timer) {
    emergency_triggered_seconds_count++;
    update_emergency_triggered_time_display();
}

static void test_calling_timer_cb(lv_timer_t *timer) {
    if (test_seconds_count > 0)
    {
        printf("test_seconds_count = %d\n", test_seconds_count);
        test_seconds_count--;
        if (test_seconds_count == 0)
        {
           if (screens[SCREEN_CALLING_SOS] == NULL) return;
           lv_obj_t *label = lv_obj_get_child(screens[SCREEN_CALLING_SOS], 1);
           if (label == NULL) return;
           lv_label_set_text(label, "Emergency");
           lv_obj_align(label, LV_ALIGN_CENTER, 0, -80);

           label = lv_obj_get_child(screens[SCREEN_CALLING_SOS], 2);
           if (label == NULL) return;
           lv_obj_clear_flag(label, LV_OBJ_FLAG_HIDDEN);

           lv_timer_resume(calling_timer);

        }
    }
}

void reset_calling_sos_screen(void)
{
    if (screens[SCREEN_CALLING_SOS] == NULL) return;
    lv_obj_t *label = lv_obj_get_child(screens[SCREEN_CALLING_SOS], 1);
    if (label == NULL) return;
    lv_label_set_text(label, "  Calling\nEmergency");
    lv_obj_align(label, LV_ALIGN_CENTER, 0, -50);

    label = lv_obj_get_child(screens[SCREEN_CALLING_SOS], 2);
    if (label == NULL) return;
    lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
    if (calling_timer != NULL)
    {
        lv_timer_del(calling_timer);
        calling_timer = NULL;
    }
    if (test_calling_timer != NULL)
    {
        lv_timer_del(test_calling_timer);
        test_calling_timer = NULL;
    }
    seconds_count = 0;
    test_seconds_count = 0;
}

void reset_emergency_triggered_screen(void)
{
    if (emergency_triggered_timer != NULL)
    {
        lv_timer_pause(emergency_triggered_timer);
    }
    emergency_triggered_seconds_count = 0;
}

static void test_btn_event_cb(lv_event_t *e)
{

}



// calling_sos_screen
void create_screen_calling_sos(void) {
    // Create an LVGL screen object not attached to the current lv_scr_act().
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_CALLING_SOS] = this_screen;
 
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

    //Call icon
    lv_obj_t *call_img = lv_img_create(this_screen); //1
    lv_img_set_src(call_img, &call); // ����ͼƬԴ
    lv_obj_align(call_img, LV_ALIGN_CENTER, 0, -180);

    // Label:     Calling SOS
    lv_obj_t *sos_label = lv_label_create(this_screen);//2
    lv_obj_set_style_text_font(sos_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(sos_label, lv_color_white(), 0);
    lv_label_set_text(sos_label, "  Calling\nEmergency");
    lv_obj_align(sos_label, LV_ALIGN_CENTER, 0, -50);

    // Label:    Timer for call
    lv_obj_t *tm_label = lv_label_create(this_screen);//3
    lv_obj_set_style_text_font(tm_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(tm_label,  lv_color_hex(0xAAAAAA), 0); //Gray

    lv_label_set_text(tm_label, "00:00");
    lv_obj_align(tm_label, LV_ALIGN_CENTER, 0, -10);
    lv_obj_add_flag(tm_label, LV_OBJ_FLAG_HIDDEN);


    // Add button FOR TEST ONLY
    lv_obj_t *btn = lv_btn_create(this_screen);//4
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -100); // �ײ�����

    lv_obj_t * img = lv_img_create(btn);
    lv_img_set_src(img, &btn_red);// &btn_end_call);
    
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "End Call");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    set_btn_id(btn, SCREEN_CALLING_SOS_BUTTON_CANCEL);

    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // �󶨵���¼�
    
    //brz 2025-11-20
    //	lv_obj_add_event_cb(this_screen,  HandleScreenLongPressRelease, LV_EVENT_RELEASED, NULL);


     if (test_calling_timer != NULL) {
         lv_timer_del(test_calling_timer);
     }
     test_calling_timer = lv_timer_create(test_calling_timer_cb, 1000, NULL); // 1����

     if (calling_timer != NULL) {
         lv_timer_del(calling_timer);
     }
     calling_timer = lv_timer_create(calling_timer_cb, 1000, NULL); // 1����
     lv_timer_pause(calling_timer);

}

void create_screen_emergency_triggered(void)
{
    // Create an LVGL screen object not attached to the current lv_scr_act().
    lv_obj_t *this_screen = lv_obj_create(NULL);
    screens[SCREEN_EMERGENCY_TRIGGERED] = this_screen;
 
    lv_obj_set_style_bg_color(this_screen, lv_color_black(), LV_PART_MAIN);  
	lv_obj_set_style_bg_opa(this_screen, LV_OPA_COVER, LV_PART_MAIN);

	add_red_border(this_screen);

    lv_obj_t * text_sos = lv_label_create(this_screen);
    lv_obj_set_style_text_color(text_sos, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_text_font(text_sos, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_align(text_sos, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(text_sos, "SOS");
  //  lv_obj_set_style_text_color(text_sos, lv_color_red(), 0);
    lv_obj_align(text_sos, LV_ALIGN_CENTER, 0, -150);



    // Label:    Timer for call
    lv_obj_t *tm_label = lv_label_create(this_screen);//3
    lv_obj_set_style_text_font(tm_label, &lv_font_montserrat_42, 0);
    lv_obj_set_style_text_color(tm_label, lv_color_white(), 0); 

    lv_label_set_text(tm_label, "00:00");
    lv_obj_align(tm_label, LV_ALIGN_CENTER, 0, -60);
   // lv_obj_add_flag(tm_label, LV_OBJ_FLAG_HIDDEN);

    // Label:     Calling SOS
    lv_obj_t *sos_label = lv_label_create(this_screen);//2
    lv_obj_set_style_text_font(sos_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(sos_label, lv_color_hex(0xC6C6CC), 0); //Gray
    lv_label_set_text(sos_label, "until alarm sent");
    lv_obj_align(sos_label, LV_ALIGN_CENTER, 0, 10);
    
    // Add button FOR TEST ONLY
    lv_obj_t *btn = lv_btn_create(this_screen);//4
    lv_obj_remove_style_all(btn);

    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -100); // �ײ�����

    lv_obj_t * img = lv_img_create(btn);
    lv_img_set_src(img, &btn_black);// &btn_end_call);
    
    lv_obj_t * btn_txt = lv_label_create(btn);
    lv_label_set_text(btn_txt, "Cancel");
    lv_obj_set_style_text_color(btn_txt, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(btn_txt, &lv_font_montserrat_48, 0); // 使用大字体
    lv_obj_center(btn_txt);

    set_btn_id(btn, SCREEN_BUTTON_1);

    lv_obj_add_event_cb(btn, HandleButtonPress, LV_EVENT_CLICKED, NULL); // �󶨵���¼�
    
    //brz 2025-11-20
    //	lv_obj_add_event_cb(this_screen,  HandleScreenLongPressRelease, LV_EVENT_RELEASED, NULL);


    // lv_timer_create(test_calling_timer_cb, 1000, NULL); // 1����

     emergency_triggered_timer = lv_timer_create(emergency_triggered_timer_cb, 1000, NULL); // 1����
     lv_timer_pause(emergency_triggered_timer);

}


void create_fall_screens(void)
{
    create_screen_calling_sos();
    printf("create_screen_calling_sos... OK\n");
//    create_fall_screen();
}

/*
#include "lvgl.h"

// �洢��ǰ��ɫ����ı�����0~100��
static int32_t red_percent = 30;
static lv_timer_t * animation_timer = NULL;

// �Զ�����ƻص�����
static void btn_draw_event_cb(lv_event_t * e) {
    lv_obj_t * btn = lv_event_get_target(e);
    lv_obj_draw_part_dsc_t * dsc = lv_event_get_draw_part_dsc(e);

    if (dsc->part == LV_PART_MAIN) {
        // ��ȡ��ť����ʹ�С
        lv_area_t coords;
        lv_obj_get_coords(btn, &coords);
        int32_t width = lv_area_get_width(&coords);

        // ���㵱ǰ�ֽ���λ��
        int32_t split_pos = coords.x1 + (width * red_percent / 100);

        // ������ࣨ��ɫ��
        lv_area_t left_area = coords;
        left_area.x2 = split_pos;
        dsc->rect_dsc.bg_color = lv_palette_main(LV_PALETTE_RED);
        dsc->rect_dsc.radius = lv_obj_get_style_radius(btn, 0);
        lv_draw_rect(dsc->draw_ctx, dsc->rect_dsc, &left_area);

        // �����Ҳࣨ��ɫ��
        lv_area_t right_area = coords;
        right_area.x1 = split_pos + 1;
        dsc->rect_dsc.bg_color = lv_palette_main(LV_PALETTE_GREEN);
        lv_draw_rect(dsc->draw_ctx, dsc->rect_dsc, &right_area);
    }
}

// ��ʱ���ص���ÿ�����Ӻ�ɫ����10%
static void timer_cb(lv_timer_t * timer) {
    red_percent += 10; // ���Ӻ�ɫ����

    // ���°�ť��ʾ�������ػ棩
    lv_obj_invalidate(lv_scr_act());

    // �����ɫ����������ť��ֹͣ��ʱ��
    if (red_percent >= 100) {
        lv_timer_del(timer);
        animation_timer = NULL;
    }
}

// ������ť����������
static void create_split_color_button(void) {
    // ������ť
    lv_obj_t * btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn, 200, 50);
    lv_obj_center(btn);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_add_event_cb(btn, btn_draw_event_cb, LV_EVENT_DRAW_PART_BEGIN, NULL);

    // ��ӱ�ǩ
    lv_obj_t * label = lv_label_create(btn);
    lv_label_set_text(label, "Animating...");
    lv_obj_center(label);

    // ������ʱ����ÿ1000ms����һ�Σ�
    red_percent = 30; // ��ʼ��ɫ����30%
    animation_timer = lv_timer_create(timer_cb, 1000, NULL);
}

int main(void) {
    // ��ʼ��LVGL
    lv_init();

    // ��ʼ����ʾ�����������豸�����������ʵ��ƽ̨���䣩
    // lv_disp_drv_t disp_drv;
    // lv_disp_drv_init(&disp_drv);
    // ...��������ʾ�����ص����������ȣ�

    // ������ť����������
    create_split_color_button();

    // ��ѭ��
    while (1) {
        lv_timer_handler();
        lv_delay_ms(5);
    }

    return 0;
}

*/

/*
This is a trade-off issue between resolution and CPU time saving.
 Smoother displaying requires higher screen refresh rate.
 That means if we need an 1% resolution to ensure a very good fluid visual effect,
 the screen has to be refreshed very 100 ms(10s/100=100ms), consuming a lot of CPU resources.
 I'd like to know,  is a refresh rate of 2 or 3  per second acceptable?
 I am afraid that higher frequency could bring potential risks to other part of the system

*/
