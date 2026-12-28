#ifndef COLLISION_H
#define COLLISION_H

#include "psx.h"

typedef struct COLLISION_STATE
{
    VECTOR point;
    VECTOR n;
    uint32 max_model_extent;
} COLLISION_STATE;

extern COLLISION_STATE col_state;

#endif
