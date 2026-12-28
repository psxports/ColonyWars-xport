#ifndef CAMERA_EFFECTS_H
#define CAMERA_EFFECTS_H

#include "objects.h"
#include "effects.h"

void camera_draw_effect_streaks(EFFECT *effect);
void camera_draw_particle_layers(void);
void starfield_init(void);
void camera_draw_impact(const WORLD_VECTOR *impact_pos, uint32 effect_ticks);

#endif
