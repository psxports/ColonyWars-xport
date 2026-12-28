#ifndef MODELS_H
#define MODELS_H

#include "psx.h"
#include "fixed_math.h"

enum
{
    MODEL_CAPACITY = 55,
    MODEL_FRAGMENT_CAPACITY = 12,
    MODEL_TABLE_HEAP_BYTES = 7315
};

typedef struct MOD_FACE
{
    uint32 corners, vertex[4], n_idx;
    uint16 clut, page;
    UV uv[4];
    uint32 color;
    sint16 neighbor[4];
    SVECTOR center;
    uint32 trailing_word;
} MOD_FACE;

typedef struct MODEL_VERTEX_GRID
{
    uint32 reservation;
    uint32 axis, extent;
    sint16 vertex[16][16];
} MODEL_VERTEX_GRID;

typedef struct MODEL_FRAGMENT_BOUNDS
{
    uint32 header_reservation, box_reservation;
    uint32 face_count, radius;
    LOCAL_VECTOR center, half_extent;
} MODEL_FRAGMENT_BOUNDS;

enum
{
    COLLISION_FACE_LIMIT = 474,
    COLLISION_GROUP_LIMIT = 3,
    COLLISION_LEAF_LIMIT = 9,
    COLLISION_LEAF_FACE_LIMIT = 107
};

typedef struct COLLISION_FACE
{
    uint32 kind;
    LOCAL_VECTOR n, anchor[2], edge_n[4];
} COLLISION_FACE;

typedef struct COLLISION_BOX
{
    LOCAL_VECTOR center, extent;
} COLLISION_BOX;

typedef struct COLLISION_LEAF
{
    COLLISION_BOX box;
    uint32 face_count;
    uint16 face_indices[COLLISION_LEAF_FACE_LIMIT];
} COLLISION_LEAF;

typedef struct COLLISION_GROUP
{
    COLLISION_BOX box;
    uint32 leaf_count;
    COLLISION_LEAF leaves[COLLISION_LEAF_LIMIT];
} COLLISION_GROUP;

typedef struct MODEL_COLLISION
{
    uint32 reservation, radius, grp_count;
    COLLISION_BOX box;
    COLLISION_GROUP grps[COLLISION_GROUP_LIMIT];
    COLLISION_FACE faces[COLLISION_FACE_LIMIT];
} MODEL_COLLISION;

typedef struct OBJECT_RENDER
{
    uint32 flags, scale_shift, depth_mode, color;
    uint32 camera_x, camera_y, camera_z;
} OBJECT_RENDER;

typedef union TMD_TEXTURE
{
    uint32 word;

    struct
    {
        UV uv;
        uint16 attribute;
    };
} TMD_TEXTURE;

typedef struct TMD_PRIMITIVE
{
    uint8 code;
    uint32 color;
    TMD_TEXTURE tex[4];
    uint16 vertex[4], n_idx[4];
} TMD_PRIMITIVE;

typedef struct MODEL_GEOMETRY
{
    uint32 reservation;
    uint32 prim_count;
    TMD_PRIMITIVE *prims;
    uint32 vertex_reservation, n_reservation, face_reservation;
    uint32 vertex_count, n_count, face_count, triangle_count;
    SVECTOR *vertices, *n_vectors;
    MOD_FACE *faces;
} MODEL_GEOMETRY;

typedef struct MODEL_FRAGMENT
{
    MODEL_GEOMETRY geometry;
    MODEL_FRAGMENT_BOUNDS bounds;
    LOCAL_VECTOR origin;
    uint32 edge_count;
} MODEL_FRAGMENT;

typedef struct MODEL_RECORD
{
    MODEL_GEOMETRY mesh;
    MODEL_COLLISION col_data;
    const MODEL_COLLISION *col;
    MODEL_VERTEX_GRID grid;
    MODEL_FRAGMENT fragments[MODEL_FRAGMENT_CAPACITY];
    uint32 radius, fragment_count, imported;
    sint16 proj_radius, extent_x, extent_y, extent_z;
} MODEL_RECORD;

typedef struct MODEL_TABLE
{
    MODEL_RECORD recs[MODEL_CAPACITY];
    uint32 heap_reservation;
} MODEL_TABLE;

extern MODEL_TABLE model_table;
extern uint32 model_target_phase;

typedef struct GAME_MODEL_TEXTURE_SLOT
{
    uint16 pix_ready, clut_ready;
    sint16 pix_x, pix_y, clut_x, clut_y;
    uint32 mode;
} GAME_MODEL_TEXTURE_SLOT;

typedef struct GAME_MODEL_TEXTURES
{
    GAME_MODEL_TEXTURE_SLOT slots[540];
    uint16 pix_keys[31], clut_keys[31];
    uint16 has_keys, shared_count;
    uint32 cursor;
} GAME_MODEL_TEXTURES;

extern GAME_MODEL_TEXTURES game_model_tex;

typedef struct HUD_MODELS
{
    MODEL_GEOMETRY *player_panel, *target_panel, *cockpit;
    const MODEL_GEOMETRY *weapon_icons[16];
    uint16 meter_clut[16], weapon_clut[16];
} HUD_MODELS;

typedef struct GAME_MODEL_LOAD_STATE
{
    HUD_MODELS hud;
    uint32 count, last_bundle_count, first_model, sel_count, condition, parsing;
} GAME_MODEL_LOAD_STATE;

extern GAME_MODEL_LOAD_STATE game_model_load;

void model_discard_arrays(MODEL_GEOMETRY *mesh);
void model_discard_table_arrays(void);
void model_discard_front_arrays(void);
void model_free_tmd(MODEL_GEOMETRY *mesh);
void model_free_converted_mesh(MODEL_GEOMETRY *mesh);
MODEL_GEOMETRY mesh_import_prims(const MODEL_RECORD *src);

#endif
