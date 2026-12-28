#ifndef SHIP_DAMAGE_H
#define SHIP_DAMAGE_H

#include "objects.h"
#include "effects.h"

uint32 game_call_ship_death_callback(GAME_OBJECT *object);
void game_handle_ship_hit(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src);

#endif
