#ifndef EEZ_LVGL_UI_EVENTS_H
#define EEZ_LVGL_UI_EVENTS_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void action_boot_loaded(lv_event_t * e);
extern void action_login_loaded(lv_event_t * e);
extern void action_login_signin(lv_event_t * e);
extern void action_signout(lv_event_t * e);
extern void action_desktop_loaded(lv_event_t * e);
extern void action_desktop_bg_click(lv_event_t * e);
extern void action_start_click(lv_event_t * e);
extern void action_start_menu_toggle(lv_event_t * e);
extern void action_start_menu_app(lv_event_t * e);
extern void action_open_app(lv_event_t * e);
extern void action_taskbar_app_click(lv_event_t * e);
extern void action_window_click(lv_event_t * e);
extern void action_window_min(lv_event_t * e);
extern void action_window_close(lv_event_t * e);
extern void action_calc_key(lv_event_t * e);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_EVENTS_H*/