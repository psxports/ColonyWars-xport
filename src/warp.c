#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

void warp_create_gate_behind_player(void)
{
    GAME_OBJECT *player = object_pool.player;
    GAME_OBJECT *object;
    uint32 pos[3], basis_component, axis, ship_id, script_idx;
    FUNCTION_MARKER(0x800A1140, "GAME.OVL");
    pos[0] = player->motion.coords[0];
    pos[1] = player->motion.coords[1];
    pos[2] = player->motion.coords[2];
    for (axis = 0; axis < 3; ++axis)
    {
        basis_component = player->rot.m[2][axis];
        pos[axis] -= (uint32)((sint32)(basis_component * 80000) >> 12);
    }
    while ((sint32)game_distance_to_nearest_large_ship(pos) <= 79999)
    {
        player = object_pool.player;
        for (axis = 0; axis < 3; ++axis)
        {
            basis_component = player->rot.m[1][axis];
            pos[axis] -= (uint32)((sint32)(basis_component * 20000) >> 12);
        }
    }
    for (ship_id = 0, script_idx = 0; ship_id < 20; ++ship_id, ++script_idx)
    {
        if (script_ships[script_idx].category != 1)
            continue;
        if ((sint16)script_ships[script_idx].size != 1)
            continue;
        object = object_create(0, pos[0], pos[1], pos[2], 0);
        matrix_set_identity(&object->rot);
        object->update = (OBJECT_CALLBACK){warp_update_jumpgate, NULL, NULL};
        object->action_state = 0;
        object->action.gate.ship = ship_id;
        object->action.gate.task_list = 0xFFFFFFFF;
        object->action.gate.remaining = 1;
        object->action.gate.scale_shift = 0;
        object->kind = 0;
        object->identifier = ship_id;
        break;
    }
}

static void warp_prepare_departure(GAME_OBJECT *object)
{
    object->motion.turn[0] = 0;
    object->motion.turn[1] = 0;
    object->motion.turn[2] = 0;
    object->motion.desired_speed = script_ships[object->identifier].speed << 1;
}

void warp_update_ship_departure(GAME_OBJECT *object)
{
    uint32 state, ticks, axis, forward, pos[3];
    GAME_OBJECT *view;
    uint32 grid_idx, distance, prev_distance;
    sint32 slot;
    FUNCTION_MARKER(0x800A7864, "GAME.OVL");
    state = object->action_state;
    switch (state)
    {
        case 0:
            ticks = object->action_timer - 1;
            object->action_timer = ticks;
            if ((sint32)ticks <= 0)
            {
                object->action_state = 1;
            }
            else
            {
                warp_prepare_departure(object);
            }
            break;
        case 1:
            for (axis = 0; axis < 3; ++axis)
            {
                forward = object->rot.m[axis][2];
                pos[axis] = object->motion.coords[axis] + forward * 10;
            }
            slot = warp_alloc_departure(pos, &object->rot, object);
            if (slot < 0)
                break;
            object->action.warp.slot = slot;
            object->action_state = 2;
            if (object->flags & 0x10)
            {
                grid_idx = object->action.warp.slot;
                game_flight.warp[grid_idx].scale_shift = 2;
            }
            break;
        case 2:
        case 3:
            grid_idx = object->action.warp.slot;
            if (state == 2)
            {
                game_flight.warp[grid_idx].active = 1;
            }
            else
            {
                game_flight.warp[grid_idx].state = 6;
                grid_idx = object->action.warp.slot;
                game_flight.warp[grid_idx].timer = 255;
            }
            grid_idx = object->action.warp.slot;
            distance = vector_len_approx((sint32)(game_flight.warp[grid_idx].pos.x - object->motion.coords[0]), (sint32)(game_flight.warp[grid_idx].pos.y - object->motion.coords[1]), (sint32)(game_flight.warp[grid_idx].pos.z - object->motion.coords[2]));
            if (state == 2)
            {
                prev_distance = object->action.warp.prev_distance;
                target_geometry.distance = distance;
                if ((sint32)prev_distance < (sint32)distance)
                    object->action_state = 3;
                else
                    object->action.warp.prev_distance = distance;
            }
            else
            {
                target_geometry.distance = distance;
                if ((sint32)distance < 20001)
                    break;
                object->action_state = 4;
                view = object_pool.player_view;
                object->on_hit = NULL;
                object->col_mode = 0;
                if (object != view)
                {
                    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
                    object->flags = 0x2000;
                    object->lights = NULL;
                }
                else
                {
                    game_flight.sequence.player_hidden = 1;
                }
                grid_idx = object->action.warp.slot;
                game_flight.warp[grid_idx].timer = 0;
            }
            break;
        case 4:
            if (game_flight.warp[object->action.warp.slot].state != 0)
                break;
            if (object != object_pool.player_view)
            {
                object_invoke(object->remove, object);
            }
            return;
        default:
            break;
    }
    game_update_object_state(object);
    game_update_object_movement(object);
}

void warp_update_jumpgate(GAME_OBJECT *object)
{
    GAME_OBJECT *ship;
    uint32 grid_idx, scale_shift, task_list, ship_id, clip_idx, speed;
    uint32 distance, remaining, ticks, name_slot;
    static const sint16 arrival_clips[4] = {192, 228, 264, 300};
    uint32 clip_offset;
    sint32 allocated;
    FUNCTION_MARKER(0x800A7CCC, "GAME.OVL");
    if (object->action_state == 0)
    {
        VECTOR pos;
        pos.vx = object->motion.coords[0];
        pos.vy = object->motion.coords[1];
        pos.vz = object->motion.coords[2];
        allocated = warp_alloc_arrival(&pos, &object->rot, object);
        if (allocated >= 0)
        {
            object->action_state = 1;
            object->action.gate.slot = allocated;
            scale_shift = object->action.gate.scale_shift;
            game_flight.warp[(uint32)allocated].scale_shift = scale_shift;
        }
    }
    switch ((object->action_state))
    {
        case 1:
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].active = 1;
            if (game_flight.warp[object->action.gate.slot].state != 9)
                return;
            ship = game_spawn_script_ship(object->action.gate.ship, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0, 0, 0);
            grid_idx = object->action.gate.slot;
            matrix_copy_rot(&ship->rot, &game_flight.warp[grid_idx].matrix);
            task_list = object->action.gate.task_list;
            if (task_list != 0xFFFFFFFF)
            {
                ship_tasks_assign(ship, task_list);
            }
            else
            {
                ship_tasks_assign(ship, object->identifier);
                ship->flags |= 0x10000000;
            }
            if (ship->flags & 0x10)
            {
                ship->systems.grid.mode = 2;
            }
            ship_id = ship->identifier;
            ship->update = (OBJECT_CALLBACK){game_update_delayed_ship_behavior, NULL, NULL};
            speed = script_ships[ship_id].speed;
            ship->motion.vel.y = ((uint32)ship->rot.m[1][2]) << 6;
            ship->motion.vel.x = ((uint32)ship->rot.m[0][2]) << 6;
            ship->action_timer = 60;
            ship->motion.speed = speed << 1;
            ship->motion.desired_speed = speed << 1;
            ship->motion.vel.z = ((uint32)ship->rot.m[2][2]) << 6;
            ship->action.delayed_attack = object->action.gate.task_list == 0xFFFFFFFF ? 1 : 0;
            name_slot = ship->name_slot;
            hud_queue_ship_message("%s Opening JUMPGATE", name_slot);
            grid_idx = object->action.gate.slot;
            object->task_target.object = ship;
            game_flight.warp[grid_idx].object = ship;
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].state = 6;
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].timer = 255;
            object->action_state = 2;
            return;
        case 2:
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].state = 6;
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].timer = 255;
            ship = object->task_target.object;
            glow_draw_star(ship->motion.coords, 0x808080, 9000);
            grid_idx = object->action.gate.slot;
            ship = object->task_target.object;
            distance = vector_len_approx((sint32)(game_flight.warp[grid_idx].pos.x - ship->motion.coords[0]), (sint32)(game_flight.warp[grid_idx].pos.y - ship->motion.coords[1]), (sint32)(game_flight.warp[grid_idx].pos.z - ship->motion.coords[2]));
            target_geometry.distance = distance;
            if ((sint32)distance < 20001)
                return;
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].state = 9;
            grid_idx = object->action.gate.slot;
            game_flight.warp[grid_idx].timer = 128;
            remaining = object->action.gate.remaining - 1;
            object->action.gate.remaining = remaining;
            if ((sint32)remaining > 0)
            {
                object->action_state = 4;
                object->action_timer = 60;
            }
            else
            {
                object->action_state = 3;
            }
            return;
        case 3:
            grid_idx = object->action.gate.slot;
            if (game_flight.warp[grid_idx].state != 0)
                return;
            game_flight.warp[grid_idx].active = 0;
            if (object->action.gate.task_list == 0xFFFFFFFF)
            {
                object_invoke(object->remove, object);
                return;
            }
            ship_id = object->action.gate.ship;
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            if (script_ships[ship_id].category != 3 || sound_scene.arrival_reported != 0)
                return;
            if (game_count_small_league_nonplayers() == 0 || random_between(0, 100) >= 15)
                return;
            if (stream_slots.active->state != 0)
                return;
            clip_offset = random_between(0, 2);
            clip_idx = arrival_clips[sound_scene.radio_voice_variant];
            clip_idx += clip_offset;
            gameplay_scratch = clip_idx;
            stream_request_voice(stream_clip(&scene_state.mission_sector_idx, clip_idx), &audio_settings.voice, 1, 0, NULL);
            sound_scene.arrival_reported = 1;
            return;
        case 4:
            ticks = object->action_timer - 1;
            object->action_timer = ticks;
            if ((sint32)ticks <= 0)
                object->action_state = 1;
            return;
        default:
            return;
    }
}

static uint32 warp_entry_dir(uint32 delta[3])
{
    uint32 axis, radial_len, numerator;
    delta[0] = sky_mesh.radial_offset.vx;
    delta[1] = sky_mesh.radial_offset.vy;
    delta[2] = sky_mesh.radial_offset.vz;
    radial_len = vector_len_approx((sint32)delta[0], (sint32)delta[1], (sint32)delta[2]);
    for (axis = 0; axis < 3; ++axis)
    {
        numerator = delta[axis] << 12;
        if (radial_len == 0 || numerator == 0x80000000 && radial_len == 0xFFFFFFFF)
            abort();
        delta[axis] = (sint32)numerator / (sint32)radial_len;
    }
    return radial_len;
}

void warp_update_ship_entry(GAME_OBJECT *object)
{
    static const sint32 offsets[3][3] = {
        {0,       0,       0},
        {160000,  -160000, 0},
        {-160000, 160000,  0},
    };
    const sint32 *lod_distances;
    GAME_OBJECT *target;
    uint32 axis, offset_idx, break_up_titan = 0, ship_id, next_offset;
    uint32 delta[3], radial_len, ship_coord, target_yaw, radial_component, target_coord, offset, target_pitch, camera_coord, flags, seed, jitter, extent;
    OBJECT_MOTION *camera;
    uint32 spread, glow_pos[3], in_range;
    VECTOR dir, up;
    FUNCTION_MARKER(0x800A853C, "GAME.OVL");
    target = object->task_target.object;
    if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) == 0x50002)
    {
        ship_id = object->identifier;
        if ((sint16)script_ships[ship_id].size == 2)
            break_up_titan = strcmp(script_ships[ship_id].model_name, "NTITAN") == 0;
    }
    if (break_up_titan)
    {
        radial_len = warp_entry_dir(delta);
        for (axis = 0; axis < 3; ++axis)
        {
            if (axis == 2)
                gameplay_scratch = radial_len;
            ship_coord = object->motion.coords[axis];
            object->motion.coords[axis] = ship_coord + delta[axis] * 1000;
        }
        game_set_scr_tint(255, 255, 255);
        for (axis = 0; axis < 3; ++axis)
        {
            ship_coord = object->motion.coords[axis];
            target_coord = target->motion.coords[axis];
            delta[axis] = ship_coord - target_coord;
        }
        for (;;)
        {
            in_range = 1;
            for (axis = 0; axis < 3; ++axis)
            {
                if ((sint32)((sint32)delta[axis] < 0 ? 0 - delta[axis] : delta[axis]) >= 16385)
                {
                    in_range = 0;
                    break;
                }
            }
            if (in_range)
                break;
            delta[0] = (sint32)delta[0] >> 1;
            delta[1] = (sint32)delta[1] >> 1;
            delta[2] = (sint32)delta[2] >> 1;
        }
        dir.vx = delta[0];
        dir.vy = delta[1];
        dir.vz = delta[2];
        vector_normalize(&dir, &dir);
        up.vx = 0;
        up.vy = -ONE;
        up.vz = 0;
        object_basis_from_vectors(&dir, &up, object);
        object->motion.vel.x = (0u - dir.vx) << 11;
        object->motion.vel.y = (0u - dir.vy) << 11;
        object->motion.vel.z = (0u - dir.vz) << 11;
        game_emit_model_breakup(object);
        object_invoke(object->remove, object);
        return;
    }
    if (object->action_state == 0)
    {
        if (!(object->flags & 0x10))
        {
            offset_idx = scene_state.entry_offset_idx;
            XASSERT(offset_idx < 3);
            object->motion.coords[0] += offsets[offset_idx][0];
            ship_coord = object->motion.coords[1];
            offset = offsets[offset_idx][1];
            next_offset = offset_idx + 1;
            scene_state.entry_offset_idx = next_offset;
            object->motion.coords[1] = ship_coord + offset;
            ship_coord = object->motion.coords[2];
            offset = offsets[offset_idx][2];
            gameplay_scratch = offset_idx * 3;
            object->motion.coords[2] = ship_coord + offset;
            if ((sint32)next_offset >= 3)
                scene_state.entry_offset_idx = 0;
        }
        radial_len = warp_entry_dir(delta);
        flags = object->flags;
        gameplay_scratch = radial_len;
        seed = random_streams.scene_seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        extent = (seed & 2047) + ((flags & 0x10) ? 3000 : 300);
        random_streams.scene_seed = seed;
        object->motion.coords[0] += delta[0] * extent;
        object->motion.coords[1] += delta[1] * extent;
        object->motion.coords[2] += delta[2] * extent;
        gameplay_scratch = (object->flags & 0x10) ? 100000 : 10000;
        spread = gameplay_scratch;
        jitter = random_between((sint32)(0 - spread), (sint32)spread);
        spread = gameplay_scratch;
        object->motion.coords[0] += jitter;
        jitter = random_between((sint32)(0 - spread), (sint32)spread);
        spread = gameplay_scratch;
        object->motion.coords[1] += jitter;
        jitter = random_between((sint32)(0 - spread), (sint32)spread);
        lod_distances = object->lod_distances;
        object->action_state = 1;
        object->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
        object->draw_distance = 0x07FFFFFF;
        object->lod_distances = NULL;
        object->action.entry_glow_ticks = 30;
        object->motion.coords[2] += jitter;
        object->entry_lod_distances = lod_distances;
        game_set_scr_tint(128, 128, 128);
        game_attach_object_trail(object, 2);
        target_measure_angles(object, target, 0);
        target_yaw = target_geometry.yaw;
        target_pitch = target_geometry.pitch;
        object->motion.angles[OBJECT_YAW] = target_yaw;
        object->motion.angles[OBJECT_PITCH] = target_pitch;
        return;
    }
    if (object->action_state != 1)
        return;
    if ((sint32)object->action.entry_glow_ticks > 0)
    {
        camera = camera_state.active;
        object->action.entry_glow_ticks -= 1;
        for (axis = 0; axis < 3; ++axis)
        {
            radial_component = (axis == 0 ? sky_mesh.radial_offset.vx : axis == 1 ? sky_mesh.radial_offset.vy : sky_mesh.radial_offset.vz);
            camera_coord = camera->coords[axis];
            glow_pos[axis] = radial_component + camera_coord;
        }
        glow_draw_star(glow_pos, 0xFFFFFF, object->action.entry_glow_ticks * 50);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        ship_coord = object->motion.coords[axis];
        target_coord = target->motion.coords[axis];
        delta[axis] = ship_coord - target_coord;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        ship_coord = object->motion.coords[axis];
        object->motion.coords[axis] = ship_coord - ((sint32)delta[axis] >> 4);
    }
    if ((sint32)((sint32)delta[0] < 0 ? 0 - delta[0] : delta[0]) >= 4096)
        return;
    flags = object->flags;
    if (flags & 0x2000)
        object->flags = flags ^ 0x2000;
    object->motion.desired_speed = 0;
    object->motion.speed = 0;
    object->motion.acceleration.vx = 0;
    object->motion.vel.x = 0;
    object->motion.acceleration.vy = 0;
    object->motion.vel.y = 0;
    object->motion.acceleration.vz = 0;
    object->motion.vel.z = 0;
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    game_detach_object_trails(object);
}

void warp_update_timed_departure(GAME_OBJECT *object)
{
    uint32 yaw, pitch, ticks;
    FUNCTION_MARKER(0x800A8D44, "GAME.OVL");
    if (object->action_state == 0)
    {
        target_set_relative_angles(object, (((uint32)sky_mesh.radial_offset.vx) << 16) - object->motion.coords[0], (((uint32)sky_mesh.radial_offset.vy) << 16) - object->motion.coords[1], (((uint32)sky_mesh.radial_offset.vz) << 16) - object->motion.coords[2]);
        yaw = target_geometry.yaw;
        pitch = target_geometry.pitch;
        object->motion.turn[0] = (uint16)yaw;
        object->motion.turn[1] = (uint16)pitch;
        if ((sint32)(((sint32)yaw < 0 ? 0 - yaw : yaw) + ((sint32)pitch < 0 ? 0 - pitch : pitch)) < 2)
        {
            object->action_state = 1;
            object->action_timer = 180;
            object->motion.desired_speed = 0xC35000;
            object->motion.speed_step = 70000;
        }
    }
    else if (object->action_state == 1)
    {
        ticks = object->action_timer - 1;
        object->action_timer = ticks;
        if ((sint32)ticks <= 0)
        {
            object_invoke(object->remove, object);
            return;
        }
    }
    game_update_object_state(object);
    game_update_object_movement(object);
}

void warp_update_lifetime(GAME_OBJECT *object)
{
    uint32 ticks = sky_mesh.warphole_ticks;
    uint32 identifier;
    FUNCTION_MARKER(0x800AB06C, "GAME.OVL");
    --ticks;
    sky_mesh.warphole_ticks = ticks;
    if ((sint32)ticks > 0)
        return;
    hud_queue_message("THE WARPHOLE HAS CLOSED");
    identifier = object->identifier;
    ++script_ships[identifier].destroyed;
    object_invoke(object->remove, object);
}

static void warp_draw_impact_glow(const VECTOR *pos, uint32 unused_radius, uint32 color, uint32 unused_phase)
{
    FUNCTION_MARKER(0x800AB878, "GAME.OVL");
    uint32 coords[3];
    coords[0] = pos->vx;
    coords[1] = pos->vy;
    coords[2] = pos->vz;
    glow_draw_star(coords, color, 200000);
}

static void warp_randomize_particle_vel(uint32 vel[3])
{
    uint32 seed_x, seed_y, seed_z;
    seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
    vel[0] = ((seed_x & 4095) - 2048) << 7;
    seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
    vel[1] = ((seed_y & 4095) - 2048) << 7;
    seed_z = (sint32)seed_y >> 1 ^ seed_y << 3;
    vel[2] = ((seed_z & 4095) - 2048) << 7;
    random_streams.scene_seed = seed_x;
    random_streams.scene_seed = seed_y;
    random_streams.scene_seed = seed_z;
}

void warp_update_planet_fire(GAME_OBJECT *object)
{
    const uint32 colors[4] = {0xA0A000, 0x808000, 0x606000, 0x303000};
    const uint32 glows[4] = {0xFFFFFF, 0xC0C0C0, 0x808080, 0x404040};
    GAME_OBJECT *target, *player;
    uint32 ticks, vy, vz, x, y, z;
    uint32 player_distance, target_distance, prev_distance, seed, flash_shift, phase_step;
    uint32 i, vel[3], radius;
    sint32 distance_divisor;
    VECTOR point, impact_delta;
    FUNCTION_MARKER(0x800AB270, "GAME.OVL");
    target = object->target.object;
    if (target->kind == 0)
    {
        object_invoke(object->remove, object);
        return;
    }
    if (object->action_state == 1)
    {
        if ((sint32)object->action.impact.radius < 11)
            object->action.impact.radius += 1;
        ticks = object->action_timer - 1;
        object->action_timer = ticks;
        if ((sint32)ticks <= 0)
            object->action_state = 2;
    }
    else if (object->action_state == 2)
    {
        x = object->motion.coords[0];
        player = object_pool.player;
        x += (uint32)((sint32)((uint32)object->motion.acceleration.vx) >> 3);
        object->motion.coords[0] = x;
        y = object->motion.coords[1];
        y += (uint32)((sint32)((uint32)object->motion.acceleration.vy) >> 3);
        object->motion.coords[1] = y;
        z = object->motion.coords[2];
        z += (uint32)((sint32)((uint32)object->motion.acceleration.vz) >> 3);
        object->motion.coords[2] = z;
        vy = object->motion.acceleration.vy;
        object->motion.acceleration.vx += object->task_coords[0];
        vz = object->motion.acceleration.vz;
        object->motion.acceleration.vy = vy + object->task_coords[1];
        object->motion.acceleration.vz = vz + object->task_coords[2];
        player_distance = vector_len_approx((sint32)(player->motion.coords[0] - object->motion.coords[0]), (sint32)(player->motion.coords[1] - object->motion.coords[1]), (sint32)(player->motion.coords[2] - object->motion.coords[2]));
        distance_divisor = (sint32)player_distance >> 4;
        if (distance_divisor == 0)
            abort();
        y = object->motion.coords[1];
        z = object->motion.coords[2];
        target_geometry.distance = player_distance;
        object->action.impact.radius = (uint32)(250000 / distance_divisor) + 11;
        target_distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - y), (sint32)(target->motion.coords[2] - z));
        prev_distance = object->action.impact.distance;
        target_geometry.distance = target_distance;
        if ((sint32)prev_distance < (sint32)target_distance)
        {
            weapons_get_mount_offset(target, object, &point);
            ApplyMatrixLV(&target->rot, &point, &point);
            point.vx += target->motion.coords[0];
            point.vy += target->motion.coords[1];
            point.vz += target->motion.coords[2];
            sound_play_at_listener(&point, 4, camera_state.active);
            seed = random_streams.scene_seed;
            seed = (sint32)seed >> 1 ^ seed << 3;
            flash_shift = target->render.scale_shift;
            random_streams.scene_seed = seed;
            game_emit_sized_fragment_flash(&point, ((seed & 127) + 384) << (flash_shift & 31));
            game_emit_projectile_impact(point.vx, point.vy, point.vz);
            for (i = 0; i < 32; ++i)
            {
                warp_randomize_particle_vel(vel);
                game_emit_wide_particles(2, point.vx, point.vy, point.vz, vel[0], vel[1], vel[2]);
                warp_randomize_particle_vel(vel);
                game_emit_narrow_particles(2, point.vx, point.vy, point.vz, vel[0], vel[1], vel[2]);
            }
            warp_create_planet_fire(target);
            impact_delta.vx = object->motion.coords[0] - target->motion.coords[0];
            impact_delta.vy = object->motion.coords[1] - target->motion.coords[1];
            impact_delta.vz = object->motion.coords[2] - target->motion.coords[2];
            game_handle_ship_hit(target, &point, &impact_delta, 0, 0, 1, DAMAGE_PLANET_FIRE);
            object_invoke(object->remove, object);
            return;
        }
        object->action.impact.distance = target_distance;
    }
    phase_step = object->action.impact.scale;
    object->action.impact.phase += object->action.impact.scale;
    if ((sint32)phase_step < 320)
        object->action.impact.scale = phase_step + 1;
    point.vx = object->motion.coords[0];
    point.vy = object->motion.coords[1];
    point.vz = object->motion.coords[2];
    for (i = 0; i < 4; ++i)
    {
        if (i != 0)
        {
            point.vx = (uint32)point.vx - (uint32)((sint32)((uint32)object->motion.acceleration.vx) >> 4);
            point.vy = (uint32)point.vy - (uint32)((sint32)((uint32)object->motion.acceleration.vy) >> 4);
            point.vz = (uint32)point.vz - (uint32)((sint32)((uint32)object->motion.acceleration.vz) >> 4);
        }
        glow_draw_radial(&point, object->action.impact.radius, colors[i], 0);
        radius = object->action.impact.radius;
        radius = (sint32)(radius * 5) >> 2;
        warp_draw_impact_glow(&point, radius, glows[i], object->action.impact.phase);
    }
}

static uint32 warp_reduce_camera_drift(uint32 speed, uint32 amount)
{
    uint32 difference;
    FUNCTION_MARKER(0x800E62AC, "GAME.OVL");
    difference = speed - amount;
    return difference & -((difference ^ speed) != 0);
}

static void warp_update_camera(GAME_OBJECT *object)
{
    TRANSITION_CAMERA *transition = &game_flight.transition_camera;
    VECTOR dir;
    const uint32 *camera_coords;
    OBJECT_MOTION *camera;
    GAME_OBJECT *parent, *player_view, *player;
    uint32 axis, forward_z, parent_coord, backward, sideways, reduced_speed, abs_component, right_z, drift_component, x, y, z, thrust_scale, drift_x;
    FUNCTION_MARKER(0x800E62C8, "GAME.OVL");
    parent = object->task_target.object;
    player_view = object_pool.player_view;
    player = object_pool.player;
    camera = camera_state.active;
    object->action_timer += 1;
    player_view->render.scale_shift = 0;
    for (axis = 0; axis < 2; ++axis)
    {
        parent_coord = parent->motion.coords[axis];
        backward = (sint32)(0 - ((((uint32)(sint32)parent->rot.m[axis][2]) * 13) << 12)) >> 12;
        sideways = (sint32)(((uint32)(sint32)player->rot.m[0][axis]) * 45000) >> 11;
        camera->coords[axis] = parent_coord + backward + sideways;
    }
    forward_z = parent->rot.m[2][2];
    parent_coord = parent->motion.coords[2];
    right_z = player->rot.m[0][2];
    camera->acceleration.vx = 0;
    camera->vel.x = 0;
    camera->acceleration.vy = 0;
    camera->vel.y = 0;
    camera->acceleration.vz = 0;
    camera->vel.z = 0;
    camera->coords[2] = parent_coord + ((sint32)(0 - ((forward_z * 13) << 12)) >> 12) + ((uint32)((sint32)(right_z * 45000) >> 11));

    if (vector_len_approx((sint32)(parent->motion.coords[0] - player->motion.coords[0]), (sint32)(parent->motion.coords[1] - player->motion.coords[1]), (sint32)(parent->motion.coords[2] - player->motion.coords[2])) <= 59999)
    {
        if (transition->drifting != 0)
            goto integrate_drift;
        player = object_pool.player;
        thrust_scale = (sint32)game_flight.thrust_limit >> 6;
        transition->vel.x = (sint32)(player->task_coords[0] * thrust_scale) >> 12;
        transition->vel.y = (sint32)(player->task_coords[1] * thrust_scale) >> 12;
        camera = camera_state.active;
        transition->vel.z = (sint32)(player->task_coords[2] * thrust_scale) >> 12;
        camera_coords = camera->coords;
        transition->offset.x = player->motion.coords[0] - camera_coords[0];
        transition->offset.y = player->motion.coords[1] - camera_coords[1];
        transition->offset.z = player->motion.coords[2] - camera_coords[2];
        transition->drifting = 1;
    }
    if (transition->drifting != 0)
        goto integrate_drift;
    player = object_pool.player;
    camera_coords = (camera_state.active)->coords;
    dir.vx = player->motion.coords[0] - camera_coords[0];
    dir.vy = player->motion.coords[1] - camera_coords[1];
    dir.vz = player->motion.coords[2] - camera_coords[2];
    goto bound_dir;
integrate_drift:
    drift_x = transition->vel.x;
    x = transition->offset.x;
    y = transition->offset.y;
    z = transition->offset.z;
    dir.vx = x;
    dir.vy = y;
    dir.vz = z;
    transition->offset.x = x + drift_x;

    transition->offset.y = y + transition->vel.y;
    transition->offset.z = z + transition->vel.z;
    reduced_speed = warp_reduce_camera_drift(drift_x, (uint32)((sint32)drift_x >> 4));
    drift_component = transition->vel.y;
    transition->vel.x = reduced_speed;
    reduced_speed = warp_reduce_camera_drift(drift_component, (uint32)((sint32)drift_component >> 4));
    drift_component = transition->vel.z;
    transition->vel.y = reduced_speed;
    transition->vel.z = warp_reduce_camera_drift(drift_component, (uint32)((sint32)drift_component >> 4));
bound_dir:
    abs_component = dir.vx;
    if ((sint32)abs_component < 0)
        abs_component = 0 - abs_component;
    if ((sint32)abs_component >= 16385)
        goto halve_dir;
    abs_component = dir.vy;
    if ((sint32)abs_component < 0)
        abs_component = 0 - abs_component;
    if ((sint32)abs_component >= 16385)
        goto halve_dir;
    abs_component = dir.vz;
    if ((sint32)abs_component < 0)
        abs_component = 0 - abs_component;
    if ((sint32)abs_component < 16385)
        goto build_axes;
halve_dir:
    for (;;)
    {
        x = dir.vx >> 1;
        dir.vx = x;
        y = dir.vy;
        z = dir.vz;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
        dir.vy = y;
        dir.vz = z;
        if ((sint32)((sint32)x < 0 ? 0 - x : x) >= 16385)
            continue;
        if ((sint32)((sint32)y < 0 ? 0 - y : y) >= 16385)
            continue;
        if ((sint32)((sint32)z < 0 ? 0 - z : z) < 16385)
            break;
    }
build_axes:
    player = object_pool.player;
    camera_state.up.vx = 0 - ((uint32)(sint32)player->rot.m[1][0]);
    camera_state.up.vy = 0 - ((uint32)(sint32)player->rot.m[1][1]);
    camera_state.up.vz = 0 - ((uint32)(sint32)player->rot.m[1][2]);
    camera_build_axes(&dir, &camera_state.up);
    camera_apply_vertical_scale();
}

static void warp_create_camera(GAME_OBJECT *parent)
{
    GAME_OBJECT *player, *camera;
    FUNCTION_MARKER(0x800E67B8, "GAME.OVL");
    player = object_pool.player;

    camera = object_create(0, player->motion.coords[0], player->motion.coords[1], player->motion.coords[2], 0);
    player = object_pool.player;
    camera->task_target.object = parent;
    player->action.warp_waiting = 0;
    matrix_copy_rot(&camera->rot, &player->rot);
    camera->update = (OBJECT_CALLBACK){warp_update_camera, NULL, NULL};
    camera->action_timer = 0;
    game_flight.transition_camera.drifting = 0;
}

static void warp_update_approach(GAME_OBJECT *object)
{
    VECTOR to_gate;
    GAME_OBJECT *parent;
    uint32 coord, x, y, z, movement, axis;
    sint32 distance;
    FUNCTION_MARKER(0x800E683C, "GAME.OVL");
    parent = object->task_target.object;
    to_gate.vx = parent->motion.coords[0] - object->motion.coords[0];
    parent = object->task_target.object;
    to_gate.vy = parent->motion.coords[1] - object->motion.coords[1];
    parent = object->task_target.object;
    to_gate.vz = parent->motion.coords[2] - object->motion.coords[2];
    distance = vector_len_approx(to_gate.vx, to_gate.vy, to_gate.vz);
    target_geometry.distance = distance;
    if (distance < 10000)
        object->action.approaching = 0;
    if (object->action.approaching == 1)
    {
        for (;;)
        {
            x = to_gate.vx;
            y = to_gate.vy;
            z = to_gate.vz;
            if ((sint32)x < 0)
                x = 0 - x;
            if ((sint32)y < 0)
                y = 0 - y;
            if ((sint32)z < 0)
                z = 0 - z;
            if ((sint32)x < 32001 && (sint32)y < 32001 && (sint32)z < 32001)
                break;
            to_gate.vx >>= 1;
            to_gate.vy >>= 1;
            to_gate.vz >>= 1;
        }
        vector_normalize(&to_gate, &object->task_offset);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        movement = object->task_coords[axis] * ((sint32)game_flight.thrust_limit >> 4);
        coord = object->motion.coords[axis];
        object->motion.coords[axis] = coord + ((sint32)movement >> 12);
    }
}

static void warp_update_training_gate(GAME_OBJECT *object)
{
    VECTOR to_player, local_dir;
    OBJECT_MOTION *camera;
    GAME_OBJECT *player;
    uint32 abs_z, state, slot, distance, gate_x, player_y, gate_y, player_z, gate_z, yaw, pitch;
    sint32 player_distance;
    FUNCTION_MARKER(0x800E6A2C, "GAME.OVL");
    player = object_pool.player;
    to_player.vx = player->motion.coords[0] - object->motion.coords[0];
    to_player.vy = player->motion.coords[1] - object->motion.coords[1];
    to_player.vz = player->motion.coords[2] - object->motion.coords[2];
    player_distance = vector_len_approx(to_player.vx, to_player.vy, to_player.vz);
    state = object->action_state;
    target_geometry.distance = player_distance;
    switch (state)
    {
        case 0:
            if (game_flight.warp[object->action.warp_slot].state == 9)
                object->action_state = 1;
            break;
        case 1:
            slot = object->action.warp_slot;
            distance = target_geometry.distance;
            game_flight.warp[slot].timer = 255;
            slot = object->action.warp_slot;
            game_flight.warp[slot].state = 9;
            if ((sint32)distance > 129999)
                break;
            player = object_pool.player;
            player->task_target.object = object;
            player->motion.coords[0] -= (uint32)((sint32)(((uint32)(sint32)player->rot.m[2][0]) * 625) >> 6);
            player_y = player->motion.coords[1];
            player_y -= (uint32)((sint32)(((uint32)(sint32)player->rot.m[2][1]) * 625) >> 6);
            player->motion.coords[1] = player_y;
            player_z = player->motion.coords[2];

            player_z -= (uint32)((sint32)(((uint32)(sint32)player->rot.m[2][2]) * 625) >> 6);
            player->motion.coords[2] = player_z;

            target_set_relative_angles(player, object->motion.coords[0] - player->motion.coords[0], object->motion.coords[1] - player->motion.coords[1], object->motion.coords[2] - player_z);

            flight_apply_rot(&object_pool.player->rot, target_geometry.yaw, 0 - target_geometry.pitch, 0);
            matrix_normalize(&object_pool.player->rot, 1);
            matrix_copy_rot(&camera_state.view, &object_pool.player->rot);
            player = object_pool.player;

            gate_x = player->motion.coords[0] + ((sint32)(((uint32)(sint32)player->rot.m[2][0]) * 35000) >> 10);
            slot = object->action.warp_slot;
            object->motion.coords[0] = gate_x;
            game_flight.warp[slot].pos.x = gate_x;

            gate_y = player->motion.coords[1] + ((sint32)(((uint32)(sint32)player->rot.m[2][1]) * 35000) >> 10);
            slot = object->action.warp_slot;
            object->motion.coords[1] = gate_y;
            game_flight.warp[slot].pos.y = gate_y;

            gate_z = player->motion.coords[2] + ((sint32)(((uint32)(sint32)player->rot.m[2][2]) * 35000) >> 10);
            slot = object->action.warp_slot;
            object->motion.coords[2] = gate_z;
            game_flight.warp[slot].pos.z = gate_z;
            camera_state.view.m[0][0] = (sint16)((sint32)((uint32)(sint32)camera_state.view.m[0][0] << 3) / 5);
            camera_state.view.m[0][1] = (sint16)((sint32)((uint32)(sint32)camera_state.view.m[0][1] << 3) / 5);
            camera_state.view.m[0][2] = (sint16)((sint32)((uint32)(sint32)camera_state.view.m[0][2] << 3) / 5);
            memcpy(camera_state.render.m, camera_state.view.m, sizeof(camera_state.render.m));
            camera_dispatch();
            object->action_state = 2;
            break;
        case 2:
            slot = object->action.warp_slot;
            camera = camera_state.follow_camera;
            camera_state.mode = 4;
            game_flight.warp[slot].timer = 255;
            slot = object->action.warp_slot;
            player = object_pool.player;
            camera_state.alternate_follow = 1;
            camera_state.active = camera;
            camera_state.subject.object = player;
            camera_state.subject.loading = NULL;
            game_flight.warp[slot].state = 9;
            mission_state.controls_enabled = ((uint16)0);
            light_refresh_scene();
            render_set_reduced_height(512);
            warp_create_camera(object);
            distance = target_geometry.distance;
            player = object_pool.player;
            player->update = (OBJECT_CALLBACK){warp_update_approach, NULL, NULL};
            player->kind = 0;
            player->action.approaching = 1;
            object->action.warp_waiting = 0;
            object->action.warp_distance = distance + 1000;
            object->action_state = 3;
            sound_suspend_engines();
            break;
        case 3:
            slot = object->action.warp_slot;
            game_flight.warp[slot].timer = 255;
            slot = object->action.warp_slot;
            game_flight.warp[slot].state = 9;
            distance = target_geometry.distance;
            if ((sint32)object->action.warp_distance < (sint32)distance)
            {
                slot = object->action.warp_slot;
                game_flight.warp[slot].state = 5;
                object->action_state = 4;
            }
            else
                object->action.warp_distance = distance;
            break;
        case 4:
            slot = object->action.warp_slot;
            game_flight.warp[slot].state = 6;
            if ((sint32)target_geometry.distance > 60000)
            {
                player = object_pool.player;
                object->action_state = 5;
                player->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
                player->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
                slot = object->action.warp_slot;
                game_flight.warp[slot].timer = 0;
            }
            break;
        case 5:
            if (game_flight.warp[object->action.warp_slot].state == 0)
                training.warp_finished = 1;
            break;
        default:
            break;
    }
    if (object->action.warp_waiting == 0)
        return;
    to_player.vx = 0 - (uint32)to_player.vx;
    to_player.vz = 0 - (uint32)to_player.vz;
    to_player.vy = 0 - (uint32)to_player.vy;
    matrix_apply_transposed(&object->rot, &to_player, &local_dir);
    yaw = ratan2(local_dir.vx, local_dir.vz);
    object->motion.angles[OBJECT_YAW] = yaw;
    abs_z = local_dir.vz;
    if ((sint32)abs_z < 0)
        abs_z = 0 - abs_z;
    pitch = ratan2((sint32)(0 - (uint32)local_dir.vy), (sint32)abs_z);
    object->motion.angles[OBJECT_PITCH] = pitch;
    game_rotate_object_basis(object);
    slot = object->action.warp_slot;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    matrix_copy_rot(&game_flight.warp[slot].matrix, &object->rot);
}

static void warp_begin_training_exit(GAME_OBJECT *object, uint32 completion)
{
    VECTOR pos;
    MATRIX matrix;
    GAME_OBJECT *player, *effect;
    sint32 slot;
    FUNCTION_MARKER(0x800E728C, "GAME.OVL");
    if (completion == 2)
    {
        player = object_pool.player;

        pos.vx = player->motion.coords[0] + ((sint32)(0 - ((uint32)(sint32)player->rot.m[2][0]) * 25000) >> 9);

        pos.vy = player->motion.coords[1] + ((sint32)(0 - ((uint32)(sint32)player->rot.m[2][1]) * 25000) >> 9);

        pos.vz = player->motion.coords[2] + ((sint32)(0 - ((uint32)(sint32)player->rot.m[2][2]) * 25000) >> 9);
        matrix_copy_rot(&matrix, &player->rot);
    }
    else
    {
        matrix_copy_rot(&matrix, &object->rot);
        pos.vx = object->motion.coords[0];
        pos.vy = object->motion.coords[1];
        pos.vz = object->motion.coords[2];
    }
    slot = warp_alloc_arrival(&pos, &matrix, object_pool.player);
    if (slot < 0)
        return;
    player = object_pool.player;
    game_flight.warp[slot].active = 1;
    game_flight.warp[slot].scale_shift = 2;
    player->action.warp_waiting = 1;
    effect = object_create(0, pos.vx, pos.vy, pos.vz, 0);
    effect->render.flags |= 0x00100000;
    matrix_copy_rot(&effect->rot, &matrix);
    effect->update = (OBJECT_CALLBACK){warp_update_training_gate, NULL, NULL};
    effect->col_mode = 0;
    effect->action_state = 0;
    effect->action.warp_slot = slot;
    effect->action.warp_waiting = 1;
}

void warp_wait_for_completion(GAME_OBJECT *object)
{
    uint32 completion;
    FUNCTION_MARKER(0x800E6264, "GAME.OVL");
    completion = training.completion;
    if ((sint32)completion <= 0)
        return;
    warp_begin_training_exit(object, completion);
    object_invoke(object->remove, object);
}

void warp_reuse_drone_gate(GAME_OBJECT *object)
{
    GAME_OBJECT *drone, *player;
    uint32 slot, matrix_slot;
    FUNCTION_MARKER(0x800E74A4, "GAME.OVL");
    if (training.drone_detached == 0)
    {
        drone = training.drone;
        if (drone->action_state != 4)
            return;
        drone->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        training.drone->on_hit = NULL;
        training.drone->col_mode = 0;
        training.drone->flags = 0x2000;
        training.drone->lights = NULL;
        drone = training.drone;
        training.drone_detached = 1;
        object->action.warp_slot = drone->action.warp.slot;
        drone = training.drone;
        object_invoke(drone->remove, drone);
        return;
    }
    slot = object->action.warp_slot;
    if (game_flight.warp[slot].state != 7)
        return;

    object->motion.coords[0] = game_flight.warp[slot].pos.x;
    object->motion.coords[1] = game_flight.warp[object->action.warp_slot].pos.y;
    matrix_slot = object->action.warp_slot;
    object->motion.coords[2] = game_flight.warp[object->action.warp_slot].pos.z;
    matrix_copy_rot(&object->rot, &game_flight.warp[matrix_slot].matrix);
    slot = object->action.warp_slot;
    game_flight.warp[slot].state = 9;
    slot = object->action.warp_slot;
    player = object_pool.player;
    game_flight.warp[slot].object = player;
    object->update = (OBJECT_CALLBACK){warp_update_training_gate, NULL, NULL};
    object->action_state = 0;
    object->action.warp_waiting = 1;
}

void warp_update_drone_departure(GAME_OBJECT *object)
{
    GAME_OBJECT *gate;
    uint32 use_motion_speed, ticks, ship_id, next_ship_id, ship_coord, basis_component, axis_step, slot, axis, forward, speed, gate_pos[3], movement[3], coord, prev_distance;
    sint32 allocated, distance;
    FUNCTION_MARKER(0x800E7730, "GAME.OVL");
    use_motion_speed = 0;
    switch ((object->action_state))
    {
        case 0:
            ticks = object->action_timer - 1;
            object->action_timer = ticks;
            if ((sint32)ticks > 0)
            {
                warp_prepare_departure(object);
            }
            else
                object->action_state = 1;
            use_motion_speed = 1;
            break;
        case 1:
            for (axis = 0; axis < 3; ++axis)
            {
                forward = object->rot.m[axis][2];
                ship_coord = object->motion.coords[axis];
                gate_pos[axis] = ship_coord + ((sint32)(forward * 25000) >> 9);
            }
            allocated = warp_alloc_departure(gate_pos, &object->rot, object);
            if (allocated >= 0)
            {
                gate = object_create(0, gate_pos[0], gate_pos[1], gate_pos[2], 0);
                gate->col_mode = 0;
                object->action.warp.slot = allocated;
                matrix_copy_rot(&game_flight.warp[(uint32)allocated].matrix, &object->rot);
                for (axis = 0; axis < 3; ++axis)
                {
                    slot = object->action.warp.slot;
                    basis_component = game_flight.warp[slot].matrix.m[axis][1];
                    game_flight.warp[slot].matrix.m[axis][1] = (sint16)(0 - basis_component);
                }
                for (axis = 0; axis < 3; ++axis)
                {
                    slot = object->action.warp.slot;
                    basis_component = (uint16)game_flight.warp[slot].matrix.m[axis][2];
                    game_flight.warp[slot].matrix.m[axis][2] = (sint16)basis_component;
                }
                slot = object->action.warp.slot;
                object->action_state = 2;
                game_flight.warp[slot].scale_shift = 2;
                slot = object->action.warp.slot;
                game_flight.warp[slot].active = 1;
            }
            use_motion_speed = 1;
            break;
        case 2:
            slot = object->action.warp.slot;

            use_motion_speed = game_flight.warp[slot].state != 9;

            distance = vector_len_approx((sint32)(game_flight.warp[slot].pos.x - object->motion.coords[0]), (sint32)(game_flight.warp[slot].pos.y - object->motion.coords[1]), (sint32)(game_flight.warp[slot].pos.z - object->motion.coords[2]));
            prev_distance = object->action.warp.prev_distance;
            target_geometry.distance = distance;
            if ((sint32)prev_distance < distance)
                object->action_state = 3;
            else
                object->action.warp.prev_distance = distance;
            break;
        case 3:
            slot = object->action.warp.slot;
            game_flight.warp[slot].state = 6;
            slot = object->action.warp.slot;
            game_flight.warp[slot].timer = 255;
            slot = object->action.warp.slot;

            distance = vector_len_approx((sint32)(game_flight.warp[slot].pos.x - object->motion.coords[0]), (sint32)(game_flight.warp[slot].pos.y - object->motion.coords[1]), (sint32)(game_flight.warp[slot].pos.z - object->motion.coords[2]));
            target_geometry.distance = distance;
            if (distance >= 20001)
            {
                slot = object->action.warp.slot;
                object->action_state = 4;
                object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
                object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
                object->on_hit = NULL;
                object->col_mode = 0;
                object->flags = 0x2000;
                object->lights = NULL;
                game_flight.warp[slot].timer = 0;
            }
            break;
        case 4:
            if (game_flight.warp[object->action.warp.slot].state == 0)
            {
                object_invoke(object->remove, object);
                return;
            }
            break;
        default:
            break;
    }
    if (use_motion_speed == 0)
    {
        ship_id = object->identifier;
        for (axis = 0; axis < 3; ++axis)
        {
            axis_step = ((uint32)(sint32)object->rot.m[axis][2]) * (uint32)((sint32)script_ships[ship_id].alternate_speed >> 8);
            coord = object->motion.coords[axis];
            if (axis < 2)
                next_ship_id = object->identifier;
            object->motion.coords[axis] = coord + ((sint32)axis_step >> 9);
            if (axis < 2)
                ship_id = next_ship_id;
        }
    }
    else
    {
        for (axis = 0; axis < 3; ++axis)
        {
            forward = object->rot.m[axis][2];
            speed = object->motion.speed;
            movement[axis] = forward * speed;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            coord = object->motion.coords[axis];
            object->motion.coords[axis] = coord + ((sint32)movement[axis] >> 12);
        }
    }
}

static void warp_refill_ship_health(uint32 category)
{
    GAME_OBJECT *object;
    object = object_lookup(category);
    while (object != NULL)
    {
        object->shield = 10000;
        object->hull = 10000;
        object = object->category_next;
    }
}

void warp_refill_ships(void)
{
    uint32 category_idx;
    static const uint32 categories[2] = {3, 1};
    FUNCTION_MARKER(0x800E7FFC, "GAME.OVL");
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        warp_refill_ship_health(categories[category_idx]);
    }
}

void warp_refill_category(uint32 category)
{
    FUNCTION_MARKER(0x800E8084, "GAME.OVL");
    warp_refill_ship_health(category);
}

void warp_update_completion_delay(GAME_OBJECT *object)
{
    uint32 ticks;
    FUNCTION_MARKER(0x800E80C4, "GAME.OVL");
    game_reset_player_ring_limits();
    game_reset_object_ring_limits();
    ticks = object->action_timer - 1;
    object->action_timer = ticks;
    if ((sint32)ticks <= 0)
        training.completion = 1;
}

void warp_resume_ship_task(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800E8200, "GAME.OVL");
    if (object->action.warp_waiting != 1)
        return;
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    object->action.warp_waiting = 0;
}
