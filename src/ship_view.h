#ifndef SHIP_VIEW_H
#define SHIP_VIEW_H

#include "frontend.h"
#include "objects.h"
#include "video.h"

void front_build_model_bounds(MODEL_RECORD *model, FRONT_MODEL_BOUNDS *bounds);
uint32 front_init_model_lighting(void);
void front_draw_preview_model(GAME_OBJECT *object);
uint32 front_update_preview_camera(GAME_OBJECT *object);
void front_reset_viewer_controls(void);
uint32 front_init_ship_view(void);
uint32 front_select_preview_cfg(void);
uint32 front_allocate_model_tables(void);
uint32 front_relocate_tmd_tex(MODEL_GEOMETRY *model, const TEX_INFO *info, uint32 tex_idx);
void front_apply_object_rot(GAME_OBJECT *object);
uint32 front_draw_viewer_objects(void);
void front_free_preview_models(void);
void front_update_ship_scr(void);
void front_close_ship_scr(void);
void front_draw_viewer_controls(void);
uint32 front_configure_preview_lighting(GAME_OBJECT *object, uint32 bright);
void front_draw_preview_prims(GAME_OBJECT *object);
GAME_OBJECT *front_create_preview_camera(void);

#endif
