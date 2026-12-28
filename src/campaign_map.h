#ifndef CAMPAIGN_MAP_H
#define CAMPAIGN_MAP_H

#include "frontend.h"
#include "video.h"

uint32 front_update_campaign_access_flags(void);
void front_request_complete_campaign_map(void);
void front_init_campaign_map(void);
void front_draw_campaign_map(void);
void front_select_campaign_mission(void);
void front_finish_campaign_map(void);
void front_play_sel_campaign_movie(void);
uint32 front_save_campaign_selection(void);

#endif
