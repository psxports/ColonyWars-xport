#ifndef PLAYER_DAMAGE_H
#define PLAYER_DAMAGE_H

#include "objects.h"
#include "effects.h"

void game_apply_player_damage(uint32 damage, const VECTOR *hit_pos);
void game_handle_player_projectile_hit(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src);

#endif
