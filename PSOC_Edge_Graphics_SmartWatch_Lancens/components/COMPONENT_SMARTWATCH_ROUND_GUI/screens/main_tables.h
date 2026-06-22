/**
 * @file main_tables.h
 *
 */

#ifndef MAIN_TABLES_H
#define MAIN_TABLES_H

#include "main_screens.h"
#ifdef __cplusplus
extern "C" {
#endif

void power_enter_hibernate_mode(void);

LV_IMAGE_DECLARE(bkg01);
LV_IMAGE_DECLARE(blk_watch);
LV_IMAGE_DECLARE(btn_view_alerts);

//System
LV_IMAGE_DECLARE(low_batt);

//Common
LV_IMAGE_DECLARE(btn_white);
LV_IMAGE_DECLARE(btn_black);
LV_IMAGE_DECLARE(btn_blue);
LV_IMAGE_DECLARE(btn_red);
LV_IMAGE_DECLARE(btn_green);
LV_IMAGE_DECLARE(mid_rect_blue_big_button);
LV_IMAGE_DECLARE(mid_rect_red_button);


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
//LV_IMAGE_DECLARE(small_rect_black_button);
//LV_IMAGE_DECLARE(btn_next_photo);
//LV_IMAGE_DECLARE(red_ok);
//LV_IMAGE_DECLARE(green_answer_btn);

LV_IMAGE_DECLARE(call);
//LV_IMAGE_DECLARE(select_who);
//LV_IMAGE_DECLARE(end_call);
//LV_IMAGE_DECLARE(finish);
//LV_IMAGE_DECLARE(black_ok);
//LV_IMAGE_DECLARE(play_now);

LV_IMAGE_DECLARE(bell);
LV_IMAGE_DECLARE(green_phone);
LV_IMAGE_DECLARE(msg);
LV_IMAGE_DECLARE(respond);
LV_IMAGE_DECLARE(double_excl);
LV_IMAGE_DECLARE(red_batt);
LV_IMAGE_DECLARE(bad_wifi);
LV_IMAGE_DECLARE(tick);
LV_IMAGE_DECLARE(done);
LV_IMAGE_DECLARE(double_excl_wht);
LV_IMAGE_DECLARE(wind_down);
LV_IMAGE_DECLARE(bpm);
LV_IMAGE_DECLARE(wifi_green);


//LV_IMAGE_DECLARE(white_ok);
//LV_IMAGE_DECLARE(view);
//LV_IMAGE_DECLARE(I_fell);
//LV_IMAGE_DECLARE(not_fell);
//LV_IMAGE_DECLARE(btn2hrs);
//LV_IMAGE_DECLARE(btn5hrs);
//LV_IMAGE_DECLARE(btn_snooze_alert);
//LV_IMAGE_DECLARE(btn_mute);

LV_IMAGE_DECLARE(mid_rect_green_button);
//LV_IMAGE_DECLARE(up_rect_blue_button);
LV_IMAGE_DECLARE(mid_rect_blue_button);
//LV_IMAGE_DECLARE(next_contact);
//LV_IMAGE_DECLARE(btn_play_again);

//Album
/*_IMAGE_DECLARE(pic1);
LV_IMAGE_DECLARE(pic2);
LV_IMAGE_DECLARE(pic3);
LV_IMAGE_DECLARE(pic4);*/
LV_IMAGE_DECLARE(camera);
LV_IMAGE_DECLARE(icon_watch);
//LV_IMAGE_DECLARE(btn_snooze_alert);
//LV_IMAGE_DECLARE(btn_mute);

LV_IMAGE_DECLARE(app);
LV_IMAGE_DECLARE(bat_red);

//LV_IMAGE_DECLARE(btn_qr_code);

typedef struct {
    ButtonType button;
    screen_id_t targetScreen;
    void (*action)();  // function pointer

} ButtonAction;

typedef struct {
    screen_id_t screen;
    int is_static;   // 1: static screen, 0: dynamic screen
    void (*create_screen)();  // function pointer

} ScreenFactory;

typedef struct{
    weather_t weather_id;
    int temperature;
    char hour[6];
} TemperatureHourly;

/*
typedef struct {
    char weather_name[8];
    weather_t weather_id;
    char temperature[10];
    char temp_range[10];
    int rain_chance;
    TemperatureHourly temp_f[7];

} WeatherData;

WeatherData weather_data =
{
    "Snowy",
     SNOWY,
     "19",
     "20-82  \u00B0F",
     5,
    {
            {SUNNY,  82, "7 am"},
            {SNOWY, 20, "11 am"},
            {CLOUDY,69, "3 pm"},
            {RAINY,    52, "5 pm"},
                {SNOWY, 10, "7 pm"},
                {RAINY, 34, "9 pm"},
                {CLOUDY,61, "10 pm"},
    }
 };
*/
 typedef struct {
  int radius;
  int color;
  int opa;
  int blur;
  int spread;
  int x;
  int y;
  lv_blend_mode_t blend;

} ShadowStyle;


typedef struct {
  int width;
  int high;
  int radius;
  int color1;
  int color2;
  int border_width;
  int color3;
  int color4;
  int color_txt;
  int flag;
} ButtonBodyStyle;


//FOR TEST ONLY
LV_IMAGE_DECLARE(fall);
typedef struct {
    int available;
    int x;
    int y;
    lv_img_dsc_t * pic_src;
 } IconData;

   typedef struct {
    int available;
    int x;
    int y;
    char* text;
 } TextData;

    typedef struct {
    int available;
    int x;
    int y;
    lv_img_dsc_t * pic_src_deault;
    lv_img_dsc_t * pic_src_pressed;
    char* text;

 } BtnData;

 typedef struct {
    IconData top_icon_data;
    TextData mid_text_data;
    //BtnData mid_btn_data;
    BtnData bottom_btn_data;

 } ScrLayOutType1;

  typedef struct {
    TextData top_text_data;
    BtnData mid_btn_data;
    BtnData bottom_btn_data;

 } ScrLayOutType2;

typedef struct {
    IconData top_icon_data;
   // TextData btn_text_data;
    BtnData btn_data;

 } ScrLayOutType3;

typedef struct {
    IconData top_icon_data;
    BtnData mid_btn_data;
    BtnData bottom_btn_data;

 } ScrLayOutType4;

typedef struct {
    IconData top_icon_data;
    BtnData mid_btn_data;
    BtnData bottom_btn_data;

 } ScrLayOutType5;

  typedef struct {
    IconData top_icon_data;
    TextData mid_text_data;
    BtnData bottom_btn_data;

 } ScrLayOutType6;

 void create_screen_idle(void);
 void create_screen_idle_home(void);
 void create_screen_home(void);
 void create_screen_weather(void);
 void create_screen_weather_details(void);
 void create_screen_album_cover(void);
void (*ScreenCreators[6])(void) = {
                            create_screen_idle,
                            create_screen_idle_home,
                            create_screen_home,
                            create_screen_weather,
                            create_screen_weather_details,
                            create_screen_album_cover,
                           // create_screen_power_off,
                        //    create_screen_fall,
                       //     create_screen_calling_sos,

                            //SCREEN_IDLE,
                            //SCREEN_IDLE_HOME,
                            //SCREEN_HOME,
                            //SCREEN_FALL,
                            //SCREEN_CALLING_SOS,
                            //SCREEN_TEST,
                            //SCREEN_MEMO_3_1B,
                            //SCREEN_MEMO_4_1_3,
                            //SCREEN_WEATHER,
                            //SCREEN_WEATHER_DETAILS,
                            //SCREEN_ALBUM_COVER,




}; // 包含3个函数指针的数组，每个指针指向的函数接受两个int参数并返回int

char txt00[32] = "qwerty";
char txt01[10] = "hahaha";
char txt_3_1_a[64] = "Record\n Voice Memo\n for...";
char txt_3_2_2_a[30] = "Calling\n Stephany...";

const ScrLayOutType1 screen_layout_3_1_a = {
            {1,0,-150,&memo},
            {1,0,0,txt_3_1_a},
            {1,0,150, &btn_black, &btn_black, ""},//&select_who, &select_who,""},
};


const ScrLayOutType1 screen_layout_00 = {
                {1, 0, -150, &call},
                {1, 0,    0, "gaga"},
                {1,  0,    150, &btn_black, &btn_black, ""},//&green_answer_btn, &red_ok, "" },
 };

 const ScrLayOutType1 screen_layout_01 = {
                {1, 0, -150, &call},
                {1, 0,    0, txt01},
                {1, 0,    150, &btn_black, &btn_black, ""},// &green_answer_btn, &red_ok,"" },
 };

const ScrLayOutType1 screen_layout_3_2_a = {
            {1,0,-150,&call},
            {1,0,0,"Call"},
            {1,0,130, &btn_black, &btn_black, ""},//&select_who, &select_who,""},
};

const ScrLayOutType1 screen_layout_3_2_2_a = {
            {1,0,-150,&call},
            {1,0,0,txt_3_2_2_a},
            {1,0,130, &btn_red, &btn_red,"End Call"},
};

char txt_3_1_2[30] = "Recording\nVoice\nMemo...";
const ScrLayOutType1 screen_layout_3_1_2 = {
            {1,0,-150,&memo},
            {1,0,0,txt_3_1_2},
            {1,0,130, &btn_blue, &btn_blue,"finish"},
};

char txt_3_1_4[30] = "Sent to\nMichael";
const ScrLayOutType1 screen_layout_3_1_4 = {
            {1,0,-150,&tick},
            {1,0,0,txt_3_1_4},
            {1,0,130, &btn_black, &btn_black, "OK"},//&black_ok, &black_ok,""},
};

char txt_4_1_1[30] = "New Memo\nfrom\nStephany";
const ScrLayOutType1 screen_layout_4_1_1 = {
            {1,0,-150,&memo_blue},
            {1,0,0,txt_4_1_1},
            {1,0,130, &btn_black, &btn_black, "Play Now"},// &play_now, &play_now,""},
};

char txt_4_1_2[30] = "Stephany";
const ScrLayOutType1 screen_layout_4_1_2 = {
            {1,0,-150,&memo_blue},
            {1,0,0,txt_4_1_2},
            {1,0,130, &btn_black, &btn_black,"Pause"},
};


char txt_4_2[30] = "Call from\nStephanie";
const ScrLayOutType1 screen_layout_4_2 = {
            {1,0,-150,&green_phone},
            {1,0,0,txt_4_2},
            {1,0,130, &btn_green, &btn_green, "Answer"},//&green_answer_btn, &green_answer_btn,""},
};

char txt_4_3_1[30] = "Text from\nMichael";
const ScrLayOutType1 screen_layout_4_3_1 = {
            {1,0,-150,&msg},
            {1,0,0,txt_4_3_1},
            {1,0,130, &btn_blue, &btn_blue, "Read"},//&btn_read, &btn_read,""},
};

char txt_4_3_2[30] = "Hi Mom! Did you\ngo to the shop\n today?";
const ScrLayOutType1 screen_layout_4_3_2 = {
            {1,0,-150,&msg},
            {1,0,0,txt_4_3_2},
            {1,0,130, &btn_black, &btn_black, "Respond"},//&respond, &respond,""},
};


char txt_4_4_1[30] = "Drink water";
const ScrLayOutType1 screen_layout_4_4_1 = {
            {1,0,-150,&bell},
            {1,0,0,txt_4_4_1},
            {1,0,130, &btn_white, &btn_white, "Done"},//&done, &done,""},
};

char txt_4_4_2[30] = "Medicine\nReminder";
const ScrLayOutType1 screen_layout_4_4_2 = {
            {1,0,-150,&bell},
            {1,0,0,txt_4_4_2},
            {1,0,130, &btn_white, &btn_white, "Done"},//&done, &done,""},
};

char txt_4_4_3[30] = "Eye Doctor\nTomorrow";
const ScrLayOutType1 screen_layout_4_4_3 = {
            {1,0,-150,&bell},
            {1,0,0,txt_4_4_3},
            {1,0,130, &btn_white, &btn_white, "OK"},//&white_ok, &white_ok,""},
};

char txt_4_5[30] = "5 Hours of\nBattery\nLeft";
const ScrLayOutType1 screen_layout_4_5 = {
            {1,0,-150,&red_batt},
            {1,0,0,txt_4_5},
            {1,0,130, &btn_red, &btn_red, "OK"},//&red_ok, &red_ok,""},
};

char txt_4_6[30] = "Connection\nLost";
const ScrLayOutType1 screen_layout_4_6 = {
            {1,0,-150,&bad_wifi},
            {1,0,0,txt_4_6},
            {1,0,130, &btn_red, &btn_red,"OK"},

};

char txt_4_7_1[30] = "Photo from\nStephany";
const ScrLayOutType1 screen_layout_4_7_1 = {
            {1,0,-150,NULL},
            {1,0,0,txt_4_7_1},
            {1,0,130, &btn_white, &btn_white,"View"},
         
};

char txt_5_1[30] = "Download\nLifelog App";

const ScrLayOutType1 screen_layout_5_1 = {
            {1,0,-150,&app},
            {1,0,0,txt_5_1},
            {1,0,130, &btn_black, &btn_black, ""},//&btn_qr_code, &btn_qr_code,""},
};
char txt_4_5_b[30] = " 20% of\n Battery Left  ";
const ScrLayOutType1 screen_layout_4_5_b = {
            {1,0,-150,&bat_red},
            {1,0,0,txt_4_5_b},
            {1,0,130, &btn_red, &btn_red,"OK"},
};

char txt_4_5_c[30] = " 5% of Battery\nLeft  ";
const ScrLayOutType1 screen_layout_4_5_c = {
            {1,0,-150,&bat_red},
            {1,0,0,txt_4_5_c},
            {1,0,130, &btn_red, &btn_red,"OK"},
};


char txt_4_6_b[30] = "Connection\nRegained";
const ScrLayOutType1 screen_layout_4_6_b = {
            {1,0,-150,&wifi_green},
            {1,0,0,txt_4_6_b},
            {1,0,130, &btn_green, &btn_green,"OK"},
};
char txt_4_8_b[30] = "Door\nUnlocked";
const ScrLayOutType1 screen_layout_4_8_b = {
            {1,0,-150,&tick},
            {1,0,0,txt_4_8_b},
            {1,0,130, &btn_black, &btn_black,"OK"},
};
char txt_4_8_a[30] = "Open Your\nDoor?";
const ScrLayOutType1 screen_layout_4_8_a = {
            {1,0,-150,&double_excl},
            {1,0,0,txt_4_8_a},
            {1,0,130, &btn_green, &btn_green,"Unlock"},
};
char txt_4_9_a[30] = "Time to\nMove a\nLittle?";
const ScrLayOutType1 screen_layout_4_9_a = {
            {1,0,-150,&double_excl_wht},
            {1,0,0,txt_4_9_a},
            {1,0,130, &btn_white, &btn_white,"OK"},
};
char txt_4_9_b[30] = "Wind-down\nTime";
const ScrLayOutType1 screen_layout_4_9_b = {
            {1,0,-150,&wind_down},
            {1,0,0,txt_4_9_b},
            {1,0,130, &btn_white, &btn_white,"OK"},
};
char txt_4_9_c[30] = "95BPM\nHigher Than\nUsual";
const ScrLayOutType1 screen_layout_4_9_c = {
            {1,0,-150,&bpm},
            {1,0,0,txt_4_9_c},
            {1,0,130, &btn_white, &btn_white,"OK"},
};
char txt_4_9_d[30] = "60BPM\nLower Than\nUsual";
const ScrLayOutType1 screen_layout_4_9_d = {
            {1,0,-150,&bpm},
            {1,0,0,txt_4_9_d},
            {1,0,130, &btn_white, &btn_white,"OK"},
};




 const ScrLayOutType1 screen_data_frames_1[] = {
        screen_layout_3_1_a,
        screen_layout_3_2_a,
        screen_layout_3_2_2_a,
        screen_layout_3_1_2,
        screen_layout_3_1_4,
        screen_layout_4_1_1,
        screen_layout_4_1_2,
        screen_layout_4_2,
        screen_layout_4_3_1,
        screen_layout_4_3_2,
        screen_layout_4_4_1,
        screen_layout_4_4_2,
        screen_layout_4_4_3,
        screen_layout_4_5,
        screen_layout_4_6,
        screen_layout_4_7_1,
        screen_layout_5_1,
        screen_layout_4_5_b,
        screen_layout_4_5_c,
        screen_layout_4_6_b,
        screen_layout_4_8_b,
        screen_layout_4_8_a,
        screen_layout_4_9_a,
        screen_layout_4_9_b,
        screen_layout_4_9_c,
        screen_layout_4_9_d,
        screen_layout_00,
        screen_layout_01,

 };


 char txt_2_5[30] = "Did you fall?";
const ScrLayOutType2 screen_layout_2_5 = {
            {1,0,-150,txt_2_5},
            {1,0,0, &btn_black, &btn_black, "Yes,I fall"},//&I_fell, &I_fell,""},
            {1,0,130, &btn_white, &btn_white, "I didn't fall"},//&not_fell, &not_fell,""},
};

char txt_3_5_2[30] = "Snooze Alerts?";
const ScrLayOutType2 screen_layout_3_5_2 = {
            {1,0,-150,txt_3_5_2},
            {1,0,0, &btn_black, &btn_black, "2 hours"},
            {1,0,130, &btn_white, &btn_white, "5 hours"},
};

char txt_3_5_3[30] = "Mute Sounds?";
const ScrLayOutType2 screen_layout_3_5_3 = {
            {1,0,-150,txt_3_5_3},
            {1,0,0, &btn_black, &btn_black, "2 hours"},
            {1,0,130, &btn_white, &btn_white, "5 hours"},
};




 const ScrLayOutType2 screen_data_frames_2[] = {
    screen_layout_2_5,
 //   screen_layout_3_5_1,
    screen_layout_3_5_2,
    screen_layout_3_5_3,

 };


char txt_3_1_b[30] = "Record\nMemo for\nStephanie";
const ScrLayOutType3 screen_layout_3_1_b = {
            {1,0,-150,&memo},
            {1,0,50, &mid_rect_blue_big_button, &mid_rect_blue_big_button,txt_3_1_b},

};


char txt_3_2_b[30] =  "Call\nStephanie";
const ScrLayOutType3 screen_layout_3_2_b = {
            {1,0,-150,&call},
            {1,0,50, &mid_rect_green_button, &mid_rect_green_button,txt_3_2_b},
};

char txt_3_1_3_a[30] = "Send to\nStephanie";
const ScrLayOutType3 screen_layout_3_1_3_a = {
            {1,0,-150,&memo},
            {1,0,50, &mid_rect_blue_big_button, &mid_rect_blue_big_button,txt_3_1_3_a},
};



char txt_3_1_3_b[30] = "Send to\nJoisie Ann\nHollings";
const ScrLayOutType3 screen_layout_3_1_3_b = {
            {1,0,-150,&memo},
            {1,0,50, &btn_black, &btn_black, ""},//&record_memo, &record_memo,txt_3_1_3_b},
};

char txt_4_3_3[30] = "Record\nMemo for\nStephanie";
const ScrLayOutType3 screen_layout_4_3_3 = {
            {1,0,-150,&memo},
            {1,0,50, &mid_rect_blue_big_button, &mid_rect_blue_big_button,txt_4_3_3},
};


  const ScrLayOutType3 screen_data_frames_3[] = {
    screen_layout_3_1_b,
    screen_layout_3_2_b,
    screen_layout_3_1_3_a,
    screen_layout_3_1_3_b,
    screen_layout_4_3_3,
 };

char txt_3_2_1_a[30] = "Stephanie";
const ScrLayOutType4 screen_layout_3_2_1_a = {
            {1,0,-170,&call},
            {1,0,-20, &btn_black, &btn_black,txt_3_2_1_a},//&up_rect_green_button, &up_rect_green_button,txt_3_2_1_a},
            {1,0,150, &btn_black, &btn_black, ""},//&next_contact, &next_contact,""},
};

char txt_3_2_1_b[30] = "Josie Ann\nHollings...";
const ScrLayOutType4 screen_layout_3_2_1_b = {
            {1,0,-170,&memo},
            {1,0,-20, &btn_black, &btn_black,txt_3_2_1_b},//&up_rect_green_button, &up_rect_green_button,txt_3_2_1_b},
            {1,0,150, &btn_black, &btn_black, ""},//&next_contact, &next_contact,""},
};

char txt_3_1_1[30] = "Michael";
const ScrLayOutType4 screen_layout_3_1_1 = {
            {1,0,-170,&memo},
            {1,0,-20, &btn_black, &btn_black,txt_3_1_1},//&up_rect_blue_button, &up_rect_blue_button,txt_3_1_1},
            {1,0,130, &btn_black, &btn_black, "Next Contact"},// &next_contact, &next_contact,""},
};

char txt_4_1_3[30] = "Record\na Reply";
const ScrLayOutType4 screen_layout_4_1_3 = {
            {1,0,-170,&memo},
            {1,0,-20, &mid_rect_red_button, &mid_rect_red_button, txt_4_1_3},//&up_rect_blue_button, &up_rect_blue_button,txt_4_1_3},
            {1,0,130, &btn_black, &btn_black, "Play Again"},//&btn_play_again, &btn_play_again,""},
};


const ScrLayOutType4 screen_data_frames_4[] = {
    screen_layout_3_2_1_a,
    screen_layout_3_2_1_b,
    screen_layout_3_1_1,
    screen_layout_4_1_3
 };

 char txt_3_5_1[30] = "Snooze Alerts";
 const ScrLayOutType5 screen_layout_3_5_1 = {
            {1,0,-150,&icon_watch},
            {1,0,0,  &btn_black, &btn_black, txt_3_5_1},//&btn_snooze_alert, &btn_snooze_alert,txt_3_5_1},
            {1,0,130, &btn_white, &btn_white, "Mute Sounds"},//&btn_mute, &btn_mute,""},
};

const ScrLayOutType5 screen_data_frames_5[] = {
    screen_layout_3_5_1,
 };

char txt_3_3_3_a[30] = "Stephanie";
const ScrLayOutType6 screen_layout_3_3_3_a = {
            {1,0,-150,&call},
            {1,0,0,txt_3_3_3_a},
            {1,0,130, &btn_red, &btn_red,"End Call"},
};

const ScrLayOutType6 screen_data_frames_6[] = {
    screen_layout_3_3_3_a,
 };
/*
    Data structure for creating a new screen:
                ID:           Identifier, eg. SCREEN_FALL
                is_static:  Whether it is a static screen which is created and stays in the memory, or
                               a dynamic one to be created and destroyed at any time.
                               1: static
                               0: dynamic
                create_screen(): Creator for the screen

 */
const ScreenFactory scr_factory_tab[SCREEN_COUNT] = {
		[SCREEN_HOME] = {SCREEN_HOME, 1, NULL},
        [SCREEN_FALL] = {SCREEN_FALL, 1, create_screen_fall},
        [SCREEN_CALLING_SOS] = {SCREEN_CALLING_SOS, 1, create_screen_calling_sos},
        [SCREEN_WEATHER_DETAILS] = {SCREEN_WEATHER_DETAILS, 1, create_screen_weather_details},
        [SCREEN_WEATHER_DETAILS_PLUS]   =   {SCREEN_WEATHER_DETAILS_PLUS, 1, NULL},		
        [SCREEN_WEATHER]                = {SCREEN_WEATHER, 1, create_screen_weather},
        [SCREEN_3_1_A]                      = {SCREEN_3_1_A, 0, create_screen_weather},
        [SCREEN_3_2_A]                      = {SCREEN_3_2_A, 0, create_screen_weather},
        [SCREEN_3_1_B]                      = {SCREEN_3_1_B, 1, NULL},
        [SCREEN_3_2_B]                      = {SCREEN_3_2_B, 1, NULL},
        [SCREEN_3_1_1]                      = {SCREEN_3_1_1, 0, create_screen_weather},
        [SCREEN_3_2_2_A]                  = {SCREEN_3_2_2_A, 0, create_screen_weather},
        [SCREEN_4_2]                  = {SCREEN_4_2, 0, create_screen_weather},
        [SCREEN_POWER_OFF]             = {SCREEN_POWER_OFF, 1, create_screen_power_off},
        [SCREEN_POWER_OFF_CONFIRM]     = {SCREEN_POWER_OFF_CONFIRM, 1, create_screen_power_off_confirm},
        [SCREEN_SETTINGS]             = {SCREEN_SETTINGS, 1, NULL},
        [SCREEN_FIRMWARE_UPDATE]   =   {SCREEN_FIRMWARE_UPDATE ,1, create_screen_firmware_update},		
        [SCREEN_SETTINGS_SPO2_BPM]    = {SCREEN_SETTINGS_SPO2_BPM, 1, create_screen_settings_spo2_bpm},
        [SCREEN_HR_START]             = {SCREEN_HR_START, 1, create_screen_hr_start},
        [SCREEN_HR_MEASURING]   =   {SCREEN_HR_MEASURING ,1, create_screen_hr_measuring},		
        [SCREEN_HR_RESULT]   =   {SCREEN_HR_RESULT ,1, create_screen_hr_result},		
 
 		[SCREEN_HEALTH_ACTIVITY]   =   {SCREEN_HEALTH_ACTIVITY, 1, NULL},		
       
        [SCREEN_SPO2_START]   =   {SCREEN_SPO2_START ,1, create_screen_spo2_start},		
        [SCREEN_SPO2_MEASURING]   =   {SCREEN_SPO2_MEASURING ,1, create_screen_spo2_measuring},		
        [SCREEN_SPO2_RESULT]   =   {SCREEN_SPO2_RESULT ,1, create_screen_spo2_result},	
        [SCREEN_SYS_STATUS]   =   {SCREEN_SYS_STATUS ,1, create_screen_sys_status},		
		[SCREEN_DEVICE_INFO]   =   {SCREEN_DEVICE_INFO ,1, create_screen_device_info},		
		[SCREEN_DEVICE_INFO_SCROLL]   =   {SCREEN_DEVICE_INFO_SCROLL ,1, create_screen_device_info_scroll},		
		[SCREEN_SETTINGS_VOL]   =   {SCREEN_SETTINGS_VOL, 1, NULL},		
		[SCREEN_SETTINGS_VIB]   =   {SCREEN_SETTINGS_VIB, 1, NULL},		
		[SCREEN_SETTINGS_BRT]   =   {SCREEN_SETTINGS_BRT, 1, NULL},		



		[SCREEN_4_5_B]   =   {SCREEN_4_5_B, 0, NULL},	
		[SCREEN_4_5_C]   =   {SCREEN_4_5_C ,0, NULL},		
		[SCREEN_4_6]   =   {SCREEN_4_6 ,0, NULL},		
		[SCREEN_HEALTH_DATA_SCROLL]   =   {SCREEN_HEALTH_DATA_SCROLL, 1, create_screen_health_data_scroll},	
		[SCREEN_HEALTH_DATA_SCROLL_SPO2]   =   {SCREEN_HEALTH_DATA_SCROLL, 1, create_screen_health_data_scroll_spo2},	
		[SCREEN_ENTRANCE_DATA_REPORT]   =   {SCREEN_ENTRANCE_DATA_REPORT, 1, create_screen_entrance_data_report},		
		[SCREEN_STEP_COUNT]   =   {SCREEN_STEP_COUNT, 1, NULL},		
		[SCREEN_CANCEL_MEMO_CALL]   =   {SCREEN_CANCEL_MEMO_CALL, 1, NULL},		
		[SCREEN_CHARGING]   =   {SCREEN_CHARGING, 1, NULL},		
		[SCREEN_ALBUM_COVER]   =   {SCREEN_ALBUM_COVER, 1, NULL},		
		[SCREEN_4_1_1]   =   {SCREEN_4_1_1, 0, NULL},
		[SCREEN_4_1_2]   =   {SCREEN_4_1_2, 0, NULL},	
		[SCREEN_4_1_3]   =   {SCREEN_4_1_3, 0, NULL},		
		[SCREEN_4_3_1]   =   {SCREEN_4_3_1, 0, NULL},	
		[SCREEN_4_4_1]   =   {SCREEN_4_4_1, 0, NULL},
		[SCREEN_4_3_2]   =   {SCREEN_4_3_2, 0, NULL},
		[SCREEN_4_3_3]   =   {SCREEN_4_3_3, 0, NULL},
		[SCREEN_4_4_2]   =   {SCREEN_4_4_2, 0, NULL},
		[SCREEN_4_4_3]   =   {SCREEN_4_4_3, 0, NULL},
		[SCREEN_4_5]   =   {SCREEN_4_5, 0, NULL},
		[SCREEN_4_6]   =   {SCREEN_4_6, 0, NULL},
		[SCREEN_4_7_1]   =   {SCREEN_4_7_1, 0, NULL},		
		[SCREEN_4_6_B]   =   {SCREEN_4_6_B, 0, NULL},
		[SCREEN_4_8_B]   =   {SCREEN_4_8_B, 0, NULL},
		[SCREEN_4_8_A]   =   {SCREEN_4_8_A, 0, NULL},
		[SCREEN_4_9_A]   =   {SCREEN_4_9_A, 0, NULL},
		[SCREEN_4_9_B]   =   {SCREEN_4_9_B, 0, NULL},
		[SCREEN_4_9_C]   =   {SCREEN_4_9_C, 0, NULL},
		[SCREEN_4_9_D]   =   {SCREEN_4_9_D, 0, NULL},
		[SCREEN_NEW_PHOTO]   =   {SCREEN_NEW_PHOTO, 1, NULL},		
		[SCREEN_PHOTO]   =   {SCREEN_PHOTO, 1, NULL},
		[SCREEN_TRIGGERING_EMERGENCY]   =   {SCREEN_TRIGGERING_EMERGENCY, 1,\
		                                     create_screen_triggering_emergency},
		[SCREEN_FALL_SIMULATION]   =   {SCREEN_FALL_SIMULATION, 1, NULL},		
		[SCREEN_EMERGENCY_TRIGGERED]   =   {SCREEN_EMERGENCY_TRIGGERED, 1, NULL},	
		[SCREEN_SLIDERS]   =   {SCREEN_SLIDERS, 1, create_screen_sliders},	
		[SCREEN_TEST_ENTRANCE]   =   {SCREEN_TEST_ENTRANCE, 1, NULL},		
		[SCREEN_GREY_CARD_DATA_SCROLL]   =   {SCREEN_GREY_CARD_DATA_SCROLL, 1, NULL},		
		[SCREEN_LIGHT_LEAKAGE_DATA_SCROLL]   =   {SCREEN_LIGHT_LEAKAGE_DATA_SCROLL, 1, NULL},
		[SCREEN_FACTORY_RESET]   =   {SCREEN_FACTORY_RESET, 1, NULL},	
		[SCREEN_MENU]   =   {SCREEN_MENU, 1, NULL},		
		[SCREEN_NOTIFY]   =   {SCREEN_NOTIFY, 1, NULL},	
		[SCREEN_5_2_A]   =   {SCREEN_5_2_A, 1, NULL},			
		[SCREEN_5_2_B]   =   {SCREEN_5_2_B, 1, NULL},		
		[SCREEN_5_3]   =   {SCREEN_5_3, 1, NULL},		
		[SCREEN_5_4]   =   {SCREEN_5_4, 1, NULL},			
		[SCREEN_5_4_B]   =   {SCREEN_5_4_B, 1, NULL},			
		[SCREEN_5_4_C]   =   {SCREEN_5_4_C, 1, NULL},				
		[SCREEN_5_5]   =   {SCREEN_5_5, 1, NULL},			
		[SCREEN_5_6_A]   =   {SCREEN_5_6_A, 1, NULL},			
		[SCREEN_5_6_B]   =   {SCREEN_5_6_B, 1, NULL},		
		[SCREEN_5_7]   =   {SCREEN_5_7, 1, NULL},		
		

		


	


};
#define STATIC_SCREEN_COUNT         6
const screen_id_t static_screens[STATIC_SCREEN_COUNT] = {
                                SCREEN_IDLE,
                                SCREEN_IDLE_HOME,
                                SCREEN_HOME,
                                SCREEN_3_2_1_A,
                                SCREEN_3_1_B,
                                SCREEN_ALBUM_COVER,

                                
};

 /*
 Table of button response, including a destination screen and a function to be called
 --If no screen switching is needed, the destination is the current screen
 --A NULL function means nothing needs to be done besides screen switching(if any)
 */
 
ButtonAction buttonActions[SCREEN_COUNT][MAX_BUTTON_COUNT] = {
    [SCREEN_CALLING_SOS] ={
      [SCREEN_CALLING_SOS_BUTTON_CANCEL] =\
               {SCREEN_CALLING_SOS_BUTTON_CANCEL, SCREEN_HOME, reset_calling_sos_screen},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_CALLING_SOS, NULL},

    },
    [SCREEN_HOME] ={
		  [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1 , SCREEN_3_1_B, NULL},                  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SYS_STATUS, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
                   
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT,  SCREEN_NULL, switch_to_next_health_info},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_NULL, switch_to_previous_health_info},                 
    },

    [SCREEN_MENU] = {

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
     [EXTERNAL_PHY_BUTTON_2] =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_MENU, NULL},
    },

    [SCREEN_NOTIFY] = {
		
		 [SCREEN_BUTTON_1] =\
           {SCREEN_BUTTON_1, SCREEN_NOTIFY, NULL},
           
         [SCREEN_BUTTON_2] =\
               {SCREEN_BUTTON_2, SCREEN_NOTIFY, delete_a_notify_record},//},

	     [EXTERNAL_PHY_BUTTON_1] =\
	               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},

         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT,  SCREEN_NULL, switch_to_next_notify_passed},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_NULL, switch_to_previous_notify_passed},

    },

    [SCREEN_HEALTH_ACTIVITY] = {
     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},


    [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT,  SCREEN_HR_START, NULL},



    },

    [SCREEN_5_2_A] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_2_A, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_2_B, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_7, NULL},


},
    [SCREEN_5_2_B] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_2_B, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_3, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_2_A, NULL},


},
    [SCREEN_5_3] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_3, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_4, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_2_B, NULL},


},
    [SCREEN_5_4] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_4, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_4_B, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_2_B, NULL},


},
    [SCREEN_5_4_B] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_4_B, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_4_C, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_4, NULL},


},
    [SCREEN_5_4_C] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_4_C, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_5, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_4_B, NULL},


},
    [SCREEN_5_5] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_5, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_6_A, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_4_C, NULL},


},
    [SCREEN_5_6_A] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_6_A, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_6_B, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_5, NULL},


},
    [SCREEN_5_6_B] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_6_B, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_7, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_6_A, NULL},


},
    [SCREEN_5_7] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_5_7, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_5_2_A, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_5_6_B, NULL},


},

    [SCREEN_SETTINGS_VOL] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_SETTINGS_VOL, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_SETTINGS_VIB, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_SETTINGS_VOL, NULL},

},

    [SCREEN_SETTINGS_VIB] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_SETTINGS_VIB, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_SETTINGS_BRT, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_SETTINGS_VOL, NULL},
},

    [SCREEN_SETTINGS_BRT] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_SETTINGS_BRT, NULL},

     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},
         [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_SETTINGS_BRT, NULL},
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_SETTINGS_VIB, NULL},

},
   
 //////////////////////////////////to be removed, for test only     
  //  [SCREEN_CHARGING] ={   
                 
  //        [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, 100, ui_stop_charging},    
       
//	},
 /////////////////////////////////////////////////////////////	
	[SCREEN_CHARGING] ={   
                 
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_CHARGING, NULL},    
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_CHARGING, NULL},        
	},
    [SCREEN_TOP_MENU] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1 , SCREEN_3_1_A, NULL},
    },
    //Type1
    [SCREEN_3_1_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_1, NULL},
          [SCREEN_CLICK]  =\
                   {SCREEN_CLICK, SCREEN_3_2_A, NULL},

          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_A, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_A, NULL},
    },
    [SCREEN_3_1_1] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_2, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_3_1_1,  load_next_memo_contact},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_1, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_1, NULL},
    },
    [SCREEN_3_1_2] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_3_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_2, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_CANCEL_MEMO_CALL, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_2, NULL},
    },
    [SCREEN_3_1_3_A] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_3_1_4, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_3_A, NULL},//Fake one
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_CANCEL_MEMO_CALL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_3_A, NULL},
    },
    [SCREEN_CANCEL_MEMO_CALL] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_3_1_B, NULL},
      [SCREEN_BUTTON_2] =\
               {SCREEN_BUTTON_1, SCREEN_3_1_B, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_3_1_B, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_CANCEL_MEMO_CALL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_CANCEL_MEMO_CALL, NULL},
    },
    [SCREEN_3_1_4] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_4, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_4, NULL},
    },

    [SCREEN_3_2_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_2_1_A, NULL},
          [SCREEN_CLICK]  =\
                   {SCREEN_CLICK, SCREEN_WEATHER, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_A, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_2_A, NULL},
    },
    [SCREEN_4_1_1] ={
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_9_D, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_4_1_2, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_4_1_1, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_1_3, NULL},
    },
    [SCREEN_4_1_2] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_4_1_1, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_4_1_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_4_1_2, NULL}, //pause
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_1_2, NULL},
    },
    [SCREEN_4_1_3] ={
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_1_1, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_4_1_3, NULL},
           [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_4_1_3, NULL},                  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_4_1_3, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_2, NULL},
    },   
    //Type2
        [SCREEN_2_5] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_2_5, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_2_5, NULL},
    },
    [SCREEN_3_5_2] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_5_2, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_3_5_1, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_5_2, NULL},            
    },
    [SCREEN_3_5_3] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_5_3, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_3_5_1, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_5_3, NULL},
    },
    
    [SCREEN_3_5_1] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_WEATHER, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_3_5_2, NULL},
      [SCREEN_BUTTON_2] =\
               {SCREEN_BUTTON_2, SCREEN_3_5_3, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_5_1, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
      [SCREEN_SLIDE_LEFT]  =\
      			   {SCREEN_SLIDE_LEFT, SCREEN_SETTINGS, NULL},  
                   //{SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF, NULL},             
      

},

    //Type3
    [SCREEN_3_1_B] ={
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_FALL_SIMULATION, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_2, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_B, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                   {SCREEN_SLIDE_LEFT, SCREEN_3_2_B, NULL},
    },
    [SCREEN_3_2_B] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_3_3_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_B, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                   {SCREEN_SLIDE_LEFT, SCREEN_HR_START, NULL},
          [SCREEN_SLIDE_RIGHT]  =\
                   {SCREEN_SLIDE_RIGHT, SCREEN_3_1_B, NULL},
    },
    

    //Type4
    [SCREEN_3_2_1_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_2_2_A, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_3_2_1_A, load_next_call_contact},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_1_A, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_2_1_A, NULL},
    },

    [SCREEN_3_2_2_A] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1 , SCREEN_3_2_1_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_2_A, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_2_2_A, NULL},
    },
    [SCREEN_4_2] ={
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_1_3, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_2, NULL},
      [SCREEN_SLIDE_LEFT]  =\
               {SCREEN_SLIDE_LEFT,  SCREEN_4_3_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_2, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},

    },
    [SCREEN_4_3_1] ={
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_2, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_3_2, NULL},
      [SCREEN_SLIDE_LEFT]  =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_1, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_3_1, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},              

    },
    [SCREEN_4_3_2] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_3_3, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_3_1, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_3_2, NULL},               
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_3_2, NULL},
    },
    [SCREEN_4_3_3] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_3_3, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_3_2, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_3_3, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_1, NULL},
    },
    [SCREEN_4_4_1] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_3_1, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_4_2, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_4_1, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_2, NULL},

    },

    [SCREEN_4_4_2] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_4_1, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_4_3, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_4_2, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_3, NULL},

    },

    [SCREEN_4_4_3] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_4_2, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_5, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
            [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_4_3, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_5, NULL},

    },

    [SCREEN_4_5] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_4_3, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_6, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
            [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_5, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_6, NULL},

    },



    [SCREEN_3_3_3_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_3_3_A, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_3_3_A, NULL},
    },
    [SCREEN_WEATHER] = {
     [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_MENU, NULL},

      [SCREEN_SLIDE_LEFT]  =\
              {SCREEN_SLIDE_LEFT, SCREEN_WEATHER_DETAILS, NULL},




    },



    [SCREEN_WEATHER_DETAILS] ={
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_WEATHER, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2,SCREEN_WEATHER_DETAILS, NULL},//Stay 
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_WEATHER_DETAILS_PLUS, NULL},
          [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_WEATHER, NULL},
    },
    [SCREEN_WEATHER_DETAILS_PLUS] ={
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_WEATHER, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2,SCREEN_WEATHER_DETAILS_PLUS, NULL},//Stay 
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_WEATHER_DETAILS_PLUS, NULL},
          [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_WEATHER_DETAILS, NULL},
    },


    [SCREEN_ALBUM_COVER] = {\
          [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_SLIDERS, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_PHOTO, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2,SCREEN_ALBUM_COVER, NULL},//Stay               
          [SCREEN_SLIDE_LEFT]  =\
          		{SCREEN_SLIDE_LEFT, SCREEN_FALL_SIMULATION, NULL},//
      			//{SCREEN_SLIDE_LEFT, SCREEN_3_1_B, NULL},//
    },

  /*  [SCREEN_IDLE] ={
          [SCREEN_CLICK] =\
                 //  {SCREEN_CLICK, SCREEN_PHOTO, NULL},  //test only
                 {SCREEN_CLICK, SCREEN_IDLE_HOME, NULL},

          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_IDLE, NULL},   
    },*/
    [SCREEN_IDLE_HOME] ={
          [SCREEN_CLICK] =\
                   {SCREEN_CLICK, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_IDLE_HOME, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_IDLE_HOME, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_IDLE_HOME, NULL},
    },
    [SCREEN_FALL] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_CALLING_SOS, clean_up_and_start_calling},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_2_5, del_auto_dial_timer},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_FALL, NULL},//
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, del_auto_dial_timer},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_FALL, NULL},
    },
    [SCREEN_PHOTO] = {\ 

      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_PHOTO, load_next_photo},
      [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_ALBUM_COVER, NULL}, 
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_PHOTO, NULL},                  
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_PHOTO, NULL},     
    },
    [SCREEN_SET_RTC] = {\
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_SET_RTC, NULL},       
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SET_RTC, NULL},   
    },
    [SCREEN_POWER_OFF] = {\
               //   [SCREEN_SLIDE_RIGHT]  =
               //    {SCREEN_SLIDE_RIGHT, SCREEN_SETTINGS, NULL},
    		  [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_POWER_OFF_CONFIRM, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_POWER_OFF, NULL},
         // [SCREEN_SLIDE_LEFT]  =\
          	//		{SCREEN_SLIDE_LEFT,  SCREEN_SYS_STATUS, NULL},//
                   //{SCREEN_SLIDE_LEFT, SCREEN_HR_START, NULL},//
    },
    [SCREEN_POWER_OFF_CONFIRM] = {\
    		  [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, power_enter_hibernate_mode},  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_POWER_OFF_CONFIRM, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF_CONFIRM, NULL},
    },
    
     [SCREEN_SYS_STATUS] = {\
               //   [SCREEN_SLIDE_RIGHT]  =
               //    {SCREEN_SLIDE_RIGHT, SCREEN_POWER_OFF, NULL},
    		  [SCREEN_BUTTON_1] =\
                    {SCREEN_BUTTON_1, SCREEN_DEVICE_INFO_SCROLL, NULL},  
          [SCREEN_BUTTON_2] =\
                    {SCREEN_BUTTON_2, SCREEN_POWER_OFF, NULL},  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SYS_STATUS, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT, SCREEN_FIRMWARE_UPDATE, NULL},//

    },   
     [SCREEN_TEST_ENTRANCE] = {\
          [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [SCREEN_BUTTON_0] =\
                  {SCREEN_BUTTON_0, SCREEN_TEST_ENTRANCE, clear_uid_action},
          [SCREEN_BUTTON_1] =\
                    {SCREEN_BUTTON_1, SCREEN_FACTORY_RESET, NULL}, 
	      [SCREEN_BUTTON_4] =\
	               {SCREEN_BUTTON_4, SCREEN_GREY_CARD_DATA_SCROLL, ui_update_grey_card_data_labels}, 
                   
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SYS_STATUS, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT, SCREEN_HEALTH_ACTIVITY, load_step_count},//

    },  
 
	  [SCREEN_FACTORY_RESET] = {\
	
	      [SCREEN_BUTTON_1] =\
	           {SCREEN_BUTTON_1, SCREEN_FACTORY_RESET, factory_reset},
	      [SCREEN_BUTTON_2] =\
	               {SCREEN_BUTTON_2, SCREEN_TEST_ENTRANCE, NULL},
	      [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_TEST_ENTRANCE, escape_factory_reset_screen},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2,SCREEN_FACTORY_RESET, NULL},

	},   
     [SCREEN_GREY_CARD_DATA_SCROLL] = {\
                 
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_TEST_ENTRANCE, clean_screen_test_entrance},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_GREY_CARD_DATA_SCROLL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT, SCREEN_LIGHT_LEAKAGE_DATA_SCROLL, NULL},//

    },  
     [SCREEN_LIGHT_LEAKAGE_DATA_SCROLL] = {\
                 
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_TEST_ENTRANCE, clean_screen_test_entrance},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_LIGHT_LEAKAGE_DATA_SCROLL, NULL},
          [SCREEN_SLIDE_RIGHT]  =\
          			{SCREEN_SLIDE_RIGHT, SCREEN_GREY_CARD_DATA_SCROLL, NULL},//

    }, 
     [SCREEN_SLIDERS] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_TEST_ENTRANCE, NULL},
    		  [SCREEN_BUTTON_1] =\
                    //{SCREEN_BUTTON_1, SCREEN_IDLE, NULL},  
                    {SCREEN_BUTTON_1, SCREEN_DEVICE_INFO_SCROLL, NULL},  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SLIDERS, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			//{SCREEN_SLIDE_LEFT, SCREEN_3_1_B, NULL},//
          			{SCREEN_SLIDE_LEFT, SCREEN_ALBUM_COVER, NULL},//

    },   

     [SCREEN_DEVICE_INFO_SCROLL] = {\
    
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_DEVICE_INFO_SCROLL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_DEVICE_INFO_SCROLL, NULL},   
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_FIRMWARE_UPDATE, NULL},                

    },   
    [SCREEN_SETTINGS] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_3_5_1, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_FIRMWARE_UPDATE, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SETTINGS, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF, NULL},   
	},
    [SCREEN_FIRMWARE_UPDATE] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_FIRMWARE_UPDATE, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_DEVICE_INFO_SCROLL, NULL},   
         [SCREEN_SLIDE_RIGHT] =\
               {SCREEN_SLIDE_RIGHT, SCREEN_SYS_STATUS, NULL},

	},	
    [SCREEN_SETTINGS_SPO2_BPM] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SETTINGS_SPO2_BPM, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF, NULL},   
	},
	[SCREEN_HR_START] = {\

      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [SCREEN_BUTTON_1] =\
                  {SCREEN_BUTTON_1, SCREEN_HR_MEASURING, NULL},
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_HR_START, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		          {SCREEN_SLIDE_LEFT, SCREEN_SPO2_START, NULL},  //Added by Breeze Ji 20251230
		[SCREEN_SLIDE_RIGHT]  =
                  {SCREEN_SLIDE_RIGHT, SCREEN_HEALTH_ACTIVITY, load_step_count},
	},

	[SCREEN_HR_MEASURING] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HR_MEASURING, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_HR_MEASURING, NULL},  //Added by Breeze Ji 20251230
	},
	[SCREEN_SPO2_START] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_HR_START, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [SCREEN_BUTTON_1] =\
                  {SCREEN_BUTTON_1, SCREEN_SPO2_MEASURING, NULL},
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_SPO2_START, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		              {SCREEN_SLIDE_LEFT, SCREEN_ENTRANCE_DATA_REPORT, NULL},
	},

	[SCREEN_SPO2_MEASURING] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SPO2_MEASURING, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_SPO2_MEASURING, NULL},  //Added by Breeze Ji 20251230
	},
	[SCREEN_HR_RESULT] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_HR_RESULT, NULL},
        [SCREEN_BUTTON_1] =\
                  // {SCREEN_BUTTON_1, SCREEN_SPO2_START, NULL}, 
                  {SCREEN_BUTTON_1, SCREEN_HR_START, NULL},    
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_HR_RESULT, NULL},
	},
	[SCREEN_SPO2_RESULT] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [SCREEN_BUTTON_1] =\
                  //{SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
                  {SCREEN_BUTTON_1, SCREEN_SPO2_START, NULL},  //Added by Breeze Ji 20251230  
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_SPO2_RESULT, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		              {SCREEN_SLIDE_LEFT, SCREEN_ENTRANCE_DATA_REPORT, NULL},  //Added by Breeze Ji 20251230
		              //{SCREEN_SLIDE_LEFT, SCREEN_HEALTH_DATA_SCROLL, NULL}, 
	},
	[SCREEN_ENTRANCE_DATA_REPORT] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_SPO2_START, NULL},

        [SCREEN_BUTTON_0] =\
                   	{SCREEN_BUTTON_0, SCREEN_HEALTH_DATA_SCROLL_SPO2, update_health_data_labels_spo2_wrapper},  //Added by liangxiaohu20260123   
        [SCREEN_BUTTON_1] =\
                   	{SCREEN_BUTTON_1, SCREEN_HEALTH_DATA_SCROLL, update_health_data_labels_wrapper},  //Added by liangxiaohu20260123  
        [SCREEN_BUTTON_2] =\
                   	{SCREEN_BUTTON_2, SCREEN_STEP_COUNT, load_step_count},  //Added by Breeze Ji 20251230 
        [EXTERNAL_PHY_BUTTON_1] =\
           			{EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_ENTRANCE_DATA_REPORT, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   			{SCREEN_SLIDE_LEFT, SCREEN_TEST_ENTRANCE, NULL}, 	
	
	},
	[SCREEN_HEALTH_DATA_SCROLL] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HEALTH_DATA_SCROLL, NULL},

          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_HEALTH_DATA_SCROLL, NULL},

	},
	[SCREEN_HEALTH_DATA_SCROLL_SPO2] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HEALTH_DATA_SCROLL_SPO2, NULL},

          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_HEALTH_DATA_SCROLL_SPO2, NULL},


	},
	[SCREEN_STEP_COUNT] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_STEP_COUNT, NULL},

          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_STEP_COUNT, NULL},

	},
    [SCREEN_4_5_B] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_7_1, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
         [SCREEN_BUTTON_1] =\
             {SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_5_B, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_4_5_C, NULL},   
		  
	},
    [SCREEN_4_5_C] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_5_B, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
         [SCREEN_BUTTON_1] =\
             {SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_5_C, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_4_6_B, NULL},  
		   //{SCREEN_SLIDE_LEFT, SCREEN_4_7_1, NULL},  
	},
	[SCREEN_4_6] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_5, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
         [SCREEN_BUTTON_1] =\
             {SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_6, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_4_7_1, NULL}, 
		   //{SCREEN_SLIDE_LEFT, SCREEN_4_5_B, NULL},   
	},
	
	[SCREEN_4_7_1] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_6, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_NEW_PHOTO, cancel_love},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_7_1, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_5_B, NULL},
              // {SCREEN_SLIDE_LEFT, SCREEN_4_6_B, NULL},

    },
    
    [SCREEN_NEW_PHOTO] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_NEW_PHOTO, show_love},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_7_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_NEW_PHOTO, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_NEW_PHOTO, NULL},
    },

    [SCREEN_4_6_B] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_5_C, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_6_B, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_8_A, NULL},

    },

    [SCREEN_4_8_A] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_6_B, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_8_A, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_8_B, NULL},

    },

    [SCREEN_4_8_B] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_8_A, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_8_B, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_A, NULL},

    },

    [SCREEN_4_9_A] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_8_B, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_B, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_A, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_B, NULL},

    },

    [SCREEN_4_9_B] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_9_A, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_C, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_B, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_C, NULL},

    },

    [SCREEN_4_9_C] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_9_B, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_D, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_C, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_D, NULL},

    },

    [SCREEN_4_9_D] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_4_9_C, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_1_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_D, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_1_1, NULL},

    },
    [SCREEN_FALL_SIMULATION] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_ALBUM_COVER, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_FALL, start_auto_dial_prepare},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_FALL_SIMULATION, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_3_1_B, NULL},//
	},
	[SCREEN_EMERGENCY_TRIGGERED] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, del_emergency_triggered_timer},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, del_emergency_triggered_timer},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_EMERGENCY_TRIGGERED, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_EMERGENCY_TRIGGERED, NULL},//
    },
	[SCREEN_TRIGGERING_EMERGENCY] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, del_emergency_trigger_timer},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, del_emergency_trigger_timer},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_TRIGGERING_EMERGENCY, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_TRIGGERING_EMERGENCY, NULL},//
    },
};
 #if 0

ButtonAction buttonActions[SCREEN_COUNT][MAX_BUTTON_COUNT] = {
    [SCREEN_CALLING_SOS] ={
      [SCREEN_CALLING_SOS_BUTTON_CANCEL] =\
               {SCREEN_CALLING_SOS_BUTTON_CANCEL, SCREEN_HOME, reset_calling_sos_screen},
    },
    [SCREEN_HOME] ={
		  [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1 , SCREEN_3_1_B, NULL},

          [SCREEN_CLICK] =\
                   {SCREEN_CLICK, SCREEN_3_1_B, NULL},  //The formal one 
                   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HOME, NULL},
                   
 //////////////////////////////////to be removed, for test only                  
        //  [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, 100, ui_start_charging},    
 /////////////////////////////////////////////////////////////                  
    },
    
 //////////////////////////////////to be removed, for test only     
    /* [SCREEN_CHARGING] ={   
                 
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, 100, ui_stop_charging},    
       
	},*/
 /////////////////////////////////////////////////////////////	
	
    [SCREEN_TOP_MENU] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1 , SCREEN_3_1_A, NULL},
    },
    //Type1
    [SCREEN_3_1_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_1, NULL},
          [SCREEN_CLICK]  =\
                   {SCREEN_CLICK, SCREEN_3_2_A, NULL},

          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_A, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_A, NULL},
    },
    [SCREEN_3_1_1] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_2, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_3_1_1,  load_next_memo_contact},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_1, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_1, NULL},
    },
    [SCREEN_3_1_2] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_3_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_2, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_CANCEL_MEMO_CALL, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_2, NULL},
    },
    [SCREEN_3_1_3_A] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_3_1_4, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_3_A, NULL},//Fake one
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_CANCEL_MEMO_CALL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_3_A, NULL},
    },
    [SCREEN_CANCEL_MEMO_CALL] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_3_1_B, NULL},
      [SCREEN_BUTTON_2] =\
               {SCREEN_BUTTON_1, SCREEN_3_1_B, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_3_1_B, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_CANCEL_MEMO_CALL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_CANCEL_MEMO_CALL, NULL},
    },
    [SCREEN_3_1_4] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_4, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_1_4, NULL},
    },

    [SCREEN_3_2_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_2_1_A, NULL},
          [SCREEN_CLICK]  =\
                   {SCREEN_CLICK, SCREEN_WEATHER, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_A, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_2_A, NULL},
    },
    [SCREEN_4_1_1] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_4_1_2, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_4_1_1, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_1_3, NULL},
    },
    [SCREEN_4_1_2] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_4_1_1, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_4_1_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_4_1_2, NULL}, //pause
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_1_2, NULL},
    },
    [SCREEN_4_1_3] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_4_1_3, NULL},
           [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_4_1_3, NULL},                  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_4_1_3, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_2, NULL},
    },   
    //Type2
        [SCREEN_2_5] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
               {EXTERNAL_PHY_BUTTON_2, SCREEN_2_5, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_2_5, NULL},
    },
    [SCREEN_3_5_2] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_5_2, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_3_5_1, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_5_2, NULL},            
    },
    [SCREEN_3_5_3] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_5_3, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_3_5_1, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_5_3, NULL},
    },
    
    [SCREEN_3_5_1] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_WEATHER, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_3_5_2, NULL},
      [SCREEN_BUTTON_2] =\
               {SCREEN_BUTTON_2, SCREEN_3_5_3, NULL},
      [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_5_1, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
      [SCREEN_SLIDE_LEFT]  =\
      			   {SCREEN_SLIDE_LEFT, SCREEN_SETTINGS, NULL},  
                   //{SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF, NULL},             
      

},

    //Type3
    [SCREEN_3_1_B] ={
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_FALL_SIMULATION, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_1_2, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_1_B, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                   {SCREEN_SLIDE_LEFT, SCREEN_3_2_B, NULL},
    },
    [SCREEN_3_2_B] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_3_3_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_B, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                   {SCREEN_SLIDE_LEFT, SCREEN_HR_START, NULL},
          [SCREEN_SLIDE_RIGHT]  =\
                   {SCREEN_SLIDE_RIGHT, SCREEN_3_1_B, NULL},
    },
    

    //Type4
    [SCREEN_3_2_1_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_3_2_2_A, NULL},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_3_2_1_A, load_next_call_contact},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_1_A, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_2_1_A, NULL},
    },

    [SCREEN_3_2_2_A] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1 , SCREEN_3_2_1_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_2_2_A, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_2_2_A, NULL},
    },
    [SCREEN_4_2] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_2, NULL},
      [SCREEN_SLIDE_LEFT]  =\
               {SCREEN_SLIDE_LEFT,  SCREEN_4_3_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_2, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},

    },
    [SCREEN_4_3_1] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_3_2, NULL},
      [SCREEN_SLIDE_LEFT]  =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_1, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_3_1, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},              

    },
    [SCREEN_4_3_2] ={
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_3_3, NULL},
      [EXTERNAL_PHY_BUTTON_1]  =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_3_1, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_3_2, NULL},               
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_4_3_2, NULL},
    },
    [SCREEN_4_3_3] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_3_3, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_3_2, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_3_3, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_1, NULL},
    },
    [SCREEN_4_4_1] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_4_2, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_4_1, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_2, NULL},

    },

    [SCREEN_4_4_2] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_4_3, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_4_2, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_4_3, NULL},

    },

    [SCREEN_4_4_3] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_5, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
            [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_4_3, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_5, NULL},

    },

    [SCREEN_4_5] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_4_6, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
            [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_5, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_6, NULL},

    },



    [SCREEN_3_3_3_A] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_3_3_3_A, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_3_3_3_A, NULL},
    },
    [SCREEN_WEATHER] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_WEATHER_DETAILS, NULL},
                 //   {SCREEN_CLICK, SCREEN_ALBUM_COVER, NULL},//Formal one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},    
            [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_WEATHER, NULL},                  
          [SCREEN_SLIDE_LEFT]  =\
                   {SCREEN_SLIDE_LEFT,  SCREEN_3_5_1, NULL},//
    },


    [SCREEN_WEATHER_DETAILS] ={
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_WEATHER, NULL}, 
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2,SCREEN_WEATHER_DETAILS, NULL},//Stay 
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_WEATHER_DETAILS, NULL},
    },

    [SCREEN_ALBUM_COVER] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_SYS_STATUS, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_PHOTO, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2,SCREEN_ALBUM_COVER, NULL},//Stay               
          [SCREEN_SLIDE_LEFT]  =\
          		{SCREEN_SLIDE_LEFT, SCREEN_FALL_SIMULATION, NULL},//
      			//{SCREEN_SLIDE_LEFT, SCREEN_3_1_B, NULL},//
    },

  /*  [SCREEN_IDLE] ={
          [SCREEN_CLICK] =\
                 //  {SCREEN_CLICK, SCREEN_PHOTO, NULL},  //test only
                 {SCREEN_CLICK, SCREEN_IDLE_HOME, NULL},

          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_IDLE, NULL},   
    },*/
    [SCREEN_IDLE_HOME] ={
          [SCREEN_CLICK] =\
                   {SCREEN_CLICK, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_IDLE_HOME, NULL},//Fake one
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_IDLE_HOME, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_IDLE_HOME, NULL},
    },
    [SCREEN_FALL] ={
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_CALLING_SOS, clean_up_and_start_calling},
          [SCREEN_BUTTON_2] =\
                   {SCREEN_BUTTON_2, SCREEN_2_5, del_auto_dial_timer},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_FALL, NULL},//
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, del_auto_dial_timer},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_FALL, NULL},
    },
    [SCREEN_PHOTO] = {\ 

      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_PHOTO, load_next_photo},
      [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_ALBUM_COVER, NULL}, 
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_PHOTO, NULL},                  
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_PHOTO, NULL},     
    },
    [SCREEN_SET_RTC] = {\
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_SET_RTC, NULL},       
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SET_RTC, NULL},   
    },
    [SCREEN_POWER_OFF] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_SETTINGS, NULL},
    		  [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_POWER_OFF_CONFIRM, NULL},
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_POWER_OFF, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_SYS_STATUS, NULL},//
                   //{SCREEN_SLIDE_LEFT, SCREEN_HR_START, NULL},//
    },
    [SCREEN_POWER_OFF_CONFIRM] = {\
    		  [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_HOME, power_enter_hibernate_mode},  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_POWER_OFF_CONFIRM, NULL},
           [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF_CONFIRM, NULL},
    },
    
     [SCREEN_SYS_STATUS] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_POWER_OFF, NULL},
    		  [SCREEN_BUTTON_1] =\
                    //{SCREEN_BUTTON_1, SCREEN_IDLE, NULL},  
                    {SCREEN_BUTTON_1, SCREEN_DEVICE_INFO_SCROLL, NULL},  
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SYS_STATUS, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			//{SCREEN_SLIDE_LEFT, SCREEN_3_1_B, NULL},//
          			{SCREEN_SLIDE_LEFT, SCREEN_ALBUM_COVER, NULL},//

    },   
    //  [SCREEN_IDLE] ={
     [SCREEN_DEVICE_INFO_SCROLL] = {\
    
          [EXTERNAL_PHY_BUTTON_1]  =\
                   {EXTERNAL_PHY_BUTTON_1, SCREEN_SYS_STATUS, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_DEVICE_INFO_SCROLL, NULL},
          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_DEVICE_INFO_SCROLL, NULL},                   

    },   
    [SCREEN_SETTINGS] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_3_5_1, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [SCREEN_BUTTON_1] =\
                   {SCREEN_BUTTON_1, SCREEN_FIRMWARE_UPDATE, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SETTINGS, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF, NULL},   
	},
    [SCREEN_FIRMWARE_UPDATE] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_SETTINGS, NULL},
  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_FIRMWARE_UPDATE, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_FIRMWARE_UPDATE, NULL},   
	},	
    [SCREEN_SETTINGS_SPO2_BPM] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SETTINGS_SPO2_BPM, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_POWER_OFF, NULL},   
	},
	[SCREEN_HR_START] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_3_2_B, NULL},

      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [SCREEN_BUTTON_1] =\
                  {SCREEN_BUTTON_1, SCREEN_HR_MEASURING, NULL},
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_HR_START, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		              {SCREEN_SLIDE_LEFT, SCREEN_SPO2_START, NULL},  //Added by Breeze Ji 20251230
	},

	[SCREEN_HR_MEASURING] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HR_MEASURING, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_HR_MEASURING, NULL},  //Added by Breeze Ji 20251230
	},
	[SCREEN_SPO2_START] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_HR_START, NULL},
      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [SCREEN_BUTTON_1] =\
                  {SCREEN_BUTTON_1, SCREEN_SPO2_MEASURING, NULL},
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_SPO2_START, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		              {SCREEN_SLIDE_LEFT, SCREEN_ENTRANCE_DATA_REPORT, NULL},
	},

	[SCREEN_SPO2_MEASURING] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},   
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_SPO2_MEASURING, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_SPO2_MEASURING, NULL},  //Added by Breeze Ji 20251230
	},
	[SCREEN_HR_RESULT] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_HR_RESULT, NULL},
        [SCREEN_BUTTON_1] =\
                  // {SCREEN_BUTTON_1, SCREEN_SPO2_START, NULL}, 
                  {SCREEN_BUTTON_1, SCREEN_HR_START, NULL},    
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_HR_RESULT, NULL},
	},
	[SCREEN_SPO2_RESULT] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
                  {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
        [SCREEN_BUTTON_1] =\
                  //{SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
                  {SCREEN_BUTTON_1, SCREEN_SPO2_START, NULL},  //Added by Breeze Ji 20251230  
        [EXTERNAL_PHY_BUTTON_2]  =\
                  {EXTERNAL_PHY_BUTTON_2, SCREEN_SPO2_RESULT, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		              {SCREEN_SLIDE_LEFT, SCREEN_ENTRANCE_DATA_REPORT, NULL},  //Added by Breeze Ji 20251230
		              //{SCREEN_SLIDE_LEFT, SCREEN_HEALTH_DATA_SCROLL, NULL}, 
	},
	[SCREEN_ENTRANCE_DATA_REPORT] = {\
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_SPO2_START, NULL},

        [SCREEN_BUTTON_0] =\
                   	{SCREEN_BUTTON_0, SCREEN_HEALTH_DATA_SCROLL_SPO2, update_health_data_labels_spo2_wrapper},  //Added liangxiaohu20260123    
        [SCREEN_BUTTON_1] =\
                   	{SCREEN_BUTTON_1, SCREEN_HEALTH_DATA_SCROLL, update_health_data_labels_wrapper},  //Added by liangxiaohu 20260123
        [SCREEN_BUTTON_2] =\
                   	{SCREEN_BUTTON_2, SCREEN_STEP_COUNT, load_step_count},  //Added by Breeze Ji 20251230 
        [EXTERNAL_PHY_BUTTON_1] =\
           			{EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_ENTRANCE_DATA_REPORT, NULL},
        [SCREEN_SLIDE_LEFT]  =\
		   			{SCREEN_SLIDE_LEFT, SCREEN_WEATHER, NULL}, 	
	
	},
	[SCREEN_HEALTH_DATA_SCROLL] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HEALTH_DATA_SCROLL, NULL},

          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_HEALTH_DATA_SCROLL, NULL},

	},
	[SCREEN_HEALTH_DATA_SCROLL_SPO2] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_HEALTH_DATA_SCROLL_SPO2, NULL},

          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_HEALTH_DATA_SCROLL_SPO2, NULL},


	},
	[SCREEN_STEP_COUNT] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_ENTRANCE_DATA_REPORT, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_STEP_COUNT, NULL},

          [SCREEN_SLIDE_LEFT]  =\
          			{SCREEN_SLIDE_LEFT,  SCREEN_STEP_COUNT, NULL},

	},
    [SCREEN_4_5_B] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
         [SCREEN_BUTTON_1] =\
             {SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_5_B, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_4_5_C, NULL},   
		  
	},
    [SCREEN_4_5_C] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
         [SCREEN_BUTTON_1] =\
             {SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_5_C, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_4_6_B, NULL},  
		   //{SCREEN_SLIDE_LEFT, SCREEN_4_7_1, NULL},  
	},
	[SCREEN_4_6] = {\
      	[EXTERNAL_PHY_BUTTON_1] =\
           {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
         [SCREEN_BUTTON_1] =\
             {SCREEN_BUTTON_1, SCREEN_HOME, NULL},  
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_6, NULL},
		[SCREEN_SLIDE_LEFT]  =\
		   {SCREEN_SLIDE_LEFT, SCREEN_4_7_1, NULL}, 
		   //{SCREEN_SLIDE_LEFT, SCREEN_4_5_B, NULL},   
	},
	
	[SCREEN_4_7_1] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_NEW_PHOTO, cancel_love},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_7_1, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_5_B, NULL},
              // {SCREEN_SLIDE_LEFT, SCREEN_4_6_B, NULL},

    },
    
    [SCREEN_NEW_PHOTO] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_NEW_PHOTO, show_love},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_7_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_NEW_PHOTO, NULL},
          [SCREEN_SLIDE_LEFT]  =\
                  {SCREEN_SLIDE_LEFT, SCREEN_NEW_PHOTO, NULL},
    },

    [SCREEN_4_6_B] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_6_B, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_8_A, NULL},

    },

    [SCREEN_4_8_A] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_8_A, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_8_B, NULL},

    },

    [SCREEN_4_8_B] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_A, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_8_B, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_A, NULL},

    },

    [SCREEN_4_9_A] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_B, NULL},
           [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_A, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_B, NULL},

    },

    [SCREEN_4_9_B] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_C, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_B, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_C, NULL},

    },

    [SCREEN_4_9_C] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_9_D, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_C, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_9_D, NULL},

    },

    [SCREEN_4_9_D] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, NULL},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_4_1_1, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_4_9_D, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_4_1_1, NULL},

    },
    [SCREEN_FALL_SIMULATION] = {
                  [SCREEN_SLIDE_RIGHT]  =
                   {SCREEN_SLIDE_RIGHT, SCREEN_ALBUM_COVER, NULL},
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_FALL, start_auto_dial_prepare},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, NULL},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_FALL_SIMULATION, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_3_1_B, NULL},//
	},
	[SCREEN_EMERGENCY_TRIGGERED] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, del_emergency_triggered_timer},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, del_emergency_triggered_timer},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_EMERGENCY_TRIGGERED, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_EMERGENCY_TRIGGERED, NULL},//
    },
	[SCREEN_TRIGGERING_EMERGENCY] = {
      [SCREEN_BUTTON_1] =\
               {SCREEN_BUTTON_1, SCREEN_HOME, del_emergency_trigger_timer},
      [EXTERNAL_PHY_BUTTON_1] =\
               {EXTERNAL_PHY_BUTTON_1, SCREEN_HOME, del_emergency_trigger_timer},
          [EXTERNAL_PHY_BUTTON_2]  =\
                   {EXTERNAL_PHY_BUTTON_2, SCREEN_TRIGGERING_EMERGENCY, NULL},
      [SCREEN_SLIDE_LEFT] =\
               {SCREEN_SLIDE_LEFT, SCREEN_TRIGGERING_EMERGENCY, NULL},//
    },
};
#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
#endif /*MAIN_TABLES_H*/
