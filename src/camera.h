#ifndef CAMERA_H
#define CAMERA_H

#include "psx.h"

typedef struct CAMERA_STATE
{
    uint32 mode;
    uint32 alternate_follow;
    uint32 x, y, z;
    VECTOR up;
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
void camera_set_target(uint32 object);
uint32 camera_set_follow_distance(uint32 distance, uint32 smooth);
uint32 camera_set_position(uint32 vector);
uint32 camera_set_position_native(const VECTOR *vector);
uint32 camera_enable_flag20(void);
void camera_set_up(uint32 x, uint32 y, uint32 z);
uint32 camera_build_axes(VECTOR *forward_input, VECTOR *up_input);
uint32 camera_follow_target(void);
uint32 camera_apply_vertical_scale(void);
uint32 camera_update_modes(void);
uint32 camera_from_transform(uint32 transform);
uint32 camera_from_direction(uint32 object);
uint32 camera_look_at_object_point(uint32 object);
uint32 camera_dispatch(void);
uint32 camera_set_target_pair(uint32 object, uint32 reference);
uint32 camera_set_offset(uint32 vector, uint32 first_parameter, uint32 second_parameter);
uint32 camera_set_look_at_object_offset(uint32 object, uint32 vector);
uint32 camera_set_look_at_point(uint32 vector);
uint32 camera_set_look_at_object(uint32 object);
uint32 camera_apply_translation(uint32 vector);
uint32 camera_apply_translation_native(const VECTOR *vector);
uint32 camera_request_snap(void);

#endif
