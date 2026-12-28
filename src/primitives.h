#ifndef PRIMITIVES_H
#define PRIMITIVES_H

#include "psx.h"
#include "models.h"

enum
{
    SKY_VARIANTS = 5,
    SKY_QUADS = 128
};

enum
{
    STAR_COUNT = 910,
    STAR_BINS = 128,
    STREAK_COUNT = 345
};

typedef struct SKY_STAR
{
    SVECTOR pos;
    struct SKY_STAR *next;
} SKY_STAR;

typedef struct CAMERA_STREAK
{
    SVECTOR pos;
    uint32 color;
    uint16 speed_shift;
} CAMERA_STREAK;

typedef struct SKY_MESH
{
    MATRIX environment_matrix, radial_matrix;
    SVECTOR radial_vertices[16][16];
    POLY_GT4 radial_packets[16][15][2];
    uint32 radial_reservation;
    VECTOR radial_offset, sun_pos;
    uint32 sun_type, sun_size, warphole_ticks;

    union
    {
        sint16 heights[1024][4];
        SVECTOR environment[1024];
    };

    uint32 colors[1024];
    SVECTOR vertices[160];
    uint8 corners[SKY_QUADS][4];
    uint32 reservations[2][SKY_VARIANTS];
    POLY_G4 packets[2][SKY_VARIANTS][SKY_QUADS];
    uint32 variant_count;
    SKY_STAR stars[STAR_COUNT];
    SKY_STAR *star_heads[3][STAR_BINS];
    uint32 star_count;
    CAMERA_STREAK streaks[STREAK_COUNT];
} SKY_MESH;

extern SKY_MESH sky_mesh;
extern sint16 radial_mesh_active;

typedef struct DRAW_COLOR
{
    uint8 r, g, b;
} DRAW_COLOR;

typedef struct MESH_DRAW_STATE
{
    uint32 depth_mode;
    uint32 depth_shift;
    uint32 tex_semi_trans;
    uint32 cull_backfaces;
    uint32 next_semitransparency;
    uint32 prim_flags;
    uint32 shade_flags;
} MESH_DRAW_STATE;

typedef struct MESH_EFFECT_TEXTURE
{
    sint32 page_x, page_y;
    sint32 clut_x, clut_y;
    uint32 width, height;
    uint32 u, v;
} MESH_EFFECT_TEXTURE;

extern MESH_EFFECT_TEXTURE mesh_effect_tex[32];
extern DRAW_COLOR draw_color;
extern MESH_DRAW_STATE mesh_draw_state;

void render_init_depth_mode(void);
void mesh_effect_set_uv(POLY_FT4 *poly, const MESH_EFFECT_TEXTURE *tex);
sint32 mesh_effect_bind_tex(uint32 atlas_idx, uint32 slot);
void mesh_effect_draw_quad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, uint32 tex_slot, uint32 color, uint32 transparent);
void render_emit_mesh_prims(const MODEL_GEOMETRY *mesh);
void draw_set_color_rgb(uint32 r, uint32 g, uint32 b);
sint32 draw_set_color_packed(sint32 color);

#endif
