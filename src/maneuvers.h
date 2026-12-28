#ifndef MANEUVERS_H
#define MANEUVERS_H

#include "objects.h"

uint32 target_set_relative_angles(GAME_OBJECT *object, uint32 x, uint32 y, uint32 z);
void maneuver_begin_yaw(GAME_OBJECT *object, uint32 ticks, OBJECT_CALLBACK completion, uint32 yaw, uint32 pitch, OBJECT_CALLBACK update);
void maneuver_handle_contact(GAME_OBJECT *object);

#endif
