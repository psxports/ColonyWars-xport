#include <string.h>
#include <stdlib.h>

#include "game_functions.h"

typedef struct GAME_CONFIG_COMMAND
{
    void (*no_arguments)(void);
    void (*arguments_only)(const char *const *arguments, uint32 command_idx);
    sint32 (*arguments_result)(const char *const *arguments, uint32 command_idx);
} GAME_CONFIG_COMMAND;

static void cfg_set_variable(const char *const *arguments, uint32 command_idx);
static void cfg_set_pal_variable(const char *const *arguments, uint32 command_idx);
static void cfg_raise_pal_variable(const char *const *arguments, uint32 command_idx);
static void cfg_lower_pal_variable(const char *const *arguments, uint32 command_idx);
static void front_view_begin_ship(void);
static void front_view_end_ship(void);
static void front_view_set_bundle(const char *const *arguments, uint32 command_idx);
static void front_view_set_pos(const char *const *arguments, uint32 command_idx);
static void front_view_set_rot(const char *const *arguments, uint32 command_idx);
static void front_view_set_len(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_type(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_name(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_role(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_allegiance(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_cruise_speed(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_drive_speed(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_acceleration(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_turn_rate(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_hull(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_shield(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_sensor(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_hardpoints(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_weapons_grids(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_weapons_bays(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_primary0(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_primary1(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_primary2(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_primary3(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_primary4(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_primary5(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_secondary0(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_secondary1(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_secondary2(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_secondary3(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_secondary4(const char *const *arguments, uint32 command_idx, sint32 arg_count);
static void front_view_set_secondary5(const char *const *arguments, uint32 command_idx, sint32 arg_count);

static uint32 game_uppercase_text(char *text);
static sint32 cfg_set_condition(const char *const *arguments, uint32 command_idx);
static void cfg_load_tmd(const char *const *arguments, uint32 command_idx);
static void cfg_load_bundle(const char *const *arguments, uint32 command_idx);
static void cfg_stop_parse(void);
static void cfg_scale_models(const char *const *arguments, uint32 command_idx);
static void cfg_select_ship(const char *const *arguments, uint32 command_idx);
static void cfg_set_ship_model(const char *const *arguments, uint32 command_idx);
static void cfg_set_ship_type(const char *const *arguments, uint32 command_idx);

static const char cfg_keyword_storage[90][21] = {
    "vship", "vshipend", "vbnd",   "vxyz", "vhpr",  "vtype",    "vname",          "vrole",    "vallegiance", "vspeed", "vafterburner", "vacceleration", "vturn_rate", "vhull",    "vshield", "vsensor", "vhardpoints", "vprimary1",     "vprimary2",  "vprimary3", "vprimary4", "vprimary5",    "vprimary6",         "vsecondary1",   "vsecondary2",     "vsecondary3",    "vsecondary4",   "vsecondary5",     "vsecondary6",  "vlength",      "vweapons_grids",       "vweapons_bays", "vcruise_speed", "vdrive_speed",     "tmd",       "bnd",    "scale", "set",     "pal_set_up", "pal_set_up2",   "pal_set_down",     "loadzer", "end", "shipid", "shiptmd", "class", "name", "intel", "shield",
    "fire",  "velocity", "sensor", "hull", "scale", "shipsize", "objective_text", "tasklist", "task",        "ship",   "asteroid",     "waypoint",      "launch",     "shipname", "newname", "planet",  "boundary",    "asteroid_belt", "mine_field", "init_lst",  "command",   "DESTROY_SHIP", "TIME_GREATER_THAN", "NAVY_DEFEATED", "LEAGUE_DEFEATED", "TIME_LESS_THAN", "SHIP_FINISHED", "SHIPS_DESTROYED", "SHIPS_DOCKED", "HOOP_MISSION", "PLAYER_THRU_JUMPGATE", "FOLLOW_DRONE",  "SHIP_DISABLED", "PLANET_DESTROYED", "OBJECTIVE", "ENDING", "hoop",  "MESSAGE", "TOKEN",      "ship_boundary", "NO_NAVY_FIGHTERS",
};

const char *const front_view_keywords[35] = {cfg_keyword_storage[0], cfg_keyword_storage[1], cfg_keyword_storage[2], cfg_keyword_storage[3], cfg_keyword_storage[4], cfg_keyword_storage[5], cfg_keyword_storage[6], cfg_keyword_storage[7], cfg_keyword_storage[8], cfg_keyword_storage[9], cfg_keyword_storage[10], cfg_keyword_storage[11], cfg_keyword_storage[12], cfg_keyword_storage[13], cfg_keyword_storage[14], cfg_keyword_storage[15], cfg_keyword_storage[16], cfg_keyword_storage[17], cfg_keyword_storage[18], cfg_keyword_storage[19], cfg_keyword_storage[20], cfg_keyword_storage[21], cfg_keyword_storage[22], cfg_keyword_storage[23], cfg_keyword_storage[24], cfg_keyword_storage[25], cfg_keyword_storage[26], cfg_keyword_storage[27], cfg_keyword_storage[28], cfg_keyword_storage[29], cfg_keyword_storage[30], cfg_keyword_storage[31], cfg_keyword_storage[32], cfg_keyword_storage[33], 0};

static const char *const cfg_keywords[10] = {cfg_keyword_storage[34], cfg_keyword_storage[35], cfg_keyword_storage[36], cfg_keyword_storage[37], cfg_keyword_storage[38], cfg_keyword_storage[39], cfg_keyword_storage[40], cfg_keyword_storage[41], cfg_keyword_storage[42], 0};

const char *const game_level_keywords[48] = {cfg_keyword_storage[43], cfg_keyword_storage[44], cfg_keyword_storage[45], cfg_keyword_storage[46], cfg_keyword_storage[47], cfg_keyword_storage[48], cfg_keyword_storage[49], cfg_keyword_storage[50], cfg_keyword_storage[51], cfg_keyword_storage[52], cfg_keyword_storage[53], cfg_keyword_storage[54], cfg_keyword_storage[55], cfg_keyword_storage[56], cfg_keyword_storage[57], cfg_keyword_storage[58], cfg_keyword_storage[59], cfg_keyword_storage[60], cfg_keyword_storage[61], cfg_keyword_storage[62], cfg_keyword_storage[63], cfg_keyword_storage[64], cfg_keyword_storage[65], cfg_keyword_storage[66],
                                             cfg_keyword_storage[67], cfg_keyword_storage[68], cfg_keyword_storage[69], cfg_keyword_storage[70], cfg_keyword_storage[71], cfg_keyword_storage[72], cfg_keyword_storage[73], cfg_keyword_storage[74], cfg_keyword_storage[75], cfg_keyword_storage[76], cfg_keyword_storage[77], cfg_keyword_storage[78], cfg_keyword_storage[79], cfg_keyword_storage[80], cfg_keyword_storage[81], cfg_keyword_storage[82], cfg_keyword_storage[83], cfg_keyword_storage[84], cfg_keyword_storage[85], cfg_keyword_storage[86], cfg_keyword_storage[87], cfg_keyword_storage[88], cfg_keyword_storage[89], 0};

sint32 string_table_find(const char *text, const char *const *table)
{
    uint32 keyword_idx = 0;
    const char *candidate;
    uint32 keyword_len;
    FUNCTION_MARKER(0x80030578, "SLUS_005.43");
    if (!*table)
        return -1;
    for (;;)
    {
        candidate = *table;
        keyword_len = 0;
        while ((uint8)candidate[keyword_len])
        {
            ++keyword_len;
        }
        if (!strcmp(text, candidate))
            return (sint32)keyword_idx;
        ++table;
        candidate = *table;
        ++keyword_idx;
        if (!candidate)
            return -1;
    }
}

const FRONT_VIEW_COMMAND front_view_commands[34] = {
    {front_view_begin_ship, 0,                     0                           },
    {front_view_end_ship,   0,                     0                           },
    {0,                     front_view_set_bundle, 0                           },
    {0,                     front_view_set_pos,    0                           },
    {0,                     front_view_set_rot,    0                           },
    {0,                     0,                     front_view_set_type         },
    {0,                     0,                     front_view_set_name         },
    {0,                     0,                     front_view_set_role         },
    {0,                     0,                     front_view_set_allegiance   },
    {0,                     0,                     front_view_set_cruise_speed },
    {0,                     0,                     front_view_set_drive_speed  },
    {0,                     0,                     front_view_set_acceleration },
    {0,                     0,                     front_view_set_turn_rate    },
    {0,                     0,                     front_view_set_hull         },
    {0,                     0,                     front_view_set_shield       },
    {0,                     0,                     front_view_set_sensor       },
    {0,                     0,                     front_view_set_hardpoints   },
    {0,                     0,                     front_view_set_primary0     },
    {0,                     0,                     front_view_set_primary1     },
    {0,                     0,                     front_view_set_primary2     },
    {0,                     0,                     front_view_set_primary3     },
    {0,                     0,                     front_view_set_primary4     },
    {0,                     0,                     front_view_set_primary5     },
    {0,                     0,                     front_view_set_secondary0   },
    {0,                     0,                     front_view_set_secondary1   },
    {0,                     0,                     front_view_set_secondary2   },
    {0,                     0,                     front_view_set_secondary3   },
    {0,                     0,                     front_view_set_secondary4   },
    {0,                     0,                     front_view_set_secondary5   },
    {0,                     0,                     front_view_set_len          },
    {0,                     0,                     front_view_set_weapons_grids},
    {0,                     0,                     front_view_set_weapons_bays },
    {0,                     0,                     front_view_set_cruise_speed },
    {0,                     0,                     front_view_set_drive_speed  },
};

static const GAME_CONFIG_COMMAND cfg_command_storage[10] = {
    {0,              0,                      0                },
    {0,              cfg_load_tmd,           0                },
    {0,              cfg_load_bundle,        0                },
    {0,              cfg_scale_models,       0                },
    {0,              cfg_set_variable,       0                },
    {0,              cfg_set_pal_variable,   0                },
    {0,              cfg_raise_pal_variable, 0                },
    {0,              cfg_lower_pal_variable, 0                },
    {0,              0,                      cfg_set_condition},
    {cfg_stop_parse, 0,                      0                },
};

static const GAME_CONFIG_COMMAND *const cfg_commands = cfg_command_storage + 1;

static const GAME_LEVEL_COMMAND game_level_command_storage[49] = {
    {0,                                      0                                    },
    {0,                                      cfg_select_ship                      },
    {0,                                      cfg_set_ship_model                   },
    {0,                                      cfg_set_ship_type                    },
    {0,                                      game_config_set_unique_ship_name     },
    {0,                                      game_config_set_ship_intelligence    },
    {0,                                      game_config_set_ship_shield          },
    {game_config_fire,                       0                                    },
    {0,                                      game_config_set_ship_vel             },
    {0,                                      game_config_set_ship_sensor          },
    {0,                                      game_config_set_ship_hull            },
    {0,                                      game_config_set_ship_scale           },
    {0,                                      game_config_set_ship_size            },
    {game_config_objective_text,             0                                    },
    {0,                                      cfg_select_task_list                 },
    {0,                                      cfg_append_task_id                   },
    {0,                                      game_config_create_ship              },
    {0,                                      game_config_create_asteroid_spawner  },
    {0,                                      game_config_add_waypoint             },
    {0,                                      game_config_set_player_launch        },
    {0,                                      game_config_bind_ship_name           },
    {0,                                      game_config_add_ship_name            },
    {0,                                      cfg_create_planet                    },
    {0,                                      game_config_set_scene_boundary       },
    {0,                                      game_config_create_asteroid_belt     },
    {0,                                      game_config_create_mine_field        },
    {cfg_begin_task_commands,                0                                    },
    {0,                                      cfg_append_task_command              },
    {0,                                      game_config_destroy_ship_objective   },
    {0,                                      game_config_time_greater_objective   },
    {game_config_navy_defeated_objective,    0                                    },
    {game_config_league_defeated_objective,  0                                    },
    {0,                                      game_config_time_less_objective      },
    {0,                                      game_config_ship_finished_objective  },
    {0,                                      game_config_ships_destroyed_objective},
    {0,                                      game_config_ships_docked_objective   },
    {0,                                      game_config_set_hoop_path            },
    {game_config_add_jumpgate_objective,     0                                    },
    {game_config_add_drone_objective,        0                                    },
    {0,                                      game_config_ship_disabled_objective  },
    {game_config_planet_destroyed_objective, 0                                    },
    {0,                                      game_config_add_objective            },
    {0,                                      game_config_set_mission_ending       },
    {0,                                      game_config_create_training_hoop     },
    {0,                                      game_config_add_message              },
    {0,                                      game_config_set_token_mode           },
    {0,                                      game_config_create_ship_boundary     },
    {game_config_no_navy_fighters_objective, 0                                    },
    {game_exit_level_script,                 0                                    },
};

const GAME_LEVEL_COMMAND *const game_level_commands = game_level_command_storage + 1;
SCRIPT_SHIP script_ships[SCRIPT_SHIP_COUNT];
sint16 mining_ship;
SHIP_SCRIPT ship_script;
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
static uint32 write_only_cfg_setting;

void cfg_reset(void)
{
    static const COMBAT_SETTINGS defaults = {
        {4, 5, 16, 45, 130},
        {4, 5, 16, 60, 18},
        2200, {{5, 204, 2000, 2, 150}, {1, 203, 1350, 2, 150}, {2, 200, 600, 2, 90}, {2, 213, 2000, 4, 87}, {2, 201, 600, 2, 75}, {5, 220, 900, 4, 75}, {5, 220, 2000, 2, 75}, {5, 221, 900, 4, 75}, {2, 214, 600, 2, 90}, {4, 222, 900, 4, 75}, {4, 202, 900, 4, 150}},
        400, 100, {0, 0},
        {0, 0},
        {0, 0}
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
    write_only_cfg_setting = 1;
    gameplay_scratch = 0;
}

static const sint16 craft_weapon_modes[9][18] = {
    {1, 0,     0, 0, 1, 0, 0, 0,     0, 1, 1, 0, 0, 0, 0, 1, 0, 0},
    {1, 1,     1, 0, 0, 0, 0, 0,     0, 2, 2, 0, 0, 0, 0, 1, 0, 0},
    {0, 0,     0, 0, 0, 1, 1, 1,     0, 2, 2, 1, 0, 0, 0, 1, 0, 0},
    {0, 0,     1, 1, 0, 0, 0, 0,     0, 3, 3, 0, 1, 2, 0, 1, 0, 0},
    {0, 0,     1, 1, 0, 1, 0, 0,     2, 0, 0, 0, 1, 2, 0, 1, 1, 0},
    {0, 1,     0, 0, 0, 0, 0, 1,     0, 2, 2, 0, 1, 2, 0, 1, 1, 0},
    {0, 0,     0, 0, 0, 0, 0, 0,     0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0,     0, 0, 0, 0, 0, 0,     0, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 16000, 0, 0, 0, 0, 0, 16000, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0},
};

const PLAYER_CRAFT player_craft[PLAYER_CRAFT_COUNT] = {
    {"LANGEL",   "GUDHUDC", 0, &craft_handling[CRAFT_ANGEL],   craft_weapon_modes[1], {{127, 128, 500, 2000}, {131, 132, 500, 2000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}                           },
    {"LVAMPIRE", "GUDHUDD", 0, &craft_handling[CRAFT_VAMPIRE], craft_weapon_modes[0], {{77, 74, 357, 1500}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}  },
    {"LCHIMERA", "GUDHUDE", 0, &craft_handling[CRAFT_CHIMERA], craft_weapon_modes[2], {{89, 90, 500, 2000}, {93, 94, 500, 2000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}                               },
    {"LDEMON",   "GUDHUDH", 0, &craft_handling[CRAFT_DEMON],   craft_weapon_modes[4], {{126, 126, 600, 1500}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}},
    {"LHYDRA",   "GUDHUDG", 0, &craft_handling[CRAFT_HYDRA],   craft_weapon_modes[3], {{81, 80, 500, 2000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}  },
    {"LECLIPSE", "GUDHUDF", 0, &craft_handling[CRAFT_ECLIPSE], craft_weapon_modes[5], {{37, 43, 500, 2000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}  },
    {"NTHUNDER", "GUDHUDH", 0, &craft_handling[CRAFT_DEMON],   craft_weapon_modes[4], {{1, 41, 750, 3000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}   },
    {"PDRONEA",  "GUDHUDE", 0, &craft_handling[CRAFT_DEMON],   craft_weapon_modes[6], {{43, 49, 300, 1500}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}  },
    {"PDRONEB",  "GUDHUDD", 0, &craft_handling[CRAFT_DEMON],   craft_weapon_modes[7], {{43, 49, 500, 2000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}  },
    {"PDRONEC",  "GUDHUDC", 0, &craft_handling[CRAFT_DEMON],   craft_weapon_modes[8], {{43, 49, 500, 2000}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}}  },
};

const CRAFT_HANDLING *game_craft_handling(uint32 player_type)
{
    XASSERT(player_type < PLAYER_CRAFT_COUNT);
    return player_craft[player_type].handling;
}

typedef struct CONFIG_VARIABLE
{
    uint32 address;
    uint32 *field;
} CONFIG_VARIABLE;

/* variable references on the right hand side encode the original 32-bit address */
static const CONFIG_VARIABLE cfg_variables[] = {
    /* null entry */
    {0x00000000, NULL                                                      },
    /* vampire flight controls */
    {0x8011A0E8, &craft_handling[CRAFT_VAMPIRE].thrust.step                },
    {0x8011A0EC, &craft_handling[CRAFT_VAMPIRE].thrust.limit               },
    {0x8011A0F0, &craft_handling[CRAFT_VAMPIRE].thrust.decay               },
    {0x8011A0F4, &craft_handling[CRAFT_VAMPIRE].afterburner.step           },
    {0x8011A0F8, &craft_handling[CRAFT_VAMPIRE].afterburner.limit          },
    {0x8011A0FC, &craft_handling[CRAFT_VAMPIRE].afterburner.decay          },
    {0x8011A100, &craft_handling[CRAFT_VAMPIRE].yaw.step                   },
    {0x8011A104, &craft_handling[CRAFT_VAMPIRE].yaw.limit                  },
    {0x8011A108, &craft_handling[CRAFT_VAMPIRE].yaw.decay                  },
    {0x8011A10C, &craft_handling[CRAFT_VAMPIRE].pitch.step                 },
    {0x8011A110, &craft_handling[CRAFT_VAMPIRE].pitch.limit                },
    {0x8011A114, &craft_handling[CRAFT_VAMPIRE].pitch.decay                },
    {0x8011A118, &craft_handling[CRAFT_VAMPIRE].roll.step                  },
    {0x8011A11C, &craft_handling[CRAFT_VAMPIRE].roll.limit                 },
    {0x8011A120, &craft_handling[CRAFT_VAMPIRE].roll.decay                 },
    /* angel flight controls */
    {0x800F81D0, &craft_handling[CRAFT_ANGEL].thrust.step                  },
    {0x800F81D4, &craft_handling[CRAFT_ANGEL].thrust.limit                 },
    {0x800F81D8, &craft_handling[CRAFT_ANGEL].thrust.decay                 },
    {0x800F81DC, &craft_handling[CRAFT_ANGEL].afterburner.step             },
    {0x800F81E0, &craft_handling[CRAFT_ANGEL].afterburner.limit            },
    {0x800F81E4, &craft_handling[CRAFT_ANGEL].afterburner.decay            },
    {0x800F81E8, &craft_handling[CRAFT_ANGEL].yaw.step                     },
    {0x800F81EC, &craft_handling[CRAFT_ANGEL].yaw.limit                    },
    {0x800F81F0, &craft_handling[CRAFT_ANGEL].yaw.decay                    },
    {0x800F81F4, &craft_handling[CRAFT_ANGEL].pitch.step                   },
    {0x800F81F8, &craft_handling[CRAFT_ANGEL].pitch.limit                  },
    {0x800F81FC, &craft_handling[CRAFT_ANGEL].pitch.decay                  },
    {0x800F8200, &craft_handling[CRAFT_ANGEL].roll.step                    },
    {0x800F8204, &craft_handling[CRAFT_ANGEL].roll.limit                   },
    {0x800F8208, &craft_handling[CRAFT_ANGEL].roll.decay                   },
    /* chimera flight controls */
    {0x80118E88, &craft_handling[CRAFT_CHIMERA].thrust.step                },
    {0x80118E8C, &craft_handling[CRAFT_CHIMERA].thrust.limit               },
    {0x80118E90, &craft_handling[CRAFT_CHIMERA].thrust.decay               },
    {0x80118E94, &craft_handling[CRAFT_CHIMERA].afterburner.step           },
    {0x80118E98, &craft_handling[CRAFT_CHIMERA].afterburner.limit          },
    {0x80118E9C, &craft_handling[CRAFT_CHIMERA].afterburner.decay          },
    {0x80118EA0, &craft_handling[CRAFT_CHIMERA].yaw.step                   },
    {0x80118EA4, &craft_handling[CRAFT_CHIMERA].yaw.limit                  },
    {0x80118EA8, &craft_handling[CRAFT_CHIMERA].yaw.decay                  },
    {0x80118EAC, &craft_handling[CRAFT_CHIMERA].pitch.step                 },
    {0x80118EB0, &craft_handling[CRAFT_CHIMERA].pitch.limit                },
    {0x80118EB4, &craft_handling[CRAFT_CHIMERA].pitch.decay                },
    {0x80118EB8, &craft_handling[CRAFT_CHIMERA].roll.step                  },
    {0x80118EBC, &craft_handling[CRAFT_CHIMERA].roll.limit                 },
    {0x80118EC0, &craft_handling[CRAFT_CHIMERA].roll.decay                 },
    /* demon flight controls */
    {0x800FA2F8, &craft_handling[CRAFT_DEMON].thrust.step                  },
    {0x800FA2FC, &craft_handling[CRAFT_DEMON].thrust.limit                 },
    {0x800FA300, &craft_handling[CRAFT_DEMON].thrust.decay                 },
    {0x800FA304, &craft_handling[CRAFT_DEMON].afterburner.step             },
    {0x800FA308, &craft_handling[CRAFT_DEMON].afterburner.limit            },
    {0x800FA30C, &craft_handling[CRAFT_DEMON].afterburner.decay            },
    {0x800FA310, &craft_handling[CRAFT_DEMON].yaw.step                     },
    {0x800FA314, &craft_handling[CRAFT_DEMON].yaw.limit                    },
    {0x800FA318, &craft_handling[CRAFT_DEMON].yaw.decay                    },
    {0x800FA31C, &craft_handling[CRAFT_DEMON].pitch.step                   },
    {0x800FA320, &craft_handling[CRAFT_DEMON].pitch.limit                  },
    {0x800FA324, &craft_handling[CRAFT_DEMON].pitch.decay                  },
    {0x800FA328, &craft_handling[CRAFT_DEMON].roll.step                    },
    {0x800FA32C, &craft_handling[CRAFT_DEMON].roll.limit                   },
    {0x800FA330, &craft_handling[CRAFT_DEMON].roll.decay                   },
    /* hydra flight controls */
    {0x800FB380, &craft_handling[CRAFT_HYDRA].thrust.step                  },
    {0x800FB384, &craft_handling[CRAFT_HYDRA].thrust.limit                 },
    {0x800FB388, &craft_handling[CRAFT_HYDRA].thrust.decay                 },
    {0x800FB38C, &craft_handling[CRAFT_HYDRA].afterburner.step             },
    {0x800FB390, &craft_handling[CRAFT_HYDRA].afterburner.limit            },
    {0x800FB394, &craft_handling[CRAFT_HYDRA].afterburner.decay            },
    {0x800FB398, &craft_handling[CRAFT_HYDRA].yaw.step                     },
    {0x800FB39C, &craft_handling[CRAFT_HYDRA].yaw.limit                    },
    {0x800FB3A0, &craft_handling[CRAFT_HYDRA].yaw.decay                    },
    {0x800FB3A4, &craft_handling[CRAFT_HYDRA].pitch.step                   },
    {0x800FB3A8, &craft_handling[CRAFT_HYDRA].pitch.limit                  },
    {0x800FB3AC, &craft_handling[CRAFT_HYDRA].pitch.decay                  },
    {0x800FB3B0, &craft_handling[CRAFT_HYDRA].roll.step                    },
    {0x800FB3B4, &craft_handling[CRAFT_HYDRA].roll.limit                   },
    {0x800FB3B8, &craft_handling[CRAFT_HYDRA].roll.decay                   },
    /* eclipse flight controls */
    {0x80119408, &craft_handling[CRAFT_ECLIPSE].thrust.step                },
    {0x8011940C, &craft_handling[CRAFT_ECLIPSE].thrust.limit               },
    {0x80119410, &craft_handling[CRAFT_ECLIPSE].thrust.decay               },
    {0x80119414, &craft_handling[CRAFT_ECLIPSE].afterburner.step           },
    {0x80119418, &craft_handling[CRAFT_ECLIPSE].afterburner.limit          },
    {0x8011941C, &craft_handling[CRAFT_ECLIPSE].afterburner.decay          },
    {0x80119420, &craft_handling[CRAFT_ECLIPSE].yaw.step                   },
    {0x80119424, &craft_handling[CRAFT_ECLIPSE].yaw.limit                  },
    {0x80119428, &craft_handling[CRAFT_ECLIPSE].yaw.decay                  },
    {0x8011942C, &craft_handling[CRAFT_ECLIPSE].pitch.step                 },
    {0x80119430, &craft_handling[CRAFT_ECLIPSE].pitch.limit                },
    {0x80119434, &craft_handling[CRAFT_ECLIPSE].pitch.decay                },
    {0x80119438, &craft_handling[CRAFT_ECLIPSE].roll.step                  },
    {0x8011943C, &craft_handling[CRAFT_ECLIPSE].roll.limit                 },
    {0x80119440, &craft_handling[CRAFT_ECLIPSE].roll.decay                 },
    /* laser timing */
    {0x800ECDC0, &combat_settings.laser.single_speed                       },
    {0x800ECDC4, &combat_settings.laser.repeat                             },
    {0x800ECDC8, &combat_settings.laser.overheat_repeat                    },
    {0x800ECDCC, &combat_settings.laser.heat_up                            },
    {0x800ECDD0, &combat_settings.laser.cool_down                          },
    {0x800ECDD4, &combat_settings.anti_shield_laser.single_speed           },
    {0x800ECDD8, &combat_settings.anti_shield_laser.repeat                 },
    {0x800ECDDC, &combat_settings.anti_shield_laser.overheat_repeat        },
    {0x800ECDE0, &combat_settings.anti_shield_laser.heat_up                },
    {0x800ECDE4, &combat_settings.anti_shield_laser.cool_down              },
    /* damage profiles */
    {0x800EEB30, &damage_profiles[DAMAGE_LASER].hull                       },
    {0x800EEB34, &damage_profiles[DAMAGE_LASER].shield                     },
    {0x800EEB2C, &damage_profiles[DAMAGE_LASER].sensor                     },
    {0x800EEB38, &damage_profiles[DAMAGE_LASER].flags                      },
    {0x800EEB50, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].hull           },
    {0x800EEB54, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].shield         },
    {0x800EEB4C, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].sensor         },
    {0x800EEB58, &damage_profiles[DAMAGE_ANTI_SHIELD_LASER].flags          },
    {0x800EEB40, &damage_profiles[DAMAGE_PLASMA].hull                      },
    {0x800EEB44, &damage_profiles[DAMAGE_PLASMA].shield                    },
    {0x800EEB3C, &damage_profiles[DAMAGE_PLASMA].sensor                    },
    {0x800EEB48, &damage_profiles[DAMAGE_PLASMA].flags                     },
    {0x800EEB60, &damage_profiles[DAMAGE_SCATTER].hull                     },
    {0x800EEB64, &damage_profiles[DAMAGE_SCATTER].shield                   },
    {0x800EEB5C, &damage_profiles[DAMAGE_SCATTER].sensor                   },
    {0x800EEB68, &damage_profiles[DAMAGE_SCATTER].flags                    },
    {0x800EEB70, &damage_profiles[DAMAGE_EMP].hull                         },
    {0x800EEB74, &damage_profiles[DAMAGE_EMP].shield                       },
    {0x800EEB6C, &damage_profiles[DAMAGE_EMP].sensor                       },
    {0x800EEB78, &damage_profiles[DAMAGE_EMP].flags                        },
    {0x800EEB80, &damage_profiles[DAMAGE_BEAM].hull                        },
    {0x800EEB84, &damage_profiles[DAMAGE_BEAM].shield                      },
    {0x800EEB7C, &damage_profiles[DAMAGE_BEAM].sensor                      },
    {0x800EEB88, &damage_profiles[DAMAGE_BEAM].flags                       },
    {0x800EEB90, &damage_profiles[DAMAGE_BEAM_SC].hull                     },
    {0x800EEB94, &damage_profiles[DAMAGE_BEAM_SC].shield                   },
    {0x800EEB8C, &damage_profiles[DAMAGE_BEAM_SC].sensor                   },
    {0x800EEB98, &damage_profiles[DAMAGE_BEAM_SC].flags                    },
    {0x800EEBA0, &damage_profiles[DAMAGE_TRACKER_MISSILE].hull             },
    {0x800EEBA4, &damage_profiles[DAMAGE_TRACKER_MISSILE].shield           },
    {0x800EEB9C, &damage_profiles[DAMAGE_TRACKER_MISSILE].sensor           },
    {0x800EEBA8, &damage_profiles[DAMAGE_TRACKER_MISSILE].flags            },
    {0x800EEBB0, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].hull         },
    {0x800EEBB4, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].shield       },
    {0x800EEBAC, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].sensor       },
    {0x800EEBB8, &damage_profiles[DAMAGE_ANTI_SHIELD_MISSILE].flags        },
    {0x800EEBC0, &damage_profiles[DAMAGE_MOTION_MISSILE].hull              },
    {0x800EEBC4, &damage_profiles[DAMAGE_MOTION_MISSILE].shield            },
    {0x800EEBBC, &damage_profiles[DAMAGE_MOTION_MISSILE].sensor            },
    {0x800EEBC8, &damage_profiles[DAMAGE_MOTION_MISSILE].flags             },
    {0x800EEBD0, &damage_profiles[DAMAGE_MOLE_MISSILE].hull                },
    {0x800EEBD4, &damage_profiles[DAMAGE_MOLE_MISSILE].shield              },
    {0x800EEBCC, &damage_profiles[DAMAGE_MOLE_MISSILE].sensor              },
    {0x800EEBD8, &damage_profiles[DAMAGE_MOLE_MISSILE].flags               },
    {0x800EEBE0, &damage_profiles[DAMAGE_STUN_MISSILE].hull                },
    {0x800EEBE4, &damage_profiles[DAMAGE_STUN_MISSILE].shield              },
    {0x800EEBDC, &damage_profiles[DAMAGE_STUN_MISSILE].sensor              },
    {0x800EEBE8, &damage_profiles[DAMAGE_STUN_MISSILE].flags               },
    {0x800EEBF0, &damage_profiles[DAMAGE_PLASMA_TORPEDO].hull              },
    {0x800EEBF4, &damage_profiles[DAMAGE_PLASMA_TORPEDO].shield            },
    {0x800EEBEC, &damage_profiles[DAMAGE_PLASMA_TORPEDO].sensor            },
    {0x800EEBF8, &damage_profiles[DAMAGE_PLASMA_TORPEDO].flags             },
    {0x800EEC00, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].hull         },
    {0x800EEC04, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].shield       },
    {0x800EEBFC, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].sensor       },
    {0x800EEC08, &damage_profiles[DAMAGE_ANTI_SHIELD_TORPEDO].flags        },
    {0x800EEC30, &damage_profiles[DAMAGE_BURST_BOLT].hull                  },
    {0x800EEC34, &damage_profiles[DAMAGE_BURST_BOLT].shield                },
    {0x800EEC2C, &damage_profiles[DAMAGE_BURST_BOLT].sensor                },
    {0x800EEC38, &damage_profiles[DAMAGE_BURST_BOLT].flags                 },
    {0x800EEC10, &damage_profiles[DAMAGE_LIGHT_MINE].hull                  },
    {0x800EEC14, &damage_profiles[DAMAGE_LIGHT_MINE].shield                },
    {0x800EEC0C, &damage_profiles[DAMAGE_LIGHT_MINE].sensor                },
    {0x800EEC18, &damage_profiles[DAMAGE_LIGHT_MINE].flags                 },
    {0x800EEC40, &damage_profiles[DAMAGE_MINE].hull                        },
    {0x800EEC44, &damage_profiles[DAMAGE_MINE].shield                      },
    {0x800EEC3C, &damage_profiles[DAMAGE_MINE].sensor                      },
    {0x800EEC48, &damage_profiles[DAMAGE_MINE].flags                       },
    {0x800EEC20, &damage_profiles[DAMAGE_TURRET_BOLT].hull                 },
    {0x800EEC24, &damage_profiles[DAMAGE_TURRET_BOLT].shield               },
    {0x800EEC1C, &damage_profiles[DAMAGE_TURRET_BOLT].sensor               },
    {0x800EEC28, &damage_profiles[DAMAGE_TURRET_BOLT].flags                },
    {0x800EEC50, &damage_profiles[DAMAGE_BIG_SHIP].hull                    },
    {0x800EEC54, &damage_profiles[DAMAGE_BIG_SHIP].shield                  },
    {0x800EEC4C, &damage_profiles[DAMAGE_BIG_SHIP].sensor                  },
    {0x800EEC58, &damage_profiles[DAMAGE_BIG_SHIP].flags                   },
    {0x800EEC60, &damage_profiles[DAMAGE_SMALL_SHIP].hull                  },
    {0x800EEC64, &damage_profiles[DAMAGE_SMALL_SHIP].shield                },
    {0x800EEC5C, &damage_profiles[DAMAGE_SMALL_SHIP].sensor                },
    {0x800EEC68, &damage_profiles[DAMAGE_SMALL_SHIP].flags                 },
    {0x800EEC70, &damage_profiles[DAMAGE_PLANET_FIRE].hull                 },
    {0x800EEC74, &damage_profiles[DAMAGE_PLANET_FIRE].shield               },
    {0x00000000, NULL                                                      },
    {0x800EEC78, &damage_profiles[DAMAGE_PLANET_FIRE].flags                },
    {0x800EEC80, &damage_profiles[DAMAGE_POD].hull                         },
    {0x800EEC84, &damage_profiles[DAMAGE_POD].shield                       },
    {0x800EEC7C, &damage_profiles[DAMAGE_POD].sensor                       },
    {0x800EEC88, &damage_profiles[DAMAGE_POD].flags                        },
    {0x800EEC90, &damage_profiles[DAMAGE_ASTEROID].hull                    },
    {0x800EEC94, &damage_profiles[DAMAGE_ASTEROID].shield                  },
    {0x800EEC8C, &damage_profiles[DAMAGE_ASTEROID].sensor                  },
    {0x800EEC98, &damage_profiles[DAMAGE_ASTEROID].flags                   },
    {0x800EECA0, &damage_profiles[DAMAGE_PLAYER_LASER].hull                },
    {0x800EECA4, &damage_profiles[DAMAGE_PLAYER_LASER].shield              },
    {0x800EEC9C, &damage_profiles[DAMAGE_PLAYER_LASER].sensor              },
    {0x800EECA8, &damage_profiles[DAMAGE_PLAYER_LASER].flags               },
    {0x800EECC0, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].hull    },
    {0x800EECC4, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].shield  },
    {0x800EECBC, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].sensor  },
    {0x800EECC8, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_LASER].flags   },
    {0x800EECB0, &damage_profiles[DAMAGE_PLAYER_PLASMA].hull               },
    {0x800EECB4, &damage_profiles[DAMAGE_PLAYER_PLASMA].shield             },
    {0x800EECAC, &damage_profiles[DAMAGE_PLAYER_PLASMA].sensor             },
    {0x800EECB8, &damage_profiles[DAMAGE_PLAYER_PLASMA].flags              },
    {0x800EECD0, &damage_profiles[DAMAGE_PLAYER_SCATTER].hull              },
    {0x800EECD4, &damage_profiles[DAMAGE_PLAYER_SCATTER].shield            },
    {0x800EECCC, &damage_profiles[DAMAGE_PLAYER_SCATTER].sensor            },
    {0x800EECD8, &damage_profiles[DAMAGE_PLAYER_SCATTER].flags             },
    {0x800EECE0, &damage_profiles[DAMAGE_PLAYER_EMP].hull                  },
    {0x800EECE4, &damage_profiles[DAMAGE_PLAYER_EMP].shield                },
    {0x800EECDC, &damage_profiles[DAMAGE_PLAYER_EMP].sensor                },
    {0x800EECE8, &damage_profiles[DAMAGE_PLAYER_EMP].flags                 },
    {0x800EECF0, &damage_profiles[DAMAGE_PLAYER_BEAM].hull                 },
    {0x800EECF4, &damage_profiles[DAMAGE_PLAYER_BEAM].shield               },
    {0x800EECEC, &damage_profiles[DAMAGE_PLAYER_BEAM].sensor               },
    {0x800EECF8, &damage_profiles[DAMAGE_PLAYER_BEAM].flags                },
    {0x800EED10, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].hull      },
    {0x800EED14, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].shield    },
    {0x800EED0C, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].sensor    },
    {0x800EED18, &damage_profiles[DAMAGE_PLAYER_TRACKER_MISSILE].flags     },
    {0x800EED20, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].hull  },
    {0x800EED24, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].shield},
    {0x800EED1C, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].sensor},
    {0x800EED28, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_MISSILE].flags },
    {0x800EED30, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].hull       },
    {0x800EED34, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].shield     },
    {0x800EED2C, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].sensor     },
    {0x800EED38, &damage_profiles[DAMAGE_PLAYER_MOTION_MISSILE].flags      },
    {0x800EED40, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].hull         },
    {0x800EED44, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].shield       },
    {0x800EED3C, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].sensor       },
    {0x800EED48, &damage_profiles[DAMAGE_PLAYER_MOLE_MISSILE].flags        },
    {0x800EED50, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].hull         },
    {0x800EED54, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].shield       },
    {0x800EED4C, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].sensor       },
    {0x800EED58, &damage_profiles[DAMAGE_PLAYER_STUN_MISSILE].flags        },
    {0x800EED60, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].hull       },
    {0x800EED64, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].shield     },
    {0x800EED5C, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].sensor     },
    {0x800EED68, &damage_profiles[DAMAGE_PLAYER_PLASMA_TORPEDO].flags      },
    {0x800EED70, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].hull  },
    {0x800EED74, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].shield},
    {0x800EED6C, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].sensor},
    {0x800EED78, &damage_profiles[DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO].flags },
    {0x800EEDA0, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].hull           },
    {0x800EEDA4, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].shield         },
    {0x800EED9C, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].sensor         },
    {0x800EEDA8, &damage_profiles[DAMAGE_PLAYER_BURST_BOLT].flags          },
    {0x800EED80, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].hull           },
    {0x800EED84, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].shield         },
    {0x800EED7C, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].sensor         },
    {0x800EED88, &damage_profiles[DAMAGE_PLAYER_LIGHT_MINE].flags          },
    {0x800EEDB0, &damage_profiles[DAMAGE_PLAYER_MINE].hull                 },
    {0x800EEDB4, &damage_profiles[DAMAGE_PLAYER_MINE].shield               },
    {0x800EEDAC, &damage_profiles[DAMAGE_PLAYER_MINE].sensor               },
    {0x800EEDB8, &damage_profiles[DAMAGE_PLAYER_MINE].flags                },
    {0x800EED90, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].hull          },
    {0x800EED94, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].shield        },
    {0x800EED8C, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].sensor        },
    {0x800EED98, &damage_profiles[DAMAGE_PLAYER_TURRET_BOLT].flags         },
    /* projectile settings */
    {0x800EDCB8, &write_only_cfg_setting                                   },
    {0x800EF148, &combat_settings.shots.hull.speed                         },
    {0x800EF170, &combat_settings.shots.anti_shield.speed                  },
    {0x800EF184, &combat_settings.shots.player_hull.speed                  },
    {0x800EF1AC, &combat_settings.shots.player_anti_shield.speed           },
    {0x800ECDE8, &combat_settings.missile_speed                            },
    {0x800EF108, &combat_settings.turret_laser_speed                       },
    /* player and collision settings */
    {0x800118EC, &player_defaults.shield                                   },
    {0x800118F0, &player_defaults.hull                                     },
    {0x800EDCEC, &combat_settings.planet_hit_points                        },
    {0x800EDCBC, &combat_settings.bullet.boxling                           },
    {0x800EDCC0, &combat_settings.bullet.boxoid                            },
    {0x800EDCCC, &combat_settings.player.boxling                           },
    {0x800EDCD0, &combat_settings.player.boxoid                            },
    {0x800EDCDC, &combat_settings.object.boxling                           },
    {0x800EDCE0, &combat_settings.object.boxoid                            },
    /* mission limits */
    {0x800595D0, &mission_limits.fleet_warning                             },
    {0x800595D4, &mission_limits.fighter_warning                           },
    {0x800595D8, &mission_limits.fleet_attack                              },
    {0x800595DC, &mission_limits.fighter_attack                            },
    {0x80010238, &mission_limits.asteroid_fragments                        },
    {0x8001023C, &mission_limits.bullet_accuracy                           },
    {0x80010240, &mission_limits.fragment_limit                            },
};

typedef struct NAMED_VARIABLE
{
    const char *name;
    CONFIG_VARIABLE variable;
} NAMED_VARIABLE;

static const NAMED_VARIABLE named_variables[] = {
    {"GODMODE",       {0x800EDD20, &god_mode}              },
    {"PARSE_AS_NUMS", {0x800EDD24, &parse_as_numbers}      },
    {"MODEL_START",   {0x8011F130, &gameplay_scratch}      },
    {"NTORNADO",      {0x800EDD28, &model_indices.ntornado}},
    {"NTHUNDER",      {0x800EDD2C, &model_indices.nthunder}},
    {"NSTORM",        {0x800EDD30, &model_indices.nstorm}  },
    {"NAVAL",         {0x800EDD34, &model_indices.naval}   },
    {"NBLIZZ",        {0x800EDD38, &model_indices.nblizz}  },
    {"NSPECTRA",      {0x800EDD3C, &model_indices.nspectra}},
    {"NTYPHOON",      {0x800EDD40, &model_indices.ntyphoon}},
    {"NAPC",          {0x800EDD44, &model_indices.napc}    },
    {"NCARGO",        {0x800EDD48, &model_indices.ncargo}  },
    {"NCIVI",         {0x800EDD4C, &model_indices.ncivi}   },
    {"NCOMMS",        {0x800EDD50, &model_indices.ncomms}  },
    {"NCOMMAND",      {0x800EDD54, &model_indices.ncommand}},
    {"NCRUISER",      {0x800EDD58, &model_indices.ncruiser}},
    {"NDESTROY",      {0x800EDD5C, &model_indices.ndestroy}},
    {"NDREAD",        {0x800EDD60, &model_indices.ndread}  },
    {"NESCAPE",       {0x800EDD64, &model_indices.nescape} },
    {"NFRIGATE",      {0x800EDD68, &model_indices.nfrigate}},
    {"NMEDI",         {0x800EDD6C, &model_indices.nmedi}   },
    {"NTITAN",        {0x800EDD70, &model_indices.ntitan}  },
    {"NTITANS",       {0x800EDD74, &model_indices.ntitans} },
    {"NCANNON",       {0x800EDD78, &model_indices.ncannon} },
    {"NCARRIER",      {0x800EDD7C, &model_indices.ncarrier}},
    {"NARMS",         {0x800EDD80, &model_indices.narms}   },
    {"NARMSS",        {0x800EDD84, &model_indices.narmss}  },
    {"NBATTLEE",      {0x800EDD88, &model_indices.nbattlee}},
    {"NBATTLEH",      {0x800EDD8C, &model_indices.nbattleh}},
    {"NSTATION",      {0x800EDD90, &model_indices.nstation}},
    {"NPORT",         {0x800EDD94, &model_indices.nport}   },
    {"NSTARPRT",      {0x800EDD98, &model_indices.nstarprt}},
    {"NMINING",       {0x800EDD9C, &model_indices.nmining} },
    {"NTANKER",       {0x800EDDA0, &model_indices.ntanker} },
    {"LVAMPIRE",      {0x800EDDA4, &model_indices.lvampire}},
    {"LANGEL",        {0x800EDDA8, &model_indices.langel}  },
    {"LCHIMERA",      {0x800EDDAC, &model_indices.lchimera}},
    {"LHYDRA",        {0x800EDDB0, &model_indices.lhydra}  },
    {"LDEMON",        {0x800EDDB4, &model_indices.ldemon}  },
    {"LECLIPSE",      {0x800EDDB8, &model_indices.leclipse}},
    {"LFRONT",        {0x800EDDBC, &model_indices.lfront}  },
    {"LAPC",          {0x800EDDC0, &model_indices.lapc}    },
    {"LCARGO",        {0x800EDDC4, &model_indices.lcargo}  },
    {"LCIVI",         {0x800EDDC8, &model_indices.lcivi}   },
    {"LCOMMAND",      {0x800EDDCC, &model_indices.lcommand}},
    {"LCOMMS",        {0x800EDDD0, &model_indices.lcomms}  },
    {"LCRUISER",      {0x800EDDD4, &model_indices.lcruiser}},
    {"LDESTROY",      {0x800EDDD8, &model_indices.ldestroy}},
    {"LDREAD",        {0x800EDDDC, &model_indices.ldread}  },
    {"LESCAPE",       {0x800EDDE0, &model_indices.lescape} },
    {"LFRIGATE",      {0x800EDDE4, &model_indices.lfrigate}},
    {"LMEDI",         {0x800EDDE8, &model_indices.lmedi}   },
    {"LCANNON",       {0x800EDDEC, &model_indices.lcannon} },
    {"LTANKER",       {0x800EDDF0, &model_indices.ltanker} },
    {"LBATTLE",       {0x800EDDF4, &model_indices.lbattle} },
    {"LSTATION",      {0x800EDDF8, &model_indices.lstation}},
    {"LPORT",         {0x800EDDFC, &model_indices.lport}   },
    {"LSTARPRT",      {0x800EDE00, &model_indices.lstarprt}},
    {"FVAMPIRE",      {0x800EDE04, &model_indices.fvampire}},
    {"FANGEL",        {0x800EDE08, &model_indices.fangel}  },
    {"FCHIMERA",      {0x800EDE0C, &model_indices.fchimera}},
    {"FHYDRA",        {0x800EDE10, &model_indices.fhydra}  },
    {"FDEMON",        {0x800EDE14, &model_indices.fdemon}  },
    {"FECLIPSE",      {0x800EDE18, &model_indices.feclipse}},
    {"TFRONT",        {0x800EDE1C, &model_indices.tfront}  },
    {"FCIVI",         {0x800EDE20, &model_indices.fcivi}   },
    {"FFRIGATE",      {0x800EDE24, &model_indices.ffrigate}},
    {"FCRUISER",      {0x800EDE28, &model_indices.fcruiser}},
    {"FCOMMAND",      {0x800EDE2C, &model_indices.fcommand}},
    {"FDESTROY",      {0x800EDE30, &model_indices.fdestroy}},
    {"FDREAD",        {0x800EDE34, &model_indices.fdread}  },
    {"FSTARPRT",      {0x800EDE38, &model_indices.fstarprt}},
    {"FCANNON",       {0x800EDE3C, &model_indices.fcannon} },
    {"ECO",           {0x800EDE68, &model_indices.eco}     },
    {"SIREN",         {0x800EDE6C, &model_indices.siren}   },
    {"MINE",          {0x800EDE70, &model_indices.mine}    },
    {"GUDHUDA",       {0x800EDE74, &model_indices.gudhuda} },
    {"GUDHUDB",       {0x800EDE78, &model_indices.gudhudb} },
    {"GUDHUDC",       {0x800EDE7C, &model_indices.gudhudc} },
    {"GUDHUDD",       {0x800EDE80, &model_indices.gudhudd} },
    {"GUDHUDE",       {0x800EDE84, &model_indices.gudhude} },
    {"GUDHUDF",       {0x800EDE88, &model_indices.gudhudf} },
    {"GUDHUDG",       {0x800EDE8C, &model_indices.gudhudg} },
    {"GUDHUDH",       {0x800EDE90, &model_indices.gudhudh} },
    {"W_1_HD",        {0x800EDE94, &model_indices.w_1_hd}  },
    {"W_2_HD",        {0x800EDE98, &model_indices.w_2_hd}  },
    {"W_3_HD",        {0x800EDE9C, &model_indices.w_3_hd}  },
    {"W_4_HD",        {0x800EDEA0, &model_indices.w_4_hd}  },
    {"W_5_HD",        {0x800EDEA4, &model_indices.w_5_hd}  },
    {"W_6_HD",        {0x800EDEA8, &model_indices.w_6_hd}  },
    {"W_8_HD",        {0x800EDEAC, &model_indices.w_8_hd}  },
    {"W_9_HD",        {0x800EDEB0, &model_indices.w_9_hd}  },
    {"W_10_HD",       {0x800EDEB4, &model_indices.w_10_hd} },
    {"W_11_HD",       {0x800EDEB8, &model_indices.w_11_hd} },
    {"W_12_HD",       {0x800EDEBC, &model_indices.w_12_hd} },
    {"W_13_HD",       {0x800EDEC0, &model_indices.w_13_hd} },
    {"W_14_HD",       {0x800EDEC4, &model_indices.w_14_hd} },
    {"W_15_HD",       {0x800EDEC8, &model_indices.w_15_hd} },
    {"W_16_HD",       {0x800EDECC, &model_indices.w_16_hd} },
    {"JUPITER",       {0x800EDED0, &model_indices.jupiter} },
    {"MARS",          {0x800EDED4, &model_indices.mars}    },
    {"SATURN",        {0x800EDED8, &model_indices.saturn}  },
    {"VENUS",         {0x800EDEDC, &model_indices.venus}   },
    {"IRIS",          {0x800EDEE0, &model_indices.iris}    },
    {"EARTH",         {0x800EDEE4, &model_indices.earth}   },
    {"ROCKY",         {0x800EDEE8, &model_indices.rocky}   },
    {"BIGAST",        {0x800EDEEC, &model_indices.bigast}  },
    {"ROCK",          {0x800EDEF0, &model_indices.rock}    },
    {"GAS",           {0x800EDEF4, &model_indices.gas}     },
    {"BROWN",         {0x800EDEF8, &model_indices.brown}   },
    {"DUST",          {0x800EDEFC, &model_indices.dust}    },
    {"GRAY",          {0x800EDF00, &model_indices.gray}    },
    {"SPIRAL",        {0x800EDF04, &model_indices.spiral}  },
    {"MOON",          {0x800EDF0C, &model_indices.moon}    },
    {"SAND",          {0x800EDF10, &model_indices.sand}    },
    {"SEXY",          {0x800EDF14, &model_indices.sexy}    },
    {"SCARRED",       {0x800EDF18, &model_indices.scarred} },
    {"ORANGE",        {0x800EDF1C, &model_indices.orange}  },
    {"GREEN2",        {0x800EDF20, &model_indices.green2}  },
    {"RIVER",         {0x800EDF24, &model_indices.river}   },
    {"DENSEVEG",      {0x800EDF28, &model_indices.denseveg}},
    {"PHOSPHER",      {0x800EDF2C, &model_indices.phospher}},
    {"LITMOON",       {0x800EDF30, &model_indices.litmoon} },
    {"BENNAY",        {0x800EDF34, &model_indices.bennay}  },
    {"STRIPE",        {0x800EDF38, &model_indices.stripe}  },
    {"EMOON",         {0x800EDF3C, &model_indices.emoon}   },
    {"BLUETUBE",      {0x800EDF40, &model_indices.bluetube}},
    {"GREEN",         {0x800EDF44, &model_indices.green}   },
    {"MARS2",         {0x800EDF48, &model_indices.mars2}   },
    {"MOUNTAIN",      {0x800EDF4C, &model_indices.mountain}},
    {"MARSM",         {0x800EDF50, &model_indices.marsm}   },
    {"EARTHM",        {0x800EDF54, &model_indices.earthm}  },
    {"JUPITERM",      {0x800EDF58, &model_indices.jupiterm}},
    {"SATURNM",       {0x800EDF5C, &model_indices.saturnm} },
    {"VENUSM",        {0x800EDF60, &model_indices.venusm}  },
    {"IRISM",         {0x800EDF64, &model_indices.irism}   },
    {"ROCKYM",        {0x800EDF68, &model_indices.rockym}  },
    {"GASM",          {0x800EDF6C, &model_indices.gasm}    },
    {"ROCKM",         {0x800EDF70, &model_indices.rockm}   },
    {"BROWNM",        {0x800EDF74, &model_indices.brownm}  },
    {"DUSTM",         {0x800EDF78, &model_indices.dustm}   },
    {"GRAYM",         {0x800EDF7C, &model_indices.graym}   },
    {"SPIRALM",       {0x800EDF80, &model_indices.spiralm} },
    {"SPLASHM",       {0x800EDF84, &model_indices.splashm} },
    {"MOONM",         {0x800EDF88, &model_indices.moonm}   },
    {"SANDM",         {0x800EDF8C, &model_indices.sandm}   },
    {"SEXYM",         {0x800EDF90, &model_indices.sexym}   },
    {"SCARREDM",      {0x800EDF94, &model_indices.scarredm}},
    {"ORANGEM",       {0x800EDF98, &model_indices.orangem} },
    {"GREEN2M",       {0x800EDF9C, &model_indices.green2m} },
    {"RIVERM",        {0x800EDFA0, &model_indices.riverm}  },
    {"DENSEM",        {0x800EDFA4, &model_indices.densem}  },
    {"PHOSM",         {0x800EDFA8, &model_indices.phosm}   },
    {"LITMOONM",      {0x800EDFAC, &model_indices.litmoonm}},
    {"BENNAYM",       {0x800EDFB0, &model_indices.bennaym} },
    {"STRIPEM",       {0x800EDFB4, &model_indices.stripem} },
    {"EMOONM",        {0x800EDFB8, &model_indices.emoonm}  },
    {"BLUEM",         {0x800EDFBC, &model_indices.bluem}   },
    {"GREENM",        {0x800EDFC0, &model_indices.greenm}  },
    {"MARS2M",        {0x800EDFC4, &model_indices.mars2m}  },
    {"MOUNTM",        {0x800EDFC8, &model_indices.mountm}  },
    {"ASTERA",        {0x800EDFCC, &model_indices.astera}  },
    {"ASTERB",        {0x800EDFD0, &model_indices.asterb}  },
    {"TRING",         {0x800EDE40, &model_indices.tring}   },
    {"EDRONEA",       {0x800EDE50, &model_indices.edronea} },
    {"EDRONEB",       {0x800EDE54, &model_indices.edroneb} },
    {"ELDRONEA",      {0x800EDE58, &model_indices.eldronea}},
    {"PDRONEA",       {0x800EDE5C, &model_indices.pdronea} },
    {"PDRONEB",       {0x800EDE60, &model_indices.pdroneb} },
    {"PDRONEC",       {0x800EDE64, &model_indices.pdronec} },
};

static const NAMED_VARIABLE *first_model;

void cfg_init_model_names(void)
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

static CONFIG_VARIABLE cfg_find_named_variable(const char *text)
{
    CONFIG_VARIABLE missing = {0, NULL};
    uint32 variable_idx;
    for (variable_idx = 0; variable_idx < sizeof(named_variables) / sizeof(named_variables[0]); ++variable_idx)
    {
        if (strcmp(named_variables[variable_idx].name, text) == 0)
            return named_variables[variable_idx].variable;
    }
    return missing;
}

uint32 cfg_find_model(const char *name)
{
    CONFIG_VARIABLE variable;
    char text[64];
    char *extension;
    FUNCTION_MARKER(0x800975C4, "GAME.OVL");
    strcpy(text, name);
    extension = strchr(text, '.');
    if (extension != NULL)
        *extension = '\0';
    game_uppercase_text(text);
    variable = cfg_find_named_variable(text);
    if (variable.field)
        return *variable.field;
    diagnostic_report(666, 0x8007591C, 0x8007592C);
    return 0;
}

void cfg_bind_model(const char *name, uint32 model_idx)
{
    CONFIG_VARIABLE variable;
    char text[128];
    char *extension;
    FUNCTION_MARKER(0x80097680, "GAME.OVL");
    strcpy(text, name);
    extension = strchr(text, '.');
    if (extension != NULL)
        *extension = '\0';
    game_uppercase_text(text);
    variable = cfg_find_named_variable(text);
    if (variable.field)
    {
        *variable.field = model_idx;
        return;
    }
    diagnostic_report(666, 0x80075930, 0x8007592C);
}

static CONFIG_VARIABLE cfg_resolve_variable(const char *name)
{
    CONFIG_VARIABLE variable = {0, NULL};
    char text[128];
    char *extension;
    uint32 variable_idx;
    FUNCTION_MARKER(0x80097740, "GAME.OVL");
    if (parse_as_numbers != 0)
    {
        ++name;
        variable_idx = string_to_integer(name);
        if (variable_idx >= sizeof(cfg_variables) / sizeof(cfg_variables[0]))
        {
            diagnostic_report(0, 0x8007593C, 0x8007592C);
            return variable;
        }
        return cfg_variables[variable_idx];
    }
    strcpy(text, name);
    extension = strchr(text, '.');
    if (extension != NULL)
        *extension = '\0';
    game_uppercase_text(text);
    return cfg_find_named_variable(text);
}

static uint32 cfg_assignment_operand(const char *operand)
{
    uint32 val, leading_ch;
    leading_ch = (uint8)*operand;
    if (leading_ch - 48 < 10)
    {
        val = string_to_integer(operand);
    }
    else
    {
        val = cfg_resolve_variable(operand).address;
    }
    return val;
}

static void cfg_set_variable(const char *const *arguments, uint32 command_idx)
{
    CONFIG_VARIABLE dst;
    const char *operand;
    uint32 val;
    FUNCTION_MARKER(0x80097234, "GAME.OVL");
    dst = cfg_resolve_variable(arguments[command_idx + 1]);
    if (dst.field == NULL)
        return;
    operand = arguments[command_idx + 2];
    val = cfg_assignment_operand(operand);
    *dst.field = val;
}

static void cfg_set_pal_variable(const char *const *arguments, uint32 command_idx)
{
    CONFIG_VARIABLE dst;
    const char *operand;
    uint32 val;
    FUNCTION_MARKER(0x800972B8, "GAME.OVL");
    dst = cfg_resolve_variable(arguments[command_idx + 1]);
    if (dst.field == NULL)
        return;
    operand = arguments[command_idx + 2];
    val = cfg_assignment_operand(operand);
    *dst.field = val;
}

static void cfg_raise_pal_variable(const char *const *arguments, uint32 command_idx)
{
    CONFIG_VARIABLE dst;
    const char *operand;
    uint32 val;
    FUNCTION_MARKER(0x8009733C, "GAME.OVL");
    dst = cfg_resolve_variable(arguments[command_idx + 1]);
    if (dst.field == NULL)
        return;
    operand = arguments[command_idx + 2];
    val = cfg_assignment_operand(operand);
    if (video_standard != 0)
        val = (sint32)(val * 36) / 25;
    *dst.field = val;
}

static void cfg_lower_pal_variable(const char *const *arguments, uint32 command_idx)
{
    CONFIG_VARIABLE dst;
    const char *operand;
    uint32 val;
    FUNCTION_MARKER(0x800973FC, "GAME.OVL");
    dst = cfg_resolve_variable(arguments[command_idx + 1]);
    if (dst.field == NULL)
        return;
    operand = arguments[command_idx + 2];
    val = cfg_assignment_operand(operand);
    if (video_standard != 0)
        val = (sint32)(val * 50) / 60;
    *dst.field = val;
}

sint32 game_lookup_script_task(const char *text)
{
    static const struct
    {
        const char *name;
        sint32 code;
    } commands[] = {
        {"ATTACK_IF_CLOSE",            1 },
        {"DEFEND_SHIP",                2 },
        {"ATTACK_NEAREST_ENEMY",       3 },
        {"SELF_DESTRUCT",              4 },
        {"HOLD_POSITION",              5 },
        {"ATTACK_SHIP",                6 },
        {"TRACTORBEAM_ATTACH",         7 },
        {"LAUNCH_IF",                  8 },
        {"GOTO",                       9 },
        {"AVOID_SHIP",                 10},
        {"PATROL_WAYPOINTS",           11},
        {"GUARD_SHIP",                 12},
        {"APPROACH_SHIP",              13},
        {"DOCK_WITH_SHIP",             14},
        {"REQUEST_LAUNCH",             15},
        {"FORMATION",                  16},
        {"KILL_WAIT",                  17},
        {"HELP_ME",                    18},
        {"RELEASE_PODS",               19},
        {"CLOAK",                      20},
        {"UNCLOAK",                    21},
        {"WEAPONS_GRID_NO_DAMAGE",     22},
        {"WEAPONS_GRID_OFF",           23},
        {"DISABLE_CRAFT",              24},
        {"ID_ESCAPE_PODS",             25},
        {"UNCLOAK_NEAR_POD",           26},
        {"TASKLIST_FINISHED",          27},
        {"TRACTORBEAM_DETACH",         28},
        {"TRACTORBEAM_TO_WP",          29},
        {"TRACTORBEAM_CAPTURE",        30},
        {"HOLD_IF_ALIVE",              31},
        {"GATE_ESCAPE",                32},
        {"PLAYER_DAMAGE",              33},
        {"WARPHOLE_ESCAPE",            34},
        {"BREAK_FORMATION",            35},
        {"BEAM_LASER_DAMAGE",          36},
        {"BEAM_INSTANT_KILL",          37},
        {"ROAM_AROUND",                38},
        {"JUMPGATE_WAIT_SIGNAL",       43},
        {"WARPHOLE_CLOSE",             39},
        {"CLONE_DEVICE",               40},
        {"CLONE_TIME",                 41},
        {"REMOTE_DESTRUCT",            42},
        {"HOLD_UNTIL_DISABLED",        44},
        {"PLANET_ATTACK_ME",           45},
        {"HOLD_UNTIL_GRID_DOWN",       46},
        {"SET_PLAYERS_SIDE",           47},
        {"TUMBLE_DEATH_MARS",          48},
        {"ATTACK_PLANET",              49},
        {"EMP_BEAM_LASER",             50},
        {"EMP_DAMAGE_OFF",             51},
        {"DECLOAK_ID_CHECK",           52},
        {"HOLD_UNTIL_DOCKED",          53},
        {"REMOTE_GATE_ESCAPE",         54},
        {"FRIENDLY_SHIP",              55},
        {"SET_SIDE",                   56},
        {"HOLD_UNTIL_PARTIAL_DISABLE", 57},
        {"HOLD_UNTIL_TRACTORED",       58},
        {"HOLD_IF_DEAD",               59},
        {"m_start",                    1 },
        {"m_success",                  2 },
        {"m_failure",                  3 },
        {"m_destroyed",                5 },
        {"m_fighters_lt",              4 },
        {"m_fighters_gt",              6 },
        {"m_decloak",                  7 },
        {"m_pod_tractored",            8 },
        {"m_attacked",                 9 },
        {"m_id_gt",                    10},
        {"m_player_distance_gt",       11},
        {"m_player_attacked_me",       12},
        {"m_tractored",                13},
        {"m_docked",                   14},
        {"m_player_attack",            15},
        {"m_timed_id",                 16},
        {"m_no_shields",               17},
        {"m_disabled",                 18},
        {"m_time",                     19},
        {"m_faction_damage",           20},
        {"m_ship_time",                21},
        {"m_escapepods_active",        22},
        {"m_partial_disable",          23},
        {"m_tasklist_finished",        24},
        {"m_big_disabled",             25},
        {"m_destroyed_efp",            26},
        {"m_fighters_lt_idc",          27},
        {"m_destroyed_ebp",            28},
    };

    char name[128];
    char *dot;
    uint32 command_idx;
    FUNCTION_MARKER(0x80096904, "GAME.OVL");
    strcpy(name, text);
    dot = strchr(name, '.');
    if (dot != NULL)
        *dot = 0;
    for (command_idx = 0; command_idx < sizeof(commands) / sizeof(commands[0]); ++command_idx)
    {
        if (strcmp(commands[command_idx].name, name) == 0)
            return commands[command_idx].code;
    }
    return name[0] == '-' ? 0 : -1;
}

FRONT_SHIP *front_preview_ship(uint32 ship_idx)
{
    if (ship_idx >= front_preview.ship_count || ship_idx >= FRONT_SHIP_CAPACITY)
        abort();
    return &front_preview.ships[ship_idx];
}

static void front_copy_view_arguments(char *dst, const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x800919F8, "FRONT.OVL");
    uint32 used = 0;
    for (sint32 arg_idx = 1; arg_idx < arg_count; ++arg_idx)
    {
        const char *src = arguments[command_idx + arg_idx];
        size_t arg_len = strlen(src);
        if (arg_len >= SHIP_FIELD_SIZE - used)
            abort();
        memcpy(dst + used, src, arg_len + 1);
        used += (uint32)arg_len;
        if (arg_idx < arg_count - 1)
            dst[used++] = ' ';
    }
}

static void front_view_begin_ship(void)
{
    FUNCTION_MARKER(0x80091AC4, "FRONT.OVL");
    if (front_preview.ship_count >= FRONT_SHIP_CAPACITY)
        abort();
    ++front_preview.ship_count;
}

static void front_view_end_ship(void)
{
    FUNCTION_MARKER(0x800923B0, "FRONT.OVL");
    if (front_preview.decoding)
        ++front_preview.write_idx;
}

static void front_view_set_bundle(const char *const *arguments, uint32 command_idx)
{
    FUNCTION_MARKER(0x80091AE4, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        const char *name = arguments[command_idx + 1];
        if (strlen(name) + sizeof(".BND") > sizeof(ship->bundle))
            abort();
        strcpy(ship->bundle, name);
        front_uppercase_text(ship->bundle);
        strcat(ship->bundle, ".BND");
    }
}

static void front_view_set_pos(const char *const *arguments, uint32 command_idx)
{
    FUNCTION_MARKER(0x80091B58, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            ship->pos.coords[axis] = string_to_integer(arguments[command_idx + 1 + axis]);
        }
    }
}

static void front_view_set_rot(const char *const *arguments, uint32 command_idx)
{
    FUNCTION_MARKER(0x80091BE0, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            ship->rot[axis] = string_to_integer(arguments[command_idx + 1 + axis]);
        }
    }
}

static void front_view_set_len(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x800923E4, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->len_text, arguments, command_idx, arg_count);
        ship->len = string_to_integer(ship->len_text);
        if (!ship->len)
            ship->len = 1;
    }
}

static void front_view_set_type(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091C60, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->type, arguments, command_idx, arg_count);
    }
}

static void front_view_set_name(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091CA8, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->name, arguments, command_idx, arg_count);
    }
}

static void front_view_set_role(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091CF0, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->role, arguments, command_idx, arg_count);
    }
}

static void front_view_set_allegiance(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091D38, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->allegiance, arguments, command_idx, arg_count);
    }
}

static void front_view_set_cruise_speed(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091D80, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->cruise_speed, arguments, command_idx, arg_count);
    }
}

static void front_view_set_drive_speed(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091DC8, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->drive_speed, arguments, command_idx, arg_count);
    }
}

static void front_view_set_acceleration(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091E10, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->acceleration, arguments, command_idx, arg_count);
    }
}

static void front_view_set_turn_rate(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091E58, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->turn_rate, arguments, command_idx, arg_count);
    }
}

static void front_view_set_hull(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091EA0, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->hull, arguments, command_idx, arg_count);
    }
}

static void front_view_set_shield(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091EE8, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->shield, arguments, command_idx, arg_count);
    }
}

static void front_view_set_sensor(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091F30, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->sensor, arguments, command_idx, arg_count);
    }
}

static void front_view_set_hardpoints(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091F78, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->hardpoints, arguments, command_idx, arg_count);
    }
}

static void front_view_set_weapons_grids(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80091FC0, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->weapons_grids, arguments, command_idx, arg_count);
    }
}

static void front_view_set_weapons_bays(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092008, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->weapons_bays, arguments, command_idx, arg_count);
    }
}

static void front_view_set_primary0(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092050, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->primary[0], arguments, command_idx, arg_count);
    }
}

static void front_view_set_primary1(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092098, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->primary[1], arguments, command_idx, arg_count);
    }
}

static void front_view_set_primary2(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x800920E0, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->primary[2], arguments, command_idx, arg_count);
    }
}

static void front_view_set_primary3(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092128, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->primary[3], arguments, command_idx, arg_count);
    }
}

static void front_view_set_primary4(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092170, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->primary[4], arguments, command_idx, arg_count);
    }
}

static void front_view_set_primary5(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x800921B8, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->primary[5], arguments, command_idx, arg_count);
    }
}

static void front_view_set_secondary0(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092200, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->secondary[0], arguments, command_idx, arg_count);
    }
}

static void front_view_set_secondary1(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092248, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->secondary[1], arguments, command_idx, arg_count);
    }
}

static void front_view_set_secondary2(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092290, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->secondary[2], arguments, command_idx, arg_count);
    }
}

static void front_view_set_secondary3(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x800922D8, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->secondary[3], arguments, command_idx, arg_count);
    }
}

static void front_view_set_secondary4(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092320, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->secondary[4], arguments, command_idx, arg_count);
    }
}

static void front_view_set_secondary5(const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    FUNCTION_MARKER(0x80092368, "FRONT.OVL");
    if (front_preview.decoding)
    {
        FRONT_SHIP *ship = front_preview_ship(front_preview.write_idx);
        front_copy_view_arguments(ship->secondary[5], arguments, command_idx, arg_count);
    }
}

const FRONT_SHIP_RULE *front_ship_rule(uint32 ship_idx)
{
    static const FRONT_SHIP_RULE rules[FRONT_SHIP_CAPACITY] = {
        {1,  1, 0, 0, {34, 115} },
        {1,  2, 0, 0, {33, 114} },
        {2,  1, 0, 0, {35, 113} },
        {4,  2, 0, 0, {56, 106} },
        {2,  5, 0, 0, {16, 108} },
        {15, 2, 0, 0, {26, 107} },
        {1,  1, 0, 1, {46, 109} },
        {2,  1, 0, 1, {45, 104} },
        {1,  2, 0, 1, {27, 105} },
        {1,  2, 0, 1, {44, 111} },
        {8,  1, 0, 1, {55, 103} },
        {14, 1, 0, 1, {43, 110} },
        {18, 1, 0, 1, {42, 112} },
        {2,  1, 0, 0, {29, 87}  },
        {1,  3, 0, 1, {255, 255}},
        {5,  5, 0, 0, {39, 73}  },
        {2,  5, 0, 1, {255, 255}},
        {8,  1, 0, 0, {52, 86}  },
        {3,  3, 0, 1, {255, 255}},
        {10, 2, 1, 0, {28, 84}  },
        {10, 4, 0, 1, {255, 255}},
        {7,  4, 0, 0, {99, 74}  },
        {10, 3, 0, 1, {255, 255}},
        {9,  4, 1, 0, {54, 9}   },
        {5,  5, 0, 1, {255, 255}},
        {99, 0, 0, 0, {18, 81}  },
        {2,  5, 0, 1, {255, 255}},
        {99, 0, 0, 0, {63, 80}  },
        {18, 3, 0, 1, {255, 255}},
        {1,  1, 0, 0, {49, 13}  },
        {15, 1, 0, 1, {255, 255}},
        {1,  1, 0, 0, {50, 2}   },
        {1,  1, 0, 1, {255, 255}},
        {13, 4, 0, 0, {30, 12}  },
        {5,  1, 0, 1, {255, 255}},
        {2,  4, 1, 0, {65, 3}   },
        {2,  1, 1, 1, {255, 255}},
        {1,  1, 1, 0, {67, 92}  },
        {4,  2, 1, 1, {255, 255}},
        {9,  4, 1, 0, {116, 23} },
        {5,  1, 1, 1, {255, 255}},
        {7,  4, 1, 0, {98, 24}  },
        {18, 1, 1, 1, {255, 255}},
        {1,  3, 0, 0, {61, 22}  },
        {7,  3, 0, 1, {255, 255}},
        {99, 0, 0, 0, {65, 3}   },
        {11, 4, 0, 1, {255, 255}},
        {99, 0, 0, 0, {48, 76}  },
        {15, 1, 0, 1, {255, 255}},
        {99, 0, 0, 0, {25, 88}  },
        {5,  3, 0, 1, {255, 255}},
        {99, 0, 0, 0, {48, 76}  },
        {17, 5, 0, 1, {255, 255}},
        {99, 0, 0, 0, {38, 5}   },
        {18, 1, 0, 1, {255, 255}},
    };
    if (ship_idx >= FRONT_SHIP_CAPACITY)
        abort();
    return &rules[ship_idx];
}

static uint32 game_uppercase_text(char *text)
{
    uint32 ch;
    FUNCTION_MARKER(0x80097A74, "GAME.OVL");
    do
    {
        ch = (uint8)*text;
        if (ch - 97 < 26)
            *text = (char)(uint8)((uint8)*text + 224u);
        ++text;
    } while (ch != 0);
    return 0;
}

static sint32 cfg_set_condition(const char *const *arguments, uint32 command_idx)
{
    const char *condition_text;
    sint32 condition;
    FUNCTION_MARKER(0x80097B2C, "GAME.OVL");
    condition_text = arguments[command_idx + 1];
    condition = string_to_integer(condition_text);
    game_model_load.condition = condition;
    return condition;
}

static void cfg_load_tmd(const char *const *arguments, uint32 command_idx)
{
    uint32 model_idx;
    const char *model_name;
    FUNCTION_MARKER(0x800974C8, "GAME.OVL");
    if (game_model_load.condition == 0)
        return;
    model_name = arguments[command_idx + 1];
    game_model_load.sel_count = 1;
    model_idx = model_load_tmd(model_name);
    game_model_load.first_model = model_idx;
    cfg_bind_model(model_name, model_idx);
}

static void cfg_load_bundle(const char *const *arguments, uint32 command_idx)
{
    uint32 condition;
    FUNCTION_MARKER(0x80097528, "GAME.OVL");
    condition = game_model_load.condition;
    video_tex_blend = 1;
    if (condition != 0)
        game_load_bound_bundle(arguments[command_idx + 1]);
}

static void cfg_stop_parse(void)
{
    FUNCTION_MARKER(0x800975B4, "GAME.OVL");
    game_model_load.parsing = 0;
}

static void cfg_scale_models(const char *const *arguments, uint32 command_idx)
{
    const char *scale_text;
    uint32 condition, model_offset, first_model_idx, scale;
    condition = game_model_load.condition;
    FUNCTION_MARKER(0x80097838, "GAME.OVL");
    if (condition == 0)
        return;
    if (((sint32)game_model_load.sel_count) <= 0)
        return;
    model_offset = 0;
    do
    {
        MODEL_RECORD *model;
        scale_text = arguments[command_idx + 1];
        scale = string_to_integer(scale_text);
        first_model_idx = game_model_load.first_model;
        XASSERT(first_model_idx + model_offset < MODEL_CAPACITY);
        model = &model_table.recs[first_model_idx + model_offset];
        game_scale_mesh(&model->mesh, scale);
        model_init_bounds(model);
        ++model_offset;
    } while ((sint32)model_offset < (sint32)game_model_load.sel_count);
}

static void cfg_dispatch_command(const GAME_CONFIG_COMMAND *command, const char *const *arguments, uint32 command_idx)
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
    if (command->arguments_result)
    {
        command->arguments_result(arguments, command_idx);
        return;
    }
    abort();
}

void cfg_load(const char *name)
{
    const char *arguments[20];
    char line[CONFIG_LINE_SIZE], *src;
    const char *cursor, *end, *command_token;
    uint32 parser_reservation, file_size, file_reservation, bytes_read;
    const GAME_CONFIG_COMMAND *handler;
    sint32 command_id;
    FUNCTION_MARKER(0x80097910, "GAME.OVL");
    parser_reservation = heap_alloc_back(3000);
    file_size = disc_file_size(name);
    if (file_size == 0)
        return;
    file_reservation = heap_alloc_back(file_size);
    src = malloc(file_size);
    if (!src)
        abort();
    bytes_read = res_load_into(name, src, file_size);
    if (bytes_read == 0)
    {
        free(src);
        return;
    }
    cursor = src;
    end = src + bytes_read;
    game_model_load.parsing = 1;
    do
    {
        cursor = cfg_read_line(cursor, end, line);
        if ((uint8)*line != 59u)
        {
            if ((sint32)cfg_split_arguments(line, arguments, 20) > 0)
            {
                command_token = arguments[0];
                command_id = string_table_find(command_token, cfg_keywords);
                if (command_id == -1)
                    diagnostic_report(666, 0x80075958, (intptr)name);
                handler = &cfg_commands[command_id];
                cfg_dispatch_command(handler, arguments, 0);
            }
        }
    } while (cursor < end && game_model_load.parsing == 1);
    free(src);
    heap_free(file_reservation);
    heap_free(parser_reservation);
}

static void cfg_select_ship(const char *const *arguments, uint32 command_idx)
{
    const char *ship_token;
    uint32 ship_id;
    FUNCTION_MARKER(0x80093274, "GAME.OVL");
    ship_token = arguments[command_idx + 1];
    ship_id = string_to_integer(ship_token);
    ship_script.sel_ship = ship_id;
    if ((sint32)ship_id >= 20)
        diagnostic_report(0x29A, 0x80074F64, 0x80074F80);
    ship_id = ship_script.sel_ship;
    XASSERT(ship_id < SCRIPT_SHIP_COUNT);
    ship_script.sel_list = 0;
    script_ships[ship_id].name_slot = (uint16)0;
    script_ships[ship_id].destroyed = (uint16)0;
    script_ships[ship_id].docked = (uint16)0;
}

static void cfg_set_ship_model(const char *const *arguments, uint32 command_idx)
{
    char path[128];
    const char *model_name;
    const char *name_token;
    uint32 ship_id, model_idx, craft_idx, gate_model;
    FUNCTION_MARKER(0x80093318, "GAME.OVL");
    ship_id = ship_script.sel_ship;
    ship_script.category_override = 0xFFFFFFFF;
    name_token = arguments[command_idx + 1];
    model_name = name_token;
    XASSERT(strlen(model_name) < sizeof(script_ships[ship_id].model_name));
    strcpy(script_ships[ship_id].model_name, model_name);
    if (strcmp(model_name, "NESCAPE") == 0 || strcmp(model_name, "LESCAPE") == 0)
    {
        ship_id = ship_script.sel_ship;
        ship_script.category_override = 7;
        mission_state.escape_ship = (sint16)(uint16)ship_id;
        script_ships[ship_id].category = 7;
    }
    if (strcmp(model_name, "BIGAST") == 0)
        ship_script.category_override = 6;
    if (strcmp(model_name, "NMINING") == 0)
        mining_ship = (sint16)ship_script.sel_ship;
    if (strcmp(model_name, "WARPGATE") == 0)
    {
        ship_id = ship_script.sel_ship;
        ship_script.category_override = 0;
        gate_model = MODEL_WARPGATE;
        script_ships[ship_id].model = (uint16)gate_model;
        return;
    }
    if (strcmp(model_name, "JUMPGATE") == 0)
    {
        ship_id = ship_script.sel_ship;
        ship_script.category_override = 0;
        gate_model = MODEL_JUMPGATE;
        script_ships[ship_id].model = (uint16)gate_model;
        return;
    }
    if (game_model_load.condition == 0 && cfg_find_model(model_name) == 0)
    {
        strcpy(path, model_name);
        strcat(path, ".BND");
        game_load_bound_bundle(path);
    }
    model_idx = cfg_find_model(model_name);
    ship_id = ship_script.sel_ship;
    script_ships[ship_id].model = (uint16)model_idx;
    if (ship_id != 0)
        return;
    name_token = arguments[command_idx + 1];
    game_flight.craft_idx = 0;
    strcpy(path, name_token);
    for (craft_idx = 0; craft_idx < PLAYER_CRAFT_COUNT; ++craft_idx)
    {
        if (strcmp(path, player_craft[craft_idx].name) == 0)
        {
            game_flight.craft_idx = craft_idx;
            break;
        }
    }
}

static void cfg_set_ship_type(const char *const *arguments, uint32 command_idx)
{
    const char *category_token;
    uint32 category, ship_id;
    FUNCTION_MARKER(0x800935D4, "GAME.OVL");
    category = ship_script.category_override;
    if (category != 0xFFFFFFFF)
    {
        ship_id = ship_script.sel_ship;
    }
    else
    {
        category_token = arguments[command_idx + 1];
        category = string_to_integer(category_token);
        ship_id = ship_script.sel_ship;
    }
    script_ships[ship_id].category = category;
}

const char *cfg_read_line(const char *src, const char *end, char *line)
{
    uint32 len = 0;
    FUNCTION_MARKER(0x80030464, "SLUS_005.43");
    while (src < end)
    {
        uint8 ch = (uint8)*src++;
        if (ch == 13 || ch == 10 || ch == 0 || ch == 26)
            break;
        if (len >= CONFIG_LINE_SIZE - 1)
            abort();
        line[len++] = (char)ch;
    }
    line[len] = 0;
    if (src < end && (*src == 13 || *src == 10))
        ++src;
    return src;
}

uint32 cfg_split_arguments(char *line, const char **arguments, uint32 capacity)
{
    uint32 ch;
    uint32 arg_count = 0;
    FUNCTION_MARKER(0x800304CC, "SLUS_005.43");
    for (;;)
    {
        ch = (uint8)*line++;
        if (ch == '=')
        {
            line[-1] = ' ';
            ch = ' ';
        }
        if (ch == ' ' || ch == 9)
            continue;
        if (!ch)
            break;
        if (arg_count + 1 >= capacity)
            abort();
        *arguments++ = line - 1;
        ++arg_count;
        do
        {
            ch = (uint8)*line++;
            if (ch == '=')
            {
                line[-1] = ' ';
                ch = ' ';
            }
        } while (ch && ch != ' ' && ch != 9);
        line[-1] = 0;
        if (!ch)
            break;
    }
    *arguments = "-1";
    return arg_count;
}

sint32 string_to_integer(const char *text)
{
    FUNCTION_MARKER(0x800305F0, "SLUS_005.43");
    return atoi(text);
}
