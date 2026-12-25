#ifndef CONFIGURATION_H
#define CONFIGURATION_H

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

enum { MODEL_JUMPGATE = 1024, MODEL_WARPGATE = 1025 };

extern MODEL_INDICES model_indices;
extern uint32 god_mode;
extern uint32 gameplay_scratch;

void game_clear_model_indices(void);
void game_start_ship(uint32 ship, uint32 object);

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

void game_reset_configuration(void);
const CRAFT_HANDLING *game_craft_handling(uint32 player_type);

extern const char configuration_keyword_storage[90][21];
extern const char *const front_view_keywords[35];
extern const char *const game_config_keywords[10];
extern const char *const game_level_keywords[48];

sint32 string_table_find(const char *text, const char *const *table);

typedef struct FRONT_VIEW_COMMAND {
    uint32 (*no_arguments)(void);
    uint32 (*arguments_only)(const uint32 *arguments, uint32 first);
    uint32 (*arguments_count)(const uint32 *arguments, uint32 first, sint32 count);
} FRONT_VIEW_COMMAND;

typedef struct GAME_CONFIG_COMMAND {
    void (*no_arguments)(void);
    void (*arguments_only)(const uint32 *arguments, uint32 first);
    sint32 (*arguments_result)(const uint32 *arguments, uint32 first);
} GAME_CONFIG_COMMAND;

extern const FRONT_VIEW_COMMAND front_view_commands[34];
extern const GAME_CONFIG_COMMAND game_config_command_storage[10];
extern const GAME_CONFIG_COMMAND *const game_config_commands;

typedef struct GAME_LEVEL_COMMAND {
    void (*no_arguments)(void);
    void (*arguments_only)(const uint32 *arguments, uint32 first);
} GAME_LEVEL_COMMAND;

extern const GAME_LEVEL_COMMAND game_level_command_storage[49];
extern const GAME_LEVEL_COMMAND *const game_level_commands;
extern uint32 game_level_token_mode;

#endif
