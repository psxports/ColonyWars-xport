#ifndef EFFECTS_H
#define EFFECTS_H

#include "psx.h"
#include "configuration.h"

enum { EFFECT_CAPACITY = 314, EFFECT_TYPES = 10 };

typedef struct STREAK_COLOR
{
    uint32 inner, outer;
} STREAK_COLOR;

enum
{
    STREAK_HULL = 0,
    STREAK_ANTI_SHIELD = 16,
    STREAK_SCATTER = 32,
    STREAK_TURRET_GREEN = 48,
    STREAK_TURRET_BLUE = 64
};

extern const STREAK_COLOR streak_colors[81];

extern const sint32 mine_detail_distances[2];
extern const sint32 asteroid_detail_distances[4];

typedef struct EFFECT_MODEL
{
    const sint32 *detail_distances;
    MATRIX rotation;
    uint32 index, mesh;
    sint16 normalize_countdown;
    sint16 spin[3];
} EFFECT_MODEL;

typedef struct EFFECT EFFECT;
struct EFFECT
{
    VECTOR position, velocity;
    uint32 color, alternate_color;
    const STREAK_COLOR *palette;
    uint32 maximum_shift;
    uint32 lifetime, previous_distance;
    uint16 scale;
    sint16 streak[3];
    uint16 category, type, radius, visible, flags;
    EFFECT *next, *previous, *next_of_type, *previous_of_type;
    uint32 owner;
    uint16 owner_id, excluded_kind;
    void (*contact)(EFFECT *effect, EFFECT *other);
    DAMAGE_SOURCE damage_source;
    uint32 heap_reservation;
    EFFECT_MODEL model;
    EFFECT *linked_shot;
    uint16 collision_checked;
};

typedef struct EFFECT_POOL
{
    EFFECT nodes[EFFECT_CAPACITY];
    EFFECT *free_head, *active_head;
    EFFECT *by_type[EFFECT_TYPES];
    EFFECT *pending[EFFECT_CAPACITY];
    EFFECT *rendering;
    EFFECT *nearby[2];
    uint32 distance[2];
    uint32 active_count, pending_count;
} EFFECT_POOL;

extern EFFECT_POOL effect_pool;
void effects_reset(void);

#endif
