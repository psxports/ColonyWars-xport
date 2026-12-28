#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static const sint32 lod_10_40k_150k[] = {10, 40000, 150000, -1};

uint32 target_set_relative_angles(GAME_OBJECT *object, uint32 x, uint32 y, uint32 z)
{
    VECTOR relative, local;
    GAME_OBJECT *player;
    uint32 distance, yaw, pitch, vertical, depth;
    FUNCTION_MARKER(0x80083988, "GAME.OVL");
    relative.vx = x;
    relative.vy = y;
    relative.vz = z;
    distance = vector_len_approx((sint32)x, (sint32)y, (sint32)z);
    player = object_pool.player;
    target_geometry.distance = distance;
    if (object == player)
        ApplyMatrixLV(&object->rot, &relative, &local);
    else
        matrix_apply_transposed(&object->rot, &relative, &local);
    yaw = ratan2(local.vx, local.vz);
    vertical = local.vy;
    depth = local.vz;
    target_geometry.yaw = yaw;
    target_geometry.base_yaw = yaw;
    if ((sint32)depth < 0)
        depth = 0 - depth;
    pitch = ratan2((sint32)(0 - vertical), (sint32)depth);
    yaw = target_geometry.base_yaw;
    target_geometry.pitch = pitch;
    target_geometry.base_pitch = pitch;
    if ((sint32)pitch < 0)
        pitch = 0 - pitch;
    target_geometry.pitch_mag = pitch;
    if ((sint32)yaw < 0)
        yaw = 0 - yaw;
    target_geometry.yaw_mag = yaw;
    return pitch;
}

static void maneuver_update_timed(GAME_OBJECT *object)
{
    uint32 timer;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800C9774, "GAME.OVL");
    callback = object->maneuver;
    object_invoke(callback, object);
    game_update_object_state(object);
    game_update_object_movement(object);
    timer = object->action_timer - 1;
    object->action_timer = timer;
    if ((sint32)timer <= 0)
        object->update = object->completion;
}

void maneuver_begin_yaw(GAME_OBJECT *object, uint32 ticks, OBJECT_CALLBACK completion, uint32 yaw, uint32 pitch, OBJECT_CALLBACK update)
{
    FUNCTION_MARKER(0x800C97D8, "GAME.OVL");
    object->action_timer = ticks;
    object->completion = completion;
    object->motion.turn[0] = (uint16)yaw;
    object->motion.turn[2] = 0;
    object->update = (OBJECT_CALLBACK){maneuver_update_timed, NULL, NULL};
    object->motion.turn[1] = (uint16)pitch;
    object->maneuver = update;
    game_update_object_state(object);
}

static void maneuver_begin_roll(GAME_OBJECT *object, uint32 ticks, OBJECT_CALLBACK completion, uint32 roll, uint32 pitch, OBJECT_CALLBACK update)
{
    FUNCTION_MARKER(0x800C9820, "GAME.OVL");
    object->action_timer = ticks;
    object->completion = completion;
    object->motion.turn[0] = 0;
    object->motion.turn[2] = (uint16)roll;
    object->update = (OBJECT_CALLBACK){maneuver_update_timed, NULL, NULL};
    object->motion.turn[1] = (uint16)pitch;
    object->maneuver = update;
    game_update_object_state(object);
}

static uint32 maneuver_update_heading_bias(GAME_OBJECT *object, uint32 heading)
{
    MANEUVER_TRACKING *tracking;
    uint32 angle, updated_bias;
    sint32 bias = 0, limit, cur_bias;
    FUNCTION_MARKER(0x800DA41C, "GAME.OVL");
    tracking = &object->tracking;
    if ((sint32)heading < 80 && (sint32)target_geometry.pitch_mag < 80)
    {
        bias = 2;
    }
    else
    {
        angle = ratan2(11000, (sint32)target_geometry.distance);
        if ((sint32)angle < 0)
            angle = 0 - angle;
        limit = (sint16)angle;
        if ((sint32)target_geometry.yaw_mag < limit && (sint32)target_geometry.pitch_mag < limit)
            ++bias;
    }
    if ((sint32)target_geometry.reverse_yaw_mag < 80 && (sint32)target_geometry.reverse_pitch_mag < 80)
    {
        bias -= 2;
    }
    else
    {
        angle = ratan2(11000, (sint32)target_geometry.distance);
        if ((sint32)angle < 0)
            angle = 0 - angle;
        limit = (sint16)angle;
        if ((sint32)target_geometry.reverse_yaw_mag < limit && (sint32)target_geometry.reverse_pitch_mag < limit)
            --bias;
    }
    if ((sint16)bias == 0)
    {
        cur_bias = (sint16)tracking->bias;
        if (cur_bias > 0)
            tracking->bias = (uint16)((uint32)cur_bias - 1);
        else if (cur_bias < 0)
            tracking->bias = (uint16)((uint32)cur_bias + 1);
        tracking->bias_ticks = (uint16)(tracking->bias_ticks - 1);
    }
    else
    {
        if (((uint32)(sint32)(sint16)tracking->prev_bias & 0x8000) != ((uint32)(uint16)bias & 0x8000))
            tracking->bias_ticks = 0;
        tracking->bias = (uint16)(tracking->bias + (uint32)bias);
        tracking->bias_ticks = (uint16)(tracking->bias_ticks + 1);
        cur_bias = (sint16)tracking->bias;
        if (cur_bias >= 451)
            tracking->bias = 450;
        else if (cur_bias < -450)
            tracking->bias = (uint16)-450;
    }
    updated_bias = tracking->bias;
    tracking->prev_bias = (uint16)updated_bias;
    return updated_bias;
}

static uint32 maneuver_update_bias(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800DA414, "GAME.OVL");
    return maneuver_update_heading_bias(object, target_geometry.yaw_mag);
}

static void maneuver_update_contact_angles(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 heading;
    FUNCTION_MARKER(0x800DA150, "GAME.OVL");
    target = object->contact.object;
    if (target == NULL)
    {
        object->action_timer = 1;
        return;
    }
    maneuver_update_bias(object);
    target_measure_angles(object, target, 0);
    heading = target_geometry.yaw;
    if ((sint32)heading < 0)
        heading = 0 - heading;
    if ((sint32)heading >= 1281)
    {
        object->motion.turn[0] = 0;
        object->motion.turn[1] = 0;
        object->motion.turn[2] = 0;
    }
    if ((target->flags & 16) != 0)
    {
        object->motion.turn[0] = (uint16)(0 - target_geometry.yaw);
        object->motion.turn[1] = (uint16)(0 - target_geometry.pitch);
    }
}

void maneuver_handle_contact(GAME_OBJECT *object)
{
    GAME_OBJECT *target, *threat;
    uint32 heading, quarter_speed, yaw, pitch, dx, dy;
    sint32 turn_choice, angle_offset;
    FUNCTION_MARKER(0x800D9D90, "GAME.OVL");
    target = object->contact.object;
    if ((target->flags & 16) != 0 && object->target.object == target)
    {
        object->prev_contact.object = NULL;
        return;
    }
    threat = object->incoming.object;
    if (threat != NULL && threat->target.object == object)
        weapons_try_decoy(object);
    target_measure_angles(object, target, 1);
    heading = target_geometry.yaw_mag;
    if ((sint32)heading >= 1025 && (sint32)object->motion.speed >= 25601)
        return;
    quarter_speed = (sint32)script_ships[object->identifier].speed >> 2;
    object->motion.desired_speed = (quarter_speed << 1) + quarter_speed;
    if ((target->flags & 16) != 0)
    {
        target_geometry.yaw = 0 - target_geometry.yaw;
        target_geometry.pitch = 0 - target_geometry.pitch;
        if (random_between(0, 1) == 0)
        {
            angle_offset = random_signed_between(1680, 2000);
            target_geometry.yaw = target_geometry.yaw + angle_offset & 0xFFF;
            angle_offset = random_signed_between(40, 80);
        }
        else
        {
            angle_offset = random_signed_between(40, 80);
            target_geometry.yaw = target_geometry.yaw + angle_offset & 0xFFF;
            angle_offset = random_signed_between(1520, 2000);
        }
        target_geometry.pitch = target_geometry.pitch + angle_offset & 0xFFF;
        goto target_maneuver_begin;
    }
    if ((sint32)heading < 256 && (sint32)target_geometry.pitch_mag < 256 && (sint32)target_geometry.reverse_yaw_mag >= 1521 && (sint32)target_geometry.distance >= 3001)
    {
        object->motion.desired_speed = (sint32)target->motion.desired_speed >> 1;
        goto target_maneuver_begin;
    }
    if ((sint32)target_geometry.reverse_pitch_mag >= 1521 && (sint32)target_geometry.reverse_yaw_mag >= 1521)
    {
        object->motion.desired_speed = (sint32)target->motion.desired_speed >= 25601 ? target->motion.desired_speed - 2560 : target->motion.desired_speed;
        return;
    }
    if ((sint32)target->motion.desired_speed > 0)
    {
        dx = target->motion.coords[0] - ((uint32)target->motion.acceleration.vx) * 3000;
        dx -= object->motion.coords[0];
        dy = target->motion.coords[1] - ((uint32)target->motion.acceleration.vy) * 3000;
        dy -= object->motion.coords[1];
        target_set_relative_angles(object, dx, dy, target->motion.coords[2] - ((uint32)target->motion.acceleration.vz) * 3000 - object->motion.coords[2]);
    }
    else
    {
        angle_offset = random_signed_between(800, 1200);
        target_geometry.pitch = target_geometry.pitch + angle_offset & 0xFFF;
    }
target_maneuver_begin:
    turn_choice = random_between(0, 100);
    yaw = target_geometry.yaw;
    pitch = target_geometry.pitch;
    if (turn_choice < 50)
        maneuver_begin_yaw(object, 60, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){maneuver_update_contact_angles, NULL, NULL});
    else
        maneuver_begin_roll(object, 60, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){maneuver_update_contact_angles, NULL, NULL});
}

static void maneuver_refresh_target(GAME_OBJECT *object)
{
    MANEUVER_TRACKING *tracking;
    GAME_OBJECT *target, *threat;
    uint32 yaw, pitch, distance, reverse_yaw, target_x, target_y, target_z, ship_x, ship_y, ship_z, reverse_pitch;
    sint32 refresh;
    FUNCTION_MARKER(0x800DA640, "GAME.OVL");
    tracking = &object->tracking;
    target = object->target.object;
    if (target->kind == 0)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    tracking->refresh_ticks = (uint16)(tracking->refresh_ticks - 1);
    refresh = 0;
    if ((sint32)((uint32)(sint32)(sint16)tracking->refresh_ticks) <= 0)
    {
        target = object->target.object;
        refresh = target->kind != 0;
    }
    if (refresh != 0)
    {
        target_measure_angles(object, target, 1);
        pitch = target_geometry.pitch;
        distance = target_geometry.distance;
        reverse_yaw = target_geometry.reverse_yaw;
        object->motion.aim_yaw = (uint16)target_geometry.yaw;
        object->motion.aim_pitch = (uint16)pitch;
        object->target_distance = distance;
        tracking->reverse_yaw = (uint16)reverse_yaw;
        tracking->reverse_pitch = (uint16)target_geometry.reverse_pitch;
        tracking->refresh_ticks = (uint16)((uint32)((sint32)distance > 79999 ? 3 : (sint32)distance > 49999 ? 2 : 1));
        maneuver_update_bias(object);
    }
    else
    {
        target = object->target.object;
        pitch = (sint32)(sint16)object->motion.aim_pitch;
        yaw = (sint32)(sint16)object->motion.aim_yaw;
        ship_x = object->motion.coords[0];
        target_x = target->motion.coords[0];
        target_geometry.base_pitch = pitch;
        target_geometry.pitch = pitch;
        target_y = target->motion.coords[1];
        target_geometry.base_yaw = yaw;
        target_geometry.yaw = yaw;
        ship_y = object->motion.coords[1];
        target_z = target->motion.coords[2];
        ship_z = object->motion.coords[2];
        reverse_pitch = (sint32)(sint16)tracking->reverse_pitch;
        target_geometry.reverse_yaw = ((sint32)(sint16)tracking->reverse_yaw);
        target_geometry.reverse_pitch = reverse_pitch;
        distance = vector_len_approx((sint32)(target_x - ship_x), (sint32)(target_y - ship_y), (sint32)(target_z - ship_z));
        target_geometry.distance = distance;
        object->target_distance = distance;
    }
    target = object->target.object;
    target_measure_angles(object, target, 1);
    target = object->target.object;
    if ((sint32)target_geometry.distance < (sint32)(uint32)((target->flags & 16) != 0 ? 180000 : 40000))
        weapons_engage_target(object);
    threat = object->incoming.object;
    if (threat != NULL && threat->target.object == object)
        weapons_try_decoy(object);
}

static uint32 maneuver_update_follow_roll(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 roll_angle, ticks_left, speed, min_speed;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800C9510, "GAME.OVL");
    callback = object->maneuver;
    object_invoke(callback, object);
    target = object->target.object;
    speed = target->motion.speed;
    if ((sint32)target_geometry.distance < 12000)
        speed = (sint32)((speed << 3) - speed) >> 3;
    object->motion.desired_speed = speed;
    min_speed = script_ships[object->identifier].speed;
    min_speed <<= 1;
    if ((sint32)object->motion.desired_speed < (sint32)min_speed)
        object->motion.desired_speed = min_speed;
    if ((sint32)object->action_timer < 6)
    {
        roll_angle = object->action.roll.cur;
        roll_angle = game_reduce_without_sign_change((sint32)roll_angle, 10);
        object->action.roll.cur = roll_angle;
    }
    else
    {
        if ((sint32)((sint32)object->action.roll.cur < 0 ? 0 - object->action.roll.cur : object->action.roll.cur) < (sint32)((sint32)object->action.roll.target < 0 ? 0 - object->action.roll.target : object->action.roll.target))
        {
            object->action.roll.cur += object->action.roll.step;
        }
    }
    if ((sint32)target_geometry.yaw_mag < 176 && (sint32)target_geometry.pitch_mag < 176)
    {
        roll_angle = object->action.roll.cur;
        object->motion.angles[OBJECT_ROLL] = roll_angle;
    }
    ticks_left = object->action_timer - 1;
    object->action_timer = ticks_left;
    if ((sint32)ticks_left > 0)
    {
        object->motion.turn[1] = (uint16)target_geometry.pitch;
        object->motion.turn[0] = (uint16)target_geometry.yaw;
    }
    else
    {
        object->update = object->completion;
    }
    game_update_object_state(object);
    return game_update_object_movement(object);
}

static sint32 maneuver_begin_follow_roll(GAME_OBJECT *object, uint32 ticks, OBJECT_CALLBACK completion, OBJECT_CALLBACK update)
{
    uint32 speed_threshold, target_roll, step;
    FUNCTION_MARKER(0x800C96B8, "GAME.OVL");
    object->action_timer = ticks;
    object->completion = completion;
    object->maneuver = update;
    object->update = (OBJECT_CALLBACK){NULL, maneuver_update_follow_roll, NULL};
    game_update_object_state(object);
    speed_threshold = script_ships[object->identifier].speed;
    speed_threshold = (sint32)speed_threshold >> 2;
    speed_threshold *= 3;
    if ((sint32)object->motion.speed < (sint32)speed_threshold)
        target_roll = random_signed_between(60, 80);
    else
        target_roll = random_signed_between(100, 130);
    object->action.roll.target = target_roll;
    target_roll = object->action.roll.target;
    object->action.roll.cur = 0;
    step = (sint32)target_roll < 0 ? (uint32)-10 : 10;
    object->action.roll.step = step;
    return (sint32)step;
}

static uint32 maneuver_update_four_phase_turn(GAME_OBJECT *object)
{
    uint32 speed, phase_ticks, pitch_step, turn_ticks, turn_duration;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800C9940, "GAME.OVL");
    callback = object->maneuver;
    object_invoke(callback, object);
    if (object->action.turn.phase == 1 || object->action.turn.phase == 3)
    {
        object->motion.desired_speed = script_ships[object->identifier].speed;
        if (object->action.turn.remaining != 0)
        {
            object->action.turn.remaining -= 1;
            pitch_step = object->action.turn.angle;
            turn_ticks = object->action.turn.remaining;
            object->motion.angles[OBJECT_PITCH] = pitch_step;
            if (turn_ticks == 0)
            {
                turn_duration = math_divide_checked(2048, ((sint32)object->action.turn.angle < 0 ? 0 - object->action.turn.angle : object->action.turn.angle));
                object->action_timer = 60;
                object->action.turn.phase += 1;
                object->action.turn.remaining = turn_duration;
            }
        }
    }
    else if (object->action.turn.phase == 2)
    {
        phase_ticks = object->action_timer;
        speed = script_ships[object->identifier].alternate_speed;
        phase_ticks -= 1;
        object->action_timer = phase_ticks;
        object->motion.desired_speed = speed;
        if ((sint32)phase_ticks <= 0)
        {
            object->action_timer = 30;
            object->action.turn.phase += 1;
        }
    }
    else if (object->action.turn.phase == 4)
    {
        phase_ticks = object->action_timer;
        speed = script_ships[object->identifier].speed;
        phase_ticks -= 1;
        object->action_timer = phase_ticks;
        object->motion.desired_speed = speed;
        if ((sint32)phase_ticks <= 0)
        {
            object->update = object->completion;
        }
    }
    game_update_object_state(object);
    return game_update_object_movement(object);
}

static sint32 maneuver_begin_four_phase_turn(GAME_OBJECT *object, OBJECT_CALLBACK completion)
{
    uint32 pitch_step, duration;
    FUNCTION_MARKER(0x800C9AEC, "GAME.OVL");
    object->completion = completion;
    object->update = (OBJECT_CALLBACK){NULL, maneuver_update_four_phase_turn, NULL};
    object->motion.turn[0] = 0;
    object->motion.turn[1] = 0;
    object->motion.turn[2] = 0;
    pitch_step = random_signed_between(45, 60);
    duration = math_divide_checked(2048, ((sint32)pitch_step < 0 ? 0 - pitch_step : pitch_step));
    object->action.turn.angle = pitch_step;
    object->action.turn.phase = 1;
    object->action.turn.remaining = duration;
    return 1;
}

static uint32 maneuver_update_roll_transition(GAME_OBJECT *object)
{
    uint32 remaining, roll_step, roll_ticks, speed;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800C9B84, "GAME.OVL");
    callback = object->maneuver;
    object_invoke(callback, object);
    if (object->action.turn.phase == 1)
    {
        object->action.turn.remaining -= 1;
        roll_step = object->action.turn.angle;
        roll_ticks = object->action.turn.remaining;
        object->motion.angles[OBJECT_ROLL] = roll_step;
        if (roll_ticks == 0)
        {
            object->motion.turn[1] = 2048;
            object->action.turn.phase += 1;
            object->action_timer = ((uint32)random_between(1, 2)) * 30;
        }
    }
    else
    {
        remaining = object->action_timer;
        speed = script_ships[object->identifier].alternate_speed;
        remaining -= 1;
        object->action_timer = remaining;
        object->motion.desired_speed = speed;
        if ((sint32)remaining <= 0)
        {
            object->update = object->completion;
        }
    }
    game_update_object_state(object);
    return game_update_object_movement(object);
}

static sint32 maneuver_begin_roll_transition(GAME_OBJECT *object, OBJECT_CALLBACK completion)
{
    uint32 roll_span, transition_speed, step_mag, duration;
    FUNCTION_MARKER(0x800C9C74, "GAME.OVL");
    object->completion = completion;
    object->update = (OBJECT_CALLBACK){NULL, maneuver_update_roll_transition, NULL};
    object->motion.turn[0] = 0;
    object->motion.turn[1] = 0;
    object->motion.turn[2] = 0;
    object->action.turn.angle = random_signed_between(30, 45);
    roll_span = random_between(1024, 1440);
    step_mag = object->action.turn.angle;
    if ((sint32)step_mag < 0)
        step_mag = 0 - step_mag;
    duration = math_divide_checked(roll_span, step_mag);
    object->action.turn.phase = 1;
    object->action.turn.remaining = duration;
    transition_speed = (sint32)(script_ships[object->identifier].speed * 3) >> 2;
    object->motion.desired_speed = transition_speed;
    return (sint32)transition_speed;
}

static void maneuver_start_ai_mode(GAME_OBJECT *object, OBJECT_CALLBACK update, uint32 ticks)
{
    uint32 flags, speed, yaw, pitch, angle_offset, turn_rate;
    FUNCTION_MARKER(0x800C9D50, "GAME.OVL");
    switch ((object->action_state))
    {
        case 1:
            game_begin_timed_maneuver(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, update);
            break;
        case 3:
            angle_offset = random_signed_between(240, 640);
            target_geometry.yaw += angle_offset;
            angle_offset = random_signed_between(240, 640);
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            pitch += angle_offset;
            flags = object->flags;
            speed = script_ships[object->identifier].alternate_speed;
            target_geometry.pitch = pitch;
            object->flags = flags | 0x2000;
            object->motion.desired_speed = speed + 400;
            maneuver_begin_yaw(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, update);
            break;
        case 4:
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            maneuver_begin_yaw(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, update);
            break;
        case 5:
            object->flags |= 0x2000;
            object->motion.desired_speed = script_ships[object->identifier].speed;
            object->motion.turn_rate = script_ships[object->identifier].turn_rate;
            maneuver_begin_four_phase_turn(object, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL});
            break;
        case 6:
            maneuver_begin_follow_roll(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, update);
            break;
        case 7:
            yaw = target_geometry.yaw;
            speed = script_ships[object->identifier].alternate_speed;
            object->flags |= 0x2000;
            pitch = target_geometry.pitch;
            object->motion.desired_speed = speed + 50;
            maneuver_begin_yaw(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, update);
            break;
        case 8:
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            object->flags |= 0x2000;
            maneuver_begin_yaw(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, update);
            break;
        case 9:
            object->motion.desired_speed = script_ships[object->identifier].speed;
            turn_rate = script_ships[object->identifier].turn_rate;
            turn_rate = (uint32)(((sint16)turn_rate) >> 2) * 5;
            object->motion.turn_rate = (uint16)turn_rate;
            maneuver_begin_roll_transition(object, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL});
            break;
        default:
            diagnostic_report(object->action_state, 0x80075F30, 0x80075F48);
            break;
    }
}

/* Canonical callback admission keeps table indices in 0..2 */
static void maneuver_track_target(GAME_OBJECT *object)
{
    MANEUVER_TRACKING *tracking;
    static const sint16 offset_ranges[3][2] = {
        {4,  8 },
        {8,  12},
        {12, 18},
    };
    static const uint16 turn_rate_incs[3] = {0, 40, 110};
    GAME_OBJECT *contact_object;
    GAME_OBJECT *target;
    uint32 tracking_yaw, base_turn_rate, roll, yaw, pitch, next_mode;
    uint32 roll_ticks_left, offset_ticks_left, yaw_offset, refresh_left;
    uint32 bias_ticks_left, min_speed, roll_mag, pitch_offset, maneuver_ticks;
    OBJECT_CALLBACK callback;
    sint32 skill, tracking_choice, roll_limit;
    sint32 next_yaw_offset, next_pitch_offset, maneuver_choice;
    FUNCTION_MARKER(0x800DA8BC, "GAME.OVL");
    tracking = &object->tracking;
    callback = object->maneuver;
    target = object->target.object;
    object_invoke(callback, object);
    tracking_choice = random_between(0, 1000);
    roll_ticks_left = tracking->roll_ticks;
    gameplay_scratch = tracking_choice;
    if ((sint32)roll_ticks_left <= 0)
    {
        if (tracking_choice >= 751 && (sint16)tracking->offset_ticks == 0)
        {
            object->action_state = 666;
            object->action.tracking.roll_step = 10;
            object->action.tracking.roll = 0;
            roll_limit = random_signed_between(50, 120);
            object->action.tracking.roll_limit = roll_limit;
            if (roll_limit < 0)
                object->action.tracking.roll_step = 0 - object->action.tracking.roll_step;
        }
        else
        {
            object->action_state = 667;
        }
        tracking->roll_ticks = random_between(10, 30);
    }
    else
    {
        tracking->roll_ticks = roll_ticks_left - 1;
    }
    skill = (sint16)object->intelligence;
    tracking_yaw = target_geometry.yaw;
    object->motion.turn[skill == 0 ? OBJECT_ROLL : OBJECT_YAW] = (uint16)tracking_yaw;
    contact_object = object->contact.object;
    object->motion.turn[1] = (uint16)target_geometry.pitch;
    if (contact_object)
        goto speed_ready;
    if ((sint32)target_geometry.distance > 40000)
        goto maximum_speed;
    if ((sint32)target_geometry.distance >= 21001)
    {
        object->motion.desired_speed = script_ships[object->identifier].speed;
        goto speed_ready;
    }
    if ((sint32)target_geometry.yaw_mag >= 801)
    {
        min_speed = (sint32)script_ships[object->identifier].speed >> 2;
        min_speed *= 3;
        if ((sint32)object->motion.desired_speed < (sint32)min_speed)
            object->motion.desired_speed = min_speed;
        skill = (sint16)object->intelligence;
        base_turn_rate = script_ships[object->identifier].turn_rate;
        if ((uint32)skill < 3)
            object->motion.turn_rate = (uint16)(base_turn_rate + turn_rate_incs[skill]);
        else
            object->motion.turn_rate = (uint16)base_turn_rate;
        goto speed_ready;
    }
    if ((sint32)target_geometry.yaw_mag < 240)
    {
        object->motion.desired_speed = target->motion.desired_speed;
        goto speed_ready;
    }
maximum_speed:;
    object->motion.desired_speed = script_ships[object->identifier].alternate_speed;
speed_ready:;
    min_speed = (sint32)script_ships[object->identifier].speed >> 1;
    if ((sint32)object->motion.desired_speed < (sint32)min_speed)
        object->motion.desired_speed = min_speed;
    game_update_object_state(object);
    game_update_object_movement(object);
    if (object->action_state == 666)
    {
        if ((sint32)tracking->roll_ticks < 5)
        {
            object->action.tracking.roll = game_reduce_without_sign_change((sint32)object->action.tracking.roll, 10);
        }
        else
        {
            roll_mag = object->action.tracking.roll_limit;
            roll_mag = (sint32)roll_mag < 0 ? 0 - roll_mag : roll_mag;
            if ((sint32)((sint32)object->action.tracking.roll < 0 ? 0 - object->action.tracking.roll : object->action.tracking.roll) < (sint32)roll_mag)
                object->action.tracking.roll += object->action.tracking.roll_step;
        }
        roll = object->motion.angles[OBJECT_ROLL];
        object->motion.angles[OBJECT_ROLL] = roll + object->action.tracking.roll;
    }
    offset_ticks_left = (sint32)(sint16)tracking->offset_ticks;
    if (offset_ticks_left == 0)
    {
        if ((sint32)gameplay_scratch >= 14)
        {
            if ((sint32)target_geometry.yaw_mag < 1681)
                goto maneuver_selection;
            if ((sint32)target_geometry.reverse_yaw_mag >= 280)
                goto maneuver_selection;
            if ((sint32)target_geometry.pitch_mag >= 280)
                goto maneuver_selection;
            if ((sint32)gameplay_scratch >= 25)
                goto maneuver_selection;
        }
        tracking->offset_ticks = (uint16)random_between(30, 90);
        skill = (sint16)object->intelligence;
    }
    else
    {
        tracking->offset_ticks = (uint16)(offset_ticks_left - 1);
        yaw = object->motion.angles[OBJECT_YAW];
        yaw_offset = object->action.tracking.yaw_offset;
        pitch_offset = object->action.tracking.pitch_offset;
        object->motion.angles[OBJECT_YAW] = yaw + yaw_offset;
        pitch = object->motion.angles[OBJECT_PITCH];
        refresh_left = object->action.tracking.offset_refresh_ticks - 1;
        object->motion.angles[OBJECT_PITCH] = pitch + pitch_offset;
        object->action.tracking.offset_refresh_ticks = refresh_left;
        if ((sint32)refresh_left > 0)
            goto maneuver_selection;
        skill = (sint16)object->intelligence;
    }
    object->action.tracking.offset_refresh_ticks = 12;
    if ((uint32)skill < 3)
        next_yaw_offset = random_signed_between(offset_ranges[skill][0], offset_ranges[skill][1]);
    else
        next_yaw_offset = random_signed_between(0, 0);
    skill = (sint16)object->intelligence;
    object->action.tracking.yaw_offset = next_yaw_offset;
    if ((uint32)skill < 3)
        next_pitch_offset = random_signed_between(offset_ranges[skill][0], offset_ranges[skill][1]);
    else
        next_pitch_offset = random_signed_between(0, 0);
    object->action.tracking.pitch_offset = next_pitch_offset;
maneuver_selection:
    if (object->action_state == 666)
        return;
    maneuver_choice = random_between(0, 100);
    bias_ticks_left = (sint32)(sint16)tracking->bias_ticks;
    gameplay_scratch = maneuver_choice;
    if ((sint32)bias_ticks_left < -75 && maneuver_choice < 15)
    {
        tracking->bias_ticks = 0;
        object->motion.desired_speed = script_ships[object->identifier].alternate_speed;
        object->action_state = 4;
        maneuver_ticks = random_between(60, 150);
        goto start_maneuver;
    }
    if ((sint16)tracking->bias >= 301 && (sint32)target_geometry.reverse_yaw_mag >= 1601)
    {
        next_mode = 9;
        goto immediate_maneuver;
    }
    if ((sint32)target_geometry.yaw_mag >= 1681 && (sint32)target_geometry.pitch_mag < 240 && (sint32)target_geometry.reverse_yaw_mag >= 1681 && (sint32)target_geometry.distance >= 26001)
    {
        if ((sint32)gameplay_scratch >= 50)
            return;
        next_mode = 5;
        goto immediate_maneuver;
    }
    if ((object->flags & 0x100000) != 0 && (sint32)target_geometry.yaw_mag < 176 && (sint32)target_geometry.pitch_mag < 176)
    {
        object->action_state = (sint32)gameplay_scratch < 40 ? 6 : 1;
        maneuver_ticks = random_between(20, 60);
        goto start_maneuver;
    }
    if ((sint32)target_geometry.yaw_mag < 1601)
        return;
    if ((sint32)target_geometry.pitch_mag >= 160)
        return;
    if ((sint32)target_geometry.reverse_yaw_mag >= 120)
        return;
    skill = (sint16)object->intelligence;
    if (skill == 2 && (sint32)gameplay_scratch < 8)
    {
        next_mode = 5;
        goto immediate_maneuver;
    }
    if (skill != 1)
        return;
    if ((sint32)gameplay_scratch >= 4)
        return;
    next_mode = 5;
immediate_maneuver:
    object->action_state = next_mode;
    maneuver_ticks = 0;
start_maneuver:
    maneuver_start_ai_mode(object, (OBJECT_CALLBACK){maneuver_refresh_target, NULL, NULL}, maneuver_ticks);
}

static uint32 maneuver_init_tracking(GAME_OBJECT *object)
{
    MANEUVER_TRACKING *tracking;
    FUNCTION_MARKER(0x800D4318, "GAME.OVL");
    tracking = &object->tracking;
    tracking->reservation = heap_alloc_back(20);
    tracking->roll_ticks = 0;
    tracking->offset_ticks = 0;
    return tracking->reservation;
}

static uint32 maneuver_init_control(GAME_OBJECT *object, OBJECT_CALLBACK engage, const sint32 *distances)
{
    object->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
    object->on_death = (OBJECT_CALLBACK){NULL, object_finish_action, NULL};
    object->remove = (OBJECT_CALLBACK){object_release, NULL, NULL};
    object->engage = engage;
    object->on_contact = (OBJECT_CALLBACK){maneuver_handle_contact, NULL, NULL};
    object->lod_distances = distances;
    object->control.reservation = heap_alloc_back(192);
    object_reset_control(object);
    if ((uint8)script_ships[object->identifier].model_name[0] == 0x46)
    {
        object->flags |= 0x100;
    }
    return maneuver_init_tracking(object);
}

static uint32 maneuver_reset_aim(GAME_OBJECT *object)
{
    static const uint8 launcher_order[] = {AI_TRACKER, AI_MOTION, AI_STUN, AI_MOLE, AI_SHIELD_TORPEDO, AI_PLASMA, AI_BURST, AI_DECOY, AI_SHIELD_MISSILE};
    AI_LAUNCHER *launchers;
    uint32 idx;
    FUNCTION_MARKER(0x800DB220, "GAME.OVL");
    launchers = object->systems.launchers;
    object->motion.aim_yaw = 5000;
    object->motion.aim_pitch = 5000;
    object->target_distance = 5000000;
    for (idx = 0; idx < AI_LAUNCHER_COUNT; ++idx)
    {
        launchers[launcher_order[idx]].tracking = 0;
    }
    for (idx = 0; idx < AI_LAUNCHER_COUNT; ++idx)
    {
        launchers[launcher_order[idx]].ready = 0;
    }
    return object->systems.reservation;
}

static void maneuver_avoid_target_col(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 avoid, dx, dy, dz, vx, vy, vz, relative_step_sq, dot, numerator, closest_time, abs_yaw, abs_pitch;
    FUNCTION_MARKER(0x800DAFDC, "GAME.OVL");
    target = object->contact.object;
    avoid = 0;
    if (target != object->target.object)
    {
        maneuver_handle_contact(object);
        return;
    }
    if ((target->flags & 0x10) != 0)
        goto clear_avoidance;
    target_measure_angles(object, target, 0);
    if ((frame_number + object->generation & 3) != 0)
        goto check_distance;
    abs_yaw = target_geometry.base_yaw;
    if ((sint32)abs_yaw < 0)
        abs_yaw = 0 - abs_yaw;
    if ((sint32)abs_yaw >= 1024)
        goto check_distance;
    abs_pitch = target_geometry.base_pitch;
    if ((sint32)abs_pitch < 0)
        abs_pitch = 0 - abs_pitch;
    if ((sint32)abs_pitch >= 1024)
        goto check_distance;
    vx = object->motion.acceleration.vx - ((uint32)target->motion.acceleration.vx);
    vy = object->motion.acceleration.vy - ((uint32)target->motion.acceleration.vy);
    vz = object->motion.acceleration.vz - ((uint32)target->motion.acceleration.vz);
    relative_step_sq = vx * vx + vy * vy + vz * vz;
    if (relative_step_sq == 0)
        goto check_distance;
    dx = object->motion.coords[0] - target->motion.coords[0];
    dy = object->motion.coords[1] - target->motion.coords[1];
    dz = object->motion.coords[2] - target->motion.coords[2];
    dot = dx * vx + dy * vy + dz * vz;
    numerator = 0 - dot;
    if (relative_step_sq == 0xFFFFFFFF && numerator == 0x80000000)
        trap(0x5D);
    closest_time = (sint32)numerator / (sint32)relative_step_sq;
    if (closest_time >= 50)
        goto check_distance;
    if ((sint32)(closest_time * (relative_step_sq * closest_time + (dot << 1)) + dx * dx + dy * dy + dz * dz + 0xFA0A1F00) < 0)
        avoid = 1;
check_distance:
    if ((sint32)target_geometry.distance < 5000)
        avoid = 1;
    if (avoid != 0)
    {
        object->control.mode = 14;
        return;
    }
clear_avoidance:
    object->prev_contact.object = NULL;
}

static uint32 maneuver_copy_attack_run(GAME_OBJECT *owner, GAME_OBJECT *object, uint32 run_idx)
{
    COMBAT_CONTROL *control;
    const ATTACK_RUN *route;
    uint32 axis, start_coord;
    FUNCTION_MARKER(0x800DB430, "GAME.OVL");
    control = &object->control;
    route = &owner->attack_runs.routes[run_idx];
    for (axis = 0; axis < 3; ++axis)
    {
        control->attack_points[0].coords[axis] = route->start.coords[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        control->attack_points[1].coords[axis] = route->end.coords[axis];
    }
    if ((frame_number & 1) == 0)
        return 0;
    for (axis = 0; axis < 3; ++axis)
    {
        start_coord = control->attack_points[0].coords[axis];
        control->attack_points[0].coords[axis] = control->attack_points[1].coords[axis];
        control->attack_points[1].coords[axis] = start_coord;
    }
    return control->attack_points[1].z;
}

static void maneuver_aim_at_run_point(GAME_OBJECT *object, GAME_OBJECT *target, const uint32 coords[3])
{
    VECTOR point, t;
    point.vx = coords[0];
    point.vy = coords[1];
    point.vz = coords[2];
    point.pad = 0;
    ApplyMatrixLV(&target->rot, &point, &t);
    target_set_relative_angles(object, t.vx + target->motion.coords[0] - object->motion.coords[0], t.vy + target->motion.coords[1] - object->motion.coords[1], t.vz + target->motion.coords[2] - object->motion.coords[2]);
}

static void maneuver_fire_on_run(GAME_OBJECT *object, uint32 fire_range)
{
    uint32 abs_yaw, abs_pitch;
    abs_yaw = (sint32)(sint16)object->motion.turn[0];
    if ((sint32)abs_yaw < 0)
        abs_yaw = 0 - abs_yaw;
    if ((sint32)abs_yaw < 128)
    {
        abs_pitch = (sint32)(sint16)object->motion.turn[1];
        if ((sint32)abs_pitch < 0)
            abs_pitch = 0 - abs_pitch;
        if ((sint32)abs_pitch < 128 && (sint32)target_geometry.distance < (sint32)fire_range)
        {
            object->motion.angles[OBJECT_ROLL] = 32;
            if (random_between(1, 3) != 1)
                weapons_engage_target(object);
        }
    }
}

static void maneuver_attack_large_target(GAME_OBJECT *object)
{
    COMBAT_CONTROL *control;
    const MODEL_COLLISION *metadata;
    GAME_OBJECT *target, *parent;
    uint32 model_idx, scale, radius, point_dist, target_dist, parent_radius, run_idx;
    uint32 fire_range, approach_range, retreat_range, base_speed, speed_change;
    uint32 yaw, pitch, staggered_frame;
    sint32 carrier_dist, inside_threshold, small_scale;
    FUNCTION_MARKER(0x800DB588, "GAME.OVL");
    control = &object->control;
    target = object->target.object;
    if (target->kind == 0)
        goto reset_attack;
    model_idx = target->model_idx;
    scale = target->render.scale_shift;
    XASSERT(model_idx < MODEL_CAPACITY);
    metadata = model_table.recs[model_idx].col;
    XASSERT(metadata != NULL);
    radius = metadata->radius;
    if ((sint32)scale > 0)
        radius <<= scale & 31;
    else
        radius = (sint32)radius >> ((0 - scale) & 31);
    radius = (sint32)(radius * 1448) >> 10;
    if (target->update.run == game_update_carrier_ship_docking)
    {
        parent = target->task_target.object;

        carrier_dist = vector_len_approx((sint32)(parent->motion.coords[0] - target->motion.coords[0]), (sint32)(parent->motion.coords[1] - target->motion.coords[1]), (sint32)(parent->motion.coords[2] - target->motion.coords[2]));
        model_idx = parent->model_idx;
        scale = parent->render.scale_shift;
        XASSERT(model_idx < MODEL_CAPACITY);
        metadata = model_table.recs[model_idx].col;
        XASSERT(metadata != NULL);
        parent_radius = metadata->radius;
        if ((sint32)scale > 0)
            parent_radius <<= scale & 31;
        else
            parent_radius = (sint32)parent_radius >> ((0 - scale) & 31);
        if (carrier_dist < (sint32)(radius + parent_radius))
        {
            ship_task_mark_skipped(object, object->tasks.cur);
            goto reset_attack;
        }
    }
    target_measure_angles(object, target, 0);
    target_dist = target_geometry.distance;
    if ((uint32)control->mode == 0)
        control->mode = 2;
    if ((sint32)radius < (sint32)target_dist)
    {
        if (control->mode == 1)
            goto first_point;
        run_idx = random_between(0, 9);
        XASSERT(run_idx < 10);
        if (run_idx >= 10 || (target->attack_runs.valid_mask & 1u << run_idx) == 0)
            goto reset_attack;
        maneuver_copy_attack_run(target, object, run_idx);
        control->mode = 1;
        control->attack_distance = 0xFFFFFFFF;
    }
    if (control->mode != 1)
        goto second_mode;
first_point:
    maneuver_aim_at_run_point(object, target, control->attack_points[0].coords);
    point_dist = target_geometry.distance;
    if ((sint32)point_dist >= (sint32)target_dist)
    {
        control->mode = 2;
        goto second_mode;
    }
    pitch = target_geometry.pitch;
    object->motion.turn[0] = (uint16)target_geometry.yaw;
    object->motion.turn[1] = (uint16)pitch;
    object->motion.desired_speed = ((sint32)point_dist <= 74999 ? script_ships[object->identifier].speed : script_ships[object->identifier].alternate_speed);
    fire_range = (sint32)target->render.scale_shift >= 0 ? 50000u << (target->render.scale_shift & 31) : (uint32)(50000 >> ((0 - target->render.scale_shift) & 31));
    if ((sint32)target->render.scale_shift >= 4)
        fire_range += 40000;
    maneuver_fire_on_run(object, fire_range);
    approach_range = (sint32)target->render.scale_shift > 0 ? 15000u << (target->render.scale_shift & 31) : (uint32)(15000 >> ((0 - target->render.scale_shift) & 31));
    if ((sint32)approach_range > 40000)
        approach_range = 40000;
    small_scale = (sint32)target->render.scale_shift < 4;
    if (!small_scale)
        approach_range += 40000;
    point_dist = target_geometry.distance;
    inside_threshold = (sint32)point_dist < (sint32)approach_range;
    if (!inside_threshold)
    {
        if ((sint32)control->attack_distance >= (sint32)point_dist || control->attack_distance == 0xFFFFFFFF || (sint32)point_dist >= (sint32)(approach_range << 1))
            goto save_first_distance;
    }
    if (!small_scale && inside_threshold)
    {
        control->mode = 3;
        control->attack_distance = 0xFFFFFFFF;
    }
    else
        control->mode = 2;
save_first_distance:;
    control->attack_distance = target_geometry.distance;
second_mode:
    if (control->mode != 3)
        goto retreat_mode;
    maneuver_aim_at_run_point(object, target, control->attack_points[1].coords);
    point_dist = target_geometry.distance;
    pitch = target_geometry.pitch;
    object->motion.turn[0] = (uint16)target_geometry.yaw;
    object->motion.turn[1] = (uint16)pitch;
    object->motion.desired_speed = ((sint32)point_dist <= 74999 ? script_ships[object->identifier].speed : script_ships[object->identifier].alternate_speed);
    maneuver_fire_on_run(object, ((sint32)target->render.scale_shift > 0 ? 50000u << (target->render.scale_shift & 31) : (uint32)(50000 >> ((0 - target->render.scale_shift) & 31))));
    retreat_range = (sint32)target->render.scale_shift > 0 ? 5000u << (target->render.scale_shift & 31) : (uint32)(5000 >> ((0 - target->render.scale_shift) & 31));
    if ((sint32)retreat_range > 40000)
        retreat_range = 40000;
    point_dist = target_geometry.distance;
    retreat_range += 10000;
    if ((sint32)point_dist >= (sint32)retreat_range)
    {
        if ((sint32)control->attack_distance >= (sint32)point_dist || control->attack_distance == 0xFFFFFFFF || (sint32)point_dist >= (sint32)(retreat_range << 1))
            goto save_second_distance;
    }
    control->mode = 2;
save_second_distance:;
    control->attack_distance = target_geometry.distance;
retreat_mode:
    if (control->mode == 2)
    {
        target_measure_angles(object, target, 0);
        yaw = target_geometry.yaw;
        if ((sint32)yaw >= -959)
            object->motion.turn[0] = (uint16)(0 - yaw);
        pitch = target_geometry.pitch;
        yaw = target_geometry.yaw;
        object->motion.turn[1] = (uint16)(0 - pitch);
        if (yaw == 0 && pitch == 0)
            object->motion.turn[1] = 1024;
        yaw = 0 - target_geometry.yaw;
        object->motion.desired_speed = script_ships[object->identifier].alternate_speed;
        if ((sint32)yaw >= 1921)
            object->motion.angles[OBJECT_ROLL] = 48;
    }
    base_speed = script_ships[object->identifier].speed;
    if ((sint32)base_speed < (sint32)object->motion.desired_speed || (sint32)base_speed < (sint32)object->motion.speed)
        speed_change = (sint32)(sint16)script_ships[object->identifier].vel_step;
    else
        speed_change = (uint32)(sint32)(sint16)script_ships[object->identifier].vel_step << 1;
    object->motion.speed_step = speed_change;
    game_update_object_state(object);
    game_update_object_movement(object);
    if (target->kind == 0)
        goto reset_attack;
    staggered_frame = frame_number + object->generation;
    if (((uint32)(((uint64)staggered_frame * 0x88888889) >> 32) >> 5) * 60 != staggered_frame - 3)
        return;
reset_attack:
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
}

static void maneuver_begin_tracking(GAME_OBJECT *object)
{
    MANEUVER_TRACKING *tracking;
    GAME_OBJECT *prev_target, *target;
    uint32 ship_id, turn_rate, disable_order;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800DA210, "GAME.OVL");
    tracking = &object->tracking;
    prev_target = object->prev_target.object;
    target = object->target.object;
    XASSERT(target != NULL);
    if (prev_target == target)
    {
        if ((uint32)object->prev_target.generation == prev_target->generation)
            goto reset_control;
    }
    tracking->bias = 0;
    tracking->bias_ticks = 0;
    tracking->prev_bias = 0;
    object->control.mode = 0;
    object->motion.aim_yaw = 0x7F8;
    object->motion.aim_pitch = 0x7F8;
    maneuver_reset_aim(object);
reset_control:
    tracking->refresh_ticks = 0;
    tracking->roll_ticks = 0;
    tracking->offset_ticks = 0;
    ship_id = object->identifier;
    object->action_state = 0;
    object->maneuver = (OBJECT_CALLBACK){maneuver_refresh_target, NULL, NULL};
    object->motion.desired_speed = script_ships[ship_id].speed;
    turn_rate = script_ships[object->identifier].turn_rate;
    disable_order = game_flight.disable_order;
    object->disable_mode = 0;
    object->motion.turn_rate = (uint16)turn_rate;
    if (disable_order == 1)
    {
        object->disable_mode = 1;
    }
    else if ((object->disable_capable & 1) != 0 && random_between(0, 100) < 35)
    {
        target = object->target.object;
        if (target == object_pool.player)
            goto player_target;
        object->disable_mode = (uint16)(object->disable_mode | 1);
    }
    target = object->target.object;
    if (target == object_pool.player)
    {
    player_target:
        object->on_contact = (OBJECT_CALLBACK){maneuver_handle_contact, NULL, NULL};
        object->update = (OBJECT_CALLBACK){maneuver_update_combat, NULL, NULL};
    }
    else if ((target->flags & 0x10) != 0)
    {
        object->on_contact = (OBJECT_CALLBACK){maneuver_avoid_target_col, NULL, NULL};
        object->update = (OBJECT_CALLBACK){maneuver_attack_large_target, NULL, NULL};
    }
    else
    {
        object->on_contact = (OBJECT_CALLBACK){maneuver_handle_contact, NULL, NULL};
        object->update = (OBJECT_CALLBACK){maneuver_track_target, NULL, NULL};
    }
    callback = object->update;
    object_invoke(callback, object);
}

uint32 maneuver_init_standard_control(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D41D8, "GAME.OVL");
    return maneuver_init_control(object, (OBJECT_CALLBACK){maneuver_begin_tracking, NULL, NULL}, lod_25k_50k_150k);
}

uint32 maneuver_init_alternate_control(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4358, "GAME.OVL");
    return maneuver_init_control(object, (OBJECT_CALLBACK){maneuver_begin_alternate_tracking, NULL, NULL}, lod_10_40k_150k);
}

void maneuver_begin_alternate_tracking(GAME_OBJECT *object)
{
    MANEUVER_TRACKING *tracking;
    GAME_OBJECT *prev_target, *target;
    uint32 disable_order;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800DB30C, "GAME.OVL");
    tracking = &object->tracking;
    tracking->refresh_ticks = 0;
    prev_target = object->prev_target.object;
    target = object->target.object;
    XASSERT(target != NULL);
    if (prev_target == target)
    {
        if ((uint32)object->prev_target.generation == prev_target->generation)
            goto select_tracking;
    }
    object->control.mode = 0;
    object->control.turn_choice = 0;
    object->control.turn_ticks = 0;
    object->control.alternate = 1;
    object->prev_contact.object = NULL;
    object->motion.aim_yaw = 0x7F8;
    object->motion.aim_pitch = 0x7F8;
    maneuver_reset_aim(object);
select_tracking:
    disable_order = game_flight.disable_order;
    object->disable_mode = 0;
    if (disable_order == 1)
        object->disable_mode = (uint16)disable_order;
    target = object->target.object;
    if (target != object_pool.player && (target->flags & 0x10) != 0)
        object->update = (OBJECT_CALLBACK){maneuver_attack_large_target, NULL, NULL};
    else
        object->update = (OBJECT_CALLBACK){maneuver_update_combat, NULL, NULL};
    callback = object->update;
    object_invoke(callback, object);
}

static uint32 combat_facing_score(uint32 dot)
{
    if ((sint32)dot > 3072)
        return 0xFFFFF000;
    if ((sint32)dot < -3072)
        return 4096;
    return 0 - (uint32)((sint32)(dot << 12) / 3072);
}

static void combat_unit_difference(GAME_OBJECT *object, GAME_OBJECT *target, uint32 *difference)
{
    uint32 y, z, target_y, target_z, len, axis, numerator;

    y = object->motion.coords[1];
    z = object->motion.coords[2];
    target_y = target->motion.coords[1];
    target_z = target->motion.coords[2];
    difference[0] = object->motion.coords[0] - target->motion.coords[0];
    difference[1] = y - target_y;
    difference[2] = z - target_z;
    len = vector_len_approx((sint32)difference[0], (sint32)difference[1], (sint32)difference[2]);
    if (len == 0)
        len = 1;
    for (axis = 0; axis < 3; ++axis)
    {
        numerator = difference[axis] << 12;
        if (len == 0xFFFFFFFF && numerator == 0x80000000)
            trap(0x5D);
        difference[axis] = (uint32)((sint64)(sint32)numerator / (sint32)len);
    }
}

static void combat_apply_choice(GAME_OBJECT *object, uint32 choice, uint32 row)
{
    static const uint8 choices[22][9] = {
        {2,  2,  3,  7,  12, 9,  0, 7,  13},
        {3,  10, 4,  10, 12, 11, 0, 11, 13},
        {0,  1,  3,  7,  12, 9,  0, 7,  7 },
        {11, 10, 4,  10, 12, 11, 0, 11, 13},
        {0,  7,  0,  7,  12, 9,  0, 7,  7 },
        {11, 10, 4,  10, 12, 11, 0, 11, 13},
        {2,  0,  3,  7,  0,  9,  0, 7,  0 },
        {2,  11, 4,  11, 0,  11, 0, 11, 0 },
        {0,  10, 4,  10, 12, 11, 0, 11, 13},
        {11, 10, 11, 10, 0,  11, 0, 11, 0 },
        {0,  0,  4,  7,  12, 0,  0, 7,  7 },
        {0,  10, 4,  10, 12, 11, 0, 11, 13},
        {2,  2,  3,  7,  12, 9,  0, 7,  7 },
        {11, 0,  4,  0,  12, 11, 0, 11, 13},
        {2,  2,  3,  7,  12, 9,  0, 7,  7 },
        {0,  10, 4,  10, 12, 0,  0, 0,  13},
        {0,  7,  3,  7,  0,  9,  0, 7,  0 },
        {0,  7,  3,  7,  0,  9,  0, 7,  0 },
        {0,  7,  3,  7,  0,  9,  0, 7,  0 },
        {2,  0,  3,  10, 0,  11, 0, 10, 0 },
        {2,  0,  3,  10, 0,  11, 0, 10, 0 },
        {0,  0,  3,  7,  0,  9,  0, 7,  7 },
    };
    uint32 next_mode;
    next_mode = choices[row][choice - 1];
    if (next_mode != 0)
        object->control.mode = (uint8)next_mode;
}

static uint32 combat_choose_maneuver(GAME_OBJECT *object, GAME_OBJECT *target)
{
    uint32 best_choice, score_idx, closing_delta, shared_score, candidate_score, axis;
    uint32 distance, range_score, closing_score, heading_score, self_score, target_score, dot, difference[3];
    uint32 predicted_dx, predicted_dy, predicted_dz, predicted_dist, numerator;
    uint32 scores[9];
    sint32 best_score;
    target_measure_angles(object, target, 1);
    distance = target_geometry.distance;
    object->motion.desired_speed = 0;
    if ((sint32)distance < 5000)
        range_score = 4096;
    else if ((sint32)distance > 115000)
        range_score = 0xFFFFF000;
    else
    {
        numerator = (distance - 5000) << 12;
        range_score = 4096 - ((uint32)((sint32)(((uint32)(((sint64)(sint32)numerator * (sint32)0x98852841) >> 32)) + numerator) >> 15) - (uint32)((sint32)numerator >> 31));
    }
    predicted_dx = object->motion.coords[0];

    predicted_dx = predicted_dx - target->motion.coords[0] + ((sint32)(object->motion.vel.coords[0] - target->motion.vel.coords[0]) >> 8);
    predicted_dy = object->motion.coords[1];
    predicted_dy = predicted_dy - target->motion.coords[1] + ((sint32)(object->motion.vel.coords[1] - target->motion.vel.coords[1]) >> 8);
    predicted_dz = object->motion.coords[2];
    predicted_dz = predicted_dz - target->motion.coords[2] + ((sint32)(object->motion.vel.coords[2] - target->motion.vel.coords[2]) >> 8);
    predicted_dist = vector_len_approx((sint32)predicted_dx, (sint32)predicted_dy, (sint32)predicted_dz);
    closing_delta = target_geometry.distance - predicted_dist;
    if ((sint32)closing_delta < -50)
        closing_score = 0xFFFFF000;
    else if ((sint32)closing_delta >= 51)
        closing_score = 4096;
    else
        closing_score = (sint32)(closing_delta << 12) / 50;

    dot = object->rot.m[0][2] * target->rot.m[2][0];

    dot += object->rot.m[1][2] * target->rot.m[2][1];

    dot += object->rot.m[2][2] * target->rot.m[2][2];
    heading_score = combat_facing_score((uint32)((sint32)dot >> 12));
    combat_unit_difference(object, target, difference);
    dot = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        dot += object->rot.m[axis][2] * (0 - difference[axis]);
    }
    self_score = combat_facing_score((uint32)((sint32)dot >> 12));
    combat_unit_difference(object, target, difference);
    dot = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        dot += target->rot.m[2][axis] * difference[axis];
    }
    target_score = combat_facing_score((uint32)((sint32)dot >> 12));
    scores[0] = (closing_score - range_score) * 5;
    scores[1] = 0 - (range_score + closing_score) * 5;
    scores[2] = (range_score + heading_score) * 2 + closing_score * 3 - self_score - target_score + 4096;
    scores[3] = range_score - closing_score + heading_score + (self_score + target_score) * 3 + 4096;
    shared_score = range_score - heading_score * 3 - ((self_score + target_score + 4096) << 1);
    scores[6] = (range_score - 4096) * 5;
    scores[7] = range_score * 2 + closing_score * 4 - self_score * 3 + 4096;
    scores[4] = shared_score;
    scores[5] = shared_score;
    scores[8] = range_score * 2 + closing_score * 4 - target_score * 3 + 4096;
    if ((frame_number & 0x3FF) < 450)
    {
        if ((sint32)scores[8] < (sint32)shared_score)
            scores[8] = shared_score;
        scores[4] = 0;
    }
    best_score = scores[0];
    best_choice = 1;
    for (score_idx = 1; score_idx < 9; ++score_idx)
    {
        candidate_score = scores[score_idx];
        if (best_score < (sint32)candidate_score)
        {
            best_score = candidate_score;
            best_choice = score_idx + 1;
        }
    }
    return best_choice;
}

static void combat_apply_standard_turn(COMBAT_CONTROL *control, uint32 best_choice)
{
    if (best_choice == 3)
        control->mode = 4;
    else if (best_choice == 4)
        control->mode = 10;
    else if (best_choice == 6 || best_choice == 8)
        control->mode = 11;
}

static void combat_set_speed(GAME_OBJECT *object, GAME_OBJECT *target, uint32 speed_mode)
{
    uint32 base_speed, follow_speed, alternate_speed;
    object->motion.speed_step = ((sint32)(sint16)script_ships[object->identifier].vel_step);
    switch (speed_mode)
    {
        case 1:
            object->motion.desired_speed = (sint32)(script_ships[object->identifier].speed * 3) >> 2;
            break;
        case 2:
            object->motion.desired_speed = script_ships[object->identifier].speed;
            break;
        case 3:
            object->motion.desired_speed = script_ships[object->identifier].alternate_speed;
            object->motion.speed_step = ((uint32)(sint32)(sint16)script_ships[object->identifier].vel_step) << 1;
            break;
        case 4:
        case 5:
            follow_speed = target->motion.speed;
            follow_speed <<= 1;
            object->motion.desired_speed = follow_speed;
            alternate_speed = script_ships[object->identifier].alternate_speed;
            if ((sint32)alternate_speed < (sint32)follow_speed)
                object->motion.desired_speed = alternate_speed;
            base_speed = script_ships[object->identifier].speed;
            if ((sint32)object->motion.desired_speed < (sint32)base_speed >> 1)
                object->motion.desired_speed = speed_mode == 4 ? (uint32)((sint32)base_speed >> 1) : base_speed << 1;
            break;
        default:
            break;
    }
    base_speed = script_ships[object->identifier].speed;
    if ((sint32)base_speed < (sint32)object->motion.desired_speed || (sint32)base_speed < (sint32)object->motion.speed)
    {
        object->motion.speed_step = ((uint32)(sint32)(sint16)script_ships[object->identifier].vel_step) << ((sint32)object->motion.desired_speed < (sint32)object->motion.speed ? 2 : 1);
    }
}

static void combat_set_turn(GAME_OBJECT *object, GAME_OBJECT *target, COMBAT_CONTROL *control, uint32 turn_mode, uint32 distance)
{
    uint32 follow_dx, follow_dy, follow_dz, yaw, pitch;
    switch (turn_mode)
    {
        case 0:
            object->motion.turn[0] = 0;
            object->motion.turn[1] = 0;
            object->motion.turn[2] = 0;
            break;
        case 1:

            target_set_relative_angles(object, control->waypoint.x - object->motion.coords[0], control->waypoint.y - object->motion.coords[1], control->waypoint.z - object->motion.coords[2]);
            object->motion.turn[1] = (uint16)target_geometry.pitch;
            object->motion.turn[0] = (uint16)target_geometry.yaw;
            break;
        case 2:
        case 3:
        case 5:
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            if (turn_mode == 3 || turn_mode == 5 && (sint32)distance < 100000)
            {
                yaw = 0 - yaw;
                pitch = 0 - pitch;
            }
            object->motion.turn[0] = (uint16)yaw;
            object->motion.turn[1] = (uint16)pitch;
            break;
        case 4:
            follow_dx = target->motion.coords[0];
            follow_dy = target->motion.coords[1];
            follow_dz = target->motion.coords[2];
            follow_dx -= (uint32)((sint32)(((uint32)(sint32)target->rot.m[2][0]) * 125) >> 9);
            follow_dx -= object->motion.coords[0];
            follow_dy -= (uint32)((sint32)(((uint32)(sint32)target->rot.m[2][1]) * 125) >> 9);
            follow_dy -= object->motion.coords[1];
            follow_dz -= (uint32)((sint32)(((uint32)(sint32)target->rot.m[2][2]) * 125) >> 9);
            follow_dz -= object->motion.coords[2];
            target_set_relative_angles(object, follow_dx, follow_dy, follow_dz);
            object->motion.turn[1] = (uint16)target_geometry.pitch;
            object->motion.turn[0] = (uint16)target_geometry.yaw;
            break;
        case 6:
            object->motion.turn[0] = 0;
            object->motion.turn[1] = 64;
            break;
        case 7:
        case 8:
            object->motion.turn[0] = (uint16)(turn_mode == 7 ? 64 : (uint16)-64);
            object->motion.turn[1] = 0;
            break;
        default:
            break;
    }
}

void maneuver_update_combat(GAME_OBJECT *object)
{
    COMBAT_CONTROL *control;
    GAME_OBJECT *target;
    GAME_OBJECT *threat;
    uint32 start_mode, alternate, best_choice, turn_duration_units, distance, aim_distance, staggered_frame;
    uint32 speed_mode, turn_mode, decoy_hint, set_waypoint, apply_roll, boost_roll;
    uint32 branch_choice, turn_side, turn_variant, waypoint_side, elapsed_ticks;
    uint32 forward_component, side_component, ship_coord, waypoint_dir, axis;
    FUNCTION_MARKER(0x800DBE20, "GAME.OVL");
    control = &object->control;
    target = object->target.object;
    best_choice = combat_choose_maneuver(object, target);
    if ((uint32)control->mode == 0 || (uint32)control->mode >= 21)
        control->mode = 1;
    decoy_hint = 0;
    speed_mode = 0;
    turn_mode = 0;
    set_waypoint = 0;
    apply_roll = 0;
    boost_roll = 0;
    start_mode = control->mode;
    distance = target_geometry.distance;
    switch (start_mode)
    {
        case 1:
            alternate = control->alternate;
            combat_apply_choice(object, best_choice, alternate == 1 ? 0 : 1);
            break;
        case 2:
            speed_mode = 2;
            turn_mode = 2;
            alternate = control->alternate;
            combat_apply_choice(object, best_choice, alternate == 1 ? 2 : 3);
            break;
        case 3:
            speed_mode = 2;
            turn_mode = 2;
            alternate = control->alternate;
            combat_apply_choice(object, best_choice, alternate == 1 ? 4 : 5);
            if ((sint32)distance < 10000)
                control->mode = 5;
            break;
        case 4:
            set_waypoint = 1;
            control->mode = 5;
            break;
        case 5:
            speed_mode = 1;
            turn_mode = 1;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            alternate = control->alternate;
            if (alternate == 1)
            {
                if (best_choice == 6)
                    control->mode = 9;
                else if (best_choice == 4 || best_choice == 8)
                    control->mode = 7;
            }
            else
            {
                if (best_choice == 6 || best_choice == 8)
                    control->mode = 11;
                else if (best_choice == 4)
                    control->mode = 10;
            }
            if ((sint16)control->mode_ticks >= 61)
                control->mode = (uint8)(alternate == 1 ? 7 : 6);
            break;
        case 6:
            speed_mode = 3;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            alternate = control->alternate;
            combat_apply_choice(object, best_choice, alternate == 1 ? 6 : 7);
            if ((sint16)control->mode_ticks >= 61)
                control->mode = (uint8)(alternate == 1 ? 1 : 11);
            break;
        case 7:
            speed_mode = 1;
            turn_mode = 4;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            alternate = control->alternate;
            if (alternate == 1)
            {
                if (best_choice == 3)
                    control->mode = 4;
                else if (best_choice == 5)
                    control->mode = 12;
                else if (best_choice == 6)
                    control->mode = 9;
            }
            else
                combat_apply_choice(object, best_choice, 8);
            if ((sint32)distance > 100000)
                control->mode = (uint8)(alternate == 1 ? 8 : 10);
            if ((sint16)control->mode_ticks >= (alternate == 1 ? 151 : 61))
                control->mode = 1;
            break;
        case 8:
            speed_mode = 4;
            turn_mode = 4;
            alternate = control->alternate;
            if (alternate == 1)
            {
                if (best_choice == 6)
                    control->mode = 9;
            }
            else
                combat_apply_choice(object, best_choice, 9);
            if ((sint32)distance > 100000)
                control->mode = (uint8)(alternate == 1 ? 8 : 10);
            break;
        case 9:
            speed_mode = 4;
            turn_mode = 4;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            if ((uint32)control->alternate == 1)
            {
                combat_apply_choice(object, best_choice, 10);
                if ((frame_number & 31) + 420 < ((uint32)(sint32)(sint16)control->mode_ticks) && (sint32)distance < 100000)
                    control->alternate = 0;
            }
            else
                combat_apply_choice(object, best_choice, 11);
            break;
        case 10:
            speed_mode = 1;
            turn_mode = 5;
            alternate = control->alternate;
            combat_apply_choice(object, best_choice, alternate == 1 ? 12 : 13);
            break;
        case 11:
            speed_mode = 3;
            turn_mode = 5;
            alternate = control->alternate;
            combat_apply_choice(object, best_choice, alternate == 1 ? 14 : 15);
            break;
        case 12:
            branch_choice = random_between(1, 3);
            alternate = control->alternate;
            if (branch_choice == 1)
                control->mode = 17;
            else if (branch_choice == 2)
                control->mode = 20;
            else if (branch_choice == 3)
                control->mode = 14;
            break;
        case 13:
            speed_mode = 1;
            turn_mode = 2;
            decoy_hint = 1;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            if ((uint32)control->alternate == 1)
            {
                if (best_choice == 3)
                    control->mode = 3;
                else if (best_choice == 6)
                    control->mode = 9;
                else if (best_choice == 8)
                    control->mode = 7;
            }
            else
            {
                if (best_choice == 3)
                    control->mode = 4;
                else if (best_choice == 6 || best_choice == 8)
                    control->mode = 11;
            }
            if ((sint16)control->mode_ticks >= 61)
                control->mode = 1;
            break;
        case 14:
            turn_side = random_between(1, 2);
            if ((uint32)control->alternate == 1)
                combat_apply_choice(object, best_choice, 16);
            else
            {
                combat_apply_standard_turn(control, best_choice);
            }
            if (turn_side == 1)
                control->mode = 16;
            else if (turn_side == 2)
                control->mode = 15;
            break;
        case 15:
        case 16:
            speed_mode = 2;
            turn_mode = start_mode == 15 ? 7 : 8;
            decoy_hint = 1;

            if ((uint32)control->mode != control->prev_mode)
            {
                control->mode_ticks = 0;
                turn_variant = random_between(1, 3);
                control->turn_choice = (uint16)turn_variant;
            }
            else
                turn_variant = (sint32)(sint16)control->turn_choice;
            if ((uint32)control->alternate == 1)
                combat_apply_choice(object, best_choice, start_mode == 15 ? 17 : 18);
            else
            {
                combat_apply_standard_turn(control, best_choice);
            }
            elapsed_ticks = (sint32)(sint16)control->mode_ticks;
            turn_duration_units = (uint32)random_between(1, 2) + 1;
            if ((sint32)(((turn_duration_units << 4) - turn_duration_units) << 1) < (sint32)elapsed_ticks)
                control->mode = (uint8)(start_mode == 15 ? 16 : 15);
            if (turn_variant == 1)
                control->mode = 1;
            break;
        case 17:
        case 18:
            speed_mode = start_mode == 17 ? 3 : 5;
            turn_mode = 3;
            apply_roll = 1;

            if ((uint32)control->mode != control->prev_mode)
            {
                control->mode_ticks = 0;
            }
            if ((uint32)control->alternate == 1)
            {
                if (best_choice == 3)
                    control->mode = 3;
                else if (best_choice == 4 || best_choice == 8)
                    control->mode = 7;
                else if (best_choice == 6)
                    control->mode = 9;
            }
            else
                combat_apply_choice(object, best_choice, start_mode == 17 ? 19 : 20);
            if ((sint32)distance > 20000)
                control->mode = 19;
            if ((sint16)control->mode_ticks >= (start_mode == 17 ? 91 : 61))
                control->mode = (uint8)(start_mode == 17 ? 18 : 19);
            break;
        case 19:
            speed_mode = 1;
            turn_mode = 9;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            alternate = control->alternate;
            if (alternate == 1)
            {
                combat_apply_choice(object, best_choice, 21);
                if ((sint16)control->mode_ticks >= 61)
                    control->mode = 1;
            }
            else if (alternate == 0)
            {
                combat_apply_standard_turn(control, best_choice);
                if ((sint16)control->mode_ticks >= 61)
                    control->mode = 6;
            }
            break;
        case 20:
            speed_mode = 3;
            turn_mode = 6;
            boost_roll = 1;
            decoy_hint = 1;

            if ((uint32)control->mode != control->prev_mode)
                control->mode_ticks = 0;
            if ((uint32)control->alternate == 1)
            {
                if (best_choice == 3 || best_choice == 4 || best_choice == 8)
                    control->mode = 7;
                else if (best_choice == 6)
                    control->mode = 9;
            }
            else
            {
                combat_apply_standard_turn(control, best_choice);
            }
            if ((sint16)control->mode_ticks >= 91)
                control->mode = 1;
            break;
        default:
            break;
    }
    control->mode_ticks = (uint16)(control->mode_ticks + 1);
    if ((sint16)control->turn_ticks < 0)
    {
        control->turn_ticks = 0;
    }
    if (start_mode != control->prev_mode && (sint16)control->turn_ticks >= 31)
        control->turn_ticks = 0;
    control->turn_ticks = (uint16)(control->turn_ticks + 1);
    if (decoy_hint == 1 && random_between(1, 50) < 5)
    {
        if (start_mode != control->prev_mode)
            weapons_try_decoy(object);
    }
    control->prev_mode = start_mode;
    combat_set_speed(object, target, speed_mode);
    combat_set_turn(object, target, control, turn_mode, distance);
    aim_distance = target_geometry.distance;
    object->motion.aim_yaw = (uint16)((sint32)target_geometry.yaw >> 3);
    object->motion.aim_pitch = (uint16)((sint32)target_geometry.pitch >> 3);
    object->target_distance = aim_distance;
    weapons_engage_target(object);
    if (set_waypoint == 1)
    {
        waypoint_side = random_between(1, 2);
        for (axis = 0; axis < 3; ++axis)
        {
            forward_component = object->rot.m[axis][2];
            side_component = object->rot.m[axis][0];
            waypoint_dir = waypoint_side == 1 ? forward_component + side_component : forward_component - side_component;
            ship_coord = object->motion.coords[axis];
            control->waypoint.coords[axis] = ship_coord + (waypoint_dir << 2);
        }
    }
    if (apply_roll == 1)
        object->motion.angles[OBJECT_ROLL] = 32;
    else
        object->motion.turn[2] = 0;
    if (boost_roll == 1)
    {
        if ((sint32)control->boost_ticks < 90)
            object->motion.angles[OBJECT_ROLL] = 128;
        control->boost_ticks += 1;
    }
    else
        control->boost_ticks = 0;
    game_update_object_state(object);
    if (turn_mode == 9)
        object->motion.angles[OBJECT_PITCH] = 32;
    game_update_object_movement(object);
    target = object->target.object;
    if (!target->kind)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    else
    {
        staggered_frame = object->generation + frame_number;
        if (((uint32)(((uint64)staggered_frame * 0x88888889) >> 32) >> 5) * 60 == staggered_frame - 3)
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    }
    threat = object->incoming.object;
    if (threat != NULL && threat->target.object == object)
    {
        if ((frame_number + object->identifier & 15) < 8)
            weapons_try_decoy(object);
    }
}
