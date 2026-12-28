#ifndef LIGHTING_H
#define LIGHTING_H

#include "psx.h"

typedef struct LIGHT_SOURCE
{
    uint32 enabled;
    uint8 color[3];
} LIGHT_SOURCE;

typedef struct LIGHTING
{
    LIGHT_SOURCE srcs[3];
    uint8 background[3];
    MATRIX matrix;
    MATRIX dir_matrix;
} LIGHTING;

enum
{
    SCENE_SUN_CAPACITY = 4
};

typedef struct SCENE_SUN
{
    SVECTOR dir;
    VECTOR pos;
    sint16 mode, radius;
    uint32 scr_x, scr_y;
    PSX_RECT rects[16];
    uint32 samples[16];
} SCENE_SUN;

extern SCENE_SUN scene_suns[SCENE_SUN_CAPACITY];
extern sint16 scene_sun_count;
extern LIGHTING lighting;

struct GAME_OBJECT;

uint32 light_set_angles(sint32 idx, uint32 r, uint32 g, uint32 b, uint32 azimuth, uint32 elevation);
uint32 light_set_dir(uint32 idx, uint32 x, uint32 y, uint32 z);
uint32 light_set_color(uint32 idx, uint32 r, uint32 g, uint32 b);
uint32 light_set_scaled_color(uint32 idx, uint32 r, uint32 g, uint32 b);
uint32 light_scale_scene(uint32 scale);
void light_attach_vertex(struct GAME_OBJECT *object, uint32 vertex_idx, uint32 color, uint32 period, uint32 phase);
void light_draw_attached(void);
void light_refresh_scene(void);
void light_draw_sun(SCENE_SUN *sun);
void light_attach_pos(struct GAME_OBJECT *object, const VECTOR *pos, uint32 color, uint32 period, uint32 phase);
void light_init_default_sun(void);
void light_reset_pool(void);

#endif
