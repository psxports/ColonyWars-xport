#include "game_functions.h"

COLLISION_STATE collision_state;
uint32 active_fragments;
uint32 frame_vsync_sample;

uint32 game_intersect_segment_with_face(uint32 face, uint32 start, uint32 end)
{
    VECTOR difference;
    uint32 axis, vertex, coordinate, hit[3], negative, denominator, next, first;
    sint32 start_side, end_side, numerator, quotient;
    FUNCTION_MARKER(0x80098140, "GAME.OVL");
    for (axis = 0; axis < 3; ++axis)
    {
        vertex = (uint32)r_s16(face + 0xC + axis * 2);
        coordinate = r_u32(start + axis * 4);
        if (axis == 0) difference.vx = (sint32)(coordinate - vertex);
        else if (axis == 1) difference.vy = (sint32)(coordinate - vertex);
        else difference.vz = (sint32)(coordinate - vertex);
    }
    start_side = vector_dot_s16_s32_native(face + 4, &difference) >> 12;
    if (start_side >= 0)
        return 0;
    for (axis = 0; axis < 3; ++axis)
    {
        vertex = (uint32)r_s16(face + 0xC + axis * 2);
        coordinate = r_u32(end + axis * 4);
        if (axis == 0) difference.vx = (sint32)(coordinate - vertex);
        else if (axis == 1) difference.vy = (sint32)(coordinate - vertex);
        else difference.vz = (sint32)(coordinate - vertex);
    }
    end_side = vector_dot_s16_s32_native(face + 4, &difference) >> 12;
    if (end_side <= 0)
        return 0;
    negative = 0 - (uint32)start_side;
    denominator = negative + (uint32)end_side;
    for (axis = 0; axis < 3; ++axis)
    {
        next = r_u32(end + axis * 4);
        first = r_u32(start + axis * 4);
        numerator = (sint32)((next - first) * negative);
        if (denominator == 0)
            trap(7);
        if ((sint32)denominator == -1 && numerator == (sint32)0x80000000)
            trap(0x5D);
        quotient = (sint32)((sint64)numerator / (sint32)denominator);
        hit[axis] = first + (uint32)quotient;
        if (axis == 0)
            collision_state.point.vx = (sint32)hit[axis];
        else if (axis == 1)
            collision_state.point.vy = (sint32)hit[axis];
        else
            collision_state.point.vz = (sint32)hit[axis];
    }
    vertex = (uint32)r_s16(face + 0xC);
    difference.vx = (sint32)(hit[0] - vertex);
    vertex = (uint32)r_s16(face + 0xE);
    difference.vy = (sint32)(hit[1] - vertex);
    vertex = (uint32)r_s16(face + 0x10);
    difference.vz = (sint32)(hit[2] - vertex);
    if (vector_dot_s16_s32_native(face + 0x1C, &difference) > 0)
        return 0;
    if (vector_dot_s16_s32_native(face + 0x24, &difference) > 0)
        return 0;
    for (axis = 0; axis < 3; ++axis)
    {
        vertex = (uint32)r_s16(face + 0x14 + axis * 2);
        coordinate = hit[axis];
        if (axis == 0) difference.vx = (sint32)(coordinate - vertex);
        else if (axis == 1) difference.vy = (sint32)(coordinate - vertex);
        else difference.vz = (sint32)(coordinate - vertex);
    }
    if (vector_dot_s16_s32_native(face + 0x2C, &difference) > 0)
        return 0;
    if (r_u32(face) == 0x44415143 && vector_dot_s16_s32_native(face + 0x34, &difference) > 0)
        return 0;
    for (axis = 0; axis < 3; ++axis)
    {
        coordinate = (uint32)r_s16(face + 4 + axis * 2);
        if (axis == 0)
            collision_state.normal.vx = (sint32)coordinate;
        else if (axis == 1)
            collision_state.normal.vy = (sint32)coordinate;
        else
            collision_state.normal.vz = (sint32)coordinate;
    }
    return 1;
}

void game_collide_object_groups(uint32 head, uint32 object, sint32 range, uint32 mode, uint32 same_group)
{
    uint32 other, flags, object_flags, x, y, z, model, radius, second_radius, scale, other_scale;
    uint32 first_position, second_position, kind, callback;
    DAMAGE_SOURCE damage_source;
    sint32 distance;
    FUNCTION_MARKER(0x800A1C48, "GAME.OVL");
    other = head;
    if (other == 0u)
        return;
    do
    {
        if (other == object)
            goto next_collision_object;
        flags = r_u32(other + 0x114u);
        if ((flags & 0x8000u) != 0u || (object < other && same_group != 0u))
            goto next_collision_object;
        if (r_u32(other) == 0u || r_u32(other + 0xA0u) == 0u)
            goto next_collision_object;
        object_flags = r_u32(object + 0x114u);
        first_position = other + 8u;
        second_position = object + 8u;
        if ((object_flags & 0x800u) == 0u && (flags & 0x800u) == 0u)
        {
            x = r_u32(object + 8u) - r_u32(other + 8u);
            if ((sint32)x < 0)
                x = 0u - x;
            if ((sint32)x > 10000)
                goto next_collision_object;
            y = r_u32(object + 12u) - r_u32(other + 12u);
            if ((sint32)y < 0)
                y = 0u - y;
            if ((sint32)y > 10000)
                goto next_collision_object;
            z = r_u32(object + 16u) - r_u32(other + 16u);
            if ((sint32)z < 0)
                z = 0u - z;
            if ((sint32)z > 10000)
                goto next_collision_object;
            distance = vector_length_approx((sint32)x, (sint32)y, (sint32)z);
            if (mode != 0u && distance < 10000)
                game_notify_object_contact(object, other);
            if (distance >= range)
                goto next_collision_object;
        }
        else if ((object_flags & 0x800u) != 0u && (flags & 0x800u) != 0u)
        {
            if ((object_flags & 0x40000u) != 0u || (flags & 0x40000u) != 0u)
                goto next_collision_object;
            if (((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16)) == 0x1000Bu)
            {
                game_resolve_special_mission_collision(object, other);
                goto next_collision_object;
            }
            scale = r_u32(object + 0x84u);
            other_scale = r_u32(other + 0x84u);
            model = r_u32(object + 0x74u);
            XASSERT(model < MODEL_CAPACITY);
            radius = model_table.records[model].radius;
            if ((sint32)scale > 0)
            {
                radius <<= (scale - 1u) & 31u;
            }
            else
            {
                if ((sint32)scale < 0)
                    scale = 0u - scale;
                radius = (uint32)((sint32)radius >> (scale & 31u));
            }
            model = r_u32(other + 0x74u);
            XASSERT(model < MODEL_CAPACITY);
            second_radius = model_table.records[model].radius;
            if ((sint32)other_scale > 0)
            {
                second_radius <<= (other_scale - 1u) & 31u;
            }
            else
            {
                if ((sint32)other_scale < 0)
                    other_scale = 0u - other_scale;
                second_radius = (uint32)((sint32)second_radius >> (other_scale & 31u));
            }
            radius += second_radius;
            x = r_u32(other + 8u);
            x -= r_u32(object + 8u);
            y = r_u32(other + 12u);
            y -= r_u32(object + 12u);
            z = r_u32(object + 16u);
            z = r_u32(other + 16u) - z;
            distance = vector_length_approx((sint32)x, (sint32)y, (sint32)z);
            if (distance >= (sint32)radius)
                goto next_collision_object;
            if ((r_u32(object + 0x114u) & 0x40u) != 0u || (r_u32(other + 0x114u) & 0x40u) != 0u)
                goto next_collision_object;
        }
        else if ((object_flags & 0x800u) != 0u)
        {
            if (game_check_swept_object_collision(object, other) == 0u || (r_u32(other + 0x114u) & 0x48u) != 0u)
                goto next_collision_object;
            second_position = first_position;
        }
        else
        {
            if (game_check_swept_object_collision(other, object) == 0u || (r_u32(object + 0x114u) & 0x48u) != 0u)
                goto next_collision_object;
            first_position = second_position;
        }
        kind = r_u32(other);
        damage_source = (DAMAGE_SOURCE)r_u32(other + 0x1E4u);
        callback = r_u32(object + 0x44u);
        game_dispatch_object_hit(callback, object, first_position, other + 0xFCu, other, 0u, kind, damage_source);
        if (mode != 0u)
        {
            kind = r_u32(object);
            damage_source = (DAMAGE_SOURCE)r_u32(other + 0x1E4u);
            callback = r_u32(other + 0x44u);
            game_dispatch_object_hit(callback, other, second_position, object + 0xFCu, object, 0u, kind, damage_source);
        }
next_collision_object:
        other = r_u32(other + 0x1DCu);
    } while (other != 0u);
}

void game_resolve_special_mission_collision(uint32 first, uint32 second)
{
    VECTOR point, segment;
    uint32 model, component, radius, x, y, z, scale, callback;
    FUNCTION_MARKER(0x800A1A28, "GAME.OVL");
    model = r_u32(first + 0x74u);
    component = (uint32)(sint32)r_s16(first + 0x120u);
    XASSERT(model < MODEL_CAPACITY);
    radius = model_table.records[model].radius;
    x = (uint32)((sint32)(component * radius) >> 12);
    model = r_u32(first + 0x74u);
    component = (uint32)(sint32)r_s16(first + 0x126u);
    XASSERT(model < MODEL_CAPACITY);
    radius = model_table.records[model].radius;
    y = (uint32)((sint32)(component * radius) >> 12);
    model = r_u32(first + 0x74u);
    component = (uint32)(sint32)r_s16(first + 0x12Cu);
    XASSERT(model < MODEL_CAPACITY);
    radius = model_table.records[model].radius;
    z = (uint32)((sint32)(component * radius) >> 12);
    scale = r_u32(first + 0x84u);
    if ((sint32)scale > 0)
    {
        x <<= scale & 31u;
        scale = r_u32(first + 0x84u);
        y <<= scale & 31u;
        scale = r_u32(first + 0x84u);
        z <<= scale & 31u;
    }
    else
    {
        if ((sint32)scale < 0)
            scale = 0u - scale;
        x = (uint32)((sint32)x >> (scale & 31u));
        scale = r_u32(first + 0x84u);
        if ((sint32)scale < 0)
            scale = 0u - scale;
        y = (uint32)((sint32)y >> (scale & 31u));
        scale = r_u32(first + 0x84u);
        if ((sint32)scale < 0)
            scale = 0u - scale;
        z = (uint32)((sint32)z >> (scale & 31u));
    }
    x += r_u32(first + 8u);
    y += r_u32(first + 12u);
    z += r_u32(first + 16u);
    point.vx = (sint32)x;
    point.vy = (sint32)y;
    point.vz = (sint32)z;
    segment.vx = (sint32)(x - (r_u32(first + 0xFCu) << 3));
    segment.vy = (sint32)(y - (r_u32(first + 0x100u) << 3));
    segment.vz = (sint32)(z - (r_u32(first + 0x104u) << 3));
    /* the original caller leaves these velocity reads unused */
    (void)r_u32(first + 0x14u);
    (void)r_u32(first + 0x18u);
    (void)r_u32(first + 0x1Cu);
    if (game_test_model_segment_native(second, &point, &segment, 0u) != 0)
    {
        callback = r_u32(first + 0x5Cu);
        psx_dispatch_guest_call(callback, 1u, first, 0u, 0u);
        w_u32(second + 0x40u, 0x800A19D4u);
        w_u32(second + 0x9Cu, 60u);
    }
}





void game_finish_special_mission_collision(uint32 object)
{
    uint32 remaining, callback;
    FUNCTION_MARKER(0x800A19D4, "GAME.OVL");
    remaining = r_u32(object + 0x9Cu) - 1u;
    w_u32(object + 0x9Cu, remaining);
    if ((sint32)remaining <= 0)
    {
        game_record_destroyed_object(object, 0u, 0u);
        callback = r_u32(object + 0x5Cu);
        psx_dispatch_guest_call(callback, 1u, object, 0u, 0u);
    }
}

static uint32 game_collision_dot(const sint16 *coefficients, const uint32 *vector)
{
    uint32 value;
    value = (uint32)(sint32)coefficients[0] * vector[0];
    value += (uint32)(sint32)coefficients[1] * vector[1];
    value += (uint32)(sint32)coefficients[2] * vector[2];
    return value;
}

static uint32 game_collision_bounds_contain(uint32 object, const COLLISION_BOX *bounds, const uint32 *point)
{
    uint32 extents[3], index, value, center;
    extents[0] = (uint32)(sint32)bounds->extent[0];
    extents[1] = (uint32)(sint32)bounds->extent[1];
    extents[2] = (uint32)(sint32)bounds->extent[2];
    if (r_s32(object + 0x84u) < 4)
    {
        extents[0] <<= 1;
        extents[1] <<= 1;
        extents[2] <<= 1;
    }
    for (index = 0u; index < 3u; ++index)
    {
        center = (uint32)(sint32)bounds->center[index];
        value = point[index] - center;
        if ((sint32)value < 0)
            value = 0u - value;
        if ((sint32)extents[index] < (sint32)value)
            return 0u;
    }
    return 1u;
}

sint32 game_test_model_segment_native(uint32 object, const VECTOR *point, VECTOR *segment, EFFECT *effect)
{
    const COLLISION_FACE *face;
    const COLLISION_LEAF *child;
    const COLLISION_GROUP *group;
    const MODEL_COLLISION *descriptor;
    VECTOR box_point;
    sint16 column[3];
    uint32 start[3], end[3], local_start[3], local_end[3], difference[3], relative[3], intersection[3];
    uint32 model, radius, scale, shift, index, axis, value, extent, center;
    uint32 group_count, group_index, child_count, child_index, face_index;
    uint32 player, source, px, py, pz, x, y, z, negative_distance, denominator, numerator, edge, normal;
    sint32 start_distance, end_distance, distance;
    FUNCTION_MARKER(0x80098604, "GAME.OVL");
    value = (uint32)point->vx;
    if (value == (uint32)segment->vx && point->vy == segment->vy && point->vz == segment->vz)
    {
        x = (uint32)(r_s32(object + 0x14u) >> 5);
        segment->vx = (sint32)(value + x);
        y = (uint32)(r_s32(object + 0x18u) >> 5);
        segment->vy = (sint32)((uint32)point->vy + y);
        z = (uint32)(r_s32(object + 0x1Cu) >> 5);
        segment->vz = (sint32)((uint32)point->vz + z);
    }
    model = r_u32(object + 0x74u);
    XASSERT(model < MODEL_CAPACITY);
    descriptor = model_table.records[model].collision;
    if (descriptor == NULL)
        return 0;
    start[0] = (uint32)point->vx - r_u32(object + 8u);
    radius = descriptor->radius;
    start[1] = (uint32)point->vy - r_u32(object + 12u);
    start[2] = (uint32)point->vz - r_u32(object + 16u);
    end[0] = (uint32)segment->vx - r_u32(object + 8u);
    end[1] = (uint32)segment->vy - r_u32(object + 12u);
    end[2] = (uint32)segment->vz - r_u32(object + 16u);
    scale = r_u32(object + 0x84u);
    shift = ((sint32)scale < 0 ? 0u - scale : scale) & 31u;
    if ((sint32)scale > 0)
    {
        for (index = 0u; index < 3u; ++index)
        {
            start[index] = (uint32)((sint32)start[index] >> shift);
            end[index] = (uint32)((sint32)end[index] >> shift);
        }
    }
    else if ((sint32)scale < 0)
    {
        for (index = 0u; index < 3u; ++index)
        {
            start[index] <<= shift;
            end[index] <<= shift;
        }
    }
    for (index = 0u; index < 6u; ++index)
    {
        value = index < 3u ? start[index] : end[index - 3u];
        if ((sint32)value < 0)
            value = 0u - value;
        if ((sint32)radius < (sint32)value)
            return 0;
    }
    if ((r_u32(object + 0x114u) & 4u) != 0u)
    {
        box_point.vx = (sint32)start[0];
        box_point.vy = (sint32)start[1];
        box_point.vz = (sint32)start[2];
        return (sint32)game_test_object_collision_box_native(object, &box_point);
    }
    if (effect)
        effect->collision_checked = (uint16)(1u);
    for (axis = 0u; axis < 3u; ++axis)
    {
        column[0] = r_s16(object + 0x11Cu + axis * 2u);
        column[1] = r_s16(object + 0x11Cu + axis * 2u + 6u);
        column[2] = r_s16(object + 0x11Cu + axis * 2u + 12u);
        value = game_collision_dot(column, start);
        local_start[axis] = (uint32)((sint32)value >> 12);
    }
    for (axis = 0u; axis < 3u; ++axis)
    {
        center = (uint32)(sint32)descriptor->box.center[axis];
        extent = (uint32)(sint32)descriptor->box.extent[axis];
        value = local_start[axis] - center;
        if ((sint32)value < 0)
            value = 0u - value;
        if ((sint32)extent < (sint32)value)
            return 0;
    }
    column[0] = r_s16(object + 0x11Cu);
    column[1] = r_s16(object + 0x11Cu + 6u);
    column[2] = r_s16(object + 0x11Cu + 12u);
    value = game_collision_dot(column, end);
    group_count = descriptor->group_count;
    local_end[0] = (uint32)((sint32)value >> 12);
    for (axis = 1u; axis < 3u; ++axis)
    {
        column[0] = r_s16(object + 0x11Cu + axis * 2u);
        column[1] = r_s16(object + 0x11Cu + axis * 2u + 6u);
        column[2] = r_s16(object + 0x11Cu + axis * 2u + 12u);
        value = game_collision_dot(column, end);
        local_end[axis] = (uint32)((sint32)value >> 12);
    }
    if ((sint32)group_count <= 0)
        return 0;
    group = descriptor->groups;
    group_index = 0u;
    do
    {
        if (!game_collision_bounds_contain(object, &group->box, local_start))
            goto next_model_group;
        if (effect)
            effect->collision_checked = (uint16)(1u);
        child_count = group->leaf_count;
        child = group->leaves;
        if ((sint32)child_count <= 0)
            goto next_model_group;
        child_index = 0u;
        do
        {
            if (!game_collision_bounds_contain(object, &child->box, local_start))
                goto next_model_child;
            if (r_u8(object + 0x275u) == 0u)
            {
                source = effect ? effect->owner : 0u;
                player = r_u32(0x80040FDCu);
                if (source != player)
                    goto accept_model_bounds;
            }
            player = r_u32(0x80040FDCu);
            px = (uint32)point->vx;
            py = (uint32)point->vy;
            x = r_u32(player + 8u);
            y = r_u32(player + 12u);
            z = r_u32(player + 16u);
            pz = (uint32)point->vz;
            distance = vector_length_approx((sint32)(px - x), (sint32)(py - y), (sint32)(pz - z));
            if (distance > 100000)
            {
                source = effect ? effect->owner : 0u;
                player = r_u32(0x80040FDCu);
                if (source != player)
                    goto accept_model_bounds;
            }
            if ((sint32)child->face_count <= 0)
                goto next_model_child;
            for (axis = 0u; axis < 3u; ++axis)
            {
                difference[axis] = local_end[axis] - local_start[axis];
            }
            face_index = 0u;
            do
            {
                index = child->face_indices[face_index];
                face = &descriptor->faces[index];
                for (axis = 0u; axis < 3u; ++axis)
                {
                    relative[axis] = local_start[axis] - (uint32)(sint32)face->anchor[0][axis];
                }
                value = game_collision_dot(face->normal, relative);
                start_distance = (sint32)value >> 12;
                if (start_distance >= 0)
                    goto next_model_face;
                for (axis = 0u; axis < 3u; ++axis)
                {
                    relative[axis] = local_end[axis] - (uint32)(sint32)face->anchor[0][axis];
                }
                value = game_collision_dot(face->normal, relative);
                end_distance = (sint32)value >> 12;
                if (end_distance <= 0)
                    goto next_model_face;
                negative_distance = 0u - (uint32)start_distance;
                denominator = negative_distance + (uint32)end_distance;
                for (axis = 0u; axis < 3u; ++axis)
                {
                    numerator = difference[axis] * negative_distance;
                    intersection[axis] = local_start[axis] + divide_signed_words(numerator, denominator);
                }
                collision_state.point.vx = (sint32)intersection[0];
                collision_state.point.vy = (sint32)intersection[1];
                collision_state.point.vz = (sint32)intersection[2];
                for (axis = 0u; axis < 3u; ++axis)
                {
                    relative[axis] = intersection[axis] - (uint32)(sint32)face->anchor[0][axis];
                }
                for (edge = 0u; edge < 2u; ++edge)
                {
                    value = game_collision_dot(face->edge_normal[edge], relative);
                    if ((sint32)value > 0)
                        goto next_model_face;
                }
                for (axis = 0u; axis < 3u; ++axis)
                {
                    relative[axis] = intersection[axis] - (uint32)(sint32)face->anchor[1][axis];
                }
                value = game_collision_dot(face->edge_normal[2], relative);
                if ((sint32)value > 0)
                    goto next_model_face;
                if (face->kind == 0x44415143u)
                {
                    value = game_collision_dot(face->edge_normal[3], relative);
                    if ((sint32)value > 0)
                        goto next_model_face;
                }
                normal = (uint32)(sint32)face->normal[0];
                collision_state.normal.vx = (sint32)normal;
                normal = (uint32)(sint32)face->normal[1];
                collision_state.normal.vy = (sint32)normal;
                normal = (uint32)(sint32)face->normal[2];
                collision_state.normal.vz = (sint32)normal;
                return 1;
next_model_face:
                value = child->face_count;
                ++face_index;
            } while ((sint32)face_index < (sint32)value);
            goto next_model_child;
accept_model_bounds:
            collision_state.point.vx = (sint32)local_start[0];
            collision_state.point.vy = (sint32)local_start[1];
            collision_state.point.vz = (sint32)local_start[2];
            return 1;
next_model_child:
            ++child_index;
            ++child;
        } while ((sint32)child_index < (sint32)child_count);
next_model_group:
        ++group;
        ++group_index;
    } while ((sint32)group_index < (sint32)group_count);
    return 0;
}

void game_collide_effects_with_object(EFFECT *effect, uint32 object)
{
    VECTOR point, segment;
    uint32 flags, source, player, kind, object_x, object_y, object_z, limit, effect_flags, type, excluded;
    EFFECT *link;
    uint32 x, y, z, dx, dy, dz, vx, vy, vz, radius, low, high, distance, check_x, check_y, check_z;
    FUNCTION_MARKER(0x800CE104, "GAME.OVL");
    if (effect == NULL)
        return;
    flags = r_u32(object + 0x114u);
    source = effect->owner;
    if ((flags & 0x8000u) != 0u)
        return;
    player = r_u32(0x80040FDCu);
    (void)checked_signed_subtract(source, player, 0x800CE164u);
    kind = r_u32(object);
    object_x = r_u32(object + 8u);
    object_y = r_u32(object + 12u);
    object_z = r_u32(object + 16u);
    limit = collision_state.max_model_extent;
    do
    {
        link = effect->linked_shot;
        if (kind == 0u)
            return;
        effect_flags = (uint16)effect->flags;
        if (link != NULL && (uint16)link->collision_checked == 0u)
            goto next_object_effect;
        type = (uint16)effect->category;
        excluded = (uint16)effect->excluded_kind;
        excluded = checked_signed_subtract(excluded, kind, 0x800CE1C8u);
        if ((effect_flags & 1u) == 0u || excluded == 0u || type == 0u)
            goto next_object_effect;
        x = (uint32)effect->position.vx;
        y = (uint32)effect->position.vy;
        z = (uint32)effect->position.vz;
        dx = checked_signed_subtract(x, object_x, 0x800CE1E8u);
        dy = checked_signed_subtract(y, object_y, 0x800CE1ECu);
        dz = checked_signed_subtract(z, object_z, 0x800CE1F0u);
        if ((sint32)dx <= 0)
            dx = checked_signed_subtract(0u, dx, 0x800CE1FCu);
        if ((sint32)dy <= 0)
            dy = checked_signed_subtract(0u, dy, 0x800CE208u);
        if ((sint32)dz <= 0)
            dz = checked_signed_subtract(0u, dz, 0x800CE214u);
        if ((r_u32(object + 0x114u) & 0x800u) == 0u)
        {
            radius = (uint16)effect->radius;
            if (dx > radius || dy > radius || dz > radius)
                goto next_object_effect;
            effect->collision_checked = (uint16)(1u);
            low = dx < dz ? dx : dz;
            high = dx < dz ? dz : dx;
            distance = (low * 5u + (high << 4)) >> 4;
            low = distance < dy ? distance : dy;
            high = distance < dy ? dy : distance;
            distance = (low * 5u + (high << 4)) >> 4;
            if (distance <= radius)
                game_resolve_sphere_effect_hit(object, effect);
        }
        else
        {
            if ((uint16)effect->category == 0xD5u)
                goto next_object_effect;
            check_x = checked_signed_subtract(dx, limit, 0x800CE30Cu);
            check_y = checked_signed_subtract(dy, limit, 0x800CE314u);
            if ((sint32)check_x > 0)
                goto next_object_effect;
            check_z = checked_signed_subtract(dz, limit, 0x800CE31Cu);
            if ((sint32)check_y > 0 || (sint32)check_z > 0)
                goto next_object_effect;
            point.vx = (sint32)x;
            point.vy = (sint32)y;
            point.vz = (sint32)z;
            vx = (uint32)effect->velocity.vx;
            vy = (uint32)effect->velocity.vy;
            vz = (uint32)effect->velocity.vz;
            vx = checked_signed_subtract(x, vx, 0x800CE350u);
            vy = checked_signed_subtract(y, vy, 0x800CE354u);
            vz = checked_signed_subtract(z, vz, 0x800CE358u);
            segment.vx = (sint32)vx;
            segment.vy = (sint32)vy;
            segment.vz = (sint32)vz;
            if (game_test_model_segment_native(object,
                &point,
                &segment, effect) != 0)
                game_resolve_model_effect_hit(object, effect);
        }
next_object_effect:
        effect = effect->next;
    } while (effect != NULL);
}

static void game_store_effect_hit_metadata(uint32 object, EFFECT *effect, uint32 owner)
{
    uint32 value;
    w_u32(object + 0x1B0u, owner);
    value = (uint16)effect->owner_id;
    w_u16(object + 0x1B4u, (uint16)value);
    value = effect->owner;
    w_u32(object + 0x1A8u, value);
    value = (uint16)effect->owner_id;
    w_u16(object + 0x1ACu, (uint16)value);
    value = (uint32)effect->velocity.vx;
    w_u16(object + 0x1BCu, (uint16)value);
    value = (uint32)effect->velocity.vy;
    w_u16(object + 0x1BEu, (uint16)value);
    value = (uint32)effect->velocity.vz;
    w_u16(object + 0x1C0u, (uint16)value);
}

static void game_notify_effect_hit(uint32 object, EFFECT *effect)
{
    uint32 kind, callback;
    DAMAGE_SOURCE damage_source;
    kind = (uint32)(sint32)(sint16)effect->category;
    damage_source = effect->damage_source;
    callback = r_u32(object + 0x44u);
    game_dispatch_object_hit(callback, object, 0u, 0u, 0u, effect, kind, damage_source);
    game_mark_effect_for_removal(effect);
}

void game_resolve_sphere_effect_hit(uint32 object, EFFECT *effect)
{
    uint32 owner;
    FUNCTION_MARKER(0x800B22CC, "GAME.OVL");
    owner = effect->owner;
    game_store_effect_hit_metadata(object, effect, owner);
    game_apply_effect_impulse(object, effect, 12u);
    game_notify_effect_hit(object, effect);
}

void game_resolve_model_effect_hit(uint32 object, EFFECT *effect)
{
    uint32 scale, value, component, owner;
    FUNCTION_MARKER(0x800B2390, "GAME.OVL");
    ApplyMatrixLV((MATRIX *)psx_addr(object + 0x11Cu, 20u),
        &collision_state.point, &collision_state.point);
    scale = r_u32(object + 0x84u);
    if ((sint32)scale >= 0)
    {
        value = (uint32)collision_state.point.vx;
        effect->position.vx = (sint32)(value << (scale & 31u));
        value = (uint32)collision_state.point.vy;
        scale = r_u32(object + 0x84u);
        effect->position.vy = (sint32)(value << (scale & 31u));
        value = (uint32)collision_state.point.vz;
        scale = r_u32(object + 0x84u);
        value <<= scale & 31u;
    }
    else
    {
        value = (uint32)collision_state.point.vx;
        scale = (0u - scale) & 31u;
        effect->position.vx = (sint32)((uint32)((sint32)value >> scale));
        value = (uint32)collision_state.point.vy;
        effect->position.vy = (sint32)((uint32)((sint32)value >> scale));
        value = (uint32)collision_state.point.vz;
        value = (uint32)((sint32)value >> scale);
    }
    effect->position.vz = (sint32)(value);
    value = (uint32)effect->position.vx;
    component = r_u32(object + 8u);
    effect->position.vx = (sint32)(value + component);
    value = (uint32)effect->position.vy;
    component = r_u32(object + 12u);
    effect->position.vy = (sint32)(value + component);
    value = (uint32)effect->position.vz;
    component = r_u32(object + 16u);
    owner = effect->owner;
    effect->position.vz = (sint32)(value + component);
    game_store_effect_hit_metadata(object, effect, owner);
    game_notify_effect_hit(object, effect);
}

void game_apply_effect_impulse(uint32 object, EFFECT *effect, uint32 strength)
{
    VECTOR relative_velocity, relative_position, forward, radial, side, up;
    uint32 value, component, player, alignment, product, roll;
    FUNCTION_MARKER(0x800A728C, "GAME.OVL");
    value = r_u32(object + 0x14u);
    component = (uint32)effect->velocity.vx;
    relative_velocity.vx = (sint32)(component - (uint32)((sint32)value >> 8));
    value = r_u32(object + 0x18u);
    component = (uint32)effect->velocity.vy;
    relative_velocity.vy = (sint32)(component - (uint32)((sint32)value >> 8));
    value = r_u32(object + 0x1Cu);
    component = (uint32)effect->velocity.vz;
    relative_velocity.vz = (sint32)(component - (uint32)((sint32)value >> 8));
    if ((r_u32(object + 0x114u) & 0x240000u) != 0u)
        return;
    player = r_u32(0x80040FDCu);
    if (object == player)
    {
        value = r_u32(object + 0x234u);
        strength = 0u - strength;
        strength = (uint32)((sint32)strength >> ((sint32)value > 0 ? 4 : 2));
    }
    else if (r_s32(object + 0x234u) > 0)
    {
        strength = (uint32)((sint32)strength >> 2);
    }
    value = (uint32)effect->position.vx;
    relative_position.vx = (sint32)(value - r_u32(object + 8u));
    value = (uint32)effect->position.vy;
    relative_position.vy = (sint32)(value - r_u32(object + 12u));
    value = (uint32)effect->position.vz;
    relative_position.vz = (sint32)(value - r_u32(object + 16u));
    vector_normalize(&relative_velocity, &forward);
    vector_normalize(&relative_position, &radial);
    OuterProduct12(&forward, &radial, &side);
    vector_normalize(&side, &side);
    OuterProduct12(&forward, &side, &up);
    vector_normalize(&up, &up);
    if (object == r_u32(0x80040FDCu))
    {
        w_u16(object + 0x13Cu, (uint16)side.vx);
        w_u16(object + 0x13Eu, (uint16)side.vy);
        w_u16(object + 0x140u, (uint16)side.vz);
        w_u16(object + 0x142u, (uint16)up.vx);
        w_u16(object + 0x144u, (uint16)up.vy);
        w_u16(object + 0x146u, (uint16)up.vz);
        w_u16(object + 0x148u, (uint16)forward.vx);
        w_u16(object + 0x14Au, (uint16)forward.vy);
    }
    else
    {
        w_u16(object + 0x13Cu, (uint16)side.vx);
        w_u16(object + 0x142u, (uint16)side.vy);
        w_u16(object + 0x148u, (uint16)side.vz);
        w_u16(object + 0x13Eu, (uint16)up.vx);
        w_u16(object + 0x144u, (uint16)up.vy);
        w_u16(object + 0x14Au, (uint16)up.vz);
        w_u16(object + 0x140u, (uint16)forward.vx);
        w_u16(object + 0x146u, (uint16)forward.vy);
    }
    w_u16(object + 0x14Cu, (uint16)forward.vz);
    product = (uint32)radial.vx * (uint32)forward.vx;
    alignment = (uint32)((sint32)product >> 12);
    product = (uint32)radial.vy * (uint32)forward.vy;
    alignment += (uint32)((sint32)product >> 12);
    product = (uint32)radial.vz * (uint32)forward.vz;
    alignment += (uint32)((sint32)product >> 12);
    if ((sint32)alignment < 0)
        alignment = 0u - alignment;
    product = (uint32)relative_velocity.vx * alignment;
    value = r_u32(object + 0x14u);
    w_u32(object + 0x14u, value + (uint32)((sint32)product >> 8));
    product = (uint32)relative_velocity.vy * alignment;
    roll = (4096u - alignment) * ((0u - strength) << 8);
    value = r_u32(object + 0x18u);
    w_u32(object + 0x18u, value + (uint32)((sint32)product >> 8));
    product = (uint32)relative_velocity.vz * alignment;
    w_u32(object + 0x15Cu, (uint32)((sint32)roll >> 9));
    value = r_u32(object + 0x1Cu);
    w_u32(object + 0x1Cu, value + (uint32)((sint32)product >> 8));
}

void game_collide_effect_chains(EFFECT *effect, EFFECT *other)
{
    uint32 enabled, x, y, z, radius, type, other_enabled, other_type, dx, dy, dz, low, high, distance;
    FUNCTION_MARKER(0x800CD428, "GAME.OVL");
    enabled = (uint16)effect->visible;
    if (other == NULL || enabled == 0u)
        return;
    x = (uint32)effect->position.vx;
    y = (uint32)effect->position.vy;
    z = (uint32)effect->position.vz;
    radius = (uint16)effect->radius;
    type = (uint16)effect->category;
    other_enabled = (uint16)other->visible;
    if (type == 0u)
        return;
    do
    {
        other_type = (uint16)other->category;
        if (other_enabled == 0u || other_type == 0u)
            goto next_effect_pair;
        dx = (uint32)other->position.vx;
        dy = (uint32)other->position.vy;
        dz = (uint32)other->position.vz;
        dx = checked_signed_subtract(dx, x, 0x800CD4B0u);
        dy = checked_signed_subtract(dy, y, 0x800CD4B4u);
        dz = checked_signed_subtract(dz, z, 0x800CD4B8u);
        if ((sint32)dx <= 0)
            dx = checked_signed_subtract(0u, dx, 0x800CD4C4u);
        if (dx > radius)
            goto next_effect_pair;
        if ((sint32)dy <= 0)
            dy = checked_signed_subtract(0u, dy, 0x800CD4DCu);
        if (dy > radius)
            goto next_effect_pair;
        if ((sint32)dz <= 0)
            dz = checked_signed_subtract(0u, dz, 0x800CD4F4u);
        if (dz > radius)
            goto next_effect_pair;
        low = dx < dz ? dx : dz;
        high = dx < dz ? dz : dx;
        distance = (low * 5u + (high << 4)) >> 4;
        low = distance < dy ? distance : dy;
        high = distance < dy ? dy : distance;
        distance = (low * 5u + (high << 4)) >> 4;
        if (distance <= radius)
        {
            if (effect->contact)
                effect->contact(effect, other);
            else
                object_noop_second();
            game_mark_effect_for_removal(other);
        }
next_effect_pair:
        other = other->next_of_type;
        if (other != NULL)
            other_enabled = (uint16)other->visible;
    } while (other != NULL);
}
