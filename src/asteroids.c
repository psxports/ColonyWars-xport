#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static const sint32 lod_100k_250k_1000k[] = {100000, 250000, 1000000, -1};

static void game_load_asteroid_bundles(void)
{
    FUNCTION_MARKER(0x80094210, "GAME.OVL");
    if (cfg_find_model("ASTERB") == 0)
        game_load_bound_bundle("ASTERB.BND");
    if (cfg_find_model("ASTERA") == 0)
        game_load_bound_bundle("ASTERA.BND");
}

static void game_spawn_approaching_asteroid(GAME_OBJECT *spawner)
{
    GAME_OBJECT *player;
    uint32 models[2], spawn_roll, model_slot;
    EFFECT *effect;
    uint32 radius, azimuth, elevation, spin_step, offset_x, offset_y, offset_z, asteroid_y, local_y, asteroid_z, local_z, player_y, player_z, distance;
    uint32 yaw, pitch, speed;
    VECTOR relative, local;
    MATRIX yaw_matrix = {0};
    FUNCTION_MARKER(0x800AA91C, "GAME.OVL");
    models[0] = model_indices.astera;
    models[1] = model_indices.asterb;
    spawn_roll = random_between(0, 100);
    if ((sint32)spawn_roll >= (sint32)spawner->action.asteroid_spawner.spawn_threshold)
        return;
    if ((sint32)active_fragments >= (sint32)spawner->action.asteroid_spawner.fragment_limit || (sint32)active_fragments >= 80)
        return;
    model_slot = random_between(0, 1);
    effect = effects_create_model(&object_pool.player->motion.pos, (sint32)(sint16)(uint16)models[model_slot]);
    effect->category = (uint16)100;
    effect->model.detail_distances = asteroid_detail_distances;
    radius = random_signed_between(175000, 250000);
    target_geometry.distance = radius;
    azimuth = random_between(0, 4095);
    elevation = random_between(0, 4095);
    offset_x = math_scale_sin(target_geometry.distance, azimuth);
    elevation = 0 - elevation;
    offset_x = math_scale_cos(offset_x, elevation);
    radius = target_geometry.distance;
    effect->pos.vx += offset_x;
    offset_y = math_scale_cos(radius, azimuth);
    offset_y = math_scale_cos(offset_y, elevation);
    radius = target_geometry.distance;
    effect->pos.vy += offset_y;
    offset_z = math_scale_sin(radius, elevation);
    effect->pos.vz += offset_z;
    spin_step = random_signed_between(3, 24);
    effect->model.spin[0] = (sint16)spin_step;
    spin_step = random_signed_between(3, 24);
    effect->model.spin[1] = (sint16)spin_step;
    spin_step = random_signed_between(3, 24);
    player = object_pool.player;
    effect->model.spin[2] = (sint16)spin_step;
    player_y = player->motion.coords[1];
    asteroid_y = effect->pos.vy;
    player_z = player->motion.coords[2];
    asteroid_z = effect->pos.vz;
    relative.vx = player->motion.coords[0] - effect->pos.vx;
    relative.vy = player_y - asteroid_y;
    relative.vz = player_z - asteroid_z;
    distance = vector_len_approx(relative.vx, relative.vy, relative.vz);
    target_geometry.distance = distance;
    matrix_apply_transposed(&effect->model.rot, &relative, &local);
    yaw = ratan2(local.vx, local.vz);
    local_y = local.vy;
    local_z = local.vz;
    target_geometry.yaw = yaw;
    if ((sint32)local_z < 0)
        local_z = 0 - local_z;
    pitch = ratan2((sint32)(0 - local_y), (sint32)local_z);
    target_geometry.pitch = pitch;
    matrix_rotate_y(&yaw_matrix, &effect->model.rot, 0 - target_geometry.yaw);
    matrix_rotate_x(&effect->model.rot, &yaw_matrix, target_geometry.pitch);
    effect->damage_src = DAMAGE_ASTEROID;
    speed = random_between(400, 600);
    effect->vel.vx = ((uint32)((sint32)(effect->model.rot.m[0][2] * speed) >> 12));
    effect->vel.vy = ((uint32)((sint32)(effect->model.rot.m[1][2] * speed) >> 12));
    effect->vel.vz = ((uint32)((sint32)(effect->model.rot.m[2][2] * speed) >> 12));
    effect->scale = (uint16)random_between(-3, 0);
    effect->contact = effects_handle_model_contact;
    effect->lifetime = 450;
    effect->prev_distance = 0x07FFFFFF;
    active_fragments += 1;
}

void game_config_create_asteroid_spawner(const char *const *arguments, uint32 command_idx)
{
    GAME_OBJECT *spawner;
    FUNCTION_MARKER(0x80094174, "GAME.OVL");
    game_load_asteroid_bundles();
    spawner = object_create(0, 0, 0, 0, 0);
    spawner->action.asteroid_spawner.fragment_limit = string_to_integer(arguments[command_idx + 1]);
    spawner->update_interval = (uint8)(((uint32)string_to_integer(arguments[command_idx + 2])) * 30);
    spawner->action.asteroid_spawner.spawn_threshold = string_to_integer(arguments[command_idx + 3]);
    spawner->update = (OBJECT_CALLBACK){game_spawn_approaching_asteroid, NULL, NULL};
}

static EFFECT *game_create_belt_asteroid(GAME_OBJECT *spawner)
{
    uint32 models[2], model_slot, spin_step, angle_jitter, displacement, base_speed, yaw, pitch, roll;
    EFFECT *effect;
    uint32 column, offset_z, speed;
    MATRIX yaw_matrix, yaw_pitch_matrix;
    FUNCTION_MARKER(0x800A54F0, "GAME.OVL");
    models[0] = model_indices.astera;
    models[1] = model_indices.asterb;
    model_slot = random_between(0, 1);
    effect = effects_create_model(&spawner->task_offset, (sint16)models[model_slot]);
    effect->category = (uint16)100;
    effect->model.detail_distances = asteroid_detail_distances;
    spin_step = random_signed_between(3, 24);
    effect->model.spin[0] = (sint16)spin_step;
    spin_step = random_signed_between(3, 24);
    effect->model.spin[1] = (sint16)spin_step;
    spin_step = random_signed_between(3, 24);
    effect->model.spin[2] = (sint16)spin_step;
    angle_jitter = random_signed_between(0, 50);
    yaw = spawner->belt_angles[0] + angle_jitter & 0xFFF;
    angle_jitter = random_signed_between(0, 50);
    pitch = spawner->belt_angles[1] + angle_jitter & 0xFFF;
    angle_jitter = random_signed_between(0, 50);
    roll = spawner->belt_angles[2] + angle_jitter & 0xFFF;
    matrix_rotate_y(&yaw_matrix, &effect->model.rot, 0 - yaw);
    matrix_rotate_x(&yaw_pitch_matrix, &yaw_matrix, pitch);
    matrix_rotate_z(&effect->model.rot, &yaw_pitch_matrix, 0 - roll);
    for (column = 0; column < 2; ++column)
    {
        displacement = random_signed_between(0, (sint32)spawner->action.belt.spread);
        effect->pos.vx += ((uint32)effect->model.rot.m[0][column]) * displacement;
        effect->pos.vy += ((uint32)effect->model.rot.m[1][column]) * displacement;
        offset_z = effect->model.rot.m[2][column] * displacement;
        if (column == 1)
            effect->damage_src = DAMAGE_ASTEROID;
        effect->pos.vz += offset_z;
    }
    base_speed = spawner->action.belt.base_speed;
    if ((sint32)base_speed >= 51)
        speed = random_between((sint32)(base_speed - 40), (sint32)(base_speed + 150));
    else
        speed = 0;
    effect->vel.vx = ((uint32)((sint32)(((uint32)effect->model.rot.m[0][2]) * speed) >> 12));
    effect->vel.vy = ((uint32)((sint32)(((uint32)effect->model.rot.m[1][2]) * speed) >> 12));
    effect->vel.vz = ((uint32)((sint32)(((uint32)effect->model.rot.m[2][2]) * speed) >> 12));
    effect->scale = (uint16)random_between(-3, 0);
    effect->contact = effects_handle_model_contact;
    effect->lifetime = 0x168;
    effect->prev_distance = 0x7FFFFFF;
    active_fragments += 1;
    return effect;
}

static void game_init_asteroid_belt(GAME_OBJECT *spawner)
{
    uint32 asteroid_idx, travel_ticks, initial_z, displacement, offset_z, column;
    EFFECT *effect;
    sint32 initial_count;
    FUNCTION_MARKER(0x800A5850, "GAME.OVL");
    if (spawner->action.belt.base_speed != 0)
    {
        initial_count = spawner->action.belt.count_and_threshold;
        if (initial_count >= 22)
            initial_count = 22;
        for (asteroid_idx = 0; (sint32)asteroid_idx < initial_count; ++asteroid_idx)
        {
            travel_ticks = random_between(200, 1200);
            effect = game_create_belt_asteroid(spawner);
            effect->pos.vx += effect->vel.vx * travel_ticks;
            initial_z = effect->pos.vz;
            effect->pos.vy += effect->vel.vy * travel_ticks;
            effect->pos.vz = initial_z + effect->vel.vz * travel_ticks;
        }
        return;
    }
    if ((sint32)spawner->action.belt.count_and_threshold <= 0)
        return;
    asteroid_idx = 0;
    do
    {
        effect = game_create_belt_asteroid(spawner);
        for (column = 0; column < 3; ++column)
        {
            displacement = random_signed_between(0, (sint32)spawner->action.belt.spread);
            effect->pos.vx += ((uint32)effect->model.rot.m[0][column]) * displacement;
            effect->pos.vy += ((uint32)effect->model.rot.m[1][column]) * displacement;
            offset_z = effect->model.rot.m[2][column] * displacement;
            if (column == 2)
                effect->lifetime = 0x278D00;
            effect->pos.vz += offset_z;
        }
        ++asteroid_idx;
    } while ((sint32)asteroid_idx < (sint32)spawner->action.belt.count_and_threshold);
}

static void game_update_belt_asteroid_spawner(GAME_OBJECT *spawner)
{
    GAME_OBJECT *player;
    uint32 spawn_roll;
    EFFECT *effect;
    uint32 axis, offset, coord;
    FUNCTION_MARKER(0x800A5380, "GAME.OVL");
    spawn_roll = random_between(0, 100);
    if ((sint32)spawn_roll >= (sint32)spawner->action.belt.count_and_threshold)
        return;
    if ((sint32)active_fragments >= 80)
        return;
    effect = game_create_belt_asteroid(spawner);
    player = object_pool.player;
    if ((sint32)((uint32)vector_len_approx((sint32)(player->motion.coords[0] - spawner->motion.coords[0]), (sint32)(player->motion.coords[1] - spawner->motion.coords[1]), (sint32)(player->motion.coords[2] - spawner->motion.coords[2]))) > 199999)
        return;
    for (axis = 0; axis < 3; ++axis)
    {
        offset = (sint32)(((uint32)effect->model.rot.m[axis][2]) * 400000) >> 12;
        coord = (axis == 0 ? effect->pos.vx : axis == 1 ? effect->pos.vy : effect->pos.vz);
        if (axis == 0)
            effect->pos.vx = coord - offset;
        else if (axis == 1)
            effect->pos.vy = coord - offset;
        else
            effect->pos.vz = coord - offset;
    }
}

void game_config_create_asteroid_belt(const char *const *arguments, uint32 command_idx)
{
    GAME_OBJECT *spawner;
    uint32 angle;
    FUNCTION_MARKER(0x80095E0C, "GAME.OVL");
    game_load_asteroid_bundles();
    spawner = object_create(0, 0, 0, 0, 0);
    spawner->update = (OBJECT_CALLBACK){game_update_belt_asteroid_spawner, NULL, NULL};
    spawner->task_coords[0] = string_to_integer(arguments[command_idx + 1]);
    spawner->task_coords[1] = string_to_integer(arguments[command_idx + 2]);
    spawner->task_coords[2] = string_to_integer(arguments[command_idx + 3]);
    angle = string_to_integer(arguments[command_idx + 4]);
    spawner->belt_angles[0] = (uint16)(angle << 3);
    angle = string_to_integer(arguments[command_idx + 5]);
    spawner->belt_angles[1] = (uint16)(angle << 3);
    angle = string_to_integer(arguments[command_idx + 6]);
    spawner->belt_angles[2] = (uint16)(angle << 3);
    spawner->action.belt.spread = (sint32)((uint32)string_to_integer(arguments[command_idx + 7])) >> 12;
    spawner->action.belt.count_and_threshold = string_to_integer(arguments[command_idx + 8]);
    spawner->action.belt.base_speed = string_to_integer(arguments[command_idx + 9]);
    spawner->update_interval = 15;
    game_init_asteroid_belt(spawner);
    if (spawner->action.belt.base_speed == 0)
    {
        object_invoke(spawner->remove, spawner);
    }
}

static void game_break_asteroid_fragment(GAME_OBJECT *object)
{
    uint32 models[2], fragment_idx, model_slot, spin_step;
    EFFECT *effect;
    SVECTOR angles = {0};
    MATRIX yaw_matrix, yaw_pitch_matrix;
    FUNCTION_MARKER(0x800E2314, "GAME.OVL");
    models[0] = model_indices.astera;
    models[1] = model_indices.asterb;
    game_set_scr_tint(255, 255, 255);

    game_emit_hit_flash(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2]);
    for (fragment_idx = 0; fragment_idx < 13; ++fragment_idx)
    {
        model_slot = random_between(0, 1);
        effect = effects_create_model(&object->motion.pos, (sint16)models[model_slot]);
        effect->category = (uint16)100;
        effect->model.detail_distances = asteroid_detail_distances;
        spin_step = random_signed_between(3, 24);
        effect->model.spin[0] = (sint16)spin_step;
        spin_step = random_signed_between(3, 24);
        effect->model.spin[1] = (sint16)spin_step;
        spin_step = random_signed_between(3, 24);
        effect->model.spin[2] = (sint16)spin_step;
        angles.vx = (sint16)random_signed_between(0, 4095);
        angles.vy = (sint16)random_signed_between(0, 4095);
        angles.vz = (sint16)random_signed_between(0, 4095);
        matrix_rotate_y(&yaw_matrix, &effect->model.rot, -angles.vx);
        matrix_rotate_x(&yaw_pitch_matrix, &yaw_matrix, angles.vy);
        matrix_rotate_z(&effect->model.rot, &yaw_pitch_matrix, -angles.vz);
        effect->vel.vx = ((uint32)((sint32)(((uint32)(sint32)effect->model.rot.m[0][2]) * 75) >> 9));
        effect->vel.vy = ((uint32)((sint32)(((uint32)(sint32)effect->model.rot.m[1][2]) * 75) >> 9));
        effect->vel.vz = ((uint32)((sint32)(((uint32)(sint32)effect->model.rot.m[2][2]) * 75) >> 9));
        effect->scale = (uint16)random_between(-2, 1);
        effect->contact = effects_handle_model_contact;
        effect->prev_distance = 0x07FFFFFF;
        effect->lifetime = 360;
        active_fragments += 1;
    }
    object_invoke(object->remove, object);
}

static uint32 game_update_asteroid_fragment_motion(GAME_OBJECT *object)
{
    uint32 yaw_step, pitch_step, roll_step, y, z, dy, dz;
    FUNCTION_MARKER(0x800E2590, "GAME.OVL");
    yaw_step = object->action.asteroid.yaw_step;
    pitch_step = object->action.asteroid.pitch_step;
    roll_step = object->action.asteroid.roll_step;
    object->motion.coords[0] += object->motion.acceleration.vx;
    y = object->motion.coords[1];
    object->motion.angles[OBJECT_YAW] = yaw_step;
    dy = object->motion.acceleration.vy;
    z = object->motion.coords[2];
    object->motion.angles[OBJECT_PITCH] = pitch_step;
    dz = object->motion.acceleration.vz;
    object->motion.angles[OBJECT_ROLL] = roll_step;
    y += dy;
    z += dz;
    object->motion.coords[1] = y;
    object->motion.coords[2] = z;
    return y;
}

void game_init_asteroid_fragment(GAME_OBJECT *object)
{
    uint32 speed;
    FUNCTION_MARKER(0x800E2228, "GAME.OVL");
    object->update = (OBJECT_CALLBACK){NULL, game_update_asteroid_fragment_motion, NULL};
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->on_death = (OBJECT_CALLBACK){game_break_asteroid_fragment, NULL, NULL};
    object->remove = (OBJECT_CALLBACK){object_release, NULL, NULL};
    object->lod_distances = lod_100k_250k_1000k;
    object->kind = 106;

    object->flags |= 0x00200000;
    speed = script_ships[object->identifier].speed;
    object->motion.turn[0] = 0;
    object->motion.turn[1] = 0;
    object->motion.turn[2] = 0;
    object->motion.desired_speed = speed;
    object->motion.speed = speed;
    game_update_object_state(object);
    object->action.asteroid.yaw_step = random_signed_between(3, 16);
    object->action.asteroid.pitch_step = random_signed_between(3, 16);
    object->action.asteroid.roll_step = random_signed_between(3, 16);
    game_load_asteroid_bundles();
    object->imported = 0;
}
