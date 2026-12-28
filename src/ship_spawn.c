#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

void game_measure_level_model_extent(void)
{
    const MODEL_GEOMETRY *mesh;
    uint32 ship_idx, shift, model_idx, vertex_idx, x, y, z;
    sint32 model_scale, vertex_coord, signed_scale;
    FUNCTION_MARKER(0x800D1A80, "GAME.OVL");
    col_state.max_model_extent = 0;
    for (ship_idx = 0; ship_idx < 20; ++ship_idx)
    {
        model_scale = (sint16)script_ships[ship_idx].scale;
        model_idx = (uint32)(sint16)script_ships[ship_idx].model;
        shift = (uint32)(model_scale < 0 ? -model_scale : model_scale) & 31;
        gameplay_scratch = model_idx;
        if (model_idx == 0 || model_idx == MODEL_WARPGATE || model_idx == MODEL_JUMPGATE)
            continue;
        model_idx = (uint32)(sint16)script_ships[ship_idx].model;
        XASSERT(model_idx < MODEL_CAPACITY);
        mesh = &model_table.recs[model_idx].mesh;
        if (!mesh->vertices)
            continue;
        if (((sint32)mesh->vertex_count) <= 0)
            continue;
        signed_scale = (sint16)script_ships[ship_idx].scale;
        vertex_idx = 0;
        do
        {
            vertex_coord = mesh->vertices[vertex_idx].vx;
            x = (vertex_coord < 0 ? -vertex_coord : vertex_coord);
            vertex_coord = mesh->vertices[vertex_idx].vz;
            z = (vertex_coord < 0 ? -vertex_coord : vertex_coord);
            vertex_coord = mesh->vertices[vertex_idx].vy;
            y = (vertex_coord < 0 ? -vertex_coord : vertex_coord);
            if (signed_scale > 0)
            {
                x <<= shift;
                y <<= shift;
                z <<= shift;
            }
            else if (signed_scale < 0)
            {
                x = (sint32)x >> shift;
                y = (sint32)y >> shift;
                z = (sint32)z >> shift;
            }
            if ((sint32)col_state.max_model_extent < (sint32)x)
                col_state.max_model_extent = x;
            if ((sint32)col_state.max_model_extent < (sint32)y)
                col_state.max_model_extent = y;
            if ((sint32)col_state.max_model_extent < (sint32)z)
                col_state.max_model_extent = z;
            ++vertex_idx;
        } while ((sint32)vertex_idx < (sint32)mesh->vertex_count);
    }
}

void game_config_set_unique_ship_name(const char *const *arguments, uint32 command_idx)
{
    sint32 tracked_slot;
    FUNCTION_MARKER(0x80093668, "GAME.OVL");
    tracked_slot = string_to_integer(arguments[command_idx + 1]);
    if (tracked_slot < 0 || (sint32)mission_state.tracked_count < tracked_slot)
        diagnostic_report(tracked_slot, 0x80074FC4, 0x80074F80);
    script_ships[ship_script.sel_ship].name_slot = (uint16)tracked_slot;
}

void game_config_set_ship_intelligence(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_intelligence;
    FUNCTION_MARKER(0x80093700, "GAME.OVL");
    ship_intelligence = string_to_integer(arguments[command_idx + 1]);
    script_ships[ship_script.sel_ship].intelligence = (uint16)ship_intelligence;
}

void game_config_set_ship_shield(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_shield;
    FUNCTION_MARKER(0x80093754, "GAME.OVL");
    ship_shield = string_to_integer(arguments[command_idx + 1]);
    script_ships[ship_script.sel_ship].shield = ship_shield;
}

void game_config_set_ship_vel(const char *const *arguments, uint32 command_idx)
{
    uint32 base_speed, alt_speed, speed_step, turn_step;
    FUNCTION_MARKER(0x800937B0, "GAME.OVL");
    base_speed = string_to_integer(arguments[command_idx + 1]);
    script_ships[ship_script.sel_ship].speed = base_speed << 8;
    alt_speed = string_to_integer(arguments[command_idx + 2]);
    script_ships[ship_script.sel_ship].alternate_speed = alt_speed << 8;
    speed_step = string_to_integer(arguments[command_idx + 3]);
    script_ships[ship_script.sel_ship].vel_step = (uint16)(speed_step << 8);
    turn_step = string_to_integer(arguments[command_idx + 4]);
    script_ships[ship_script.sel_ship].turn_rate = (uint16)turn_step;
}

void game_config_set_ship_sensor(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_sensor;
    FUNCTION_MARKER(0x800938A8, "GAME.OVL");
    ship_sensor = string_to_integer(arguments[command_idx + 1]);
    if (ship_sensor > 1000000)
        ship_sensor = 1000000;
    script_ships[ship_script.sel_ship].sensor = ship_sensor;
}

void game_config_set_ship_hull(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_hull;
    FUNCTION_MARKER(0x8009391C, "GAME.OVL");
    ship_hull = string_to_integer(arguments[command_idx + 1]);
    script_ships[ship_script.sel_ship].hull = ship_hull;
}

void game_config_set_ship_scale(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_scale;
    FUNCTION_MARKER(0x80093970, "GAME.OVL");
    ship_scale = string_to_integer(arguments[command_idx + 1]);
    script_ships[ship_script.sel_ship].scale = (uint16)ship_scale;
}

void game_config_set_ship_size(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_size;
    FUNCTION_MARKER(0x80093C50, "GAME.OVL");
    ship_size = string_to_integer(arguments[command_idx + 1]);
    script_ships[ship_script.sel_ship].size = (uint16)ship_size;
}

void game_config_create_ship(const char *const *arguments, uint32 command_idx)
{
    GAME_OBJECT *object;
    uint32 ship_idx, task_list_idx, x, y, z, yaw, pitch, roll;
    FUNCTION_MARKER(0x80093D98, "GAME.OVL");
    ship_idx = string_to_integer(arguments[command_idx + 1]);
    task_list_idx = string_to_integer(arguments[command_idx + 2]);
    if (task_list_idx == 0xFFFFFFFF && ship_idx != 0)
        diagnostic_report(ship_idx, 0x80075014, 0x80074F80);
    x = string_to_integer(arguments[command_idx + 3]);
    y = string_to_integer(arguments[command_idx + 4]);
    z = string_to_integer(arguments[command_idx + 5]);
    yaw = (uint32)string_to_integer(arguments[command_idx + 6]) << 3;
    pitch = (uint32)string_to_integer(arguments[command_idx + 7]) << 3;
    roll = (uint32)string_to_integer(arguments[command_idx + 8]) << 3;
    if (ship_idx == 0)
    {
        object = object_pool.player;
        object->motion.coords[0] = x;
        object->motion.coords[1] = y;
        object->motion.coords[2] = z;
        matrix_set_identity(&object->rot);
        flight_rotate_player_y(yaw);
        flight_rotate_player_x(pitch);
        flight_rotate_player_z(roll);
        object = object_pool.player;
        object_extract_angles(object, object);
        matrix_copy_rot(&camera_state.view, &object_pool.player->rot);
    }
    else
    {
        ship_tasks_assign(game_spawn_script_ship(ship_idx, x, y, z, yaw, pitch, roll), task_list_idx);
    }
    script_ships[ship_idx].task_list = (uint16)task_list_idx;
}

void game_config_bind_ship_name(const char *const *arguments, uint32 command_idx)
{
    sint32 name_idx;
    GAME_OBJECT *object;
    uint32 tracked_idx, ship_generation;
    FUNCTION_MARKER(0x8009463C, "GAME.OVL");
    name_idx = string_to_integer(arguments[command_idx + 1]);
    if (name_idx < 0 || (sint32)mission_state.tracked_count < name_idx)
        diagnostic_report(name_idx, 0x80074FC4, 0x80074F80);
    tracked_idx = name_idx;
    object = scene_state.last_spawn;
    object->name_slot = (sint16)(uint16)(uint32)name_idx;
    mission_state.tracked[tracked_idx].object = object;
    ship_generation = object->generation;
    mission_state.tracked[tracked_idx].finished = 0;
    mission_state.tracked[tracked_idx].docked = 0;
    mission_state.tracked[tracked_idx].destroyed = 0;
    mission_state.tracked[tracked_idx].generation = (uint16)ship_generation;
    object->name_bound = 1;
}

void game_config_add_ship_name(const char *const *arguments, uint32 command_idx)
{
    uint32 name_count;
    const char *name;
    FUNCTION_MARKER(0x80094728, "GAME.OVL");
    name = arguments[command_idx + 1];
    if (strlen(name) >= 31)
        diagnostic_report(1000, 0x800750C8, 0x80074F80);
    XASSERT(mission_state.tracked_count < 19 && strlen(name) < 30);
    strcpy(mission_state.tracked[mission_state.tracked_count].name, name);
    name_count = ++mission_state.tracked_count;
    if ((sint32)name_count >= 19)
        diagnostic_report(666, 0x800750E8, 0x80074F80);
}

static void game_apply_script_ship_properties(GAME_OBJECT *object)
{
    uint32 ship_idx, name_idx, ship_generation, model_idx, tracked_idx;
    FUNCTION_MARKER(0x800969A4, "GAME.OVL");
    ship_idx = object->identifier;
    model_idx = object->model_idx;
    object->hull = script_ships[ship_idx].hull;
    object->sensor = script_ships[ship_idx].sensor;
    object->motion.speed = 0;
    object->motion.desired_speed = 0;
    object->motion.turn_rate = script_ships[ship_idx].turn_rate;
    object->systems.reservation = 0;
    object->intelligence = script_ships[ship_idx].intelligence;
    object->shield = script_ships[ship_idx].shield;
    object->motion.speed_step = ((uint32)(sint16)script_ships[ship_idx].vel_step);
    object->render.scale_shift = ((uint32)(sint16)script_ships[ship_idx].scale);
    if (model_idx != MODEL_JUMPGATE && model_idx != MODEL_WARPGATE)
    {
        if (model_idx >= MODEL_CAPACITY)
            abort();
        if (model_table.recs[model_idx].col != NULL)
            object->flags |= 0x800;
    }
    name_idx = script_ships[ship_idx].name_slot;
    object->name_slot = (sint16)(uint16)name_idx;
    tracked_idx = (sint32)(sint16)name_idx;
    mission_state.tracked[tracked_idx].object = object;
    tracked_idx = object->name_slot;
    ship_generation = object->generation;
    mission_state.tracked[tracked_idx].generation = (uint16)ship_generation;
}

static void game_tick_script_ship_start(GAME_OBJECT *object)
{
    uint32 ticks_left;
    FUNCTION_MARKER(0x80096B18, "GAME.OVL");
    ticks_left = object->action_timer - 1;
    object->action_timer = ticks_left;
    if ((sint32)ticks_left <= 0)
        ship_tasks_dispatch(object);
}

static void game_script_ship_attack_error(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80097198, "GAME.OVL");
    diagnostic_report(object->identifier, 0x800752B8, 0x80074F80);
}

static void game_script_ship_avoid_error(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800971CC, "GAME.OVL");
    diagnostic_report(object->identifier, 0x800752C8, 0x80074F80);
}

static void game_script_ship_death_error(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80097200, "GAME.OVL");
    diagnostic_report(object->identifier, 0x800752D8, 0x80074F80);
}

GAME_OBJECT *game_spawn_script_ship(uint32 ship_idx, uint32 x, uint32 y, uint32 z, uint32 yaw, uint32 pitch, uint32 roll)
{
    GAME_OBJECT *object;
    uint32 ship_category, creation_frame, flags, voice_idx, nearby_reservation;
    uint16 *spawn_counter;
    FUNCTION_MARKER(0x80096D18, "GAME.OVL");
    ship_category = script_ships[ship_idx].category;
    if (ship_category == 3 || ship_category == 1)
    {
        if (ship_category == 3)
            spawn_counter = (sint16)script_ships[ship_idx].size == 2 ? &mission_state.navy_large_spawns : &mission_state.navy_small_spawns;
        else
            spawn_counter = (sint16)script_ships[ship_idx].size == 2 ? &mission_state.league_large_spawns : &mission_state.league_small_spawns;
        ++*spawn_counter;
    }
    object = object_create((sint32)((sint16)script_ships[ship_idx].model), x, y, z, script_ships[ship_idx].category);
    script_ships[ship_idx].spawned = (uint16)(script_ships[ship_idx].spawned + 1);
    object->training_hit = 0;
    creation_frame = frame_number;
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->col_mode = 6;
    object->engage = (OBJECT_CALLBACK){game_script_ship_attack_error, NULL, NULL};
    object->on_contact = (OBJECT_CALLBACK){game_script_ship_avoid_error, NULL, NULL};
    object->on_hit = game_handle_ship_hit;
    object->on_death = (OBJECT_CALLBACK){game_script_ship_death_error, NULL, NULL};
    object->maneuver = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->tasks.cur = 0xFFFFFF85;
    object->update = (OBJECT_CALLBACK){game_tick_script_ship_start, NULL, NULL};
    object->flags = 0;
    object->identifier = ship_idx;
    object->target.object = NULL;
    object->task_target.object = NULL;
    object->attacker.object = NULL;
    object->motion.angles[OBJECT_YAW] = yaw;
    object->motion.angles[OBJECT_PITCH] = pitch;
    object->motion.angles[OBJECT_ROLL] = roll;
    object->task_coords[0] = 0;
    object->task_coords[1] = 0;
    object->task_coords[2] = 0;
    object->docking_dir[0] = 0;
    object->docking_dir[1] = 0;
    object->docking_dir[2] = 0;
    object->player_damage_limit = 0;
    object->attributed_damage = 0;
    object->damage_taken = 0;
    object->action_timer = 1;
    object->age_start_frame = creation_frame;
    object->spawn_frame = creation_frame;
    object->helpers = 0;
    object->disable_capable = 0;
    object->name_bound = 0;
    object->docking_bay = NULL;
    object->tracking.reservation = 0;
    object->beam_target.object = NULL;
    scene_state.last_spawn = object;
    game_apply_script_ship_properties(object);
    if ((sint16)script_ships[ship_idx].size == 2)
    {
        object->damage_src = DAMAGE_BIG_SHIP;
        object->flags |= 0x10;
        object->render.flags |= 0x80;
    }
    else
    {
        flags = object->flags;
        if (flags & 0x10)
            object->flags = flags ^ 0x10;
        object->draw_distance = 0xFDE8;
        object->render.scale_shift = 0xFFFFFFFD;
        object->damage_src = DAMAGE_SMALL_SHIP;
    }
    ship_category = script_ships[ship_idx].category;
    if (ship_category == 3)
        ++mission_state.navy_count;
    else if (ship_category == 1)
        ++mission_state.league_count;
    object->normalization_ticks = 60;
    object->render.flags |= 0x100000;
    matrix_set_identity(&object->rot);
    game_rotate_object_basis(object);
    flags = object->flags;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    object->control.reservation = 0;
    object->attack_runs.reservation = 0;
    object->attack_runs.valid_mask = 0;
    object->hangar.count = 0;
    object->hangar.reservation = 0;
    object->tractor.reservation = 0;
    object->pods_released = 0;
    object->pods_recovered = 0;
    object->formation_mode = 0;
    object->formation.reservation = 0;
    object->hit_by_player = 0;
    object->pending_pods = 0;
    object->imported = 0;
    if (flags & 0x10)
        object->imported = 1;
    object->visible = 0;
    object->sensor_damage_ticks = 0;
    voice_idx = sound_scene.radio_voice_variant;
    object->engines[0].reservation = 0;
    object->engines[1].reservation = 0;
    object->engines[2].reservation = 0;
    object->engines[3].reservation = 0;
    object->radio_variant = (uint8)voice_idx;
    if (script_ships[ship_idx].category == 1 && (sint16)mission_state.league_small_spawns >= 2 && (voice_idx & 0xFF) == sound_scene.radio_voice_variant)
    {
        do
        {
            voice_idx = random_between(0, 3);
            object->radio_variant = (uint8)voice_idx;
        } while ((voice_idx & 0xFF) == sound_scene.radio_voice_variant);
    }
    if (object->kind == 3 && !(object->flags & 0x10))
    {
        nearby_reservation = heap_alloc_back(0x14);
        object->nearby.reservation = nearby_reservation;
        if (nearby_reservation != 0)
        {
            object->nearby.refresh_ticks = 1;
            object->nearby.object = NULL;
        }
    }
    return object;
}

static void game_update_escape_pod_movement(GAME_OBJECT *object)
{
    GAME_OBJECT *carrier;
    uint32 yaw, lifetime, roll, check_ticks, carrier_shift, distance, pod_model, release_radius;
    FUNCTION_MARKER(0x800A4F00, "GAME.OVL");
    carrier = object->task_target.object;
    if (carrier != NULL && carrier->kind == 0)
        object->task_target.object = NULL;
    yaw = object->action.pod.yaw;
    lifetime = object->action.pod.lifetime;
    roll = object->action.pod.roll;
    --lifetime;
    object->motion.angles[OBJECT_YAW] = yaw;
    object->motion.angles[OBJECT_ROLL] = roll;
    object->action.pod.lifetime = lifetime;
    if (carrier != NULL)
    {
        check_ticks = object->action_timer - 1;
        object->action_timer = check_ticks;
        if ((sint32)check_ticks <= 0)
        {
            carrier_shift = carrier->render.scale_shift;
            if ((sint32)carrier_shift < 0)
                carrier_shift = 0;
            distance = vector_len_approx((sint32)(carrier->motion.coords[0] - object->motion.coords[0]), (sint32)(carrier->motion.coords[1] - object->motion.coords[1]), (sint32)(carrier->motion.coords[2] - object->motion.coords[2]));
            pod_model = object->model_idx;
            XASSERT(pod_model < MODEL_CAPACITY);
            release_radius = model_table.recs[pod_model].radius;
            target_geometry.distance = distance;
            release_radius = (release_radius << (carrier_shift & 31)) + 30000;
            if ((sint32)release_radius < (sint32)distance)
                object->task_target.object = NULL;
            object->action_timer = random_between(90, 150);
        }
    }
    else if ((sint32)lifetime <= 0)
    {
        object->motion.desired_speed = 0;
    }
    game_update_object_state(object);
    game_update_object_movement(object);
}

GAME_OBJECT *game_create_escape_pod(GAME_OBJECT *carrier)
{
    GAME_OBJECT *object;
    uint32 ship_idx, yaw, pitch, carrier_generation;
    uint32 pod_shield, pod_hull, pod_sensor, seed, period_seed, light_period, light_phase;
    FUNCTION_MARKER(0x800A5BE4, "GAME.OVL");
    object = object_create(model_indices.lescape, carrier->motion.coords[0], carrier->motion.coords[1], carrier->motion.coords[2], 7);
    ship_idx = mission_state.escape_ship;
    object->draw = (OBJECT_CALLBACK){hud_draw_and_select_target, NULL, NULL};
    object->identifier = ship_idx;
    object->render.flags |= 0x100000;
    matrix_set_identity(&object->rot);
    object->draw_prims = (OBJECT_CALLBACK){object_draw_prims, NULL, NULL};
    object->lod_distances = lod_25k_50k_150k;
    object->damage_src = DAMAGE_POD;
    object->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->update = (OBJECT_CALLBACK){game_update_escape_pod_movement, NULL, NULL};
    object->on_hit = game_handle_ship_hit;
    object->action_timer = 1;
    object->action.pod.lifetime = 60;
    yaw = random_between(0, 4095);
    pitch = random_between(0, 4095);
    game_set_object_rot(object, yaw, pitch, random_between(0, 4095));
    game_set_acceleration_from_basis(object, random_between(100, 150));
    object->render.scale_shift = 0xFFFFFFFF;
    object->action.pod.yaw = random_signed_between(3, 32);
    object->action.pod.roll = random_signed_between(3, 32);
    object->draw_distance = 200000;
    object->task_target.object = carrier;
    carrier_generation = carrier->generation;
    object->motion.desired_speed = 32000;
    object->motion.speed = 32000;
    object->motion.turn_rate = 128;
    object->motion.speed_step = 2048;
    object->sensor = 1000000;
    object->shield = 50;
    object->hull = 50;
    object->name_slot = (sint16)(uint16)(uint32)scene_state.escape_pod_slot;
    object->task_target.generation = (uint16)carrier_generation;
    ship_idx = object->identifier;
    pod_shield = object->shield;
    object->flags |= 0x200000;
    seed = random_streams.scene_seed;
    script_ships[ship_idx].shield = pod_shield;
    period_seed = (sint32)seed >> 1 ^ seed << 3;
    light_period = period_seed & 15 | 32;
    ship_idx = object->identifier;
    pod_hull = object->hull;
    script_ships[ship_idx].hull = pod_hull;
    random_streams.scene_seed = (sint32)period_seed >> 1 ^ period_seed << 3;
    light_phase = random_streams.scene_seed & 31;
    ship_idx = object->identifier;
    pod_sensor = object->sensor;
    script_ships[ship_idx].sensor = pod_sensor;
    light_attach_vertex(object, 10, 0xBBBBBB, light_period, light_phase);
    object->on_death = (OBJECT_CALLBACK){game_finalize_ship_removal, NULL, NULL};
    object->remove = (OBJECT_CALLBACK){game_finalize_ship_removal, NULL, NULL};
    return object;
}

void game_stop_and_launch_escape_pods(GAME_OBJECT *object)
{
    uint32 pod_idx, pod_count;
    FUNCTION_MARKER(0x800A5B5C, "GAME.OVL");
    object->motion.desired_speed = 0;
    game_update_object_state(object);
    game_update_object_movement(object);
    if (object->motion.speed != 0)
        return;
    if ((sint32)object->action.pod_count <= 0)
        return;
    pod_idx = 0;
    do
    {
        game_create_escape_pod(object);
        pod_count = object->action.pod_count;
        ++pod_idx;
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    } while ((sint32)pod_idx < (sint32)pod_count);
}

void game_finalize_ship_removal(GAME_OBJECT *object)
{
    GAME_OBJECT *sel_target;
    uint32 ship_idx;
    FUNCTION_MARKER(0x800A5030, "GAME.OVL");
    if ((sint32)object->hull > 0 && (ship_idx = object->identifier) - 1u < 19u)
    {
        ++script_ships[ship_idx].docked;
    }
    else
    {
        game_emit_object_debris(object);
        ship_idx = object->identifier;
        ++script_ships[ship_idx].destroyed;
    }
    sel_target = game_flight.targeting.sel;
    object->lights = NULL;
    if (object == sel_target)
        game_flight.targeting.sel = NULL;
    if (object == game_flight.targeting.linked)
        game_flight.targeting.linked = NULL;
    object_mark_for_removal(object);
}
