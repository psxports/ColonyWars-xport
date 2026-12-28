#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static uint32 objective_ship_missing(const MISSION_CONDITION *condition)
{
    uint32 ship_id;
    FUNCTION_MARKER(0x800AC9B8, "GAME.OVL");
    ship_id = condition->ship_id;
    return game_find_active_ship_by_identifier(ship_id, ((sint32)ship_id >= 1000 ? 0 : script_ships[ship_id].category)) == 0;
}

static uint32 objective_deadline_passed(const MISSION_CONDITION *condition)
{
    uint32 deadline, elapsed, remaining, minutes;
    char text[40];
    FUNCTION_MARKER(0x800ACA0C, "GAME.OVL");
    deadline = condition->threshold;
    elapsed = frame_number - mission_state.script_start_frame + 1;
    if ((sint32)deadline <= 35999)
    {
        remaining = deadline - elapsed;
        minutes = (sint32)remaining / 1800;
        gameplay_scratch = minutes;
        if (minutes * 1800 == remaining && (sint32)minutes > 0)
        {
            sprintf(text, "%d minute", (sint32)minutes);
            if ((sint32)gameplay_scratch >= 2)
                strcat(text, "s");
            strcat(text, " remaining");
            hud_queue_message(text);
        }
    }
    return (sint32)deadline < (sint32)elapsed;
}

static uint32 objective_unsigned_deadline_passed(const MISSION_CONDITION *condition)
{
    FUNCTION_MARKER(0x800ACB24, "GAME.OVL");
    return condition->threshold < frame_number - mission_state.script_start_frame;
}

static uint32 objective_navy_defeated(const MISSION_CONDITION *condition)
{
    uint32 empty_checks;
    FUNCTION_MARKER(0x800ACB54, "GAME.OVL");
    if (mission_state.navy_count != 0)
    {
        mission_state.navy_empty_checks = 0;
        return 0;
    }
    empty_checks = mission_state.navy_empty_checks + 1;
    mission_state.navy_empty_checks = empty_checks;
    return (sint32)empty_checks >= 4;
}

static uint32 objective_league_defeated(const MISSION_CONDITION *condition)
{
    uint32 empty_checks;
    FUNCTION_MARKER(0x800ACB9C, "GAME.OVL");
    if (mission_state.league_count != 0)
    {
        mission_state.league_empty_checks = 0;
        return 0;
    }
    empty_checks = mission_state.league_empty_checks + 1;
    mission_state.league_empty_checks = empty_checks;
    return (sint32)empty_checks >= 4;
}

static uint32 objective_tracked_ship_finished(const MISSION_CONDITION *condition)
{
    FUNCTION_MARKER(0x800ACBE4, "GAME.OVL");
    return mission_state.tracked[(condition->ship_id - 1000)].finished == 1;
}

static uint32 objective_destroyed_count(const MISSION_CONDITION *condition)
{
    uint32 ship_id, size_filter, category, threshold, matching_count = 0, ship_idx;
    sint32 destroyed;
    FUNCTION_MARKER(0x800ACC34, "GAME.OVL");
    ship_id = condition->ship_id;
    size_filter = condition->size_filter;
    category = condition->category;
    threshold = condition->threshold;
    if ((sint32)ship_id >= 1000)
        return mission_state.tracked[(ship_id - 1000)].destroyed != 0;
    if (ship_id != 0)
    {
        matching_count = (uint32)(sint16)script_ships[ship_id].destroyed;
    }
    else
    {
        for (ship_idx = 0; ship_idx < SCRIPT_SHIP_COUNT; ++ship_idx)
        {
            if (script_ships[ship_idx].category != category)
                continue;
            destroyed = (sint16)script_ships[ship_idx].destroyed;
            if (destroyed == 0)
                continue;
            if (size_filter == 3 || size_filter == 2 && (sint16)script_ships[ship_idx].size == 2)
                matching_count += destroyed;
            else if (size_filter == 1 && (sint16)script_ships[ship_idx].size == 1)
                matching_count += (uint32)(sint16)script_ships[ship_idx].destroyed;
        }
    }
    return (sint32)matching_count >= (sint32)threshold;
}

static uint32 objective_docked_count(const MISSION_CONDITION *condition)
{
    uint32 ship_id, size_filter, category, threshold, matching_count = 0, ship_idx;
    sint32 docked;
    FUNCTION_MARKER(0x800ACDB0, "GAME.OVL");
    ship_id = condition->ship_id;
    size_filter = condition->size_filter;
    category = condition->category;
    threshold = condition->threshold;
    if ((sint32)ship_id >= 1000)
        return mission_state.tracked[(ship_id - 1000)].docked != 0;
    if (ship_id != 0)
    {
        matching_count = (uint32)(sint16)script_ships[ship_id].docked;
    }
    else
    {
        for (ship_idx = 0; ship_idx < SCRIPT_SHIP_COUNT; ++ship_idx)
        {
            if (script_ships[ship_idx].category != category)
                continue;
            docked = (sint16)script_ships[ship_idx].docked;
            if (docked == 0)
                continue;
            if (size_filter == 3 || size_filter == 2 && (sint16)script_ships[ship_idx].size == 2)
                matching_count += docked;
            else if (size_filter == 1 && (sint16)script_ships[ship_idx].size == 1)
                matching_count += (uint32)(sint16)script_ships[ship_idx].docked;
        }
    }
    return (sint32)matching_count >= (sint32)threshold;
}

static uint32 objective_jumpgate_reached(const MISSION_CONDITION *condition)
{
    FUNCTION_MARKER(0x800ACFF0, "GAME.OVL");
    if (training.warp_finished == 0)
        return 0;
    campaign_progress.result = (uint16)5;
    scene_state.exit_code = 3;
    return 1;
}

static uint32 objective_pursuit_finished(const MISSION_CONDITION *condition)
{
    FUNCTION_MARKER(0x800AD02C, "GAME.OVL");
    if (training.pursuit_active != 0)
        return 0;
    campaign_progress.result = (uint16)6;
    return 1;
}

static uint32 objective_disabled_count(const MISSION_CONDITION *condition)
{
    GAME_OBJECT *object;
    uint32 ship_id, category, threshold, disabled_count = 0;
    FUNCTION_MARKER(0x800AD058, "GAME.OVL");
    ship_id = condition->ship_id;
    category = condition->category;
    threshold = condition->threshold;
    if (ship_id == 0)
    {
        if (category != 3 && category != 1)
            diagnostic_report(0x29A, 0x80075DE4, 0x80075DFC);
        object = object_lookup(category);
        while (object != NULL)
        {
            if ((object->flags & 0x40000010) == 0x40000010)
                ++disabled_count;
            object = object->category_next;
        }
    }
    else if ((sint32)ship_id >= 1000)
    {
        object = mission_state.tracked[(ship_id - 1000)].object;
        if (object != NULL && (object->flags & 0x40000010) == 0x40000010)
            disabled_count = 1;
    }
    else
    {
        object = object_lookup(script_ships[ship_id].category);
        while (object != NULL)
        {
            if ((object->flags & 0x40000010) == 0x40000010)
                ++disabled_count;
            object = object->category_next;
        }
    }
    return (sint32)disabled_count >= (sint32)threshold;
}

static uint32 objective_planet_destroyed(const MISSION_CONDITION *condition)
{
    FUNCTION_MARKER(0x800AD200, "GAME.OVL");
    return mission_state.planet_destroyed;
}

static uint32 objective_no_active_navy_fighters(const MISSION_CONDITION *condition)
{
    GAME_OBJECT *object;
    uint32 fighter_count = 0;
    FUNCTION_MARKER(0x800AD210, "GAME.OVL");
    object = object_lookup(3);
    while (object != NULL)
    {
        if ((object->flags & 0x10) == 0)
            ++fighter_count;
        object = object->category_next;
    }
    return fighter_count == 0;
}

static uint32 objective_rings_complete(const MISSION_CONDITION *condition)
{
    FUNCTION_MARKER(0x800ACF2C, "GAME.OVL");
    if ((sint32)training.completion > 0)
        return 1;
    if (training.ring_crossed[training.ring_order[training.ring_count - 1] - 1] == 0)
        return 0;
    radio_request_message(0x149, "All rings traversed. Head for the Jumpgate to complete the mission.");
    training.completion = 1;
    return 1;
}

void game_config_objective_text(void)
{
    FUNCTION_MARKER(0x80093C48, "GAME.OVL");
}

void game_config_set_hoop_path(const char *const *arguments, uint32 command_idx)
{
    uint32 ring_count, arg_idx;
    MISSION_CONDITION *condition;
    sint32 ring_number;
    FUNCTION_MARKER(0x800939D4, "GAME.OVL");
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_rings_complete;
    if (string_to_integer(arguments[command_idx + 1]) == 0)
        diagnostic_report(666, 0x80074FE4, 0x80074F80);
    arg_idx = command_idx;
    ring_count = 0;
    for (;;)
    {
        ring_number = string_to_integer(arguments[arg_idx + 1]);
        ++arg_idx;
        if (ring_number <= 0)
            break;
        XASSERT(ring_count < 60);
        training.ring_crossed[ring_count] = 0;
        training.ring_order[ring_count++] = ring_number;
        string_to_integer(arguments[arg_idx + 1]);
    }
    training.ring_count = ring_count;
    mission_state.script_words += 1 + ring_count;
}

void game_config_add_jumpgate_objective(void)
{
    MISSION_CONDITION *condition;
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_jumpgate_reached;
    FUNCTION_MARKER(0x80093BB0, "GAME.OVL");
    mission_state.script_words += 1;
}

void game_config_add_drone_objective(void)
{
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x80093BCC, "GAME.OVL");
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_pursuit_finished;
    mission_state.script_words += 1;
}

void game_config_destroy_ship_objective(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_id;
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x800947F0, "GAME.OVL");
    ship_id = string_to_integer(arguments[command_idx + 1]);
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_ship_missing;
    condition->ship_id = ship_id;
    mission_state.script_words += 2;
}

void game_config_time_greater_objective(const char *const *arguments, uint32 command_idx)
{
    uint32 deadline;
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x800948AC, "GAME.OVL");
    deadline = string_to_integer(arguments[command_idx + 1]);
    if ((sint32)deadline <= 0x1A5DF)
        deadline *= 30;
    if ((sint32)deadline < 0)
        deadline = 0x7FFFFFF;
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_deadline_passed;
    condition->threshold = deadline;
    mission_state.script_words += 2;
}

void game_config_time_less_objective(const char *const *arguments, uint32 command_idx)
{
    uint32 deadline;
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x80094998, "GAME.OVL");
    deadline = string_to_integer(arguments[command_idx + 1]);
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_unsigned_deadline_passed;
    deadline *= 30;
    condition->threshold = deadline;
    mission_state.script_words += 2;
}

void game_config_ship_finished_objective(const char *const *arguments, uint32 command_idx)
{
    uint32 ship_id;
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x80094A5C, "GAME.OVL");
    ship_id = string_to_integer(arguments[command_idx + 1]);
    if ((sint32)ship_id < 1000)
        diagnostic_report(ship_id, 0x800750FC, 0x80074F80);
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_tracked_ship_finished;
    condition->ship_id = ship_id;
    mission_state.script_words += 2;
}

void game_config_ships_destroyed_objective(const char *const *arguments, uint32 command_idx)
{
    uint32 size_filter, category, ship_id, threshold;
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x80094B48, "GAME.OVL");
    size_filter = string_to_integer(arguments[command_idx + 1]);
    category = string_to_integer(arguments[command_idx + 2]);
    ship_id = string_to_integer(arguments[command_idx + 3]);
    threshold = string_to_integer(arguments[command_idx + 4]);
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_destroyed_count;
    condition->size_filter = size_filter;
    condition->category = category;
    condition->ship_id = ship_id;
    condition->threshold = threshold;
    mission_state.script_words += 5;
}

void game_config_ships_docked_objective(const char *const *arguments, uint32 command_idx)
{
    uint32 size_filter, category, ship_id, threshold;
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x80094CA0, "GAME.OVL");
    size_filter = string_to_integer(arguments[command_idx + 1]);
    category = string_to_integer(arguments[command_idx + 2]);
    ship_id = string_to_integer(arguments[command_idx + 3]);
    threshold = string_to_integer(arguments[command_idx + 4]);
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_docked_count;
    condition->size_filter = size_filter;
    condition->category = category;
    condition->ship_id = ship_id;
    condition->threshold = threshold;
    mission_state.script_words += 5;
}

void game_config_ship_disabled_objective(const char *const *arguments, uint32 command_idx)
{
    MISSION_CONDITION *condition;
    FUNCTION_MARKER(0x80095134, "GAME.OVL");
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_disabled_count;
    condition->size_filter = string_to_integer(arguments[command_idx + 1]);
    condition->category = string_to_integer(arguments[command_idx + 2]);
    condition->ship_id = string_to_integer(arguments[command_idx + 3]);
    condition->threshold = string_to_integer(arguments[command_idx + 4]);
    mission_state.script_words += 5;
}

void game_config_navy_defeated_objective(void)
{
    MISSION_CONDITION *condition;
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_navy_defeated;
    FUNCTION_MARKER(0x8009509C, "GAME.OVL");
    mission_state.script_words += 1;
}

void game_config_league_defeated_objective(void)
{
    MISSION_CONDITION *condition;
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_league_defeated;
    FUNCTION_MARKER(0x80095118, "GAME.OVL");
    mission_state.script_words += 1;
}

void game_config_planet_destroyed_objective(void)
{
    MISSION_CONDITION *condition;
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_planet_destroyed;
    FUNCTION_MARKER(0x800952DC, "GAME.OVL");
    mission_state.script_words += 1;
}

void game_config_add_objective(const char *const *arguments, uint32 command_idx)
{
    MISSION_OBJECTIVE *objective;
    sint32 condition_number;
    FUNCTION_MARKER(0x80094E08, "GAME.OVL");
    XASSERT(mission_state.objective_count < 5);
    objective = &mission_state.objectives[mission_state.objective_count++];
    objective->requirement_count = 0;
    condition_number = string_to_integer(arguments[command_idx + 1]);
    while (condition_number != -1)
    {
        XASSERT(condition_number > 0 && (uint32)condition_number <= mission_state.condition_count);
        XASSERT(objective->requirement_count < 5);
        objective->requirements[objective->requirement_count++] = &mission_state.conditions[condition_number - 1];
        ++mission_state.script_words;
        condition_number = string_to_integer(arguments[command_idx + objective->requirement_count + 1]);
    }
    if (objective->requirement_count == 0)
        diagnostic_report(0, 0x80075118, 0x80074F80);
}

void game_config_set_mission_ending(const char *const *arguments, uint32 command_idx)
{
    uint32 chapter, mission, success;
    MISSION_OBJECTIVE *objective;
    FUNCTION_MARKER(0x80094F20, "GAME.OVL");
    chapter = string_to_integer(arguments[command_idx + 1]);
    mission = string_to_integer(arguments[command_idx + 2]);
    success = string_to_integer(arguments[command_idx + 3]);
    XASSERT(mission_state.objective_count > 0);
    objective = &mission_state.objectives[mission_state.objective_count - 1];
    objective->chapter = chapter;
    objective->mission = mission;
    objective->success = success;
    if (success == 0)
    {
        campaign_progress.on_failure.chapter = (uint16)chapter;
        campaign_progress.on_failure.mission = (uint16)mission;
    }
    else
    {
        campaign_progress.on_success.chapter = (uint16)chapter;
        campaign_progress.on_success.mission = (uint16)mission;
    }
    mission_state.script_words += 4;
}

void game_config_no_navy_fighters_objective(void)
{
    MISSION_CONDITION *condition;
    XASSERT(mission_state.condition_count < 11);
    condition = &mission_state.conditions[mission_state.condition_count++];
    condition->check = objective_no_active_navy_fighters;
    FUNCTION_MARKER(0x80095CAC, "GAME.OVL");
    mission_state.script_words += 1;
}
