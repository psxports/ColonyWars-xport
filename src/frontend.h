#ifndef FRONTEND_H
#define FRONTEND_H

#include "xport.h"
#include "psx.h"
#include "fixed_math.h"
#include "controller.h"
#include "models.h"

typedef struct BRIEFING_MISSION
{
    const char *title;
    uint32 voice;
    uint8 model, variant;
} BRIEFING_MISSION;

typedef struct BRIEFING_MODEL
{
    const char *bundle;
    const char *description[3];
} BRIEFING_MODEL;

extern const BRIEFING_MODEL briefing_models[10];

typedef struct FRONT_MOVIE
{
    uint32 rate, start_tick, first_frame_tick;
    uint32 status, result, delay, timeouts, stutter;
    uint32 intro_requested, intro_active, intro_finished;
    sint32 prev_frame;
    uint16 src_frame;
    sint16 limit;
    uint8 clear_disp;
} FRONT_MOVIE;

typedef struct FRONT_DIAGNOSTIC
{
    PSX_RECT rect, origin, target;
    sint16 phase, tick, duration, intensity;
    sint16 text_width, text_height;
    RGBC color, start_color, end_color;
    char text[48];
} FRONT_DIAGNOSTIC;

extern FRONT_MOVIE front_movie;
extern FRONT_DIAGNOSTIC front_diagnostic;

void front_input_reset(void);

typedef struct CALIBRATION_PAIR
{
    uint8 captured;
    uint8 first_x, first_y;
    uint8 center_x, center_y;
    uint8 last_x, last_y;
} CALIBRATION_PAIR;

typedef struct FRONT_CONTROL_VIEW
{
    CONTROLLER_BINDINGS *sel_profile;
    const CONTROLLER_BINDINGS *calibrating;
    const CONTROLLER_BINDINGS *presets;
    uint32 anim_delay;
    sint32 rot_divisor;
    uint16 marker_ticks, device_type, preset, anim, diagram_offset, preset_motion;
    uint8 axis_pair, calibration_step;
    CALIBRATION_PAIR samples[2];
    uint8 device_changed, retained;
} FRONT_CONTROL_VIEW;

extern FRONT_CONTROL_VIEW front_control_view;
extern uint32 front_proj_distance;

extern const char *const *front_control_labels;

extern const char *const *front_map_labels;
extern const uint32 front_map_banks[27];

extern uint32 front_celestial_first_load;

typedef struct FRONT_DATABASE_AUDIO
{
    uint32 deadline, paused, timer, saved_effects;
} FRONT_DATABASE_AUDIO;

extern FRONT_DATABASE_AUDIO front_database_audio;

enum
{
    FRONT_MODEL_CAPACITY = MODEL_CAPACITY,
    FRONT_BOUNDS_CAPACITY = 56
};

typedef struct FRONT_MODEL_BOUNDS
{
    sint16 scale_shift, radius;
    uint32 half_extent, depth;
    sint16 minimum[3], spin_step;
    SVECTOR center;
    VECTOR t_center;
} FRONT_MODEL_BOUNDS;

enum
{
    SHIP_DETAILS_X = 195,
    SHIP_DETAILS_Y = 105,
    SHIP_LABEL_SPACING = 16
};

enum
{
    FRONT_SHIP_CAPACITY = 55,
    SHIP_FIELD_SIZE = 40
};

typedef struct FRONT_SHIP
{
    char bundle[SHIP_FIELD_SIZE];
    WORLD_VECTOR pos;
    uint32 rot[3], len;
    char len_text[SHIP_FIELD_SIZE], type[SHIP_FIELD_SIZE], name[SHIP_FIELD_SIZE];
    char role[SHIP_FIELD_SIZE], allegiance[SHIP_FIELD_SIZE];
    char cruise_speed[SHIP_FIELD_SIZE], drive_speed[SHIP_FIELD_SIZE];
    char acceleration[SHIP_FIELD_SIZE], turn_rate[SHIP_FIELD_SIZE];
    char hull[SHIP_FIELD_SIZE], shield[SHIP_FIELD_SIZE], sensor[SHIP_FIELD_SIZE];
    char hardpoints[SHIP_FIELD_SIZE], weapons_grids[SHIP_FIELD_SIZE], weapons_bays[SHIP_FIELD_SIZE];
    char primary[6][SHIP_FIELD_SIZE], secondary[6][SHIP_FIELD_SIZE];
} FRONT_SHIP;

FRONT_SHIP *front_preview_ship(uint32 ship_idx);

typedef struct FRONT_SHIP_RULE
{
    uint8 chapter, mission, model_offset, after_mission;
    uint8 voice[2];
} FRONT_SHIP_RULE;

const FRONT_SHIP_RULE *front_ship_rule(uint32 ship_idx);

typedef struct FRONT_PREVIEW_SLOT
{
    struct GAME_OBJECT *object;
    uint32 ship_idx, model_idx, spin_step;

    union
    {
        uint32 scale;
        uint32 saved_video_mode;
    };

    uint32 target_scale, scale_step, scale_x, scale_y;
    uint32 height, width;
    uint8 r, g, b;
    uint32 scr_x, scr_y;
} FRONT_PREVIEW_SLOT;

typedef struct FRONT_PREVIEW_STATE
{
    FRONT_PREVIEW_SLOT slots[2];
    uint32 vertical_scale, transition_ticks, detail_delay, comparison_delay;
    FRONT_SHIP ships[FRONT_SHIP_CAPACITY];
    const char *cfg_path;
    uint32 ship_reservation, ship_count, write_idx, decoding;
    uint32 sel_ship, loaded_ship, ship_dir;
    uint32 detail_labels[8], comparison_labels[2][7];
    uint32 detail_width[2], comparison_width;
    FRONT_MODEL_BOUNDS bounds[FRONT_BOUNDS_CAPACITY];
    MODEL_GEOMETRY preview_mesh;
    uint32 bounds_reservation, first_model;
    uint32 phase, light_fade, model_count;
    RGBC mesh_color;
    uint32 mesh_depth_offset;
    uint32 control_phase, control_speed, control_angles[5];
    uint32 prev_arrow_phase, next_arrow_phase;
    uint8 reuse_cfg;
} FRONT_PREVIEW_STATE;

extern FRONT_PREVIEW_STATE front_preview;

typedef struct FRONT_CELESTIAL_RECORD
{
    uint8 kind[4];
    char name[20], model[20];
    uint32 orbit_size, period;
    uint8 parameters[20];
    uint32 scale, children;
} FRONT_CELESTIAL_RECORD;

typedef char FRONT_CELESTIAL_RECORD_DISK_SIZE[(sizeof(FRONT_CELESTIAL_RECORD) == 80) ? 1 : -1];

typedef struct CELESTIAL_AUDIO
{
    sint32 introduction, menu_clip0, menu_clip1, unused_clip, menu_clip2;
} CELESTIAL_AUDIO;

typedef struct FRONT_CELESTIAL_CATALOG
{
    const CELESTIAL_AUDIO *system_audio, *body_audio;
    uint8 accessible[5];
    FRONT_CELESTIAL_RECORD *recs;
    const FRONT_CELESTIAL_RECORD *systems[10], *bodies[20], *cur_system, *sel_body;
    uint32 rec_count, system_count, body_count;
    char system_name[32];
} FRONT_CELESTIAL_CATALOG;

extern FRONT_CELESTIAL_CATALOG front_celestial_catalog;

typedef struct FRONT_CELESTIAL_RING
{
    SVECTOR vertices[32];
    sint32 scr_xy[32];
    uint32 depth[32];
    struct GAME_OBJECT *model_object;
    uint32 seg_count, scale, phase, phase_step, radius, packet_bank, model_match;
    const char *label;
    LINE_F2 packets[2][31][3];
} FRONT_CELESTIAL_RING;

extern FRONT_CELESTIAL_RING front_celestial_rings[20];

typedef struct FRONT_CELESTIAL_VIEW
{
    uint32 ring_count, frame_counter;
    uint16 pitch, entry_val, retain_database, preserve_overview, audio_playing, sel_ready;
} FRONT_CELESTIAL_VIEW;

extern FRONT_CELESTIAL_VIEW front_celestial_view;

extern MATRIX front_celestial_matrix;

typedef struct FRONT_HINT_LAYER
{
    uint32 requested_tex, tex, saved_mode, requested_mode, mode, text_x, fade;

    union
    {
        uint32 word;
        uint8 bytes[4];
    } color;
} FRONT_HINT_LAYER;

typedef struct FRONT_HINTS
{
    FRONT_HINT_LAYER layers[2];

    union
    {
        uint32 word;
        uint8 bytes[4];
    } color;

    uint32 duration;
    const char *const *labels;
} FRONT_HINTS;

extern FRONT_HINTS front_hints;

typedef struct FRONT_MAP_NODE FRONT_MAP_NODE;

struct FRONT_MAP_NODE
{
    FRONT_MAP_NODE *child[2], *parents[4];
    uint32 parent_count, level, kind, visits;
};

typedef struct FRONT_MAP_POSITION
{
    uint16 x, y;
} FRONT_MAP_POSITION;

typedef struct FRONT_MAP_DATA
{
    uint8 next[2];
    uint32 mission_count, ordinate, missing_child0_y_offset;
} FRONT_MAP_DATA;

extern FRONT_MAP_NODE front_map_nodes[27];
extern FRONT_MAP_POSITION front_map_node_pos[27];
extern const FRONT_MAP_DATA front_map_data[27];

typedef struct FRONT_CAMPAIGN_MAP
{
    uint32 maximum_level, selectable, all_visible, sel_node, pending_movie;
    uint8 initial_repeat, repeat_interval, repeat_ticks, complete_requested;
} FRONT_CAMPAIGN_MAP;

extern FRONT_CAMPAIGN_MAP front_campaign_map;

typedef struct FRONT_SOUND_OPTIONS
{
    const char *const *labels;
    uint32 saved[4], level[3], output_idx, text_x[3];
    uint32 prev_option, effects_changes;
} FRONT_SOUND_OPTIONS;

extern FRONT_SOUND_OPTIONS front_sound_options;

typedef struct FRONT_BAR
{
    uint16 x, y, origin, target, cur, fraction;
    uint8 color[3], label_only, stacked;
    const char *label;
} FRONT_BAR;

typedef struct FRONT_BAR_CHART
{
    uint16 count, advance_limit, duration, target_scale, scale, scale_step;
    FRONT_BAR rows[10];
} FRONT_BAR_CHART;

typedef struct FRONT_RANK_MODEL
{
    uint32 x, y, depth, angle;
    const MODEL_GEOMETRY *mesh;
} FRONT_RANK_MODEL;

typedef struct FRONT_STATISTICS
{
    MODEL_GEOMETRY rank_meshes[5];
    FRONT_RANK_MODEL rank_models[9];
    uint32 rank, rank_model_count;
    FRONT_BAR_CHART bars;
    const char *const *labels;
    uint32 visible, caption_x[3], stat_x;
} FRONT_STATISTICS;

extern FRONT_STATISTICS front_statistics;
void front_load_rank_meshes(void);

typedef struct FRONT_CONTROL_GUIDE
{
    sint16 points[6];
    const char *label;
    uint8 alignment;
} FRONT_CONTROL_GUIDE;

extern const FRONT_CONTROL_GUIDE front_control_diagram_defaults[3][32];
extern FRONT_CONTROL_GUIDE front_control_diagrams[3][32];
extern FRONT_CONTROL_GUIDE *front_control_diagram;

typedef struct FRONT_TEXT_LAYOUT
{
    uint32 x, y, color, extra_width, spaces, char_limit;
} FRONT_TEXT_LAYOUT;

typedef struct FRONT_FONT
{
    uint32 glyph[256];
    uint32 emphasis;
    uint32 bank;
} FRONT_FONT;

extern FRONT_FONT front_font;
void front_font_reset(void);

typedef struct FRONT_DESCRIPTOR
{
    uint16 opcode, x, y, action, tex, text_id, font;
    uint16 table_idx, callback_idx, width, height;
    uint16 blend, color_id, highlight_blend, highlight_color_id;
} FRONT_DESCRIPTOR;

extern const FRONT_DESCRIPTOR *const front_scr_descs[44];

typedef struct FRONT_LINK FRONT_LINK;

typedef struct FRONT_PANE_CALLBACK
{
    void (*action)(void);
    void (*receiver_action)(FRONT_LINK *pane);
    uint32 (*receiver_result)(FRONT_LINK *pane);
} FRONT_PANE_CALLBACK;

struct FRONT_LINK
{
    FRONT_LINK *next, *prev, *owner_pane, *next_pane;
    uint16 next_type, prev_type, self_type, action;
    uint16 x, y, blend, highlight_blend, phase;

    /* Byte and halfword views share the original little-endian RGBA value */
    union
    {
        uint32 word;
        uint16 half[2];
        uint8 bytes[4];
    } base_color;

    uint32 highlight_color;

    union
    {
        uint16 spr_tex;

        struct
        {
            uint16 tex, width;
        } button;

        struct
        {
            uint16 height, width;
        } rect;

        const char *text;
    } content;

    const FRONT_PANE_CALLBACK *enter, *update, *leave;
    void *private_state;
};

typedef struct FRONT_LINKS
{
    FRONT_LINK *panes, *draw_panes, *last_pane, *last_link, *sliding_pane;
    uint16 last_type;
} FRONT_LINKS;

extern FRONT_LINKS front_links;
extern const FRONT_PANE_CALLBACK front_pane_callbacks[15];

typedef struct FRONT_TEXT_PANEL
{
    uint32 x, y, width, height, font, color;
    uint32 visible_lines, line_count, line_height, scroll, line_idx;
    char **lines;
} FRONT_TEXT_PANEL;

typedef struct FRONT_CALLBACK
{
    void (*action)(void);
    uint32 (*result)(void);
} FRONT_CALLBACK;

typedef struct FRONT_CALLBACKS
{
    const FRONT_CALLBACK *enter, *idle, *update, *leave, *prev_update;
    uint8 has_enter, has_idle, has_update, has_leave, has_prev_update;
} FRONT_CALLBACKS;

typedef struct FRONT_NAV_ACTION
{
    uint8 next_scr;
    const FRONT_CALLBACK *callback;
} FRONT_NAV_ACTION;

typedef struct FRONT_NAVIGATION
{
    const uint8 *dir[4];
    const FRONT_NAV_ACTION *actions;
    uint8 back_scr;
} FRONT_NAVIGATION;

extern const FRONT_NAVIGATION front_navigation[44];
extern const FRONT_NAVIGATION *front_navigation_cur;

typedef struct FRONT_MENU_STATE
{
    char *const *strings;
    uint8 action_state[15];
    uint16 scr_action[44];
    uint8 in_pane, has_actions, has_strings;
} FRONT_MENU_STATE;

extern FRONT_MENU_STATE front_menu;

typedef struct FRONT_FLOW
{
    uint32 campaign_ended, training_prompt, entry_scr;
    uint32 skip_menu_voice, entering_main_menu;
    uint32 menu_voice_skipped, menu_voice_timer;
    uint32 chapter_movie_done, attract_requested, forced_back, result, vsync_active;
    uint16 navigation_enabled, accept_enabled, transition_pending;
    uint16 menu_transition, init_reserved, scr_changed;
    uint16 sel_action, sel_scr, closing, all_panes_closed;
    uint8 running;
} FRONT_FLOW;

typedef struct FRONT_ATTRACT
{
    uint32 cycle, demo_idx, idle_frames;
} FRONT_ATTRACT;

extern FRONT_TEXT_PANEL *front_text_panel;
extern const FRONT_CALLBACK front_scr_callbacks[114];
extern FRONT_CALLBACKS front_callbacks;
extern FRONT_FLOW front_flow;
extern FRONT_ATTRACT front_attract;

void front_draw_text_with_blend(const char *text, uint32 x, uint32 y, uint32 color, sint32 blend);
void front_draw_colored_text(const char *text, uint32 x, uint32 y, uint32 color);
void front_reset_text_emphasis(void);
uint32 front_text_width_without_brackets(const char *text);
uint32 front_scan_text_emphasis(const char *text);
uint32 front_draw_emphasized_text(const char *text, FRONT_TEXT_LAYOUT *layout);
uint32 front_draw_emphasized_text_clip_top(const char *text, FRONT_TEXT_LAYOUT *layout, sint32 trim);
uint32 front_draw_emphasized_text_clip_bottom(const char *text, FRONT_TEXT_LAYOUT *layout, sint32 height);
uint32 front_init_character_map(void);
uint32 front_text_width(const char *text);
void front_draw_text_panel(FRONT_TEXT_PANEL *panel);
void front_init_glyph_widths(void);
void front_draw_justified_text(const char *text, const FRONT_TEXT_LAYOUT *layout);
void front_draw_scaled_text(const char *text, const PSX_RECT *rect, uint32 color, uint32 blend);

#endif
