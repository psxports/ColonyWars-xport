#ifndef FLIGHT_H
#define FLIGHT_H

#include "xport.h"

typedef struct GAME_FLIGHT_AXIS {
    sint32 rate, view_offset;
    uint32 step, limit, decay_step;
} GAME_FLIGHT_AXIS;

typedef struct GAME_FLIGHT {
    GAME_FLIGHT_AXIS yaw, pitch, roll;
    sint32 thrust, view_thrust;
    uint32 thrust_limit, thrust_step;
    uint32 thrust_decay, afterburner_limit, afterburner_step, afterburner_decay;
    uint32 reset_only_value, prev_chord[2];
} GAME_FLIGHT;

extern GAME_FLIGHT game_flight;

void game_clear_scene_resource_state(void);
void game_update_flight_controls(uint32 object);
void game_update_engine_audio(const GAME_FLIGHT *controls);

#endif
