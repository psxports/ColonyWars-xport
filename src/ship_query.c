#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

uint32 game_count_script_ship_objects(uint32 identifier, uint32 category)
{
    GAME_OBJECT *object;
    uint32 tracked_slot, count = 0;
    FUNCTION_MARKER(0x800AE0BC, "GAME.OVL");
    if ((sint32)identifier >= 1000)
    {
        tracked_slot = identifier - 1000;
        object = mission_state.tracked[tracked_slot].object;
        if (object == NULL)
            return 0;
        if ((uint32)object->generation != (uint32)mission_state.tracked[tracked_slot].generation)
            return 0;
        return (object->flags & 0x8000) == 0;
    }
    object = object_lookup(category);
    while (object != NULL)
    {
        if (object->identifier == identifier)
            ++count;
        object = object->category_next;
    }
    return count;
}

GAME_OBJECT *game_find_script_ship_near(GAME_OBJECT *object, uint32 identifier, uint32 range, uint32 excluded_flags)
{
    FUNCTION_MARKER(0x800A2458, "GAME.OVL");
    GAME_OBJECT *candidate, *nearest = NULL;
    uint32 tracked_slot, ship_category;
    uint32 distance;
    if ((sint32)identifier >= 1000)
    {
        tracked_slot = identifier - 1000;
        candidate = mission_state.tracked[tracked_slot].object;
        if (candidate == NULL)
            return NULL;
        if ((uint32)candidate->generation != (uint32)mission_state.tracked[tracked_slot].generation || candidate->flags & 0x8000)
            return NULL;
        if ((sint32)range < (sint32)(uint32)vector_len_approx(candidate->motion.coords[0] - object->motion.coords[0], candidate->motion.coords[1] - object->motion.coords[1], candidate->motion.coords[2] - object->motion.coords[2]))
            return NULL;
        return (candidate->flags & excluded_flags) == 0 ? candidate : NULL;
    }
    if (identifier == 0)
    {
        candidate = object_pool.player;
        if ((sint32)range < (sint32)(uint32)vector_len_approx(candidate->motion.coords[0] - object->motion.coords[0], candidate->motion.coords[1] - object->motion.coords[1], candidate->motion.coords[2] - object->motion.coords[2]))
            return NULL;
        return object_pool.player;
    }
    ship_category = script_ships[identifier].category;
    ++range;
    candidate = object_lookup(ship_category);
    while (candidate != NULL)
    {
        if (candidate->identifier == identifier && candidate != object && !(candidate->flags & 0x8000))
        {
            distance = vector_len_approx(candidate->motion.coords[0] - object->motion.coords[0], candidate->motion.coords[1] - object->motion.coords[1], candidate->motion.coords[2] - object->motion.coords[2]);
            if ((sint32)distance < (sint32)range && !(candidate->flags & excluded_flags))
            {
                range = distance;
                nearest = candidate;
            }
        }
        candidate = candidate->category_next;
    }
    return nearest;
}

GAME_OBJECT *game_find_script_ship_health_below(uint32 identifier, uint32 threshold_percent)
{
    GAME_OBJECT *object;
    uint32 max_health, health_times_100;
    FUNCTION_MARKER(0x800AE76C, "GAME.OVL");
    object = object_lookup(script_ships[identifier].category);
    while (object != NULL)
    {
        if (object->identifier == identifier)
        {
            max_health = script_ships[identifier].shield + script_ships[identifier].hull;
            health_times_100 = (object->shield + object->hull) * 100;
            if (max_health == 0 || max_health == 0xFFFFFFFF && health_times_100 == 0x80000000)
                abort();
            if ((sint32)health_times_100 / (sint32)max_health < (sint32)threshold_percent)
                return object;
        }
        object = object->category_next;
    }
    return NULL;
}

GAME_OBJECT *game_find_nearest_league_object(GAME_OBJECT *object, uint32 excluded_flags)
{
    GAME_OBJECT *candidate, *nearest = NULL;
    uint32 min_distance = 0x7FFFFFF, distance;
    FUNCTION_MARKER(0x800AE25C, "GAME.OVL");
    candidate = object_lookup(1);
    while (candidate != NULL)
    {
        distance = vector_len_approx(candidate->motion.coords[0] - object->motion.coords[0], candidate->motion.coords[1] - object->motion.coords[1], candidate->motion.coords[2] - object->motion.coords[2]);
        target_geometry.distance = distance;
        if ((sint32)distance < (sint32)min_distance && candidate->kind != 0)
        {
            if (!(candidate->flags & 0x8000) && !(candidate->flags & excluded_flags))
            {
                min_distance = distance;
                nearest = candidate;
            }
        }
        candidate = candidate->category_next;
    }
    return nearest;
}

GAME_OBJECT *game_find_nearest_navy_object(GAME_OBJECT *object, uint32 excluded_flags)
{
    GAME_OBJECT *candidate, *nearest = NULL;
    uint32 min_distance = 0x7FFFFFF, distance;
    FUNCTION_MARKER(0x800AE348, "GAME.OVL");
    candidate = object_lookup(3);
    while (candidate != NULL)
    {
        distance = vector_len_approx(candidate->motion.coords[0] - object->motion.coords[0], candidate->motion.coords[1] - object->motion.coords[1], candidate->motion.coords[2] - object->motion.coords[2]);
        target_geometry.distance = distance;
        if ((sint32)distance < (sint32)min_distance && candidate->kind != 0)
        {
            if (!(candidate->flags & 0x8000) && !(candidate->flags & excluded_flags))
            {
                min_distance = distance;
                nearest = candidate;
            }
        }
        candidate = candidate->category_next;
    }
    return nearest;
}

GAME_OBJECT *game_find_nearby_opposing_ship(GAME_OBJECT *object, uint32 range)
{
    GAME_OBJECT *target;
    uint32 distance;
    FUNCTION_MARKER(0x800A4D7C, "GAME.OVL");
    if (object->kind == 3)
        target = game_find_nearest_league_object(object, 0);
    else
        target = game_find_nearest_navy_object(object, 0);
    if (target == NULL)
        return NULL;
    distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
    return (sint32)distance < (sint32)range ? target : NULL;
}

GAME_OBJECT *game_select_ship_task_target(GAME_OBJECT *object, uint32 selection_mode, uint32 category, uint32 identifier, uint32 excluded_flags)
{
    FUNCTION_MARKER(0x800A5AD4, "GAME.OVL");
    if (selection_mode == 0)
        return game_find_script_ship_near(object, identifier, 0x7FFFFFF, excluded_flags);
    if (selection_mode == 3)
    {
        if (category == 3)
            return game_find_nearest_navy_object(object, excluded_flags);
        return game_find_nearest_league_object(object, excluded_flags);
    }
    return game_find_nearest_object(object, selection_mode == 2 ? 0 : 1, category, excluded_flags);
}

uint32 game_count_matching_active_ship_objects(GAME_OBJECT *reference)
{
    uint32 categories[2] = {3, 1};
    GAME_OBJECT *object;
    uint32 category_idx, identifier, count = 0;
    FUNCTION_MARKER(0x800AE19C, "GAME.OVL");
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        object = object_lookup(categories[category_idx]);
        if (object != NULL)
        {
            identifier = reference->identifier;
            do
            {
                if (object->identifier == identifier && !(object->flags & 0x8000))
                    ++count;
                object = object->category_next;
            } while (object != NULL);
        }
    }
    return count;
}

GAME_OBJECT *game_find_nearest_object_in_range(GAME_OBJECT *object, uint32 category, uint32 range, uint32 excluded_flags)
{
    GAME_OBJECT *candidate, *nearest = NULL;
    uint32 distance;
    FUNCTION_MARKER(0x800AE434, "GAME.OVL");
    candidate = object_lookup(category);
    while (candidate != NULL)
    {
        distance = vector_len_approx((sint32)(object->motion.coords[0] - candidate->motion.coords[0]), (sint32)(object->motion.coords[1] - candidate->motion.coords[1]), (sint32)(object->motion.coords[2] - candidate->motion.coords[2]));
        target_geometry.distance = distance;
        if ((sint32)distance < (sint32)range)
        {
            if (!(candidate->flags & 0x8000) && !(candidate->flags & excluded_flags))
            {
                range = distance;
                nearest = candidate;
            }
        }
        candidate = candidate->category_next;
    }
    return nearest;
}

GAME_OBJECT *game_find_active_ship_by_identifier(uint32 identifier, uint32 category)
{
    GAME_OBJECT *object;
    uint32 tracked_slot;
    FUNCTION_MARKER(0x800A268C, "GAME.OVL");
    if ((sint32)identifier >= 1000)
    {
        tracked_slot = identifier - 1000;
        object = mission_state.tracked[tracked_slot].object;
        if (object == NULL)
            return NULL;
        if ((uint32)object->generation != (uint32)mission_state.tracked[tracked_slot].generation || object->flags & 0x8000)
            return NULL;
        return object;
    }
    object = object_lookup(category);
    while (object != NULL)
    {
        if (object->identifier == identifier && object->kind != 0 && !(object->flags & 0x8000))
            return object;
        object = object->category_next;
    }
    return NULL;
}

uint32 game_distance_to_nearest_large_ship(const uint32 pos[3])
{
    FUNCTION_MARKER(0x800A138C, "GAME.OVL");
    GAME_OBJECT *object;
    static const uint32 categories[3] = {3, 1, 6};
    uint32 category_idx, distance, min_distance = 0x07FFFFFF;
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        object = object_lookup(categories[category_idx]);
        while (object != NULL)
        {
            if (object->flags & 0x10)
            {
                distance = vector_len_approx((sint32)(object->motion.coords[0] - pos[0]), (sint32)(object->motion.coords[1] - pos[1]), (sint32)(object->motion.coords[2] - pos[2]));
                gameplay_scratch = distance;
                if ((sint32)distance < (sint32)min_distance)
                    min_distance = distance;
            }
            object = object->category_next;
        }
    }
    return min_distance;
}

GAME_OBJECT *game_find_nearest_object(GAME_OBJECT *object, uint32 size_filter, uint32 category, uint32 excluded_flags)
{
    GAME_OBJECT *candidate, *nearest;
    sint32 min_distance, distance;
    FUNCTION_MARKER(0x800AE50C, "GAME.OVL");
    min_distance = 0x07FFFFFF;
    nearest = NULL;
    candidate = object_lookup(category);
    while (candidate != NULL)
    {
        if ((candidate->flags & 16) != 0 && size_filter == 0 || (candidate->flags & 16) == 0 && size_filter == 1)
        {
            distance = vector_len_approx((sint32)(candidate->motion.coords[0] - object->motion.coords[0]), (sint32)(candidate->motion.coords[1] - object->motion.coords[1]), (sint32)(object->motion.coords[2] - candidate->motion.coords[2]));
            target_geometry.distance = distance;
            if (distance < min_distance)
            {
                if ((candidate->flags & 0x8000) == 0 && (candidate->flags & excluded_flags) == 0)
                {
                    min_distance = distance;
                    nearest = candidate;
                }
            }
        }
        candidate = candidate->category_next;
    }
    return nearest;
}

uint32 game_count_objects_by_category(uint32 list_category, uint32 size_filter)
{
    GAME_OBJECT *object;
    uint32 count = 0;
    FUNCTION_MARKER(0x800AE6C8, "GAME.OVL");
    object = object_lookup(list_category);
    while (object != NULL)
    {
        if (size_filter == 3)
            ++count;
        else
        {
            if ((sint16)script_ships[object->identifier].size == (sint32)size_filter)
            {
                if ((object->flags & 0x8000) == 0)
                    ++count;
            }
        }
        object = object->category_next;
    }
    return count;
}

sint32 game_count_small_league_nonplayers(void)
{
    GAME_OBJECT *object;
    uint32 count = 0;
    FUNCTION_MARKER(0x800A2C4C, "GAME.OVL");
    object = object_lookup(1);
    while (object != NULL)
    {
        if ((object->flags & 16) == 0 && object->kind != 0x66)
            ++count;
        object = object->category_next;
    }
    return (sint32)(sint16)(uint16)count;
}
