#ifndef OBJECT_MOTION_H
#define OBJECT_MOTION_H

#include "objects.h"

void game_get_object_forward(GAME_OBJECT *object, VECTOR *dst);
void game_update_reprogrammed_target(GAME_OBJECT *object);
void game_update_object_state(GAME_OBJECT *object);
uint32 game_update_object_movement(GAME_OBJECT *object);
sint32 game_set_acceleration_from_basis(GAME_OBJECT *object, uint32 scale);
void game_rotate_object_basis(GAME_OBJECT *object);
void game_set_object_rot(GAME_OBJECT *object, uint32 yaw, uint32 pitch, uint32 roll);

#endif
