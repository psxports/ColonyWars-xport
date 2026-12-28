#ifndef ASTEROIDS_H
#define ASTEROIDS_H

#include "objects.h"

void game_config_create_asteroid_spawner(const char *const *arguments, uint32 command_idx);
void game_config_create_asteroid_belt(const char *const *arguments, uint32 command_idx);

#endif
