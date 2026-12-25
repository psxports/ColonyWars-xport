#ifndef LIGHTING_H
#define LIGHTING_H

#include "psx.h"

typedef struct LIGHT_SOURCE {
    uint32 enabled;
    uint8 color[3];
} LIGHT_SOURCE;

typedef struct LIGHTING {
    LIGHT_SOURCE sources[3];
    uint8 background[3];
    MATRIX matrix;
    MATRIX directions;
} LIGHTING;

extern LIGHTING lighting;

#endif
