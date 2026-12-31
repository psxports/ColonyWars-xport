#ifndef CW_HD_H
#define CW_HD_H

#include "psx_gpu.h"

typedef enum RENDER_LAYER
{
    LAYER_SKY,
    LAYER_BACKGROUND,
    LAYER_EFFECT,
    LAYER_COCKPIT,
    LAYER_INTERFACE,
    LAYER_TEXT,
    LAYER_COUNT
} RENDER_LAYER;

void hd_enqueue(void *packet, RENDER_LAYER layer, sint32 depth);
void render_enqueue(uint32 *entry, void *packet, RENDER_LAYER layer);
void render_effect(uint32 *entry, void *packet, sint32 depth);
void hd_submit_screen(const DRAWENV *draw);
struct MODEL_GEOMETRY;

typedef enum HD_INSTRUMENT
{
    HD_PLAYER_PANEL,
    HD_TARGET_PANEL,
    HD_COCKPIT,
    HD_PRIMARY,
    HD_SECONDARY
} HD_INSTRUMENT;

void hd_cockpit_view(const MATRIX *rotation, const MATRIX *camera);
void hd_instrument(const struct MODEL_GEOMETRY *mesh, HD_INSTRUMENT instrument, uint32 color);
void hd_local(const struct MODEL_GEOMETRY *mesh, sint32 wire, uint32 color, const MATRIXF *transform);
void hd_forget_mesh(const struct MODEL_GEOMETRY *mesh);
sint32 hd_menu_active(void);
void hd_preview(const struct MODEL_GEOMETRY *mesh, const MATRIX *rotation, const VECTOR *position, uint32 scale, uint32 color);

struct GAME_OBJECT;
struct EFFECT;

void hd_start(void);
sint32 hd_selected(void);
void hd_reseed(void);
void hd_stop(void);
struct LOADING_MODEL;
void hd_capture_loading(const struct LOADING_MODEL *model);
void hd_begin_menu(void);
void hd_capture_sky(void);
void hd_planet_ring(const struct GAME_OBJECT *object, uint32 variant);
void hd_radar(void);
uint32 hd_radar_point(float x, float y, float z, float *screen);

typedef struct HD_POINT
{
    float x, y, z;
} HD_POINT;

HD_POINT hd_project_xyz(float x, float y, float z);
HD_POINT hd_project_vector(const SVECTOR *v);
HD_POINT hd_offset(HD_POINT p, float x, float y);
void hd_polygon(RENDER_LAYER layer, HD_POINT a, HD_POINT b, HD_POINT c, HD_POINT d);
sint32 hd_flash_depth(float z, float advance);
void hd_burst(HD_POINT center, float radius, uint32 color, sint32 ring);
void hd_sprite(HD_POINT center, float rx, float ry);
void hd_screen_points(RENDER_LAYER layer, const float *points);
float hd_project_point(const SVECTOR *p, float *screen);
void hd_star(const SVECTOR *point, uint32 color, sint32 bright);
void hd_shot(const struct EFFECT *effect, uint32 inner, uint32 outer, uint32 shift);
void hd_sun_origin(const SVECTOR *dir, sint32 x, sint32 y, float fraction);
void hd_target_origin(const struct GAME_OBJECT *object, sint32 x, sint32 y);
void hd_clear_origin(void);
void hd_trail_reset(uint32 slot);
void hd_trail_point(uint32 slot, uint32 head, uint32 channel, uint32 index, uint32 x, uint32 y, uint32 z, uint32 brightness, uint32 angle, sint32 active);
void hd_begin_step(void);
void front_enqueue(uint32 plane, void *packet);
void hd_cancel_step(void);
void hd_end_step(void);
void hd_present(float phase);
void hd_sample_sun(uint32 slot, sint32 quarter, sint32 eighth);
void hd_finish_sun(void);
void hd_capture_object(const struct GAME_OBJECT *object);
void hd_capture_tractor(const VECTOR *points, sint32 amplitude, const struct GAME_OBJECT *owner, const struct GAME_OBJECT *target);
void hd_debris_edge(const struct GAME_OBJECT *object, uint32 face, uint32 extension, uint32 color);
void hd_capture_effect(const struct EFFECT *effect);
void hd_reset_effect(const struct EFFECT *effect);
void hd_capture_warp(uint32 slot, uint32 scale, uint32 red, uint32 blue);
void hd_reset_warp(uint32 slot);
sint32 hd_active(void);

#endif
