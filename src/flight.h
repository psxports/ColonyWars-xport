#ifndef FLIGHT_H
#define FLIGHT_H

#include "xport.h"
#include "psx.h"
#include "fixed_math.h"
#include "configuration.h"

typedef struct GAME_FLIGHT_AXIS
{
    sint32 rate, view_offset;
    uint32 step, limit, decay_step;
} GAME_FLIGHT_AXIS;

enum
{
    FLIGHT_RADIAL_EXIT = 1,
    FLIGHT_DOCKING = 2,
    FLIGHT_WARP_EXIT = 3,
    FLIGHT_BEAM_IMPACT = 4,
    FLIGHT_PLANET_EFFECT = 5
};

typedef struct FLIGHT_SEQUENCE
{
    VECTOR pos, focus, dir, view_pos;
    uint32 speed, lateral_speed, follow, distance, frames;
    uint32 control_mode, player_hidden, destruction_delay;
    struct GAME_OBJECT *pod;
    struct GAME_OBJECT *subject, *target;
    WORLD_VECTOR impact;
    uint32 effect_ticks, focus_ticks;
} FLIGHT_SEQUENCE;

typedef struct FLIGHT_TARGETING
{
    struct GAME_OBJECT *sel, *linked, *hud_snapshot;
    uint32 link_distance, link_goal, link_phase;
    uint32 lock_radius, reticle_angle, hud_frames;
    uint32 center_x, center_y;
} FLIGHT_TARGETING;

typedef struct WARP_GRID
{
    uint32 state, timer, phase, active, scale_shift;
    struct GAME_OBJECT *object;
    MATRIX matrix;
    WORLD_VECTOR pos;
    SVECTOR vertices[16][16];
    uint32 vel[16][16];
} WARP_GRID;

typedef struct TRANSITION_CAMERA
{
    uint32 drifting;
    WORLD_VECTOR offset, vel;
} TRANSITION_CAMERA;

typedef struct GAME_FLIGHT
{
    WARP_GRID warp[2];
    POLY_FT4 warp_packets[2][16][15][2];
    FLIGHT_TARGETING targeting;
    FLIGHT_SEQUENCE sequence;
    uint32 craft_idx, cockpit_enabled, disable_order;
    sint16 craft_models[PLAYER_CRAFT_COUNT];
    GAME_FLIGHT_AXIS yaw, pitch, roll;
    sint32 thrust, view_thrust;
    uint32 thrust_limit, thrust_step;
    uint32 thrust_decay, afterburner_limit, afterburner_step, afterburner_decay;
    uint32 reset_only_val, prev_chord[2];
    TRANSITION_CAMERA transition_camera;
} GAME_FLIGHT;

extern GAME_FLIGHT game_flight;

void flight_reset_rates(void);
void flight_update_controls(struct GAME_OBJECT *object);

#endif
