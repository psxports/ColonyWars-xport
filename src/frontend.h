#ifndef FRONTEND_H
#define FRONTEND_H

#include "xport.h"
#include "psx.h"
#include "controller.h"
#include "models.h"

extern const char front_save_alphabet[];
void front_input_reset(void);

typedef struct CALIBRATION_PAIR
{
    uint8 captured;
    uint8 first_x, first_y;
    uint8 center_x, center_y;
    uint8 last_x, last_y;
} CALIBRATION_PAIR;

typedef struct CONTROL_AXIS_MARKER
{
    uint8 red, green, blue;
    uint16 x, y;
    sint16 texture;
    uint8 flip_x, flip_y;
} CONTROL_AXIS_MARKER;

typedef struct FRONT_CONTROL_VIEW
{
    CONTROLLER_BINDINGS *selected;
    const CONTROLLER_BINDINGS *calibrating;
    const CONTROLLER_BINDINGS *presets;
    uint32 animation_delay;
    sint32 rotation_divisor;
    uint16 marker_ticks, device_type, preset, animation, diagram_offset, preset_motion;
    uint8 axis_pair, calibration_step;
    CALIBRATION_PAIR samples[2];
    uint8 device_changed;
} FRONT_CONTROL_VIEW;

extern FRONT_CONTROL_VIEW front_control_view;
extern uint32 front_projection_distance;
void front_draw_control_axis_marker(const CONTROL_AXIS_MARKER *marker, uint32 phase);
uint32 front_prepare_control_axis_marker(CONTROL_AXIS_MARKER *marker, uint32 index);

extern const char front_control_label_storage[23][52];
extern const char *const front_control_label_text[26];
extern const char *const *front_control_labels;

extern const char front_map_label_storage[9][45];
extern const char *const front_map_label_text[9];
extern const char *const *front_map_labels;
extern const uint32 front_map_banks[27];

extern const char front_celestial_model_name_storage[35][9];
extern const char *const front_celestial_model_names[35];
extern const uint32 front_celestial_marker_colors[5];
extern uint32 front_celestial_first_load;

typedef struct FRONT_DATABASE_AUDIO {
    uint32 deadline, paused, timer, saved_effects;
} FRONT_DATABASE_AUDIO;

extern FRONT_DATABASE_AUDIO front_database_audio;

enum { FRONT_MODEL_CAPACITY = MODEL_CAPACITY, FRONT_BOUNDS_CAPACITY = 56 };

typedef struct FRONT_MODEL_BOUNDS
{
    sint16 scale_shift, radius;
    uint32 half_extent, depth;
    sint16 minimum[3], spin_step;
    SVECTOR center;
    VECTOR transformed_center;
} FRONT_MODEL_BOUNDS;

typedef struct FRONT_PREVIEW_STATE {
    FRONT_MODEL_BOUNDS bounds[FRONT_BOUNDS_CAPACITY];
    uint32 bounds_reservation, first_model;
    uint32 phase, label_fade, model_count;
    uint8 reuse_configuration;
} FRONT_PREVIEW_STATE;

extern FRONT_PREVIEW_STATE front_preview;

typedef struct FRONT_CELESTIAL_RECORD {
    uint8 kind[4];
    char name[20], model[20];
    uint32 orbit_size, period;
    uint8 parameters[20];
    uint32 scale, children;
} FRONT_CELESTIAL_RECORD;

typedef char FRONT_CELESTIAL_RECORD_DISK_SIZE[(sizeof(FRONT_CELESTIAL_RECORD) == 80) ? 1 : -1];

typedef struct FRONT_CELESTIAL_CATALOG {
    FRONT_CELESTIAL_RECORD *records;
    const FRONT_CELESTIAL_RECORD *systems[10], *bodies[20], *current_system, *selected_body;
    uint32 record_count, system_count, body_count;
    char system_name[32];
} FRONT_CELESTIAL_CATALOG;

extern FRONT_CELESTIAL_CATALOG front_celestial_catalog;

typedef struct FRONT_CELESTIAL_RING {
    SVECTOR vertices[32];
    sint32 screen_xy[32];
    uint32 depth[32];
    uint32 segment_count, guest_model, scale, phase, phase_step, radius, packet_bank, model_match;
    const char *label;
    LINE_F2 packets[2][31][3];
} FRONT_CELESTIAL_RING;

extern FRONT_CELESTIAL_RING front_celestial_rings[20];

typedef struct FRONT_CELESTIAL_VIEW {
    uint32 ring_count, frame_counter;
    uint16 pitch, entry_value, retain_database, preserve_overview, audio_playing, selected_ready;
} FRONT_CELESTIAL_VIEW;

extern FRONT_CELESTIAL_VIEW front_celestial_view;

extern MATRIX front_celestial_transform;

typedef struct FRONT_HINT_LAYER {
    uint32 requested_texture, texture, saved_mode, requested_mode, mode, text_x, fade;
    union { uint32 word; uint8 bytes[4]; } color;
} FRONT_HINT_LAYER;

typedef struct FRONT_HINTS {
    FRONT_HINT_LAYER layers[2];
    union { uint32 word; uint8 bytes[4]; } color;
    uint32 duration;
    const char *const *labels;
} FRONT_HINTS;

extern FRONT_HINTS front_hints;
extern const char front_hint_label_storage[6][9];
extern const char *const front_hint_label_text[6];

typedef struct FRONT_MAP_NODE FRONT_MAP_NODE;
struct FRONT_MAP_NODE {
    FRONT_MAP_NODE *child[2], *parents[4];
    uint32 parent_count, level, kind, visits;
};

typedef struct FRONT_MAP_POSITION {
    uint16 x, y;
} FRONT_MAP_POSITION;

typedef struct FRONT_MAP_DATA {
    uint8 next[2];
    uint32 mission_count, ordinate, missing_second_ordinate;
} FRONT_MAP_DATA;

extern FRONT_MAP_NODE front_map_nodes[27];
extern FRONT_MAP_POSITION front_map_positions[27];
extern const FRONT_MAP_DATA front_map_data[27];

typedef struct FRONT_CAMPAIGN_MAP {
    uint32 maximum_level, selectable, all_visible, selected, pending_movie;
    uint8 initial_repeat, repeat_interval, repeat_ticks, complete_requested;
} FRONT_CAMPAIGN_MAP;

extern FRONT_CAMPAIGN_MAP front_campaign_map;

typedef struct FRONT_SOUND_OPTIONS {
    const char *const *labels;
    uint32 saved[4], level[3], output_index, text_x[3];
    uint32 previous_option, effects_changes;
} FRONT_SOUND_OPTIONS;

extern FRONT_SOUND_OPTIONS front_sound_options;
extern const char front_sound_option_storage[8][14];
extern const char *const front_sound_option_text[8];

typedef struct FRONT_BAR {
    uint16 x, y, origin, target, current, fraction;
    uint8 color[3], label_only, stacked;
    const char *label;
} FRONT_BAR;

typedef struct FRONT_BAR_CHART {
    uint16 count, advance_limit, duration, target_scale, scale, scale_step;
    FRONT_BAR rows[10];
} FRONT_BAR_CHART;

typedef struct FRONT_STATISTICS {
    FRONT_BAR_CHART bars;
    const char *const *labels;
    uint32 visible, caption_x[3], value_x;
} FRONT_STATISTICS;

extern FRONT_STATISTICS front_statistics;
extern const char front_statistics_text_storage[24][29];
extern const char *const front_statistics_label_text[15];
extern const char *const front_statistics_rank_text[9];

typedef struct FRONT_CONTROL_GUIDE {
    sint16 points[6];
    const char *label;
    uint8 alignment;
} FRONT_CONTROL_GUIDE;

extern const FRONT_CONTROL_GUIDE front_control_diagram_defaults[3][32];
extern FRONT_CONTROL_GUIDE front_control_diagrams[3][32];
extern FRONT_CONTROL_GUIDE *front_control_diagram;
extern const char front_control_action_storage[16][19];
extern const char *const front_control_action_text[17];

typedef struct FRONT_FONT {
    uint32 glyph[256];
    uint32 emphasis;
    uint32 bank;
} FRONT_FONT;

extern FRONT_FONT front_font;
void front_font_reset(void);

typedef struct FRONT_DESCRIPTOR {
    uint16 opcode, x, y, action, texture, text_id, font;
    uint16 table_index, callback_index, width, height;
    uint16 blend, color_id, highlight_blend, highlight_color_id;
} FRONT_DESCRIPTOR;

extern const FRONT_DESCRIPTOR *const front_screen_descriptors[44];

typedef struct FRONT_LINK FRONT_LINK;

typedef struct FRONT_PANE_CALLBACK {
    void (*action)(void);
    void (*receiver_action)(FRONT_LINK *pane);
    uint32 (*receiver_value)(FRONT_LINK *pane);
} FRONT_PANE_CALLBACK;

typedef struct FRONT_SLIDE_STATE {
    uint32 origin[2], target[2], current[2], step[2];
} FRONT_SLIDE_STATE;

typedef struct FRONT_FADE_STATE {
    uint32 count, factor;
    uint8 **colors;
    uint8 (*saved)[4];
} FRONT_FADE_STATE;

typedef struct FRONT_MODE_STATE {
    uint32 origin_x, target[2];
    uint16 entry_status[15];
} FRONT_MODE_STATE;

struct FRONT_LINK {
    FRONT_LINK *next, *previous, *owner_pane, *next_pane;
    uint16 next_type, previous_type, self_type, action;
    uint16 x, y, blend, highlight_blend, phase;
    /* Byte and halfword views share the original little-endian RGBA value */
    union { uint32 word; uint16 half[2]; uint8 bytes[4]; } base_color;
    uint32 highlight_color;
    union { uint16 geometry[2]; const char *text; } content;
    const FRONT_PANE_CALLBACK *enter, *update, *leave;
    void *private_state;
};

typedef struct FRONT_LINKS {
    FRONT_LINK *panes, *draw_panes, *last_pane, *last_link, *sliding_pane;
    uint16 last_type;
} FRONT_LINKS;

extern FRONT_LINKS front_links;
extern const FRONT_PANE_CALLBACK front_pane_callbacks[15];

typedef struct FRONT_TEXT_PANEL {
    uint32 x, y, width, height, font, color;
    uint32 visible_lines, line_count, line_height, scroll, line_index;
    char **lines;
} FRONT_TEXT_PANEL;

typedef struct FRONT_CALLBACK {
    void (*action)(void);
    uint32 (*value)(void);
} FRONT_CALLBACK;

typedef struct FRONT_CALLBACKS {
    const FRONT_CALLBACK *enter, *idle, *update, *leave, *previous_update;
    uint8 has_enter, has_idle, has_update, has_leave, has_previous_update;
} FRONT_CALLBACKS;

typedef struct FRONT_NAV_ACTION {
    uint8 next_screen;
    const FRONT_CALLBACK *callback;
} FRONT_NAV_ACTION;

typedef struct FRONT_NAVIGATION {
    const uint8 *direction[4];
    const FRONT_NAV_ACTION *actions;
    uint8 back_screen;
} FRONT_NAVIGATION;

extern const FRONT_NAVIGATION front_navigation[44];
extern const FRONT_NAVIGATION *front_navigation_current;

typedef struct FRONT_MENU_STATE {
    uint8 action_state[15];
    uint16 screen_action[44];
    uint8 in_pane, has_actions, has_strings;
} FRONT_MENU_STATE;

extern FRONT_MENU_STATE front_menu;

typedef struct FRONT_FLOW {
    uint32 chapter_movie_done, attract_requested, forced_back, result, vsync_active;
    uint16 navigation_enabled, accept_enabled, transition_pending;
    uint16 menu_transition, init_reserved, screen_changed;
    uint16 selected_action, selected_screen, closing, all_panes_closed;
    uint8 running;
} FRONT_FLOW;

typedef struct FRONT_ATTRACT {
    uint32 cycle, demo_index, idle_frames;
} FRONT_ATTRACT;

extern FRONT_TEXT_PANEL *front_text_panel;
extern const FRONT_CALLBACK front_screen_callbacks[114];
extern FRONT_CALLBACKS front_callbacks;
extern FRONT_FLOW front_flow;
extern FRONT_ATTRACT front_attract;

void front_draw_text_native(const char *text, uint32 x, uint32 y, uint32 color, sint32 blend);
void front_draw_wide_text_native(const char *text, uint32 x, uint32 y, uint32 color);
void front_draw_colored_text_native(const char *text, uint32 x, uint32 y, uint32 color);
uint32 front_wide_text_width(uint32 text);
void front_draw_single_page_text_native(const char *text, uint32 x, uint32 y, uint32 color);
void front_scroll_text_left(FRONT_TEXT_PANEL *panel);
void front_scroll_text_right(FRONT_TEXT_PANEL *panel);
void front_scroll_text_reverse(FRONT_TEXT_PANEL *panel);
void front_reset_text_emphasis(void);
uint32 front_text_width_without_brackets(uint32 text);
uint32 front_scan_text_emphasis(uint32 text);
void front_draw_justified_text(uint32 text, uint32 layout);
uint32 front_draw_emphasized_text_native(uint32 text, uint32 *layout);
uint32 front_draw_emphasized_text_clip_top_native(uint32 text, uint32 *layout, sint32 trim);
uint32 front_draw_emphasized_text_clip_bottom_native(uint32 text, uint32 *layout, sint32 height);
uint32 front_draw_emphasized_text(uint32 text, uint32 layout);
uint32 front_draw_emphasized_text_clip_top(uint32 text, uint32 layout, sint32 trim);
uint32 front_draw_emphasized_text_clip_bottom(uint32 text, uint32 layout, sint32 height);
void front_texture_cache_idle(void);
void front_initialize_text_texture_cache(uint32 x, uint32 y, sint32 row_height);
void front_render_text_texture_cache(void);
void front_cache_text_texture(uint32 record);
uint32 front_initialize_character_map(void);
sint32 front_character_glyph(uint32 character);
uint32 front_text_width(uint32 text);
uint32 front_text_width_native(const char *text);
void front_draw_wide_text(uint32 text, uint32 x, uint32 y, uint32 color);
sint32 front_wide_character_glyph(uint32 character);
void front_draw_text_panel(FRONT_TEXT_PANEL *panel);
void front_draw_colored_text(uint32 text, uint32 x, uint32 y, uint32 color);
void front_initialize_glyph_widths(void);
void front_draw_text_clip_top(const char *text, uint32 x, uint32 y, uint32 color, uint32 trim);
void front_draw_text_clip_bottom(const char *text, uint32 x, uint32 y, uint32 color, uint32 height);
void front_draw_justified_text_native(const char *text, const uint32 *layout);
void front_draw_scaled_text_native(const char *text, const PSX_RECT *rectangle, uint32 color, uint32 blend);
void front_draw_scaled_text(uint32 text, uint32 rectangle, uint32 color, uint32 blend);

#endif
