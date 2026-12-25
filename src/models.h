#ifndef MODELS_H
#define MODELS_H

#include "xport.h"

enum { MODEL_CAPACITY = 55, MODEL_FRAGMENT_CAPACITY = 12, MODEL_TABLE_HEAP_BYTES = 7315 };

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
    sint16 center[3], half_extent[3];
} MODEL_FRAGMENT_BOUNDS;

enum { COLLISION_FACE_LIMIT = 474, COLLISION_GROUP_LIMIT = 3, COLLISION_LEAF_LIMIT = 9, COLLISION_LEAF_FACE_LIMIT = 107 };

typedef struct COLLISION_FACE
{
    uint32 kind;
    sint16 normal[3], anchor[2][3], edge_normal[4][3];
} COLLISION_FACE;

typedef struct COLLISION_BOX
{
    sint16 center[3], extent[3];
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
    uint32 reservation, radius, group_count;
    COLLISION_BOX box;
    COLLISION_GROUP groups[COLLISION_GROUP_LIMIT];
    COLLISION_FACE faces[COLLISION_FACE_LIMIT];
} MODEL_COLLISION;

typedef struct MODEL_RECORD
{
    uint32 mesh;
    MODEL_COLLISION collision_data;
    const MODEL_COLLISION *collision;
    MODEL_VERTEX_GRID grid;
    uint32 fragment_mesh[MODEL_FRAGMENT_CAPACITY];
    MODEL_FRAGMENT_BOUNDS fragment_bounds[MODEL_FRAGMENT_CAPACITY];
    uint32 radius, fragment_count, imported;
    sint16 projected_radius, extent_x, extent_y, extent_z;
} MODEL_RECORD;

typedef struct MODEL_TABLE
{
    MODEL_RECORD records[MODEL_CAPACITY];
    uint32 heap_reservation;
} MODEL_TABLE;

extern MODEL_TABLE model_table;
extern uint32 model_target_phase;

typedef struct GAME_MODEL_TEXTURE_SLOT {
    uint16 pixel_ready, clut_ready;
    sint16 pixel_x, pixel_y, clut_x, clut_y;
    uint32 mode;
} GAME_MODEL_TEXTURE_SLOT;

typedef struct GAME_MODEL_TEXTURES {
    GAME_MODEL_TEXTURE_SLOT slots[540];
    uint16 pixel_keys[31], clut_keys[31];
    uint16 has_keys, shared_count;
    uint32 cursor;
} GAME_MODEL_TEXTURES;

extern GAME_MODEL_TEXTURES game_model_textures;

typedef struct GAME_MODEL_LOAD_STATE {
    uint32 count, last_bundle_count, first_model, selected_count, condition, parsing;
} GAME_MODEL_LOAD_STATE;

extern GAME_MODEL_LOAD_STATE game_model_load;

sint32 mesh_load_fragments(uint32 chunk, MODEL_RECORD *output, uint32 source_mesh);

#endif
