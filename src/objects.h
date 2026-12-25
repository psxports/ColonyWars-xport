#ifndef OBJECTS_H
#define OBJECTS_H

#include "xport.h"

enum { OBJECT_CAPACITY = 54, OBJECT_CATEGORY_COUNT = 10 };

typedef struct TARGET_GEOMETRY
{
    // tractor retrieval also stores its signed alignment here
    uint32 distance;
    uint32 yaw, pitch;
    uint32 base_yaw, base_pitch;
    uint32 yaw_magnitude, pitch_magnitude;
    uint32 reverse_yaw, reverse_pitch;
    uint32 reverse_yaw_magnitude, reverse_pitch_magnitude;
} TARGET_GEOMETRY;

extern TARGET_GEOMETRY target_geometry;

typedef struct OBJECT_LIST
{
    uint32 head, tail;
} OBJECT_LIST;

typedef struct OBJECT_POOL
{
    OBJECT_LIST categories[OBJECT_CATEGORY_COUNT];
    uint32 active_head, active_tail, free_head;
    uint32 pending[OBJECT_CAPACITY];
    uint32 pending_count, allocated;
    uint16 next_generation;
    sint16 player_side;
} OBJECT_POOL;

extern OBJECT_POOL object_pool;
uint32 object_lookup(uint32 identifier);
uint32 object_initialize_pool(void);
uint32 object_list_prepend(uint32 object, uint32 list);
uint32 object_list_remove(uint32 object, uint32 list);
uint32 object_link_chain(uint32 object);
uint32 object_unlink_chain(uint32 object);
uint32 object_allocate(uint32 list);
uint32 object_flush_removed(void);
uint32 object_update_all(void);
uint32 object_init(uint32 object);
uint32 object_advance_counter_twice(uint32 object);
uint32 object_advance_counter_pair(uint32 object);
void object_noop_first(void);
void object_noop_second(void);
uint32 front_create_model_object(sint32 model_index, uint32 x, uint32 y, uint32 z, uint32 type);
uint32 game_create_object(uint32 model, uint32 x, uint32 y, uint32 z, uint32 kind);
uint32 game_mark_object_for_removal(uint32 object);
uint32 game_update_object_removal(uint32 object);

#endif
