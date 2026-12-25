#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "xport.h"

enum { PAD_PORT_COUNT = 2, PAD_AXIS_COUNT = 4, PAD_PROFILE_COUNT = 5, PAD_DEVICE_COUNT = 3, PAD_PRESET_COUNT = 6 };

typedef struct CONTROLLER_PACKET
{
    uint8 status, type;
    uint16 buttons;
    uint8 axis[PAD_AXIS_COUNT];
    uint8 extension[24];
} CONTROLLER_PACKET;

typedef struct CONTROLLER_COMMAND
{
    uint8 enabled, type, damage, reserved;
} CONTROLLER_COMMAND;

typedef struct CONTROLLER_AXIS
{
    uint8 direction, center, dead_zone, limit;
} CONTROLLER_AXIS;

typedef struct CONTROLLER_BINDINGS
{
    uint16 mask[15];
    CONTROLLER_AXIS axis[PAD_AXIS_COUNT];
    uint16 preset;
} CONTROLLER_BINDINGS;

typedef enum FLIGHT_DIRECTION
{
    CONTROL_YAW_NEGATIVE,
    CONTROL_YAW_POSITIVE,
    CONTROL_PITCH_NEGATIVE,
    CONTROL_PITCH_POSITIVE,
    CONTROL_ROLL_NEGATIVE,
    CONTROL_ROLL_POSITIVE,
    CONTROL_THRUST_POSITIVE,
    CONTROL_THRUST_NEGATIVE,
    CONTROL_DIRECTION_COUNT
} FLIGHT_DIRECTION;

typedef enum FLIGHT_ACTION
{
    CONTROL_NEXT_PRIMARY,
    CONTROL_FIRE_PRIMARY,
    CONTROL_NEXT_SECONDARY,
    CONTROL_FIRE_SECONDARY,
    CONTROL_CAMERA_FIRST,
    CONTROL_CAMERA_SECOND,
    CONTROL_ACTION_COUNT
} FLIGHT_ACTION;

typedef struct CONTROLLER_OUTPUT
{
    uint8 motion[CONTROL_DIRECTION_COUNT];
    uint8 held[CONTROL_ACTION_COUNT];
    uint8 extra;
    uint8 pressed[CONTROL_ACTION_COUNT];
} CONTROLLER_OUTPUT;

typedef struct CONTROLLER_STATE
{
    CONTROLLER_PACKET current[PAD_PORT_COUNT];
    CONTROLLER_COMMAND command[PAD_PORT_COUNT];
    CONTROLLER_OUTPUT output[PAD_PORT_COUNT];
    CONTROLLER_BINDINGS profiles[PAD_PROFILE_COUNT];
    CONTROLLER_BINDINGS *active;
    uint8 previous_type;
    uint8 disconnected;
} CONTROLLER_STATE;

enum
{
    DEMO_MAX_BYTES = 0x244C,
    DEMO_FIRST_WORD = 92,
    DEMO_PLAYBACK_COUNT = 2640,
    DEMO_RECORD_COUNT = 3600,
    DEMO_SAMPLE_CAPACITY = DEMO_MAX_BYTES / 2 - DEMO_FIRST_WORD
};

typedef struct DEMO_INPUT
{
    CONTROLLER_PACKET packet;
    CONTROLLER_BINDINGS bindings;
    uint32 mode, selection, sample_count, finished;
    uint16 sample_index;
    uint32 sample_capacity;
    uint16 samples[DEMO_SAMPLE_CAPACITY];
} DEMO_INPUT;

extern CONTROLLER_STATE controllers;
extern DEMO_INPUT demo_input;

void controller_reset(void);
sint32 pad_init_config(void);
CONTROLLER_BINDINGS *controller_profile(uint8 type);
sint32 pad_initialize(void);
uint32 pad_set_axis(sint32 axis, sint32 value, uint32 pad);
sint32 pad_scale_axis(sint32 center, sint32 dead_zone, sint32 limit, uint32 sample);
sint32 input_append_rec(uint32 value);
uint32 input_next_rec(sint32 cancel);
sint32 pad_update_replay(uint32 pad);
sint32 pad_update(uint32 pad);

#endif
