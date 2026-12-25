#ifndef VIDEO_H
#define VIDEO_H

#include "xport.h"
#include "psx.h"

enum { VIDEO_NTSC = 0, VIDEO_PAL = 1 };

enum { LOADING_STAR_COUNT = 135 };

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

extern PROJECTION_WORKSPACE projection_workspace;
extern PROJECTION_WORKSPACE *sky_projection;

enum
{
    MESH_FIXED_GROUP_LIMIT = 1024 / 3,
    MESH_ADAPTIVE_GROUP_LIMIT = 512 / 3
};

typedef union PROJECTION_FLAGS
{
    uint16 groups[MESH_FIXED_GROUP_LIMIT];
    uint8 brightness[32 * 32];
} PROJECTION_FLAGS;

extern PROJECTION_FLAGS projection_flags;

typedef union SUBDIVISION_VERTEX
{
    uint32 words[2];
    sint16 coordinate[4];
} SUBDIVISION_VERTEX;

typedef struct MESH_SUBDIVISION
{
    SUBDIVISION_VERTEX vertices[25];
    uint32 screen[25], depth[25];
    UV uv[25];
} MESH_SUBDIVISION;

typedef struct GEOMETRY_WORKSPACE
{
    union
    {
        // the 256-vertex path projects two extra vertices in its final triple
        sint32 screen[258];
        struct
        {
            sint32 screen[168];
            uint16 depth[168];
        } compact;
        struct
        {
            sint32 screen[170];
            uint16 depth[168];
        } adaptive;
        uint16 depth[512];
        MESH_SUBDIVISION subdivision;
    } scratch;
    union
    {
        sint32 screen[1024];
        XY points[1024];
    };
    sint32 *mesh_screen;
    uint16 depth[1024];
    uint16 raw_depth[258];
    sint32 raw_screen[510];
    MATRIX object_rotation;
} GEOMETRY_WORKSPACE;

extern GEOMETRY_WORKSPACE geometry_workspace;

typedef struct PAUSE_PREVIEW
{
    MATRIX view, rotation;
    VECTOR camera, position;
    SVECTOR vertices[256];
    XY screen[256];
    sint16 depth[256];
    uint16 flags[85];
} PAUSE_PREVIEW;

extern PAUSE_PREVIEW pause_preview;

typedef struct ANIM_MOVIE
{
    uint32 display_parameter, result, skip_delay;
    uint16 width, height, active, frame;
    uint8 clear;
} ANIM_MOVIE;

extern ANIM_MOVIE anim_movie;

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
    sint32 projection;
    sint32 half_projection;
    sint32 geom_x;
    sint32 geom_y;
    sint32 near_depth;
    sint32 far_depth;
} VIDEO_VIEW;

extern const uint32 video_pal_scale_numerator;
extern uint32 video_texture_blend;
extern uint32 video_skip_submission;
extern uint32 video_standard;
extern VIDEO_ORIGIN video_origin;
extern VIDEO_ORIGIN video_saved_origin[2];
extern const VIDEO_VIEW video_default_view;
extern VIDEO_VIEW video_view;

#endif
