#ifndef PLAYER_H
#define PLAYER_H

#include "objects.h"

uint32 player_sync_view(void);
uint32 player_init_objects(void);
void player_update(GAME_OBJECT *object);
void mission_fail(void);
void target_measure_angles(GAME_OBJECT *observer, GAME_OBJECT *target, uint32 include_reverse);

#endif
