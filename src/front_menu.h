#ifndef FRONT_MENU_H
#define FRONT_MENU_H

#include "frontend.h"
#include "video.h"

sint32 front_run(void);
uint32 front_configure_layer(uint32 layer, uint32 mode, uint32 tex);
void front_tick_field(void);
void front_clear_menu_transition(void);
void front_update_scr(void);
uint32 front_reset_saved_action(void);
uint32 front_leave_menu(void);
void front_request_credits(void);
void front_request_demo_recording(void);
void front_request_demo_playback(void);

#endif
