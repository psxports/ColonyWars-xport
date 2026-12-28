#include "game_functions.h"

static void col_resolve_mission_impact(GAME_OBJECT *moving, GAME_OBJECT *obstacle);
static void col_finish_delayed_destruction(GAME_OBJECT *object);
static sint32 col_test_model_seg(GAME_OBJECT *object, const VECTOR *point, VECTOR *sweep_end, EFFECT *effect);
static void col_resolve_sphere_hit(GAME_OBJECT *object, EFFECT *effect);
static void col_resolve_model_hit(GAME_OBJECT *object, EFFECT *effect);
static void col_apply_effect_impulse(GAME_OBJECT *object, EFFECT *effect, uint32 strength);
static uint32 col_test_fragment_box(GAME_OBJECT *object, VECTOR *relative_pos);

static void col_notify_contact(GAME_OBJECT *object0, GAME_OBJECT *object1);

COLLISION_STATE col_state;

void col_check_grp(GAME_OBJECT *head, GAME_OBJECT *object, sint32 range, uint32 mutual, uint32 same_grp)
{
    OBJECT_HIT callback;
    GAME_OBJECT *other;
    uint32 other_flags, object_flags, x, y, z, model_idx, radius, other_radius, scale, other_scale;
    VECTOR *hit_pos, *other_hit_pos;
    DAMAGE_SOURCE damage_src;
    sint32 distance;
    FUNCTION_MARKER(0x800A1C48, "GAME.OVL");
    other = head;
    if (other == NULL)
        return;
    do
    {
        if (other == object)
            goto next_candidate;
        other_flags = other->flags;
        if ((other_flags & 0x8000) != 0 || object < other && same_grp != 0)
            goto next_candidate;
        if (other->kind == 0 || other->col_mode == 0)
            goto next_candidate;
        object_flags = object->flags;
        hit_pos = &other->motion.pos;
        other_hit_pos = &object->motion.pos;
        if ((object_flags & 0x800) == 0 && (other_flags & 0x800) == 0)
        {
            x = object->motion.coords[0] - other->motion.coords[0];
            if ((sint32)x < 0)
                x = 0 - x;
            if ((sint32)x > 10000)
                goto next_candidate;
            y = object->motion.coords[1] - other->motion.coords[1];
            if ((sint32)y < 0)
                y = 0 - y;
            if ((sint32)y > 10000)
                goto next_candidate;
            z = object->motion.coords[2] - other->motion.coords[2];
            if ((sint32)z < 0)
                z = 0 - z;
            if ((sint32)z > 10000)
                goto next_candidate;
            distance = vector_len_approx((sint32)x, (sint32)y, (sint32)z);
            if (mutual != 0 && distance < 10000)
                col_notify_contact(object, other);
            if (distance >= range)
                goto next_candidate;
        }
        else if ((object_flags & 0x800) != 0 && (other_flags & 0x800) != 0)
        {
            if ((object_flags & 0x40000) != 0 || (other_flags & 0x40000) != 0)
                goto next_candidate;
            if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) == 0x1000B)
            {
                col_resolve_mission_impact(object, other);
                goto next_candidate;
            }
            scale = object->render.scale_shift;
            other_scale = other->render.scale_shift;
            model_idx = object->model_idx;
            XASSERT(model_idx < MODEL_CAPACITY);
            radius = model_table.recs[model_idx].radius;
            if ((sint32)scale > 0)
            {
                radius <<= scale - 1 & 31;
            }
            else
            {
                if ((sint32)scale < 0)
                    scale = 0 - scale;
                radius = (sint32)radius >> (scale & 31);
            }
            model_idx = other->model_idx;
            XASSERT(model_idx < MODEL_CAPACITY);
            other_radius = model_table.recs[model_idx].radius;
            if ((sint32)other_scale > 0)
            {
                other_radius <<= other_scale - 1 & 31;
            }
            else
            {
                if ((sint32)other_scale < 0)
                    other_scale = 0 - other_scale;
                other_radius = (sint32)other_radius >> (other_scale & 31);
            }
            radius += other_radius;
            x = other->motion.coords[0];
            x -= object->motion.coords[0];
            y = other->motion.coords[1];
            y -= object->motion.coords[1];
            z = object->motion.coords[2];
            z = other->motion.coords[2] - z;
            if (vector_len_approx((sint32)x, (sint32)y, (sint32)z) >= (sint32)radius)
                goto next_candidate;
            if ((object->flags & 0x40) != 0 || (other->flags & 0x40) != 0)
                goto next_candidate;
        }
        else if ((object_flags & 0x800) != 0)
        {
            if (col_check_sweep(object, other) == 0 || (other->flags & 0x48) != 0)
                goto next_candidate;
            other_hit_pos = hit_pos;
        }
        else
        {
            if (col_check_sweep(other, object) == 0 || (object->flags & 0x48) != 0)
                goto next_candidate;
            hit_pos = other_hit_pos;
        }
        damage_src = other->damage_src;
        callback = object->on_hit;
        object_dispatch_hit(callback, object, hit_pos, &other->motion.acceleration, other, 0, other->kind, damage_src);
        if (mutual != 0)
        {
            damage_src = other->damage_src;
            callback = other->on_hit;
            object_dispatch_hit(callback, other, other_hit_pos, &object->motion.acceleration, object, 0, object->kind, damage_src);
        }
    next_candidate:
        other = other->category_next;
    } while (other != NULL);
}

static void col_resolve_mission_impact(GAME_OBJECT *moving, GAME_OBJECT *obstacle)
{
    VECTOR point, sweep_end;
    uint32 model_idx, forward_component, x, y, z, scale;
    FUNCTION_MARKER(0x800A1A28, "GAME.OVL");
    model_idx = moving->model_idx;
    forward_component = moving->rot.m[0][2];
    XASSERT(model_idx < MODEL_CAPACITY);
    x = (sint32)(forward_component * model_table.recs[model_idx].radius) >> 12;
    model_idx = moving->model_idx;
    forward_component = moving->rot.m[1][2];
    XASSERT(model_idx < MODEL_CAPACITY);
    y = (sint32)(forward_component * model_table.recs[model_idx].radius) >> 12;
    model_idx = moving->model_idx;
    forward_component = moving->rot.m[2][2];
    XASSERT(model_idx < MODEL_CAPACITY);
    z = (sint32)(forward_component * model_table.recs[model_idx].radius) >> 12;
    scale = moving->render.scale_shift;
    if ((sint32)scale > 0)
    {
        x <<= scale & 31;
        y <<= moving->render.scale_shift & 31;
        z <<= moving->render.scale_shift & 31;
    }
    else
    {
        if ((sint32)scale < 0)
            scale = 0 - scale;
        x = (sint32)x >> (scale & 31);
        scale = moving->render.scale_shift;
        if ((sint32)scale < 0)
            scale = 0 - scale;
        y = (sint32)y >> (scale & 31);
        scale = moving->render.scale_shift;
        if ((sint32)scale < 0)
            scale = 0 - scale;
        z = (sint32)z >> (scale & 31);
    }
    x += moving->motion.coords[0];
    y += moving->motion.coords[1];
    z += moving->motion.coords[2];
    point.vx = x;
    point.vy = y;
    point.vz = z;
    sweep_end.vx = x - ((uint32)moving->motion.acceleration.vx << 3);
    sweep_end.vy = y - ((uint32)moving->motion.acceleration.vy << 3);
    sweep_end.vz = z - ((uint32)moving->motion.acceleration.vz << 3);
    /* the original caller leaves these velocity reads unused */
    (void)moving->motion.vel.x;
    (void)moving->motion.vel.y;
    (void)moving->motion.vel.z;
    if (col_test_model_seg(obstacle, &point, &sweep_end, 0) != 0)
    {
        object_invoke(moving->on_death, moving);
        obstacle->update = (OBJECT_CALLBACK){col_finish_delayed_destruction, NULL, NULL};
        obstacle->action_timer = 60;
    }
}

static void col_finish_delayed_destruction(GAME_OBJECT *object)
{
    uint32 remaining;
    FUNCTION_MARKER(0x800A19D4, "GAME.OVL");
    remaining = object->action_timer - 1;
    object->action_timer = remaining;
    if ((sint32)remaining <= 0)
    {
        stats_log_destruction(object, 0, 0);
        object_invoke(object->on_death, object);
    }
}

static uint32 col_dot(const sint16 *coefficients, const uint32 *vector)
{
    uint32 dot;
    dot = coefficients[0] * vector[0];
    dot += coefficients[1] * vector[1];
    dot += coefficients[2] * vector[2];
    return dot;
}

static uint32 col_scaled_bounds_contain(GAME_OBJECT *object, const COLLISION_BOX *bounds, const uint32 *point)
{
    uint32 extents[3], axis, center_delta;
    extents[0] = bounds->extent.x;
    extents[1] = bounds->extent.y;
    extents[2] = bounds->extent.z;
    if ((sint32)object->render.scale_shift < 4)
    {
        extents[0] <<= 1;
        extents[1] <<= 1;
        extents[2] <<= 1;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        center_delta = point[axis] - bounds->center.coords[axis];
        if ((sint32)center_delta < 0)
            center_delta = 0 - center_delta;
        if ((sint32)extents[axis] < (sint32)center_delta)
            return 0;
    }
    return 1;
}

static sint32 col_test_model_seg(GAME_OBJECT *object, const VECTOR *point, VECTOR *sweep_end, EFFECT *effect)
{
    const COLLISION_FACE *face;
    const COLLISION_LEAF *leaf;
    const COLLISION_GROUP *grp;
    const MODEL_COLLISION *desc;
    VECTOR box_point;
    sint16 column[3];
    uint32 start[3], end[3], local_start[3], local_end[3], difference[3], relative[3], intersection[3];
    uint32 model_idx, radius, shift, coord_idx, face_idx, axis, abs_coord, dot, center_delta, leaf_faces, extent;
    uint32 grp_count, grp_idx, leaf_count, leaf_idx, face_slot;
    GAME_OBJECT *player, *effect_owner;
    uint32 start_depth, numerator, edge;
    sint32 start_distance, end_distance;
    FUNCTION_MARKER(0x80098604, "GAME.OVL");
    if ((uint32)point->vx == (uint32)sweep_end->vx && point->vy == sweep_end->vy && point->vz == sweep_end->vz)
    {
        sweep_end->vx = (uint32)point->vx + (object->motion.vel.x >> 5);
        sweep_end->vy = (uint32)point->vy + ((uint32)(object->motion.vel.y >> 5));
        sweep_end->vz = (uint32)point->vz + ((uint32)(object->motion.vel.z >> 5));
    }
    model_idx = object->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    desc = model_table.recs[model_idx].col;
    if (desc == NULL)
        return 0;
    start[0] = point->vx - object->motion.coords[0];
    radius = desc->radius;
    start[1] = point->vy - object->motion.coords[1];
    start[2] = point->vz - object->motion.coords[2];
    end[0] = sweep_end->vx - object->motion.coords[0];
    end[1] = sweep_end->vy - object->motion.coords[1];
    end[2] = sweep_end->vz - object->motion.coords[2];
    shift = ((sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift) & 31;
    if ((sint32)object->render.scale_shift > 0)
    {
        start[0] = (sint32)start[0] >> shift;
        end[0] = (sint32)end[0] >> shift;
        start[1] = (sint32)start[1] >> shift;
        end[1] = (sint32)end[1] >> shift;
        start[2] = (sint32)start[2] >> shift;
        end[2] = (sint32)end[2] >> shift;
    }
    else if ((sint32)object->render.scale_shift < 0)
    {
        for (coord_idx = 0; coord_idx < 3; ++coord_idx)
        {
            start[coord_idx] <<= shift;
            end[coord_idx] <<= shift;
        }
    }
    for (coord_idx = 0; coord_idx < 6; ++coord_idx)
    {
        abs_coord = coord_idx < 3 ? start[coord_idx] : end[coord_idx - 3];
        if ((sint32)abs_coord < 0)
            abs_coord = 0 - abs_coord;
        if ((sint32)radius < (sint32)abs_coord)
            return 0;
    }
    if ((object->flags & 4) != 0)
    {
        box_point.vx = start[0];
        box_point.vy = start[1];
        box_point.vz = start[2];
        return (sint32)col_test_fragment_box(object, &box_point);
    }
    if (effect)
        effect->col_checked = (uint16)1;
    for (axis = 0; axis < 3; ++axis)
    {
        column[0] = object->rot.m[0][axis];
        column[1] = object->rot.m[1][axis];
        column[2] = object->rot.m[2][axis];
        dot = col_dot(column, start);
        local_start[axis] = (sint32)dot >> 12;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        extent = desc->box.extent.coords[axis];
        center_delta = local_start[axis] - desc->box.center.coords[axis];
        if ((sint32)center_delta < 0)
            center_delta = 0 - center_delta;
        if ((sint32)extent < (sint32)center_delta)
            return 0;
    }
    column[0] = object->rot.m[0][0];
    column[1] = object->rot.m[1][0];
    column[2] = object->rot.m[2][0];
    dot = col_dot(column, end);
    grp_count = desc->grp_count;
    local_end[0] = (sint32)dot >> 12;
    for (axis = 1; axis < 3; ++axis)
    {
        column[0] = object->rot.m[0][axis];
        column[1] = object->rot.m[1][axis];
        column[2] = object->rot.m[2][axis];
        dot = col_dot(column, end);
        local_end[axis] = (sint32)dot >> 12;
    }
    if ((sint32)grp_count <= 0)
        return 0;
    grp = desc->grps;
    grp_idx = 0;
    do
    {
        if (!col_scaled_bounds_contain(object, &grp->box, local_start))
            goto next_grp;
        if (effect)
            effect->col_checked = (uint16)1;
        leaf_count = grp->leaf_count;
        leaf = grp->leaves;
        if ((sint32)leaf_count <= 0)
            goto next_grp;
        leaf_idx = 0;
        do
        {
            if (!col_scaled_bounds_contain(object, &leaf->box, local_start))
                goto next_leaf;
            if (object->visible == 0)
            {
                effect_owner = effect ? effect->owner : NULL;
                if (effect_owner != object_pool.player)
                    goto accept_model_bounds;
            }
            player = object_pool.player;
            if (vector_len_approx((sint32)(point->vx - player->motion.coords[0]), (sint32)(point->vy - player->motion.coords[1]), (sint32)(point->vz - player->motion.coords[2])) > 100000)
            {
                effect_owner = effect ? effect->owner : NULL;
                if (effect_owner != object_pool.player)
                    goto accept_model_bounds;
            }
            if ((sint32)leaf->face_count <= 0)
                goto next_leaf;
            difference[0] = local_end[0] - local_start[0];
            difference[1] = local_end[1] - local_start[1];
            difference[2] = local_end[2] - local_start[2];
            face_slot = 0;
            do
            {
                face_idx = leaf->face_indices[face_slot];
                face = &desc->faces[face_idx];
                for (axis = 0; axis < 3; ++axis)
                {
                    relative[axis] = local_start[axis] - face->anchor[0].coords[axis];
                }
                start_distance = (sint32)col_dot(face->n.coords, relative) >> 12;
                if (start_distance >= 0)
                    goto next_model_face;
                for (axis = 0; axis < 3; ++axis)
                {
                    relative[axis] = local_end[axis] - face->anchor[0].coords[axis];
                }
                end_distance = (sint32)col_dot(face->n.coords, relative) >> 12;
                if (end_distance <= 0)
                    goto next_model_face;
                start_depth = 0u - start_distance;
                for (axis = 0; axis < 3; ++axis)
                {
                    numerator = difference[axis] * start_depth;
                    intersection[axis] = local_start[axis] + math_divide_mips(numerator, start_depth + end_distance);
                }
                col_state.point.vx = intersection[0];
                col_state.point.vy = intersection[1];
                col_state.point.vz = intersection[2];
                for (axis = 0; axis < 3; ++axis)
                {
                    relative[axis] = intersection[axis] - face->anchor[0].coords[axis];
                }
                for (edge = 0; edge < 2; ++edge)
                {
                    if ((sint32)col_dot(face->edge_n[edge].coords, relative) > 0)
                        goto next_model_face;
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    relative[axis] = intersection[axis] - face->anchor[1].coords[axis];
                }
                if ((sint32)col_dot(face->edge_n[2].coords, relative) > 0)
                    goto next_model_face;
                if (face->kind == 0x44415143)
                {
                    if ((sint32)col_dot(face->edge_n[3].coords, relative) > 0)
                        goto next_model_face;
                }
                col_state.n.vx = ((uint32)(sint32)face->n.x);
                col_state.n.vy = ((uint32)(sint32)face->n.y);
                col_state.n.vz = ((uint32)(sint32)face->n.z);
                return 1;
            next_model_face:
                leaf_faces = leaf->face_count;
                ++face_slot;
            } while ((sint32)face_slot < (sint32)leaf_faces);
            goto next_leaf;
        accept_model_bounds:
            col_state.point.vx = local_start[0];
            col_state.point.vy = local_start[1];
            col_state.point.vz = local_start[2];
            return 1;
        next_leaf:
            ++leaf_idx;
            ++leaf;
        } while ((sint32)leaf_idx < (sint32)leaf_count);
    next_grp:
        ++grp;
        ++grp_idx;
    } while ((sint32)grp_idx < (sint32)grp_count);
    return 0;
}

static uint32 col_effect_distance(uint32 dx, uint32 dy, uint32 dz)
{
    uint32 distance;
    distance = ((dx < dz ? dx : dz) * 5 + ((dx < dz ? dz : dx) << 4)) >> 4;
    distance = ((distance < dy ? distance : dy) * 5 + ((distance < dy ? dy : distance) << 4)) >> 4;
    return distance;
}

void col_check_effects(EFFECT *effect, GAME_OBJECT *object)
{
    VECTOR point, sweep_end;
    uint32 object_kind, object_x, object_y, object_z, max_extent, effect_flags, category, kind_delta;
    EFFECT *linked_shot;
    uint32 x, y, z, dx, dy, dz, prev_x, vy_snapshot, prev_y, vz_snapshot, prev_z, distance, check_x, check_y, check_z;
    FUNCTION_MARKER(0x800CE104, "GAME.OVL");
    if (effect == NULL)
        return;
    if ((object->flags & 0x8000) != 0)
        return;
    object_kind = object->kind;
    object_x = object->motion.coords[0];
    object_y = object->motion.coords[1];
    object_z = object->motion.coords[2];
    max_extent = col_state.max_model_extent;
    do
    {
        linked_shot = effect->linked_shot;
        if (object_kind == 0)
            return;
        effect_flags = effect->flags;
        if (linked_shot != NULL && linked_shot->col_checked == 0)
            goto next_object_effect;
        category = effect->category;
        kind_delta = effect->excluded_kind;
        kind_delta = math_subtract_checked(kind_delta, object_kind, 0x800CE1C8);
        if ((effect_flags & 1) == 0 || kind_delta == 0 || category == 0)
            goto next_object_effect;
        x = effect->pos.vx;
        y = effect->pos.vy;
        z = effect->pos.vz;
        dx = math_subtract_checked(x, object_x, 0x800CE1E8);
        dy = math_subtract_checked(y, object_y, 0x800CE1EC);
        dz = math_subtract_checked(z, object_z, 0x800CE1F0);
        if ((sint32)dx <= 0)
            dx = math_subtract_checked(0, dx, 0x800CE1FC);
        if ((sint32)dy <= 0)
            dy = math_subtract_checked(0, dy, 0x800CE208);
        if ((sint32)dz <= 0)
            dz = math_subtract_checked(0, dz, 0x800CE214);
        if ((object->flags & 0x800) == 0)
        {
            if (dx > (uint32)effect->radius || dy > (uint32)effect->radius || dz > (uint32)effect->radius)
                goto next_object_effect;
            effect->col_checked = (uint16)1;
            distance = col_effect_distance(dx, dy, dz);
            if (distance <= (uint32)effect->radius)
                col_resolve_sphere_hit(object, effect);
        }
        else
        {
            if (effect->category == 0xD5)
                goto next_object_effect;
            check_x = math_subtract_checked(dx, max_extent, 0x800CE30C);
            check_y = math_subtract_checked(dy, max_extent, 0x800CE314);
            if ((sint32)check_x > 0)
                goto next_object_effect;
            check_z = math_subtract_checked(dz, max_extent, 0x800CE31C);
            if ((sint32)check_y > 0 || (sint32)check_z > 0)
                goto next_object_effect;
            point.vx = x;
            point.vy = y;
            point.vz = z;
            vy_snapshot = effect->vel.vy;
            vz_snapshot = effect->vel.vz;
            prev_x = math_subtract_checked(x, effect->vel.vx, 0x800CE350);
            prev_y = math_subtract_checked(y, vy_snapshot, 0x800CE354);
            prev_z = math_subtract_checked(z, vz_snapshot, 0x800CE358);
            sweep_end.vx = prev_x;
            sweep_end.vy = prev_y;
            sweep_end.vz = prev_z;
            if (col_test_model_seg(object, &point, &sweep_end, effect) != 0)
                col_resolve_model_hit(object, effect);
        }
    next_object_effect:
        effect = effect->next;
    } while (effect != NULL);
}

static void col_store_effect_hit(GAME_OBJECT *object, EFFECT *effect, GAME_OBJECT *owner)
{
    object->hit_src.object = owner;
    object->hit_src.generation = effect->owner_id;
    object->attacker.object = effect->owner;
    object->attacker.generation = effect->owner_id;
    object->hit_vel.vx = (sint16)(uint16)((uint32)effect->vel.vx);
    object->hit_vel.vy = (sint16)(uint16)((uint32)effect->vel.vy);
    object->hit_vel.vz = (sint16)(uint16)((uint32)effect->vel.vz);
}

static void col_notify_effect_hit(GAME_OBJECT *object, EFFECT *effect)
{
    OBJECT_HIT callback;
    uint32 kind;
    DAMAGE_SOURCE damage_src;
    kind = (sint32)(sint16)effect->category;
    damage_src = effect->damage_src;
    callback = object->on_hit;
    object_dispatch_hit(callback, object, NULL, NULL, 0, effect, kind, damage_src);
    effects_mark_for_removal(effect);
}

static void col_resolve_sphere_hit(GAME_OBJECT *object, EFFECT *effect)
{
    GAME_OBJECT *owner;
    FUNCTION_MARKER(0x800B22CC, "GAME.OVL");
    owner = effect->owner;
    col_store_effect_hit(object, effect, owner);
    col_apply_effect_impulse(object, effect, 12);
    col_notify_effect_hit(object, effect);
}

static void col_resolve_model_hit(GAME_OBJECT *object, EFFECT *effect)
{
    GAME_OBJECT *owner;
    uint32 scale, offset_z;
    FUNCTION_MARKER(0x800B2390, "GAME.OVL");
    ApplyMatrixLV(&object->rot, &col_state.point, &col_state.point);
    scale = object->render.scale_shift;
    if ((sint32)scale >= 0)
    {
        effect->pos.vx = ((uint32)col_state.point.vx) << (scale & 31);
        effect->pos.vy = ((uint32)col_state.point.vy) << (object->render.scale_shift & 31);
        offset_z = col_state.point.vz;
        offset_z <<= object->render.scale_shift & 31;
    }
    else
    {
        scale = (0 - scale) & 31;
        effect->pos.vx = ((uint32)((sint32)((uint32)col_state.point.vx) >> scale));
        effect->pos.vy = ((uint32)((sint32)((uint32)col_state.point.vy) >> scale));
        offset_z = col_state.point.vz;
        offset_z = (sint32)offset_z >> scale;
    }
    effect->pos.vz = offset_z;
    effect->pos.vx += object->motion.coords[0];
    effect->pos.vy += object->motion.coords[1];
    owner = effect->owner;
    effect->pos.vz += object->motion.coords[2];
    col_store_effect_hit(object, effect, owner);
    col_notify_effect_hit(object, effect);
}

static void col_build_impact_axes(VECTOR *relative_vel, VECTOR *relative_pos, VECTOR *forward, VECTOR *radial, VECTOR *side, VECTOR *up)
{
    vector_normalize(relative_vel, forward);
    vector_normalize(relative_pos, radial);
    OuterProduct12(forward, radial, side);
    vector_normalize(side, side);
    OuterProduct12(forward, side, up);
    vector_normalize(up, up);
}

static void col_apply_effect_impulse(GAME_OBJECT *object, EFFECT *effect, uint32 strength)
{
    VECTOR relative_vel, relative_pos, forward, radial, side, up;
    uint32 shield, alignment;
    FUNCTION_MARKER(0x800A728C, "GAME.OVL");
    relative_vel.vx = ((uint32)effect->vel.vx) - (uint32)(object->motion.vel.x >> 8);
    relative_vel.vy = ((uint32)effect->vel.vy) - (uint32)(object->motion.vel.y >> 8);
    relative_vel.vz = ((uint32)effect->vel.vz) - (uint32)(object->motion.vel.z >> 8);
    if ((object->flags & 0x240000) != 0)
        return;
    if (object == object_pool.player)
    {
        shield = object->shield;
        strength = 0 - strength;
        strength = (sint32)strength >> ((sint32)shield > 0 ? 4 : 2);
    }
    else if ((sint32)object->shield > 0)
    {
        strength = (sint32)strength >> 2;
    }
    relative_pos.vx = effect->pos.vx - object->motion.coords[0];
    relative_pos.vy = effect->pos.vy - object->motion.coords[1];
    relative_pos.vz = effect->pos.vz - object->motion.coords[2];
    col_build_impact_axes(&relative_vel, &relative_pos, &forward, &radial, &side, &up);
    if (object == object_pool.player)
    {
        object->col_matrix.m[0][0] = (sint16)side.vx;
        object->col_matrix.m[0][1] = (sint16)side.vy;
        object->col_matrix.m[0][2] = (sint16)side.vz;
        object->col_matrix.m[1][0] = (sint16)up.vx;
        object->col_matrix.m[1][1] = (sint16)up.vy;
        object->col_matrix.m[1][2] = (sint16)up.vz;
        object->col_matrix.m[2][0] = (sint16)forward.vx;
        object->col_matrix.m[2][1] = (sint16)forward.vy;
    }
    else
    {
        object->col_matrix.m[0][0] = (sint16)side.vx;
        object->col_matrix.m[1][0] = (sint16)side.vy;
        object->col_matrix.m[2][0] = (sint16)side.vz;
        object->col_matrix.m[0][1] = (sint16)up.vx;
        object->col_matrix.m[1][1] = (sint16)up.vy;
        object->col_matrix.m[2][1] = (sint16)up.vz;
        object->col_matrix.m[0][2] = (sint16)forward.vx;
        object->col_matrix.m[1][2] = (sint16)forward.vy;
    }
    object->col_matrix.m[2][2] = (sint16)forward.vz;
    alignment = (sint32)((uint32)radial.vx * (uint32)forward.vx) >> 12;
    alignment += (uint32)((sint32)((uint32)radial.vy * (uint32)forward.vy) >> 12);
    alignment += (uint32)((sint32)((uint32)radial.vz * (uint32)forward.vz) >> 12);
    if ((sint32)alignment < 0)
        alignment = 0 - alignment;
    object->motion.vel.coords[0] += (uint32)((sint32)(relative_vel.vx * alignment) >> 8);
    object->motion.vel.coords[1] += (uint32)((sint32)(relative_vel.vy * alignment) >> 8);
    object->motion.spin = (sint32)((4096 - alignment) * ((0 - strength) << 8)) >> 9;
    object->motion.vel.coords[2] += (uint32)((sint32)(relative_vel.vz * alignment) >> 8);
}

void col_check_effect_pairs(EFFECT *effect, EFFECT *other)
{
    uint32 x, y, z, radius, other_visible, dx, dy, dz;
    FUNCTION_MARKER(0x800CD428, "GAME.OVL");
    if (other == NULL || (uint32)effect->visible == 0)
        return;
    x = effect->pos.vx;
    y = effect->pos.vy;
    z = effect->pos.vz;
    radius = effect->radius;
    other_visible = other->visible;
    if ((uint32)effect->category == 0)
        return;
    do
    {
        if (other_visible == 0 || (uint32)other->category == 0)
            goto next_effect_pair;
        dx = other->pos.vx;
        dy = other->pos.vy;
        dz = other->pos.vz;
        dx = math_subtract_checked(dx, x, 0x800CD4B0);
        dy = math_subtract_checked(dy, y, 0x800CD4B4);
        dz = math_subtract_checked(dz, z, 0x800CD4B8);
        if ((sint32)dx <= 0)
            dx = math_subtract_checked(0, dx, 0x800CD4C4);
        if (dx > radius)
            goto next_effect_pair;
        if ((sint32)dy <= 0)
            dy = math_subtract_checked(0, dy, 0x800CD4DC);
        if (dy > radius)
            goto next_effect_pair;
        if ((sint32)dz <= 0)
            dz = math_subtract_checked(0, dz, 0x800CD4F4);
        if (dz > radius)
            goto next_effect_pair;
        if (col_effect_distance(dx, dy, dz) <= radius)
        {
            if (effect->contact)
                effect->contact(effect, other);
            else
                object_noop();
            effects_mark_for_removal(other);
        }
    next_effect_pair:
        other = other->next_of_type;
        if (other != NULL)
            other_visible = other->visible;
    } while (other != NULL);
}

static uint32 col_test_fragment_box(GAME_OBJECT *object, VECTOR *relative_pos)
{
    VECTOR local;
    const MODEL_FRAGMENT_BOUNDS *bounds;
    uint32 model_idx, fragment_idx;
    FUNCTION_MARKER(0x80098438, "GAME.OVL");
    model_idx = object->model_idx;
    fragment_idx = object->action_state;
    XASSERT(fragment_idx < MODEL_FRAGMENT_CAPACITY);
    XASSERT(model_idx < MODEL_CAPACITY);
    bounds = &model_table.recs[model_idx].fragments[fragment_idx].bounds;
    matrix_apply_transposed(&object->rot, relative_pos, &local);
    if (bounds->half_extent.x < (sint32)((sint32)(uint32)local.vx < 0 ? 0u - local.vx : (uint32)local.vx) || bounds->half_extent.y < (sint32)((sint32)(uint32)local.vy < 0 ? 0u - local.vy : (uint32)local.vy) || bounds->half_extent.z < (sint32)((sint32)(uint32)local.vz < 0 ? 0u - local.vz : (uint32)local.vz))
        return 0;
    col_state.point.vx = local.vx;
    col_state.point.vy = local.vy;
    col_state.point.vz = local.vz;
    return 1;
}

void col_check_object(GAME_OBJECT *object)
{
    uint32 kind;
    FUNCTION_MARKER(0x800A1680, "GAME.OVL");
    kind = object->kind;
    if (kind == 3 || kind == 1)
    {
        object_check_contacts(object_lookup(kind == 3 ? 2 : 4), object, 2000);
        object_check_contacts(object_lookup(5), object, 2000);
    }
    else if (kind == 102)
    {
        object_check_contacts(object_lookup(4), object, 2000);
        object_check_contacts(object_lookup(2), object, 2000);
    }
    else if (kind == 106)
    {
        object_check_contacts(object_lookup(5), object, 2000);
    }
}

void col_reset_contacts(void)
{
    GAME_OBJECT *object;
    static const uint32 categories[3] = {3, 1, 6};
    uint32 category_idx;
    FUNCTION_MARKER(0x800A27A0, "GAME.OVL");
    scene_state.incoming_alert = 0;
    for (category_idx = 0; category_idx < 3; ++category_idx)
    {
        object = object_lookup(categories[category_idx]);
        while (object != NULL)
        {
            object->contact.object = NULL;
            object = object->category_next;
        }
    }
}

void col_check_scene(void)
{
    static const uint32 categories[3] = {3, 3, 1};
    static const uint32 target_categories[3] = {1, 3, 1};
    GAME_OBJECT *object, *head;
    uint32 pass, model_idx, radius, scale, range;
    FUNCTION_MARKER(0x800A20D0, "GAME.OVL");
    for (pass = 0; pass < 3; ++pass)
    {
        object = object_lookup(categories[pass]);
        while (object != NULL)
        {
            head = object_lookup(target_categories[pass]);
            model_idx = object->model_idx;
            XASSERT(model_idx < MODEL_CAPACITY);
            radius = model_table.recs[model_idx].radius;
            scale = object->render.scale_shift;
            target_geometry.distance = radius;
            if ((sint32)scale < 0)
            {
                radius = (sint32)radius >> ((0 - scale) & 31);
                target_geometry.distance = radius;
            }
            if ((sint32)target_geometry.distance >= 1001)
                target_geometry.distance = 1000;
            if (object->col_mode != 0)
            {
                if ((object->flags & 0x8000) == 0)
                {
                    range = target_geometry.distance;
                    col_check_grp(head, object, (sint32)range, 1, pass == 0 ? 0 : 1);
                }
            }
            object = object->category_next;
        }
    }
    for (pass = 0; pass < 2; ++pass)
    {
        object = object_lookup(pass == 0 ? 3 : 1);
        while (object != NULL)
        {
            head = object_lookup(6);
            if (object->col_mode != 0)
            {
                if ((object->flags & 0x8000) == 0)
                    col_check_grp(head, object, 4000, 0, 0);
            }
            object = object->category_next;
        }
    }
    head = object_lookup(7);
    col_check_grp(head, object_pool.player, 4000, 1, 0);
}

uint32 col_crosses_face(const COLLISION_FACE *face, const VECTOR *start, const VECTOR *end)
{
    static const uint32 xy_add_pc[4] = {0x800D10FC, 0x800D1130, 0x800D1180, 0x800D11C8};
    static const uint32 xyz_add_pc[4] = {0x800D1108, 0x800D113C, 0x800D118C, 0x800D11D4};
    uint32 anchor_x, anchor_y, anchor_z, start_x, start_y, start_z, end_x, end_y, end_z;
    uint32 nx, ny, face_nz, edge_nz, start_distance, end_distance, denominator;
    uint32 point_x, point_y, point_z, dx, dy, dz, edge, kind = 0;
    sint64 checked_sum;
    FUNCTION_MARKER(0x800D0F70, "GAME.OVL");
    anchor_x = face->anchor[0].x;
    anchor_y = face->anchor[0].y;
    anchor_z = face->anchor[0].z;
    start_x = (sint32)(sint16)start->vx;
    start_y = (sint32)(sint16)start->vy;
    start_z = (sint32)(sint16)start->vz;
    nx = face->n.x;
    col_state.n.vx = nx;
    ny = face->n.y;
    col_state.n.vy = ny;
    face_nz = face->n.z;
    checked_sum = (sint64)(sint32)(nx * (start_x - anchor_x)) + (sint32)(ny * (start_y - anchor_y));
    if (checked_sum < -2147483647LL - 1 || checked_sum > 2147483647LL)
        xport_mips_overflow_exception(0x800D1008);
    col_state.n.vz = face_nz;
    checked_sum = (sint64)(sint32)((uint32)checked_sum) + (sint32)(face_nz * (start_z - anchor_z));
    if (checked_sum < -2147483647LL - 1 || checked_sum > 2147483647LL)
        xport_mips_overflow_exception(0x800D1018);
    start_distance = (sint32)(uint32)checked_sum >> 12;
    if ((sint32)start_distance >= 0)
        return 0;
    end_x = (sint32)(sint16)end->vx;
    end_y = (sint32)(sint16)end->vy;
    end_z = (sint32)(sint16)end->vz;
    checked_sum = (sint64)(sint32)(nx * (end_x - anchor_x)) + (sint32)(ny * (end_y - anchor_y));
    if (checked_sum < -2147483647LL - 1 || checked_sum > 2147483647LL)
        xport_mips_overflow_exception(0x800D1050);
    checked_sum = (sint64)(sint32)((uint32)checked_sum) + (sint32)(face_nz * (end_z - anchor_z));
    if (checked_sum < -2147483647LL - 1 || checked_sum > 2147483647LL)
        xport_mips_overflow_exception(0x800D105C);
    end_distance = (sint32)(uint32)checked_sum >> 12;
    if ((sint32)end_distance <= 0)
        return 0;
    start_distance = 0 - start_distance;
    denominator = start_distance + end_distance;
    point_x = (sint32)((end_x - start_x) * start_distance) / (sint32)denominator + start_x;
    point_y = (sint32)((end_y - start_y) * start_distance) / (sint32)denominator + start_y;
    point_z = (sint32)((end_z - start_z) * start_distance) / (sint32)denominator + start_z;
    dx = point_x - anchor_x;
    dy = point_y - anchor_y;
    dz = point_z - anchor_z;
    for (edge = 0; edge < 4; ++edge)
    {
        if (edge == 2)
        {
            dx = point_x - face->anchor[1].x;
            dy = point_y - face->anchor[1].y;
            dz = point_z - face->anchor[1].z;
        }
        edge_nz = face->edge_n[edge].z;
        checked_sum = (sint64)(sint32)(((uint32)face->edge_n[edge].x) * dx) + (sint32)(((uint32)face->edge_n[edge].y) * dy);
        if (checked_sum < -2147483647LL - 1 || checked_sum > 2147483647LL)
            xport_mips_overflow_exception(xy_add_pc[edge]);
        checked_sum = (sint64)(sint32)((uint32)checked_sum) + (sint32)(edge_nz * dz);
        if (checked_sum < -2147483647LL - 1 || checked_sum > 2147483647LL)
            xport_mips_overflow_exception(xyz_add_pc[edge]);
        if (edge == 2)
            kind = face->kind;
        if ((sint32)(uint32)checked_sum > 0 || edge == 2 && kind == 0x02A5B8A7)
            return 0;
    }
    col_state.point.vx = point_x;
    col_state.point.vy = point_y;
    col_state.point.vz = point_z;
    return 1;
}

static void col_set_player_spin(GAME_OBJECT *object, const VECTOR *hit_pos, const VECTOR *obstacle_vel, const VECTOR *player_vel, uint32 strength)
{
    VECTOR relative_vel, relative_pos, forward, radial, side, up;
    uint32 hit_y, player_y, dot;
    FUNCTION_MARKER(0x800A75B0, "GAME.OVL");
    relative_vel.vx = (uint32)obstacle_vel->vx - ((uint32)(player_vel->vx >> 8));
    relative_vel.vy = (uint32)obstacle_vel->vy - ((uint32)(player_vel->vy >> 8));
    relative_vel.vz = (uint32)obstacle_vel->vz - ((uint32)(player_vel->vz >> 8));
    if ((object->flags & 0x240000) != 0)
        return;
    relative_pos.vx = hit_pos->vx - object->motion.coords[0];
    hit_y = hit_pos->vy;
    player_y = object->motion.coords[1];
    strength = (sint32)strength >> 2;
    relative_pos.vy = hit_y - player_y;
    relative_pos.vz = hit_pos->vz - object->motion.coords[2];
    col_build_impact_axes(&relative_vel, &relative_pos, &forward, &radial, &side, &up);
    if (side.vx == 0 && side.vy == 0 && side.vz == 0 || up.vx == 0 && up.vy == 0 && up.vz == 0 || forward.vx == 0 && forward.vy == 0 && side.vz == 0)
    {
        side.vx = ONE;
        side.vy = 0;
        side.vz = 0;
        up.vx = 0;
        up.vy = ONE;
        up.vz = 0;
        forward.vx = 0;
        forward.vy = 0;
        forward.vz = ONE;
    }
    object->col_matrix.m[0][0] = (sint16)side.vx;
    object->col_matrix.m[0][1] = (sint16)side.vy;
    object->col_matrix.m[0][2] = (sint16)side.vz;
    object->col_matrix.m[1][0] = (sint16)up.vx;
    object->col_matrix.m[1][1] = (sint16)up.vy;
    object->col_matrix.m[1][2] = (sint16)up.vz;
    object->col_matrix.m[2][0] = (sint16)forward.vx;
    object->col_matrix.m[2][1] = (sint16)forward.vy;
    object->col_matrix.m[2][2] = (sint16)forward.vz;
    dot = (sint32)((uint32)radial.vx * (uint32)forward.vx) >> 12;
    dot += (uint32)((sint32)((uint32)radial.vy * (uint32)forward.vy) >> 12);
    dot += (uint32)((sint32)((uint32)radial.vz * (uint32)forward.vz) >> 12);
    object->motion.spin = (sint32)((4096 - ((sint32)dot < 0 ? 0 - dot : dot)) * (strength << 8)) >> 6;
}

static void col_resolve_player_hit(GAME_OBJECT *object, const VECTOR *player_vel)
{
    VECTOR incident, world_n, reflected, contact, obstacle_vel;
    GAME_OBJECT *player;
    uint32 x, y, z, relative_speed, scale, seed_x, seed_y, seed_z;
    uint32 nx, ny, nz;
    FUNCTION_MARKER(0x80097D3C, "GAME.OVL");
    relative_speed = vector_len_approx((sint32)(object->motion.vel.coords[0] - player_vel->vx), (sint32)(object->motion.vel.coords[1] - player_vel->vy), (sint32)(object->motion.vel.coords[2] - player_vel->vz));
    if ((sint32)relative_speed < 40000)
        relative_speed = 40000;
    incident.vx = player_vel->vx;
    incident.vy = player_vel->vy;
    incident.vz = player_vel->vz;
    vector_normalize(&incident, &incident);
    ApplyMatrixLV(&object->rot, &col_state.n, &world_n);
    vector_reflect(&incident, &world_n, &reflected);
    contact.vx = col_state.point.vx;
    contact.vy = col_state.point.vy;
    contact.vz = col_state.point.vz;
    ApplyMatrixLV(&object->rot, &contact, &contact);
    scale = object->render.scale_shift;
    if ((sint32)scale > 0)
    {
        contact.vx = (uint32)contact.vx << (scale & 31);
        contact.vy = (uint32)contact.vy << (object->render.scale_shift & 31);
        contact.vz = (uint32)contact.vz << (object->render.scale_shift & 31);
    }
    else
    {
        if ((sint32)scale < 0)
            scale = 0 - scale;
        contact.vx >>= scale & 31;
        scale = object->render.scale_shift;
        if ((sint32)scale < 0)
            scale = 0 - scale;
        contact.vy >>= scale & 31;
        scale = object->render.scale_shift;
        if ((sint32)scale < 0)
            scale = 0 - scale;
        contact.vz >>= scale & 31;
    }
    contact.vx += object->motion.coords[0];
    contact.vy += object->motion.coords[1];
    contact.vz += object->motion.coords[2];
    obstacle_vel.vx = object->motion.vel.x >> 8;
    obstacle_vel.vy = object->motion.vel.y >> 8;
    player = object_pool.player;
    obstacle_vel.vz = object->motion.vel.z >> 8;
    col_set_player_spin(player, &contact, &obstacle_vel, player_vel, 10);
    seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
    x = contact.vx + (seed_x & 511) - 256;
    nx = world_n.vx;
    random_streams.scene_seed = seed_x;
    seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
    y = contact.vy + (seed_y & 511) - 256;
    ny = world_n.vy;
    random_streams.scene_seed = seed_y;
    seed_z = (sint32)seed_y >> 1 ^ seed_y << 3;
    z = contact.vz + (seed_z & 511) - 256;
    nz = world_n.vz;
    random_streams.scene_seed = seed_z;
    game_emit_narrow_particles(30, x, y, z, nx, ny, nz);
    player = object_pool.player;
    player->motion.vel.x = (sint32)(reflected.vx * relative_speed) >> 13;
    player->motion.vel.y = (sint32)(reflected.vy * relative_speed) >> 13;
    player->motion.vel.z = (sint32)(reflected.vz * relative_speed) >> 13;
    player->motion.coords[0] += world_n.vx >> 4;
    player->motion.coords[1] += world_n.vy >> 4;
    player->motion.coords[2] += world_n.vz >> 4;
    player->motion.vel.coords[0] += (uint32)world_n.vx << 1;
    player->motion.vel.coords[1] += (uint32)world_n.vy << 1;
    player->motion.coords[0] += player->motion.vel.x >> 8;
    player->motion.vel.coords[2] += (uint32)world_n.vz << 1;
    player->motion.coords[1] += player->motion.vel.y >> 8;
    player->motion.coords[2] += player->motion.vel.z >> 8;
    sound_play_sample_full(2);
}

static uint32 col_bounds_contain(const COLLISION_BOX *box, const uint32 point[3])
{
    uint32 axis, extent, center_delta;
    for (axis = 0; axis < 3; ++axis)
    {
        extent = box->extent.coords[axis];
        center_delta = point[axis] - box->center.coords[axis];
        if ((sint32)center_delta < 0)
            center_delta = 0 - center_delta;
        if ((sint32)extent < (sint32)center_delta)
            return 0;
    }
    return 1;
}

static uint32 col_check_player(GAME_OBJECT *object)
{
    const COLLISION_LEAF *leaf_node;
    const COLLISION_GROUP *grp;
    const MODEL_COLLISION *desc;
    VECTOR player_vel, origin, local_origin, probe, local_probe;
    GAME_OBJECT *player;
    uint32 model_idx, reach, x, y, z;
    uint32 shift, radius, sample, axis, offset;
    uint32 point[3], grp_idx, leaf_idx, face_slot, face_idx;
    sint32 grp_count, leaf_count;
    FUNCTION_MARKER(0x800991E8, "GAME.OVL");
    model_idx = object->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    desc = model_table.recs[model_idx].col;
    if (desc == NULL)
        return 0;
    reach = object->update.run == game_update_ring_glow ? 1024 : 3000;
    player = object_pool.player;
    player_vel.vx = player->motion.vel.x;
    player_vel.vy = player->motion.vel.y;
    player_vel.vz = player->motion.vel.z;
    x = player->motion.coords[0] - object->motion.coords[0];
    y = player->motion.coords[1] - object->motion.coords[1];
    z = player->motion.coords[2] - object->motion.coords[2];
    shift = (sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift;
    if ((sint32)object->render.scale_shift > 0)
    {
        x = (sint32)x >> (shift & 31);
        y = (sint32)y >> (shift & 31);
        z = (sint32)z >> (shift & 31);
    }
    else if ((sint32)object->render.scale_shift < 0)
    {
        x <<= shift & 31;
        y <<= shift & 31;
        z <<= shift & 31;
    }
    origin.vx = x;
    origin.vy = y;
    origin.vz = z;
    matrix_apply_transposed(&object->rot, &origin, &local_origin);
    radius = desc->radius;
    for (sample = 0; sample < 6; ++sample)
    {
        offset = (sample & 1) != 0 ? 0 - reach : reach;
        axis = sample >> 1;
        player = object_pool.player;
        x = player->motion.coords[0] + ((sint32)(((uint32)player->rot.m[axis][0]) * offset) >> 12) - object->motion.coords[0];
        y = player->motion.coords[1] + ((sint32)(((uint32)player->rot.m[axis][1]) * offset) >> 12) - object->motion.coords[1];
        z = player->motion.coords[2] + ((sint32)(((uint32)player->rot.m[axis][2]) * offset) >> 12) - object->motion.coords[2];
        if ((sint32)object->render.scale_shift > 0)
        {
            x = (sint32)x >> (shift & 31);
            y = (sint32)y >> (shift & 31);
            z = (sint32)z >> (shift & 31);
        }
        else if ((sint32)object->render.scale_shift < 0)
        {
            x <<= shift & 31;
            y <<= shift & 31;
            z <<= shift & 31;
        }
        if ((sint32)((sint32)x < 0 ? 0 - x : x) >= (sint32)radius)
            continue;
        if ((sint32)((sint32)y < 0 ? 0 - y : y) >= (sint32)radius)
            continue;
        if ((sint32)((sint32)z < 0 ? 0 - z : z) >= (sint32)radius)
            continue;
        probe.vx = x;
        probe.vy = y;
        probe.vz = z;
        if ((object->flags & 4) != 0)
        {
            if (col_test_fragment_box(object, &probe) != 0)
                goto player_hit;
        }
        matrix_apply_transposed(&object->rot, &probe, &local_probe);
        point[0] = local_probe.vx;
        point[1] = local_probe.vy;
        point[2] = local_probe.vz;
        if (!col_bounds_contain(&desc->box, point))
            continue;
        grp_count = desc->grp_count;
        for (grp_idx = 0; (sint32)grp_idx < grp_count; ++grp_idx)
        {
            const COLLISION_BOX *box = &desc->grps[grp_idx].box;
            if (col_bounds_contain(box, point))
                break;
        }
        if ((sint32)grp_idx == grp_count)
            continue;
        grp = &desc->grps[grp_idx];
        leaf_count = grp->leaf_count;
        for (leaf_idx = 0; (sint32)leaf_idx < leaf_count; ++leaf_idx)
        {
            leaf_node = &grp->leaves[leaf_idx];
            if (col_bounds_contain(&leaf_node->box, point))
            {
                face_slot = 0;
                while ((sint32)face_slot < ((sint32)leaf_node->face_count))
                {
                    face_idx = leaf_node->face_indices[face_slot];
                    if (col_crosses_face(&desc->faces[face_idx], &local_probe, &local_origin) != 0)
                        goto player_hit;
                    ++face_slot;
                }
            }
        }
    }
    return 0;
player_hit:
    col_resolve_player_hit(object, &player_vel);
    return 1;
}

static void col_notify_contact(GAME_OBJECT *object0, GAME_OBJECT *object1)
{
    GAME_OBJECT *object, *other, *assigned, *prev;
    uint32 side;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800A18B4, "GAME.OVL");
    if (object0->identifier == object1->identifier)
    {
        if ((object0->flags & 1) != 0)
            return;
    }
    for (side = 0; side < 2; ++side)
    {
        object = side == 0 ? object0 : object1;
        other = side == 0 ? object1 : object0;
        object->contact.object = other;
        assigned = object->contact.object;
        prev = object->prev_contact.object;
        object->contact.generation = other->generation;
        if (assigned == prev)
            continue;
        if ((object->flags & 16) != 0)
            continue;
        if ((object->flags & 0x2000) != 0)
        {
            if ((other->flags & 16) == 0)
                continue;
        }
        callback = object->on_contact;
        object->prev_contact.object = assigned;
        object->prev_contact.generation = object->contact.generation;
        object_invoke(callback, object);
    }
}

static void col_resolve_object_hit(GAME_OBJECT *object, GAME_OBJECT *obstacle)
{
    VECTOR incident, world_n, response_dir, up, side;
    uint32 speed;
    FUNCTION_MARKER(0x80099DB4, "GAME.OVL");
    incident.vx = object->motion.vel.x >> 8;
    incident.vy = object->motion.vel.y >> 8;
    incident.vz = object->motion.vel.z >> 8;
    vector_normalize(&incident, &incident);
    ApplyMatrixLV(&obstacle->rot, &col_state.n, &world_n);
    vector_reflect(&incident, &world_n, &response_dir);
    response_dir.vx = world_n.vx;
    response_dir.vy = world_n.vy;
    response_dir.vz = world_n.vz;
    up.vx = object->rot.m[0][1];
    up.vy = object->rot.m[1][1];
    up.vz = object->rot.m[2][1];
    OuterProduct12(&world_n, &up, &side);
    vector_normalize(&side, &side);
    OuterProduct12(&world_n, &side, &up);
    object->rot.m[0][2] = (sint16)world_n.vx;
    object->rot.m[1][2] = (sint16)world_n.vy;
    object->rot.m[2][2] = (sint16)world_n.vz;
    object->rot.m[0][1] = (sint16)up.vx;
    object->rot.m[1][1] = (sint16)up.vy;
    object->rot.m[2][1] = (sint16)up.vz;
    object->rot.m[0][0] = (sint16)side.vx;
    object->rot.m[1][0] = (sint16)side.vy;
    object->rot.m[2][0] = (sint16)side.vz;
    matrix_normalize(&object->rot, 1);
    speed = object->motion.speed;
    if ((sint32)speed < 80000)
        speed = 80000;
    object->motion.speed = 0;
    object->motion.desired_speed = 0;
    object->motion.coords[0] += world_n.vx >> 2;
    object->motion.coords[1] += world_n.vy >> 2;
    object->motion.coords[2] += world_n.vz >> 2;
    object->motion.vel.x = (sint32)(response_dir.vx * speed) >> 12;
    object->motion.vel.y = (sint32)(response_dir.vy * speed) >> 12;
    object->motion.vel.z = (sint32)(response_dir.vz * speed) >> 12;
    object->motion.acceleration.vx = (sint32)(response_dir.vx * speed) >> 12;
    object->motion.acceleration.vy = (sint32)(response_dir.vy * speed) >> 12;
    object->motion.acceleration.vz = (sint32)(response_dir.vz * speed) >> 12;
    object->motion.vel.coords[0] += (uint32)world_n.vx << 1;
    object->motion.vel.coords[1] += (uint32)world_n.vy << 1;
    object->motion.vel.coords[2] += (uint32)world_n.vz << 1;
}

static sint32 col_test_sweep_step(GAME_OBJECT *object, GAME_OBJECT *other, const VECTOR *start, const VECTOR *end)
{
    const COLLISION_LEAF *leaf_node;
    const COLLISION_GROUP *grp;
    const MODEL_COLLISION *desc;
    VECTOR cur, prev, local_cur, local_prev;
    uint32 model_idx, radius, margin;
    uint32 x, y, z, prev_x, prev_y, prev_z, shift, center_delta;
    uint32 point[3], axis, grp_idx, leaf_idx, face_slot, extent, face_idx;
    sint32 grp_count, leaf_count, face_count;
    FUNCTION_MARKER(0x80099768, "GAME.OVL");
    if (other == object_pool.player)
        return (sint32)col_check_player(object);
    model_idx = object->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    desc = model_table.recs[model_idx].col;
    if (desc == NULL)
        return -1;
    radius = desc->radius;
    x = other->motion.coords[0] - object->motion.coords[0] - start->vx;
    y = other->motion.coords[1] - object->motion.coords[1] - start->vy;
    z = other->motion.coords[2] - object->motion.coords[2] - start->vz;
    prev_x = other->motion.coords[0] - object->motion.coords[0] - end->vx;
    prev_y = other->motion.coords[1] - object->motion.coords[1] - end->vy;
    prev_z = other->motion.coords[2] - object->motion.coords[2] - end->vz;
    shift = (sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift;
    margin = radius;
    if ((sint32)object->render.scale_shift > 0)
    {
        margin += (uint32)(5000 >> (shift & 31));
        x = (sint32)x >> (shift & 31);
        y = (sint32)y >> (shift & 31);
        z = (sint32)z >> (shift & 31);
        prev_x = (sint32)prev_x >> (shift & 31);
        prev_y = (sint32)prev_y >> (shift & 31);
        prev_z = (sint32)prev_z >> (shift & 31);
    }
    else if ((sint32)object->render.scale_shift < 0)
    {
        margin += 5000u << (shift & 31);
        x <<= shift & 31;
        y <<= shift & 31;
        z <<= shift & 31;
        prev_x <<= shift & 31;
        prev_y <<= shift & 31;
        prev_z <<= shift & 31;
    }
    cur.vx = x;
    cur.vy = y;
    cur.vz = z;
    prev.vx = prev_x;
    prev.vy = prev_y;
    prev.vz = prev_z;
    if ((sint32)((sint32)x < 0 ? 0 - x : x) < (sint32)margin)
    {
        if ((sint32)((sint32)y < 0 ? 0 - y : y) < (sint32)margin)
        {
            if ((sint32)((sint32)z < 0 ? 0 - z : z) < (sint32)margin)
            {
                if (other->kind == 3 || other->kind == 1)
                    col_notify_contact(object, other);
            }
        }
    }
    if ((sint32)radius < (sint32)((sint32)x < 0 ? 0 - x : x))
        return -1;
    if ((sint32)radius < (sint32)((sint32)y < 0 ? 0 - y : y))
        return -1;
    if ((sint32)radius < (sint32)((sint32)z < 0 ? 0 - z : z))
        return -1;
    if ((object->flags & 4) != 0)
        return (sint32)col_test_fragment_box(object, &cur);
    matrix_apply_transposed(&object->rot, &cur, &local_cur);
    point[0] = local_cur.vx;
    point[1] = local_cur.vy;
    point[2] = local_cur.vz;
    for (axis = 0; axis < 3; ++axis)
    {
        center_delta = point[axis] - desc->box.center.coords[axis];
        extent = desc->box.extent.coords[axis];
        if ((sint32)center_delta < 0)
            center_delta = 0 - center_delta;
        if ((sint32)extent < (sint32)center_delta)
            return 2;
    }
    grp_count = desc->grp_count;
    matrix_apply_transposed(&object->rot, &prev, &local_prev);
    for (grp_idx = 0; (sint32)grp_idx < grp_count; ++grp_idx)
    {
        grp = &desc->grps[grp_idx];
        if (!col_scaled_bounds_contain(object, &grp->box, point))
            continue;
        leaf_count = grp->leaf_count;
        for (leaf_idx = 0; (sint32)leaf_idx < leaf_count; ++leaf_idx)
        {
            leaf_node = &grp->leaves[leaf_idx];
            if (col_scaled_bounds_contain(object, &leaf_node->box, point))
            {
                face_count = leaf_node->face_count;
                face_slot = 0;
                while ((sint32)face_slot < face_count)
                {
                    face_idx = leaf_node->face_indices[face_slot];
                    if (col_crosses_face(&desc->faces[face_idx], &local_cur, &local_prev) != 0)
                    {
                        if (other->kind == 3 || other->kind == 1)
                            col_resolve_object_hit(other, object);
                        return 1;
                    }
                    face_count = leaf_node->face_count;
                    ++face_slot;
                }
            }
        }
    }
    return 2;
}

uint32 col_check_sweep(GAME_OBJECT *object, GAME_OBJECT *other)
{
    VECTOR start, end, step;
    uint32 dx, dy, dz, shift, segs, seg_idx;
    sint32 distance, result = 0;
    FUNCTION_MARKER(0x8009A050, "GAME.OVL");
    if (other == object_pool.player)
        return col_check_player(object);
    start.vx = 0;
    start.vy = 0;
    start.vz = 0;
    dx = other->motion.coords[0] - other->motion.prev_pos.vx;
    dy = other->motion.coords[1] - other->motion.prev_pos.vy;
    dz = other->motion.coords[2] - other->motion.prev_pos.vz;
    distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz);
    if (distance < 2001)
    {
        result = col_test_sweep_step(object, other, &start, &other->motion.prev_pos);
        return result == 1;
    }
    if (distance - 2001u < 2000)
    {
        shift = 1;
        segs = 2;
    }
    else
    {
        if (distance < 4001)
            return 0;
        shift = 2;
        segs = 4;
    }
    step.vx = (sint32)dx >> shift;
    step.vz = (sint32)dz >> shift;
    step.vy = (sint32)dy >> shift;
    end.vx = step.vx;
    end.vz = step.vz;
    end.vy = step.vy;
    for (seg_idx = 0; seg_idx < segs; ++seg_idx)
    {
        result = col_test_sweep_step(object, other, &start, &end);
        if (result == -1 || result == 1)
            return result == 1;
        start.vx = end.vx;
        start.vy = end.vy;
        start.vz = end.vz;
        end.vx = (uint32)end.vx + (uint32)step.vx;
        end.vy = (uint32)end.vy + (uint32)step.vy;
        end.vz = (uint32)end.vz + (uint32)step.vz;
    }
    return result == 1;
}

void col_separate_overlaps(GAME_OBJECT *object)
{
    VECTOR dir;
    GAME_OBJECT *other;
    static const uint32 categories[3] = {3, 1, 6};
    uint32 category_idx, model_idx, scale, radius, other_radius, combined_radius;
    uint32 distance, numerator, strength;
    sint32 denominator;
    FUNCTION_MARKER(0x800CB408, "GAME.OVL");
    model_idx = object->model_idx;
    scale = object->render.scale_shift;
    XASSERT(model_idx < MODEL_CAPACITY);
    radius = model_table.recs[model_idx].radius;
    if ((sint32)scale >= 0)
        radius <<= scale & 31;
    else
        radius = (sint32)radius >> ((0 - scale) & 31);
    for (category_idx = 0; category_idx < 3; ++category_idx)
    {
        other = object_lookup(categories[category_idx]);
        while (other != NULL)
        {
            if ((other->flags & 0x8090) != 0x10 || other == object)
                goto next_overlapping_object;
            model_idx = other->model_idx;
            scale = other->render.scale_shift;
            XASSERT(model_idx < MODEL_CAPACITY);
            other_radius = model_table.recs[model_idx].radius;
            if ((sint32)scale >= 0)
                other_radius <<= scale & 31;
            else
                other_radius = (sint32)other_radius >> ((0 - scale) & 31);
            distance = vector_len_approx((sint32)(object->motion.coords[0] - other->motion.coords[0]), (sint32)(object->motion.coords[1] - other->motion.coords[1]), (sint32)(object->motion.coords[2] - other->motion.coords[2]));
            combined_radius = radius + other_radius;
            if ((sint32)distance >= (sint32)combined_radius)
                goto next_overlapping_object;
            dir.vx = object->motion.coords[0] - other->motion.coords[0];
            dir.vy = object->motion.coords[1] - other->motion.coords[1];
            dir.vz = object->motion.coords[2] - other->motion.coords[2];
            vector_normalize(&dir, &dir);
            if (distance == 0)
                distance = 1;
            numerator = distance << 8;
            denominator = combined_radius;
            if (denominator == 0)
                xport_mips_break(7);
            if (numerator == 0x80000000 && denominator == -1)
                xport_mips_break(0x5D);
            strength = 256u - (sint32)numerator / denominator;
            object->motion.coords[0] += ((uint32)((sint32)(dir.vx * strength) >> 13));
            object->motion.coords[1] += ((uint32)((sint32)(dir.vy * strength) >> 13));
            object->motion.coords[2] += ((uint32)((sint32)(dir.vz * strength) >> 13));
        next_overlapping_object:
            other = other->category_next;
        }
    }
}
