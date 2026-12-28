#ifndef CAMPAIGN_H
#define CAMPAIGN_H

#include "xport.h"
#include "psx.h"
#include "controller.h"
#include "configuration.h"

typedef struct RING_GLOW
{
    VECTOR offset;
    struct GAME_OBJECT *owner;
    uint32 color;
} RING_GLOW;

typedef struct TRAINING_STATE
{
    RING_GLOW glows[2];
    uint32 ring_count, ring_cursor, ring_hits, next_ring_number;
    uint32 ring_order[60], ring_crossed[60];
    uint32 active, completion, warp_finished;
    struct GAME_OBJECT *drone;
    uint32 drone_detached, pursuit_active, pursuit_stopped;
    uint32 ring_warning_frame, consecutive_lost_frames, lost_frames_since_warning;
    uint32 warning_delay, warning_frames, warning_phase;
    uint32 prev_target_count, shield_targets_initialized;
    uint32 missile_frames, missile_lock_message, missile_search_message;
    uint32 fleet_cleared, drones_cleared;
} TRAINING_STATE;

extern TRAINING_STATE training;
void training_reset(void);

typedef struct MISSION_ID
{
    uint16 chapter;
    uint16 mission;
} MISSION_ID;

typedef struct CAMPAIGN_PROGRESS
{
    char filename[18];
    MISSION_ID cur;
    MISSION_ID next;
    MISSION_ID on_failure;
    MISSION_ID on_success;
    MISSION_ID last;
    MISSION_ID checkpoint;
    uint16 result;
    uint8 chapter_flags[19];
    uint8 mission_flags[19][7];
    uint8 unlock_flags[7];
    uint32 credits_active;
} CAMPAIGN_PROGRESS;

typedef struct DISPLAY_OPTIONS
{
    uint16 view_mode, chapter_movies, messages;
} DISPLAY_OPTIONS;

typedef struct MISSION_OPTIONS
{
    uint16 loading_model, loading_variant;
    uint16 demo_from_menu, reserved;
} MISSION_OPTIONS;

extern DISPLAY_OPTIONS disp_options;
extern MISSION_OPTIONS mission_options;

/* the first 519 bytes are the little-endian CWSV payload */
typedef struct SETTINGS_RECORD
{
    MISSION_ID cur, next, checkpoint;
    PLAYER_DEFAULTS player;
    DISPLAY_OPTIONS disp;
    uint16 music, effects, voice, output;
    uint16 failure_streak;
    uint32 losses[4], credited_losses[4];
    uint32 ejections, ticks;
    MISSION_OPTIONS mission;
    CONTROLLER_BINDINGS profiles[PAD_PROFILE_COUNT];
    uint32 standard;
    sint32 pal_x, pal_y, ntsc_x, ntsc_y;
    uint32 language;
    uint8 mission_flags[19][7];
    uint8 chapter_flags[19];
    uint8 unlock_flags[7];
    char code[17];
    uint8 card_tail[4];
} SETTINGS_RECORD;

typedef struct FRONT_SETTINGS
{
    uint32 disp_choices[3], video_mode;
    uint32 choice_x[7], prompt_x, confirmation_width;
    uint32 scr_x, scr_y, confirmation_ticks, mode_accepted;
    uint16 repeat_ticks, repeat_interval, repeat_delay;
    uint32 packed[3];
    char code[17];
} FRONT_SETTINGS;

extern FRONT_SETTINGS front_settings;
extern SETTINGS_RECORD campaign_snapshot;
extern uint32 missions_since_snapshot;
void campaign_capture_settings(SETTINGS_RECORD *settings);

extern CAMPAIGN_PROGRESS campaign_progress;

#endif
