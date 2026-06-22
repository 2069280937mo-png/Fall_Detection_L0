#ifndef __pah831x_factory_test_V3_H
#define __pah831x_factory_test_V3_H

// c
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>



typedef enum {

    pah_verify_ch_t,
    pah_verify_ch_a,
    pah_verify_ch_b,
    pah_verify_ch_c,
	pah_verify_ch_d,
    pah_verify_ch_num,

} pah_verify_ch_e;


typedef struct {

    uint16_t    value;

    uint16_t    min;
    bool        min_enabled_verify;
    bool        min_verified_success;

    uint16_t    max;
    bool        max_enabled_verify;
    bool        max_verified_success;

} pah_verify_ch_adc_data_s;


typedef struct {

    pah_verify_ch_adc_data_s ch_adc_data[pah_verify_ch_num];

} pah_verify_adc_data_s;


static const uint16_t Brightness_PCB_Only_Spec_test_1_Side_A_2_LED[][3]=
{
{0,  2500,  7500}, //check_ch_t_ppg_en      ,Brightness_PCB_Only_touch_min    , Brightness_PCB_Only_touch_min
{1, 32000, 63488}, //check_ch_a_ppg1_on_en ,Brightness_PCB_Only_ch_a_ppg1_on_min , Brightness_PCB_Only_ch_a_ppg1_on_max
{1, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_PCB_Only_ch_a_ppg1_off_min, Brightness_PCB_Only_ch_a_ppg1_off_max
{1, 32000, 63488}, //check_ch_a_ppg2_on_en ,Brightness_PCB_Only_ch_a_ppg2_on_min , Brightness_PCB_Only_ch_a_ppg2_on_max
{1, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_PCB_Only_ch_a_ppg2_off_min, Brightness_PCB_Only_ch_a_ppg2_off_max
{1, 32000, 63488}, //check_ch_b_ppg1_on_en ,Brightness_PCB_Only_ch_b_ppg1_on_min , Brightness_PCB_Only_ch_b_ppg1_on_max
{1, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_PCB_Only_ch_b_ppg1_off_min, Brightness_PCB_Only_ch_b_ppg1_off_max
{1, 32000, 63488}, //check_ch_b_ppg2_on_en ,Brightness_PCB_Only_ch_b_ppg2_on_min , Brightness_PCB_Only_ch_b_ppg2_on_max
{1, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_PCB_Only_ch_b_ppg2_off_min, Brightness_PCB_Only_ch_b_ppg2_off_max
{1, 32000, 63488}, //check_ch_c_ppg1_on_en ,Brightness_PCB_Only_ch_c_ppg1_on_min , Brightness_PCB_Only_ch_c_ppg1_on_max
{1, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_PCB_Only_ch_c_ppg1_off_min, Brightness_PCB_Only_ch_c_ppg1_off_max
{1, 32000, 63488}, //check_ch_c_ppg2_on_en ,Brightness_PCB_Only_ch_c_ppg2_on_min , Brightness_PCB_Only_ch_c_ppg2_on_max
{1, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_PCB_Only_ch_c_ppg2_off_min, Brightness_PCB_Only_ch_c_ppg2_off_max
{0, 32000, 63488}, //check_ch_d_ppg1_on_en ,Brightness_PCB_Only_ch_d_ppg1_on_min , Brightness_PCB_Only_ch_d_ppg1_on_max
{0, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_PCB_Only_ch_d_ppg1_off_min, Brightness_PCB_Only_ch_d_ppg1_off_max
{0, 32000, 63488}, //check_ch_d_ppg2_on_en ,Brightness_PCB_Only_ch_d_ppg2_on_min , Brightness_PCB_Only_ch_d_ppg2_on_max
{0, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_PCB_Only_ch_d_ppg2_off_min, Brightness_PCB_Only_ch_d_ppg2_off_max
{0, 32000, 63488}, //check_ch_e_ppg1_on_en ,Brightness_PCB_Only_ch_e_ppg1_on_min , Brightness_PCB_Only_ch_e_ppg1_on_max
{0, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_PCB_Only_ch_e_ppg1_off_min, Brightness_PCB_Only_ch_e_ppg1_off_max
{0, 32000, 63488}, //check_ch_e_ppg2_on_en ,Brightness_PCB_Only_ch_e_ppg2_on_min , Brightness_PCB_Only_ch_e_ppg2_on_max
{0, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_PCB_Only_ch_e_ppg2_off_min, Brightness_PCB_Only_ch_e_ppg2_off_max
{0, 32000, 63488}, //check_ch_f_ppg1_on_en ,Brightness_PCB_Only_ch_f_ppg1_on_min , Brightness_PCB_Only_ch_f_ppg1_on_max
{0, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_PCB_Only_ch_f_ppg1_off_min, Brightness_PCB_Only_ch_f_ppg1_off_max
{0, 32000, 63488}, //check_ch_f_ppg2_on_en ,Brightness_PCB_Only_ch_f_ppg2_on_min , Brightness_PCB_Only_ch_f_ppg2_on_max
{0, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_PCB_Only_ch_f_ppg2_off_min, Brightness_PCB_Only_ch_f_ppg2_off_max

};

static const uint16_t Brightness_PCB_Only_Spec_test_2_Side_B_2_LED[][3]=
{
{0,  2500,  7500}, //check_ch_t_ppg_en      ,Brightness_PCB_Only_touch_min    , Brightness_PCB_Only_touch_min
{0, 32000, 63488}, //check_ch_a_ppg1_on_en ,Brightness_PCB_Only_ch_a_ppg1_on_min , Brightness_PCB_Only_ch_a_ppg1_on_max
{0, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_PCB_Only_ch_a_ppg1_off_min, Brightness_PCB_Only_ch_a_ppg1_off_max
{0, 32000, 63488}, //check_ch_a_ppg2_on_en ,Brightness_PCB_Only_ch_a_ppg2_on_min , Brightness_PCB_Only_ch_a_ppg2_on_max
{0, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_PCB_Only_ch_a_ppg2_off_min, Brightness_PCB_Only_ch_a_ppg2_off_max
{0, 32000, 63488}, //check_ch_b_ppg1_on_en ,Brightness_PCB_Only_ch_b_ppg1_on_min , Brightness_PCB_Only_ch_b_ppg1_on_max
{0, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_PCB_Only_ch_b_ppg1_off_min, Brightness_PCB_Only_ch_b_ppg1_off_max
{0, 32000, 63488}, //check_ch_b_ppg2_on_en ,Brightness_PCB_Only_ch_b_ppg2_on_min , Brightness_PCB_Only_ch_b_ppg2_on_max
{0, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_PCB_Only_ch_b_ppg2_off_min, Brightness_PCB_Only_ch_b_ppg2_off_max
{0, 32000, 63488}, //check_ch_c_ppg1_on_en ,Brightness_PCB_Only_ch_c_ppg1_on_min , Brightness_PCB_Only_ch_c_ppg1_on_max
{0, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_PCB_Only_ch_c_ppg1_off_min, Brightness_PCB_Only_ch_c_ppg1_off_max
{0, 32000, 63488}, //check_ch_c_ppg2_on_en ,Brightness_PCB_Only_ch_c_ppg2_on_min , Brightness_PCB_Only_ch_c_ppg2_on_max
{0, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_PCB_Only_ch_c_ppg2_off_min, Brightness_PCB_Only_ch_c_ppg2_off_max
{1, 32000, 63488}, //check_ch_d_ppg1_on_en ,Brightness_PCB_Only_ch_d_ppg1_on_min , Brightness_PCB_Only_ch_d_ppg1_on_max
{1, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_PCB_Only_ch_d_ppg1_off_min, Brightness_PCB_Only_ch_d_ppg1_off_max
{1, 32000, 63488}, //check_ch_d_ppg2_on_en ,Brightness_PCB_Only_ch_d_ppg2_on_min , Brightness_PCB_Only_ch_d_ppg2_on_max
{1, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_PCB_Only_ch_d_ppg2_off_min, Brightness_PCB_Only_ch_d_ppg2_off_max
{1, 32000, 63488}, //check_ch_e_ppg1_on_en ,Brightness_PCB_Only_ch_e_ppg1_on_min , Brightness_PCB_Only_ch_e_ppg1_on_max
{1, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_PCB_Only_ch_e_ppg1_off_min, Brightness_PCB_Only_ch_e_ppg1_off_max
{1, 32000, 63488}, //check_ch_e_ppg2_on_en ,Brightness_PCB_Only_ch_e_ppg2_on_min , Brightness_PCB_Only_ch_e_ppg2_on_max
{1, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_PCB_Only_ch_e_ppg2_off_min, Brightness_PCB_Only_ch_e_ppg2_off_max
{1, 32000, 63488}, //check_ch_f_ppg1_on_en ,Brightness_PCB_Only_ch_f_ppg1_on_min , Brightness_PCB_Only_ch_f_ppg1_on_max
{1, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_PCB_Only_ch_f_ppg1_off_min, Brightness_PCB_Only_ch_f_ppg1_off_max
{1, 32000, 63488}, //check_ch_f_ppg2_on_en ,Brightness_PCB_Only_ch_f_ppg2_on_min , Brightness_PCB_Only_ch_f_ppg2_on_max
{1, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_PCB_Only_ch_f_ppg2_off_min, Brightness_PCB_Only_ch_f_ppg2_off_max

};


static const uint16_t Brightness_with_cover_Spec_test_1_Side_A_2_LED[][3]=
{
{1,  1700,  7800}, //check_ch_t_ppg_en     ,Brightness_with_cover_touch_min         , Brightness_with_cover_touch_min      
{1,  7500, 30000}, //check_ch_a_ppg1_en    ,Brightness_with_cover_ch_a_ppg1_min     , Brightness_with_cover_ch_a_ppg1_max
{1, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_with_cover_ch_a_ppg1_off_min , Brightness_with_cover_ch_a_ppg1_off_max
{1,  7500, 30000}, //check_ch_a_ppg2_en    ,Brightness_with_cover_ch_a_ppg2_min     , Brightness_with_cover_ch_a_ppg2_max
{1, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_with_cover_ch_a_ppg2_off_min , Brightness_with_cover_ch_a_ppg2_off_max
{1,  7500, 30000}, //check_ch_b_ppg1_en    ,Brightness_with_cover_ch_b_ppg1_min     , Brightness_with_cover_ch_b_ppg1_max
{1, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_with_cover_ch_b_ppg1_off_min , Brightness_with_cover_ch_b_ppg1_off_max
{1,  7500, 30000}, //check_ch_b_ppg2_en    ,Brightness_with_cover_ch_b_ppg2_min     , Brightness_with_cover_ch_b_ppg2_max
{1, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_with_cover_ch_b_ppg2_off_min , Brightness_with_cover_ch_b_ppg2_off_max
{1,  7500, 30000}, //check_ch_c_ppg1_en    ,Brightness_with_cover_ch_c_ppg1_min     , Brightness_with_cover_ch_c_ppg1_max
{1, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_with_cover_ch_c_ppg1_off_min , Brightness_with_cover_ch_c_ppg1_off_max
{1,  7500, 30000}, //check_ch_c_ppg2_en    ,Brightness_with_cover_ch_c_ppg2_min     , Brightness_with_cover_ch_c_ppg2_max
{1, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_with_cover_ch_c_ppg2_off_min , Brightness_with_cover_ch_c_ppg2_off_max
{0,  7500, 30000}, //check_ch_d_ppg1_en    ,Brightness_with_cover_ch_d_ppg1_min     , Brightness_with_cover_ch_d_ppg1_max
{0, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_with_cover_ch_d_ppg1_off_min , Brightness_with_cover_ch_d_ppg1_off_max
{0,  7500, 30000}, //check_ch_d_ppg2_en    ,Brightness_with_cover_ch_d_ppg2_min     , Brightness_with_cover_ch_d_ppg2_max
{0, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_with_cover_ch_d_ppg2_off_min , Brightness_with_cover_ch_d_ppg2_off_max
{0,  7500, 30000}, //check_ch_e_ppg1_en    ,Brightness_with_cover_ch_e_ppg1_min     , Brightness_with_cover_ch_e_ppg1_max
{0, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_with_cover_ch_e_ppg1_off_min , Brightness_with_cover_ch_e_ppg1_off_max
{0,  7500, 30000}, //check_ch_e_ppg2_en    ,Brightness_with_cover_ch_e_ppg2_min     , Brightness_with_cover_ch_e_ppg2_max
{0, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_with_cover_ch_e_ppg2_off_min , Brightness_with_cover_ch_e_ppg2_off_max
{0,  7500, 30000}, //check_ch_f_ppg1_en    ,Brightness_with_cover_ch_f_ppg1_min     , Brightness_with_cover_ch_f_ppg1_max
{0, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_with_cover_ch_f_ppg1_off_min , Brightness_with_cover_ch_f_ppg1_off_max
{0,  7500, 30000}, //check_ch_f_ppg2_en    ,Brightness_with_cover_ch_f_ppg2_min     , Brightness_with_cover_ch_f_ppg2_max
{0, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_with_cover_ch_f_ppg2_off_min , Brightness_with_cover_ch_f_ppg2_off_max



};

static const uint16_t Brightness_with_cover_Spec_test_2_Side_B_2_LED[][3]=
{
{0,  1700,  7800}, //check_ch_t_ppg_en     ,Brightness_with_cover_touch_min         , Brightness_with_cover_touch_min      
{0,  7500, 30000}, //check_ch_a_ppg1_en    ,Brightness_with_cover_ch_a_ppg1_min     , Brightness_with_cover_ch_a_ppg1_max
{0, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_with_cover_ch_a_ppg1_off_min , Brightness_with_cover_ch_a_ppg1_off_max
{0,  7500, 30000}, //check_ch_a_ppg2_en    ,Brightness_with_cover_ch_a_ppg2_min     , Brightness_with_cover_ch_a_ppg2_max
{0, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_with_cover_ch_a_ppg2_off_min , Brightness_with_cover_ch_a_ppg2_off_max
{0,  7500, 30000}, //check_ch_b_ppg1_en    ,Brightness_with_cover_ch_b_ppg1_min     , Brightness_with_cover_ch_b_ppg1_max
{0, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_with_cover_ch_b_ppg1_off_min , Brightness_with_cover_ch_b_ppg1_off_max
{0,  7500, 30000}, //check_ch_b_ppg2_en    ,Brightness_with_cover_ch_b_ppg2_min     , Brightness_with_cover_ch_b_ppg2_max
{0, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_with_cover_ch_b_ppg2_off_min , Brightness_with_cover_ch_b_ppg2_off_max
{0,  7500, 30000}, //check_ch_c_ppg1_en    ,Brightness_with_cover_ch_c_ppg1_min     , Brightness_with_cover_ch_c_ppg1_max
{0, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_with_cover_ch_c_ppg1_off_min , Brightness_with_cover_ch_c_ppg1_off_max
{0,  7500, 30000}, //check_ch_c_ppg2_en    ,Brightness_with_cover_ch_c_ppg2_min     , Brightness_with_cover_ch_c_ppg2_max
{0, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_with_cover_ch_c_ppg2_off_min , Brightness_with_cover_ch_c_ppg2_off_max
{1,  7500, 30000}, //check_ch_d_ppg1_en    ,Brightness_with_cover_ch_d_ppg1_min     , Brightness_with_cover_ch_d_ppg1_max
{1, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_with_cover_ch_d_ppg1_off_min , Brightness_with_cover_ch_d_ppg1_off_max
{1,  7500, 30000}, //check_ch_d_ppg2_en    ,Brightness_with_cover_ch_d_ppg2_min     , Brightness_with_cover_ch_d_ppg2_max
{1, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_with_cover_ch_d_ppg2_off_min , Brightness_with_cover_ch_d_ppg2_off_max
{1,  7500, 30000}, //check_ch_e_ppg1_en    ,Brightness_with_cover_ch_e_ppg1_min     , Brightness_with_cover_ch_e_ppg1_max
{1, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_with_cover_ch_e_ppg1_off_min , Brightness_with_cover_ch_e_ppg1_off_max
{1,  7500, 30000}, //check_ch_e_ppg2_en    ,Brightness_with_cover_ch_e_ppg2_min     , Brightness_with_cover_ch_e_ppg2_max
{1, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_with_cover_ch_e_ppg2_off_min , Brightness_with_cover_ch_e_ppg2_off_max
{1,  7500, 30000}, //check_ch_f_ppg1_en    ,Brightness_with_cover_ch_f_ppg1_min     , Brightness_with_cover_ch_f_ppg1_max
{1, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_with_cover_ch_f_ppg1_off_min , Brightness_with_cover_ch_f_ppg1_off_max
{1,  7500, 30000}, //check_ch_f_ppg2_en    ,Brightness_with_cover_ch_f_ppg2_min     , Brightness_with_cover_ch_f_ppg2_max
{1, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_with_cover_ch_f_ppg2_off_min , Brightness_with_cover_ch_f_ppg2_off_max


};

static const uint16_t Brightness_PCB_Only_Spec_test_1_Side_A_1_LED[][3]=
{
{0,  2500,  7500}, //check_ch_t_ppg_en      ,Brightness_PCB_Only_touch_min    , Brightness_PCB_Only_touch_min
{1, 32000, 63488}, //check_ch_a_ppg1_on_en ,Brightness_PCB_Only_ch_a_ppg1_on_min , Brightness_PCB_Only_ch_a_ppg1_on_max
{1, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_PCB_Only_ch_a_ppg1_off_min, Brightness_PCB_Only_ch_a_ppg1_off_max
{1, 32000, 63488}, //check_ch_a_ppg2_on_en ,Brightness_PCB_Only_ch_a_ppg2_on_min , Brightness_PCB_Only_ch_a_ppg2_on_max
{1, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_PCB_Only_ch_a_ppg2_off_min, Brightness_PCB_Only_ch_a_ppg2_off_max
{1, 32000, 63488}, //check_ch_b_ppg1_on_en ,Brightness_PCB_Only_ch_b_ppg1_on_min , Brightness_PCB_Only_ch_b_ppg1_on_max
{1, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_PCB_Only_ch_b_ppg1_off_min, Brightness_PCB_Only_ch_b_ppg1_off_max
{1, 32000, 63488}, //check_ch_b_ppg2_on_en ,Brightness_PCB_Only_ch_b_ppg2_on_min , Brightness_PCB_Only_ch_b_ppg2_on_max
{1, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_PCB_Only_ch_b_ppg2_off_min, Brightness_PCB_Only_ch_b_ppg2_off_max
{1, 32000, 63488}, //check_ch_c_ppg1_on_en ,Brightness_PCB_Only_ch_c_ppg1_on_min , Brightness_PCB_Only_ch_c_ppg1_on_max
{1, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_PCB_Only_ch_c_ppg1_off_min, Brightness_PCB_Only_ch_c_ppg1_off_max
{1, 32000, 63488}, //check_ch_c_ppg2_on_en ,Brightness_PCB_Only_ch_c_ppg2_on_min , Brightness_PCB_Only_ch_c_ppg2_on_max
{1, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_PCB_Only_ch_c_ppg2_off_min, Brightness_PCB_Only_ch_c_ppg2_off_max
{0, 32000, 63488}, //check_ch_d_ppg1_on_en ,Brightness_PCB_Only_ch_d_ppg1_on_min , Brightness_PCB_Only_ch_d_ppg1_on_max
{0, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_PCB_Only_ch_d_ppg1_off_min, Brightness_PCB_Only_ch_d_ppg1_off_max
{0, 32000, 63488}, //check_ch_d_ppg2_on_en ,Brightness_PCB_Only_ch_d_ppg2_on_min , Brightness_PCB_Only_ch_d_ppg2_on_max
{0, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_PCB_Only_ch_d_ppg2_off_min, Brightness_PCB_Only_ch_d_ppg2_off_max
{0, 32000, 63488}, //check_ch_e_ppg1_on_en ,Brightness_PCB_Only_ch_e_ppg1_on_min , Brightness_PCB_Only_ch_e_ppg1_on_max
{0, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_PCB_Only_ch_e_ppg1_off_min, Brightness_PCB_Only_ch_e_ppg1_off_max
{0, 32000, 63488}, //check_ch_e_ppg2_on_en ,Brightness_PCB_Only_ch_e_ppg2_on_min , Brightness_PCB_Only_ch_e_ppg2_on_max
{0, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_PCB_Only_ch_e_ppg2_off_min, Brightness_PCB_Only_ch_e_ppg2_off_max
{0, 32000, 63488}, //check_ch_f_ppg1_on_en ,Brightness_PCB_Only_ch_f_ppg1_on_min , Brightness_PCB_Only_ch_f_ppg1_on_max
{0, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_PCB_Only_ch_f_ppg1_off_min, Brightness_PCB_Only_ch_f_ppg1_off_max
{0, 32000, 63488}, //check_ch_f_ppg2_on_en ,Brightness_PCB_Only_ch_f_ppg2_on_min , Brightness_PCB_Only_ch_f_ppg2_on_max
{0, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_PCB_Only_ch_f_ppg2_off_min, Brightness_PCB_Only_ch_f_ppg2_off_max

};

static const uint16_t Brightness_PCB_Only_Spec_test_2_Side_B_1_LED[][3]=
{
{0,  2500,  7500}, //check_ch_t_ppg_en      ,Brightness_PCB_Only_touch_min    , Brightness_PCB_Only_touch_min
{0, 32000, 63488}, //check_ch_a_ppg1_on_en ,Brightness_PCB_Only_ch_a_ppg1_on_min , Brightness_PCB_Only_ch_a_ppg1_on_max
{0, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_PCB_Only_ch_a_ppg1_off_min, Brightness_PCB_Only_ch_a_ppg1_off_max
{0, 32000, 63488}, //check_ch_a_ppg2_on_en ,Brightness_PCB_Only_ch_a_ppg2_on_min , Brightness_PCB_Only_ch_a_ppg2_on_max
{0, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_PCB_Only_ch_a_ppg2_off_min, Brightness_PCB_Only_ch_a_ppg2_off_max
{0, 32000, 63488}, //check_ch_b_ppg1_on_en ,Brightness_PCB_Only_ch_b_ppg1_on_min , Brightness_PCB_Only_ch_b_ppg1_on_max
{0, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_PCB_Only_ch_b_ppg1_off_min, Brightness_PCB_Only_ch_b_ppg1_off_max
{0, 32000, 63488}, //check_ch_b_ppg2_on_en ,Brightness_PCB_Only_ch_b_ppg2_on_min , Brightness_PCB_Only_ch_b_ppg2_on_max
{0, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_PCB_Only_ch_b_ppg2_off_min, Brightness_PCB_Only_ch_b_ppg2_off_max
{0, 32000, 63488}, //check_ch_c_ppg1_on_en ,Brightness_PCB_Only_ch_c_ppg1_on_min , Brightness_PCB_Only_ch_c_ppg1_on_max
{0, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_PCB_Only_ch_c_ppg1_off_min, Brightness_PCB_Only_ch_c_ppg1_off_max
{0, 32000, 63488}, //check_ch_c_ppg2_on_en ,Brightness_PCB_Only_ch_c_ppg2_on_min , Brightness_PCB_Only_ch_c_ppg2_on_max
{0, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_PCB_Only_ch_c_ppg2_off_min, Brightness_PCB_Only_ch_c_ppg2_off_max
{1, 32000, 63488}, //check_ch_d_ppg1_on_en ,Brightness_PCB_Only_ch_d_ppg1_on_min , Brightness_PCB_Only_ch_d_ppg1_on_max
{1, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_PCB_Only_ch_d_ppg1_off_min, Brightness_PCB_Only_ch_d_ppg1_off_max
{1, 32000, 63488}, //check_ch_d_ppg2_on_en ,Brightness_PCB_Only_ch_d_ppg2_on_min , Brightness_PCB_Only_ch_d_ppg2_on_max
{1, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_PCB_Only_ch_d_ppg2_off_min, Brightness_PCB_Only_ch_d_ppg2_off_max
{1, 32000, 63488}, //check_ch_e_ppg1_on_en ,Brightness_PCB_Only_ch_e_ppg1_on_min , Brightness_PCB_Only_ch_e_ppg1_on_max
{1, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_PCB_Only_ch_e_ppg1_off_min, Brightness_PCB_Only_ch_e_ppg1_off_max
{1, 32000, 63488}, //check_ch_e_ppg2_on_en ,Brightness_PCB_Only_ch_e_ppg2_on_min , Brightness_PCB_Only_ch_e_ppg2_on_max
{1, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_PCB_Only_ch_e_ppg2_off_min, Brightness_PCB_Only_ch_e_ppg2_off_max
{1, 32000, 63488}, //check_ch_f_ppg1_on_en ,Brightness_PCB_Only_ch_f_ppg1_on_min , Brightness_PCB_Only_ch_f_ppg1_on_max
{1, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_PCB_Only_ch_f_ppg1_off_min, Brightness_PCB_Only_ch_f_ppg1_off_max
{1, 32000, 63488}, //check_ch_f_ppg2_on_en ,Brightness_PCB_Only_ch_f_ppg2_on_min , Brightness_PCB_Only_ch_f_ppg2_on_max
{1, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_PCB_Only_ch_f_ppg2_off_min, Brightness_PCB_Only_ch_f_ppg2_off_max

};


static const uint16_t Brightness_with_cover_Spec_test_1_Side_A_1_LED[][3]=
{
{1,  1700,  7800}, //check_ch_t_ppg_en     ,Brightness_with_cover_touch_min         , Brightness_with_cover_touch_min      
{1,  7500, 30000}, //check_ch_a_ppg1_en    ,Brightness_with_cover_ch_a_ppg1_min     , Brightness_with_cover_ch_a_ppg1_max
{1, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_with_cover_ch_a_ppg1_off_min , Brightness_with_cover_ch_a_ppg1_off_max
{0,  7500, 30000}, //check_ch_a_ppg2_en    ,Brightness_with_cover_ch_a_ppg2_min     , Brightness_with_cover_ch_a_ppg2_max
{0, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_with_cover_ch_a_ppg2_off_min , Brightness_with_cover_ch_a_ppg2_off_max
{1,  7500, 30000}, //check_ch_b_ppg1_en    ,Brightness_with_cover_ch_b_ppg1_min     , Brightness_with_cover_ch_b_ppg1_max
{1, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_with_cover_ch_b_ppg1_off_min , Brightness_with_cover_ch_b_ppg1_off_max
{0,  7500, 30000}, //check_ch_b_ppg2_en    ,Brightness_with_cover_ch_b_ppg2_min     , Brightness_with_cover_ch_b_ppg2_max
{0, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_with_cover_ch_b_ppg2_off_min , Brightness_with_cover_ch_b_ppg2_off_max
{1,  7500, 30000}, //check_ch_c_ppg1_en    ,Brightness_with_cover_ch_c_ppg1_min     , Brightness_with_cover_ch_c_ppg1_max
{1, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_with_cover_ch_c_ppg1_off_min , Brightness_with_cover_ch_c_ppg1_off_max
{0,  7500, 30000}, //check_ch_c_ppg2_en    ,Brightness_with_cover_ch_c_ppg2_min     , Brightness_with_cover_ch_c_ppg2_max
{0, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_with_cover_ch_c_ppg2_off_min , Brightness_with_cover_ch_c_ppg2_off_max
{0,  7500, 30000}, //check_ch_d_ppg1_en    ,Brightness_with_cover_ch_d_ppg1_min     , Brightness_with_cover_ch_d_ppg1_max
{0, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_with_cover_ch_d_ppg1_off_min , Brightness_with_cover_ch_d_ppg1_off_max
{0,  7500, 30000}, //check_ch_d_ppg2_en    ,Brightness_with_cover_ch_d_ppg2_min     , Brightness_with_cover_ch_d_ppg2_max
{0, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_with_cover_ch_d_ppg2_off_min , Brightness_with_cover_ch_d_ppg2_off_max
{0,  7500, 30000}, //check_ch_e_ppg1_en    ,Brightness_with_cover_ch_e_ppg1_min     , Brightness_with_cover_ch_e_ppg1_max
{0, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_with_cover_ch_e_ppg1_off_min , Brightness_with_cover_ch_e_ppg1_off_max
{0,  7500, 30000}, //check_ch_e_ppg2_en    ,Brightness_with_cover_ch_e_ppg2_min     , Brightness_with_cover_ch_e_ppg2_max
{0, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_with_cover_ch_e_ppg2_off_min , Brightness_with_cover_ch_e_ppg2_off_max
{0,  7500, 30000}, //check_ch_f_ppg1_en    ,Brightness_with_cover_ch_f_ppg1_min     , Brightness_with_cover_ch_f_ppg1_max
{0, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_with_cover_ch_f_ppg1_off_min , Brightness_with_cover_ch_f_ppg1_off_max
{0,  7500, 30000}, //check_ch_f_ppg2_en    ,Brightness_with_cover_ch_f_ppg2_min     , Brightness_with_cover_ch_f_ppg2_max
{0, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_with_cover_ch_f_ppg2_off_min , Brightness_with_cover_ch_f_ppg2_off_max


};

static const uint16_t Brightness_with_cover_Spec_test_2_Side_B_1_LED[][3]=
{
{0,  1700,  7800}, //check_ch_t_ppg_en     ,Brightness_with_cover_touch_min         , Brightness_with_cover_touch_min      
{0,  7500, 30000}, //check_ch_a_ppg1_en    ,Brightness_with_cover_ch_a_ppg1_min     , Brightness_with_cover_ch_a_ppg1_max
{0, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_with_cover_ch_a_ppg1_off_min , Brightness_with_cover_ch_a_ppg1_off_max
{1,  7500, 30000}, //check_ch_a_ppg2_en    ,Brightness_with_cover_ch_a_ppg2_min     , Brightness_with_cover_ch_a_ppg2_max
{1, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_with_cover_ch_a_ppg2_off_min , Brightness_with_cover_ch_a_ppg2_off_max
{0,  7500, 30000}, //check_ch_b_ppg1_en    ,Brightness_with_cover_ch_b_ppg1_min     , Brightness_with_cover_ch_b_ppg1_max
{0, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_with_cover_ch_b_ppg1_off_min , Brightness_with_cover_ch_b_ppg1_off_max
{1,  7500, 30000}, //check_ch_b_ppg2_en    ,Brightness_with_cover_ch_b_ppg2_min     , Brightness_with_cover_ch_b_ppg2_max
{1, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_with_cover_ch_b_ppg2_off_min , Brightness_with_cover_ch_b_ppg2_off_max
{0,  7500, 30000}, //check_ch_c_ppg1_en    ,Brightness_with_cover_ch_c_ppg1_min     , Brightness_with_cover_ch_c_ppg1_max
{0, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_with_cover_ch_c_ppg1_off_min , Brightness_with_cover_ch_c_ppg1_off_max
{1,  7500, 30000}, //check_ch_c_ppg2_en    ,Brightness_with_cover_ch_c_ppg2_min     , Brightness_with_cover_ch_c_ppg2_max
{1, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_with_cover_ch_c_ppg2_off_min , Brightness_with_cover_ch_c_ppg2_off_max
{0,  7500, 30000}, //check_ch_d_ppg1_en    ,Brightness_with_cover_ch_d_ppg1_min     , Brightness_with_cover_ch_d_ppg1_max
{0, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_with_cover_ch_d_ppg1_off_min , Brightness_with_cover_ch_d_ppg1_off_max
{0,  7500, 30000}, //check_ch_d_ppg2_en    ,Brightness_with_cover_ch_d_ppg2_min     , Brightness_with_cover_ch_d_ppg2_max
{0, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_with_cover_ch_d_ppg2_off_min , Brightness_with_cover_ch_d_ppg2_off_max
{0,  7500, 30000}, //check_ch_e_ppg1_en    ,Brightness_with_cover_ch_e_ppg1_min     , Brightness_with_cover_ch_e_ppg1_max
{0, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_with_cover_ch_e_ppg1_off_min , Brightness_with_cover_ch_e_ppg1_off_max
{0,  7500, 30000}, //check_ch_e_ppg2_en    ,Brightness_with_cover_ch_e_ppg2_min     , Brightness_with_cover_ch_e_ppg2_max
{0, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_with_cover_ch_e_ppg2_off_min , Brightness_with_cover_ch_e_ppg2_off_max
{0,  7500, 30000}, //check_ch_f_ppg1_en    ,Brightness_with_cover_ch_f_ppg1_min     , Brightness_with_cover_ch_f_ppg1_max
{0, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_with_cover_ch_f_ppg1_off_min , Brightness_with_cover_ch_f_ppg1_off_max
{0,  7500, 30000}, //check_ch_f_ppg2_en    ,Brightness_with_cover_ch_f_ppg2_min     , Brightness_with_cover_ch_f_ppg2_max
{0, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_with_cover_ch_f_ppg2_off_min , Brightness_with_cover_ch_f_ppg2_off_max


};



static const uint16_t Brightness_with_cover_Spec_test_3_Side_C_1_LED[][3]=
{
{0,  1700,  7800}, //check_ch_t_ppg_en     ,Brightness_with_cover_touch_min         , Brightness_with_cover_touch_min      
{0,  7500, 30000}, //check_ch_a_ppg1_en    ,Brightness_with_cover_ch_a_ppg1_min     , Brightness_with_cover_ch_a_ppg1_max
{0, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_with_cover_ch_a_ppg1_off_min , Brightness_with_cover_ch_a_ppg1_off_max
{0,  7500, 30000}, //check_ch_a_ppg2_en    ,Brightness_with_cover_ch_a_ppg2_min     , Brightness_with_cover_ch_a_ppg2_max
{0, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_with_cover_ch_a_ppg2_off_min , Brightness_with_cover_ch_a_ppg2_off_max
{0,  7500, 30000}, //check_ch_b_ppg1_en    ,Brightness_with_cover_ch_b_ppg1_min     , Brightness_with_cover_ch_b_ppg1_max
{0, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_with_cover_ch_b_ppg1_off_min , Brightness_with_cover_ch_b_ppg1_off_max
{0,  7500, 30000}, //check_ch_b_ppg2_en    ,Brightness_with_cover_ch_b_ppg2_min     , Brightness_with_cover_ch_b_ppg2_max
{0, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_with_cover_ch_b_ppg2_off_min , Brightness_with_cover_ch_b_ppg2_off_max
{0,  7500, 30000}, //check_ch_c_ppg1_en    ,Brightness_with_cover_ch_c_ppg1_min     , Brightness_with_cover_ch_c_ppg1_max
{0, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_with_cover_ch_c_ppg1_off_min , Brightness_with_cover_ch_c_ppg1_off_max
{0,  7500, 30000}, //check_ch_c_ppg2_en    ,Brightness_with_cover_ch_c_ppg2_min     , Brightness_with_cover_ch_c_ppg2_max
{0, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_with_cover_ch_c_ppg2_off_min , Brightness_with_cover_ch_c_ppg2_off_max
{1,  7500, 30000}, //check_ch_d_ppg1_en    ,Brightness_with_cover_ch_d_ppg1_min     , Brightness_with_cover_ch_d_ppg1_max
{1, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_with_cover_ch_d_ppg1_off_min , Brightness_with_cover_ch_d_ppg1_off_max
{0,  7500, 30000}, //check_ch_d_ppg2_en    ,Brightness_with_cover_ch_d_ppg2_min     , Brightness_with_cover_ch_d_ppg2_max
{0, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_with_cover_ch_d_ppg2_off_min , Brightness_with_cover_ch_d_ppg2_off_max
{1,  7500, 30000}, //check_ch_e_ppg1_en    ,Brightness_with_cover_ch_e_ppg1_min     , Brightness_with_cover_ch_e_ppg1_max
{1, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_with_cover_ch_e_ppg1_off_min , Brightness_with_cover_ch_e_ppg1_off_max
{0,  7500, 30000}, //check_ch_e_ppg2_en    ,Brightness_with_cover_ch_e_ppg2_min     , Brightness_with_cover_ch_e_ppg2_max
{0, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_with_cover_ch_e_ppg2_off_min , Brightness_with_cover_ch_e_ppg2_off_max
{1,  7500, 30000}, //check_ch_f_ppg1_en    ,Brightness_with_cover_ch_f_ppg1_min     , Brightness_with_cover_ch_f_ppg1_max
{1, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_with_cover_ch_f_ppg1_off_min , Brightness_with_cover_ch_f_ppg1_off_max
{0,  7500, 30000}, //check_ch_f_ppg2_en    ,Brightness_with_cover_ch_f_ppg2_min     , Brightness_with_cover_ch_f_ppg2_max
{0, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_with_cover_ch_f_ppg2_off_min , Brightness_with_cover_ch_f_ppg2_off_max


};

static const uint16_t Brightness_with_cover_Spec_test_4_Side_D_1_LED[][3]=
{
{0,  1700,  7800}, //check_ch_t_ppg_en     ,Brightness_with_cover_touch_min         , Brightness_with_cover_touch_min      
{0,  7500, 30000}, //check_ch_a_ppg1_en    ,Brightness_with_cover_ch_a_ppg1_min     , Brightness_with_cover_ch_a_ppg1_max
{0, 31000, 32000}, //check_ch_a_ppg1_off_en,Brightness_with_cover_ch_a_ppg1_off_min , Brightness_with_cover_ch_a_ppg1_off_max
{0,  7500, 30000}, //check_ch_a_ppg2_en    ,Brightness_with_cover_ch_a_ppg2_min     , Brightness_with_cover_ch_a_ppg2_max
{0, 31000, 32000}, //check_ch_a_ppg2_off_en,Brightness_with_cover_ch_a_ppg2_off_min , Brightness_with_cover_ch_a_ppg2_off_max
{0,  7500, 30000}, //check_ch_b_ppg1_en    ,Brightness_with_cover_ch_b_ppg1_min     , Brightness_with_cover_ch_b_ppg1_max
{0, 31000, 32000}, //check_ch_b_ppg1_off_en,Brightness_with_cover_ch_b_ppg1_off_min , Brightness_with_cover_ch_b_ppg1_off_max
{0,  7500, 30000}, //check_ch_b_ppg2_en    ,Brightness_with_cover_ch_b_ppg2_min     , Brightness_with_cover_ch_b_ppg2_max
{0, 31000, 32000}, //check_ch_b_ppg2_off_en,Brightness_with_cover_ch_b_ppg2_off_min , Brightness_with_cover_ch_b_ppg2_off_max
{0,  7500, 30000}, //check_ch_c_ppg1_en    ,Brightness_with_cover_ch_c_ppg1_min     , Brightness_with_cover_ch_c_ppg1_max
{0, 31000, 32000}, //check_ch_c_ppg1_off_en,Brightness_with_cover_ch_c_ppg1_off_min , Brightness_with_cover_ch_c_ppg1_off_max
{0,  7500, 30000}, //check_ch_c_ppg2_en    ,Brightness_with_cover_ch_c_ppg2_min     , Brightness_with_cover_ch_c_ppg2_max
{0, 31000, 32000}, //check_ch_c_ppg2_off_en,Brightness_with_cover_ch_c_ppg2_off_min , Brightness_with_cover_ch_c_ppg2_off_max
{0,  7500, 30000}, //check_ch_d_ppg1_en    ,Brightness_with_cover_ch_d_ppg1_min     , Brightness_with_cover_ch_d_ppg1_max
{0, 31000, 32000}, //check_ch_d_ppg1_off_en,Brightness_with_cover_ch_d_ppg1_off_min , Brightness_with_cover_ch_d_ppg1_off_max
{1,  7500, 30000}, //check_ch_d_ppg2_en    ,Brightness_with_cover_ch_d_ppg2_min     , Brightness_with_cover_ch_d_ppg2_max
{1, 31000, 32000}, //check_ch_d_ppg2_off_en,Brightness_with_cover_ch_d_ppg2_off_min , Brightness_with_cover_ch_d_ppg2_off_max
{0,  7500, 30000}, //check_ch_e_ppg1_en    ,Brightness_with_cover_ch_e_ppg1_min     , Brightness_with_cover_ch_e_ppg1_max
{0, 31000, 32000}, //check_ch_e_ppg1_off_en,Brightness_with_cover_ch_e_ppg1_off_min , Brightness_with_cover_ch_e_ppg1_off_max
{1,  7500, 30000}, //check_ch_e_ppg2_en    ,Brightness_with_cover_ch_e_ppg2_min     , Brightness_with_cover_ch_e_ppg2_max
{1, 31000, 32000}, //check_ch_e_ppg2_off_en,Brightness_with_cover_ch_e_ppg2_off_min , Brightness_with_cover_ch_e_ppg2_off_max
{0,  7500, 30000}, //check_ch_f_ppg1_en    ,Brightness_with_cover_ch_f_ppg1_min     , Brightness_with_cover_ch_f_ppg1_max
{0, 31000, 32000}, //check_ch_f_ppg1_off_en,Brightness_with_cover_ch_f_ppg1_off_min , Brightness_with_cover_ch_f_ppg1_off_max
{1,  7500, 30000}, //check_ch_f_ppg2_en    ,Brightness_with_cover_ch_f_ppg2_min     , Brightness_with_cover_ch_f_ppg2_max
{1, 31000, 32000}, //check_ch_f_ppg2_off_en,Brightness_with_cover_ch_f_ppg2_off_min , Brightness_with_cover_ch_f_ppg2_off_max


};



static const uint16_t Light_Leak_Spec_2_LED[][3]=
{
{1,     0,    250},  //check_ch_t_en, Light_Leak_touch_min, Light_Leak_touch_max,
{1,     0,    400},  //check_ch_a_ppg1_en,    Light_Leak_ch_a_ppg1_min ,    Light_Leak_ch_a_ppg1_max 
{1, 31000,  32000},  //check_ch_a_ppg1_off_en,Light_Leak_ch_a_ppg1_off_min, Light_Leak_ch_a_ppg1_off_max
{1,     0,    400},  //check_ch_a_ppg2_en,    Light_Leak_ch_a_ppg2_min ,    Light_Leak_ch_a_ppg2_max 
{1, 31000,  32000},  //check_ch_a_ppg2_off_en,Light_Leak_ch_a_ppg2_off_min, Light_Leak_ch_a_ppg2_off_max
{1,     0,    400},  //check_ch_b_ppg1_en,    Light_Leak_ch_b_ppg1_min ,    Light_Leak_ch_b_ppg1_max 
{1, 31000,  32000},  //check_ch_b_ppg1_off_en,Light_Leak_ch_b_ppg1_off_min, Light_Leak_ch_b_ppg1_off_max
{1,     0,    400},  //check_ch_b_ppg2_en,    Light_Leak_ch_b_ppg2_min ,    Light_Leak_ch_b_ppg2_max     
{1, 31000,  32000},  //check_ch_b_ppg2_off_en,Light_Leak_ch_b_ppg2_off_min, Light_Leak_ch_b_ppg2_off_max
{1,     0,    400},  //check_ch_c_ppg1_en,    Light_Leak_ch_c_ppg1_min ,    Light_Leak_ch_c_ppg1_max 
{1, 31000,  32000},  //check_ch_c_ppg1_off_en,Light_Leak_ch_c_ppg1_off_min, Light_Leak_ch_c_ppg1_off_max
{1,     0,    400},  //check_ch_c_ppg2_en,    Light_Leak_ch_c_ppg2_min ,    Light_Leak_ch_c_ppg2_max 
{1, 31000,  32000},  //check_ch_c_ppg2_off_en,Light_Leak_ch_c_ppg2_off_min, Light_Leak_ch_c_ppg2_off_max
{1,     0,    400},  //check_ch_d_ppg1_en,    Light_Leak_ch_d_ppg1_min ,    Light_Leak_ch_d_ppg1_max 
{1, 31000,  32000},  //check_ch_d_ppg1_off_en,Light_Leak_ch_d_ppg1_off_min, Light_Leak_ch_d_ppg1_off_max
{1,     0,    400},  //check_ch_d_ppg2_en,    Light_Leak_ch_d_ppg2_min ,    Light_Leak_ch_d_ppg2_max     
{1, 31000,  32000},  //check_ch_d_ppg2_off_en,Light_Leak_ch_d_ppg2_off_min, Light_Leak_ch_d_ppg2_off_max
{1,     0,    400},  //check_ch_e_ppg1_en,    Light_Leak_ch_e_ppg1_min ,    Light_Leak_ch_e_ppg1_max 
{1, 31000,  32000},  //check_ch_e_ppg1_off_en,Light_Leak_ch_e_ppg1_off_min, Light_Leak_ch_e_ppg1_off_max
{1,     0,    400},  //check_ch_e_ppg2_en,    Light_Leak_ch_e_ppg2_min ,    Light_Leak_ch_e_ppg2_max 
{1, 31000,  32000},  //check_ch_e_ppg2_off_en,Light_Leak_ch_e_ppg2_off_min, Light_Leak_ch_e_ppg2_off_max
{1,     0,    400},  //check_ch_f_ppg1_en,    Light_Leak_ch_f_ppg1_min ,    Light_Leak_ch_f_ppg1_max 
{1, 31000,  32000},  //check_ch_f_ppg1_off_en,Light_Leak_ch_f_ppg1_off_min, Light_Leak_ch_f_ppg1_off_max
{1,     0,    400},  //check_ch_f_ppg2_en,    Light_Leak_ch_f_ppg2_min ,    Light_Leak_ch_f_ppg2_max     
{1, 31000,  32000},  //check_ch_f_ppg2_off_en,Light_Leak_ch_f_ppg2_off_min, Light_Leak_ch_f_ppg2_off_max
};
static const uint16_t Light_Leak_Spec_1_LED[][3]=
{
{1,     0,    250},  //check_ch_t_en, Light_Leak_touch_min, Light_Leak_touch_max,
{1,     0,    400},  //check_ch_a_ppg1_en,    Light_Leak_ch_a_ppg1_min ,    Light_Leak_ch_a_ppg1_max 
{1, 31000,  32000},  //check_ch_a_ppg1_off_en,Light_Leak_ch_a_ppg1_off_min, Light_Leak_ch_a_ppg1_off_max
{1,     0,    400},  //check_ch_a_ppg2_en,    Light_Leak_ch_a_ppg2_min ,    Light_Leak_ch_a_ppg2_max 
{1, 31000,  32000},  //check_ch_a_ppg2_off_en,Light_Leak_ch_a_ppg2_off_min, Light_Leak_ch_a_ppg2_off_max
{1,     0,    400},  //check_ch_b_ppg1_en,    Light_Leak_ch_b_ppg1_min ,    Light_Leak_ch_b_ppg1_max 
{1, 31000,  32000},  //check_ch_b_ppg1_off_en,Light_Leak_ch_b_ppg1_off_min, Light_Leak_ch_b_ppg1_off_max
{1,     0,    400},  //check_ch_b_ppg2_en,    Light_Leak_ch_b_ppg2_min ,    Light_Leak_ch_b_ppg2_max     
{1, 31000,  32000},  //check_ch_b_ppg2_off_en,Light_Leak_ch_b_ppg2_off_min, Light_Leak_ch_b_ppg2_off_max
{1,     0,    400},  //check_ch_c_ppg1_en,    Light_Leak_ch_c_ppg1_min ,    Light_Leak_ch_c_ppg1_max 
{1, 31000,  32000},  //check_ch_c_ppg1_off_en,Light_Leak_ch_c_ppg1_off_min, Light_Leak_ch_c_ppg1_off_max
{1,     0,    400},  //check_ch_c_ppg2_en,    Light_Leak_ch_c_ppg2_min ,    Light_Leak_ch_c_ppg2_max 
{1, 31000,  32000},  //check_ch_c_ppg2_off_en,Light_Leak_ch_c_ppg2_off_min, Light_Leak_ch_c_ppg2_off_max
{0,     0,    400},  //check_ch_d_ppg1_en,    Light_Leak_ch_d_ppg1_min ,    Light_Leak_ch_d_ppg1_max 
{0, 31000,  32000},  //check_ch_d_ppg1_off_en,Light_Leak_ch_d_ppg1_off_min, Light_Leak_ch_d_ppg1_off_max
{0,     0,    400},  //check_ch_d_ppg2_en,    Light_Leak_ch_d_ppg2_min ,    Light_Leak_ch_d_ppg2_max     
{0, 31000,  32000},  //check_ch_d_ppg2_off_en,Light_Leak_ch_d_ppg2_off_min, Light_Leak_ch_d_ppg2_off_max
{0,     0,    400},  //check_ch_e_ppg1_en,    Light_Leak_ch_e_ppg1_min ,    Light_Leak_ch_e_ppg1_max 
{0, 31000,  32000},  //check_ch_e_ppg1_off_en,Light_Leak_ch_e_ppg1_off_min, Light_Leak_ch_e_ppg1_off_max
{0,     0,    400},  //check_ch_e_ppg2_en,    Light_Leak_ch_e_ppg2_min ,    Light_Leak_ch_e_ppg2_max 
{0, 31000,  32000},  //check_ch_e_ppg2_off_en,Light_Leak_ch_e_ppg2_off_min, Light_Leak_ch_e_ppg2_off_max
{0,     0,    400},  //check_ch_f_ppg1_en,    Light_Leak_ch_f_ppg1_min ,    Light_Leak_ch_f_ppg1_max 
{0, 31000,  32000},  //check_ch_f_ppg1_off_en,Light_Leak_ch_f_ppg1_off_min, Light_Leak_ch_f_ppg1_off_max
{0,     0,    400},  //check_ch_f_ppg2_en,    Light_Leak_ch_f_ppg2_min ,    Light_Leak_ch_f_ppg2_max     
{0, 31000,  32000},  //check_ch_f_ppg2_off_en,Light_Leak_ch_f_ppg2_off_min, Light_Leak_ch_f_ppg2_off_max
};

static const uint16_t PPG_AFE_BUILT_IN_TEST_Spec[][3]=
{
{1,     1537,   2380},  //check_ch_a_ppg1_en, ch_a_ppg1_diff_min, ch_a_ppg1_diff_max
{1,     1537,   2380},  //check_ch_a_ppg2_en, ch_a_ppg2_diff_min, ch_a_ppg2_diff_max 
{1,     1537,   2380},  //check_ch_a_ppg3_en, ch_a_ppg3_diff_min, ch_a_ppg3_diff_max
{1,     1537,   2380},  //check_ch_a_ppg4_en, ch_a_ppg4_diff_min, ch_a_ppg4_diff_max       
};

typedef enum
{
    Check_Brightness_PCB_Only_test_1_Side_A_2_LED,
    Check_Brightness_PCB_Only_test_2_Side_B_2_LED,
    Check_Brightness_PCB_Only_test_1_Side_A_1_LED,
    Check_Brightness_PCB_Only_test_2_Side_B_1_LED,
    INT_TEST,
    Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED,
    Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED,
    Check_Brightness_with_mechanical_cover_test_1_Side_A_1_LED,
    Check_Brightness_with_mechanical_cover_test_2_Side_B_1_LED,
    Check_Brightness_with_mechanical_cover_test_3_Side_C_1_LED,
    Check_Brightness_with_mechanical_cover_test_4_Side_D_1_LED,
    Light_Leak_Test_2_LED,
    Light_Leak_Test_1_LED,
    Check_ECG_LOD_TEST,
    Check_ECG_WAVEFORM_TEST,
    Check_ECG_DC_TEST,
    Check_PPG_AFE_BUILT_IN_TEST,
    Check_ECG_WAVEFORM_TEST_AC_COUPLE,
    //Touchs_value,
    //Power_Noise_Test,
    Factory_Test_Stop,
} pah831x_factory_test_e;


void pah831x_read_id(uint16_t *id);

uint32_t get_pah813x_verify_reg_version(void);
void demo_factory_mode(pah831x_factory_test_e test_mode);

/*******************************************************************************
 * @brief 执行工厂测试 ADC 检查（灰卡/漏光通用）
 * @param test_mode 测试模式枚举值
 * @param touch 输出 Touch 值
 * @param adc_data 输出 ADC 原始数据（25个uint16）
 * @return bool true=PASS, false=FAIL
 * @note 该函数允许外部模块直接获取原始测试数据
 ******************************************************************************/
bool pah831x_factory_test_Check_ADC(uint8_t test_mode, uint32_t *touch, uint16_t *adc_data);



#endif
