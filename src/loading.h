#ifndef LOADING_H
#define LOADING_H

#include "xport.h"
#include "psx.h"
#include "fixed_math.h"
#include "video.h"
#include "models.h"

typedef struct LOADING_MODEL
{
    MODEL_GEOMETRY geometry;
    uint16 normalization_ticks;
    void (*draw_mesh)(const MODEL_GEOMETRY *);
    sint32 (*draw)(struct LOADING_MODEL *);
    OBJECT_RENDER render;
    uint32 flags;
    MATRIX matrix;
    WORLD_VECTOR pos;
} LOADING_MODEL;

typedef struct SCENE_LOADING
{
    uint32 active, fade, updates, field_phase, dispatching;
    uint32 buffer_phase, star_seed, phase, light_phase;
    uint32 forward_step, descent_step, shake_strength;
    VECTOR camera_pos;
    SVECTOR angles;
    LOADING_MODEL ship, hangar;
    PROJECTION_WORKSPACE *star_proj;
} SCENE_LOADING;

extern SCENE_LOADING scene_loading;
extern const SCENE_LOADING scene_loading_defaults;

sint32 level_load_callback(sint32 mode);
void scene_suspend_loading(void);
void scene_resume_loading(void);
void scene_tick_loading(void);
sint32 scene_stop_loading(void);

#endif
