/**
 * @file idle_screens.h
 *
 */

#ifndef CONTROL_PANEL_H
#define CONTROL_PANEL_H

void switch_to_next_control_page(void);
void switch_to_previous_control_page(void);
void create_screen_sys_status(void);
void create_screen_firmware_update(void);
void create_screen_power_off(void);
void create_screen_device_info_scroll(void);
void create_control_panel_screens(void);
void ui_refresh(uint8_t bat_level);
#endif
