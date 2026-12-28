#ifndef FRONT_BRIEFING_H
#define FRONT_BRIEFING_H

#include "frontend.h"
#include "video.h"

void front_draw_menu_logo(void);
void front_reset_menu_logo(void);
void front_init_main_menu(void);
void front_update_main_menu(void);
void front_select_campaign_label(void);
const BRIEFING_MISSION *briefing_mission(uint32 chapter, uint32 mission);
const char *front_chapter_caption(uint32 slot);
void front_init_briefing_view(void);
void front_retain_briefing_view(void);
void front_free_briefing_view(void);
uint32 front_leave_briefing_view(void);

#endif
