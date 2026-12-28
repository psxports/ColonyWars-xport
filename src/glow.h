#ifndef GLOW_H
#define GLOW_H

#include "objects.h"

void glow_draw_rays(uint32 x, uint32 y, uint32 size, uint32 depth, uint32 color);
void glow_draw_radial(const VECTOR *pos, uint32 radius, uint32 color, uint32 perspective);
void glow_draw_proj_ring(sint32 x, sint32 y, sint32 radius, uint32 center_color, uint32 edge_color);
void glow_draw_star(const uint32 pos[3], uint32 color, uint32 size);
void glow_draw_proj(sint32 x, sint32 y, sint32 radius, uint32 center_color, uint32 edge_color);

#endif
