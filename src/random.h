#ifndef RANDOM_H
#define RANDOM_H

#include "xport.h"

typedef struct RANDOM_STREAMS
{
    uint32 shared_seed;
    uint32 scene_seed;
} RANDOM_STREAMS;

extern RANDOM_STREAMS random_streams;

uint32 game_effect_next_seed(uint32 seed);

#endif
