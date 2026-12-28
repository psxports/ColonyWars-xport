#ifndef SHIP_QUERY_H
#define SHIP_QUERY_H

#include "objects.h"

uint32 game_count_script_ship_objects(uint32 identifier, uint32 category);
GAME_OBJECT *game_find_script_ship_near(GAME_OBJECT *object, uint32 identifier, uint32 range, uint32 excluded_flags);
GAME_OBJECT *game_find_script_ship_health_below(uint32 identifier, uint32 threshold_percent);
GAME_OBJECT *game_find_nearest_league_object(GAME_OBJECT *object, uint32 excluded_flags);
GAME_OBJECT *game_find_nearest_navy_object(GAME_OBJECT *object, uint32 excluded_flags);
GAME_OBJECT *game_find_nearby_opposing_ship(GAME_OBJECT *object, uint32 range);
GAME_OBJECT *game_select_ship_task_target(GAME_OBJECT *object, uint32 selection_mode, uint32 category, uint32 identifier, uint32 excluded_flags);
uint32 game_count_matching_active_ship_objects(GAME_OBJECT *reference);
GAME_OBJECT *game_find_nearest_object_in_range(GAME_OBJECT *object, uint32 category, uint32 range, uint32 excluded_flags);
GAME_OBJECT *game_find_active_ship_by_identifier(uint32 identifier, uint32 category);
uint32 game_distance_to_nearest_large_ship(const uint32 pos[3]);

#endif
