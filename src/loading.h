#ifndef LOADING_H
#define LOADING_H

#include "xport.h"
#include "psx.h"
#include "video.h"

typedef struct SCENE_LOADING {
    uint32 active, fade, updates, field_phase, dispatching;
    uint32 buffer_phase, star_seed, phase, light_phase;
    uint32 forward_step, descent_step, shake_strength;
    VECTOR camera_position;
    SVECTOR angles;
    uint32 ship_bundle, hangar_bundle;
    PROJECTION_WORKSPACE *star_projection;
} SCENE_LOADING;

extern SCENE_LOADING scene_loading;
extern const SCENE_LOADING scene_loading_defaults;
extern const sint16 loading_light_colors[3][3];
extern PsxInterruptCallback scene_loading_callback;

sint32 level_load_callback(sint32 mode);
void scene_suspend_loading(void);
PsxInterruptCallback scene_resume_loading(void);
sint32 scene_stop_loading(void);
void scene_free_resources(void);
void scene_stars_update(void);
uint32 scene_hangar_update(void);
void scene_hangar_draw(void);
uint32 scene_stars_draw(void);
void scene_hangar_frame(void);
void scene_stars_frame(void);
PsxInterruptCallback scene_start_hangar(void);
PsxInterruptCallback scene_start_stars(void);
void game_wait_hangar_departure(void);

#endif
