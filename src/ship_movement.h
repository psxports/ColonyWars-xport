#ifndef SHIP_MOVEMENT_H
#define SHIP_MOVEMENT_H

#include "objects.h"

void game_begin_ship_defense_approach(GAME_OBJECT *object, uint32 range);
void game_begin_timed_maneuver(GAME_OBJECT *object, uint32 ticks, OBJECT_CALLBACK completion, OBJECT_CALLBACK update);
void game_steer_to_target_offset(GAME_OBJECT *object, GAME_OBJECT *target, VECTOR *offset, uint32 compute_reverse);
void game_update_weapons_grid_delay(GAME_OBJECT *object);
void game_reposition_cloaked_ship(GAME_OBJECT *object);
void game_move_ship_and_tick_task_delay(GAME_OBJECT *object);
void game_update_ship_task_wait(GAME_OBJECT *object);
void game_begin_ship_offset_follow_maneuver(GAME_OBJECT *object);
void game_update_ship_range_approach(GAME_OBJECT *object);
void game_update_delayed_ship_behavior(GAME_OBJECT *object);
void game_update_ship_point_approach(GAME_OBJECT *object);
void game_update_ship_random_point(GAME_OBJECT *object);
void game_update_drifting_object(GAME_OBJECT *object);

#endif
