#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

void game_parse_level_numbers(const char *text)
{
    char digits[32];
    uint32 src_idx, digit_count, ch;
    FUNCTION_MARKER(0x800D196C, "GAME.OVL");
    src_idx = 0;
    digit_count = 0;
    ch = (uint8)text[0];
    while (ch - 0x30 < 10)
    {
        digits[digit_count++] = (char)(uint8)text[src_idx];
        ++src_idx;
        ch = (uint8)text[src_idx];
    }
    digits[digit_count] = 0;
    campaign_progress.cur.chapter = (uint16)atoi(digits);
    ++src_idx;
    digit_count = 0;
    ch = (uint8)text[src_idx];
    while (ch - 0x30 < 10)
    {
        digits[digit_count++] = (char)(uint8)text[src_idx];
        ++src_idx;
        ch = (uint8)text[src_idx];
    }
    digits[digit_count] = 0;
    campaign_progress.cur.mission = (uint16)atoi(digits);
    campaign_progress.next.chapter = (uint16)0;
    campaign_progress.next.mission = (uint16)0;
}

static void level_create_script_timer(void)
{
    GAME_OBJECT *timer;
    uint32 start_frame;
    FUNCTION_MARKER(0x800AC5BC, "GAME.OVL");
    timer = object_create(0, 0, 0, 0, 0);
    timer->update_interval = 30;
    timer->update_ticks = 30;
    start_frame = frame_number;
    timer->update = (OBJECT_CALLBACK){level_tick_script, NULL, NULL};
    scene_state.script_timer = timer;
    mission_state.script_start_frame = start_frame;
}

static void level_create_event_timer(void)
{
    GAME_OBJECT *timer;
    FUNCTION_MARKER(0x800E44B4, "GAME.OVL");
    timer = object_create(0, 0, 0, 0, 0);
    timer->update = (OBJECT_CALLBACK){NULL, NULL, level_tick_events};
    timer->update_interval = 30;
    timer->update_ticks = 30;
}

static void game_reset_level_script_state(void)
{
    GAME_OBJECT *player;
    uint32 ship_idx, tracked_idx, mission_key, player_generation, voice_variant;
    FUNCTION_MARKER(0x800AD270, "GAME.OVL");
    ship_script.boundary.mode = -1;
    campaign_progress.result = (uint16)3;
    mission_state.navy_count = 0;
    mission_state.league_count = 0;
    mission_state.escape_ship = ((uint16)0);
    campaign_progress.next.chapter = (uint16)0;
    campaign_progress.next.mission = (uint16)0;
    mission_state.condition_count = 0;
    mission_state.objective_count = 0;
    mission_state.script_words = 0;
    planet_count = 0;
    mission_state.player_lost = ((uint16)0);
    active_fragments = 0;
    scene_sun_count = 0;
    radial_mesh_active = 0;
    mission_state.event_count = 0;
    mission_state.events_locked = 0;
    mission_state.planet_destroyed = 0;
    mission_state.navy_empty_checks = 0;
    mission_state.league_empty_checks = 0;
    mining_ship = (sint16)0xFF9C;
    mission_state.navy_small_spawns = 0;
    mission_state.league_small_spawns = 0;
    mission_state.navy_large_spawns = 0;
    mission_state.league_large_spawns = 0;
    campaign_progress.result = 0;
    for (ship_idx = 0; ship_idx < 20; ++ship_idx)
    {
        script_ships[ship_idx].docked = (uint16)0;
        script_ships[ship_idx].destroyed = (uint16)0;
        script_ships[ship_idx].spawned = (uint16)0;
        script_ships[ship_idx].model = (uint16)0;
        script_ships[ship_idx].model_name[0] = 0;
        script_ships[ship_idx].size = (uint16)0;
    }
    scene_state.warning_frame = 0xFFFFFE98;
    ship_script.sel_ship = 0;
    scene_state.penalty_frame = 0;
    mission_state.warning_stage = ((uint16)0);
    mission_state.controls_enabled = ((uint16)1);
    game_level_token_mode = 0;
    mission_stats.losses[0] = (uint16)0;
    mission_stats.losses[1] = (uint16)0;
    mission_stats.losses[2] = (uint16)0;
    mission_stats.losses[3] = (uint16)0;
    mission_stats.credited_losses[0] = (uint16)0;
    mission_stats.credited_losses[1] = (uint16)0;
    mission_stats.credited_losses[2] = (uint16)0;
    mission_stats.credited_losses[3] = (uint16)0;
    voice_variant = random_between(0, 3);
    strcpy(mission_state.tracked[0].name, "NO_NAME");
    player = object_pool.player;
    mission_state.tracked[0].object = player;
    player_generation = player->generation;
    sound_scene.radio_voice_variant = voice_variant;
    mission_state.tracked[0].generation = (uint16)player_generation;
    for (tracked_idx = 1; tracked_idx < 19; ++tracked_idx)
    {
        mission_state.tracked[tracked_idx].object = NULL;
        mission_state.tracked[tracked_idx].generation = (uint16)0;
    }
    mission_key = campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16;
    mission_state.tracked_count = 1;
    if (mission_key == 0x30007)
    {
        mission_limits.fleet_attack = mission_limits.fleet_warning;
        mission_limits.fighter_attack = mission_limits.fighter_warning;
    }
}

static void game_validate_level_script(void)
{
    uint32 script_words;
    FUNCTION_MARKER(0x800AD8B8, "GAME.OVL");
    if (mission_state.objective_count == 0)
        diagnostic_report(666, 0x80075E68, 0x80075DFC);
    script_words = mission_state.script_words;
    if ((sint32)script_words >= 200)
        diagnostic_report(script_words, 0x80075E7C, 0x80075DFC);
}

static void level_dispatch_command(const GAME_LEVEL_COMMAND *command, const char *const *arguments, uint32 command_idx)
{
    if (command->no_arguments)
    {
        command->no_arguments();
        return;
    }
    if (command->arguments_only)
    {
        command->arguments_only(arguments, command_idx);
        return;
    }
    abort();
}

static void game_load_level_script(const char *name)
{
    const char *arguments[1501];
    char line[CONFIG_LINE_SIZE], *src;
    const char *cursor, *end, *command_token;
    uint32 parser_reservation, file_size, file_reservation, bytes_read, arg_count;
    const GAME_LEVEL_COMMAND *handler;
    sint32 command_id;
    FUNCTION_MARKER(0x8009674C, "GAME.OVL");
    parser_reservation = heap_alloc_front(3000);
    file_size = disc_file_size(name);
    if (file_size == 0)
        diagnostic_report(0, 0x80075260, 0x80074F80);
    file_reservation = heap_alloc_front(file_size + 4);
    src = malloc(file_size);
    if (!src)
        abort();
    bytes_read = res_load_into(name, src, file_size);
    cursor = src;
    end = src + bytes_read;
    do
    {
        cursor = cfg_read_line(cursor, end, line);
        if ((uint8)*line != ';')
        {
            arg_count = cfg_split_arguments(line, arguments, 1501);
            if ((sint32)arg_count >= 71)
                diagnostic_report(arg_count, 0x80075270, 0x80074F80);
            if ((sint32)arg_count > 0)
            {
                command_token = arguments[0];
                if (game_level_token_mode == 0)
                {
                    command_id = string_table_find(command_token, game_level_keywords);
                    if (command_id == -1)
                        diagnostic_report(666, 0x80075280, (intptr)name);
                }
                else
                {
                    command_id = string_to_integer(command_token);
                }
                if (command_id < -1 || command_id >= 48)
                    abort();
                handler = &game_level_commands[command_id];
                level_dispatch_command(handler, arguments, 0);
            }
        }
    } while (cursor < end);
    free(src);
    heap_free(file_reservation);
    heap_free(parser_reservation);
}

void level_init_script(void)
{
    GAME_OBJECT *player;
    uint32 player_generation, tracked_slot;
    char message_path[18];
    FUNCTION_MARKER(0x800D1704, "GAME.OVL");
    game_reset_level_script_state();
    if (campaign_progress.credits_active == 0)
        game_load_bound_bundle("LESCAPE.BND");
    camera_state.alternate_follow = 0;
    level_create_script_timer();
    if (campaign_progress.credits_active != 0)
        game_load_level_script("1_5.CW");
    else
        game_load_level_script(campaign_progress.filename);
    game_validate_level_script();
    game_measure_level_model_extent();
    tracked_slot = mission_state.tracked_count;
    XASSERT(tracked_slot < 19);
    strcpy(mission_state.tracked[tracked_slot].name, "ESCAPE_POD");
    player = object_pool.player;
    mission_state.tracked[tracked_slot].object = player;
    player_generation = player->generation;
    mission_state.tracked[tracked_slot].generation = (uint16)player_generation;
    scene_state.escape_pod_slot = (uint16)tracked_slot;
    ++tracked_slot;
    mission_state.tracked_count = tracked_slot;
    if ((sint32)tracked_slot >= 19)
        diagnostic_report(666, 0x80075FB8, 0x80075F94);
    if (campaign_progress.credits_active == 0)
        level_create_event_timer();
    sprintf(message_path, "%d_%d.MSG", (sint32)(sint16)campaign_progress.cur.chapter, (sint32)(sint16)campaign_progress.cur.mission);
    if (res_exists(message_path))
    {
        game_load_level_script(message_path);
        scene_state.messages_loaded = 1;
    }
    else
    {
        scene_state.messages_loaded = 0;
    }
}

void game_config_fire(void)
{
    FUNCTION_MARKER(0x800937A8, "GAME.OVL");
}

void game_config_add_waypoint(const char *const *arguments, uint32 command_idx)
{
    uint32 waypoint_idx, ring_number;
    FUNCTION_MARKER(0x8009432C, "GAME.OVL");
    waypoint_idx = ship_script.next_waypoint;
    XASSERT(waypoint_idx < WAYPOINT_CAPACITY);
    ship_script.waypoints[waypoint_idx].x = string_to_integer(arguments[command_idx + 1]);
    ship_script.waypoints[waypoint_idx].y = string_to_integer(arguments[command_idx + 2]);
    ship_script.waypoints[waypoint_idx].z = string_to_integer(arguments[command_idx + 3]);
    ring_number = training.next_ring_number;
    ++waypoint_idx;
    ship_script.next_waypoint = waypoint_idx;
    training.next_ring_number = ring_number + 1;
    if ((sint32)waypoint_idx >= 60)
        diagnostic_report(waypoint_idx, 0x80075084, 0x80074F80);
}

void game_config_create_training_hoop(const char *const *arguments, uint32 command_idx)
{
    GAME_OBJECT *hoop;
    uint32 x, y, z, yaw, pitch, roll, flags, spawn_frame, ring_number, waypoint_idx;
    FUNCTION_MARKER(0x80094434, "GAME.OVL");
    x = string_to_integer(arguments[command_idx + 1]);
    y = string_to_integer(arguments[command_idx + 2]);
    z = string_to_integer(arguments[command_idx + 3]);
    yaw = (uint32)string_to_integer(arguments[command_idx + 4]) << 3;
    pitch = (uint32)string_to_integer(arguments[command_idx + 5]) << 3;
    roll = (uint32)string_to_integer(arguments[command_idx + 6]) << 3;
    hoop = object_create(model_indices.tring, x, y, z, 3);
    hoop->lod_distances = lod_300k;
    hoop->draw_prims = (OBJECT_CALLBACK){object_draw_prims, NULL, NULL};
    hoop->col_mode = 6;
    hoop->on_hit = game_emit_ring_fragments;
    hoop->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    hoop->update = (OBJECT_CALLBACK){game_update_ring_glow, NULL, NULL};
    hoop->draw_distance = 0x493E0;
    hoop->render.scale_shift = 3;
    hoop->flags |= 0x810;
    hoop->render.flags |= 0x80;
    matrix_set_identity(&hoop->rot);
    hoop->motion.angles[OBJECT_YAW] = yaw;
    hoop->motion.angles[OBJECT_PITCH] = pitch;
    hoop->motion.angles[OBJECT_ROLL] = roll;
    game_rotate_object_basis(hoop);
    flags = hoop->flags;
    hoop->motion.prev_angles[OBJECT_ROLL] = 0xFFFFFFFF;
    hoop->motion.prev_angles[OBJECT_PITCH] = 0xFFFFFFFF;
    hoop->motion.prev_angles[OBJECT_YAW] = 0xFFFFFFFF;
    spawn_frame = frame_number;
    hoop->flags = flags | 0x80;
    ring_number = training.next_ring_number;
    hoop->action.ring.frame = spawn_frame;
    waypoint_idx = ship_script.next_waypoint;
    hoop->action.ring.identifier = ring_number;
    ring_number = training.next_ring_number;
    ship_script.next_waypoint = waypoint_idx + 1;
    ++ring_number;
    training.next_ring_number = ring_number;
    if ((sint32)ring_number >= 60)
        diagnostic_report(ring_number, 0x800750A4, 0x80074F80);
}

static void player_launch_idle(void)
{
    FUNCTION_MARKER(0x8007A9CC, "GAME.OVL");
}

void game_config_set_player_launch(const char *const *arguments, uint32 command_idx)
{
    GAME_OBJECT *player;
    uint32 link_cooldown;
    FUNCTION_MARKER(0x800945F4, "GAME.OVL");
    player = object_pool.player;
    player->update = (OBJECT_CALLBACK){NULL, NULL, player_launch_idle};
    link_cooldown = string_to_integer(arguments[command_idx + 1]);
    player = object_pool.player;
    player->link_cooldown = link_cooldown;
}

void game_config_set_scene_boundary(const char *const *arguments, uint32 command_idx)
{
    uint32 waypoint_number, warning_arg, return_arg;
    sint32 waypoint;
    FUNCTION_MARKER(0x80095AE8, "GAME.OVL");
    ship_script.boundary.mode = 1;
    ship_script.boundary.ticks = 1;
    waypoint_number = string_to_integer(arguments[command_idx + 1]);
    ship_script.boundary.waypoint = (sint16)waypoint_number;
    warning_arg = string_to_integer(arguments[command_idx + 2]);
    ship_script.boundary.warning_distance = warning_arg;
    return_arg = string_to_integer(arguments[command_idx + 3]);
    waypoint = ship_script.boundary.waypoint;
    ship_script.boundary.return_distance = return_arg;
    if (waypoint == 0 || (sint32)ship_script.next_waypoint < waypoint)
        diagnostic_report(waypoint, 0x800751B8, 0x80074F80);
}

static void game_update_object_mission_boundary(GAME_OBJECT *object)
{
    sint32 paused = scene_state.boundary_paused;
    GAME_OBJECT *target, *player;
    uint32 ticks, hard_limit;
    const char *message;
    sint32 distance;
    FUNCTION_MARKER(0x80095CD0, "GAME.OVL");
    if (paused != 0)
        return;
    ticks = object->action.boundary.ticks - 1;
    object->action.boundary.ticks = ticks;
    if ((sint32)ticks > 0)
        return;
    target = game_find_script_ship_near(object, object->action.boundary.identifier, 0x7FFFFFF, 0);
    if (target != NULL)
    {
        player = object_pool.player;
        distance = vector_len_approx((sint32)(target->motion.coords[0] - player->motion.coords[0]), (sint32)(target->motion.coords[1] - player->motion.coords[1]), (sint32)(target->motion.coords[2] - player->motion.coords[2]));
        hard_limit = object->action.boundary.hard_limit;
        target_geometry.distance = distance;
        if ((sint32)hard_limit < distance)
        {
            message = "OUT OF BOUNDS:  Auto Pilot Engaged";
            stream_enqueue_text(300, 1, message);
            player = object_pool.player;
            player->update = (OBJECT_CALLBACK){game_update_boundary_autopilot, NULL, NULL};
            player->task_coords[0] = target->motion.coords[0];
            player->task_coords[1] = target->motion.coords[1];
            player->task_coords[2] = target->motion.coords[2];
            player->action.return_distance = object->action.boundary.soft_limit - 40000;
        }
        else
        {
            if ((sint32)object->action.boundary.soft_limit < distance)
            {
                message = "WARNING: Close to Mission Boundary";
                stream_enqueue_text(300, 1, message);
            }
        }
    }
    object->action.boundary.ticks = 10;
}

void game_config_create_ship_boundary(const char *const *arguments, uint32 command_idx)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x80095BA0, "GAME.OVL");
    object = object_create(0, 0, 0, 0, 0);
    object->update = (OBJECT_CALLBACK){game_update_object_mission_boundary, NULL, NULL};
    object->update_interval = 30;
    object->update_ticks = 30;
    object->action.boundary.identifier = string_to_integer(arguments[command_idx + 1]);
    object->action.boundary.soft_limit = string_to_integer(arguments[command_idx + 2]);
    object->action.boundary.hard_limit = string_to_integer(arguments[command_idx + 3]);
    object->action.boundary.ticks = 1;
}

static uint32 game_find_message_ship(const char *model_name)
{
    uint32 ship_idx;
    FUNCTION_MARKER(0x800E512C, "GAME.OVL");
    for (ship_idx = 1; ship_idx < SCRIPT_SHIP_COUNT; ++ship_idx)
    {
        if (strcmp(script_ships[ship_idx].model_name, model_name) == 0)
            return ship_idx;
    }
    return 0;
}

void game_config_add_message(const char *const *arguments, uint32 command_idx)
{
    char message[272];
    SCRIPT_EVENT *event;
    uint32 subject, arg_idx, message_len;
    FUNCTION_MARKER(0x800963F0, "GAME.OVL");
    XASSERT(mission_state.event_count < 10);
    event = &mission_state.events[mission_state.event_count];
    event->kind = (sint16)game_lookup_script_task(arguments[command_idx + 1]);
    if (event->kind == -1)
        diagnostic_report(666, 0x800751EC, 0x80074F80);
    if (strcmp(arguments[command_idx + 2], "NAVY") == 0)
    {
        subject = 3;
    }
    else if (strcmp(arguments[command_idx + 2], "LEAGUE") == 0)
    {
        subject = 1;
    }
    else
    {
        subject = game_find_message_ship(arguments[command_idx + 2]);
    }
    event->subject = (sint16)subject;
    event->threshold = string_to_integer(arguments[command_idx + 3]);
    event->parameter = string_to_integer(arguments[command_idx + 4]);
    event->voice = (sint16)string_to_integer(arguments[command_idx + 5]);
    event->state = 0;
    strcpy(message, arguments[command_idx + 6]);
    message_len = (uint32)strlen(arguments[command_idx + 6]);
    arg_idx = command_idx + 7;
    while (strcmp(arguments[arg_idx], "-1") != 0)
    {
        message_len += 1 + (uint32)strlen(arguments[arg_idx]);
        if ((sint32)message_len >= 265)
            diagnostic_report(message_len, 0x80075210, 0x80074F80);
        strcat(message, " ");
        strcat(message, arguments[arg_idx]);
        ++arg_idx;
    }
    strcpy(event->text, message);
    ++mission_state.event_count;
    if ((sint32)mission_state.event_count >= 11)
        diagnostic_report(mission_state.event_count, 0x8007523C, 0x80074F80);
}

void game_config_set_token_mode(const char *const *arguments, uint32 command_idx)
{
    FUNCTION_MARKER(0x80096718, "GAME.OVL");
    game_level_token_mode = string_to_integer(arguments[command_idx + 1]);
}

void game_config_create_mine_field(const char *const *arguments, uint32 command_idx)
{
    VECTOR center;
    uint32 mine_model, radius, mine_count, mine_idx, axis_spin, axis_offset, attempts, placement_done, column;
    EFFECT *effect;
    GAME_OBJECT *other;
    uint32 category_idx, dx, dy;
    sint32 distance;
    FUNCTION_MARKER(0x80095F48, "GAME.OVL");
    if (cfg_find_model("MINE") == 0)
        game_load_bound_bundle("MINE.BND");
    mine_model = cfg_find_model("MINE");
    center.vx = string_to_integer(arguments[command_idx + 1]);
    center.vy = string_to_integer(arguments[command_idx + 2]);
    center.vz = string_to_integer(arguments[command_idx + 3]);
    radius = string_to_integer(arguments[command_idx + 4]);
    mine_count = string_to_integer(arguments[command_idx + 5]);
    for (mine_idx = 0; (sint32)mine_idx < (sint16)mine_count; ++mine_idx)
    {
        effect = effects_create_model(&center, (sint16)mine_model);
        effect->category = (uint16)0x69;
        effect->excluded_kind = (uint16)0;
        axis_spin = random_signed_between(3, 24);
        effect->model.spin[0] = (sint16)axis_spin;
        axis_spin = random_signed_between(3, 24);
        effect->model.spin[1] = (sint16)axis_spin;
        axis_spin = random_signed_between(3, 24);
        effect->model.spin[2] = (sint16)axis_spin;
        attempts = 0;
        effect->damage_src = DAMAGE_MINE;
        do
        {
            for (column = 0; column < 3; ++column)
            {
                axis_offset = random_signed_between(0, (sint32)radius);
                effect->pos.vx = ((uint32)effect->pos.vx) + (uint32)((sint32)(((uint32)effect->model.rot.m[0][column]) * axis_offset) >> 12);
                effect->pos.vy = ((uint32)effect->pos.vy) + (uint32)((sint32)(((uint32)effect->model.rot.m[1][column]) * axis_offset) >> 12);
                effect->pos.vz = ((uint32)effect->pos.vz) + (uint32)((sint32)(((uint32)effect->model.rot.m[2][column]) * axis_offset) >> 12);
            }
            placement_done = 1;
            for (category_idx = 0; category_idx < 2 && placement_done != 0; ++category_idx)
            {
                other = object_lookup(category_idx == 0 ? 3 : 1);
                while (other != NULL)
                {
                    dx = other->motion.coords[0];
                    dy = other->motion.coords[1];
                    dx -= effect->pos.vx;
                    dy -= effect->pos.vy;
                    distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)(other->motion.coords[2] - effect->pos.vz));
                    target_geometry.distance = distance;
                    if (distance < 4000)
                    {
                        placement_done = 0;
                        break;
                    }
                    other = other->category_next;
                }
            }
            if (placement_done != 0)
            {
                EFFECT *neighbor;
                neighbor = effect_pool.by_type[3];
                while (neighbor != NULL)
                {
                    if (neighbor != effect)
                    {
                        dx = neighbor->pos.vx;
                        dy = neighbor->pos.vy;
                        dx -= effect->pos.vx;
                        dy -= effect->pos.vy;
                        distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)(((uint32)neighbor->pos.vz) - ((uint32)effect->pos.vz)));
                        target_geometry.distance = distance;
                        if (distance < 4000)
                        {
                            placement_done = 0;
                            break;
                        }
                    }
                    neighbor = neighbor->next_of_type;
                }
            }
            if (placement_done == 0)
            {
                ++attempts;
                if ((sint16)attempts >= 10)
                    placement_done = 1;
            }
        } while (placement_done == 0);
        effect->scale = (uint16)0;
        effect->model.detail_distances = mine_detail_distances;
        effect->contact = effects_handle_model_contact;
        effect->lifetime = 0x5F5E0FF;
    }
}

void game_exit_level_script(void)
{
    FUNCTION_MARKER(0x80093D78, "GAME.OVL");
    exit(0);
}

void training_init_scenario(void)
{
    GAME_OBJECT *lesson;
    uint32 scenario, ring_idx;
    FUNCTION_MARKER(0x800E8FA8, "GAME.OVL");
    if ((sint16)campaign_progress.cur.chapter != 0)
        return;
    scenario = (sint32)(sint16)(campaign_progress.cur.mission - 1);
    training.completion = 0;
    training.active = 1;
    if (scenario >= 6)
        return;
    switch (scenario)
    {
        case 0:
            lesson = object_create(0, 0, 0, 0, 0);
            matrix_set_identity(&lesson->rot);
            lesson->action_timer = 150;
            lesson->update = (OBJECT_CALLBACK){warp_update_completion_delay, NULL, NULL};
            break;
        case 1:
            game_load_bound_bundle("TRING.BND");
            training.ring_hits = 1;
            training.next_ring_number = 1;
            training.ring_count = 0;
            training.ring_cursor = 0;
            training.warp_finished = 0;
            lesson = object_create(0, 0, 0, 0, 0);
            lesson->update = (OBJECT_CALLBACK){NULL, NULL, game_update_training_rings};
            lesson->action.training.phase = 0xFFFFFFFF;
            for (ring_idx = 0; ring_idx < 60; ++ring_idx)
            {
                training.ring_crossed[ring_idx] = 0;
                training.ring_order[ring_idx] = 0;
            }
            break;
        case 2:
            training.pursuit_active = 1;
            lesson = object_create(0, 0, 0, 0, 0);
            lesson->update = (OBJECT_CALLBACK){game_update_flight_training, NULL, NULL};
            lesson->action.training.phase = 0;
            lesson->action.training.count = 0;
            lesson->action.training.reset[0] = 0;
            lesson->action.training.reset[1] = 0;
            lesson->action.training.reset[2] = 0;
            lesson->action.training.reset[3] = 0;
            break;
        case 3:
        case 4:
            lesson = object_create(0, 0, 0, 0, 0);
            lesson->update = (OBJECT_CALLBACK){game_update_shield_target_training, NULL, NULL};
            lesson->action.training.phase = 0;
            lesson->action.training.count = scenario == 3 ? 5 : 3;
            break;
        case 5:
            lesson = object_create(0, 0, 0, 0, 0);
            lesson->update = (OBJECT_CALLBACK){game_update_missile_target_training, NULL, NULL};
            lesson->action.training.phase = 0;
            lesson->action.training.count = 3;
            lesson->action.training.reset[0] = 0;
            lesson->action.training.reset[1] = 0;
            lesson->action.training.reset[2] = 0;
            lesson->action.training.reset[3] = 0;
            break;
    }
}

void game_update_boundary_autopilot(GAME_OBJECT *object)
{
    sint32 acceleration[3];
    GAME_OBJECT *player = object_pool.player;
    uint32 target_x, target_y, target_z, yaw, pitch;
    uint32 axis_thrust, restore_ticks, axis;
    const char *message;
    FUNCTION_MARKER(0x8007ADC0, "GAME.OVL");
    target_x = object->task_coords[0];
    target_y = object->task_coords[1];
    scene_state.boundary_paused = ((uint16)1);
    target_z = object->task_coords[2];
    camera_state.alternate_follow = 0;
    target_set_relative_angles(object, target_x - player->motion.coords[0], target_y - player->motion.coords[1], target_z - player->motion.coords[2]);
    yaw = game_limit_signed_step((sint32)target_geometry.yaw, 12);
    target_geometry.yaw = yaw;
    pitch = game_limit_signed_step((sint32)target_geometry.pitch, 12);
    target_geometry.pitch = pitch;
    flight_apply_rot(&object->rot, target_geometry.yaw, 0 - pitch, 0);
    if (target_geometry.yaw != 0 || target_geometry.pitch != 0)
        matrix_normalize(&object->rot, 1);
    object_extract_angles(object, object);
    matrix_copy_rot(&camera_state.view, &object->rot);
    camera_state.view.m[0][0] = (sint16)(camera_state.view.m[0][0] * 8 / 5);
    camera_state.view.m[0][1] = (sint16)(camera_state.view.m[0][1] * 8 / 5);
    camera_state.view.m[0][2] = (sint16)(camera_state.view.m[0][2] * 8 / 5);
    camera_dispatch();
    if ((sint32)(uint32)game_flight.thrust < (sint32)game_flight.thrust_limit)
    {
        game_flight.thrust += game_flight.thrust_step;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        axis_thrust = game_flight.thrust;
        axis_thrust = (sint32)axis_thrust >> 8;
        axis_thrust *= object->rot.m[2][axis];
        acceleration[axis] = (sint32)axis_thrust >> 12;
    }
    object->motion.acceleration.vx = acceleration[0];
    object->motion.acceleration.vy = acceleration[1];
    object->motion.acceleration.vz = acceleration[2];
    game_update_object_movement(object);
    if (object->action.return_distance != 0xFFFFFFFF)
    {
        if ((sint32)target_geometry.distance < (sint32)object->action.return_distance)
        {
            message = "MANUAL CONTROL: will be restored shortly";
            stream_enqueue_text(300, 1, message);
            object->action_timer = 20;
            object->action.return_distance = 0xFFFFFFFF;
        }
    }
    else
    {
        restore_ticks = object->action_timer - 1;
        object->action_timer = restore_ticks;
        if ((sint32)restore_ticks <= 0)
        {
            ship_script.boundary.ticks = 10;
            object->update = (OBJECT_CALLBACK){player_update, NULL, NULL};
            scene_state.boundary_paused = ((uint16)0);
        }
    }
}
