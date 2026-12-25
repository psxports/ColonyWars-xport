#ifndef PRIMITIVES_H
#define PRIMITIVES_H

#include "psx.h"

enum { SKY_VARIANTS = 5, SKY_QUADS = 128 };

typedef struct SKY_MESH
{
    MATRIX environment_rotation;
    VECTOR radial_offset, sun_position;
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
} SKY_MESH;

extern SKY_MESH sky_mesh;
extern sint16 radial_mesh_active;

typedef struct DRAW_COLOR
{
    uint8 red, green, blue;
} DRAW_COLOR;

typedef struct MESH_DRAW_STATE
{
    uint32 depth_mode;
    uint32 depth_shift;
    uint32 texture_semi_trans;
    uint32 cull_backfaces;
    uint32 next_semitransparency;
    uint32 primitive_flags;
    uint32 shade_flags;
} MESH_DRAW_STATE;

typedef struct MESH_EFFECT_TEXTURE
{
    sint32 page_x, page_y;
    sint32 clut_x, clut_y;
    uint32 width, height;
    uint32 u, v;
} MESH_EFFECT_TEXTURE;

extern MESH_EFFECT_TEXTURE mesh_effect_textures[32];
extern DRAW_COLOR draw_color;
extern MESH_DRAW_STATE mesh_draw_state;

void primitives_reset(void);
void mesh_effect_set_uv(POLY_FT4 *quad, const MESH_EFFECT_TEXTURE *texture);
sint32 game_bind_mesh_effect_texture(uint32 texture, uint32 slot);
void game_draw_mesh_effect_quad(SVECTOR *first, SVECTOR *second, SVECTOR *third, SVECTOR *fourth, uint32 texture, uint32 color, uint32 transparent);
uint32 render_emit_gouraud_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena);
uint32 render_emit_textured_gouraud_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code);
uint32 render_emit_textured_gouraud_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code, uint32 fourth_xy);
uint32 render_emit_gouraud_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 fourth_xy);
uint32 render_emit_textured_flat_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code);
uint32 render_emit_textured_flat_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code, uint32 fourth_xy);
uint32 render_emit_flat_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena);
uint32 render_emit_flat_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 fourth_xy);
void render_emit_mesh_primitives(uint32 mesh);
void draw_set_color_rgb(uint32 red, uint32 green, uint32 blue);
sint32 draw_set_color_packed(sint32 color);

#endif
