#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static uint32 game_adjust_maneuver_offsets(uint32 yaw, uint32 pitch)
{
    uint32 adjusted_yaw, adjusted_pitch;
    FUNCTION_MARKER(0x800A3684, "GAME.OVL");
    adjusted_yaw = target_geometry.yaw;
    adjusted_yaw = ((sint32)target_geometry.base_yaw) > 0 ? adjusted_yaw - yaw : adjusted_yaw + yaw;
    target_geometry.yaw = adjusted_yaw;
    adjusted_pitch = target_geometry.pitch;
    adjusted_pitch = ((sint32)target_geometry.base_pitch) > 0 ? adjusted_pitch - pitch : adjusted_pitch + pitch;
    target_geometry.pitch = adjusted_pitch;
    return adjusted_pitch;
}

static void game_update_ship_task_approach(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800A3704, "GAME.OVL");
    target = object->task_target.object;
    if (target != NULL)
    {
        if ((uint32)target->generation == (uint32)object->task_target.generation)
        {
            game_steer_to_target_offset(object, target, &object->task_offset, 0);
            return;
        }
    }
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    object->task_target.object = NULL;
}

static void game_check_ship_task_approach_target(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800A3760, "GAME.OVL");
    target = object->task_target.object;
    if (target != NULL)
    {
        if ((uint32)target->generation == (uint32)object->task_target.generation)
            return;
    }
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

void game_begin_ship_defense_approach(GAME_OBJECT *object, uint32 range)
{
    GAME_OBJECT *target;
    uint32 distance, follow_speed, yaw_jitter, pitch_jitter;
    OBJECT_CALLBACK engage;
    uint32 model_idx, model_radius, turn_offset, ticks, yaw, pitch;
    FUNCTION_MARKER(0x800A3798, "GAME.OVL");
    if (object->kind == 3)
        target = game_find_nearest_league_object(object, 0);
    else
        target = game_find_nearest_navy_object(object, 0);
    if (target != NULL)
    {
        target_measure_angles(object, target, 1);
        if ((sint32)target_geometry.distance < (sint32)range)
        {
            object->target.object = target;
            engage = object->engage;
            object->target.generation = target->generation;
            object->update = engage;
            return;
        }
    }
    target = object->task_target.object;
    if ((sint32)target->motion.speed > 25600)
    {
        distance = vector_len_approx(target->motion.coords[0] - object->motion.coords[0], target->motion.coords[1] - object->motion.coords[1], target->motion.coords[2] - object->motion.coords[2]);
        target = object->task_target.object;
        follow_speed = target->motion.desired_speed;
        if ((sint32)distance <= 30000)
            follow_speed -= 1280;
        else
            follow_speed += 2560;
        object->motion.desired_speed = follow_speed;
        game_begin_timed_maneuver(object, 30, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, (OBJECT_CALLBACK){game_update_ship_task_approach, NULL, NULL});
        return;
    }
    target = object->task_target.object;
    object->motion.desired_speed = (uint32)((sint32)script_ships[object->identifier].speed >> 2) * 3;
    object->motion.turn_rate = script_ships[object->identifier].turn_rate;
    game_steer_to_target_offset(object, target, &object->task_offset, 0);
    model_idx = object->model_idx;
    distance = target_geometry.distance;
    XASSERT(model_idx < MODEL_CAPACITY);
    model_radius = model_table.recs[model_idx].radius;
    if ((sint32)(model_radius + 0xFDE8) < (sint32)distance)
    {
        ticks = (uint32)random_between(1, 2) * 30;
        game_begin_timed_maneuver(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, (OBJECT_CALLBACK){game_update_ship_task_approach, NULL, NULL});
        return;
    }
    if ((sint32)distance < (sint32)(model_radius + 15000))
    {
        turn_offset = random_between(1600, 2000);
        game_adjust_maneuver_offsets(turn_offset, random_between(40, 80));
    }
    else
    {
        yaw_jitter = random_signed_between(400, 1040);
        target_geometry.yaw += yaw_jitter;
        pitch_jitter = random_signed_between(240, 560);
        target_geometry.pitch += pitch_jitter;
    }
    ticks = (uint32)random_between(1, 2) * 30;
    yaw = target_geometry.yaw;
    pitch = target_geometry.pitch;
    maneuver_begin_yaw(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){game_check_ship_task_approach_target, NULL, NULL});
}

static void game_tick_timed_maneuver(GAME_OBJECT *object)
{
    uint32 ticks;
    OBJECT_CALLBACK maneuver_callback, completion_callback;
    FUNCTION_MARKER(0x800C9460, "GAME.OVL");
    maneuver_callback = object->maneuver;
    object_invoke(maneuver_callback, object);
    object->motion.turn[1] = (uint16)target_geometry.pitch;
    object->motion.turn[0] = (uint16)target_geometry.yaw;
    game_update_object_state(object);
    game_update_object_movement(object);
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0)
    {
        completion_callback = object->completion;
        object->update = completion_callback;
    }
}

void game_begin_timed_maneuver(GAME_OBJECT *object, uint32 ticks, OBJECT_CALLBACK completion, OBJECT_CALLBACK update)
{
    FUNCTION_MARKER(0x800C94DC, "GAME.OVL");
    object->action_timer = ticks;
    object->completion = completion;
    object->maneuver = update;
    object->update = (OBJECT_CALLBACK){game_tick_timed_maneuver, NULL, NULL};
    game_update_object_state(object);
}

void game_steer_to_target_offset(GAME_OBJECT *object, GAME_OBJECT *target, VECTOR *offset, uint32 compute_reverse)
{
    VECTOR world_offset, relative, local;
    GAME_OBJECT *player;
    uint32 distance, yaw_angle, pitch_angle, reverse_yaw_angle, reverse_pitch_angle, local_y, reverse_depth, yaw_mag, reverse_yaw_mag, pitch_mag, reverse_pitch_mag;
    FUNCTION_MARKER(0x8008355C, "GAME.OVL");
    ApplyMatrixLV(&target->rot, offset, &world_offset);
    relative.vx = target->motion.coords[0] - object->motion.coords[0] + world_offset.vx;
    relative.vy = target->motion.coords[1] - object->motion.coords[1] + world_offset.vy;
    relative.vz = target->motion.coords[2] - object->motion.coords[2] + world_offset.vz;
    distance = vector_len_approx(relative.vx, relative.vy, relative.vz);
    player = object_pool.player;
    target_geometry.distance = distance;
    if (object == player)
        ApplyMatrixLV(&object->rot, &relative, &local);
    else
        matrix_apply_transposed(&object->rot, &relative, &local);
    yaw_angle = ratan2(local.vx, local.vz);
    local_y = local.vy;
    target_geometry.yaw = yaw_angle;
    target_geometry.base_yaw = yaw_angle;
    pitch_angle = ratan2((sint32)(0 - local_y), (sint32)target_geometry.distance);
    target_geometry.pitch = pitch_angle;
    target_geometry.base_pitch = pitch_angle;
    if (compute_reverse << 16 != 0)
    {
        relative.vx = 0 - (uint32)relative.vx;
        relative.vy = 0 - (uint32)relative.vy;
        player = object_pool.player;
        relative.vz = 0 - (uint32)relative.vz;
        if (target == player)
            ApplyMatrixLV(&target->rot, &relative, &local);
        else
            matrix_apply_transposed(&target->rot, &relative, &local);
        reverse_yaw_angle = ratan2(local.vx, local.vz);
        local_y = local.vy;
        reverse_depth = local.vz;
        target_geometry.reverse_yaw = reverse_yaw_angle;
        if ((sint32)reverse_depth < 0)
            reverse_depth = 0 - reverse_depth;
        reverse_pitch_angle = ratan2((sint32)(0 - local_y), (sint32)reverse_depth);
        target_geometry.reverse_pitch = reverse_pitch_angle;
    }
    yaw_mag = target_geometry.base_yaw;
    pitch_mag = target_geometry.base_pitch;
    if ((sint32)yaw_mag < 0)
        yaw_mag = 0 - yaw_mag;
    target_geometry.yaw_mag = yaw_mag;
    reverse_yaw_mag = target_geometry.reverse_yaw;
    if ((sint32)pitch_mag < 0)
        pitch_mag = 0 - pitch_mag;
    target_geometry.pitch_mag = pitch_mag;
    reverse_pitch_mag = target_geometry.reverse_pitch;
    if ((sint32)reverse_yaw_mag < 0)
        reverse_yaw_mag = 0 - reverse_yaw_mag;
    if ((sint32)reverse_pitch_mag < 0)
        reverse_pitch_mag = 0 - reverse_pitch_mag;
    target_geometry.reverse_yaw_mag = reverse_yaw_mag;
    target_geometry.reverse_pitch_mag = reverse_pitch_mag;
}

void game_update_weapons_grid_delay(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 ticks;
    FUNCTION_MARKER(0x8009D360, "GAME.OVL");
    target = object->task_target.object;
    if (target->kind != 0)
    {
        if ((uint32)object->task_target.generation == (uint32)target->generation)
        {
            ticks = object->action.grid_delay - 1;
            object->action.grid_delay = ticks;
            if ((sint32)ticks > 0)
                return;
            target->systems.grid.mode = 1;
        }
    }
    object_mark_for_removal(object);
}

void game_reposition_cloaked_ship(GAME_OBJECT *object)
{
    GAME_OBJECT *candidate;
    uint32 model_idx, saved_x, saved_y, saved_z, flags, radius, scale_shift, attempt = 0, category_idx;
    uint32 distance, clear;
    sint16 categories[2] = {1, 3};
    FUNCTION_MARKER(0x800AAC84, "GAME.OVL");
    model_idx = object->model_idx;
    saved_x = object->motion.coords[0];
    saved_y = object->motion.coords[1];
    saved_z = object->motion.coords[2];
    flags = object->flags;
    XASSERT(model_idx < MODEL_CAPACITY);
    radius = model_table.recs[model_idx].radius;
    if (flags & 0x10)
    {
        scale_shift = object->render.scale_shift;
        if ((sint32)scale_shift < 0)
            scale_shift = 0 - scale_shift;
        radius <<= scale_shift & 31;
    }
    for (;;)
    {
        clear = 1;
        for (category_idx = 0; category_idx < 2; ++category_idx)
        {
            candidate = object_lookup(categories[category_idx]);
            while (candidate != NULL)
            {
                if (!(candidate->flags & 0x10))
                {
                    distance = vector_len_approx((sint32)(candidate->motion.coords[0] - object->motion.coords[0]), (sint32)(candidate->motion.coords[1] - object->motion.coords[1]), (sint32)(candidate->motion.coords[2] - object->motion.coords[2]));
                    target_geometry.distance = distance;
                    if ((sint32)distance < (sint32)radius)
                        clear = 0;
                }
                candidate = candidate->category_next;
            }
        }
        if (clear != 0)
            return;
        ++attempt;
        if ((sint32)attempt >= 10)
            return;
        object->motion.coords[0] = saved_x;
        object->motion.coords[1] = saved_y + 20000;
        object->motion.coords[2] = saved_z;
    }
}

static void game_tick_ship_task_delay(GAME_OBJECT *object)
{
    uint32 ticks;
    FUNCTION_MARKER(0x800A3A70, "GAME.OVL");
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

void game_move_ship_and_tick_task_delay(GAME_OBJECT *object)
{
    uint32 ticks;
    FUNCTION_MARKER(0x800A3A98, "GAME.OVL");
    game_update_object_movement(object);
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

void game_update_ship_task_wait(GAME_OBJECT *object)
{
    uint32 ticks;
    FUNCTION_MARKER(0x800A3AE0, "GAME.OVL");
    game_update_object_state(object);
    object->motion.acceleration.vx = 0;
    object->motion.acceleration.vy = 0;
    object->motion.acceleration.vz = 0;
    game_update_object_movement(object);
    ticks = object->action_timer;
    object->flags |= 0x2000;
    --ticks;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

static void game_update_ship_offset_follow_maneuver(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 speed, double_target_speed;
    FUNCTION_MARKER(0x800A461C, "GAME.OVL");
    target = object->task_target.object;
    speed = script_ships[object->identifier].speed;
    double_target_speed = target->motion.speed * 2;
    if ((sint32)speed < (sint32)double_target_speed)
        speed = double_target_speed;
    if (target == NULL)
        goto invalid_target;
    if ((uint32)target->generation != (uint32)object->task_target.generation)
        goto invalid_target;
    game_steer_to_target_offset(object, target, &object->task_offset, 0);
    if ((sint32)target_geometry.distance >= 20000)
        object->motion.desired_speed = speed;
    else
        object->motion.desired_speed = (sint32)(target_geometry.distance * speed) / 20000;
    if (frame_number + (object->generation - ((uint32)(((uint64)object->generation * 0x88888889) >> 32) >> 4) * 30 & 0xFFFF) == 4)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    if (target->motion.speed == 0 && (sint32)target_geometry.distance < 5000)
    {
        target_measure_angles(object, target, 0);
        object->motion.turn[1] = (uint16)(0 - target_geometry.pitch);
        object->motion.turn[0] = (uint16)(0 - target_geometry.yaw);
        game_update_object_state(object);
    }
    return;
invalid_target:
    object->tasks.cur = 123;
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

void game_begin_ship_offset_follow_maneuver(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 yaw, pitch;
    FUNCTION_MARKER(0x800A457C, "GAME.OVL");
    target = object->task_target.object;
    game_steer_to_target_offset(object, target, &object->task_offset, 0);
    yaw = target_geometry.yaw;
    pitch = target_geometry.pitch;
    object->motion.desired_speed = script_ships[object->identifier].speed;
    maneuver_begin_yaw(object, 30, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){game_update_ship_offset_follow_maneuver, NULL, NULL});
    object->action.range = target_geometry.distance;
    game_update_object_movement(object);
}

void game_update_ship_range_approach(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800A48F4, "GAME.OVL");
    target = object->task_target.object;
    if (target->kind == 0)
    {
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    }
    else
    {
        target_measure_angles(object, target, 1);
        object->motion.turn[1] = (uint16)target_geometry.pitch;
        object->motion.turn[0] = (uint16)target_geometry.yaw;
    }
    game_update_object_state(object);
    game_update_object_movement(object);
    if ((sint32)target_geometry.distance < (sint32)object->action.range)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    else
        game_tick_ship_task_delay(object);
}

void game_update_delayed_ship_behavior(GAME_OBJECT *object)
{
    GAME_OBJECT *player;
    uint32 ticks, player_generation, yaw, pitch;
    FUNCTION_MARKER(0x800A8400, "GAME.OVL");
    game_update_object_state(object);
    game_update_object_movement(object);
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks > 0)
        return;
    if (object->action.delayed_attack == 0)
    {
        if (object->flags & 0x10)
        {
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            if (object->systems.grid.mode == 2)
                object->systems.grid.mode = 1;
        }
        else
        {
            yaw = random_signed_between(80, 880);
            target_geometry.yaw = yaw;
            pitch = random_signed_between(40, 280);
            target_geometry.pitch = pitch;
            yaw = target_geometry.yaw;
            maneuver_begin_yaw(object, 30, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){NULL, NULL, object_noop});
        }
        return;
    }
    if (object->flags & 0x10)
        object->flags |= 0x10;
    player = object_pool.player;
    object->target.object = player;
    player_generation = player->generation;
    object->flags |= 0x10000000;
    object->on_contact = (OBJECT_CALLBACK){maneuver_handle_contact, NULL, NULL};
    object->update = (OBJECT_CALLBACK){maneuver_begin_alternate_tracking, NULL, NULL};
    object->target.generation = (uint16)player_generation;
}

void game_update_ship_point_approach(GAME_OBJECT *object)
{
    const MODEL_COLLISION *model_col;
    uint32 ticks, turn_yaw, turn_pitch, radius = 2500, model_idx, scale_shift;
    uint32 probe_dx, probe_dy;
    uint32 distance_x, distance_y, distance_z;
    uint32 axis, angle, quarter_radius, axis_offset, probe_angle, distance;
    uint32 speed, half_speed;
    FUNCTION_MARKER(0x800A3E38, "GAME.OVL");
    ticks = object->action.approach.delay - 1;
    object->action.approach.delay = ticks;
    if ((sint32)ticks <= 0)
    {
        target_set_relative_angles(object, object->task_coords[0] - object->motion.coords[0], object->task_coords[1] - object->motion.coords[1], object->task_coords[2] - object->motion.coords[2]);
        if (object->flags & 0x10)
        {
            model_idx = object->model_idx;
            scale_shift = object->render.scale_shift;
            XASSERT(model_idx < MODEL_CAPACITY);
            model_col = model_table.recs[model_idx].col;
            XASSERT(model_col != NULL);
            radius = model_col->radius;
            if ((sint32)scale_shift > 0)
                radius <<= scale_shift & 31;
            else
                radius = (sint32)radius >> ((0 - scale_shift) & 31);
            for (axis = 0; axis < 2; ++axis)
            {
                uint32 *axis_angle = axis == 0 ? &target_geometry.yaw : &target_geometry.pitch;
                angle = *axis_angle;
                if (angle == 0)
                    continue;
                quarter_radius = (sint32)radius / 4;
                axis_offset = (sint32)(object->rot.m[0][axis] * quarter_radius) >> 12;
                probe_dx = (sint32)angle < 0 ? object->task_coords[0] - object->motion.coords[0] + axis_offset : object->task_coords[0] - object->motion.coords[0] - axis_offset;
                axis_offset = (sint32)(object->rot.m[1][axis] * quarter_radius) >> 12;
                probe_dy = (sint32)angle < 0 ? object->task_coords[1] - object->motion.coords[1] + axis_offset : object->task_coords[1] - object->motion.coords[1] - axis_offset;
                axis_offset = (sint32)(object->rot.m[2][axis] * quarter_radius) >> 12;
                target_set_relative_angles(object, probe_dx, probe_dy, ((sint32)angle < 0 ? object->task_coords[2] - object->motion.coords[2] + axis_offset : object->task_coords[2] - object->motion.coords[2] - axis_offset));
                probe_angle = *axis_angle;
                if ((sint32)angle < 0 && (sint32)probe_angle < 0 || (sint32)angle > 0 && (sint32)probe_angle > 0)
                {
                    target_set_relative_angles(object, object->task_coords[0] - object->motion.coords[0], object->task_coords[1] - object->motion.coords[1], object->task_coords[2] - object->motion.coords[2]);
                }
                else
                {
                    *axis_angle = 0;
                }
            }
        }
        distance = target_geometry.distance;
        if ((sint32)distance < (sint32)((uint32)((sint32)radius >> 1) + 1000))
            goto point_reached;
        if ((sint32)object->action.approach.distance < (sint32)distance && (sint32)distance <= 49999)
        {
        point_reached:
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            object->action.approach.distance = 0xFFFFFFFF;
        }
        else
        {
            turn_yaw = target_geometry.yaw;
            turn_pitch = target_geometry.pitch;
            object->action.approach.distance = target_geometry.distance;
            object->motion.turn[2] = 0;
            object->motion.turn[0] = (uint16)turn_yaw;
            object->motion.turn[1] = (uint16)turn_pitch;
        }
        if (object->flags & 0x10)
        {
            if ((sint32)target_geometry.distance > 399999)
                object->action.approach.delay = 120;
            distance = target_geometry.distance;
            if ((sint32)distance > 200000)
                object->action.approach.delay = 8;
            else if ((sint32)distance > 100000)
                object->action.approach.delay = 2;
            else if ((sint32)distance > 50000)
                object->action.approach.delay = 1;
        }
        else
        {
            object->action.approach.delay = ((sint32)target_geometry.distance > 65535 ? 120u : ((sint32)(target_geometry.distance * 119) >> 16) + 1u);
        }
    }
    else
    {
        distance_x = object->task_coords[0] - object->motion.coords[0];
        if ((sint32)distance_x < 0)
            distance_x = 0 - distance_x;
        distance_y = object->task_coords[1] - object->motion.coords[1];
        if ((sint32)distance_y < 0)
            distance_y = 0 - distance_y;
        distance_z = object->task_coords[2] - object->motion.coords[2];
        if ((sint32)distance_z < 0)
            distance_z = 0 - distance_z;
        distance = vector_len_approx((sint32)distance_x, (sint32)distance_y, (sint32)distance_z);
        target_geometry.distance = distance;
        object->action.approach.distance = distance;
    }
    game_update_object_state(object);
    distance = target_geometry.distance;
    if ((sint32)distance > 32768)
    {
        speed = object->action.approach.baseline ? script_ships[object->identifier].alternate_speed : script_ships[object->identifier].speed;
    }
    else
    {
        speed = object->action.approach.baseline ? script_ships[object->identifier].alternate_speed : script_ships[object->identifier].speed;
        if (object->action.approach.retain_speed != 0)
        {
            half_speed = (sint32)speed >> 1;
            speed = half_speed + ((sint32)(distance * (speed - half_speed)) >> 15);
        }
        else
        {
            speed = (sint32)(distance * speed) >> 15;
        }
    }
    object->motion.desired_speed = speed;
    game_update_object_movement(object);
    game_tick_ship_task_delay(object);
}

void game_update_ship_random_point(GAME_OBJECT *object)
{
    COMBAT_CONTROL *control;
    uint32 waypoint_offset, yaw, pitch, roll;
    uint32 speed, ticks;
    FUNCTION_MARKER(0x800AAE44, "GAME.OVL");
    control = &object->control;
    if (control->waypoint.x == 0)
    {
        waypoint_offset = random_signed_between(1, 25000);
        control->waypoint.x = object->task_coords[0] + waypoint_offset;
        waypoint_offset = random_signed_between(1, 25000);
        control->waypoint.y = object->task_coords[1] + waypoint_offset;
        waypoint_offset = random_signed_between(1, 25000);
        control->waypoint.z = object->task_coords[2] + waypoint_offset;
    }
    target_set_relative_angles(object, control->waypoint.x - object->motion.coords[0], control->waypoint.y - object->motion.coords[1], control->waypoint.z - object->motion.coords[2]);
    pitch = target_geometry.pitch;
    object->motion.turn[0] = (uint16)target_geometry.yaw;
    yaw = (sint32)(sint16)object->motion.turn[0];
    object->motion.turn[1] = (uint16)pitch;
    roll = 0;
    if ((sint32)((sint32)yaw < 0 ? 0 - yaw : yaw) < 32)
    {
        pitch = (sint32)(sint16)(uint16)pitch;
        if ((sint32)((sint32)pitch < 0 ? 0 - pitch : pitch) < 32)
            roll = 32;
    }
    object->motion.turn[2] = (uint16)roll;
    speed = script_ships[object->identifier].speed;
    if ((sint32)target_geometry.distance <= 10000)
        speed = (sint32)(target_geometry.distance * speed) / 10000;
    object->motion.desired_speed = speed;
    if ((sint32)control->prev_distance < (sint32)target_geometry.distance && control->prev_distance != 0)
        control->waypoint.x = 0;
    control->prev_distance = target_geometry.distance;
    game_update_object_state(object);
    game_update_object_movement(object);
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

void game_update_drifting_object(GAME_OBJECT *object)
{
    OBJECT_CALLBACK remove_callback;
    uint32 yaw, pitch, roll, vx, vy, vz, x, turn_left, effect_left, axis, cur_angle, target_angle, age;
    FUNCTION_MARKER(0x800AB8A0, "GAME.OVL");
    yaw = object->action.drift.angle[0];
    pitch = object->action.drift.angle[1];
    roll = object->action.drift.angle[2];
    vy = object->motion.acceleration.vy;
    object->motion.angles[OBJECT_YAW] = yaw;
    x = object->motion.coords[0];
    object->motion.angles[OBJECT_ROLL] = roll;
    vx = object->motion.acceleration.vx;
    object->motion.angles[OBJECT_PITCH] = pitch;
    object->motion.coords[0] = x + vx;
    object->motion.coords[1] += vy;
    turn_left = object->action.drift.turn_ticks - 1;
    object->motion.coords[2] += object->motion.acceleration.vz;
    object->action.drift.turn_ticks = turn_left;
    if ((sint32)turn_left <= 0)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            cur_angle = object->action.drift.angle[axis];
            target_angle = object->action.drift.target[axis];
            if (cur_angle != target_angle)
                object->action.drift.angle[axis] = cur_angle + ((sint32)target_angle < 0 ? (uint32)-1 : 1);
        }
        object->action.drift.turn_ticks = 120;
    }
    effect_left = object->action.drift.effect_ticks - 1;
    object->action.drift.effect_ticks = effect_left;
    if ((sint32)effect_left <= 0)
    {
        object->action.drift.effect_ticks = 20;
        vz = object->motion.acceleration.vz;
        object->motion.acceleration.vx = ((uint32)object->motion.acceleration.vx) + ((uint32)(sint32)(sint16)object->drift_step[0]);
        vy = object->motion.acceleration.vy;
        object->motion.acceleration.vz = vz + ((sint16)object->drift_step[2]);
        object->motion.acceleration.vy = vy + ((sint16)object->drift_step[1]);
    }
    age = object->action_timer + 1;
    object->action_timer = age;
    if ((sint32)age >= 1350)
    {
        remove_callback = object->remove;
        object->shield = 0;
        object->hull = 0;
        object->motion.acceleration.vz = 0;
        object->motion.acceleration.vy = 0;
        object->motion.acceleration.vx = 0;
        object->motion.vel.z = 0;
        object->motion.vel.y = 0;
        object->motion.vel.x = 0;
        object_invoke(remove_callback, object);
    }
}
