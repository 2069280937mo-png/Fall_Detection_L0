/**
 * @file idle_screens.h
 *
 */

#ifndef HEALTH_ACTIVITY_H
#define HEALTH_ACTIVITY_H


void create_screen_health_activity(void);
void create_screen_spo2_start(void);
void create_screen_spo2_measuring(void);
void create_screen_spo2_result(void);
void create_screen_spo2_failed(void);
void create_health_screens(void);
void refresh_step_count_scr_ha(uint32_t val);

#endif
