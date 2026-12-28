#ifndef PROJECTILES_H
#define PROJECTILES_H

#include "objects.h"
#include "effects.h"

void game_destroy_weapon_projectile(GAME_OBJECT *projectile);
void game_destroy_mission_projectile(GAME_OBJECT *projectile);
void game_emit_projectile_fragments(const VECTOR *pos, GAME_OBJECT *object, sint32 count, VECTOR *incident);
void game_collide_mission_projectile(GAME_OBJECT *projectile);
void game_update_weapon_projectile(GAME_OBJECT *projectile);
void projectile_update_burst_torpedo(GAME_OBJECT *projectile);
void game_update_auxiliary_projectile(GAME_OBJECT *projectile);
void game_split_projectile(GAME_OBJECT *projectile);
void game_update_speed_gated_projectile(GAME_OBJECT *projectile);
EFFECT *game_create_aimed_projectile(GAME_OBJECT *src, GAME_OBJECT *target, uint32 clear_flags);
void game_draw_projectile_arcs(GAME_OBJECT *object);
void game_draw_projectile_sparks(GAME_OBJECT *object);
uint32 game_draw_laser_projectile(GAME_OBJECT *object);
void game_draw_orbiting_projectile_effect(GAME_OBJECT *object);

#endif
