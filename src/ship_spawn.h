#ifndef SHIP_SPAWN_H
#define SHIP_SPAWN_H

#include "objects.h"

void game_measure_level_model_extent(void);
void game_config_set_unique_ship_name(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_intelligence(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_shield(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_vel(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_sensor(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_hull(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_scale(const char *const *arguments, uint32 command_idx);
void game_config_set_ship_size(const char *const *arguments, uint32 command_idx);
void game_config_create_ship(const char *const *arguments, uint32 command_idx);
void game_config_bind_ship_name(const char *const *arguments, uint32 command_idx);
void game_config_add_ship_name(const char *const *arguments, uint32 command_idx);
GAME_OBJECT *game_spawn_script_ship(uint32 ship_idx, uint32 x, uint32 y, uint32 z, uint32 yaw, uint32 pitch, uint32 roll);
GAME_OBJECT *game_create_escape_pod(GAME_OBJECT *carrier);
void game_stop_and_launch_escape_pods(GAME_OBJECT *object);
void game_finalize_ship_removal(GAME_OBJECT *object);

#endif
