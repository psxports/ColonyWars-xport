#ifndef FRONT_DATABASE_H
#define FRONT_DATABASE_H

#include "frontend.h"
#include "video.h"

uint32 front_init_database_audio(void);
void front_update_database_audio_timer(void);
void front_free_database_audio(void);
void front_select_database_mission(void);
void front_init_database_mission_list(void);
void front_draw_database_mission_list(void);
void front_database_mission_idle(void);

#endif
