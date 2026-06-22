/**
 * @file main_screens.h
 *
 */

#ifndef FALL_SCREEN_H
#define FALL_SCREEN_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#include "ui.h"
/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**************************
 * GLOBAL PROTOTYPES
 **************************/
void create_fall_screens(void);
void reset_calling_sos_screen(void);
void auto_dial_count_down_cb(lv_timer_t *timer);
void start_auto_dial_prepare(void);
void start_emergency_trigger_timer(void);
void del_auto_dial_timer(void);
void del_emergency_trigger_timer(void);
void del_emergency_triggered_timer(void);
void create_screen_fall(void);
void start_call_sos(void);
void create_screen_calling_sos(void);



/**********************************
 * EXTERNAL GLOBAL VARIABLES
 ************************************/
extern int clicked_btn_id;
extern lv_obj_t * auto_dial_img;

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*FALL_SCREEN_H*/
