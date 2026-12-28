#ifndef SHIP_PROFILES_H
#define SHIP_PROFILES_H

#include "objects.h"

void ship_set_attack_runs(GAME_OBJECT *object, const uint32 runs[10][2]);
void ship_start(uint32 ship_id, GAME_OBJECT *object);

#endif
