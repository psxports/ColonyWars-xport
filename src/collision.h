#ifndef COLLISION_H
#define COLLISION_H

#include "psx.h"

typedef struct COLLISION_STATE
{
    VECTOR point;
    VECTOR normal;
    uint32 max_model_extent;
} COLLISION_STATE;

extern COLLISION_STATE collision_state;
extern uint32 active_fragments;
extern uint32 frame_vsync_sample;

#endif
