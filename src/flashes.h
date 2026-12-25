#ifndef FLASHES_H
#define FLASHES_H

#include "psx.h"

void flashes_reset(void);
void game_initialize_mesh_effect_pool(void);
void game_emit_fragment_flash(uint32 x, uint32 y, uint32 z);
void game_emit_sized_fragment_flash(const VECTOR *position, uint32 size);
void game_emit_timed_point_effect(const VECTOR *position, uint32 size);
void game_draw_scene_mesh_effects(void);

#endif
