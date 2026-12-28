#ifndef FRONT_SCREENS_H
#define FRONT_SCREENS_H

#include "frontend.h"
#include "video.h"

void front_free_scr_list(FRONT_LINK *list);
void front_init_scr_actions(void);
void front_reset_menu_strings(void);
void front_select_scr(sint32 scr);
void front_draw_scr_list(FRONT_LINK *list);
uint32 front_allocate_scr_state(FRONT_LINK *pane);
uint32 front_init_scr_slide(FRONT_LINK *pane);
void front_update_scr_slide(FRONT_LINK *pane);
void front_free_scr_slide(FRONT_LINK *pane);
uint32 front_init_string_fade(FRONT_LINK *pane);
void front_update_string_fade(FRONT_LINK *pane);
void front_free_string_fade(FRONT_LINK *pane);
void front_store_scr_action(sint32 scr, sint32 action);
void front_scr_slide_idle(void);

#endif
