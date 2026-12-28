#ifndef FRONT_STATISTICS_H
#define FRONT_STATISTICS_H

#include "frontend.h"
#include "video.h"

void front_init_ranking_statistics(void);
void front_draw_ranking_statistics(void);
void front_init_mission_results(void);
void front_draw_mission_results(void);
void front_free_mission_results(void);

#endif
