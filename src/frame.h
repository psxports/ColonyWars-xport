#ifndef FRAME_H
#define FRAME_H

#include "xport.h"
#include "psx.h"
#include "fixed_math.h"
#include "stream.h"

typedef struct FRONT_TIMING
{
    uint32 frame_counter, elapsed_seconds, origin_counter;
    uint16 field_rate;
} FRONT_TIMING;

typedef struct FRAME_BUTTONS
{
    uint32 prev;
    uint32 held;
    uint32 pressed;
} FRAME_BUTTONS;

typedef struct SCRIPT_EVENT
{
    sint16 subject, kind, voice, state;
    uint32 threshold, parameter;
    char text[265];
} SCRIPT_EVENT;

typedef struct MISSION_CONDITION
{
    uint32 (*check)(const struct MISSION_CONDITION *);
    uint32 size_filter, category, ship_id, threshold;
} MISSION_CONDITION;

typedef struct MISSION_OBJECTIVE
{
    const MISSION_CONDITION *requirements[5];
    uint32 requirement_count, chapter, mission, success;
} MISSION_OBJECTIVE;

typedef struct TRACKED_SHIP
{
    struct GAME_OBJECT *object;
    uint16 generation;
    char name[30];
    sint16 finished, destroyed, docked;
} TRACKED_SHIP;

typedef struct HUD_MESSAGE
{
    char text[120];
    uint16 ticks;
} HUD_MESSAGE;

typedef struct MISSION_STATE
{
    uint32 paused, events_locked;
    uint32 tracked_count;
    TRACKED_SHIP tracked[19];
    uint32 script_words, condition_count, objective_count;
    MISSION_CONDITION conditions[11];
    MISSION_OBJECTIVE objectives[5];
    uint16 navy_small_spawns, league_small_spawns, navy_large_spawns, league_large_spawns;
    uint32 navy_count, league_count, navy_empty_checks, league_empty_checks;
    sint16 planet_destroyed;
    uint32 script_start_frame, event_count;
    SCRIPT_EVENT events[10];
    sint16 player_lost, escape_ship, warning_stage, controls_enabled;
} MISSION_STATE;

typedef struct CREDIT_LINE
{
    char text[60];
    sint16 y, fade_in, fade_out;
    uint8 phase, font, style, spacing, active;
} CREDIT_LINE;

typedef struct CREDITS
{
    CREDIT_LINE lines[30];
    char *src;
    const char *cursor, *end;
    uint32 count, head, tail, prev_line_idx;
    uint32 line_reservation, src_reservation, lines_reservation;
    uint8 started;
} CREDITS;

typedef struct DEBRIS_PARTICLE
{
    sint16 lifetime, fade, mask;
    uint16 corners, page, clut;
    UV uv[4];
    LOCAL_VECTOR offsets[4], vel;

    union
    {
        VECTOR pos;
        uint32 coords[3];
    };
} DEBRIS_PARTICLE;

typedef struct BRIEFING_LINE
{
    char text[44];
    uint32 extra, spaces;
} BRIEFING_LINE;

typedef struct BRIEFING
{
    uint32 retained, reservation;
    uint32 count, row, y, characters;
    uint32 character_rate, character_phase;
    uint32 progress_rate, progress;
    uint32 started, frame;
    BRIEFING_LINE lines[50];
} BRIEFING;

typedef struct FRONT_BRIEFING
{
    BRIEFING page;
    uint32 model_idx, from_database, prev_mission_idx;
    uint32 auxiliary_reservation;
    uint32 heap_bytes, largest_block;
} FRONT_BRIEFING;

extern FRONT_BRIEFING front_briefing;
extern const char *mission_title;
char *briefing_load(const char *name, BRIEFING *page);
uint32 briefing_wrap(const char *text, BRIEFING *page, uint32 width, sint32 frontend);

typedef struct SCENE_STATE
{
    DEBRIS_PARTICLE debris[256];
    uint32 next_debris;
    CREDITS credits;
    BRIEFING briefing;
    STREAM_INDEX mission_sector_idx;
    uint32 incoming_alert, entry_offset_idx;
    uint32 exit_code, exit_start;
    struct GAME_OBJECT *camera_shake, *last_spawn, *script_timer;
    uint16 messages_loaded;
    struct GAME_OBJECT *radar_target;
    sint16 tick_step, boundary_paused;
    struct GAME_OBJECT *damage_task;
    uint32 scripted_camera;
    uint32 warning_frame, enemy_hit_frame, penalty_frame, penalty_side;
    uint32 show_sequence, fleet_sequence, pod_phase;
    SVECTOR pod_angles;
    uint32 formation_active, formation_model, formation_scale;
    struct GAME_OBJECT *formation_ships[7];
    uint16 escape_pod_slot;
    uint16 message_count, message_head, message_write;
    HUD_MESSAGE messages[4];
} SCENE_STATE;

sint32 radio_request_message(uint32 clip_idx, const char *text);
void hud_queue_message(const char *text);
void hud_queue_ship_message(const char *format, uint32 slot);

extern MISSION_STATE mission_state;
extern SCENE_STATE scene_state;
extern FRAME_BUTTONS frame_buttons;
extern FRONT_TIMING front_timing;
extern uint32 frame_number;
extern uint32 frame_reset_origin;

typedef enum FIELD_SERVICE
{
    FIELD_NONE,
    FIELD_FRONT,
    FIELD_STREAM,
    FIELD_LOADING
} FIELD_SERVICE;

void frame_select_renderer(void);
void frame_release_renderer(void);
void frame_set_service(FIELD_SERVICE service);
sint32 frame_advance(uint32 fields);
void scene_update_exit_request(void);

#endif
