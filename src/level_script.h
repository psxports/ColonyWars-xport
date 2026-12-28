#ifndef LEVEL_SCRIPT_H
#define LEVEL_SCRIPT_H

#include "objects.h"

void game_parse_level_numbers(const char *text);
void level_init_script(void);
void game_config_fire(void);
void game_config_add_waypoint(const char *const *arguments, uint32 command_idx);
void game_config_create_training_hoop(const char *const *arguments, uint32 command_idx);
void game_config_set_player_launch(const char *const *arguments, uint32 command_idx);
void game_config_set_scene_boundary(const char *const *arguments, uint32 command_idx);
void game_config_create_ship_boundary(const char *const *arguments, uint32 command_idx);
void game_config_add_message(const char *const *arguments, uint32 command_idx);
void game_config_set_token_mode(const char *const *arguments, uint32 command_idx);
void game_config_create_mine_field(const char *const *arguments, uint32 command_idx);
void game_exit_level_script(void);
void training_init_scenario(void);
void game_update_boundary_autopilot(GAME_OBJECT *object);

#endif
