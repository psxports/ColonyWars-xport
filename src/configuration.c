#include "game_functions.h"
#include <string.h>

const char configuration_keyword_storage[90][21] = {
    {118, 115, 104, 105, 112, 0},
    {118, 115, 104, 105, 112, 101, 110, 100, 0},
    {118, 98, 110, 100, 0},
    {118, 120, 121, 122, 0},
    {118, 104, 112, 114, 0},
    {118, 116, 121, 112, 101, 0},
    {118, 110, 97, 109, 101, 0},
    {118, 114, 111, 108, 101, 0},
    {118, 97, 108, 108, 101, 103, 105, 97, 110, 99, 101, 0},
    {118, 115, 112, 101, 101, 100, 0},
    {118, 97, 102, 116, 101, 114, 98, 117, 114, 110, 101, 114, 0},
    {118, 97, 99, 99, 101, 108, 101, 114, 97, 116, 105, 111, 110, 0},
    {118, 116, 117, 114, 110, 95, 114, 97, 116, 101, 0},
    {118, 104, 117, 108, 108, 0},
    {118, 115, 104, 105, 101, 108, 100, 0},
    {118, 115, 101, 110, 115, 111, 114, 0},
    {118, 104, 97, 114, 100, 112, 111, 105, 110, 116, 115, 0},
    {118, 112, 114, 105, 109, 97, 114, 121, 49, 0},
    {118, 112, 114, 105, 109, 97, 114, 121, 50, 0},
    {118, 112, 114, 105, 109, 97, 114, 121, 51, 0},
    {118, 112, 114, 105, 109, 97, 114, 121, 52, 0},
    {118, 112, 114, 105, 109, 97, 114, 121, 53, 0},
    {118, 112, 114, 105, 109, 97, 114, 121, 54, 0},
    {118, 115, 101, 99, 111, 110, 100, 97, 114, 121, 49, 0},
    {118, 115, 101, 99, 111, 110, 100, 97, 114, 121, 50, 0},
    {118, 115, 101, 99, 111, 110, 100, 97, 114, 121, 51, 0},
    {118, 115, 101, 99, 111, 110, 100, 97, 114, 121, 52, 0},
    {118, 115, 101, 99, 111, 110, 100, 97, 114, 121, 53, 0},
    {118, 115, 101, 99, 111, 110, 100, 97, 114, 121, 54, 0},
    {118, 108, 101, 110, 103, 116, 104, 0},
    {118, 119, 101, 97, 112, 111, 110, 115, 95, 103, 114, 105, 100, 115, 0},
    {118, 119, 101, 97, 112, 111, 110, 115, 95, 98, 97, 121, 115, 0},
    {118, 99, 114, 117, 105, 115, 101, 95, 115, 112, 101, 101, 100, 0},
    {118, 100, 114, 105, 118, 101, 95, 115, 112, 101, 101, 100, 0},
    {116, 109, 100, 0},
    {98, 110, 100, 0},
    {115, 99, 97, 108, 101, 0},
    {115, 101, 116, 0},
    {112, 97, 108, 95, 115, 101, 116, 95, 117, 112, 0},
    {112, 97, 108, 95, 115, 101, 116, 95, 117, 112, 50, 0},
    {112, 97, 108, 95, 115, 101, 116, 95, 100, 111, 119, 110, 0},
    {108, 111, 97, 100, 122, 101, 114, 0},
    {101, 110, 100, 0},
    {115, 104, 105, 112, 105, 100, 0},
    {115, 104, 105, 112, 116, 109, 100, 0},
    {99, 108, 97, 115, 115, 0},
    {110, 97, 109, 101, 0},
    {105, 110, 116, 101, 108, 0},
    {115, 104, 105, 101, 108, 100, 0},
    {102, 105, 114, 101, 0},
    {118, 101, 108, 111, 99, 105, 116, 121, 0},
    {115, 101, 110, 115, 111, 114, 0},
    {104, 117, 108, 108, 0},
    {115, 99, 97, 108, 101, 0},
    {115, 104, 105, 112, 115, 105, 122, 101, 0},
    {111, 98, 106, 101, 99, 116, 105, 118, 101, 95, 116, 101, 120, 116, 0},
    {116, 97, 115, 107, 108, 105, 115, 116, 0},
    {116, 97, 115, 107, 0},
    {115, 104, 105, 112, 0},
    {97, 115, 116, 101, 114, 111, 105, 100, 0},
    {119, 97, 121, 112, 111, 105, 110, 116, 0},
    {108, 97, 117, 110, 99, 104, 0},
    {115, 104, 105, 112, 110, 97, 109, 101, 0},
    {110, 101, 119, 110, 97, 109, 101, 0},
    {112, 108, 97, 110, 101, 116, 0},
    {98, 111, 117, 110, 100, 97, 114, 121, 0},
    {97, 115, 116, 101, 114, 111, 105, 100, 95, 98, 101, 108, 116, 0},
    {109, 105, 110, 101, 95, 102, 105, 101, 108, 100, 0},
    {105, 110, 105, 116, 95, 108, 115, 116, 0},
    {99, 111, 109, 109, 97, 110, 100, 0},
    {68, 69, 83, 84, 82, 79, 89, 95, 83, 72, 73, 80, 0},
    {84, 73, 77, 69, 95, 71, 82, 69, 65, 84, 69, 82, 95, 84, 72, 65, 78, 0},
    {78, 65, 86, 89, 95, 68, 69, 70, 69, 65, 84, 69, 68, 0},
    {76, 69, 65, 71, 85, 69, 95, 68, 69, 70, 69, 65, 84, 69, 68, 0},
    {84, 73, 77, 69, 95, 76, 69, 83, 83, 95, 84, 72, 65, 78, 0},
    {83, 72, 73, 80, 95, 70, 73, 78, 73, 83, 72, 69, 68, 0},
    {83, 72, 73, 80, 83, 95, 68, 69, 83, 84, 82, 79, 89, 69, 68, 0},
    {83, 72, 73, 80, 83, 95, 68, 79, 67, 75, 69, 68, 0},
    {72, 79, 79, 80, 95, 77, 73, 83, 83, 73, 79, 78, 0},
    {80, 76, 65, 89, 69, 82, 95, 84, 72, 82, 85, 95, 74, 85, 77, 80, 71, 65, 84, 69, 0},
    {70, 79, 76, 76, 79, 87, 95, 68, 82, 79, 78, 69, 0},
    {83, 72, 73, 80, 95, 68, 73, 83, 65, 66, 76, 69, 68, 0},
    {80, 76, 65, 78, 69, 84, 95, 68, 69, 83, 84, 82, 79, 89, 69, 68, 0},
    {79, 66, 74, 69, 67, 84, 73, 86, 69, 0},
    {69, 78, 68, 73, 78, 71, 0},
    {104, 111, 111, 112, 0},
    {77, 69, 83, 83, 65, 71, 69, 0},
    {84, 79, 75, 69, 78, 0},
    {115, 104, 105, 112, 95, 98, 111, 117, 110, 100, 97, 114, 121, 0},
    {78, 79, 95, 78, 65, 86, 89, 95, 70, 73, 71, 72, 84, 69, 82, 83, 0},
};

const char *const front_view_keywords[35] = {
    configuration_keyword_storage[0],
    configuration_keyword_storage[1],
    configuration_keyword_storage[2],
    configuration_keyword_storage[3],
    configuration_keyword_storage[4],
    configuration_keyword_storage[5],
    configuration_keyword_storage[6],
    configuration_keyword_storage[7],
    configuration_keyword_storage[8],
    configuration_keyword_storage[9],
    configuration_keyword_storage[10],
    configuration_keyword_storage[11],
    configuration_keyword_storage[12],
    configuration_keyword_storage[13],
    configuration_keyword_storage[14],
    configuration_keyword_storage[15],
    configuration_keyword_storage[16],
    configuration_keyword_storage[17],
    configuration_keyword_storage[18],
    configuration_keyword_storage[19],
    configuration_keyword_storage[20],
    configuration_keyword_storage[21],
    configuration_keyword_storage[22],
    configuration_keyword_storage[23],
    configuration_keyword_storage[24],
    configuration_keyword_storage[25],
    configuration_keyword_storage[26],
    configuration_keyword_storage[27],
    configuration_keyword_storage[28],
    configuration_keyword_storage[29],
    configuration_keyword_storage[30],
    configuration_keyword_storage[31],
    configuration_keyword_storage[32],
    configuration_keyword_storage[33],
    0
};

const char *const game_config_keywords[10] = {
    configuration_keyword_storage[34],
    configuration_keyword_storage[35],
    configuration_keyword_storage[36],
    configuration_keyword_storage[37],
    configuration_keyword_storage[38],
    configuration_keyword_storage[39],
    configuration_keyword_storage[40],
    configuration_keyword_storage[41],
    configuration_keyword_storage[42],
    0
};

const char *const game_level_keywords[48] = {
    configuration_keyword_storage[43],
    configuration_keyword_storage[44],
    configuration_keyword_storage[45],
    configuration_keyword_storage[46],
    configuration_keyword_storage[47],
    configuration_keyword_storage[48],
    configuration_keyword_storage[49],
    configuration_keyword_storage[50],
    configuration_keyword_storage[51],
    configuration_keyword_storage[52],
    configuration_keyword_storage[53],
    configuration_keyword_storage[54],
    configuration_keyword_storage[55],
    configuration_keyword_storage[56],
    configuration_keyword_storage[57],
    configuration_keyword_storage[58],
    configuration_keyword_storage[59],
    configuration_keyword_storage[60],
    configuration_keyword_storage[61],
    configuration_keyword_storage[62],
    configuration_keyword_storage[63],
    configuration_keyword_storage[64],
    configuration_keyword_storage[65],
    configuration_keyword_storage[66],
    configuration_keyword_storage[67],
    configuration_keyword_storage[68],
    configuration_keyword_storage[69],
    configuration_keyword_storage[70],
    configuration_keyword_storage[71],
    configuration_keyword_storage[72],
    configuration_keyword_storage[73],
    configuration_keyword_storage[74],
    configuration_keyword_storage[75],
    configuration_keyword_storage[76],
    configuration_keyword_storage[77],
    configuration_keyword_storage[78],
    configuration_keyword_storage[79],
    configuration_keyword_storage[80],
    configuration_keyword_storage[81],
    configuration_keyword_storage[82],
    configuration_keyword_storage[83],
    configuration_keyword_storage[84],
    configuration_keyword_storage[85],
    configuration_keyword_storage[86],
    configuration_keyword_storage[87],
    configuration_keyword_storage[88],
    configuration_keyword_storage[89],
    0
};

sint32 string_table_find(const char *text, const char *const *table)
{
    uint32 index = 0;
    const char *candidate;
    uint32 length;
    FUNCTION_MARKER(0x80030578, "SLUS_005.43");
    if (!*table)
        return -1;
    for (;;)
    {
        candidate = *table;
        length = 0;
        while ((uint8)candidate[length])
            ++length;
        if (!strcmp(text, candidate))
            return (sint32)index;
        ++table;
        candidate = *table;
        ++index;
        if (!candidate)
            return -1;
    }
}

const FRONT_VIEW_COMMAND front_view_commands[34] = {
    {front_view_begin_ship, 0, 0},
    {front_view_end_ship, 0, 0},
    {0, front_view_set_bundle, 0},
    {0, front_view_set_position, 0},
    {0, front_view_set_rotation, 0},
    {0, 0, front_view_set_type},
    {0, 0, front_view_set_name},
    {0, 0, front_view_set_role},
    {0, 0, front_view_set_allegiance},
    {0, 0, front_view_set_cruise_speed},
    {0, 0, front_view_set_drive_speed},
    {0, 0, front_view_set_acceleration},
    {0, 0, front_view_set_turn_rate},
    {0, 0, front_view_set_hull},
    {0, 0, front_view_set_shield},
    {0, 0, front_view_set_sensor},
    {0, 0, front_view_set_hardpoints},
    {0, 0, front_view_set_primary_1},
    {0, 0, front_view_set_primary_2},
    {0, 0, front_view_set_primary_3},
    {0, 0, front_view_set_primary_4},
    {0, 0, front_view_set_primary_5},
    {0, 0, front_view_set_primary_6},
    {0, 0, front_view_set_secondary_1},
    {0, 0, front_view_set_secondary_2},
    {0, 0, front_view_set_secondary_3},
    {0, 0, front_view_set_secondary_4},
    {0, 0, front_view_set_secondary_5},
    {0, 0, front_view_set_secondary_6},
    {0, 0, front_view_set_length},
    {0, 0, front_view_set_weapons_grids},
    {0, 0, front_view_set_weapons_bays},
    {0, 0, front_view_set_cruise_speed},
    {0, 0, front_view_set_drive_speed},
};

const GAME_CONFIG_COMMAND game_config_command_storage[10] = {
    {0, 0, 0},
    {0, game_config_load_tmd, 0},
    {0, game_config_load_bundle, 0},
    {0, game_config_scale_models, 0},
    {0, game_config_set_variable, 0},
    {0, game_config_set_pal_variable, 0},
    {0, game_config_raise_pal_variable, 0},
    {0, game_config_lower_pal_variable, 0},
    {0, 0, game_config_set_condition},
    {game_stop_config_parse, 0, 0},
};

const GAME_CONFIG_COMMAND *const game_config_commands = game_config_command_storage + 1;

const GAME_LEVEL_COMMAND game_level_command_storage[49] = {
    {0, 0},
    {0, game_config_select_ship},
    {0, game_config_set_ship_model},
    {0, game_config_set_ship_type},
    {0, game_config_set_unique_ship_name},
    {0, game_config_set_ship_intelligence},
    {0, game_config_set_ship_shield},
    {game_config_fire, 0},
    {0, game_config_set_ship_velocity},
    {0, game_config_set_ship_sensor},
    {0, game_config_set_ship_hull},
    {0, game_config_set_ship_scale},
    {0, game_config_set_ship_size},
    {game_config_objective_text, 0},
    {0, game_config_select_task_list},
    {0, game_config_append_task_id},
    {0, game_config_create_ship},
    {0, game_config_create_asteroid_controller},
    {0, game_config_add_waypoint},
    {0, game_config_set_player_launch},
    {0, game_config_bind_ship_name},
    {0, game_config_add_ship_name},
    {0, game_config_create_planet},
    {0, game_config_set_scene_boundary},
    {0, game_config_create_asteroid_belt},
    {0, game_config_create_mine_field},
    {game_config_begin_task_commands, 0},
    {0, game_config_append_task_command},
    {0, game_config_destroy_ship_objective},
    {0, game_config_time_greater_objective},
    {game_config_navy_defeated_objective, 0},
    {game_config_league_defeated_objective, 0},
    {0, game_config_time_less_objective},
    {0, game_config_ship_finished_objective},
    {0, game_config_ships_destroyed_objective},
    {0, game_config_ships_docked_objective},
    {0, game_config_set_hoop_path},
    {game_config_add_jumpgate_objective, 0},
    {game_config_add_drone_objective, 0},
    {0, game_config_ship_disabled_objective},
    {game_config_planet_destroyed_objective, 0},
    {0, game_config_add_objective},
    {0, game_config_set_mission_ending},
    {0, game_config_create_training_hoop},
    {0, game_config_add_message},
    {0, game_config_set_token_mode},
    {0, game_config_create_ship_boundary},
    {game_config_no_navy_fighters_objective, 0},
    {game_exit_level_script, 0},
};

const GAME_LEVEL_COMMAND *const game_level_commands = game_level_command_storage + 1;
uint32 game_level_token_mode;

PLAYER_DEFAULTS player_defaults;
MISSION_LIMITS mission_limits;
COMBAT_SETTINGS combat_settings;
DAMAGE_PROFILE damage_profiles[DAMAGE_SOURCE_COUNT];

enum
{
    CRAFT_VAMPIRE,
    CRAFT_ANGEL,
    CRAFT_CHIMERA,
    CRAFT_DEMON,
    CRAFT_HYDRA,
    CRAFT_ECLIPSE,
    CRAFT_COUNT
};

static CRAFT_HANDLING craft_handling[CRAFT_COUNT];

MODEL_INDICES model_indices;
uint32 god_mode;
/* shared by MODEL_START and gameplay calculations across calls */
uint32 gameplay_scratch;
static uint32 parse_as_numbers;
/* the numeric setter accepts this field, no gameplay reader is known */
static uint32 write_only_config_setting;

void game_reset_configuration(void)
{
    static const COMBAT_SETTINGS defaults = {
        {4, 5, 16, 45, 130},
        {4, 5, 16, 60, 18},
        2200,
        {
            {5, 204, 2000, 2, 150},
            {1, 203, 1350, 2, 150},
            {2, 200, 600, 2, 90},
            {2, 213, 2000, 4, 87},
            {2, 201, 600, 2, 75},
            {5, 220, 900, 4, 75},
            {5, 220, 2000, 2, 75},
            {5, 221, 900, 4, 75},
            {2, 214, 600, 2, 90},
            {4, 222, 900, 4, 75},
            {4, 202, 900, 4, 150}
        },
        400, 100,
        {0, 0}, {0, 0}, {0, 0}
    };
    memset(craft_handling, 0, sizeof(craft_handling));
    combat_settings = defaults;
    memset(damage_profiles, 0, sizeof(damage_profiles));
    damage_profiles[DAMAGE_LASER].sensor = 10;
    damage_profiles[DAMAGE_ANTI_SHIELD_LASER].sensor = 10;
    damage_profiles[DAMAGE_PLASMA].sensor = 10;
    damage_profiles[DAMAGE_SCATTER].sensor = 10;
    damage_profiles[DAMAGE_EMP].sensor = 10;
    damage_profiles[DAMAGE_BEAM].sensor = 10;
    damage_profiles[DAMAGE_BEAM_SC].sensor = 10;
    damage_profiles[DAMAGE_TRACKER_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_MOTION_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_MOLE_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_STUN_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_PLASMA_TORPEDO].sensor = 10;
    damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].sensor = 10;
    damage_profiles[DAMAGE_LIGHT_MINE].sensor = 10;
    damage_profiles[DAMAGE_TURRET_BOLT].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_LASER].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_PLASMA].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_SCATTER].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_EMP].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_BEAM].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].sensor = 10;
    damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].sensor = 10;
    memset(&model_indices, 0, sizeof(model_indices));
    god_mode = 0;
    parse_as_numbers = 0;
    write_only_config_setting = 1;
    gameplay_scratch = 0;
}

const CRAFT_HANDLING *game_craft_handling(uint32 player_type)
{
    static const uint8 profiles[] = {
        CRAFT_ANGEL, CRAFT_VAMPIRE, CRAFT_CHIMERA, CRAFT_DEMON, CRAFT_HYDRA,
        CRAFT_ECLIPSE, CRAFT_DEMON, CRAFT_DEMON, CRAFT_DEMON, CRAFT_DEMON
    };
    XASSERT(player_type < sizeof(profiles) / sizeof(profiles[0]));
    return &craft_handling[profiles[player_type]];
}

typedef struct CONFIG_VARIABLE
{
    uint32 address;
    uint32 *field;
} CONFIG_VARIABLE;

/* variable references on the right hand side encode the original 32-bit address */
static const CONFIG_VARIABLE config_variables[] = {
    /* null entry */
    {0x00000000u, NULL},
    /* vampire flight controls */
    {0x8011A0E8u, &craft_handling[CRAFT_VAMPIRE].thrust.step},
    {0x8011A0ECu, &craft_handling[CRAFT_VAMPIRE].thrust.limit},
    {0x8011A0F0u, &craft_handling[CRAFT_VAMPIRE].thrust.decay},
    {0x8011A0F4u, &craft_handling[CRAFT_VAMPIRE].afterburner.step},
    {0x8011A0F8u, &craft_handling[CRAFT_VAMPIRE].afterburner.limit},
    {0x8011A0FCu, &craft_handling[CRAFT_VAMPIRE].afterburner.decay},
    {0x8011A100u, &craft_handling[CRAFT_VAMPIRE].yaw.step},
    {0x8011A104u, &craft_handling[CRAFT_VAMPIRE].yaw.limit},
    {0x8011A108u, &craft_handling[CRAFT_VAMPIRE].yaw.decay},
    {0x8011A10Cu, &craft_handling[CRAFT_VAMPIRE].pitch.step},
    {0x8011A110u, &craft_handling[CRAFT_VAMPIRE].pitch.limit},
    {0x8011A114u, &craft_handling[CRAFT_VAMPIRE].pitch.decay},
    {0x8011A118u, &craft_handling[CRAFT_VAMPIRE].roll.step},
    {0x8011A11Cu, &craft_handling[CRAFT_VAMPIRE].roll.limit},
    {0x8011A120u, &craft_handling[CRAFT_VAMPIRE].roll.decay},
    /* angel flight controls */
    {0x800F81D0u, &craft_handling[CRAFT_ANGEL].thrust.step},
    {0x800F81D4u, &craft_handling[CRAFT_ANGEL].thrust.limit},
    {0x800F81D8u, &craft_handling[CRAFT_ANGEL].thrust.decay},
    {0x800F81DCu, &craft_handling[CRAFT_ANGEL].afterburner.step},
    {0x800F81E0u, &craft_handling[CRAFT_ANGEL].afterburner.limit},
    {0x800F81E4u, &craft_handling[CRAFT_ANGEL].afterburner.decay},
    {0x800F81E8u, &craft_handling[CRAFT_ANGEL].yaw.step},
    {0x800F81ECu, &craft_handling[CRAFT_ANGEL].yaw.limit},
    {0x800F81F0u, &craft_handling[CRAFT_ANGEL].yaw.decay},
    {0x800F81F4u, &craft_handling[CRAFT_ANGEL].pitch.step},
    {0x800F81F8u, &craft_handling[CRAFT_ANGEL].pitch.limit},
    {0x800F81FCu, &craft_handling[CRAFT_ANGEL].pitch.decay},
    {0x800F8200u, &craft_handling[CRAFT_ANGEL].roll.step},
    {0x800F8204u, &craft_handling[CRAFT_ANGEL].roll.limit},
    {0x800F8208u, &craft_handling[CRAFT_ANGEL].roll.decay},
    /* chimera flight controls */
    {0x80118E88u, &craft_handling[CRAFT_CHIMERA].thrust.step},
    {0x80118E8Cu, &craft_handling[CRAFT_CHIMERA].thrust.limit},
    {0x80118E90u, &craft_handling[CRAFT_CHIMERA].thrust.decay},
    {0x80118E94u, &craft_handling[CRAFT_CHIMERA].afterburner.step},
    {0x80118E98u, &craft_handling[CRAFT_CHIMERA].afterburner.limit},
    {0x80118E9Cu, &craft_handling[CRAFT_CHIMERA].afterburner.decay},
    {0x80118EA0u, &craft_handling[CRAFT_CHIMERA].yaw.step},
    {0x80118EA4u, &craft_handling[CRAFT_CHIMERA].yaw.limit},
    {0x80118EA8u, &craft_handling[CRAFT_CHIMERA].yaw.decay},
    {0x80118EACu, &craft_handling[CRAFT_CHIMERA].pitch.step},
    {0x80118EB0u, &craft_handling[CRAFT_CHIMERA].pitch.limit},
    {0x80118EB4u, &craft_handling[CRAFT_CHIMERA].pitch.decay},
    {0x80118EB8u, &craft_handling[CRAFT_CHIMERA].roll.step},
    {0x80118EBCu, &craft_handling[CRAFT_CHIMERA].roll.limit},
    {0x80118EC0u, &craft_handling[CRAFT_CHIMERA].roll.decay},
    /* demon flight controls */
    {0x800FA2F8u, &craft_handling[CRAFT_DEMON].thrust.step},
    {0x800FA2FCu, &craft_handling[CRAFT_DEMON].thrust.limit},
    {0x800FA300u, &craft_handling[CRAFT_DEMON].thrust.decay},
    {0x800FA304u, &craft_handling[CRAFT_DEMON].afterburner.step},
    {0x800FA308u, &craft_handling[CRAFT_DEMON].afterburner.limit},
    {0x800FA30Cu, &craft_handling[CRAFT_DEMON].afterburner.decay},
    {0x800FA310u, &craft_handling[CRAFT_DEMON].yaw.step},
    {0x800FA314u, &craft_handling[CRAFT_DEMON].yaw.limit},
    {0x800FA318u, &craft_handling[CRAFT_DEMON].yaw.decay},
    {0x800FA31Cu, &craft_handling[CRAFT_DEMON].pitch.step},
    {0x800FA320u, &craft_handling[CRAFT_DEMON].pitch.limit},
    {0x800FA324u, &craft_handling[CRAFT_DEMON].pitch.decay},
    {0x800FA328u, &craft_handling[CRAFT_DEMON].roll.step},
    {0x800FA32Cu, &craft_handling[CRAFT_DEMON].roll.limit},
    {0x800FA330u, &craft_handling[CRAFT_DEMON].roll.decay},
    /* hydra flight controls */
    {0x800FB380u, &craft_handling[CRAFT_HYDRA].thrust.step},
    {0x800FB384u, &craft_handling[CRAFT_HYDRA].thrust.limit},
    {0x800FB388u, &craft_handling[CRAFT_HYDRA].thrust.decay},
    {0x800FB38Cu, &craft_handling[CRAFT_HYDRA].afterburner.step},
    {0x800FB390u, &craft_handling[CRAFT_HYDRA].afterburner.limit},
    {0x800FB394u, &craft_handling[CRAFT_HYDRA].afterburner.decay},
    {0x800FB398u, &craft_handling[CRAFT_HYDRA].yaw.step},
    {0x800FB39Cu, &craft_handling[CRAFT_HYDRA].yaw.limit},
    {0x800FB3A0u, &craft_handling[CRAFT_HYDRA].yaw.decay},
    {0x800FB3A4u, &craft_handling[CRAFT_HYDRA].pitch.step},
    {0x800FB3A8u, &craft_handling[CRAFT_HYDRA].pitch.limit},
    {0x800FB3ACu, &craft_handling[CRAFT_HYDRA].pitch.decay},
    {0x800FB3B0u, &craft_handling[CRAFT_HYDRA].roll.step},
    {0x800FB3B4u, &craft_handling[CRAFT_HYDRA].roll.limit},
    {0x800FB3B8u, &craft_handling[CRAFT_HYDRA].roll.decay},
    /* eclipse flight controls */
    {0x80119408u, &craft_handling[CRAFT_ECLIPSE].thrust.step},
    {0x8011940Cu, &craft_handling[CRAFT_ECLIPSE].thrust.limit},
    {0x80119410u, &craft_handling[CRAFT_ECLIPSE].thrust.decay},
    {0x80119414u, &craft_handling[CRAFT_ECLIPSE].afterburner.step},
    {0x80119418u, &craft_handling[CRAFT_ECLIPSE].afterburner.limit},
    {0x8011941Cu, &craft_handling[CRAFT_ECLIPSE].afterburner.decay},
    {0x80119420u, &craft_handling[CRAFT_ECLIPSE].yaw.step},
    {0x80119424u, &craft_handling[CRAFT_ECLIPSE].yaw.limit},
    {0x80119428u, &craft_handling[CRAFT_ECLIPSE].yaw.decay},
    {0x8011942Cu, &craft_handling[CRAFT_ECLIPSE].pitch.step},
    {0x80119430u, &craft_handling[CRAFT_ECLIPSE].pitch.limit},
    {0x80119434u, &craft_handling[CRAFT_ECLIPSE].pitch.decay},
    {0x80119438u, &craft_handling[CRAFT_ECLIPSE].roll.step},
    {0x8011943Cu, &craft_handling[CRAFT_ECLIPSE].roll.limit},
    {0x80119440u, &craft_handling[CRAFT_ECLIPSE].roll.decay},
    /* laser timing */
    {0x800ECDC0u, &combat_settings.laser.single_speed},
    {0x800ECDC4u, &combat_settings.laser.repeat},
    {0x800ECDC8u, &combat_settings.laser.overheat_repeat},
    {0x800ECDCCu, &combat_settings.laser.heat_up},
    {0x800ECDD0u, &combat_settings.laser.cool_down},
    {0x800ECDD4u, &combat_settings.anti_shield_laser.single_speed},
    {0x800ECDD8u, &combat_settings.anti_shield_laser.repeat},
    {0x800ECDDCu, &combat_settings.anti_shield_laser.overheat_repeat},
    {0x800ECDE0u, &combat_settings.anti_shield_laser.heat_up},
    {0x800ECDE4u, &combat_settings.anti_shield_laser.cool_down},
    /* damage profiles */
    {0x800EEB30u, &damage_profiles[DAMAGE_LASER].hull},
    {0x800EEB34u, &damage_profiles[DAMAGE_LASER].shield},
    {0x800EEB2Cu, &damage_profiles[DAMAGE_LASER].sensor},
    {0x800EEB38u, &damage_profiles[DAMAGE_LASER].flags},
    {0x800EEB50u, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].hull},
    {0x800EEB54u, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].shield},
    {0x800EEB4Cu, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].sensor},
    {0x800EEB58u, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].flags},
    {0x800EEB40u, &damage_profiles[DAMAGE_PLASMA].hull},
    {0x800EEB44u, &damage_profiles[DAMAGE_PLASMA].shield},
    {0x800EEB3Cu, &damage_profiles[DAMAGE_PLASMA].sensor},
    {0x800EEB48u, &damage_profiles[DAMAGE_PLASMA].flags},
    {0x800EEB60u, &damage_profiles[DAMAGE_SCATTER].hull},
    {0x800EEB64u, &damage_profiles[DAMAGE_SCATTER].shield},
    {0x800EEB5Cu, &damage_profiles[DAMAGE_SCATTER].sensor},
    {0x800EEB68u, &damage_profiles[DAMAGE_SCATTER].flags},
    {0x800EEB70u, &damage_profiles[DAMAGE_EMP].hull},
    {0x800EEB74u, &damage_profiles[DAMAGE_EMP].shield},
    {0x800EEB6Cu, &damage_profiles[DAMAGE_EMP].sensor},
    {0x800EEB78u, &damage_profiles[DAMAGE_EMP].flags},
    {0x800EEB80u, &damage_profiles[DAMAGE_BEAM].hull},
    {0x800EEB84u, &damage_profiles[DAMAGE_BEAM].shield},
    {0x800EEB7Cu, &damage_profiles[DAMAGE_BEAM].sensor},
    {0x800EEB88u, &damage_profiles[DAMAGE_BEAM].flags},
    {0x800EEB90u, &damage_profiles[DAMAGE_BEAM_SC].hull},
    {0x800EEB94u, &damage_profiles[DAMAGE_BEAM_SC].shield},
    {0x800EEB8Cu, &damage_profiles[DAMAGE_BEAM_SC].sensor},
    {0x800EEB98u, &damage_profiles[DAMAGE_BEAM_SC].flags},
    {0x800EEBA0u, &damage_profiles[DAMAGE_TRACKER_MISSILE].hull},
    {0x800EEBA4u, &damage_profiles[DAMAGE_TRACKER_MISSILE].shield},
    {0x800EEB9Cu, &damage_profiles[DAMAGE_TRACKER_MISSILE].sensor},
    {0x800EEBA8u, &damage_profiles[DAMAGE_TRACKER_MISSILE].flags},
    {0x800EEBB0u, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].hull},
    {0x800EEBB4u, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].shield},
    {0x800EEBACu, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].sensor},
    {0x800EEBB8u, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].flags},
    {0x800EEBC0u, &damage_profiles[DAMAGE_MOTION_MISSILE].hull},
    {0x800EEBC4u, &damage_profiles[DAMAGE_MOTION_MISSILE].shield},
    {0x800EEBBCu, &damage_profiles[DAMAGE_MOTION_MISSILE].sensor},
    {0x800EEBC8u, &damage_profiles[DAMAGE_MOTION_MISSILE].flags},
    {0x800EEBD0u, &damage_profiles[DAMAGE_MOLE_MISSILE].hull},
    {0x800EEBD4u, &damage_profiles[DAMAGE_MOLE_MISSILE].shield},
    {0x800EEBCCu, &damage_profiles[DAMAGE_MOLE_MISSILE].sensor},
    {0x800EEBD8u, &damage_profiles[DAMAGE_MOLE_MISSILE].flags},
    {0x800EEBE0u, &damage_profiles[DAMAGE_STUN_MISSILE].hull},
    {0x800EEBE4u, &damage_profiles[DAMAGE_STUN_MISSILE].shield},
    {0x800EEBDCu, &damage_profiles[DAMAGE_STUN_MISSILE].sensor},
    {0x800EEBE8u, &damage_profiles[DAMAGE_STUN_MISSILE].flags},
    {0x800EEBF0u, &damage_profiles[DAMAGE_PLASMA_TORPEDO].hull},
    {0x800EEBF4u, &damage_profiles[DAMAGE_PLASMA_TORPEDO].shield},
    {0x800EEBECu, &damage_profiles[DAMAGE_PLASMA_TORPEDO].sensor},
    {0x800EEBF8u, &damage_profiles[DAMAGE_PLASMA_TORPEDO].flags},
    {0x800EEC00u, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].hull},
    {0x800EEC04u, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].shield},
    {0x800EEBFCu, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].sensor},
    {0x800EEC08u, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].flags},
    {0x800EEC30u, &damage_profiles[DAMAGE_BURST_BOLT].hull},
    {0x800EEC34u, &damage_profiles[DAMAGE_BURST_BOLT].shield},
    {0x800EEC2Cu, &damage_profiles[DAMAGE_BURST_BOLT].sensor},
    {0x800EEC38u, &damage_profiles[DAMAGE_BURST_BOLT].flags},
    {0x800EEC10u, &damage_profiles[DAMAGE_LIGHT_MINE].hull},
    {0x800EEC14u, &damage_profiles[DAMAGE_LIGHT_MINE].shield},
    {0x800EEC0Cu, &damage_profiles[DAMAGE_LIGHT_MINE].sensor},
    {0x800EEC18u, &damage_profiles[DAMAGE_LIGHT_MINE].flags},
    {0x800EEC40u, &damage_profiles[DAMAGE_MINE].hull},
    {0x800EEC44u, &damage_profiles[DAMAGE_MINE].shield},
    {0x800EEC3Cu, &damage_profiles[DAMAGE_MINE].sensor},
    {0x800EEC48u, &damage_profiles[DAMAGE_MINE].flags},
    {0x800EEC20u, &damage_profiles[DAMAGE_TURRET_BOLT].hull},
    {0x800EEC24u, &damage_profiles[DAMAGE_TURRET_BOLT].shield},
    {0x800EEC1Cu, &damage_profiles[DAMAGE_TURRET_BOLT].sensor},
    {0x800EEC28u, &damage_profiles[DAMAGE_TURRET_BOLT].flags},
    {0x800EEC50u, &damage_profiles[DAMAGE_BIG_SHIP].hull},
    {0x800EEC54u, &damage_profiles[DAMAGE_BIG_SHIP].shield},
    {0x800EEC4Cu, &damage_profiles[DAMAGE_BIG_SHIP].sensor},
    {0x800EEC58u, &damage_profiles[DAMAGE_BIG_SHIP].flags},
    {0x800EEC60u, &damage_profiles[DAMAGE_SMALL_SHIP].hull},
    {0x800EEC64u, &damage_profiles[DAMAGE_SMALL_SHIP].shield},
    {0x800EEC5Cu, &damage_profiles[DAMAGE_SMALL_SHIP].sensor},
    {0x800EEC68u, &damage_profiles[DAMAGE_SMALL_SHIP].flags},
    {0x800EEC70u, &damage_profiles[DAMAGE_PLANET_FIRE].hull},
    {0x800EEC74u, &damage_profiles[DAMAGE_PLANET_FIRE].shield},
    {0x00000000u, NULL},
    {0x800EEC78u, &damage_profiles[DAMAGE_PLANET_FIRE].flags},
    {0x800EEC80u, &damage_profiles[DAMAGE_POD].hull},
    {0x800EEC84u, &damage_profiles[DAMAGE_POD].shield},
    {0x800EEC7Cu, &damage_profiles[DAMAGE_POD].sensor},
    {0x800EEC88u, &damage_profiles[DAMAGE_POD].flags},
    {0x800EEC90u, &damage_profiles[DAMAGE_ASTEROID].hull},
    {0x800EEC94u, &damage_profiles[DAMAGE_ASTEROID].shield},
    {0x800EEC8Cu, &damage_profiles[DAMAGE_ASTEROID].sensor},
    {0x800EEC98u, &damage_profiles[DAMAGE_ASTEROID].flags},
    {0x800EECA0u, &damage_profiles[DAMAGE_PLAYER_LASER].hull},
    {0x800EECA4u, &damage_profiles[DAMAGE_PLAYER_LASER].shield},
    {0x800EEC9Cu, &damage_profiles[DAMAGE_PLAYER_LASER].sensor},
    {0x800EECA8u, &damage_profiles[DAMAGE_PLAYER_LASER].flags},
    {0x800EECC0u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].hull},
    {0x800EECC4u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].shield},
    {0x800EECBCu, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].sensor},
    {0x800EECC8u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].flags},
    {0x800EECB0u, &damage_profiles[DAMAGE_PLAYER_PLASMA].hull},
    {0x800EECB4u, &damage_profiles[DAMAGE_PLAYER_PLASMA].shield},
    {0x800EECACu, &damage_profiles[DAMAGE_PLAYER_PLASMA].sensor},
    {0x800EECB8u, &damage_profiles[DAMAGE_PLAYER_PLASMA].flags},
    {0x800EECD0u, &damage_profiles[DAMAGE_PLAYER_SCATTER].hull},
    {0x800EECD4u, &damage_profiles[DAMAGE_PLAYER_SCATTER].shield},
    {0x800EECCCu, &damage_profiles[DAMAGE_PLAYER_SCATTER].sensor},
    {0x800EECD8u, &damage_profiles[DAMAGE_PLAYER_SCATTER].flags},
    {0x800EECE0u, &damage_profiles[DAMAGE_PLAYER_EMP].hull},
    {0x800EECE4u, &damage_profiles[DAMAGE_PLAYER_EMP].shield},
    {0x800EECDCu, &damage_profiles[DAMAGE_PLAYER_EMP].sensor},
    {0x800EECE8u, &damage_profiles[DAMAGE_PLAYER_EMP].flags},
    {0x800EECF0u, &damage_profiles[DAMAGE_PLAYER_BEAM].hull},
    {0x800EECF4u, &damage_profiles[DAMAGE_PLAYER_BEAM].shield},
    {0x800EECECu, &damage_profiles[DAMAGE_PLAYER_BEAM].sensor},
    {0x800EECF8u, &damage_profiles[DAMAGE_PLAYER_BEAM].flags},
    {0x800EED10u, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].hull},
    {0x800EED14u, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].shield},
    {0x800EED0Cu, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].sensor},
    {0x800EED18u, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].flags},
    {0x800EED20u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].hull},
    {0x800EED24u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].shield},
    {0x800EED1Cu, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].sensor},
    {0x800EED28u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].flags},
    {0x800EED30u, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].hull},
    {0x800EED34u, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].shield},
    {0x800EED2Cu, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].sensor},
    {0x800EED38u, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].flags},
    {0x800EED40u, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].hull},
    {0x800EED44u, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].shield},
    {0x800EED3Cu, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].sensor},
    {0x800EED48u, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].flags},
    {0x800EED50u, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].hull},
    {0x800EED54u, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].shield},
    {0x800EED4Cu, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].sensor},
    {0x800EED58u, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].flags},
    {0x800EED60u, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].hull},
    {0x800EED64u, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].shield},
    {0x800EED5Cu, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].sensor},
    {0x800EED68u, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].flags},
    {0x800EED70u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].hull},
    {0x800EED74u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].shield},
    {0x800EED6Cu, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].sensor},
    {0x800EED78u, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].flags},
    {0x800EEDA0u, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].hull},
    {0x800EEDA4u, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].shield},
    {0x800EED9Cu, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].sensor},
    {0x800EEDA8u, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].flags},
    {0x800EED80u, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].hull},
    {0x800EED84u, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].shield},
    {0x800EED7Cu, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].sensor},
    {0x800EED88u, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].flags},
    {0x800EEDB0u, &damage_profiles[DAMAGE_PLAYER_MINE].hull},
    {0x800EEDB4u, &damage_profiles[DAMAGE_PLAYER_MINE].shield},
    {0x800EEDACu, &damage_profiles[DAMAGE_PLAYER_MINE].sensor},
    {0x800EEDB8u, &damage_profiles[DAMAGE_PLAYER_MINE].flags},
    {0x800EED90u, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].hull},
    {0x800EED94u, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].shield},
    {0x800EED8Cu, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].sensor},
    {0x800EED98u, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].flags},
    /* projectile settings */
    {0x800EDCB8u, &write_only_config_setting},
    {0x800EF148u, &combat_settings.shots.hull.speed},
    {0x800EF170u, &combat_settings.shots.anti_shield.speed},
    {0x800EF184u, &combat_settings.shots.player_hull.speed},
    {0x800EF1ACu, &combat_settings.shots.player_anti_shield.speed},
    {0x800ECDE8u, &combat_settings.missile_speed},
    {0x800EF108u, &combat_settings.turret_laser_speed},
    /* player and collision settings */
    {0x800118ECu, &player_defaults.shield},
    {0x800118F0u, &player_defaults.hull},
    {0x800EDCECu, &combat_settings.planet_hit_points},
    {0x800EDCBCu, &combat_settings.bullet.boxling},
    {0x800EDCC0u, &combat_settings.bullet.boxoid},
    {0x800EDCCCu, &combat_settings.player.boxling},
    {0x800EDCD0u, &combat_settings.player.boxoid},
    {0x800EDCDCu, &combat_settings.object.boxling},
    {0x800EDCE0u, &combat_settings.object.boxoid},
    /* mission limits */
    {0x800595D0u, &mission_limits.fleet_warning},
    {0x800595D4u, &mission_limits.fighter_warning},
    {0x800595D8u, &mission_limits.fleet_attack},
    {0x800595DCu, &mission_limits.fighter_attack},
    {0x80010238u, &mission_limits.asteroid_fragments},
    {0x8001023Cu, &mission_limits.bullet_accuracy},
    {0x80010240u, &mission_limits.fragment_limit},
};

typedef struct NAMED_VARIABLE
{
    const char *name;
    CONFIG_VARIABLE variable;
} NAMED_VARIABLE;

static const NAMED_VARIABLE named_variables[] = {
    {"GODMODE", {0x800EDD20u, &god_mode}},
    {"PARSE_AS_NUMS", {0x800EDD24u, &parse_as_numbers}},
    {"MODEL_START", {0x8011F130u, &gameplay_scratch}},
    {"NTORNADO", {0x800EDD28u, &model_indices.ntornado}},
    {"NTHUNDER", {0x800EDD2Cu, &model_indices.nthunder}},
    {"NSTORM", {0x800EDD30u, &model_indices.nstorm}},
    {"NAVAL", {0x800EDD34u, &model_indices.naval}},
    {"NBLIZZ", {0x800EDD38u, &model_indices.nblizz}},
    {"NSPECTRA", {0x800EDD3Cu, &model_indices.nspectra}},
    {"NTYPHOON", {0x800EDD40u, &model_indices.ntyphoon}},
    {"NAPC", {0x800EDD44u, &model_indices.napc}},
    {"NCARGO", {0x800EDD48u, &model_indices.ncargo}},
    {"NCIVI", {0x800EDD4Cu, &model_indices.ncivi}},
    {"NCOMMS", {0x800EDD50u, &model_indices.ncomms}},
    {"NCOMMAND", {0x800EDD54u, &model_indices.ncommand}},
    {"NCRUISER", {0x800EDD58u, &model_indices.ncruiser}},
    {"NDESTROY", {0x800EDD5Cu, &model_indices.ndestroy}},
    {"NDREAD", {0x800EDD60u, &model_indices.ndread}},
    {"NESCAPE", {0x800EDD64u, &model_indices.nescape}},
    {"NFRIGATE", {0x800EDD68u, &model_indices.nfrigate}},
    {"NMEDI", {0x800EDD6Cu, &model_indices.nmedi}},
    {"NTITAN", {0x800EDD70u, &model_indices.ntitan}},
    {"NTITANS", {0x800EDD74u, &model_indices.ntitans}},
    {"NCANNON", {0x800EDD78u, &model_indices.ncannon}},
    {"NCARRIER", {0x800EDD7Cu, &model_indices.ncarrier}},
    {"NARMS", {0x800EDD80u, &model_indices.narms}},
    {"NARMSS", {0x800EDD84u, &model_indices.narmss}},
    {"NBATTLEE", {0x800EDD88u, &model_indices.nbattlee}},
    {"NBATTLEH", {0x800EDD8Cu, &model_indices.nbattleh}},
    {"NSTATION", {0x800EDD90u, &model_indices.nstation}},
    {"NPORT", {0x800EDD94u, &model_indices.nport}},
    {"NSTARPRT", {0x800EDD98u, &model_indices.nstarprt}},
    {"NMINING", {0x800EDD9Cu, &model_indices.nmining}},
    {"NTANKER", {0x800EDDA0u, &model_indices.ntanker}},
    {"LVAMPIRE", {0x800EDDA4u, &model_indices.lvampire}},
    {"LANGEL", {0x800EDDA8u, &model_indices.langel}},
    {"LCHIMERA", {0x800EDDACu, &model_indices.lchimera}},
    {"LHYDRA", {0x800EDDB0u, &model_indices.lhydra}},
    {"LDEMON", {0x800EDDB4u, &model_indices.ldemon}},
    {"LECLIPSE", {0x800EDDB8u, &model_indices.leclipse}},
    {"LFRONT", {0x800EDDBCu, &model_indices.lfront}},
    {"LAPC", {0x800EDDC0u, &model_indices.lapc}},
    {"LCARGO", {0x800EDDC4u, &model_indices.lcargo}},
    {"LCIVI", {0x800EDDC8u, &model_indices.lcivi}},
    {"LCOMMAND", {0x800EDDCCu, &model_indices.lcommand}},
    {"LCOMMS", {0x800EDDD0u, &model_indices.lcomms}},
    {"LCRUISER", {0x800EDDD4u, &model_indices.lcruiser}},
    {"LDESTROY", {0x800EDDD8u, &model_indices.ldestroy}},
    {"LDREAD", {0x800EDDDCu, &model_indices.ldread}},
    {"LESCAPE", {0x800EDDE0u, &model_indices.lescape}},
    {"LFRIGATE", {0x800EDDE4u, &model_indices.lfrigate}},
    {"LMEDI", {0x800EDDE8u, &model_indices.lmedi}},
    {"LCANNON", {0x800EDDECu, &model_indices.lcannon}},
    {"LTANKER", {0x800EDDF0u, &model_indices.ltanker}},
    {"LBATTLE", {0x800EDDF4u, &model_indices.lbattle}},
    {"LSTATION", {0x800EDDF8u, &model_indices.lstation}},
    {"LPORT", {0x800EDDFCu, &model_indices.lport}},
    {"LSTARPRT", {0x800EDE00u, &model_indices.lstarprt}},
    {"FVAMPIRE", {0x800EDE04u, &model_indices.fvampire}},
    {"FANGEL", {0x800EDE08u, &model_indices.fangel}},
    {"FCHIMERA", {0x800EDE0Cu, &model_indices.fchimera}},
    {"FHYDRA", {0x800EDE10u, &model_indices.fhydra}},
    {"FDEMON", {0x800EDE14u, &model_indices.fdemon}},
    {"FECLIPSE", {0x800EDE18u, &model_indices.feclipse}},
    {"TFRONT", {0x800EDE1Cu, &model_indices.tfront}},
    {"FCIVI", {0x800EDE20u, &model_indices.fcivi}},
    {"FFRIGATE", {0x800EDE24u, &model_indices.ffrigate}},
    {"FCRUISER", {0x800EDE28u, &model_indices.fcruiser}},
    {"FCOMMAND", {0x800EDE2Cu, &model_indices.fcommand}},
    {"FDESTROY", {0x800EDE30u, &model_indices.fdestroy}},
    {"FDREAD", {0x800EDE34u, &model_indices.fdread}},
    {"FSTARPRT", {0x800EDE38u, &model_indices.fstarprt}},
    {"FCANNON", {0x800EDE3Cu, &model_indices.fcannon}},
    {"ECO", {0x800EDE68u, &model_indices.eco}},
    {"SIREN", {0x800EDE6Cu, &model_indices.siren}},
    {"MINE", {0x800EDE70u, &model_indices.mine}},
    {"GUDHUDA", {0x800EDE74u, &model_indices.gudhuda}},
    {"GUDHUDB", {0x800EDE78u, &model_indices.gudhudb}},
    {"GUDHUDC", {0x800EDE7Cu, &model_indices.gudhudc}},
    {"GUDHUDD", {0x800EDE80u, &model_indices.gudhudd}},
    {"GUDHUDE", {0x800EDE84u, &model_indices.gudhude}},
    {"GUDHUDF", {0x800EDE88u, &model_indices.gudhudf}},
    {"GUDHUDG", {0x800EDE8Cu, &model_indices.gudhudg}},
    {"GUDHUDH", {0x800EDE90u, &model_indices.gudhudh}},
    {"W_1_HD", {0x800EDE94u, &model_indices.w_1_hd}},
    {"W_2_HD", {0x800EDE98u, &model_indices.w_2_hd}},
    {"W_3_HD", {0x800EDE9Cu, &model_indices.w_3_hd}},
    {"W_4_HD", {0x800EDEA0u, &model_indices.w_4_hd}},
    {"W_5_HD", {0x800EDEA4u, &model_indices.w_5_hd}},
    {"W_6_HD", {0x800EDEA8u, &model_indices.w_6_hd}},
    {"W_8_HD", {0x800EDEACu, &model_indices.w_8_hd}},
    {"W_9_HD", {0x800EDEB0u, &model_indices.w_9_hd}},
    {"W_10_HD", {0x800EDEB4u, &model_indices.w_10_hd}},
    {"W_11_HD", {0x800EDEB8u, &model_indices.w_11_hd}},
    {"W_12_HD", {0x800EDEBCu, &model_indices.w_12_hd}},
    {"W_13_HD", {0x800EDEC0u, &model_indices.w_13_hd}},
    {"W_14_HD", {0x800EDEC4u, &model_indices.w_14_hd}},
    {"W_15_HD", {0x800EDEC8u, &model_indices.w_15_hd}},
    {"W_16_HD", {0x800EDECCu, &model_indices.w_16_hd}},
    {"JUPITER", {0x800EDED0u, &model_indices.jupiter}},
    {"MARS", {0x800EDED4u, &model_indices.mars}},
    {"SATURN", {0x800EDED8u, &model_indices.saturn}},
    {"VENUS", {0x800EDEDCu, &model_indices.venus}},
    {"IRIS", {0x800EDEE0u, &model_indices.iris}},
    {"EARTH", {0x800EDEE4u, &model_indices.earth}},
    {"ROCKY", {0x800EDEE8u, &model_indices.rocky}},
    {"BIGAST", {0x800EDEECu, &model_indices.bigast}},
    {"ROCK", {0x800EDEF0u, &model_indices.rock}},
    {"GAS", {0x800EDEF4u, &model_indices.gas}},
    {"BROWN", {0x800EDEF8u, &model_indices.brown}},
    {"DUST", {0x800EDEFCu, &model_indices.dust}},
    {"GRAY", {0x800EDF00u, &model_indices.gray}},
    {"SPIRAL", {0x800EDF04u, &model_indices.spiral}},
    {"MOON", {0x800EDF0Cu, &model_indices.moon}},
    {"SAND", {0x800EDF10u, &model_indices.sand}},
    {"SEXY", {0x800EDF14u, &model_indices.sexy}},
    {"SCARRED", {0x800EDF18u, &model_indices.scarred}},
    {"ORANGE", {0x800EDF1Cu, &model_indices.orange}},
    {"GREEN2", {0x800EDF20u, &model_indices.green2}},
    {"RIVER", {0x800EDF24u, &model_indices.river}},
    {"DENSEVEG", {0x800EDF28u, &model_indices.denseveg}},
    {"PHOSPHER", {0x800EDF2Cu, &model_indices.phospher}},
    {"LITMOON", {0x800EDF30u, &model_indices.litmoon}},
    {"BENNAY", {0x800EDF34u, &model_indices.bennay}},
    {"STRIPE", {0x800EDF38u, &model_indices.stripe}},
    {"EMOON", {0x800EDF3Cu, &model_indices.emoon}},
    {"BLUETUBE", {0x800EDF40u, &model_indices.bluetube}},
    {"GREEN", {0x800EDF44u, &model_indices.green}},
    {"MARS2", {0x800EDF48u, &model_indices.mars2}},
    {"MOUNTAIN", {0x800EDF4Cu, &model_indices.mountain}},
    {"MARSM", {0x800EDF50u, &model_indices.marsm}},
    {"EARTHM", {0x800EDF54u, &model_indices.earthm}},
    {"JUPITERM", {0x800EDF58u, &model_indices.jupiterm}},
    {"SATURNM", {0x800EDF5Cu, &model_indices.saturnm}},
    {"VENUSM", {0x800EDF60u, &model_indices.venusm}},
    {"IRISM", {0x800EDF64u, &model_indices.irism}},
    {"ROCKYM", {0x800EDF68u, &model_indices.rockym}},
    {"GASM", {0x800EDF6Cu, &model_indices.gasm}},
    {"ROCKM", {0x800EDF70u, &model_indices.rockm}},
    {"BROWNM", {0x800EDF74u, &model_indices.brownm}},
    {"DUSTM", {0x800EDF78u, &model_indices.dustm}},
    {"GRAYM", {0x800EDF7Cu, &model_indices.graym}},
    {"SPIRALM", {0x800EDF80u, &model_indices.spiralm}},
    {"SPLASHM", {0x800EDF84u, &model_indices.splashm}},
    {"MOONM", {0x800EDF88u, &model_indices.moonm}},
    {"SANDM", {0x800EDF8Cu, &model_indices.sandm}},
    {"SEXYM", {0x800EDF90u, &model_indices.sexym}},
    {"SCARREDM", {0x800EDF94u, &model_indices.scarredm}},
    {"ORANGEM", {0x800EDF98u, &model_indices.orangem}},
    {"GREEN2M", {0x800EDF9Cu, &model_indices.green2m}},
    {"RIVERM", {0x800EDFA0u, &model_indices.riverm}},
    {"DENSEM", {0x800EDFA4u, &model_indices.densem}},
    {"PHOSM", {0x800EDFA8u, &model_indices.phosm}},
    {"LITMOONM", {0x800EDFACu, &model_indices.litmoonm}},
    {"BENNAYM", {0x800EDFB0u, &model_indices.bennaym}},
    {"STRIPEM", {0x800EDFB4u, &model_indices.stripem}},
    {"EMOONM", {0x800EDFB8u, &model_indices.emoonm}},
    {"BLUEM", {0x800EDFBCu, &model_indices.bluem}},
    {"GREENM", {0x800EDFC0u, &model_indices.greenm}},
    {"MARS2M", {0x800EDFC4u, &model_indices.mars2m}},
    {"MOUNTM", {0x800EDFC8u, &model_indices.mountm}},
    {"ASTERA", {0x800EDFCCu, &model_indices.astera}},
    {"ASTERB", {0x800EDFD0u, &model_indices.asterb}},
    {"TRING", {0x800EDE40u, &model_indices.tring}},
    {"EDRONEA", {0x800EDE50u, &model_indices.edronea}},
    {"EDRONEB", {0x800EDE54u, &model_indices.edroneb}},
    {"ELDRONEA", {0x800EDE58u, &model_indices.eldronea}},
    {"PDRONEA", {0x800EDE5Cu, &model_indices.pdronea}},
    {"PDRONEB", {0x800EDE60u, &model_indices.pdroneb}},
    {"PDRONEC", {0x800EDE64u, &model_indices.pdronec}},
};

static const NAMED_VARIABLE *first_model;

void game_initialize_model_name_cursor(void)
{
    const NAMED_VARIABLE *entry = &named_variables[2];
    FUNCTION_MARKER(0x80097AB4, "GAME.OVL");
    XASSERT(strcmp(entry->name, "MODEL_START") == 0);
    first_model = entry + 1;
}

void game_clear_model_indices(void)
{
    const NAMED_VARIABLE *entry;
    for (entry = first_model; entry < named_variables + sizeof(named_variables) / sizeof(named_variables[0]); ++entry)
    {
        *entry->variable.field = 0;
    }
}

static CONFIG_VARIABLE find_named_variable(const char *text)
{
    CONFIG_VARIABLE missing = {0, NULL};
    uint32 index;
    for (index = 0; index < sizeof(named_variables) / sizeof(named_variables[0]); ++index)
    {
        if (strcmp(named_variables[index].name, text) == 0)
            return named_variables[index].variable;
    }
    return missing;
}

uint32 game_find_model_name_native(const char *name)
{
    CONFIG_VARIABLE variable;
    char text[64];
    char *extension;
    strcpy(text, name);
    extension = strchr(text, '.');
    if (extension != NULL)
        *extension = '\0';
    game_uppercase_text(text);
    variable = find_named_variable(text);
    if (variable.field)
        return *variable.field;
    diagnostic_report(666u, 0x8007591Cu, 0x8007592Cu);
    return 0u;
}

void game_bind_model_name_native(const char *name, uint32 first)
{
    CONFIG_VARIABLE variable;
    char text[128];
    char *extension;
    strcpy(text, name);
    extension = strchr(text, '.');
    if (extension != NULL)
        *extension = '\0';
    game_uppercase_text(text);
    variable = find_named_variable(text);
    if (variable.field)
    {
        *variable.field = first;
        return;
    }
    diagnostic_report(666u, 0x80075930u, 0x8007592Cu);
}

static CONFIG_VARIABLE game_resolve_config_variable(uint32 name)
{
    CONFIG_VARIABLE variable = {0, NULL};
    char text[128];
    char *extension;
    uint32 length, index;
    FUNCTION_MARKER(0x80097740, "GAME.OVL");
    if (parse_as_numbers != 0u)
    {
        ++name;
        length = 0u;
        while (r_u8(name + length) != 0u)
        {
            ++length;
        }
        index = (uint32)string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
        if (index >= sizeof(config_variables) / sizeof(config_variables[0]))
        {
            diagnostic_report(0u, 0x8007593Cu, 0x8007592Cu);
            return variable;
        }
        return config_variables[index];
    }
    length = 0u;
    while (r_u8(name + length) != 0u)
    {
        ++length;
    }
    strcpy(text, (const char *)psx_addr(name, (size_t)length + 1u));
    extension = strchr(text, '.');
    if (extension != NULL)
        *extension = '\0';
    game_uppercase_text(text);
    return find_named_variable(text);
}

void game_config_set_variable(const uint32 *arguments, uint32 first)
{
    CONFIG_VARIABLE destination;
    uint32 name, value, length, character;
    FUNCTION_MARKER(0x80097234, "GAME.OVL");
    destination = game_resolve_config_variable(arguments[first + 1u]);
    if (destination.field == NULL)
        return;
    name = arguments[first + 2u];
    character = r_u8(name);
    if (character - 48u < 10u)
    {
        length = 0u;
        while (r_u8(name + length) != 0u)
        {
            ++length;
        }
        value = (uint32)string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
    }
    else
    {
        value = game_resolve_config_variable(name).address;
    }
    *destination.field = value;
}

void game_config_set_pal_variable(const uint32 *arguments, uint32 first)
{
    CONFIG_VARIABLE destination;
    uint32 name, value, length, character;
    FUNCTION_MARKER(0x800972B8, "GAME.OVL");
    destination = game_resolve_config_variable(arguments[first + 1u]);
    if (destination.field == NULL)
        return;
    name = arguments[first + 2u];
    character = r_u8(name);
    if (character - 48u < 10u)
    {
        length = 0u;
        while (r_u8(name + length) != 0u)
        {
            ++length;
        }
        value = (uint32)string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
    }
    else
    {
        value = game_resolve_config_variable(name).address;
    }
    *destination.field = value;
}

void game_config_raise_pal_variable(const uint32 *arguments, uint32 first)
{
    CONFIG_VARIABLE destination;
    uint32 name, value, length, character;
    FUNCTION_MARKER(0x8009733C, "GAME.OVL");
    destination = game_resolve_config_variable(arguments[first + 1u]);
    if (destination.field == NULL)
        return;
    name = arguments[first + 2u];
    character = r_u8(name);
    if (character - 48u < 10u)
    {
        length = 0u;
        while (r_u8(name + length) != 0u)
        {
            ++length;
        }
        value = (uint32)string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
    }
    else
    {
        value = game_resolve_config_variable(name).address;
    }
    if (video_standard != 0u)
        value = (uint32)((sint32)(value * 36u) / 25);
    *destination.field = value;
}

void game_config_lower_pal_variable(const uint32 *arguments, uint32 first)
{
    CONFIG_VARIABLE destination;
    uint32 name, value, length, character;
    FUNCTION_MARKER(0x800973FC, "GAME.OVL");
    destination = game_resolve_config_variable(arguments[first + 1u]);
    if (destination.field == NULL)
        return;
    name = arguments[first + 2u];
    character = r_u8(name);
    if (character - 48u < 10u)
    {
        length = 0u;
        while (r_u8(name + length) != 0u)
        {
            ++length;
        }
        value = (uint32)string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
    }
    else
    {
        value = game_resolve_config_variable(name).address;
    }
    if (video_standard != 0u)
        value = (uint32)((sint32)(value * 50u) / 60);
    *destination.field = value;
}

typedef struct SHIP_START
{
    const uint32 *model;
    void (*start)(uint32 object);
    uint32 (*start_with_result)(uint32 object);
} SHIP_START;

static const uint32 jumpgate = MODEL_JUMPGATE;
static const uint32 warpgate = MODEL_WARPGATE;
static const uint32 terminal_model = 0xFFFFFFFFu;

static const SHIP_START ship_starts[] = {
    {&model_indices.ntornado, game_initialize_object_variant_4768, NULL},
    {&model_indices.nthunder, game_initialize_object_variant_4690, NULL},
    {&model_indices.nstorm, game_initialize_object_variant_4844, NULL},
    {&model_indices.naval, game_initialize_object_variant_4498, NULL},
    {&model_indices.nblizz, game_initialize_object_variant_4568, NULL},
    {&model_indices.nspectra, game_initialize_object_variant_493c, NULL},
    {&model_indices.ntyphoon, game_initialize_object_variant_4a5c, NULL},
    {&model_indices.napc, game_initialize_object_variant_5c3c, NULL},
    {&model_indices.ncargo, game_initialize_object_variant_5dd8, NULL},
    {&model_indices.ncivi, game_initialize_object_variant_5f8c, NULL},
    {&model_indices.ncomms, game_initialize_object_variant_6130, NULL},
    {&model_indices.ncommand, game_initialize_object_variant_6274, NULL},
    {&model_indices.ncruiser, game_initialize_object_variant_6450, NULL},
    {&model_indices.ndestroy, game_initialize_object_variant_662c, NULL},
    {&model_indices.ndread, game_initialize_object_variant_682c, NULL},
    {&model_indices.nfrigate, game_initialize_object_variant_6a50, NULL},
    {&model_indices.nmedi, game_initialize_object_variant_6c2c, NULL},
    {&model_indices.ntitan, game_initialize_object_variant_6dc4, NULL},
    {&model_indices.ntitans, game_initialize_object_variant_6fc4, NULL},
    {&model_indices.ncarrier, game_initialize_object_variant_71ec, NULL},
    {&model_indices.ncannon, game_initialize_object_variant_e1e44, NULL},
    {&model_indices.narms, game_initialize_object_variant_73c8, NULL},
    {&model_indices.narmss, game_initialize_object_variant_7554, NULL},
    {&model_indices.nbattlee, game_initialize_object_variant_76e0, NULL},
    {&model_indices.nbattleh, game_initialize_object_variant_786c, NULL},
    {&model_indices.nstation, game_initialize_object_variant_79f8, NULL},
    {&model_indices.nport, game_initialize_object_variant_7b84, NULL},
    {&model_indices.nstarprt, game_initialize_object_variant_7d10, NULL},
    {&model_indices.nmining, game_initialize_object_variant_7e9c, NULL},
    {&model_indices.ntanker, game_initialize_object_variant_5a90, NULL},
    {&model_indices.lvampire, game_initialize_object_variant_4b58, NULL},
    {&model_indices.langel, game_initialize_object_variant_4c48, NULL},
    {&model_indices.lchimera, game_initialize_object_variant_4d5c, NULL},
    {&model_indices.lhydra, game_initialize_object_variant_4e74, NULL},
    {&model_indices.ldemon, game_initialize_object_variant_4f64, NULL},
    {&model_indices.leclipse, game_initialize_object_variant_5054, NULL},
    {&model_indices.lapc, game_initialize_object_variant_8210, NULL},
    {&model_indices.lcargo, game_initialize_object_variant_8410, NULL},
    {&model_indices.lcivi, game_initialize_object_variant_85c4, NULL},
    {&model_indices.lcommand, game_initialize_object_variant_8768, NULL},
    {&model_indices.lcomms, game_initialize_object_variant_8944, NULL},
    {&model_indices.lcruiser, game_initialize_object_variant_8c50, NULL},
    {&model_indices.ldestroy, game_initialize_object_variant_8e2c, NULL},
    {&model_indices.ldread, game_initialize_object_variant_9030, NULL},
    {&model_indices.lfrigate, game_initialize_object_variant_923c, NULL},
    {&model_indices.lmedi, game_initialize_object_variant_9418, NULL},
    {&model_indices.lcannon, game_initialize_object_variant_e1e44, NULL},
    {&model_indices.ltanker, game_initialize_object_variant_95b4, NULL},
    {&model_indices.lbattle, game_initialize_object_variant_9760, NULL},
    {&model_indices.lstation, game_initialize_object_variant_98ec, NULL},
    {&model_indices.lport, game_initialize_object_variant_9a78, NULL},
    {&model_indices.lstarprt, game_initialize_object_variant_9c04, NULL},
    {&model_indices.fvampire, game_initialize_object_variant_4b58, NULL},
    {&model_indices.fangel, game_initialize_object_variant_4c48, NULL},
    {&model_indices.fchimera, game_initialize_object_variant_4d5c, NULL},
    {&model_indices.fhydra, game_initialize_object_variant_4e74, NULL},
    {&model_indices.fdemon, game_initialize_object_variant_4f64, NULL},
    {&model_indices.feclipse, game_initialize_object_variant_5054, NULL},
    {&model_indices.fcivi, game_initialize_object_variant_85c4, NULL},
    {&model_indices.fcruiser, game_initialize_object_variant_8c50, NULL},
    {&model_indices.ffrigate, game_initialize_object_variant_923c, NULL},
    {&model_indices.fdestroy, game_initialize_object_variant_8e2c, NULL},
    {&model_indices.fcommand, game_initialize_object_variant_8768, NULL},
    {&model_indices.fdestroy, game_initialize_object_variant_8e2c, NULL},
    {&model_indices.fdread, game_initialize_object_variant_9030, NULL},
    {&model_indices.fstarprt, game_initialize_object_variant_9c04, NULL},
    {&model_indices.fcannon, game_initialize_object_variant_e1e44, NULL},
    {&model_indices.siren, game_initialize_object_variant_e1fdc, NULL},
    {&model_indices.eco, NULL, game_initialize_large_effect_object},
    {&model_indices.bigast, game_initialize_asteroid_fragment, NULL},
    {&model_indices.lescape, NULL, game_initialize_object_variant_5144},
    {&model_indices.nescape, NULL, game_initialize_object_variant_5144},
    {&jumpgate, game_initialize_object_profile_29a, NULL},
    {&warpgate, game_begin_mesh_effect_sequence, NULL},
    {&model_indices.edronea, game_initialize_object_variant_51d4, NULL},
    {&model_indices.edroneb, game_initialize_object_variant_52a8, NULL},
    {&model_indices.eldronea, game_initialize_object_variant_538c, NULL},
    {&terminal_model, NULL, NULL},
};

void game_start_ship(uint32 ship, uint32 object)
{
    sint32 model;
    const SHIP_START *entry;
    FUNCTION_MARKER(0x80094058, "GAME.OVL");
    model = r_s16(0x800536B8 + ship * 60);
    gameplay_scratch = 0;
    while (gameplay_scratch < sizeof(ship_starts) / sizeof(ship_starts[0]))
    {
        entry = &ship_starts[gameplay_scratch];
        if ((sint32)*entry->model == model)
        {
            if (entry->start)
                entry->start(object);
            else if (entry->start_with_result)
                entry->start_with_result(object);
            else
                object_noop_second();
            return;
        }
        if (*entry->model == 0xFFFFFFFFu)
            diagnostic_report(ship, 0x80075040, 0x80074F80);
        ++gameplay_scratch;
    }
}
