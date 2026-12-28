#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void formation_reassign_slot(GAME_OBJECT *object, uint32 from_slot, uint32 to_slot)
{
    FORMATION_GROUP *grp;
    uint32 member_idx;
    FUNCTION_MARKER(0x800A8E70, "GAME.OVL");
    grp = &formations.grps[object->formation.grp_idx];
    for (member_idx = 0; member_idx < grp->count; ++member_idx)
    {
        SHIP_FORMATION *member = &grp->members[member_idx].object->formation;
        if (member->slot == from_slot)
        {
            member->slot = (uint8)to_slot;
            member->phase = 2;
        }
    }
}

static void formation_remove_member(FORMATION_GROUP *grp, uint32 member_idx)
{
    --grp->count;
    while (member_idx < grp->count)
    {
        grp->members[member_idx] = grp->members[member_idx + 1];
        ++member_idx;
    }
}

void game_update_ship_formation(GAME_OBJECT *object)
{
    SHIP_FORMATION *formation, *member_formation;
    FORMATION_GROUP *grp;
    GAME_OBJECT *leader, *member, *new_leader = NULL;
    uint32 leader_generation, hit_vx, member_count;
    uint32 member_idx, pending_idx, double_leader_speed, error_x, error_y, error_z, movement_x, movement_y, attacker_kind, flags, slot;
    OBJECT_CALLBACK leader_update;
    GAME_OBJECT *candidate, *target, *attacker;
    uint32 offset_x = 0, offset_y = 0, offset_z = 0, hit_sum;
    uint32 slot_x, slot_y, slot_z, dx, dy, dz, yaw, speed, distance;
    uint32 leader_basis[3][3], desired_x, desired_y, desired_z, offset_step;
    VECTOR member_accel, local_accel;
    FUNCTION_MARKER(0x800A8FA4, "GAME.OVL");
    formation = &object->formation;
    grp = &formations.grps[formation->grp_idx];
    leader = formation->leader.object;
    if (leader == NULL)
        goto elect_leader;
    if ((uint32)formation->leader.generation == (uint32)leader->generation && leader->kind != 0)
        goto leader_ready;
    if (formations.pending.object == leader)
        formations.pending.object = NULL;
    member_count = grp->count;
    if (member_count == 4)
    {
        formation_reassign_slot(object, 1, 0);
        formation_reassign_slot(object, 3, 1);
        formation_reassign_slot(object, 4, 3);
    }
    else if (member_count == 3)
    {
        formation_reassign_slot(object, 3, 0);
    }
    else if (member_count == 2)
    {
        formation_reassign_slot(object, 2, 0);
    }
    else if (member_count == 1)
    {
        formation_reassign_slot(object, 1, 0);
        object->formation_mode = 0;
    }
    for (member_idx = 0; member_idx < grp->count; ++member_idx)
    {
        member = grp->members[member_idx].object;
        member_formation = &member->formation;
        if (member_formation->slot != 0)
            continue;
        formation_remove_member(grp, member_idx);
        new_leader = member;
    }
    if (!new_leader)
        return;
    member_count = grp->count;
    member_idx = 0;
    while ((sint32)member_idx < (sint32)member_count)
    {
        member = grp->members[member_idx].object;
        member_formation = &member->formation;
        member_formation->leader.object = new_leader;
        member_formation->leader.generation = new_leader->generation;
        member_formation->phase = 2;
        member_count = grp->count;
        ++member_idx;
    }
    member_formation = &new_leader->formation;
    member_formation->leader.object = new_leader;
    member_formation->leader.generation = new_leader->generation;
    member_formation->prev_hit_vx = 0xFFFFFFFF;
    new_leader->update_ticks = 1;
    new_leader->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    ship_tasks_dispatch(new_leader);
    grp = &formations.grps[formation->grp_idx];
leader_ready:
    leader = formation->leader.object;
    if (leader != NULL)
        goto have_leader;
elect_leader:
    pending_idx = formations.pending_grp;
    if (pending_idx == formation->grp_idx && (leader = formations.pending.object) != 0)
    {
        formation->leader.object = leader;
        leader = formation->leader.object;
        formation->leader.generation = leader->generation;
        leader = formations.pending.object;
        member_formation = &leader->formation;
        member_formation->prev_hit_vx = 0xFFFFFFFF;
        leader = formations.pending.object;
        if (leader == object)
        {
            grp->count = 0;
            formations.pending_grp = 0;
            formations.pending.object = NULL;
            formations.pending.generation = 0;
        }
    }
    else if (formations.pending_grp == 0)
    {
        formations.pending.object = object;
        formations.pending_grp = (uint8)formation->grp_idx;
    }
    goto check_leader;
have_leader:
    if (leader == object)
        goto lead_formation;
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    if (formation->phase == 3)
    {
        flags = object->flags;
        if (flags & 1)
            object->flags = flags ^ 1;
        leader = formation->leader.object;
        target_set_relative_angles(object, leader->motion.coords[0] - object->motion.coords[0] - ((sint32)(leader->rot.m[0][2] * 40000u) >> 12), leader->motion.coords[1] - object->motion.coords[1] - ((sint32)(leader->rot.m[1][2] * 40000u) >> 12), leader->motion.coords[2] - object->motion.coords[2] - ((sint32)(leader->rot.m[2][2] * 40000u) >> 12));
        object->motion.turn[1] = (uint16)target_geometry.base_pitch;
        object->motion.turn[0] = (uint16)target_geometry.base_yaw;
        speed = script_ships[object->identifier].speed;
        object->motion.desired_speed = speed;
        leader = formation->leader.object;
        double_leader_speed = leader->motion.speed << 1;
        if ((sint32)speed < (sint32)double_leader_speed)
            object->motion.desired_speed = double_leader_speed;
        game_update_object_state(object);
        game_update_object_movement(object);
        if ((sint32)target_geometry.distance < 10000)
        {
            formation->phase = 2;
        }
    }
    if (formation->phase == 2)
    {
        object->flags |= 1;
        leader = formation->leader.object;
        dx = leader->motion.coords[0] - object->motion.coords[0] - ((sint32)(leader->rot.m[0][2] * 10000u) >> 12);
        dy = leader->motion.coords[1] - object->motion.coords[1] - ((sint32)(leader->rot.m[1][2] * 10000u) >> 12);
        dz = leader->motion.coords[2] - object->motion.coords[2] - ((sint32)(leader->rot.m[2][2] * 10000u) >> 12);
        slot = formation->slot;
        slot_x = leader->rot.m[0][1] * slot;
        slot_y = leader->rot.m[1][1] * slot;
        slot_z = leader->rot.m[2][1] * slot;
        if (slot & 1)
        {
            dx -= slot_x;
            dy -= slot_y;
            dz -= slot_z;
        }
        else
        {
            dx += slot_x;
            dy += slot_y;
            dz += slot_z;
        }
        target_set_relative_angles(object, dx, dy, dz);
        object->motion.turn[1] = (uint16)target_geometry.base_pitch;
        object->motion.turn[0] = (uint16)target_geometry.base_yaw;
        speed = script_ships[object->identifier].speed;
        object->motion.desired_speed = speed;
        leader = formation->leader.object;
        double_leader_speed = leader->motion.speed << 1;
        if ((sint32)speed < (sint32)double_leader_speed)
            object->motion.desired_speed = double_leader_speed;
        game_update_object_state(object);
        game_update_object_movement(object);
    }
    if (formation->slot == 0)
    {
        leader = formation->leader.object;
        member_formation = &leader->formation;
        member_formation->candidate.object = object;
        leader = formation->leader.object;
        member_formation = &leader->formation;
        member_formation->candidate.generation = object->generation;
    }
check_leader:
    if (formation->leader.object != object)
        return;
lead_formation:;
    leader_update = object->update;
    object->flags |= 1;
    if (leader_update.without_object == object_noop)
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    pending_idx = formations.pending_grp;
    if (pending_idx == formation->grp_idx && formations.pending.object != NULL && formations.pending.object != object)
    {
        leader = formations.pending.object;
        member_formation = &leader->formation;
        member_formation->leader.object = object;
        leader = formations.pending.object;
        member_formation = &leader->formation;
        leader_generation = object->generation;
        formations.pending_grp = 0;
        member_formation->leader.generation = (uint16)leader_generation;
        formations.pending.object = NULL;
        formations.pending.generation = 0;
        formation->prev_hit_vx = 0xFFFFFFFF;
    }
    candidate = formation->candidate.object;
    if (candidate != NULL && candidate->kind != 0)
    {
        if ((uint32)formation->candidate.generation == (uint32)candidate->generation && grp->count < FORMATION_CAPACITY)
        {
            grp->members[grp->count++] = formation->candidate;
            candidate->formation.slot = grp->count;
            formation->candidate.object = NULL;
        }
    }
    attacker = object->hit_src.object;
    hit_sum = 0;
    if (attacker != NULL)
    {
        if (formation->prev_hit_vx != 0xFFFFFFFF)
        {
            hit_vx = object->hit_vel.vx;
            if (formation->prev_hit_vx != hit_vx)
            {
                if (attacker->kind != object->kind && !(attacker->kind == 102 && object->kind == 1))
                    hit_sum = hit_vx * attacker->kind;
            }
        }
    }
    formation->prev_hit_vx = object->hit_vel.vx;
    member_count = grp->count;
    member_idx = 0;
    while ((sint32)member_idx < (sint32)member_count)
    {
        member = grp->members[member_idx].object;
        member_formation = &member->formation;
        member->update_ticks = 1;
        target = object->target.object;
        if (target)
            target_measure_angles(member, target, 0);
        target = object->target.object;
        if (target != NULL && target->kind != 0 && (sint32)target_geometry.distance < 26000)
        {
            member->target.object = target;
            member->target.generation = object->target.generation;
            weapons_engage_target(object);
        }
        if ((uint32)member->generation != (uint32)grp->members[member_idx].generation || member->kind == 0)
        {
            formation->prev_hit_vx = 0xFFFFFFFF;
            formation_remove_member(grp, member_idx);
            member_count = grp->count;
            if (member_count == 3)
            {
                if (member_formation->slot == 1)
                {
                    formation_reassign_slot(object, 3, 1);
                    formation_reassign_slot(object, 4, 3);
                }
                if (member_formation->slot == 2)
                    formation_reassign_slot(object, 4, 2);
                if (member_formation->slot == member_count)
                    formation_reassign_slot(object, 4, 3);
            }
            else if (member_count == 2)
            {
                if (member_formation->slot == 1)
                    formation_reassign_slot(object, 3, 1);
                if (member_formation->slot == 2)
                    formation_reassign_slot(object, 3, 2);
            }
            else if (member_count == 1)
            {
                if (member_formation->slot == 1)
                    formation_reassign_slot(object, 2, 1);
            }
            if (member_idx >= grp->count)
                break;
            member = grp->members[member_idx].object;
            member_formation = &member->formation;
        }
        member_count = grp->count;
        if (member_count >= 1 && member_count <= 4)
        {
            slot = member_formation->slot;
            if (member_count >= 2)
            {
                if (slot == 1)
                {
                    offset_x = -5000;
                    offset_y = 3000;
                    offset_z = -5000;
                }
                if (slot == 2)
                {
                    offset_x = 5000;
                    offset_y = 3000;
                    offset_z = -5000;
                }
                if (member_count >= 3 && slot == 3)
                {
                    offset_x = member_count == 4 ? (uint32)-10000 : 0;
                    offset_y = 6000;
                    offset_z = -10000;
                }
                if (member_count == 4 && slot == 4)
                {
                    offset_x = 10000;
                    offset_y = 6000;
                    offset_z = -10000;
                }
            }
            else if (slot == 1)
            {
                offset_x = -5000;
                offset_y = 3000;
                offset_z = -5000;
            }
        }
        offset_step = (uint32)((sint32)object->motion.speed >> 9) << 3;
        offset_x += (frame_number + member_idx * 32 & 511) > 256 ? offset_step : (uint32)-1024;
        offset_y += (frame_number + (member_idx + 7) * 32 & 511) > 256 ? offset_step : (uint32)-512;
        offset_z += (frame_number + (member_idx + 3) * 32 & 511) > 256 ? offset_step : 0 - offset_step;
        distance = vector_len_approx((sint32)(member->motion.coords[0] - object->motion.coords[0]), (sint32)(member->motion.coords[1] - object->motion.coords[1]), (sint32)(member->motion.coords[2] - object->motion.coords[2]));
        target_geometry.distance = distance;
        if (member_formation->phase == 0)
        {
            if ((sint32)distance > 20000)
                member_formation->phase = 3;
            if (member_formation->phase == 0 && (sint32)target_geometry.distance <= 20000)
                member_formation->phase = 2;
        }
        if (member_formation->phase == 2 && (sint32)target_geometry.distance < 20000)
        {
            member_accel.vx = (uint32)member->motion.acceleration.vx;
            member_accel.vy = (uint32)member->motion.acceleration.vy;
            member_accel.vz = (uint32)member->motion.acceleration.vz;
            matrix_apply_transposed(&object->rot, &member_accel, &local_accel);
            member_formation->correction_x = local_accel.vx;
            member_formation->correction_y = local_accel.vy;
            member_formation->correction_z = local_accel.vz;
            member_formation->phase = 1;
        }
        if (member_formation->phase == 1)
        {
            leader_basis[0][0] = object->rot.m[0][0];
            leader_basis[0][1] = object->rot.m[0][1];
            leader_basis[0][2] = object->rot.m[0][2];
            leader_basis[1][0] = object->rot.m[1][0];
            leader_basis[1][1] = object->rot.m[1][1];
            leader_basis[1][2] = object->rot.m[1][2];
            leader_basis[2][0] = object->rot.m[2][0];
            leader_basis[2][1] = object->rot.m[2][1];
            leader_basis[2][2] = object->rot.m[2][2];
            desired_x = object->motion.coords[0] + ((sint32)(leader_basis[0][0] * offset_x + leader_basis[0][1] * offset_y + leader_basis[0][2] * offset_z) >> 12);
            desired_y = object->motion.coords[1] + ((sint32)(leader_basis[1][0] * offset_x + leader_basis[1][1] * offset_y + leader_basis[1][2] * offset_z) >> 12);
            desired_z = object->motion.coords[2] + ((sint32)(leader_basis[2][0] * offset_x + leader_basis[2][1] * offset_y + leader_basis[2][2] * offset_z) >> 12);
            error_x = desired_x - member->motion.coords[0];
            if ((sint32)((sint32)error_x < 0 ? 0 - error_x : error_x) >= 17)
            {
                member_formation->correction_x = member_formation->correction_x + ((sint32)member->motion.coords[0] < (sint32)desired_x ? 8 : (uint32)-8);
            }
            error_y = desired_y - member->motion.coords[1];
            if ((sint32)((sint32)error_y < 0 ? 0 - error_y : error_y) >= 17)
            {
                member_formation->correction_y = member_formation->correction_y + ((sint32)member->motion.coords[1] < (sint32)desired_y ? 8 : (uint32)-8);
            }
            error_z = desired_z - member->motion.coords[2];
            if ((sint32)((sint32)error_z < 0 ? 0 - error_z : error_z) >= 17)
            {
                member_formation->correction_z = member_formation->correction_z + ((sint32)member->motion.coords[2] < (sint32)desired_z ? 8 : (uint32)-8);
            }
            if ((sint32)member_formation->correction_x < -265)
            {
                member_formation->correction_x = -256;
            }
            if ((sint32)member_formation->correction_x > 256)
            {
                member_formation->correction_x = 256;
            }
            if ((sint32)member_formation->correction_y < -256)
                member_formation->correction_y = -256;
            if ((sint32)member_formation->correction_y > 256)
            {
                member_formation->correction_y = 256;
            }
            if ((sint32)member_formation->correction_z < -256)
                member_formation->correction_z = -256;
            if ((sint32)member_formation->correction_z > 256)
            {
                member_formation->correction_z = 256;
            }
            if ((sint32)member_formation->correction_x < 0)
                member_formation->correction_x += 2;
            if ((sint32)member_formation->correction_x > 0)
            {
                member_formation->correction_x -= 2;
            }
            if ((sint32)member_formation->correction_y < 0)
            {
                member_formation->correction_y += 2;
            }
            if ((sint32)member_formation->correction_y > 0)
                member_formation->correction_y -= 2;
            if ((sint32)member_formation->correction_z < 0)
            {
                member_formation->correction_z += 2;
            }
            if ((sint32)member_formation->correction_z > 0)
                member_formation->correction_z -= 2;
            target_set_relative_angles(member, (leader_basis[0][2] << 3) + object->motion.coords[0] - member->motion.coords[0], (leader_basis[1][2] << 3) + object->motion.coords[1] - member->motion.coords[1], (leader_basis[2][2] << 3) + object->motion.coords[2] - member->motion.coords[2]);
            yaw = target_geometry.base_yaw;
            member->motion.turn[1] = (uint16)target_geometry.base_pitch;
            member->motion.speed = 0;
            member->motion.desired_speed = 0;
            member->motion.turn[0] = (uint16)yaw;
            game_update_object_state(member);
            movement_x = member_formation->correction_x;
            movement_x += object->motion.acceleration.vx;
            member->motion.coords[0] += movement_x;
            movement_y = member_formation->correction_y;
            movement_y += object->motion.acceleration.vy;
            member->motion.coords[1] += movement_y;
            member->motion.coords[2] = member->motion.coords[2] + member_formation->correction_z + object->motion.acceleration.vz;
            member->motion.speed = object->motion.speed;
            member->motion.turn[2] = object->motion.turn[2];
        }
        if (formation->prev_hit_vx != 0xFFFFFFFF)
        {
            hit_vx = member->hit_vel.vx;
            if (member_formation->prev_hit_vx != hit_vx)
            {
                attacker = member->hit_src.object;
                attacker_kind = attacker ? attacker->kind : 0;
                if (attacker && attacker_kind != member->kind && !(attacker_kind == 102 && member->kind == 1))
                    hit_sum += hit_vx * attacker_kind;
            }
        }
        member_formation->prev_hit_vx = member->hit_vel.vx;
        member_count = grp->count;
        ++member_idx;
    }
    if (hit_sum != 0 || object->formation_mode == 255)
    {
        if (object != NULL && object->kind != 0)
        {
            flags = object->flags;
            object->update_ticks = 1;
            object->formation_mode = 0;
            if (flags & 1)
                object->flags = flags ^ 1;
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            ship_tasks_dispatch(object);
            grp = &formations.grps[formation->grp_idx];
        }
        member_count = grp->count;
        member_idx = 0;
        while ((sint32)member_idx < (sint32)member_count)
        {
            member = grp->members[member_idx].object;
            if (member != NULL && member->kind != 0)
            {
                flags = member->flags;
                member->formation_mode = 0;
                if (flags & 1)
                    member->flags = flags ^ 1;
                member->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
                ship_tasks_dispatch(member);
                grp = &formations.grps[formation->grp_idx];
            }
            member_count = grp->count;
            ++member_idx;
        }
        grp->count = 0;
    }
    if (formation->prev_hit_vx == 0xFFFFFFFF)
        formation->prev_hit_vx = 0;
}
