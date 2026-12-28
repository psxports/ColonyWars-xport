#ifndef VIDEO_H
#define VIDEO_H

#include "xport.h"
#include "psx.h"

enum
{
    VIDEO_NTSC = 0,
    VIDEO_PAL = 1
};

enum
{
    RENDER_BUCKETS = 4448,
    FRONT_BUCKETS = 499
};

enum
{
    RENDER_LIST_BYTES = 0x19400,
    FRONT_LIST_ENTRIES = 2000
};

typedef struct TEX_INFO
{
    uint32 mode;
    PSX_RECT img_rect;
    const uint8 *pix;
    size_t pix_bytes;
    PSX_RECT clut;
    uint16 clut_data[256];
} TEX_INFO;

typedef struct PACKET_LIST
{
    uint32 *words;
    uint32 capacity, used;
} PACKET_LIST;

void *render_packet_at(PACKET_LIST *list, uint32 offset, uint32 size);

typedef struct RENDER_BUFFER
{
    DRAWENV draw;
    DISPENV disp;
    uint32 ot[RENDER_BUCKETS];
    PACKET_LIST list;
} RENDER_BUFFER;

typedef struct RENDER_STATE
{
    RENDER_BUFFER buffers[2], *active;
    PACKET_LIST *list;
    uint32 reservation, last_bucket;
    uint32 *ot_base;
    uint32 ot_count;
    sint32 line_depth;
    uint32 submit_tick, draw_ticks;
} RENDER_STATE;

typedef struct FRONT_BUFFER
{
    uint32 ot[FRONT_BUCKETS];
    uint32 reservation;
    PACKET_LIST list;
} FRONT_BUFFER;

enum
{
    BACKGROUND_COLUMNS = 8,
    BACKGROUND_ROWS = 7,
    BACKGROUND_LIGHTS = 3,
    BACKGROUND_VERTICES = (BACKGROUND_COLUMNS + 1) * (BACKGROUND_ROWS + 1)
};

typedef struct BACKGROUND_LIGHT
{
    sint16 x, y, falloff;
    uint8 target[3], step[3], cur[3];
} BACKGROUND_LIGHT;

typedef struct FRONT_BACKGROUND
{
    uint32 phase, bank;
    BACKGROUND_LIGHT lights[BACKGROUND_LIGHTS];
    XY points[BACKGROUND_VERTICES];
    RGBC colors[BACKGROUND_VERTICES];
    POLY_GT4 quads[2][BACKGROUND_COLUMNS * BACKGROUND_ROWS];
    uint32 quad_reservations[2], point_reservation, color_reservation;
} FRONT_BACKGROUND;

typedef struct FRONT_RENDER
{
    DRAWENV draw, saved_draw;
    DISPENV disp;
    FRONT_BUFFER buffers[2], *active, *spare;
    FRONT_BACKGROUND background;
    uint32 last_bucket, next_last_bucket;
    sint16 saved_bucket;

    struct
    {
        uint16 width_words, height, trim, opening_step, closing_step;
    } logo;
} FRONT_RENDER;

extern RENDER_STATE render_state;
extern uint32 frame_vsync_sample;
extern FRONT_RENDER front_render;
void front_reset_tex_regions(void);
void render_begin_buffer(uint32 entries);
uint32 *render_bucket(uint32 idx);
uint32 *front_bucket(uint32 idx);

extern sint16 render_s_table[4096];

enum
{
    LOADING_STAR_COUNT = 135
};

typedef struct LOADING_STAR
{
    uint16 x, y, z, pad;
} LOADING_STAR;

// loading and gameplay share the same projection storage
typedef union PROJECTION_WORKSPACE
{
    LOADING_STAR stars[LOADING_STAR_COUNT];
    uint32 depth[256];
    uint16 vertex_depth[1024];
    uint16 mac0[160];
    uint32 color[64];
} PROJECTION_WORKSPACE;

extern PROJECTION_WORKSPACE proj_workspace;
extern PROJECTION_WORKSPACE *sky_proj;

enum
{
    MESH_FIXED_GROUP_LIMIT = 1024 / 3,
    MESH_ADAPTIVE_GROUP_LIMIT = 512 / 3
};

typedef union PROJECTION_FLAGS
{
    uint16 grps[MESH_FIXED_GROUP_LIMIT];
    uint8 brightness[32 * 32];
} PROJECTION_FLAGS;

extern PROJECTION_FLAGS proj_flags;

typedef struct CURVE_TABLES
{
    uint32 weights[16][4];
    uint32 colors[2][16];
    uint32 status[16];
} CURVE_TABLES;

extern CURVE_TABLES curve_tables;

typedef union SUBDIVISION_VERTEX
{
    uint32 words[2];
    sint16 coord[4];
} SUBDIVISION_VERTEX;

typedef struct MESH_SUBDIVISION
{
    SUBDIVISION_VERTEX vertices[25];
    uint32 scr[25], depth[25];
    UV uv[25];
} MESH_SUBDIVISION;

typedef struct GEOMETRY_WORKSPACE
{
    union
    {
        // the 256-vertex path projects two extra vertices in its final triple
        sint32 scr[258];

        struct
        {
            sint32 scr[168];
            uint16 depth[168];
        } compact;

        struct
        {
            sint32 scr[170];
            uint16 depth[168];
        } adaptive;

        uint16 depth[512];
        MESH_SUBDIVISION subdiv;
    } scratch;

    union
    {
        sint32 scr[1024];
        XY points[1024];
    };

    sint32 *mesh_scr;
    uint16 depth[1024];
    uint16 raw_depth[258];
    sint32 raw_scr[510];
    MATRIX object_matrix;
} GEOMETRY_WORKSPACE;

extern GEOMETRY_WORKSPACE geometry_workspace;

typedef struct VIDEO_ORIGIN
{
    sint32 x;
    sint32 y;
} VIDEO_ORIGIN;

typedef struct VIDEO_VIEW
{
    sint32 center_x;
    sint32 center_y;
    uint32 width;
    uint32 height;
    sint32 clip_left;
    sint32 clip_right;
    sint32 clip_top;
    sint32 clip_bottom;
    sint32 proj;
    sint32 half_proj;
    sint32 geom_x;
    sint32 geom_y;
    sint32 near_depth;
    sint32 far_depth;
} VIDEO_VIEW;

extern const uint32 video_pal_scale_numerator;
extern uint32 video_tex_blend;
extern uint32 video_standard;
extern VIDEO_ORIGIN video_origin;
extern VIDEO_ORIGIN video_saved_origin[2];
extern const VIDEO_VIEW video_default_view;
extern VIDEO_VIEW video_view;

#endif
