#ifndef OBJECTIVES_H
#define OBJECTIVES_H

#include "xport.h"

void game_config_objective_text(void);
void game_config_set_hoop_path(const char *const *arguments, uint32 command_idx);
void game_config_add_jumpgate_objective(void);
void game_config_add_drone_objective(void);
void game_config_destroy_ship_objective(const char *const *arguments, uint32 command_idx);
void game_config_time_greater_objective(const char *const *arguments, uint32 command_idx);
void game_config_time_less_objective(const char *const *arguments, uint32 command_idx);
void game_config_ship_finished_objective(const char *const *arguments, uint32 command_idx);
void game_config_ships_destroyed_objective(const char *const *arguments, uint32 command_idx);
void game_config_ships_docked_objective(const char *const *arguments, uint32 command_idx);
void game_config_ship_disabled_objective(const char *const *arguments, uint32 command_idx);
void game_config_navy_defeated_objective(void);
void game_config_league_defeated_objective(void);
void game_config_planet_destroyed_objective(void);
void game_config_add_objective(const char *const *arguments, uint32 command_idx);
void game_config_set_mission_ending(const char *const *arguments, uint32 command_idx);
void game_config_no_navy_fighters_objective(void);

#endif
