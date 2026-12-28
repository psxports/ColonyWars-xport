#ifndef FLASHES_H
#define FLASHES_H

#include "psx.h"

typedef struct SCREEN_FLASH
{
    uint32 r, g, b;
    uint8 weapon_r, weapon_g, weapon_b;
} SCREEN_FLASH;

extern SCREEN_FLASH scr_flash;

void flashes_reset(void);
void flashes_init_pool(void);
void game_emit_fragment_flash(uint32 x, uint32 y, uint32 z);
void game_emit_sized_fragment_flash(const VECTOR *pos, uint32 size);
void game_emit_timed_point_effect(const VECTOR *pos, uint32 size);
void game_draw_scene_flashes(void);

#endif
