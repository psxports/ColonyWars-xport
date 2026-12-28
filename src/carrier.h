#ifndef CARRIER_H
#define CARRIER_H

#include "objects.h"

void game_report_tractor_capture(GAME_OBJECT *object, GAME_OBJECT *target);
void carrier_pos_ship_at_offset(GAME_OBJECT *carrier, VECTOR *offset, GAME_OBJECT *ship);
CARRIER_BAY *game_find_free_carrier_bay_near_target(GAME_OBJECT *carrier, GAME_OBJECT *target);
CARRIER_BAY *game_select_carrier_launch_bay(GAME_OBJECT *carrier);
void carrier_init_ship_launch(GAME_OBJECT *ship, GAME_OBJECT *carrier, CARRIER_BAY *bay);
void game_update_deferred_ship_launch(GAME_OBJECT *object);
void game_update_carrier_ship_docking(GAME_OBJECT *object);
void game_update_tractor_pull(GAME_OBJECT *object);
void game_update_tractor_bay_retrieval(GAME_OBJECT *object);

#endif
