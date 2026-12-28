#ifndef WARP_H
#define WARP_H

#include "objects.h"

void warp_create_gate_behind_player(void);
void warp_update_ship_departure(GAME_OBJECT *object);
void warp_update_jumpgate(GAME_OBJECT *object);
void warp_update_ship_entry(GAME_OBJECT *object);
void warp_update_timed_departure(GAME_OBJECT *object);
void warp_update_lifetime(GAME_OBJECT *object);
void warp_update_planet_fire(GAME_OBJECT *object);

#endif
