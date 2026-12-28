#ifndef OBJECT_DRAW_H
#define OBJECT_DRAW_H

#include "objects.h"

void game_update_object_fade_out(GAME_OBJECT *fade_task);
void game_update_object_fade_in(GAME_OBJECT *object);
void game_draw_scene_object(GAME_OBJECT *object);
void game_update_model_transition(GAME_OBJECT *object);

#endif
