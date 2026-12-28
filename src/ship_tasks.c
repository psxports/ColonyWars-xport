#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void ship_tasks_copy(GAME_OBJECT *dst, const GAME_OBJECT *src)
{
    uint32 slot;
    dst->tasks.reservation = heap_alloc_back(1024);
    XASSERT(dst->tasks.reservation != 0);
    for (slot = 0; slot < TASK_LIST_LENGTH; ++slot)
    {
        dst->tasks.entries[slot] = src->tasks.entries[slot];
        if (src->tasks.entries[slot].command == 0xFFFFFFFF)
            break;
    }
    XASSERT(slot < TASK_LIST_LENGTH);
}

static uint32 ship_task_noop(void)
{
    FUNCTION_MARKER(0x8009AB50, "GAME.OVL");
    return 0;
}

void ship_task_mark_skipped(GAME_OBJECT *object, uint32 slot_idx)
{
    FUNCTION_MARKER(0x8009ADB0, "GAME.OVL");
    XASSERT(slot_idx < TASK_LIST_LENGTH);
    object->tasks.entries[slot_idx].command = 0xFFFFFFFE;
}

static uint32 ship_task_validate_target(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x8009ADF4, "GAME.OVL");
    target = object->task_target.object;
    if (target != NULL)
    {
        if ((uint32)object->task_target.generation == (uint32)target->generation)
            return 1;
    }
    object->task_target.object = NULL;
    return 0;
}

static uint32 ship_task_validate_attack_target(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    FUNCTION_MARKER(0x8009AE28, "GAME.OVL");
    target = object->target.object;
    if (target != NULL)
    {
        if ((uint32)object->target.generation == (uint32)target->generation)
        {
            if (object->flags & 0x10)
                return (target->flags & 0x8000) == 0;
            return 1;
        }
    }
    object->target.object = NULL;
    return 0;
}

static uint32 ship_task_parameter(uint32 command_idx, uint32 arg_number)
{
    const SHIP_COMMAND *command;
    FUNCTION_MARKER(0x80096CF0, "GAME.OVL");
    XASSERT(command_idx < ship_script.next_command);
    command = &ship_script.commands[command_idx];
    XASSERT(arg_number <= command->count);
    return arg_number == 0 ? command->count : command->parameters[arg_number - 1];
}

static uint32 ship_task_encode(const char *const *arguments, uint32 token_idx, SHIP_COMMAND *command)
{
    const char *text;
    uint32 token_mode, word_count;
    sint32 command_kind, numeric_arg, named_arg;
    token_mode = game_level_token_mode;
    FUNCTION_MARKER(0x80096B54, "GAME.OVL");
    text = arguments[token_idx];
    if (token_mode != 0)
    {
        command_kind = string_to_integer(text);
    }
    else
    {
        command_kind = game_lookup_script_task(text);
        if (command_kind == -1)
            diagnostic_report(1000, 0x80075294, 0x80074F80);
    }
    if (command_kind == 0)
    {
        command->kind = 0xFFFFFFFF;
        return 1;
    }
    if (((uint32)command_kind == 40 || (uint32)command_kind == 41) && model_indices.nspectra == 0)
        game_load_bound_bundle("NSPECTRA.BND");
    command->kind = command_kind;
    word_count = 1;
    for (;;)
    {
        text = arguments[token_idx + word_count];
        numeric_arg = string_to_integer(text);
        named_arg = game_lookup_script_task(text);
        if (numeric_arg == -1)
            break;
        XASSERT(word_count <= SHIP_PARAMETER_CAPACITY);
        command->parameters[word_count - 1] = (named_arg >= -1 && named_arg < 1) ? (uint32)numeric_arg : (uint32)named_arg;
        ++word_count;
    }
    return word_count;
}

void cfg_select_task_list(const char *const *arguments, uint32 command_idx)
{
    uint32 list_idx;
    FUNCTION_MARKER(0x80093CA4, "GAME.OVL");
    list_idx = string_to_integer(arguments[command_idx + 1]);
    ship_script.sel_list = list_idx;
    ship_script.list_len = 0;
}

void cfg_append_task_id(const char *const *arguments, uint32 command_idx)
{
    uint32 task_id, list_idx, task_count;
    FUNCTION_MARKER(0x80093CE0, "GAME.OVL");
    task_id = string_to_integer(arguments[command_idx + 1]);
    list_idx = ship_script.sel_list;
    task_count = ship_script.list_len;
    XASSERT(list_idx < TASK_LIST_CAPACITY && task_count < TASK_LIST_LENGTH);
    ++task_count;
    ship_script.list_len = task_count;
    ship_script.task_lists[list_idx][task_count - 1] = task_id;
    if ((sint32)task_count >= 22)
        diagnostic_report(list_idx, 0x80074FFC, 0x80074F80);
}

void cfg_begin_task_commands(void)
{
    FUNCTION_MARKER(0x800952F8, "GAME.OVL");
    ship_script.command_words = 0;
    ship_script.next_command = 1;
    ship_script.next_waypoint = 1;
}

void cfg_append_task_command(const char *const *arguments, uint32 command_idx)
{
    SHIP_COMMAND *command;
    uint32 command_words, prev_words;
    FUNCTION_MARKER(0x8009531C, "GAME.OVL");
    XASSERT(ship_script.next_command < SHIP_COMMAND_CAPACITY);
    prev_words = ship_script.command_words;
    command = &ship_script.commands[ship_script.next_command];
    command_words = ship_task_encode(arguments + command_idx + 1, 0, command);
    ++ship_script.next_command;
    if ((sint32)ship_script.next_command >= 101)
        diagnostic_report(ship_script.next_command, 0x8007513C, 0x80074F80);
    command->count = command_words - 1;
    ship_script.command_words += 1 + command_words;
    if (prev_words > 200)
        diagnostic_report(666, 0x80075154, 0x80074F80);
}

void ship_tasks_assign(GAME_OBJECT *object, uint32 list_idx)
{
    SHIP_TASKS *tasks;
    uint32 slot, command_idx;
    FUNCTION_MARKER(0x80093F50, "GAME.OVL");
    object->task_list = list_idx;
    tasks = &object->tasks;
    tasks->reservation = heap_alloc_back(0xB0);
    XASSERT(tasks->reservation != 0);
    XASSERT(list_idx < TASK_LIST_CAPACITY);
    for (slot = 0; slot < TASK_LIST_LENGTH; ++slot)
    {
        command_idx = ship_script.task_lists[list_idx][slot];
        if (command_idx == 0)
        {
            tasks->entries[slot] = (SHIP_TASK){0xFFFFFFFF, 0};
            break;
        }
        XASSERT(command_idx < ship_script.next_command);
        tasks->entries[slot] = (SHIP_TASK){command_idx, ship_script.commands[command_idx].parameters[0]};
    }
    XASSERT(slot < TASK_LIST_LENGTH);
    ship_start(object->identifier, object);
}

static uint32 ship_task_collect_helpers(uint32 identifier, GAME_OBJECT *output[OBJECT_CAPACITY], uint32 category, uint32 excluded_flags)
{
    GAME_OBJECT *object;
    uint32 count = 0;
    FUNCTION_MARKER(0x800AE624, "GAME.OVL");
    object = object_lookup(category);
    while (object != NULL)
    {
        if (object->identifier == identifier)
        {
            if (!(object->flags & 0x8000) && !(object->flags & excluded_flags))
            {
                XASSERT(count < OBJECT_CAPACITY);
                output[count++] = object;
            }
        }
        object = object->category_next;
    }
    return count;
}

static void ship_task_copy_orientation(GAME_OBJECT *created, GAME_OBJECT *object)
{
    uint32 angle;
    angle = object->motion.angles[OBJECT_YAW];
    created->motion.angles[OBJECT_YAW] = angle;
    angle = object->motion.angles[OBJECT_PITCH];
    created->motion.angles[OBJECT_PITCH] = angle;
    angle = object->motion.angles[OBJECT_ROLL];
    created->motion.angles[OBJECT_ROLL] = angle;
    created->normalization_ticks = object->normalization_ticks;
    matrix_copy_rot(&created->rot, &object->rot);
}

static void ship_task_replace_ship_for_category(GAME_OBJECT *object, uint32 category)
{
    OBJECT_CALLBACK remove_ship;
    const MODEL_GEOMETRY *mesh;
    GAME_OBJECT *created;
    uint32 identifier, hull, shield, sensor;
    uint32 model_idx;
    FUNCTION_MARKER(0x800A28EC, "GAME.OVL");
    if (object->kind == category)
        return;
    identifier = object->identifier;
    hull = object->hull;
    shield = object->shield;
    sensor = object->sensor;
    script_ships[identifier].category = 3;
    created = game_spawn_script_ship(object->identifier, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0, 0, 0);
    created->shield = shield;
    created->hull = hull;
    created->sensor = sensor;
    created->task_list = ((uint32)(sint16)script_ships[object->identifier].task_list);
    ship_tasks_copy(created, object);
    model_idx = model_indices.nspectra;
    identifier = created->identifier;
    created->model_idx = model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[model_idx].mesh;
    created->mesh = mesh;
    ship_start(identifier, created);
    ship_task_copy_orientation(created, object);
    remove_ship = object->remove;
    object->hull = 1;
    object_invoke(remove_ship, object);
}

void ship_begin_allegiance_change(GAME_OBJECT *object)
{
    uint32 slot, vertex_idx;
    FUNCTION_MARKER(0x800A2830, "GAME.OVL");
    object->update = (OBJECT_CALLBACK){game_update_model_transition, NULL, NULL};
    object->action_state = 1;
    for (slot = 0; slot < 5; ++slot)
    {
        vertex_idx = random_between(1, 80);
        object->action.transition.vertices[slot] = vertex_idx;
    }
    object->action.transition.vertices[5] = random_between(1, 80);
    object->action.transition.brightness = 128;
    object->motion.desired_speed = 0;
    object->flags |= 0x2000;
    ship_task_replace_ship_for_category(object, 3);
}

static uint32 ship_task_attack_if_close(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier, range;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x8009AE84, "GAME.OVL");
    if (object->flags & 0x4000)
        return 0;
    identifier = ship_task_parameter(command_idx, 2);
    range = ship_task_parameter(command_idx, 3);
    target = game_find_script_ship_near(object, identifier, range, 0);
    if (target == NULL)
        return 0;
    if (object->flags & 0x10)
    {
        object->target.object = target;
        object->target.generation = target->generation;
        return 0;
    }
    object->target.object = target;
    callback = object->engage;
    object->target.generation = target->generation;
    object->update = callback;
    return 1;
}

static uint32 ship_task_defend_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 range, identifier;
    FUNCTION_MARKER(0x8009AF44, "GAME.OVL");
    range = ship_task_parameter(command_idx, 3);
    if (object->tasks.cur == slot_idx && ship_task_validate_target(object) != 0)
    {
        game_begin_ship_defense_approach(object, range);
        return 1;
    }
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x7FFFFFF, 0);
    if (target == NULL)
        return 0;
    object->task_target.object = target;
    object->task_target.generation = target->generation;
    object->task_coords[0] = ship_task_parameter(command_idx, 4);
    object->task_coords[1] = ship_task_parameter(command_idx, 5);
    object->task_coords[2] = ship_task_parameter(command_idx, 6);
    game_begin_ship_defense_approach(object, range);
    return 1;
}

static uint32 ship_task_attack_nearest_enemy(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 enemy_category, mode, range;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x8009B03C, "GAME.OVL");
    if (object->flags & 0x4000)
        return 0;
    if (object->flags & 0x10)
    {
        target = game_find_nearest_object(object, 0, (object->kind == 3 ? 1 : 3), 0);
        if (target != NULL)
        {
            object->target.object = target;
            object->target.generation = target->generation;
        }
        return 0;
    }
    mode = ship_task_parameter(command_idx, 2);
    if (mode == 0)
    {
        if (object->kind == 3)
            target = game_find_nearest_league_object(object, 0);
        else
            target = game_find_nearest_navy_object(object, 0);
    }
    else
    {
        enemy_category = object->kind == 3 ? 1 : 3;
        target = game_find_nearest_object(object, mode == 1 ? 1 : 0, enemy_category, 0);
    }
    if (target == NULL || target->kind == 0)
        return 0;
    range = ship_task_parameter(command_idx, 3);
    if (range != 0)
    {
        if ((sint32)range < (sint32)(uint32)vector_len_approx(target->motion.coords[0] - object->motion.coords[0], target->motion.coords[1] - object->motion.coords[1], target->motion.coords[2] - object->motion.coords[2]))
            return 0;
    }
    object->target.object = target;
    callback = object->engage;
    object->target.generation = target->generation;
    object->update = callback;
    return 1;
}

static uint32 ship_task_self_destruct(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009B1C8, "GAME.OVL");
    if (object->kind == 1 || object->kind == 3)
    {
        object->hull = 0;
        object->shield = 0;
    }
    object->update = (OBJECT_CALLBACK){NULL, game_call_ship_death_callback, NULL};
    return 1;
}

static void ship_task_begin_hold(GAME_OBJECT *object)
{
    object->update = (OBJECT_CALLBACK){game_update_ship_task_wait, NULL, NULL};
    object->motion.turn[0] = 0;
    object->motion.turn[1] = 0;
    object->motion.turn[2] = 0;
    object->motion.desired_speed = 0;
    object->action_timer = 30;
}

static uint32 ship_task_hold_pos(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 waits_left;
    FUNCTION_MARKER(0x8009B228, "GAME.OVL");
    waits_left = *task_counter;
    if (waits_left != 0)
    {
        *task_counter = waits_left - 1;
        waits_left = *task_counter;
        if ((sint32)waits_left <= 0)
        {
            ship_task_mark_skipped(object, slot_idx);
            return 0;
        }
    }
    ship_task_begin_hold(object);
    return 1;
}

static uint32 ship_task_attack_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x8009B2B0, "GAME.OVL");
    if (object->flags & 0x4000)
        return 0;
    if (object->flags & 0x10)
    {
        identifier = ship_task_parameter(command_idx, 2);
        target = game_find_script_ship_near(object, identifier, 0x7FFFFFF, 0);
        if (target == NULL)
            return 0;
        object->target.object = target;
        object->target.generation = target->generation;
        return 0;
    }
    if (object->tasks.cur == slot_idx && ship_task_validate_attack_target(object) != 0)
    {
        callback = object->engage;
        object->update = callback;
        return 1;
    }
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x7FFFFFF, 0);
    if (target == NULL)
        return 0;
    if (target == object)
        diagnostic_report(object->identifier, 0x80075A20, 0x80075A1C);
    object->target.object = target;
    callback = object->engage;
    object->target.generation = target->generation;
    object->update = callback;
    return 1;
}

static void ship_task_suspend_tractor_target(TRACTOR_BEAM *tractor, GAME_OBJECT *target)
{
    OBJECT_CALLBACK saved_draw;
    tractor->saved_update = target->update;
    saved_draw = target->draw;
    target->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    tractor->saved_draw = saved_draw;
    tractor->saved_hit = target->on_hit;
    target->motion.turn[1] = 0;
    target->motion.turn[0] = 0;
    target->motion.desired_speed = 0;
    target->motion.speed = 0;
    target->flags |= 0x40000;
}

static uint32 ship_task_tractorbeam_attach(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    TRACTOR_BEAM *tractor;
    GAME_OBJECT *target;
    uint32 selection, category, identifier, limit, distance;
    FUNCTION_MARKER(0x8009B3D8, "GAME.OVL");
    if (object->flags & 0x8000 || object->flags & 0x20000)
        return 0;
    selection = ship_task_parameter(command_idx, 2);
    category = ship_task_parameter(command_idx, 3);
    identifier = ship_task_parameter(command_idx, 4);
    target = game_select_ship_task_target(object, selection, category, identifier, 0x40000);
    if (target == NULL)
        return 0;
    limit = ship_task_parameter(command_idx, 5);
    distance = vector_len_approx(target->motion.coords[0] - object->motion.coords[0], target->motion.coords[1] - object->motion.coords[1], target->motion.coords[2] - object->motion.coords[2]);
    target_geometry.distance = distance;
    if ((sint32)distance >= (sint32)limit)
        return 0;
    if (object->tasks.cur != slot_idx)
        game_report_tractor_capture(object, target);
    tractor = &object->tractor;
    if (tractor->reservation == 0)
    {
        tractor->reservation = heap_alloc_back(80);
        if (!tractor->reservation)
            return 0;
    }
    tractor->range = limit;
    tractor->distance = ship_task_parameter(command_idx, 6);
    if (object->flags & 0x10)
    {
        weapons_get_mount_offset(object, target, &tractor->src_offset);
    }
    else
    {
        tractor->src_offset.vx = 0;
        tractor->src_offset.vy = 0;
        tractor->src_offset.vz = 0;
    }
    if (target->flags & 0x10 && (sint32)target->render.scale_shift > 0)
    {
        weapons_get_mount_offset(target, object, &tractor->target_offset);
    }
    else
    {
        tractor->target_offset.vx = 0;
        tractor->target_offset.vy = 0;
        tractor->target_offset.vz = 0;
    }
    tractor->target.object = target;
    tractor->target.generation = target->generation;
    tractor->pulling = 0;
    object->flags |= 0x20000;
    ship_task_suspend_tractor_target(tractor, target);
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_launch_if(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 blocked = game_flight.sequence.control_mode;
    uint32 launch_id, desired_count, size_or_mode, target_category, target_id, count, existing, own_id, launcher_model_idx, missing;
    CARRIER_BAY *bay;
    GAME_OBJECT *reference_ship;
    GAME_OBJECT *created;
    uint32 launch_budget, name_slot;
    FUNCTION_MARKER(0x8009B628, "GAME.OVL");
    if (blocked != 0)
        return 0;
    launch_id = ship_task_parameter(command_idx, 2);
    desired_count = ship_task_parameter(command_idx, 4);
    if (object->identifier == launch_id)
        diagnostic_report(launch_id, 0x80075A38, 0x80075A1C);
    size_or_mode = ship_task_parameter(command_idx, 5);
    target_category = ship_task_parameter(command_idx, 6);
    target_id = ship_task_parameter(command_idx, 7);
    if (target_id == 0)
    {
        count = game_count_objects_by_category(target_category, size_or_mode);
    }
    else
    {
        reference_ship = game_select_ship_task_target(object, size_or_mode, target_category, target_id, 0);
        count = game_count_matching_active_ship_objects(reference_ship);
    }
    existing = game_count_script_ship_objects(launch_id, script_ships[launch_id].category);
    if ((sint32)count >= (sint32)desired_count || (sint32)existing >= (sint32)desired_count)
        return 0;
    own_id = object->identifier;
    launcher_model_idx = (uint32)(sint16)script_ships[own_id].model;
    if (launcher_model_idx == MODEL_JUMPGATE)
    {
        object->update = (OBJECT_CALLBACK){warp_update_jumpgate, NULL, NULL};
        object->action_state = 0;
        object->action.gate.ship = launch_id;
        object->action.gate.task_list = ship_task_parameter(command_idx, 3);
        missing = desired_count - existing;
        object->action.gate.remaining = missing;
        object->action.gate.scale_shift = (sint16)script_ships[launch_id].size == 2 ? 2 : 0;
        if (ship_task_parameter(command_idx, 1) != 0)
        {
            launch_budget = *task_counter;
            *task_counter = launch_budget - missing;
            launch_budget = *task_counter;
            if ((sint32)launch_budget <= 0)
                ship_task_mark_skipped(object, slot_idx);
        }
        return 1;
    }
    if (launcher_model_idx == MODEL_WARPGATE)
    {
        missing = desired_count - existing;
        if ((sint32)missing >= 4)
            diagnostic_report(missing, 0x80075A60, 0x80075A1C);
        created = game_spawn_script_ship(launch_id, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], object->motion.angles[OBJECT_YAW], object->motion.angles[OBJECT_PITCH], object->motion.angles[OBJECT_ROLL]);
        ship_tasks_assign(created, ship_task_parameter(command_idx, 3));
        created->update = (OBJECT_CALLBACK){warp_update_ship_entry, NULL, NULL};
        created->action_state = 0;
        created->task_target.object = object;
        created->task_target.generation = object->generation;
        created->flags |= 0x2000;
        name_slot = created->name_slot;
        hud_queue_ship_message("%s Entering sector via Warphole", name_slot);
        launch_budget = *task_counter;
        *task_counter = launch_budget - 1;
        launch_budget = *task_counter;
        if ((sint32)launch_budget > 0)
        {
            object->update = (OBJECT_CALLBACK){game_update_ship_task_wait, NULL, NULL};
            object->action_timer = 30;
            return 1;
        }
        ship_task_mark_skipped(object, slot_idx);
        return 0;
    }
    if (object->hangar.count == 0)
        diagnostic_report(own_id, 0x80075A70, 0x80075A1C);
    if (object->flags & 0x8000)
        return 0;
    bay = game_select_carrier_launch_bay(object);
    if (bay == NULL)
        return 0;
    created = game_spawn_script_ship(launch_id, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], object->motion.angles[OBJECT_YAW], object->motion.angles[OBJECT_PITCH], object->motion.angles[OBJECT_ROLL]);
    ship_tasks_assign(created, ship_task_parameter(command_idx, 3));
    carrier_init_ship_launch(created, object, bay);
    if (ship_task_parameter(command_idx, 1) != 0)
    {
        launch_budget = *task_counter;
        *task_counter = launch_budget - 1;
        if (*task_counter == 0)
            ship_task_mark_skipped(object, slot_idx);
    }
    name_slot = created->name_slot;
    hud_queue_ship_message("%s  Launching", name_slot);
    object->update = (OBJECT_CALLBACK){game_move_ship_and_tick_task_delay, NULL, NULL};
    object->action_timer = 10;
    return 1;
}

static uint32 ship_task_goto(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 waypoint;
    FUNCTION_MARKER(0x8009BB20, "GAME.OVL");
    if (object->tasks.cur == slot_idx)
    {
        if (object->action.approach.distance == 0xFFFFFFFF)
        {
            if (*task_counter != 0)
                ship_task_mark_skipped(object, slot_idx);
            return 0;
        }
    }
    else
    {
        waypoint = ship_task_parameter(command_idx, 2);
        if ((sint32)waypoint >= (sint32)ship_script.next_waypoint || (sint32)waypoint <= 0)
            diagnostic_report(0, 0x80075A88, 0x80075A1C);
        XASSERT(waypoint < WAYPOINT_CAPACITY);
        object->task_coords[0] = ship_script.waypoints[waypoint].x;
        object->task_coords[1] = ship_script.waypoints[waypoint].y;
        object->task_coords[2] = ship_script.waypoints[waypoint].z;
    }
    object->update = (OBJECT_CALLBACK){game_update_ship_point_approach, NULL, NULL};
    object->action.approach.distance = 0x07FFFFFF;
    object->action.approach.retain_speed = 0;
    object->action.approach.delay = 1;
    object->action.approach.baseline = ship_task_parameter(command_idx, 3);
    target_set_relative_angles(object, object->task_coords[0] - object->motion.coords[0], object->task_coords[1] - object->motion.coords[1], object->motion.coords[2] - object->task_coords[2]);
    object->motion.turn[1] = (uint16)target_geometry.pitch;
    object->motion.turn[0] = (uint16)target_geometry.yaw;
    object->motion.desired_speed = script_ships[object->identifier].speed;
    object->action_timer = 30;
    return 1;
}

static uint32 ship_task_avoid_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target, *cur_target;
    uint32 identifier, range, angle_offset, yaw, pitch, ticks;
    sint32 min_pitch, max_pitch;
    FUNCTION_MARKER(0x8009BCE0, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    range = ship_task_parameter(command_idx, 3);
    if (range == 0)
        range = 0x07FFFFFF;
    target = game_find_script_ship_near(object, identifier, range, 0);
    if (target == NULL)
        return 0;
    object->target.object = target;
    cur_target = object->target.object;
    object->target.generation = target->generation;
    target_measure_angles(object, cur_target, 0);
    if (target->flags & 0x10)
    {
        angle_offset = random_signed_between(0x6E0, 0x7F8);
        yaw = target_geometry.yaw;
        min_pitch = 0x28;
        max_pitch = 0x78;
    }
    else
    {
        angle_offset = random_signed_between(0x5F0, 0x780);
        yaw = target_geometry.yaw;
        min_pitch = 0x50;
        max_pitch = 0xF0;
    }
    target_geometry.yaw = yaw + angle_offset;
    angle_offset = random_signed_between(min_pitch, max_pitch);
    target_geometry.pitch += angle_offset;
    object->motion.desired_speed = script_ships[object->identifier].speed + 0x140;
    ticks = random_between(30, 50);
    yaw = target_geometry.yaw;
    pitch = target_geometry.pitch;
    maneuver_begin_yaw(object, ticks, (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL}, yaw, pitch, (OBJECT_CALLBACK){NULL, NULL, object_noop});
    return 1;
}

static uint32 ship_task_patrol_waypoints(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 waypoint_arg, patrols_left, count, waypoint;
    uint32 yaw, pitch, distance, ticks;
    FUNCTION_MARKER(0x8009BE5C, "GAME.OVL");
    object->motion.desired_speed = script_ships[object->identifier].speed;
    if (object->tasks.cur != slot_idx)
    {
        count = ship_task_parameter(command_idx, 0);
        object->action.approach.waypoint_count = count;
        if ((sint32)count < 2)
        {
            diagnostic_report(object->identifier, 0x80075A9C, 0x80075A1C);
        }
        object->action.approach.waypoint_arg = 2;
    }
    else if (object->action.approach.distance == 0xFFFFFFFF)
    {
        waypoint_arg = object->action.approach.waypoint_arg;
        count = object->action.approach.waypoint_count;
        ++waypoint_arg;
        object->action.approach.waypoint_arg = waypoint_arg;
        if ((sint32)waypoint_arg > (sint32)count)
        {
            patrols_left = *task_counter;
            if (patrols_left != 0)
            {
                *task_counter = patrols_left - 1;
                if ((sint32)*task_counter <= 0)
                {
                    ship_task_mark_skipped(object, slot_idx);
                    return 0;
                }
            }
            object->action.approach.waypoint_arg = 2;
        }
    }
    waypoint = ship_task_parameter(command_idx, object->action.approach.waypoint_arg);
    if ((sint32)waypoint >= (sint32)ship_script.next_waypoint || (sint32)waypoint <= 0)
        diagnostic_report(waypoint, 0x80075A88, 0x80075A1C);
    XASSERT(waypoint < WAYPOINT_CAPACITY);
    object->task_coords[0] = ship_script.waypoints[waypoint].x;
    object->task_coords[1] = ship_script.waypoints[waypoint].y;
    object->task_coords[2] = ship_script.waypoints[waypoint].z;
    object->action.approach.distance = 0x07FFFFFF;
    target_set_relative_angles(object, object->task_coords[0] - object->motion.coords[0], object->task_coords[1] - object->motion.coords[1], object->task_coords[2] - object->motion.coords[2]);
    yaw = target_geometry.yaw;
    pitch = target_geometry.pitch;
    distance = target_geometry.distance;
    object->update = (OBJECT_CALLBACK){game_update_ship_point_approach, NULL, NULL};
    object->action.approach.baseline = 0;
    object->action.approach.retain_speed = 1;
    object->action.approach.delay = 1;
    object->motion.turn[0] = (uint16)yaw;
    object->motion.turn[1] = (uint16)pitch;
    if ((sint32)distance > 15000)
        ticks = random_between(90, 240);
    else if ((sint32)distance > 4000)
        ticks = random_between(30, 70);
    else
        ticks = 5;
    object->action_timer = ticks;
    return 1;
}

static uint32 ship_task_guard_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target, *opponent;
    uint32 identifier, range;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x8009C0B0, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0);
    if (target == NULL)
        return 0;
    range = ship_task_parameter(command_idx, 3);
    opponent = game_find_nearby_opposing_ship(object, range);
    if (opponent != NULL)
    {
        object->task_target.object = NULL;
        object->target.object = opponent;
        callback = object->engage;
        object->target.generation = opponent->generation;
        object->update = callback;
        return 1;
    }
    if (object->tasks.cur != slot_idx || object->task_target.object != target)
    {
        object->action_state = 1;
        object->task_target.object = target;
        object->task_target.generation = target->generation;
        object->task_coords[0] = ship_task_parameter(command_idx, 4);
        object->task_coords[1] = ship_task_parameter(command_idx, 5);
        object->task_coords[2] = ship_task_parameter(command_idx, 6);
    }
    object->update = (OBJECT_CALLBACK){game_begin_ship_offset_follow_maneuver, NULL, NULL};
    object->action_timer = 30;
    return 1;
}

static uint32 ship_task_approach_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 distance, range, target_id, speed;
    FUNCTION_MARKER(0x8009C1DC, "GAME.OVL");
    if (object->tasks.cur == slot_idx)
    {
        target = object->task_target.object;
        if (target == NULL)
            return 0;
        if ((uint32)target->generation != (uint32)object->task_target.generation)
            return 0;
        distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
        range = object->action.range;
        target_geometry.distance = distance;
        if ((sint32)range < (sint32)distance)
        {
            goto begin;
        }
    }
    else
    {
        target_id = ship_task_parameter(command_idx, 2);
        target = game_find_script_ship_near(object, target_id, 0x07FFFFFF, 0);
        if (target == NULL)
            return 0;
        range = ship_task_parameter(command_idx, 3);
        distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
        target_geometry.distance = distance;
        if ((sint32)range < (sint32)distance)
        {
            object->task_target.object = target;
            object->task_target.generation = target->generation;
            object->action.range = range;
            goto begin;
        }
    }
    if (ship_task_parameter(command_idx, 1) != 0)
        ship_task_mark_skipped(object, slot_idx);
    return 0;
begin:
    speed = script_ships[object->identifier].speed;
    object->update = (OBJECT_CALLBACK){game_update_ship_range_approach, NULL, NULL};
    object->action_timer = 30;
    object->motion.desired_speed = speed;
    return 1;
}

static uint32 ship_task_dock_with_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 blocked = game_flight.sequence.control_mode;
    CARRIER_BAY *bay;
    GAME_OBJECT *carrier;
    uint32 identifier;
    FUNCTION_MARKER(0x8009C38C, "GAME.OVL");
    if (blocked != 0)
        return 0;
    if (object->tasks.cur == slot_idx && ship_task_validate_target(object) != 0)
    {
        object->update = (OBJECT_CALLBACK){game_update_carrier_ship_docking, NULL, NULL};
        return 1;
    }
    identifier = ship_task_parameter(command_idx, 2);
    carrier = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0);
    if (carrier == NULL)
        return 0;
    if (!(carrier->flags & 0x10))
        diagnostic_report(identifier, 0x80075ABC, 0x80075A1C);
    if (carrier->hangar.count == 0)
    {
        diagnostic_report(carrier->identifier, 0x80075ADC, 0x80075A1C);
    }
    bay = game_find_free_carrier_bay_near_target(carrier, object);
    if (bay == NULL)
        return 0;
    object->update = (OBJECT_CALLBACK){game_update_carrier_ship_docking, NULL, NULL};
    object->task_target.object = carrier;
    object->task_target.generation = carrier->generation;
    object->action_state = 1;
    object->docking_bay = bay;
    object->flags |= 0x40;
    bay->occupied = 30;
    return 1;
}

static uint32 ship_task_request_launch(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *carrier, *launch_task;
    uint32 carrier_id, launch_id, desired_count, count, existing;
    uint32 launch_budget;
    FUNCTION_MARKER(0x8009C4DC, "GAME.OVL");
    if (object->flags & 0x8000 || game_flight.sequence.control_mode != 0)
        return 0;
    carrier_id = ship_task_parameter(command_idx, 2);
    if (carrier_id == object->identifier || carrier_id - 1000 == object->identifier)
        carrier = object;
    else
        carrier = game_find_script_ship_near(object, carrier_id, 0x07FFFFFF, 0);
    if (carrier == NULL || carrier->hangar.count == 0)
        return 0;
    launch_id = ship_task_parameter(command_idx, 3);
    desired_count = ship_task_parameter(command_idx, 5);
    count = *task_counter;
    if (count == 0)
        count = 1;
    existing = game_count_script_ship_objects(launch_id, script_ships[launch_id].category);
    if ((sint32)existing >= (sint32)desired_count && desired_count != 0)
        return 0;
    if (desired_count != 0)
        count = desired_count - existing;
    launch_task = object_create(0, 0, 0, 0, 0);
    launch_task->update = (OBJECT_CALLBACK){game_update_deferred_ship_launch, NULL, NULL};
    launch_task->task_target.object = carrier;
    launch_task->task_target.generation = carrier->generation;
    launch_task->action.launch.ship = launch_id;
    launch_task->action.launch.list = ship_task_parameter(command_idx, 4);
    launch_task->action.launch.remaining = count;
    launch_task->update_interval = 30;
    launch_task->update_ticks = 30;
    if (ship_task_parameter(command_idx, 1) != 0)
    {
        launch_budget = *task_counter;
        *task_counter = launch_budget - count;
        if ((sint32)*task_counter <= 0)
            ship_task_mark_skipped(object, slot_idx);
    }
    return 0;
}

static uint32 ship_task_formation(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *ship;
    SHIP_FORMATION *state;
    uint32 grp_idx;
    FUNCTION_MARKER(0x8009C834, "GAME.OVL");
    ship = object;
    state = &ship->formation;
    if (!state->reservation)
    {
        state->reservation = heap_alloc_back(48);
        if (!state->reservation)
        {
            ship_task_mark_skipped(object, slot_idx);
            return 0;
        }
        state->leader.object = NULL;
        state->slot = 0;
        ship->formation_mode = 0;
        state->grp_idx = 0;
        state->candidate = (OBJECT_REFERENCE){0};
        state->phase = 0;
        state->correction_x = 0;
        state->correction_y = 0;
        state->correction_z = 0;
        state->prev_hit_vx = 0xFFFFFFFF;
        ship->hit_vel.vx = 0;
    }
    grp_idx = ship_task_parameter(command_idx, 2);
    if (grp_idx >= FORMATION_GROUPS)
    {
        diagnostic_report(0, 0x80075AFC, 0x80075A1C);
        ship_task_mark_skipped(object, slot_idx);
        return 0;
    }
    state->grp_idx = grp_idx;
    ship->formation_mode = 1;
    ship_task_mark_skipped(object, slot_idx);
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    return 0;
}

static uint32 ship_task_kill_wait(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier, threshold, category, selection, count = 0;
    FUNCTION_MARKER(0x8009C96C, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    threshold = ship_task_parameter(command_idx, 3);
    category = ship_task_parameter(command_idx, 4);
    selection = ship_task_parameter(command_idx, 5);
    target = game_select_ship_task_target(object, selection, category, identifier, 0);
    if (target != NULL)
    {
        count = game_count_script_ship_objects(identifier, target->kind);
    }
    else if (identifier == 0)
    {
        if (selection != 0)
            count = game_count_objects_by_category(category, selection);
        else if (category == 3)
            count = mission_state.navy_count;
        else
            count = mission_state.league_count;
    }
    if ((sint32)threshold < (sint32)count)
    {
        object->update = (OBJECT_CALLBACK){game_update_ship_task_wait, NULL, NULL};
        object->motion.desired_speed = 0;
        object->action_timer = 30;
        return 1;
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_help_me(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier, helper_limit, health_threshold;
    uint32 reservation, remaining;
    GAME_OBJECT *matches[OBJECT_CAPACITY];
    uint32 candidate_idx = 0;
    GAME_OBJECT *candidate, *prev_target;
    uint32 helper_count;
    OBJECT_CALLBACK callback;
    sint32 health_times_100, max_health;
    FUNCTION_MARKER(0x8009CAC0, "GAME.OVL");
    target = object->attacker.object;
    if (target == NULL)
        return 0;
    if ((uint32)object->attacker.generation != (uint32)target->generation)
        return 0;
    identifier = ship_task_parameter(command_idx, 2);
    helper_limit = ship_task_parameter(command_idx, 3);
    health_threshold = ship_task_parameter(command_idx, 4);
    health_times_100 = (object->shield + object->hull) * 100;
    max_health = script_ships[object->identifier].shield + script_ships[object->identifier].hull;
    if (max_health == 0)
        trap(7);
    if (max_health == -1 && health_times_100 == (sint32)0x80000000)
        trap(0x5D);
    if (health_times_100 / max_health >= (sint32)health_threshold)
        return 0;
    reservation = heap_alloc_back(1024);
    remaining = ship_task_collect_helpers(identifier, matches, object->kind, 0);
    helper_count = object->helpers;
    if ((sint32)helper_count < (sint32)helper_limit && (sint32)remaining > 0)
    {
        do
        {
            candidate = matches[candidate_idx];
            target = object->attacker.object;
            prev_target = candidate->target.object;
            ++candidate_idx;
            if (target != prev_target)
            {
                if (!(candidate->flags & 0x1000))
                {
                    candidate->flags |= 0x1000;
                    candidate->task_target.object = object;
                    candidate->task_target.generation = object->generation;
                    target = object->attacker.object;
                    candidate->target.object = target;
                    callback = candidate->engage;
                    candidate->target.generation = object->attacker.generation;
                    candidate->update = callback;
                    object_invoke(callback, candidate);
                    helper_count = object->helpers;
                    --helper_limit;
                    object->helpers = (uint8)(helper_count + 1);
                }
            }
            helper_count = object->helpers;
            --remaining;
            if ((sint32)helper_count >= (sint32)helper_limit)
                break;
        } while ((sint32)remaining > 0);
    }
    heap_free(reservation);
    return 0;
}

static uint32 ship_task_release_pods(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 count, threshold, pod_idx;
    sint32 health_q8, max_health;
    FUNCTION_MARKER(0x8009CCC0, "GAME.OVL");
    if (object->pods_released == 1)
    {
        ship_task_mark_skipped(object, slot_idx);
        return 0;
    }
    count = ship_task_parameter(command_idx, 3);
    object->pending_pods = (uint8)count;
    threshold = ship_task_parameter(command_idx, 2);
    if (threshold == 0)
    {
        object->pending_pods = (uint8)count;
        ship_task_mark_skipped(object, slot_idx);
        return 0;
    }
    health_q8 = (object->shield + object->hull) << 8;
    max_health = script_ships[object->identifier].shield + script_ships[object->identifier].hull;
    if (max_health == 0)
        trap(7);
    if (max_health == -1 && health_q8 == (sint32)0x80000000)
        trap(0x5D);
    if ((sint32)((uint32)((sint32)((uint32)(health_q8 / max_health) * 100) >> 8)) >= (sint32)threshold)
        return 0;
    hud_queue_message("Escape pod Launching");
    for (pod_idx = 0; (sint32)pod_idx < (sint32)count; ++pod_idx)
    {
        game_create_escape_pod(object);
    }
    object->pending_pods = 0;
    object->pods_released = 1;
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_cloak(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *fade_task;
    uint32 ticks, flags, vertex_idx, vertex_slot, name_slot;
    FUNCTION_MARKER(0x8009CE50, "GAME.OVL");
    if (object->flags & 0x8000)
        return 0;
    ticks = ship_task_parameter(command_idx, 2) * 30;
    if (ticks == 0)
    {
        flags = object->flags;
        object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        object->flags = flags | 0x8000;
    }
    else
    {
        fade_task = object_create(0, 0, 0, 0, 0);
        fade_task->update = (OBJECT_CALLBACK){game_update_object_fade_out, NULL, NULL};
        fade_task->action_timer = ticks;
        fade_task->task_target.object = object;
        fade_task->task_target.generation = object->generation;
        fade_task->action.fade.step = 2;
        fade_task->action.fade.brightness = 255;
        for (vertex_slot = 0; vertex_slot < 6; ++vertex_slot)
        {
            vertex_idx = random_between(1, 80);
            fade_task->action.fade.vertices[vertex_slot] = vertex_idx;
        }
        name_slot = object->name_slot;
        hud_queue_ship_message("%s Cloaking", name_slot);
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static void ship_task_begin_fade_in(GAME_OBJECT *object)
{
    uint32 flags, vertex_slot, vertex_idx;
    flags = object->flags;
    object->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
    object->update = (OBJECT_CALLBACK){game_update_object_fade_in, NULL, NULL};
    object->action.fade.step = 2;
    object->action.fade.brightness = 0;
    object->flags = flags ^ 0x8000;
    for (vertex_slot = 0; vertex_slot < 6; ++vertex_slot)
    {
        vertex_idx = random_between(1, 80);
        object->action.fade.vertices[vertex_slot] = vertex_idx;
    }
}

static uint32 ship_task_uncloak(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 selection, category, range, identifier, distance;
    uint32 name_slot;
    FUNCTION_MARKER(0x8009CFD8, "GAME.OVL");
    if (!(object->flags & 0x8000))
        return 0;
    selection = ship_task_parameter(command_idx, 2);
    category = ship_task_parameter(command_idx, 3);
    range = ship_task_parameter(command_idx, 5);
    if (range == 0)
        range = 0x07FFFFFF;
    if (selection == 0)
    {
        identifier = ship_task_parameter(command_idx, 4);
        if (identifier == 0)
            target = object_pool.player;
        else
            target = game_find_script_ship_near(object, identifier, range, 0);
    }
    else if (selection == 3)
    {
        if (category == 3)
            target = game_find_nearest_navy_object(object, 0);
        else
            target = game_find_nearest_league_object(object, 0);
    }
    else
    {
        target = game_find_nearest_object(object, selection == 2 ? 1 : 0, category, 0);
    }
    if (target == NULL)
        return 0;
    distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
    target_geometry.distance = distance;
    if ((sint32)distance >= (sint32)range)
        return 0;
    game_reposition_cloaked_ship(object);
    ship_task_begin_fade_in(object);
    name_slot = object->name_slot;
    hud_queue_ship_message("%s Uncloaking", name_slot);
    ship_task_mark_skipped(object, slot_idx);
    return 1;
}

static uint32 ship_task_weapons_grid_no_damage(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009D254, "GAME.OVL");
    object->flags |= 0x10000;
    if ((sint32)*task_counter <= 0)
        ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_weapons_grid_off(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *delay_task;
    uint32 ticks;
    FUNCTION_MARKER(0x8009D29C, "GAME.OVL");
    object->systems.grid.mode = 0;
    ticks = ship_task_parameter(command_idx, 2) * 30;
    if ((sint32)ticks > 0)
    {
        delay_task = object_create(1, 0, 0, 0, 0);
        delay_task->update = (OBJECT_CALLBACK){game_update_weapons_grid_delay, NULL, NULL};
        delay_task->task_target.object = object;
        delay_task->task_target.generation = object->generation;
        delay_task->action.grid_delay = ticks;
    }
    if ((sint32)*task_counter <= 0)
        ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_disable_craft(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier, cur_slot;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x8009D3CC, "GAME.OVL");
    if (!(object->disable_capable & 1))
    {
        diagnostic_report(object->identifier, 0x80075B9C, 0x80075A1C);
    }
    cur_slot = object->tasks.cur;
    game_flight.disable_order = 1;
    if (cur_slot == slot_idx && ship_task_validate_attack_target(object) != 0)
    {
        callback = object->engage;
        object->update = callback;
        return 1;
    }
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0);
    if (target == NULL)
        return 0;
    if (target == object)
    {
        diagnostic_report(object->identifier, 0x80075A20, 0x80075A1C);
    }
    object->target.object = target;
    callback = object->engage;
    object->target.generation = target->generation;
    object->update = callback;
    return 1;
}

static uint32 ship_task_id_escape_pods(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 selection, category, identifier, threshold, count;
    FUNCTION_MARKER(0x8009D4DC, "GAME.OVL");
    if (object->pods_released == 1)
    {
        ship_task_mark_skipped(object, slot_idx);
        return 0;
    }
    selection = ship_task_parameter(command_idx, 2);
    category = ship_task_parameter(command_idx, 3);
    identifier = ship_task_parameter(command_idx, 4);
    threshold = ship_task_parameter(command_idx, 5);
    target = game_select_ship_task_target(object, selection, category, identifier, 0);
    count = target != NULL ? game_count_matching_active_ship_objects(target) : 0;
    if ((sint32)threshold < (sint32)count)
        return 0;
    object->action.pod_count = ship_task_parameter(command_idx, 6);
    object->update = (OBJECT_CALLBACK){game_stop_and_launch_escape_pods, NULL, NULL};
    object->pods_released = 1;
    object->motion.desired_speed = 0;
    ship_task_mark_skipped(object, slot_idx);
    return 1;
}

static uint32 ship_task_uncloak_near_pod(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 range, name_slot;
    FUNCTION_MARKER(0x8009D600, "GAME.OVL");
    if (!(object->flags & 0x8000))
        return 0;
    range = ship_task_parameter(command_idx, 2);
    if (range == 0)
        range = 0x07FFFFFF;
    target = game_find_nearest_object_in_range(object, 7, range, 0);
    if (target == NULL)
        return 0;
    game_reposition_cloaked_ship(object);
    name_slot = object->name_slot;
    hud_queue_ship_message("%s Uncloaking", name_slot);
    ship_task_begin_fade_in(object);
    ship_task_mark_skipped(object, slot_idx);
    return 1;
}

static uint32 ship_task_tasklist_finished(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 name_slot;
    FUNCTION_MARKER(0x8009D770, "GAME.OVL");
    name_slot = object->name_slot;
    mission_state.tracked[name_slot].finished = 1;
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_tractorbeam_detach(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    TRACTOR_BEAM *tractor;
    GAME_OBJECT *target;
    uint32 flags;
    FUNCTION_MARKER(0x8009D7C0, "GAME.OVL");
    flags = object->flags;
    if (flags & 0x20000)
    {
        tractor = &object->tractor;
        object->flags = flags ^ 0x20000;
        if (tractor->reservation != 0)
        {
            target = tractor->target.object;
            if (target != NULL)
            {
                if ((uint32)tractor->target.generation == (uint32)target->generation)
                {
                    target->flags ^= 0x40000;
                    target = tractor->target.object;
                    if (target->task_list == 0)
                    {
                        target->update = tractor->saved_update;
                    }
                    else
                    {
                        target->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
                    }
                    target = tractor->target.object;
                    target->draw = tractor->saved_draw;
                    target = tractor->target.object;
                    target->on_hit = tractor->saved_hit;
                }
            }
        }
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_tractorbeam_to_wp(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    TRACTOR_BEAM *tractor;
    GAME_OBJECT *target;
    uint32 identifier, waypoint, range, distance;
    uint32 generation;
    FUNCTION_MARKER(0x8009D88C, "GAME.OVL");
    if (object->flags & 0x8000 || object->flags & 0x20000)
        return 0;
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0x40000);
    if (target == NULL)
        return 0;
    waypoint = ship_task_parameter(command_idx, 3);
    if ((sint32)waypoint >= (sint32)ship_script.next_waypoint || (sint32)waypoint <= 0)
        diagnostic_report(waypoint, 0x80075A88, 0x80075A1C);
    range = ship_task_parameter(command_idx, 4);
    distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
    target_geometry.distance = distance;
    if ((sint32)distance >= (sint32)range)
        return 0;
    if (object->tasks.cur != slot_idx)
        game_report_tractor_capture(object, target);
    tractor = &object->tractor;
    if (tractor->reservation == 0)
    {
        tractor->reservation = heap_alloc_back(80);
        if (!tractor->reservation)
            return 0;
    }
    XASSERT(waypoint < WAYPOINT_CAPACITY);
    tractor->waypoint.x = ship_script.waypoints[waypoint].x;
    tractor->waypoint.y = ship_script.waypoints[waypoint].y;
    tractor->waypoint.z = ship_script.waypoints[waypoint].z;
    if (object->flags & 0x10)
    {
        weapons_get_mount_offset(object, target, &tractor->src_offset);
    }
    else
    {
        tractor->src_offset.vx = 0;
        tractor->src_offset.vy = 0;
        tractor->src_offset.vz = 0;
    }
    if (target->flags & 0x10)
    {
        weapons_get_mount_offset(target, object, &tractor->target_offset);
    }
    else
    {
        tractor->target_offset.vx = 0;
        tractor->target_offset.vy = 0;
        tractor->target_offset.vz = 0;
    }
    tractor->target.object = target;
    generation = target->generation;
    tractor->distance = target_geometry.distance;
    tractor->range = range;
    tractor->pulling = 1;
    tractor->target.generation = generation;
    object->action.approach.distance = 0x07FFFFFF;
    object->flags |= 0x20000;
    object->action.approach.tractor_mode = ship_task_parameter(command_idx, 5);
    object->action_state = 0;
    object->update = (OBJECT_CALLBACK){game_update_tractor_pull, NULL, NULL};
    ship_task_suspend_tractor_target(tractor, target);
    ship_task_mark_skipped(object, slot_idx);
    return 1;
}

static uint32 ship_task_tractorbeam_capture(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    TRACTOR_BEAM *tractor;
    CARRIER_BAY *bay;
    GAME_OBJECT *target;
    uint32 identifier, range, distance;
    FUNCTION_MARKER(0x8009DB6C, "GAME.OVL");
    if (object->flags & 0x8000)
        return 0;
    if (!(object->flags & 0x10))
    {
        diagnostic_report(object->identifier, 0x80075BC4, 0x80075A1C);
    }
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0x40000);
    range = ship_task_parameter(command_idx, 3);
    if (range == 0)
        range = 0x07FFFFFF;
    if (target == NULL || target->kind == 0)
        return 0;
    distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
    target_geometry.distance = distance;
    if ((sint32)distance >= (sint32)range)
        return 0;
    bay = game_find_free_carrier_bay_near_target(object, target);
    if (bay == NULL)
        return 0;
    game_report_tractor_capture(object, target);
    tractor = &object->tractor;
    if (tractor->reservation == 0)
    {
        tractor->reservation = heap_alloc_back(80);
        if (!tractor->reservation)
            return 0;
    }
    object->update = (OBJECT_CALLBACK){game_update_tractor_bay_retrieval, NULL, NULL};
    bay->occupied = 30;
    object->action_bay = bay;
    object->action_state = 1;
    tractor->src_offset.vx = bay->midpoint[0];
    tractor->src_offset.vy = bay->midpoint[1];
    tractor->src_offset.vz = bay->midpoint[2];
    if (target->flags & 0x10)
    {
        weapons_get_mount_offset(target, object, &tractor->target_offset);
    }
    else
    {
        tractor->target_offset.vx = 0;
        tractor->target_offset.vy = 0;
        tractor->target_offset.vz = 0;
    }
    tractor->target.object = target;
    tractor->target.generation = target->generation;
    tractor->pulling = 1;
    ship_task_suspend_tractor_target(tractor, target);
    object->flags |= 0x20000;
    return 1;
}

static uint32 ship_task_hold_if_alive(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 selection, category, identifier;
    FUNCTION_MARKER(0x8009DDA4, "GAME.OVL");
    selection = ship_task_parameter(command_idx, 2);
    category = ship_task_parameter(command_idx, 3);
    identifier = ship_task_parameter(command_idx, 4);
    target = game_select_ship_task_target(object, selection, category, identifier, 0);
    if (target == NULL)
        return 0;
    ship_task_begin_hold(object);
    return 1;
}

static uint32 ship_task_gate_escape(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 name_slot;
    FUNCTION_MARKER(0x8009DE54, "GAME.OVL");
    object->action_timer = 30;
    object->update = (OBJECT_CALLBACK){warp_update_ship_departure, NULL, NULL};
    object->action_state = 0;
    object->flags |= 0x200000;
    object->motion.desired_speed = script_ships[object->identifier].speed;
    name_slot = object->name_slot;
    object->action.warp.prev_distance = 0x07FFFFFF;
    hud_queue_ship_message("%s Exiting sector via Jumpgate", name_slot);
    return 1;
}

static uint32 ship_task_player_damage(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 damage_limit;
    sint32 max_hull;
    FUNCTION_MARKER(0x8009DF18, "GAME.OVL");
    damage_limit = ship_task_parameter(command_idx, 2);
    object->player_damage_limit = damage_limit;
    if (damage_limit == 0 && (sint32)object->hull <= 0)
    {
        max_hull = script_ships[object->identifier].hull;
        object->hull = max_hull < 101 ? 10 : (uint32)(max_hull >> 3);
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_warphole_escape(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 name_slot;
    FUNCTION_MARKER(0x8009DFB8, "GAME.OVL");
    if (radial_mesh_active == 0)
    {
        diagnostic_report(object->identifier, 0x80075BDC, 0x80075A1C);
        return 0;
    }
    object->update = (OBJECT_CALLBACK){warp_update_timed_departure, NULL, NULL};
    object->action_state = 0;
    object->motion.desired_speed = 0;
    object->flags |= 0x200000;
    name_slot = object->name_slot;
    hud_queue_ship_message("%s Warping out of sector", name_slot);
    return 1;
}

static uint32 ship_task_break_formation(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009E078, "GAME.OVL");
    if (object->formation_mode == 1)
    {
        object->formation_mode = 255;
    }
    else
    {
        diagnostic_report(object->identifier, 0x80075BF4, 0x80075A1C);
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_beam_laser_damage(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 mode;
    FUNCTION_MARKER(0x8009E0EC, "GAME.OVL");
    mode = ship_task_parameter(command_idx, 2);
    if (object->flags & 0x01000000)
    {
        if (mode == 1)
            object->flags ^= 0x01000000;
    }
    else if (mode == 0)
    {
        object->flags |= 0x01000000;
    }
    if ((sint32)*task_counter <= 0)
        ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_beam_instant_kill(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 selection, category, identifier;
    FUNCTION_MARKER(0x8009E190, "GAME.OVL");
    selection = ship_task_parameter(command_idx, 2);
    category = ship_task_parameter(command_idx, 3);
    identifier = ship_task_parameter(command_idx, 4);
    target = game_select_ship_task_target(object, selection, category, identifier, 0);
    if (target != NULL)
    {
        object->beam_target.object = target;
        object->beam_target.generation = target->generation;
        object->flags |= 0x02000000;
    }
    else
    {
        if (object->flags & 0x02000000)
            object->flags ^= 0x02000000;
    }
    return 0;
}

static uint32 ship_task_roam_around(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009E24C, "GAME.OVL");
    if (object->flags & 0x10)
    {
        diagnostic_report(object->identifier, 0x80075C28, 0x80075A1C);
    }
    if (object->tasks.cur != slot_idx)
    {
        object->task_coords[0] = object->motion.coords[0];
        object->task_coords[1] = object->motion.coords[1];
        object->task_coords[2] = object->motion.coords[2];
        object->control.waypoint.x = 0;
    }
    object->action_timer = 90;
    object->update = (OBJECT_CALLBACK){game_update_ship_random_point, NULL, NULL};
    return 1;
}

static uint32 ship_task_warphole_close(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 identifier;
    FUNCTION_MARKER(0x8009E2F0, "GAME.OVL");
    identifier = object->identifier;
    if (((uint32)(sint16)script_ships[identifier].model) != MODEL_WARPGATE)
        diagnostic_report(identifier, 0x80075C4C, 0x80075A1C);
    object->update = (OBJECT_CALLBACK){warp_update_lifetime, NULL, NULL};
    return 1;
}

static uint32 ship_task_clone_device(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009E374, "GAME.OVL");
    if (object->kind != 1)
    {
        diagnostic_report(object->identifier, 0x80075C68, 0x80075A1C);
    }
    object->flags |= 0x20000000;
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_clone_time(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 elapsed;
    FUNCTION_MARKER(0x8009E3EC, "GAME.OVL");
    object->flags |= 0x20000000;
    elapsed = (uint32)(((uint64)(frame_number - mission_state.script_start_frame) * 0x88888889) >> 32) >> 4;
    if ((sint32)elapsed >= (sint32)ship_task_parameter(command_idx, 2))
        return 0;
    ship_begin_allegiance_change(object);
    ship_task_mark_skipped(object, slot_idx);
    return 1;
}

static uint32 ship_task_remote_destruct(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier;
    FUNCTION_MARKER(0x8009E490, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0);
    if (target == NULL)
        return 0;
    if (target == object_pool.player)
    {
        /* the original name argument held a distance */
        stream_enqueue_text(400, 0, " suffers MOLE MISSILE re-programming");
        (void)object_pool.player;
        mission_fail();
    }
    else
    {
        object_invoke(target->on_death, target);
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_jumpgate_wait_signal(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009E56C, "GAME.OVL");
    object->update = (OBJECT_CALLBACK){warp_wait_for_completion, NULL, NULL};
    return 1;
}

static uint32 ship_task_hold_until_disabled(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier;
    FUNCTION_MARKER(0x8009E588, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_select_ship_task_target(object, 0, 0, identifier, 0);
    if (target == NULL || target->flags & 0x40000000)
        return 0;
    ship_task_begin_hold(object);
    return 1;
}

static uint32 ship_task_planet_attack_me(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 threshold;
    FUNCTION_MARKER(0x8009E68C, "GAME.OVL");
    threshold = ship_task_parameter(command_idx, 2);
    if (threshold < (uint32)(((uint64)(frame_number - mission_state.script_start_frame) * 0x88888889) >> 32) >> 4)
    {
        hud_queue_message("Warning : Moonbase weapons grid powering up");
        warp_create_planet_fire(object);
        ship_task_mark_skipped(object, slot_idx);
    }
    return 0;
}

static uint32 ship_task_hold_until_grid_down(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier;
    FUNCTION_MARKER(0x8009E728, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0);
    if (target == NULL)
        return 0;
    if (!(target->flags & 0x10))
    {
        diagnostic_report(object->identifier, 0x80075C88, 0x80075A1C);
    }
    if (object->systems.grid.mode == 0)
        return 0;
    ship_task_begin_hold(object);
    return 1;
}

static uint32 ship_task_set_players_side(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *player;
    uint32 side;
    sint32 cur_side;
    FUNCTION_MARKER(0x8009E7EC, "GAME.OVL");
    side = ship_task_parameter(command_idx, 2);
    cur_side = object_pool.player_side;
    if (side != (uint32)cur_side)
    {
        if (side != 3 && side != 1)
            diagnostic_report(object->identifier, 0x80075CA0, 0x80075A1C);
        if (cur_side != 3 && cur_side != 1)
            diagnostic_report(object->identifier, 0x80075CB4, 0x80075A1C);
        if ((side == 3 || side == 1) && (cur_side == 3 || cur_side == 1))
        {
            player = object_pool.player;
            XASSERT(player != NULL);
            object_list_remove(player, player->category);
            player->category = (uint8)side;
            object_list_prepend(player, side);
            object_pool.player_side = (sint16)side;
        }
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_tumble_death_mars(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 mars_idx, dx, dy, dz;
    sint32 distance, numerator, vx, vy;
    FUNCTION_MARKER(0x8009E9A8, "GAME.OVL");
    mars_idx = planets.mars;
    if (mars_idx == 0xFFFFFFFF)
    {
        diagnostic_report(object->identifier, 0x80075CC8, 0x80075A1C);
        return 0;
    }
    object->update = (OBJECT_CALLBACK){game_update_drifting_object, NULL, NULL};
    dx = planets.entries[mars_idx].pos.x - object->motion.coords[0];
    dz = planets.entries[mars_idx].pos.z - object->motion.coords[2];
    dy = planets.entries[mars_idx].pos.y - object->motion.coords[1];
    distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz);
    numerator = dx * 48;
    if (distance == 0)
        trap(7);
    if (distance == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    vx = numerator / distance;
    numerator = dy * 48;
    if (distance == 0)
        trap(7);
    if (distance == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    vy = numerator / distance;
    numerator = dz * 48;
    if (distance == 0)
        trap(7);
    if (distance == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    object->motion.acceleration.vz = 0;
    object->motion.acceleration.vy = 0;
    object->motion.acceleration.vx = 0;
    object->drift_step[0] = (uint16)vx;
    object->drift_step[1] = (uint16)vy;
    object->drift_step[2] = (uint16)((uint32)(numerator / distance));
    target_geometry.distance = distance;
    hud_queue_message("Warning : Starport orbit destabilizing");
    object->action.drift.target[0] = random_signed_between(5, 13);
    object->action.drift.target[1] = random_signed_between(5, 13);
    object->action.drift.target[2] = random_signed_between(5, 13);
    object->action.drift.angle[2] = 0;
    object->action.drift.angle[1] = 0;
    object->action.drift.angle[0] = 0;
    object->action.drift.turn_ticks = 0;
    object->action.drift.effect_ticks = 0;
    object->action_timer = 0;
    return 1;
}

static uint32 ship_task_attack_planet(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 threshold, name_slot;
    char text[120] = {0};
    FUNCTION_MARKER(0x8009EBAC, "GAME.OVL");
    if (mission_state.events_locked == 1)
        return 0;
    threshold = ship_task_parameter(command_idx, 2);
    if (threshold >= ((uint32)(((uint64)(frame_number - mission_state.script_start_frame) * 0x88888889) >> 32)) >> 4)
        return 0;
    if (planets.rock != 0xFFFFFFFF)
    {
        strcpy(text, "TRAITOR PILOT DETECTED - SELF DESTRUCT INITIATED");
        object->action.beam_idx = planets.rock;
        strcat(text, "TITAN");
        object->update = (OBJECT_CALLBACK){beam_update_planet_attack, NULL, NULL};
    }
    else
    {
        if (planets.iris != 0xFFFFFFFF)
        {
            name_slot = object->name_slot;
            /* the second substitution had no string argument */
            sprintf(text, "%s- Is targeting the planet %s- Is targetting the moon ", mission_state.tracked[name_slot].name, "");
            object->action.beam_idx = planets.iris;
            strcat(text, "IRIS");
            object->update = (OBJECT_CALLBACK){beam_draw_planet_effect, NULL, NULL};
        }
        else
        {
            diagnostic_report(object->identifier, 0x80075CF0, 0x80075A1C);
        }
    }
    ship_task_mark_skipped(object, slot_idx);
    object->action_timer = 900;
    object->action.beam.phase = 0;
    object->action.beam.timer = 0;
    if (text[0] != 0)
        hud_queue_message(text);
    return 1;
}

static uint32 ship_task_emp_beam_laser(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009ED80, "GAME.OVL");
    object->flags |= 0x80000000;
    return 0;
}

static uint32 ship_task_emp_damage_off(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    FUNCTION_MARKER(0x8009ED98, "GAME.OVL");
    object->flags |= 0x400;
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_decloak_id_check(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 ship_id, limit, ship_idx, count, name_slot;
    FUNCTION_MARKER(0x8009EDC4, "GAME.OVL");
    if (!(object->flags & 0x8000))
        return 0;
    ship_id = ship_task_parameter(command_idx, 2);
    limit = ship_task_parameter(command_idx, 3);
    ship_idx = ship_id;
    count = game_count_script_ship_objects(ship_id, script_ships[ship_idx].category);
    if ((sint32)limit < (sint32)count || (sint32)limit >= (sint16)script_ships[ship_idx].spawned)
        return 0;
    game_reposition_cloaked_ship(object);
    ship_task_begin_fade_in(object);
    name_slot = object->name_slot;
    hud_queue_ship_message("%s Uncloaking", name_slot);
    ship_task_mark_skipped(object, slot_idx);
    return 1;
}

static uint32 ship_task_hold_until_docked(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 ship, threshold;
    FUNCTION_MARKER(0x8009EF7C, "GAME.OVL");
    ship = ship_task_parameter(command_idx, 2);
    threshold = ship_task_parameter(command_idx, 3);
    if ((sint16)script_ships[ship].docked < (sint32)threshold)
    {
        ship_task_begin_hold(object);
        return 1;
    }
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_remote_gate_escape(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier, name_slot;
    FUNCTION_MARKER(0x8009F038, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_find_script_ship_near(object, identifier, 0x07FFFFFF, 0);
    if (target == NULL)
        return 0;
    target->action_timer = 30;
    target->update = (OBJECT_CALLBACK){warp_update_ship_departure, NULL, NULL};
    target->action_state = 0;
    target->flags |= 0x200000;
    target->motion.desired_speed = script_ships[target->identifier].speed;
    target->action.warp.prev_distance = 0x07FFFFFF;
    name_slot = target->name_slot;
    hud_queue_ship_message("%s Exiting sector via Jumpgate", name_slot);
    ship_task_mark_skipped(object, slot_idx);
    return 0;
}

static uint32 ship_task_friendly_ship(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 mode, start_seconds;
    FUNCTION_MARKER(0x8009F148, "GAME.OVL");
    mode = ship_task_parameter(command_idx, 2);
    start_seconds = ship_task_parameter(command_idx, 3);
    if (start_seconds * 30 < frame_number)
    {
        if (mode != 0)
        {
            object->flags |= 0x4000;
        }
        else
        {
            if (object->flags & 0x4000)
                object->flags ^= 0x4000;
        }
        ship_task_mark_skipped(object, slot_idx);
    }
    return 0;
}

static uint32 ship_task_set_side(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *created;
    uint32 category, start_seconds, shield, hull, identifier, sensor, ship_idx;
    FUNCTION_MARKER(0x8009F1FC, "GAME.OVL");
    category = ship_task_parameter(command_idx, 2);
    start_seconds = ship_task_parameter(command_idx, 3);
    if (start_seconds * 30 >= frame_number || object->kind == category)
        return 0;
    hull = object->hull;
    shield = object->shield;
    identifier = object->identifier;
    sensor = object->sensor;
    object->shield = 10;
    object->hull = 10;
    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->update = (OBJECT_CALLBACK){object_release, NULL, NULL};
    ship_idx = identifier;
    script_ships[ship_idx].category = category;
    created = game_spawn_script_ship(identifier, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0, 0, 0);
    created->shield = shield;
    created->hull = hull;
    created->sensor = sensor;
    created->task_list = ((uint32)(sint16)script_ships[ship_idx].task_list);
    ship_tasks_copy(created, object);
    ship_start(created->identifier, created);
    created->kind = category;
    created->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    ship_task_copy_orientation(created, object);
    return 1;
}

static uint32 ship_task_hold_until_partial_disable(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    GAME_OBJECT *target;
    uint32 identifier;
    FUNCTION_MARKER(0x8009F404, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_select_ship_task_target(object, 0, 0, identifier, 0);
    if (target == NULL || target->flags & 0x00400000)
        return 0;
    ship_task_begin_hold(object);
    return 1;
}

static uint32 ship_task_hold_until_tractored(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    TRACTOR_BEAM *tractor;
    GAME_OBJECT *target;
    uint32 identifier;
    FUNCTION_MARKER(0x8009F494, "GAME.OVL");
    identifier = ship_task_parameter(command_idx, 2);
    target = game_select_ship_task_target(object, 0, 0, identifier, 0);
    if (target == NULL || target->flags & 0x40000)
    {
        tractor = &object->tractor;
        if (tractor->reservation != 0 && tractor->target.object != NULL)
            return 0;
    }
    ship_task_begin_hold(object);
    return 1;
}

static uint32 ship_task_hold_if_dead(GAME_OBJECT *object, uint32 command_idx, uint32 slot_idx, uint32 *task_counter)
{
    uint32 ship;
    FUNCTION_MARKER(0x8009F540, "GAME.OVL");
    ship = ship_task_parameter(command_idx, 2);
    if ((sint16)script_ships[ship].destroyed <= 0)
        return 0;
    ship_task_begin_hold(object);
    return 1;
}

void ship_tasks_dispatch(GAME_OBJECT *object)
{
    static uint32 (*const handlers[])(GAME_OBJECT *, uint32, uint32, uint32 *) = {
        NULL,
        ship_task_attack_if_close,
        ship_task_defend_ship,
        ship_task_attack_nearest_enemy,
        ship_task_self_destruct,
        ship_task_hold_pos,
        ship_task_attack_ship,
        ship_task_tractorbeam_attach,
        ship_task_launch_if,
        ship_task_goto,
        ship_task_avoid_ship,
        ship_task_patrol_waypoints,
        ship_task_guard_ship,
        ship_task_approach_ship,
        ship_task_dock_with_ship,
        ship_task_request_launch,
        ship_task_formation,
        ship_task_kill_wait,
        ship_task_help_me,
        ship_task_release_pods,
        ship_task_cloak,
        ship_task_uncloak,
        ship_task_weapons_grid_no_damage,
        ship_task_weapons_grid_off,
        ship_task_disable_craft,
        ship_task_id_escape_pods,
        ship_task_uncloak_near_pod,
        ship_task_tasklist_finished,
        ship_task_tractorbeam_detach,
        ship_task_tractorbeam_to_wp,
        ship_task_tractorbeam_capture,
        ship_task_hold_if_alive,
        ship_task_gate_escape,
        ship_task_player_damage,
        ship_task_warphole_escape,
        ship_task_break_formation,
        ship_task_beam_laser_damage,
        ship_task_beam_instant_kill,
        ship_task_roam_around,
        ship_task_warphole_close,
        ship_task_clone_device,
        ship_task_clone_time,
        ship_task_remote_destruct,
        ship_task_jumpgate_wait_signal,
        ship_task_hold_until_disabled,
        ship_task_planet_attack_me,
        ship_task_hold_until_grid_down,
        ship_task_set_players_side,
        ship_task_tumble_death_mars,
        ship_task_attack_planet,
        ship_task_emp_beam_laser,
        ship_task_emp_damage_off,
        ship_task_decloak_id_check,
        ship_task_hold_until_docked,
        ship_task_remote_gate_escape,
        ship_task_friendly_ship,
        ship_task_set_side,
        ship_task_hold_until_partial_disable,
        ship_task_hold_until_tractored,
        ship_task_hold_if_dead,
    };
    GAME_OBJECT *target, *assisted_ship;
    uint32 flags, generation, command_idx, kind, slot_idx = 0;
    OBJECT_CALLBACK callback;
    SHIP_TASK *task_slot;
    FUNCTION_MARKER(0x8009AB58, "GAME.OVL");
    flags = object->flags;
    game_flight.disable_order = 0;
    if ((flags & 0x10000010) == 0x10000000)
    {
        target = object_pool.player;
        object->target.object = target;
        generation = target->generation;
        object->update = (OBJECT_CALLBACK){maneuver_update_combat, NULL, NULL};
        object->target.generation = (uint16)generation;
        return;
    }
    if ((sint32)object->sensor <= 0 || flags & 0x400000)
    {
        flags = object->flags;
        object->sensor = 1;
        if (flags & 0x400000)
            object->flags = flags ^ 0x400000;
    }
    target = object->target.object;
    flags = object->flags;
    object->prev_target.object = target;
    object->prev_target.generation = object->target.generation;
    if (flags & 0x2000)
        object->flags = flags ^ 0x2000;
    if (object->flags & 0x1000)
    {
        target = object->target.object;
        if (target != NULL)
        {
            if ((uint32)object->target.generation == (uint32)target->generation)
            {
                callback = object->engage;
                object->update = callback;
                object_invoke(callback, object);
                return;
            }
        }
        assisted_ship = object->task_target.object;
        object->flags ^= 0x1000;
        if (assisted_ship != NULL)
        {
            if ((uint32)object->task_target.generation == (uint32)assisted_ship->generation)
                assisted_ship->helpers = (uint8)(assisted_ship->helpers - 1);
        }
    }
    target = object->attacker.object;
    if (target != NULL)
    {
        if ((uint32)object->attacker.generation != (uint32)target->generation)
            object->helpers = 0;
    }
    else
    {
        object->helpers = 0;
    }
    task_slot = object->tasks.entries;
    object->prev_contact.object = NULL;
    for (; slot_idx < TASK_LIST_LENGTH; ++slot_idx, ++task_slot)
    {
        command_idx = task_slot->command;
        if (command_idx == 0xFFFFFFFF)
        {
            diagnostic_report(object->identifier, 0x80075A00, 0x80075A1C);
            return;
        }
        if (command_idx != 0xFFFFFFFE)
        {
            XASSERT(command_idx < ship_script.next_command);
            kind = ship_script.commands[command_idx].kind;
            XASSERT(kind < 60);
            uint32 started = kind == 0 ? ship_task_noop() : handlers[kind](object, command_idx, slot_idx, &task_slot->counter);
            if (started != 0)
            {
                uint32 prev_slot = object->tasks.cur;
                callback = object->update;
                object->tasks.cur = slot_idx;
                object->tasks.prev = prev_slot;
                object_invoke(callback, object);
                return;
            }
        }
    }
}
