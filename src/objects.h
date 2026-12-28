#ifndef OBJECTS_H
#define OBJECTS_H

#include "xport.h"
#include "psx.h"
#include "fixed_math.h"
#include "configuration.h"
#include "models.h"

enum
{
    OBJECT_CAPACITY = 54,
    OBJECT_CATEGORY_COUNT = 10
};

enum
{
    PLANET_CAPACITY = 7
};

typedef struct SCENE_PLANET
{
    uint32 model;
    WORLD_VECTOR pos;
    struct GAME_OBJECT *object;
    sint16 angles[3], scale, yaw_step, gradient, fixed_model;
} SCENE_PLANET;

typedef struct PLANET_SCENE
{
    SCENE_PLANET entries[PLANET_CAPACITY];
    uint32 mars, rock, iris;
} PLANET_SCENE;

extern PLANET_SCENE planets;
extern uint32 planet_count;
extern const sint32 lod_300k[];
extern const sint32 lod_25k_50k_150k[];
extern const sint32 lod_250k_500k_1000k[];
extern const uint32 planet_gradients[17][3];

typedef struct TARGET_GEOMETRY
{
    // tractor retrieval also stores its signed alignment here
    uint32 distance;
    uint32 yaw, pitch;
    uint32 base_yaw, base_pitch;
    uint32 yaw_mag, pitch_mag;
    uint32 reverse_yaw, reverse_pitch;
    uint32 reverse_yaw_mag, reverse_pitch_mag;
} TARGET_GEOMETRY;

extern TARGET_GEOMETRY target_geometry;

typedef struct OBJECT_LIST
{
    struct GAME_OBJECT *head, *tail;
} OBJECT_LIST;

enum
{
    AI_TRACKER,
    AI_MOTION,
    AI_STUN,
    AI_MOLE,
    AI_SHIELD_MISSILE,
    AI_SHIELD_TORPEDO,
    AI_PLASMA,
    AI_BURST,
    AI_DECOY,
    AI_LAUNCHER_COUNT
};

typedef struct AI_LAUNCHER_CFG
{
    uint32 cooldown, lock_frames, shot_limit, range;
    sint16 yaw_limit, pitch_limit;
} AI_LAUNCHER_CFG;

typedef struct AI_LAUNCHER
{
    const AI_LAUNCHER_CFG *profile;
    uint32 shots, tracking, last_shot, ready;
} AI_LAUNCHER;

enum
{
    AI_HULL,
    AI_REAR,
    AI_ANTISHIELD,
    AI_EMP,
    AI_KI_PLASMA,
    AI_SCATTER,
    AI_GUN_COUNT
};

typedef struct AI_BURST_TIMING
{
    uint32 shots, recovery, interval;
} AI_BURST_TIMING;

typedef struct AI_GUN_CFG
{
    uint32 count;
    AI_BURST_TIMING timing[3];
    SVECTOR mounts[3];
} AI_GUN_CFG;

typedef struct AI_GUN
{
    const AI_GUN_CFG *profile;
    const AI_BURST_TIMING *timing;
    uint32 last_shot, shots, ready;
} AI_GUN;

typedef struct AI_GRID_CFG
{
    uint16 delay, recovery, interval;
    uint8 shots;
    uint32 range;
    uint8 limit, count;
} AI_GRID_CFG;

typedef struct SHIP_LOADOUT
{
    const AI_GUN_CFG *guns[AI_GUN_COUNT];
    const AI_LAUNCHER_CFG *launchers[AI_LAUNCHER_COUNT];
    const AI_GRID_CFG *grid;
    const uint32 *link;
} SHIP_LOADOUT;

extern const SHIP_LOADOUT ship_loadouts[];

enum
{
    AI_TURRET_LIMIT = 10,
    AI_TARGET_LIMIT = 10
};

typedef struct AI_TURRET
{
    struct GAME_OBJECT *target;
    uint32 last_shot, assignment_frame;
    uint16 generation, delay, recovery, interval;
    uint8 enabled, burst_limit, shots, ready;
} AI_TURRET;

typedef struct AI_CANDIDATE
{
    struct GAME_OBJECT *object;
    uint16 generation;
    uint8 load, inactive;
} AI_CANDIDATE;

typedef struct AI_GRID
{
    const AI_GRID_CFG *profile;
    AI_TURRET turrets[AI_TURRET_LIMIT];
    AI_CANDIDATE candidates[AI_TARGET_LIMIT];
    uint32 refresh_frame;
    uint8 mode, target_count, player_load;
} AI_GRID;

typedef struct SHIP_SYSTEMS
{
    uint32 reservation;
    AI_GRID grid;
    AI_GUN guns[AI_GUN_COUNT];
    uint32 link_enabled, link_parameter, link_frame, link_ready;
    AI_LAUNCHER launchers[AI_LAUNCHER_COUNT];
} SHIP_SYSTEMS;

typedef struct OBJECT_REFERENCE
{
    struct GAME_OBJECT *object;
    uint16 generation;
} OBJECT_REFERENCE;

typedef struct SHIP_BEAM
{
    uint32 reservation;
    OBJECT_REFERENCE src, target;
    VECTOR origin, target_start, target_end, pulse;
    uint32 pulse_step, len;
    uint16 state, seg, interpolation, contact;
    sint16 damage, seg_len;
    uint32 core_color, core_edge, halo_color, halo_edge;
    uint32 core_width, halo_width;
} SHIP_BEAM;

enum
{
    FORMATION_GROUPS = 3,
    FORMATION_CAPACITY = 12
};

typedef struct FORMATION_GROUP
{
    OBJECT_REFERENCE members[FORMATION_CAPACITY];
    uint8 count;
} FORMATION_GROUP;

typedef struct FORMATION_POOL
{
    FORMATION_GROUP grps[FORMATION_GROUPS];
    OBJECT_REFERENCE pending;
    uint8 pending_grp;
} FORMATION_POOL;

extern FORMATION_POOL formations;

typedef struct SHIP_FORMATION
{
    uint32 reservation, grp_idx, prev_hit_vx;
    uint32 correction_x, correction_y, correction_z;
    OBJECT_REFERENCE leader, candidate;
    uint8 slot, phase;
} SHIP_FORMATION;

typedef struct SHIP_TASK
{
    uint32 command, counter;
} SHIP_TASK;

typedef struct SHIP_TASKS
{
    uint32 reservation;
    uint32 cur, prev;
    SHIP_TASK entries[TASK_LIST_LENGTH];
} SHIP_TASKS;

enum
{
    MAX_CARRIER_BAYS = 5
};

typedef struct CARRIER_BAY
{
    sint16 occupied;
    LOCAL_VECTOR corners[4];

    union
    {
        VECTOR center;
        uint32 midpoint[3];
    };

    union
    {
        VECTOR interior;
        uint32 inside[3];
    };

    union
    {
        VECTOR approach;
        uint32 outside[3];
    };

    union
    {
        VECTOR n;
        uint32 dir[3];
    };

    union
    {
        VECTOR retrieval;
        uint32 distant[3];
    };

    sint16 phase, progress, step, target;
} CARRIER_BAY;

typedef struct CARRIER_PROFILE
{
    uint16 count, width, divisor;
    uint16 vertices[MAX_CARRIER_BAYS][4];
} CARRIER_PROFILE;

typedef struct CARRIER_HANGAR
{
    uint32 reservation;
    sint16 count, width, divisor;
    CARRIER_BAY bays[MAX_CARRIER_BAYS];
} CARRIER_HANGAR;

// callbacks reuse the same action state across mode changes
typedef union OBJECT_ACTION
{
    struct
    {
        union
        {
            uint32 alignment_pending, attached_yaw, grid_delay, mission_changed, pod_count, range, return_distance, warp_waiting;
        };

        union
        {
            uint32 warp_distance, docking_distance, docking_roll_dir, docking_phase;
        };

        union
        {
            uint32 expand_culling_radius, warp_slot, prev_docking_roll_dir, docking_ticks;
        };

        union
        {
            uint32 approaching, docking_x;
        };

        union
        {
            uint32 shake_mag, docking_y;
        };

        union
        {
            uint32 beam_idx, spin_step, docking_z;
        };

        union
        {
            uint32 delayed_attack, launch_flags;
        };

        union
        {
            uint32 entry_glow_ticks, projectile_delay;
        };
    };

    struct
    {
        uint32 step, brightness, vertices[6];
    } fade;

    struct
    {
        uint32 vertices[6], brightness;
    } transition;

    struct
    {
        uint32 target[3], angle[3], turn_ticks, effect_ticks;
    } drift;

    struct
    {
        uint32 model_offset, rot, slot;
    } preview;

    struct
    {
        uint32 yaw, roll, lifetime;
    } pod;

    struct
    {
        uint32 identifier, frame, phase;
    } ring;

    struct
    {
        uint32 recovery_inc, accumulated;
    } sensor;

    struct
    {
        uint32 fragment_limit, spawn_threshold;
    } asteroid_spawner;

    struct
    {
        uint32 spread, count_and_threshold, base_speed;
    } belt;

    struct
    {
        uint32 yaw_step, pitch_step, roll_step;
    } asteroid;

    struct
    {
        uint32 identifier, soft_limit, hard_limit, ticks;
    } boundary;

    struct
    {
        uint32 phase, count, reset[4];
    } training;

    struct
    {
        uint32 distance, tractor_mode, waypoint_count, waypoint_arg, retain_speed, delay, baseline;
    } approach;

    struct
    {
        uint32 ship, list, remaining;
    } launch;

    struct
    {
        uint32 slot, ship, task_list, remaining, scale_shift;
    } gate;

    struct
    {
        uint32 radius, phase, scale, phase_step, distance;
    } impact;

    struct
    {
        uint32 slot, prev_distance;
    } warp;

    struct
    {
        uint32 target, cur, step;
    } roll;

    struct
    {
        uint32 angle, remaining, phase;
    } turn;

    struct
    {
        uint32 x, y, z, roll_step, yaw_step;
    } breakup;

    struct
    {
        uint32 pitch, yaw, roll, acceleration_x, acceleration_y, acceleration_z;
    } debris;

    struct
    {
        uint32 yaw_step, accumulated, gradient, model, fixed_model, strips;
    } planet;

    struct
    {
        uint32 offset_refresh_ticks, yaw_offset, pitch_offset, roll_step, roll, roll_limit;
    } tracking;

    struct
    {
        uint32 phase, timer;
    } beam;
} OBJECT_ACTION;

enum
{
    OBJECT_YAW,
    OBJECT_PITCH,
    OBJECT_ROLL
};

typedef struct OBJECT_MOTION
{
    union
    {
        VECTOR pos;
        uint32 coords[3];
    };

    VECTOR prev_pos, acceleration;
    WORLD_VECTOR vel;
    uint32 angles[3], prev_angles[3];
    uint32 desired_speed, speed, speed_step, spin;
    uint16 turn[3], fraction[3], last_turn[3];
    uint16 aim_yaw, aim_pitch, turn_rate;
} OBJECT_MOTION;

typedef struct OBJECT_CALLBACK
{
    void (*run)(struct GAME_OBJECT *);
    uint32 (*with_result)(struct GAME_OBJECT *);
    void (*without_object)(void);
} OBJECT_CALLBACK;

uint32 object_invoke(OBJECT_CALLBACK callback, struct GAME_OBJECT *object);

struct EFFECT;
typedef void (*OBJECT_HIT)(struct GAME_OBJECT *, VECTOR *, VECTOR *, struct GAME_OBJECT *, struct EFFECT *, uint32, DAMAGE_SOURCE);

typedef struct TRACTOR_BEAM
{
    uint32 reservation;
    WORLD_VECTOR waypoint;
    VECTOR src_offset, target_offset;
    uint32 range, distance;
    OBJECT_REFERENCE target;
    uint16 pulling;
    OBJECT_CALLBACK saved_update;
    OBJECT_CALLBACK saved_draw;
    OBJECT_HIT saved_hit;
} TRACTOR_BEAM;

typedef struct NEARBY_SHIP
{
    struct GAME_OBJECT *object;
    uint32 reservation, distance;
    uint16 yaw, pitch, refresh_ticks;
} NEARBY_SHIP;

typedef struct MANEUVER_TRACKING
{
    uint32 reservation, roll_ticks;
    uint16 reverse_yaw, reverse_pitch, offset_ticks, refresh_ticks;
    uint16 bias, bias_ticks, prev_bias;
} MANEUVER_TRACKING;

typedef struct ATTACK_RUN
{
    WORLD_VECTOR start, end;
} ATTACK_RUN;

typedef struct ATTACK_RUNS
{
    uint32 reservation, valid_mask;
    ATTACK_RUN routes[10];
} ATTACK_RUNS;

typedef struct COMBAT_CONTROL
{
    uint32 reservation;
    uint8 mode, alternate;
    uint16 turn_choice, turn_ticks, mode_ticks;
    uint32 prev_mode, boost_ticks;
    WORLD_VECTOR waypoint;
    uint32 prev_distance;
    WORLD_VECTOR attack_points[2];
    uint32 attack_distance;
} COMBAT_CONTROL;

typedef struct ENGINE_PROFILE
{
    ENGINE_ANCHOR anchor;
    uint32 secondary_color, primary_color, offset;
} ENGINE_PROFILE;

typedef struct ENGINE_EFFECT
{
    uint32 reservation;
    SVECTOR pos;
    uint32 width, len, intensity;
    uint32 secondary_color, primary_color, offset;
} ENGINE_EFFECT;

typedef struct GAME_OBJECT
{
    COMBAT_CONTROL control;
    ATTACK_RUNS attack_runs;
    ENGINE_EFFECT engines[4];
    CARRIER_HANGAR hangar;
    CARRIER_BAY *docking_bay, *action_bay;

    union
    {
        VECTOR task_offset;
        uint32 task_coords[3];
    };

    MANEUVER_TRACKING tracking;

    union
    {
        uint16 belt_angles[3];
        uint16 drift_step[3];
        uint16 docking_dir[3];
    };

    NEARBY_SHIP nearby;
    uint32 target_distance, shield, hull, player_damage_limit, attributed_damage, sensor;
    uint16 intelligence, disable_capable, disable_mode, name_bound;
    uint8 sensor_damage_ticks, radio_variant;
    uint32 kind, identifier, spawn_frame;
    DAMAGE_SOURCE damage_src;
    OBJECT_MOTION motion;
    TRACTOR_BEAM tractor;
    OBJECT_HIT on_hit;
    OBJECT_CALLBACK update, maneuver, completion, engage, on_contact;
    OBJECT_CALLBACK draw, draw_prims, remove, on_death, update_weapons;
    MATRIX rot, col_matrix;

    union
    {
        uint32 action_state;
        uint32 fragment_idx;
    };

    uint32 age_start_frame, action_timer, col_mode;
    OBJECT_ACTION action;
    SHIP_BEAM beam;
    OBJECT_RENDER render;
    uint32 flags;
    SHIP_TASKS tasks;

    union
    {
        uint32 task_list;
        uint32 link_cooldown;
    };

    uint32 model_idx, imported;
    const struct MODEL_GEOMETRY *mesh;
    uint8 detail_level, visible;
    const sint32 *lod_distances, *entry_lod_distances;

    union
    {
        uint32 draw_distance;
        uint32 stationary_ticks;
    };
    struct GAME_OBJECT *prev, *next;
    struct GAME_OBJECT *category_prev, *category_next;
    uint8 category, update_interval, update_ticks;
    uint8 helpers, pods_released, pods_recovered, formation_mode;
    uint8 hit_by_player, pending_pods, training_hit;
    SHIP_FORMATION formation;
    uint16 damage_taken, generation, normalization_ticks;
    sint16 name_slot;
    sint16 scr_x, scr_y;
    sint32 scr_depth;
    OBJECT_REFERENCE src, task_target, target, prev_target;
    OBJECT_REFERENCE beam_target, contact, prev_contact;
    OBJECT_REFERENCE incoming, attacker, hit_src;
    struct GAME_OBJECT *next_part;
    SVECTOR hit_vel;
    struct ATTACHED_LIGHT *lights;
    SHIP_SYSTEMS systems;
} GAME_OBJECT;

typedef struct OBJECT_POOL
{
    GAME_OBJECT slots[OBJECT_CAPACITY];
    OBJECT_LIST categories[OBJECT_CATEGORY_COUNT];
    GAME_OBJECT *player, *player_view;
    GAME_OBJECT *active_head, *active_tail, *free_head;
    GAME_OBJECT *pending[OBJECT_CAPACITY];
    uint32 pending_count, allocated;
    uint16 next_generation;
    sint16 player_side;
} OBJECT_POOL;

extern OBJECT_POOL object_pool;
GAME_OBJECT *object_lookup(uint32 category);
uint32 object_init_pool(void);
GAME_OBJECT *object_list_prepend(GAME_OBJECT *object, uint32 category);
uint32 object_list_remove(GAME_OBJECT *object, uint32 category);
uint32 object_flush_removed(void);
uint32 object_remove_all(void);
void object_noop(void);
GAME_OBJECT *front_create_model_object(sint32 model_idx, uint32 x, uint32 y, uint32 z, uint32 type);
GAME_OBJECT *object_create(uint32 model_idx, uint32 x, uint32 y, uint32 z, uint32 kind);
uint32 object_mark_for_removal(GAME_OBJECT *object);

#endif
