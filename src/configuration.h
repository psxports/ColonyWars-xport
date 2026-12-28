#ifndef CONFIGURATION_H
#define CONFIGURATION_H

struct GAME_OBJECT;

#include "xport.h"

typedef struct MODEL_INDICES
{
    uint32 ntornado, nthunder, nstorm, naval, nblizz;
    uint32 nspectra, ntyphoon, napc, ncargo, ncivi;
    uint32 ncomms, ncommand, ncruiser, ndestroy, ndread;
    uint32 nescape, nfrigate, nmedi, ntitan, ntitans;
    uint32 ncannon, ncarrier, narms, narmss, nbattlee;
    uint32 nbattleh, nstation, nport, nstarprt, nmining;
    uint32 ntanker, lvampire, langel, lchimera, lhydra;
    uint32 ldemon, leclipse, lfront, lapc, lcargo;
    uint32 lcivi, lcommand, lcomms, lcruiser, ldestroy;
    uint32 ldread, lescape, lfrigate, lmedi, lcannon;
    uint32 ltanker, lbattle, lstation, lport, lstarprt;
    uint32 fvampire, fangel, fchimera, fhydra, fdemon;
    uint32 feclipse, tfront, fcivi, ffrigate, fcruiser;
    uint32 fcommand, fdestroy, fdread, fstarprt, fcannon;
    uint32 eco, siren, mine, gudhuda, gudhudb;
    uint32 gudhudc, gudhudd, gudhude, gudhudf, gudhudg;
    uint32 gudhudh, w_1_hd, w_2_hd, w_3_hd, w_4_hd;
    uint32 w_5_hd, w_6_hd, w_8_hd, w_9_hd, w_10_hd;
    uint32 w_11_hd, w_12_hd, w_13_hd, w_14_hd, w_15_hd;
    uint32 w_16_hd, jupiter, mars, saturn, venus;
    uint32 iris, earth, rocky, bigast, rock;
    uint32 gas, brown, dust, gray, spiral;
    uint32 moon, sand, sexy, scarred, orange;
    uint32 green2, river, denseveg, phospher, litmoon;
    uint32 bennay, stripe, emoon, bluetube, green;
    uint32 mars2, mountain, marsm, earthm, jupiterm;
    uint32 saturnm, venusm, irism, rockym, gasm;
    uint32 rockm, brownm, dustm, graym, spiralm;
    uint32 splashm, moonm, sandm, sexym, scarredm;
    uint32 orangem, green2m, riverm, densem, phosm;
    uint32 litmoonm, bennaym, stripem, emoonm, bluem;
    uint32 greenm, mars2m, mountm, astera, asterb;
    uint32 tring, edronea, edroneb, eldronea, pdronea;
    uint32 pdroneb, pdronec;
} MODEL_INDICES;

enum
{
    MODEL_JUMPGATE = 1024,
    MODEL_WARPGATE = 1025
};

extern MODEL_INDICES model_indices;
extern uint32 god_mode;
extern uint32 gameplay_scratch;

void game_clear_model_indices(void);

typedef struct PLAYER_DEFAULTS
{
    uint32 weapon_defaults[3];
    uint32 shield, hull;
} PLAYER_DEFAULTS;

typedef struct MISSION_LIMITS
{
    uint32 fleet_warning, fighter_warning, fleet_attack, fighter_attack;
    uint32 asteroid_fragments, bullet_accuracy, fragment_limit;
} MISSION_LIMITS;

typedef struct FLIGHT_AXIS_SETTINGS
{
    uint32 step, limit, decay;
} FLIGHT_AXIS_SETTINGS;

typedef struct CRAFT_HANDLING
{
    FLIGHT_AXIS_SETTINGS thrust, afterburner, yaw, pitch, roll;
} CRAFT_HANDLING;

enum
{
    PLAYER_CRAFT_COUNT = 10
};

typedef struct ENGINE_ANCHOR
{
    uint32 vertex0, vertex1, width, len;
} ENGINE_ANCHOR;

typedef struct PLAYER_CRAFT
{
    const char *name, *cockpit;
    sint16 view_model;
    const CRAFT_HANDLING *handling;
    const sint16 *weapon_modes;
    ENGINE_ANCHOR engines[3];
} PLAYER_CRAFT;

extern const PLAYER_CRAFT player_craft[PLAYER_CRAFT_COUNT];

typedef struct LASER_SETTINGS
{
    uint32 single_speed, repeat, overheat_repeat, heat_up, cool_down;
} LASER_SETTINGS;

typedef enum DAMAGE_SOURCE
{
    DAMAGE_NONE,
    DAMAGE_LASER,
    DAMAGE_ANTI_SHIELD_LASER,
    DAMAGE_PLASMA,
    DAMAGE_SCATTER,
    DAMAGE_EMP,
    DAMAGE_BEAM,
    DAMAGE_BEAM_SC,
    DAMAGE_TRACKER_MISSILE,
    DAMAGE_ANTI_SHIELD_MISSILE,
    DAMAGE_MOTION_MISSILE,
    DAMAGE_MOLE_MISSILE,
    DAMAGE_STUN_MISSILE,
    DAMAGE_PLASMA_TORPEDO,
    DAMAGE_ANTI_SHIELD_TORPEDO,
    DAMAGE_BURST_BOLT,
    DAMAGE_LIGHT_MINE,
    DAMAGE_MINE,
    DAMAGE_TURRET_BOLT,
    DAMAGE_BIG_SHIP,
    DAMAGE_SMALL_SHIP,
    DAMAGE_PLANET_FIRE,
    DAMAGE_POD,
    DAMAGE_ASTEROID,
    DAMAGE_PLAYER_LASER,
    DAMAGE_PLAYER_ANTI_SHIELD_LASER,
    DAMAGE_PLAYER_PLASMA,
    DAMAGE_PLAYER_SCATTER,
    DAMAGE_PLAYER_EMP,
    DAMAGE_PLAYER_BEAM,
    DAMAGE_PLAYER_TRACKER_MISSILE,
    DAMAGE_PLAYER_ANTI_SHIELD_MISSILE,
    DAMAGE_PLAYER_MOTION_MISSILE,
    DAMAGE_PLAYER_MOLE_MISSILE,
    DAMAGE_PLAYER_STUN_MISSILE,
    DAMAGE_PLAYER_PLASMA_TORPEDO,
    DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO,
    DAMAGE_PLAYER_BURST_BOLT,
    DAMAGE_PLAYER_LIGHT_MINE,
    DAMAGE_PLAYER_MINE,
    DAMAGE_PLAYER_TURRET_BOLT,
    DAMAGE_SOURCE_COUNT
} DAMAGE_SOURCE;

typedef struct DAMAGE_PROFILE
{
    uint32 sensor, hull, shield, flags;
} DAMAGE_PROFILE;

extern DAMAGE_PROFILE damage_profiles[DAMAGE_SOURCE_COUNT];

typedef struct SHOT_PROFILE
{
    uint32 type, category, speed, streak_scale, lifetime;
} SHOT_PROFILE;

typedef struct SHOT_PROFILES
{
    SHOT_PROFILE scatter, emp, hull, turret, anti_shield;
    SHOT_PROFILE player_hull, player_scatter, player_anti_shield;
    SHOT_PROFILE split, player_plasma, ki_plasma;
} SHOT_PROFILES;

typedef struct COLLISION_ACCURACY
{
    uint32 boxling, boxoid;
} COLLISION_ACCURACY;

typedef struct COMBAT_SETTINGS
{
    LASER_SETTINGS laser, anti_shield_laser;
    uint32 turret_laser_speed;
    SHOT_PROFILES shots;
    uint32 missile_speed, planet_hit_points;
    COLLISION_ACCURACY bullet, player, object;
} COMBAT_SETTINGS;

extern PLAYER_DEFAULTS player_defaults;
extern MISSION_LIMITS mission_limits;
extern COMBAT_SETTINGS combat_settings;

void cfg_reset(void);
const char *cfg_read_line(const char *src, const char *end, char *line);
uint32 cfg_split_arguments(char *line, const char **arguments, uint32 capacity);
void cfg_init_model_names(void);
void cfg_load(const char *name);
uint32 cfg_find_model(const char *name);
void cfg_bind_model(const char *name, uint32 model_idx);

const CRAFT_HANDLING *game_craft_handling(uint32 player_type);

extern const char *const front_view_keywords[35];
extern const char *const game_level_keywords[48];

sint32 string_table_find(const char *text, const char *const *table);

typedef struct FRONT_VIEW_COMMAND
{
    void (*no_arguments)(void);
    void (*arguments_only)(const char *const *arguments, uint32 command_idx);
    void (*arguments_count)(const char *const *arguments, uint32 command_idx, sint32 arg_count);
} FRONT_VIEW_COMMAND;

extern const FRONT_VIEW_COMMAND front_view_commands[34];

typedef struct GAME_LEVEL_COMMAND
{
    void (*no_arguments)(void);
    void (*arguments_only)(const char *const *arguments, uint32 command_idx);
} GAME_LEVEL_COMMAND;

extern const GAME_LEVEL_COMMAND *const game_level_commands;

enum
{
    SHIP_COMMAND_CAPACITY = 100,
    SHIP_PARAMETER_CAPACITY = 26
};

typedef struct SHIP_COMMAND
{
    uint32 kind, count;
    uint32 parameters[SHIP_PARAMETER_CAPACITY];
} SHIP_COMMAND;

enum
{
    TASK_LIST_CAPACITY = 20,
    TASK_LIST_LENGTH = 22,
    WAYPOINT_CAPACITY = 60
};

typedef struct SCRIPT_WAYPOINT
{
    uint32 x, y, z;
} SCRIPT_WAYPOINT;

typedef struct MISSION_BOUNDARY
{
    sint16 mode, waypoint;
    uint16 ticks;
    uint32 warning_distance, return_distance;
} MISSION_BOUNDARY;

enum
{
    SCRIPT_SHIP_COUNT = 20
};

typedef struct SCRIPT_SHIP
{
    uint32 category, speed, alternate_speed, shield, hull, sensor;
    uint16 intelligence, vel_step, turn_rate, scale, model, name_slot;
    uint16 size, destroyed, docked, spawned, task_list;
    char model_name[14];
} SCRIPT_SHIP;

extern SCRIPT_SHIP script_ships[SCRIPT_SHIP_COUNT];
extern sint16 mining_ship;

typedef struct SHIP_SCRIPT
{
    uint32 sel_ship, category_override;
    uint32 next_command, command_words;
    SHIP_COMMAND commands[SHIP_COMMAND_CAPACITY];
    uint32 sel_list, list_len;
    uint32 task_lists[TASK_LIST_CAPACITY][TASK_LIST_LENGTH];
    uint32 next_waypoint;
    SCRIPT_WAYPOINT waypoints[WAYPOINT_CAPACITY];
    MISSION_BOUNDARY boundary;
} SHIP_SCRIPT;

extern SHIP_SCRIPT ship_script;
extern uint32 game_level_token_mode;
sint32 game_lookup_script_task(const char *text);

#endif
