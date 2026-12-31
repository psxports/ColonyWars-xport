#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

void game_report_tractor_capture(GAME_OBJECT *object, GAME_OBJECT *target)
{
    uint32 name_slot;
    FUNCTION_MARKER(0x8009E618, "GAME.OVL");
    if ((sint16)object->intelligence != 170)
        return;
    name_slot = target->name_slot;
    hud_queue_ship_message("%s  Trapped by tractor beam", name_slot);
}

void carrier_pos_ship_at_offset(GAME_OBJECT *carrier, VECTOR *offset, GAME_OBJECT *ship)
{
    VECTOR t;
    FUNCTION_MARKER(0x800A487C, "GAME.OVL");
    ApplyMatrixLV(&carrier->rot, offset, &t);
    ship->motion.coords[0] = t.vx;
    ship->motion.coords[1] = t.vy;
    ship->motion.coords[2] = t.vz;
    ship->motion.coords[0] += carrier->motion.coords[0];
    ship->motion.coords[1] += carrier->motion.coords[1];
    ship->motion.coords[2] += carrier->motion.coords[2];
}

CARRIER_BAY *game_find_free_carrier_bay_near_target(GAME_OBJECT *carrier, GAME_OBJECT *target)
{
    VECTOR t;
    CARRIER_BAY *bay, *nearest_bay = NULL;
    uint32 bay_idx = 0, nearest_distance = 0x07FFFFFF;
    uint32 distance;
    sint32 bay_count;
    FUNCTION_MARKER(0x800A6B08, "GAME.OVL");
    bay = carrier->hangar.bays;
    if (carrier->hangar.count <= 0)
        return NULL;
    do
    {
        if (bay->occupied == 0)
        {
            ApplyMatrixLV(&carrier->rot, &bay->approach, &t);
            distance = vector_len_approx((sint32)(target->motion.coords[0] - (t.vx + carrier->motion.coords[0])), (sint32)(target->motion.coords[1] - (t.vy + carrier->motion.coords[1])), (sint32)(target->motion.coords[2] - (t.vz + carrier->motion.coords[2])));
            target_geometry.distance = distance;
            if ((sint32)distance < (sint32)nearest_distance)
            {
                nearest_bay = bay;
                nearest_distance = distance;
            }
        }
        bay_count = carrier->hangar.count;
        ++bay_idx;
        ++bay;
    } while ((sint32)bay_idx < bay_count);
    return nearest_bay;
}

CARRIER_BAY *game_select_carrier_launch_bay(GAME_OBJECT *carrier)
{
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800AC560, "GAME.OVL");
    target = game_find_nearest_object(carrier, 1, (carrier->kind == 3 ? 1 : 3), 0);
    if (target == NULL)
        target = object_pool.player;
    return game_find_free_carrier_bay_near_target(carrier, target);
}

static void game_update_carrier_ship_launch(GAME_OBJECT *object)
{
    CARRIER_BAY *bay;
    GAME_OBJECT *carrier;
    uint32 ticks, yaw_turn, pitch_turn, pitch, yaw;
    OBJECT_CALLBACK saved_contact;
    FUNCTION_MARKER(0x800A3CAC, "GAME.OVL");
    carrier = object->src.object;
    if (carrier == NULL)
    {
        object_invoke(object->remove, object);
        return;
    }
    game_update_object_state(object);
    game_update_object_movement(object);
    bay = object->action_bay;
    if (bay->phase < 4)
        game_draw_carrier_launch_bay(carrier, bay);
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0 && bay->phase == 1)
    {
        bay->phase = 3;
        bay->progress = 10;
        bay->step = -1;
        bay->target = 0;
        object->action_timer = 40;
    }
    if (bay->phase < 4)
        return;
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks > 0)
        return;
    if (object->flags & 8)
        object->flags ^= 8;
    saved_contact = object->maneuver;
    object->maneuver = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_contact = saved_contact;
    bay->occupied = 0;
    object->on_hit = game_handle_ship_hit;
    yaw_turn = random_signed_between(20, 40);
    object->motion.turn[0] = (uint16)yaw_turn;
    pitch_turn = random_signed_between(5, 20);
    pitch = target_geometry.pitch;
    yaw = target_geometry.yaw;
    object->motion.turn[1] = (uint16)pitch_turn;
    object->flags = object->action.launch_flags;
    maneuver_begin_yaw(object, 30, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){NULL, NULL, object_noop});
}

void carrier_init_ship_launch(GAME_OBJECT *ship, GAME_OBJECT *carrier, CARRIER_BAY *bay)
{
    uint32 flags, ship_id, carrier_generation, category, yaw, pitch;
    OBJECT_CALLBACK saved_contact;
    FUNCTION_MARKER(0x800A3B44, "GAME.OVL");
    ship_id = ship->identifier;
    ship->on_hit = NULL;
    ship->src.object = carrier;
    ship->flags |= 8;
    carrier_generation = carrier->generation;
    ship->update = (OBJECT_CALLBACK){game_update_carrier_ship_launch, NULL, NULL};
    ship->src.generation = (uint16)carrier_generation;
    ship->motion.desired_speed = script_ships[ship_id].alternate_speed;
    category = script_ships[ship->identifier].category;
    flags = ship->flags;
    saved_contact = ship->on_contact;
    ship->action_bay = bay;
    ship->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    ship->action.launch_flags = flags;
    ship->maneuver = saved_contact;
    ship->kind = category;
    carrier_pos_ship_at_offset(carrier, &bay->interior, ship);
    ship->motion.desired_speed = script_ships[ship->identifier].alternate_speed + 0x2800;
    matrix_copy_rot(&ship->rot, &carrier->rot);
    game_steer_to_target_offset(ship, carrier, &bay->center, 0);
    yaw = target_geometry.yaw;
    pitch = target_geometry.pitch;
    ship->motion.angles[OBJECT_ROLL] = 0;
    ship->motion.angles[OBJECT_YAW] = yaw;
    ship->motion.angles[OBJECT_PITCH] = pitch;
    bay->step = 1;
    bay->target = 10;
    bay->progress = 0;
    bay->phase = 0;
    ship->action_timer = 90;
    bay->occupied = 120;
}

void game_update_deferred_ship_launch(GAME_OBJECT *object)
{
    CARRIER_BAY *bay;
    GAME_OBJECT *carrier;
    GAME_OBJECT *ship;
    uint32 name_slot, remaining;
    FUNCTION_MARKER(0x8009C6E4, "GAME.OVL");
    carrier = object->task_target.object;
    if (carrier->flags & 0x40000000)
    {
        object_mark_for_removal(object);
        return;
    }
    if (carrier->kind == 0)
    {
        object_mark_for_removal(object);
        return;
    }
    if ((uint32)object->task_target.generation != (uint32)carrier->generation)
    {
        object_mark_for_removal(object);
        return;
    }
    bay = game_select_carrier_launch_bay(carrier);
    if (bay == NULL)
        return;
    ship = game_spawn_script_ship(object->action.launch.ship, carrier->motion.coords[0], carrier->motion.coords[1], carrier->motion.coords[2], carrier->motion.angles[OBJECT_YAW], carrier->motion.angles[OBJECT_PITCH], carrier->motion.angles[OBJECT_ROLL]);
    ship_tasks_assign(ship, object->action.launch.list);
    carrier_init_ship_launch(ship, carrier, bay);
    name_slot = ship->name_slot;
    hud_queue_ship_message("%s  Launching", name_slot);
    remaining = object->action.launch.remaining - 1;
    object->action.launch.remaining = remaining;
    if ((sint32)remaining <= 0)
        object_mark_for_removal(object);
}

void game_update_carrier_ship_docking(GAME_OBJECT *object)
{
    CARRIER_BAY *bay;
    GAME_OBJECT *carrier;
    uint32 speed, yaw, pitch;
    GAME_OBJECT *bay_carrier;
    uint32 roll, roll_dir, name_slot;
    FUNCTION_MARKER(0x800A49A4, "GAME.OVL");
    carrier = object->task_target.object;
    bay = object->docking_bay;
    if (carrier->kind == 0)
    {
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
        return;
    }
    switch ((object->action_state))
    {
        case 1:
            speed = script_ships[object->identifier].speed;
            object->motion.desired_speed = speed;
            if ((sint32)speed < (sint32)carrier->motion.speed)
                object->motion.desired_speed = carrier->motion.speed + 0x1400;
            game_steer_to_target_offset(object, carrier, &bay->approach, 0);
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            object->motion.turn[2] = 0;
            object->motion.turn[0] = (uint16)yaw;
            object->motion.turn[1] = (uint16)pitch;
            game_update_object_state(object);
            game_update_object_movement(object);
            if ((sint32)target_geometry.distance < 1000)
                goto begin_docking_alignment;
            if ((sint32)target_geometry.distance < 5000)
            {
                if ((sint32)target_geometry.distance < (sint32)object->action.docking_distance)
                    goto begin_docking_alignment;
            }
            object->action.docking_distance = target_geometry.distance;
            return;
        begin_docking_alignment:
            object->motion.vel.x = 0;
            object->motion.vel.y = 0;
            object->motion.vel.z = 0;
            object->action_state = 2;
            return;
        case 2:
            object->flags |= 0x2040;
            carrier_pos_ship_at_offset(carrier, &bay->approach, object);
            game_steer_to_target_offset(object, carrier, &bay->interior, 0);
            yaw = target_geometry.yaw;
            object->motion.turn[1] = (uint16)target_geometry.pitch;
            object->motion.turn[2] = 0;
            object->motion.turn[0] = (uint16)yaw;
            game_update_object_state(object);
            if (target_geometry.yaw != 0 || target_geometry.pitch != 0)
                return;
            object->action_state = 3;
            bay->step = 1;
            bay->target = 10;
            bay->progress = 0;
            bay->phase = 0;
            object->action.prev_docking_roll_dir = 0xFFFFFFFF;
            return;
        case 3:
            object->flags |= 0x2000;
            roll = 1024 - (uint32)ratan2(carrier->rot.m[1][1] - object->rot.m[1][1], carrier->rot.m[1][0] - object->rot.m[1][0]);
            object->action.docking_roll_dir = ((sint32)roll > 0 ? 1 : ((sint32)roll < 0 ? 2 : 0));
            if (object->action.prev_docking_roll_dir == object->action.docking_roll_dir)
            {
                game_update_object_state(object);
                object->motion.turn[2] = (uint16)roll;
            }
            else if (object->action.prev_docking_roll_dir != 0xFFFFFFFF)
            {
                object->action.docking_roll_dir = 0;
            }
            roll_dir = object->action.docking_roll_dir;
            object->action.prev_docking_roll_dir = object->action.docking_roll_dir;
            if (roll_dir == 0)
                object->action_state = 4;
            return;
        case 4:
            bay_carrier = object->task_target.object;
            object->on_hit = NULL;
            game_draw_carrier_launch_bay(bay_carrier, bay);
            object->flags |= 0x2000;
            game_steer_to_target_offset(object, carrier, &bay->interior, 0);
            yaw = target_geometry.yaw;
            object->motion.turn[1] = (uint16)target_geometry.pitch;
            object->motion.turn[2] = 0;
            object->motion.turn[0] = (uint16)yaw;
            game_update_object_state(object);
            game_update_object_movement(object);
            if ((sint32)target_geometry.distance >= 2000)
                return;
            object->action_state = 5;
            object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
            bay->progress = 10;
            bay->step = -1;
            bay->target = 0;
            return;
        case 5:
            bay_carrier = object->task_target.object;
            game_draw_carrier_launch_bay(bay_carrier, bay);
            if (((uint32)bay->progress) != ((uint32)bay->target))
                return;
            name_slot = object->name_slot;
            hud_queue_ship_message("%s Has Successfully Docked", name_slot);
            object->docking_bay = NULL;
            bay->occupied = 0;
            object_invoke(object->remove, object);
            return;
        default:
            return;
    }
}

void game_update_tractor_pull(GAME_OBJECT *object)
{
    TRACTOR_BEAM *tractor;
    GAME_OBJECT *pulled;
    uint32 dx, dy, dz, distance, force;
    FUNCTION_MARKER(0x800A61B8, "GAME.OVL");
    object->motion.desired_speed = 0;
    game_update_object_state(object);
    game_update_object_movement(object);
    tractor = &object->tractor;
    if (tractor->reservation == 0)
        diagnostic_report(object->identifier, 0x80075D50, 0x80075D4C);
    pulled = tractor->target.object;
    if (pulled->kind == 0)
    {
        pulled->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
        object->flags ^= 0x20000;
        return;
    }
    if (object->action_state != 0)
        return;
    dx = tractor->waypoint.x;
    dx -= pulled->motion.coords[0];
    dy = tractor->waypoint.y;
    dy -= pulled->motion.coords[1];
    dz = tractor->waypoint.z;
    dz -= pulled->motion.coords[2];
    distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz);
    target_geometry.distance = distance;
    if (distance == 0)
        target_geometry.distance = 1;
    distance = target_geometry.distance;
    if ((sint32)distance >= 5001)
    {
        dx = (sint32)(dx << 12) / (sint32)distance;
        dy = (sint32)(dy << 12) / (sint32)distance;
        dz = (sint32)(dz << 12) / (sint32)distance;
        force = pulled->flags & 0x10 ? 2200 : 1400;
        pulled->motion.vel.coords[0] += (uint32)((sint32)(dx * force) >> 12);
        pulled->motion.vel.coords[1] += (uint32)((sint32)(dy * force) >> 12);
        pulled->motion.vel.coords[2] += (uint32)((sint32)(dz * force) >> 12);
    }
    game_update_object_movement(pulled);
    distance = target_geometry.distance;
    if ((sint32)distance < 400)
        goto reached;
    if ((sint32)object->action.approach.distance < (sint32)distance && (sint32)distance < 13000)
    {
    reached:
        if (object->action.approach.tractor_mode == 0)
        {
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            pulled = tractor->target.object;
            pulled->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            object->flags ^= 0x20000;
            return;
        }
        object->action_state = 1;
    }
    object->action.approach.distance = target_geometry.distance;
}

void game_update_tractor_bay_retrieval(GAME_OBJECT *object)
{
    TRACTOR_BEAM *tractor;
    CARRIER_BAY *bay;
    GAME_OBJECT *pulled;
    uint32 axis, to_retrieval[3], from_center[3], prev_vel, yaw_error, pitch_error, distance, scaled_delta;
    uint32 yaw, pitch, dot;
    VECTOR retrieval_offset, bay_center, bay_n;
    FUNCTION_MARKER(0x800A6478, "GAME.OVL");
    tractor = &object->tractor;
    bay = object->action_bay;
    pulled = tractor->target.object;
    tractor->distance = 1000;
    if (pulled == NULL || pulled->kind == 0)
    {
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
        object->flags ^= 0x20000;
        bay->occupied = 0;
        tractor->target.object = NULL;
        return;
    }
    switch ((object->action_state))
    {
        case 1:
            pulled->flags |= 0x2000;
            ApplyMatrixLV(&object->rot, &bay->retrieval, &retrieval_offset);
            to_retrieval[0] = retrieval_offset.vx + object->motion.coords[0];
            to_retrieval[0] -= pulled->motion.coords[0];
            to_retrieval[1] = retrieval_offset.vy + object->motion.coords[1];
            to_retrieval[1] -= pulled->motion.coords[1];
            to_retrieval[2] = retrieval_offset.vz + object->motion.coords[2];
            to_retrieval[2] -= pulled->motion.coords[2];
            distance = vector_len_approx((sint32)to_retrieval[0], (sint32)to_retrieval[1], (sint32)to_retrieval[2]);
            target_geometry.distance = distance;
            if (distance == 0)
                target_geometry.distance = 1;
            distance = target_geometry.distance;
            if ((sint32)distance < 5001)
            {
                object->action_state = 11;
                return;
            }
            to_retrieval[0] = (sint32)(to_retrieval[0] << 12) / (sint32)distance;
            to_retrieval[1] = (sint32)(to_retrieval[1] << 12) / (sint32)distance;
            to_retrieval[2] = (sint32)(to_retrieval[2] << 12) / (sint32)distance;
            for (axis = 0; axis < 3; ++axis)
            {
                prev_vel = pulled->motion.vel.coords[axis];
                pulled->motion.vel.coords[axis] = prev_vel + ((sint32)(to_retrieval[axis] * 1400) >> 12);
            }
            game_update_object_state(pulled);
            game_update_object_movement(pulled);
            ApplyMatrixLV(&object->rot, &bay->center, &bay_center);
            bay_center.vx += object->motion.coords[0];
            bay_center.vy += object->motion.coords[1];
            bay_center.vz += object->motion.coords[2];
            from_center[0] = pulled->motion.coords[0] - bay_center.vx;
            from_center[1] = pulled->motion.coords[1] - bay_center.vy;
            from_center[2] = pulled->motion.coords[2] - bay_center.vz;
            distance = vector_len_approx((sint32)from_center[0], (sint32)from_center[1], (sint32)from_center[2]);
            for (axis = 0; axis < 3; ++axis)
            {
                scaled_delta = from_center[axis] << 12;
                if (distance == 0 || scaled_delta == 0x80000000 && distance == 0xFFFFFFFF)
                    abort();
                from_center[axis] = (sint32)scaled_delta / (sint32)distance;
            }
            target_geometry.distance = distance;
            ApplyMatrixLV(&object->rot, &bay->n, &bay_n);
            VectorNormal(&bay_n, &bay_n);
            dot = (sint32)(from_center[0] * bay_n.vx) >> 12;
            dot += (uint32)((sint32)(from_center[1] * bay_n.vy) >> 12);
            dot += (uint32)((sint32)(from_center[2] * bay_n.vz) >> 12);
            target_geometry.distance = dot;
            if ((sint32)dot < 0)
                dot = 0 - dot;
            if ((sint32)dot >= 3801)
                object->action_state = 11;
            return;
        case 11:
            game_steer_to_target_offset(pulled, object, &bay->interior, 0);
            yaw = target_geometry.yaw;
            pulled->motion.turn[1] = (uint16)target_geometry.pitch;
            pulled->motion.desired_speed = 0;
            pulled->motion.turn[0] = (uint16)yaw;
            game_update_object_state(pulled);
            game_update_object_movement(pulled);
            yaw_error = (sint32)(sint16)pulled->motion.turn[0];
            if ((sint32)yaw_error < 0)
                yaw_error = 0 - yaw_error;
            if ((sint32)yaw_error >= 2)
                return;
            pitch_error = (sint32)(sint16)pulled->motion.turn[1];
            if ((sint32)pitch_error < 0)
                pitch_error = 0 - pitch_error;
            if ((sint32)pitch_error < 2)
                object->action_state = 2;
            return;
        case 2:
            game_steer_to_target_offset(pulled, object, &bay->interior, 0);
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            pulled->motion.desired_speed = 0x8200;
            pulled->motion.angles[OBJECT_YAW] = yaw;
            pulled->motion.angles[OBJECT_PITCH] = pitch;
            game_update_object_state(pulled);
            game_update_object_movement(pulled);
            if ((sint32)target_geometry.distance < 20000)
            {
                object->action_state = 3;
                bay->step = 1;
                bay->progress = 0;
                bay->target = 10;
                bay->phase = 0;
            }
            return;
        case 3:
            game_steer_to_target_offset(pulled, object, &bay->interior, 0);
            pulled->motion.desired_speed = 0x8200;
            yaw = target_geometry.yaw;
            pitch = target_geometry.pitch;
            pulled->col_mode = 0;
            pulled->on_hit = NULL;
            pulled->motion.angles[OBJECT_YAW] = yaw;
            pulled->motion.angles[OBJECT_PITCH] = pitch;
            game_update_object_state(pulled);
            game_update_object_movement(pulled);
            game_draw_carrier_launch_bay(object, bay);
            if ((sint32)target_geometry.distance < 2000)
            {
                object->action_state = 4;
                pulled->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
                bay->progress = 10;
                bay->step = -1;
                bay->target = 0;
            }
            return;
        case 4:
            game_draw_carrier_launch_bay(object, bay);
            if (((uint32)bay->progress) != (uint32)bay->target)
                return;
            if (pulled->identifier == ((uint32)mission_state.escape_ship))
            {
                object->pods_recovered = (uint8)(object->pods_recovered + 1);
            }
            object_invoke(pulled->remove, pulled);
            bay->occupied = 0;
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            object->flags ^= 0x20000;
            tractor->target.object = NULL;
            return;
        default:
            return;
    }
}

static void game_apply_tractor_beam(GAME_OBJECT *target, GAME_OBJECT *object, TRACTOR_BEAM *beam)
{
    VECTOR points[4], offset, difference;
    GAME_OBJECT *player;
    uint32 wave_offset, curve_step, target_z, nx, ny, nz, numerator;
    sint32 len, amplitude, force_limit;
    FUNCTION_MARKER(0x800853F4, "GAME.OVL");
    if (target == object_pool.player)
        matrix_apply_transposed(&target->rot, &beam->target_offset, &offset);
    else
        ApplyMatrixLV(&target->rot, &beam->target_offset, &offset);
    points[0].vx = target->motion.coords[0] + offset.vx;
    points[0].vy = target->motion.coords[1] + offset.vy;
    target_z = target->motion.coords[2];
    player = object_pool.player;
    points[0].vz = target_z + offset.vz;
    if (object == player)
        matrix_apply_transposed(&object->rot, &beam->src_offset, &offset);
    else
        ApplyMatrixLV(&object->rot, &beam->src_offset, &offset);
    points[3].vx = object->motion.coords[0] + offset.vx;
    difference.vx = (uint32)points[3].vx - (uint32)points[0].vx;
    points[3].vy = object->motion.coords[1] + offset.vy;
    difference.vy = (uint32)points[3].vy - (uint32)points[0].vy;
    points[3].vz = object->motion.coords[2] + offset.vz;
    difference.vz = (uint32)points[3].vz - (uint32)points[0].vz;
    len = vector_len_approx(difference.vx, difference.vy, difference.vz);
    if (len == 0)
        len = 1;
    amplitude = len >> 2;
    if (amplitude >= 16001)
        amplitude = 16000;
    if (!hd_active())
    {
        wave_offset = amplitude * (uint32)rsin((sint32)(frame_number << 6));
        curve_step = (sint32)(difference.vx * 20u) >> 6;
        points[1].vx = points[0].vx + curve_step + ((sint32)wave_offset >> 14);
        wave_offset = amplitude * (uint32)rcos((sint32)(frame_number << 7));
        curve_step = (sint32)(difference.vy * 20u) >> 6;
        points[1].vy = points[0].vy + curve_step - ((sint32)wave_offset >> 14);
        wave_offset = amplitude * (uint32)rsin((sint32)((0 - frame_number) << 8));
        curve_step = (sint32)(difference.vz * 20u) >> 6;
        points[1].vz = points[0].vz + curve_step + ((sint32)wave_offset >> 14);
        wave_offset = amplitude * (uint32)rsin((sint32)(frame_number << 8));
        curve_step = (sint32)(difference.vx * 40u) >> 6;
        points[2].vx = points[0].vx + curve_step - ((sint32)wave_offset >> 14);
        wave_offset = amplitude * (uint32)rcos((sint32)(frame_number << 7));
        curve_step = (sint32)(difference.vy * 40u) >> 6;
        points[2].vy = points[0].vy + curve_step + ((sint32)wave_offset >> 14);
        wave_offset = amplitude * (uint32)rsin((sint32)((0 - frame_number) << 6));
        curve_step = (sint32)(difference.vz * 40u) >> 6;
        points[2].vz = points[0].vz + curve_step - ((sint32)wave_offset >> 14);
    }
    beam_draw_tractor(points, amplitude, object, target);
    if ((sint16)beam->pulling != 0)
        return;
    numerator = (uint32)difference.vx << 12;
    if (len == -1 && numerator == 0x80000000)
        xport_mips_break(0x5D);
    nx = (uint32)((sint64)(sint32)numerator / len);
    numerator = (uint32)difference.vy << 12;
    if (len == -1 && numerator == 0x80000000)
        xport_mips_break(0x5D);
    ny = (uint32)((sint64)(sint32)numerator / len);
    numerator = (uint32)difference.vz << 12;
    if (len == -1 && numerator == 0x80000000)
        xport_mips_break(0x5D);
    nz = (uint32)((sint64)(sint32)numerator / len);
    if ((sint32)beam->distance < (sint32)(len + 3000u))
    {
        force_limit = (target->flags & 16) != 0 ? 2200 : 1400;
        if (force_limit < len)
            len = force_limit;
        target->motion.vel.coords[0] += (uint32)((sint32)(nx * len) >> 12);
        target->motion.vel.coords[1] += (uint32)((sint32)(ny * len) >> 12);
        target->motion.vel.coords[2] += (uint32)((sint32)(nz * len) >> 12);
    }
    game_update_object_movement(target);
}

void game_update_tractor_beam(GAME_OBJECT *object)
{
    TRACTOR_BEAM *tractor;
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x800A612C, "GAME.OVL");
    tractor = &object->tractor;
    if (tractor->reservation == 0)
        diagnostic_report(object->identifier, 0x80075D30, 0x80075D4C);
    target = tractor->target.object;
    if (target->kind == 0)
        object->flags ^= 0x20000;
    else
        game_apply_tractor_beam(target, object, tractor);
}

void beam_draw_tractor(VECTOR *points, sint32 amplitude, const GAME_OBJECT *owner, const GAME_OBJECT *target)
{
    const uint32 *camera_coords;
    uint32 dx, dy, dz;
    FUNCTION_MARKER(0x800CA428, "GAME.OVL");
    dx = points[0].vx;
    camera_coords = (camera_state.active)->coords;
    dx -= camera_coords[0];
    dy = points[0].vy;
    dy -= camera_coords[1];
    dz = points[0].vz;
    dz -= camera_coords[2];
    if (vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz) > 500000)
        return;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    if (hd_active())
        hd_capture_tractor(points, amplitude, owner, target);
    else
        beam_draw_tractor_curve(points, camera_state.active);
}

static void carrier_draw_bay_edge(const VECTOR *n, const SVECTOR *v0, const SVECTOR *v1, sint32 depth, sint32 progress)
{
    POLY_G4 *poly;
    uint32 edge_len, axis_offset, packet_offset;
    SVECTOR offset_v0, offset_v1;
    sint32 scr[4], proj, flags;
    FUNCTION_MARKER(0x800D311C, "GAME.OVL");
    edge_len = (sint32)((uint32)progress * 175) / 10;
    axis_offset = math_shift_right_signed(n->vx * edge_len, 12);
    offset_v0.vx = (sint16)((uint16)v0->vx + axis_offset);
    axis_offset = math_shift_right_signed(n->vy * edge_len, 12);
    offset_v0.vy = (sint16)((uint16)v0->vy + axis_offset);
    axis_offset = math_shift_right_signed(n->vz * edge_len, 12);
    offset_v0.vz = (sint16)((uint16)v0->vz + axis_offset);
    axis_offset = math_shift_right_signed(n->vx * edge_len, 12);
    offset_v1.vx = (sint16)((uint16)v1->vx + axis_offset);
    axis_offset = math_shift_right_signed(n->vy * edge_len, 12);
    offset_v1.vy = (sint16)((uint16)v1->vy + axis_offset);
    packet_offset = render_state.list->used;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    render_state.list->used = packet_offset + 36;
    axis_offset = math_shift_right_signed(n->vz * edge_len, 12);
    offset_v1.vz = (sint16)((uint16)v1->vz + axis_offset);
    RotTransPers((SVECTOR *)v0, &scr[0], &proj, &flags);
    RotTransPers((SVECTOR *)v1, &scr[1], &proj, &flags);
    RotTransPers(&offset_v0, &scr[2], &proj, &flags);
    RotTransPers(&offset_v1, &scr[3], &proj, &flags);
    poly->p[0].rgbc.rgbc = 0x808080;
    poly->p[1].rgbc.rgbc = 0x808080;
    poly->p[2].rgbc.rgbc = 0;
    poly->p[3].rgbc.rgbc = 0;
    poly->p[0].xy.xy = scr[0];
    poly->p[1].xy.xy = scr[1];
    poly->p[2].xy.xy = scr[2];
    poly->p[3].xy.xy = scr[3];
    setPolyG4(poly);
    SetSemiTrans(poly, 1);
    render_insert_prim((sint16)depth, poly);
    if (hd_active())
        hd_polygon(LAYER_EFFECT, hd_project_vector((const SVECTOR *)v0), hd_project_vector((const SVECTOR *)v1), hd_project_vector(&offset_v0), hd_project_vector(&offset_v1));
}

void game_draw_carrier_launch_bay(GAME_OBJECT *carrier, CARRIER_BAY *bay)
{
    POLY_FT4 *poly;
    const uint32 *camera_coords;
    VECTOR n, relative, translation;
    MATRIX scaled_matrix, matrix;
    SVECTOR points[4];
    uint32 tex_mode, tex_u, tex_v, tex_width, tex_height, tex_shift;
    uint32 corner0, corner1, x, y, z, scale_shift, total_shift, extra_shift;
    uint32 pair_centers[2][3], corners[4][3], side_centers[2][3], coords[4][3];
    uint32 pair, axis, point, midpoint, next_progress, width_offset, opening_offset, right_u, bottom_v, tpage, clut, packet_offset, depth_sum;
    sint32 scr[4], proj, flags[4], depths[4], progress, edge_depth;
    FUNCTION_MARKER(0x800D25C8, "GAME.OVL");
    ApplyMatrixLV(&carrier->rot, &bay->n, &n);
    tex_mode = tex_atlas[407].depth;
    tex_u = (uint16)tex_atlas[407].x;
    tex_v = (uint8)tex_atlas[407].y;
    tex_shift = 2 - tex_mode & 31;
    camera_coords = (camera_state.active)->coords;

    tex_u = (uint16)((tex_u & 63) << tex_shift);
    tex_width = tex_atlas[407].width;
    tex_height = (uint16)tex_atlas[407].height;
    x = carrier->motion.coords[0] - camera_coords[0];

    tex_width = (uint16)((tex_width << tex_shift) - 1);
    y = carrier->motion.coords[1] - camera_coords[1];

    z = carrier->motion.coords[2] - camera_coords[2];
    scale_shift = carrier->render.scale_shift;
    if ((sint32)scale_shift > 0)
    {
        total_shift = scale_shift;
        x = math_shift_right_signed(x, scale_shift);
        y = math_shift_right_signed(y, carrier->render.scale_shift);
        z = math_shift_right_signed(z, carrier->render.scale_shift);
        extra_shift = 0;
    }
    else
    {
        total_shift = 0;
        extra_shift = (sint32)scale_shift < 0 ? 0 - scale_shift : scale_shift;
    }
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) < 0x3FFD && (sint32)((sint32)y < 0 ? 0 - y : y) < 0x3FFD && (sint32)((sint32)z < 0 ? 0 - z : z) < 0x3FFD)
            break;
        ++extra_shift;
        ++total_shift;
        x = math_shift_right_signed(x, 1);
        y = math_shift_right_signed(y, 1);
        z = math_shift_right_signed(z, 1);
    }
    relative.vx = x;
    relative.vy = y;
    relative.vz = z;
    ApplyMatrixLV(&camera_state.view, &relative, &translation);
    matrix_shift(&carrier->rot, &scaled_matrix, extra_shift);
    MulMatrix0(&camera_state.view, &scaled_matrix, &matrix);
    SetRotMatrix(&matrix);
    camera_state.render.t[0] = translation.vx;
    camera_state.render.t[1] = translation.vy;
    camera_state.render.t[2] = translation.vz;
    SetTransMatrix(&camera_state.render);
    progress = bay->progress;
    if (progress != bay->target)
    {
        next_progress = (uint16)bay->step;
        next_progress += progress;
        bay->progress = (sint16)next_progress;
        if ((sint16)next_progress == bay->target)
        {
            bay->phase = (sint16)((uint32)((uint16)bay->phase) + 1);
        }
    }
    for (pair = 0; pair < 2; ++pair)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            corner0 = bay->corners[pair * 2].coords[axis];
            corner1 = bay->corners[pair * 2 + 1].coords[axis];
            pair_centers[pair][axis] = math_shift_right_signed(corner0 + corner1, 1);
        }
        for (point = 0; point < 2; ++point)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                width_offset = bay->corners[pair * 2 + point].coords[axis];
                midpoint = pair_centers[pair][axis];
                width_offset = math_shift_right_signed((midpoint - width_offset) * carrier->hangar.width, 7);
                corners[pair * 2 + point][axis] = midpoint - width_offset;
            }
        }
    }
    for (axis = 0; axis < 3; ++axis)
    {
        side_centers[0][axis] = math_shift_right_signed(corners[0][axis] + corners[2][axis], 1);
        side_centers[1][axis] = math_shift_right_signed(corners[1][axis] + corners[3][axis], 1);
    }
    for (point = 0; point < 4; ++point)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            midpoint = side_centers[point & 1][axis];
            opening_offset = math_divide_checked((((sint16)midpoint) - corners[point][axis]) * bay->progress, carrier->hangar.divisor);
            coords[point][axis] = midpoint - opening_offset;
        }
    }
    for (point = 0; point < 4; ++point)
    {
        points[point].vx = (sint16)coords[point][0];
        points[point].vy = (sint16)coords[point][1];
        points[point].vz = (sint16)coords[point][2];
    }
    depths[0] = RotTransPers(&points[0], &scr[0], &proj, &flags[0]);
    depth_sum = (uint32)depths[0] << (total_shift & 31);
    depths[1] = RotTransPers(&points[1], &scr[1], &proj, &flags[1]);
    depth_sum += (uint32)depths[1] << (total_shift & 31);
    depths[2] = RotTransPers(&points[2], &scr[2], &proj, &flags[2]);
    depth_sum += (uint32)depths[2] << (total_shift & 31);
    depths[3] = RotTransPers(&points[3], &scr[3], &proj, &flags[3]);
    depth_sum += (uint32)depths[3] << (total_shift & 31);
    if ((flags[0] & 0xFFFF0000) != 0 || (sint32)depth_sum < 101)
        return;
    if ((sint32)depth_sum >= 4001)
        depth_sum -= 4000;
    packet_offset = render_state.list->used;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    render_state.list->used = packet_offset + 40;
    poly->p[0].uv.u = (uint8)tex_u;
    right_u = tex_width + (uint8)tex_u;
    poly->p[1].uv.u = (uint8)right_u;
    poly->p[2].uv.u = (uint8)tex_u;
    poly->p[3].uv.u = (uint8)right_u;
    poly->p[0].uv.v = (uint8)tex_v;
    poly->p[1].uv.v = (uint8)tex_v;
    bottom_v = (uint16)tex_v + tex_height;
    poly->p[2].uv.v = (uint8)bottom_v;
    poly->p[3].uv.v = (uint8)bottom_v;
    poly->p[0].xy.xy = scr[0];
    poly->p[1].xy.xy = scr[1];
    poly->p[2].xy.xy = scr[2];
    poly->p[3].xy.xy = scr[3];

    tpage = GetTPage((sint32)tex_mode, 1, (sint32)((uint32)tex_atlas[407].x), (sint32)((uint32)tex_atlas[407].y));
    poly->p[1].attr = (uint16)tpage;

    clut = GetClut((sint32)((uint32)tex_atlas[407].clut_x), (sint32)((uint32)tex_atlas[407].clut_y));
    poly->p[0].attr = (uint16)clut;
    poly->rgbc.rgbc = 0x808080;
    setPolyFT4(poly);
    render_insert_prim((sint32)depth_sum, poly);
    if (hd_active())
        hd_polygon(LAYER_EFFECT, hd_project_vector(points), hd_project_vector(points + 1), hd_project_vector(points + 2), hd_project_vector(points + 3));
    if (hd_active())
        hd_polygon(LAYER_EFFECT, hd_project_vector(points), hd_project_vector(points + 1), hd_project_vector(points + 2), hd_project_vector(points + 3));
    edge_depth = (sint16)depth_sum;
    carrier_draw_bay_edge(&n, &points[0], &points[1], edge_depth, bay->progress);
    carrier_draw_bay_edge(&n, &points[1], &points[3], edge_depth, bay->progress);
    carrier_draw_bay_edge(&n, &points[3], &points[2], edge_depth, bay->progress);
    carrier_draw_bay_edge(&n, &points[2], &points[0], edge_depth, bay->progress);
}

static void carrier_init_bay_center(GAME_OBJECT *object, CARRIER_BAY *bay)
{
    uint32 axis, scale_shift = object->render.scale_shift;
    for (axis = 0; axis < 3; ++axis)
    {
        sint32 midpoint = (bay->corners[1].coords[axis] + bay->corners[2].coords[axis]) >> 1;
        if ((sint32)scale_shift > 0)
            bay->midpoint[axis] = (uint32)midpoint << (scale_shift & 31);
        else
            bay->midpoint[axis] = midpoint >> ((0 - scale_shift) & 31);
    }
}

static void game_build_carrier_bay(GAME_OBJECT *object, CARRIER_BAY *bay, const uint16 vertices[4], uint32 far_distance)
{
    const MODEL_GEOMETRY *mesh = object->mesh;
    uint32 corner, axis, inward_axes[3], scaled_offset;
    VECTOR edge0, edge1, inward_n;
    bay->occupied = 0;
    for (corner = 0; corner < 4; ++corner)
    {
        const SVECTOR *vertex;
        XASSERT(mesh && vertices[corner] < mesh->vertex_count);
        vertex = &mesh->vertices[vertices[corner]];
        bay->corners[corner].x = vertex->vx;
        bay->corners[corner].y = vertex->vy;
        bay->corners[corner].z = vertex->vz;
    }
    carrier_init_bay_center(object, bay);
    edge0.vx = bay->corners[0].x - bay->corners[1].x;
    edge0.vy = bay->corners[0].y - bay->corners[1].y;
    edge0.vz = bay->corners[0].z - bay->corners[1].z;
    VectorNormal(&edge0, &edge0);
    edge1.vx = bay->corners[0].x - bay->corners[2].x;
    edge1.vy = bay->corners[0].y - bay->corners[2].y;
    edge1.vz = bay->corners[0].z - bay->corners[2].z;
    VectorNormal(&edge1, &edge1);
    OuterProduct12(&edge0, &edge1, &inward_n);
    VectorNormal(&inward_n, &inward_n);
    inward_axes[0] = inward_n.vx;
    inward_axes[1] = inward_n.vy;
    inward_axes[2] = inward_n.vz;
    for (axis = 0; axis < 3; ++axis)
    {
        bay->dir[axis] = 0 - inward_axes[axis];
        scaled_offset = inward_axes[axis] * 4000;
        bay->inside[axis] = bay->midpoint[axis] + ((sint32)scaled_offset >> 12);
        scaled_offset = inward_axes[axis] * 24000;
        bay->outside[axis] = bay->midpoint[axis] - ((sint32)scaled_offset >> 12);
        scaled_offset = inward_axes[axis] * far_distance;
        bay->distant[axis] = bay->midpoint[axis] - ((sint32)scaled_offset >> 12);
    }
}

void carrier_init_bay_geometry(GAME_OBJECT *object, const CARRIER_PROFILE *profile)
{
    CARRIER_HANGAR *hangar;
    uint32 model_idx, scale_shift, radius, bay_idx;
    FUNCTION_MARKER(0x800D54F4, "GAME.OVL");
    hangar = &object->hangar;
    model_idx = object->model_idx;
    scale_shift = object->render.scale_shift;
    XASSERT(model_idx < MODEL_CAPACITY);
    radius = model_table.recs[model_idx].radius;
    if ((sint32)scale_shift > 0)
        radius <<= scale_shift & 31;
    else
        radius = (sint32)radius >> ((0 - scale_shift) & 31);
    XASSERT(profile->count <= MAX_CARRIER_BAYS);
    hangar->count = (sint16)profile->count;
    hangar->width = (sint16)profile->width;
    hangar->divisor = (sint16)profile->divisor;
    hangar->reservation = heap_alloc_back(profile->count * 124 + 4);
    for (bay_idx = 0; bay_idx < profile->count; ++bay_idx)
    {
        game_build_carrier_bay(object, &hangar->bays[bay_idx], profile->vertices[bay_idx], radius + 6000);
    }
}
