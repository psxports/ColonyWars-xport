#ifndef CAMERA_H
#define CAMERA_H

#include "objects.h"

struct LOADING_MODEL;

typedef struct CAMERA_TARGET
{
    GAME_OBJECT *object;
    const struct LOADING_MODEL *loading;
} CAMERA_TARGET;

typedef struct CAMERA_STATE
{
    OBJECT_MOTION *active, *follow_camera;
    GAME_OBJECT *reference, *eye_object;
    CAMERA_TARGET subject, target;
    const VECTOR *focus;
    uint32 mode;
    uint32 alternate_follow;
    uint32 x, y, z;
    OBJECT_MOTION follow_motion;
    VECTOR up;
    MATRIX unscaled_view;
    MATRIX view;
    MATRIX render;
    uint32 basis_selector;
    uint32 follow_flags;
    uint32 follow_distance;
    uint32 smooth_follow;
    uint32 snap_requested;
} CAMERA_STATE;

extern CAMERA_STATE camera_state;

void camera_reset_follow(void);
void camera_set_target(GAME_OBJECT *object, const struct LOADING_MODEL *loading);
uint32 camera_set_follow_distance(uint32 distance, uint32 smooth);
OBJECT_MOTION *camera_set_pos(const VECTOR *pos);
uint32 camera_lock_up(void);
void camera_set_up(uint32 x, uint32 y, uint32 z);
uint32 camera_build_axes(VECTOR *forward_input, VECTOR *up_input);
uint32 camera_apply_vertical_scale(void);
uint32 camera_update_modes(void);
uint32 camera_dispatch(void);
uint32 camera_set_target_pair(GAME_OBJECT *object, GAME_OBJECT *reference);
uint32 camera_set_eye_object(GAME_OBJECT *object);
uint32 camera_set_focus(const VECTOR *point);
uint32 camera_apply_translation(const VECTOR *translation);
uint32 camera_request_snap(void);

#endif
