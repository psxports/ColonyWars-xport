#include <stdlib.h>
#include <stdio.h>

#include "game_functions.h"
#include "hd.h"

LIGHTING lighting;
SCENE_SUN scene_suns[SCENE_SUN_CAPACITY];
sint16 scene_sun_count;

uint32 light_set_angles(sint32 idx, uint32 r, uint32 g, uint32 b, uint32 azimuth, uint32 elevation)
{
    MATRIX light_matrix;
    MATRIX color_matrix;
    sint32 horizontal;
    sint32 forward;
    sint32 vertical;
    sint16 negative_horizontal;
    sint16 negative_forward;
    uint32 row, slot_offset;
    FUNCTION_MARKER(0x80022BD8, "SLUS_005.43");
    lighting.srcs[(uint32)idx].enabled = 1;
    ReadLightMatrix(&light_matrix);
    ReadColorMatrix(&color_matrix);
    horizontal = math_scale_sin(4095, azimuth);
    horizontal = math_scale_cos(horizontal, elevation);
    forward = math_scale_cos(4095, azimuth);
    forward = math_scale_cos(forward, elevation);
    vertical = math_scale_sin(4095, elevation);
    if (idx >= 0 && idx < 3)
    {
        row = idx;
        negative_horizontal = (sint16)(0u - horizontal);
        negative_forward = (sint16)(0u - forward);
        light_matrix.m[row][1] = (sint16)vertical;
        lighting.dir_matrix.m[row][1] = (sint16)((uint32)vertical);
        light_matrix.m[row][0] = negative_horizontal;
        light_matrix.m[row][2] = negative_forward;
        lighting.dir_matrix.m[row][0] = (sint16)((uint16)negative_horizontal);
        lighting.dir_matrix.m[row][2] = (sint16)((uint16)negative_forward);
        color_matrix.m[0][row] = (sint16)((sint32)(r << 12) / 255);
        color_matrix.m[1][row] = (sint16)((sint32)(g << 12) / 255);
        color_matrix.m[2][row] = (sint16)((sint32)(b << 12) / 255);
    }
    SetLightMatrix(&light_matrix);
    SetColorMatrix(&color_matrix);
    slot_offset = (uint32)idx << 2;
    lighting.srcs[(uint32)idx].color[0] = (uint8)r;
    lighting.srcs[(uint32)idx].color[1] = (uint8)g;
    lighting.srcs[(uint32)idx].color[2] = (uint8)b;
    return slot_offset;
}

uint32 light_set_dir(uint32 idx, uint32 x, uint32 y, uint32 z)
{
    uint32 sq_len;
    sint32 len;
    uint32 nx;
    uint32 ny;
    uint32 nz;
    uint32 row_offset;
    FUNCTION_MARKER(0x80022EE4, "SLUS_005.43");
    ReadLightMatrix(&lighting.matrix);
    sq_len = x * x + y * y + z * z;
    lighting.srcs[idx].enabled = 1;
    len = SquareRoot0((sint32)sq_len);
    if (!len)
        len = 4096;
    nx = (sint32)(x << 12) / len;
    ny = (sint32)(y << 12) / len;
    nz = (sint32)(z << 12) / len;
    row_offset = ((idx << 1) + idx) << 1;
    lighting.matrix.m[idx][0] = (sint16)(0 - nx);
    lighting.matrix.m[idx][1] = (sint16)(0 - ny);
    lighting.matrix.m[idx][2] = (sint16)(0 - nz);
    lighting.dir_matrix.m[idx][0] = (sint16)(0 - nx);
    lighting.dir_matrix.m[idx][1] = (sint16)(0 - ny);
    lighting.dir_matrix.m[idx][2] = (sint16)(0 - nz);
    SetLightMatrix(&lighting.matrix);
    return row_offset;
}

uint32 light_set_color(uint32 idx, uint32 r, uint32 g, uint32 b)
{
    MATRIX matrix;
    sint32 scaled_b;
    FUNCTION_MARKER(0x8002309C, "SLUS_005.43");
    ReadColorMatrix(&matrix);
    matrix.m[0][idx] = (sint16)((sint32)(r << 12) / 255);
    matrix.m[1][idx] = (sint16)((sint32)(g << 12) / 255);
    scaled_b = (sint32)(b << 12) / 255;
    matrix.m[2][idx] = (sint16)scaled_b;
    SetColorMatrix(&matrix);
    lighting.srcs[idx].color[0] = (uint8)r;
    lighting.srcs[idx].color[1] = (uint8)g;
    lighting.srcs[idx].color[2] = (uint8)b;
    return scaled_b;
}

uint32 light_set_scaled_color(uint32 idx, uint32 r, uint32 g, uint32 b)
{
    MATRIX matrix;
    sint32 scaled_b;
    FUNCTION_MARKER(0x80023198, "SLUS_005.43");
    ReadColorMatrix(&matrix);
    matrix.m[0][idx] = (sint16)((sint32)(r << 12) / 255);
    matrix.m[1][idx] = (sint16)((sint32)(g << 12) / 255);
    scaled_b = (sint32)(b << 12) / 255;
    matrix.m[2][idx] = (sint16)scaled_b;
    SetColorMatrix(&matrix);
    return scaled_b;
}

uint32 light_scale_scene(uint32 scale)
{
    uint32 background_r;
    uint32 idx;
    FUNCTION_MARKER(0x80023288, "SLUS_005.43");
    background_r = lighting.background[0];
    FUNCTION_MARKER(0x80023290, "SLUS_005.43");
    background_r *= scale;
    SetBackColor((sint32)background_r >> 8, (sint32)(lighting.background[1] * scale) >> 8, (sint32)(lighting.background[2] * scale) >> 8);
    for (idx = 0; idx < 3; ++idx)
    {
        if (lighting.srcs[idx].enabled)
        {
            light_set_scaled_color(idx, (uint32)((sint32)(lighting.srcs[idx].color[0] * scale) >> 8), (uint32)((sint32)(lighting.srcs[idx].color[1] * scale) >> 8), (uint32)((sint32)(lighting.srcs[idx].color[2] * scale) >> 8));
        }
    }
    return 0;
}

void light_init_default_sun(void)
{
    FUNCTION_MARKER(0x80092EEC, "GAME.OVL");
    if (scene_sun_count != 0)
        return;
    scene_suns[0].dir.vx = (sint16)0xF000;
    scene_suns[0].pos.vx = 0xFFFFF000;
    scene_suns[0].radius = (sint16)0x40;
    scene_suns[0].dir.vy = (sint16)0;
    scene_suns[0].pos.vy = 0;
    scene_suns[0].dir.vz = (sint16)0;
    scene_suns[0].pos.vz = 0;
    scene_suns[0].mode = (sint16)0;
    scene_sun_count = 1;
}

void light_refresh_scene(void)
{
    MATRIX matrix;
    static const uint8 backgrounds[5][3] = {
        {96, 48, 48},
        {64, 32, 64},
        {16, 64, 64},
        {48, 48, 48},
        {55, 55, 80},
    };
    static const uint8 sun_colors[3][3] = {
        {255, 224, 128},
        {255, 128, 128},
        {255, 48,  255},
    };
    const uint8 *color;
    uint32 g, b, sun_idx, row, column;
    sint32 chapter, sun_count, mode;
    FUNCTION_MARKER(0x80092F5C, "GAME.OVL");
    chapter = (sint16)campaign_progress.cur.chapter;
    lighting.srcs[0].enabled = 0;
    lighting.srcs[1].enabled = 0;
    lighting.srcs[2].enabled = 0;
    if ((uint32)chapter <= 2)
        color = backgrounds[0];
    else if ((uint32)chapter <= 4)
        color = backgrounds[1];
    else if ((uint32)chapter <= 8)
        color = backgrounds[2];
    else if ((uint32)chapter <= 12)
        color = backgrounds[3];
    else
        color = backgrounds[4];
    SetBackColor(color[0], color[1], color[2]);
    g = color[1];
    b = color[2];
    lighting.background[0] = color[0];
    lighting.background[1] = ((uint8)g);
    lighting.background[2] = ((uint8)b);
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            matrix.m[row][column] = row == column ? ONE : 0;
        }
    }
    SetLightMatrix(&matrix);
    sun_count = scene_sun_count;
    sun_idx = 0;
    while ((sint32)sun_idx < sun_count && sun_idx < 3)
    {
        mode = scene_suns[sun_idx].mode;
        color = mode == 2 ? sun_colors[1] : (mode == 3 ? sun_colors[2] : sun_colors[0]);
        light_set_color(sun_idx, color[0], color[1], color[2]);
        light_set_dir(sun_idx, -scene_suns[sun_idx].dir.vx, -scene_suns[sun_idx].dir.vy, -scene_suns[sun_idx].dir.vz);
        sun_count = scene_sun_count;
        ++sun_idx;
    }
    render_set_clear_color(0, 0, 0);
}

static uint32 light_sample_sun(SCENE_SUN *sun, sint32 quarter, sint32 eighth)
{
    uint32 blocked_samples = 0, i, sample_offset, sample_y;
    if (hd_active())
    {
        hd_sample_sun((uint32)(sun - scene_suns), quarter, eighth);
        return 0;
    }

    for (i = 0; i < 16; ++i)
    {
        if ((sun->samples[i] & 0x7FFF) != 0x7FFF)
            ++blocked_samples;
    }
    for (i = 0; i < 16; ++i)
    {
        PSX_RECT *rect = &sun->rects[i];
        rect->w = 1;
        rect->h = 1;
        sample_offset = quarter * (uint32)rsin((sint32)(i * 256));
        rect->x = (sint16)(sun->scr_x + ((sint32)sample_offset >> 12));
        sample_offset = eighth * (uint32)rcos((sint32)(i * 256));
        sample_y = sun->scr_y + ((sint32)sample_offset >> 12);
        rect->y = (sint16)sample_y;
        if ((uint32)((uint16)rect->x) < 512 && (sample_y & 0xFFFF) < 256)
        {
            if (render_state.active == &render_state.buffers[0])
                rect->y = (sint16)(sample_y + 256);
            StoreImage(rect, &sun->samples[i]);
        }
    }
    return blocked_samples;
}

static sint32 light_project_sun(SCENE_SUN *sun, sint32 *scr, sint32 *proj, sint32 *flags)
{
    if (!hd_active())
        return RotTransPers(&sun->dir, scr, proj, flags);
    const SVECTOR *p = &sun->dir;
    float screen[2];
    float depth = hd_project_point(p, screen);
    if (!depth)
        return 0;
    float x = screen[0], y = screen[1];
    // packet coordinates only provide the local origin for the float draw
    *scr = (sint32)((uint16)(sint32)x | ((uint32)(sint32)y << 16));
    hd_sun_origin(p, (sint32)x, (sint32)y, 0);
    return (sint32)(depth * 0.25f);
}

static void light_draw_flare_rings(const SCENE_SUN *sun, sint32 sx, sint32 sy, uint32 dx, uint32 dy, sint32 eighth_dx, sint32 eighth_dy, uint32 ring_color, uint32 edge_color)
{
    sint32 offset_x[8], offset_y[8];
    uint32 i, triple_x, triple_y, nine_x, nine_y;
    const sint32 ring_radii[8] = {10, 16, 8, 48, 32, 64, 32, 16};

    triple_x = (uint32)eighth_dx * 3;
    triple_y = (uint32)eighth_dy * 3;
    nine_x = (uint32)eighth_dx * 9;
    nine_y = (uint32)eighth_dy * 9;
    offset_x[0] = (sint32)dx >> 11;
    offset_y[0] = (sint32)dy >> 11;
    offset_x[1] = (sint32)triple_x >> 8;
    offset_y[1] = (sint32)triple_y >> 8;
    offset_x[2] = eighth_dx >> 6;
    offset_y[2] = eighth_dy >> 6;
    offset_x[3] = (sint32)triple_x >> 7;
    offset_y[3] = (sint32)triple_y >> 7;
    offset_x[4] = (sint32)nine_x >> 8;
    offset_y[4] = (sint32)nine_y >> 8;
    offset_x[5] = (sint32)triple_x >> 6;
    offset_y[5] = (sint32)triple_y >> 6;
    offset_x[6] = eighth_dx >> 4;
    offset_y[6] = eighth_dy >> 4;
    offset_x[7] = (sint32)nine_x >> 7;
    offset_y[7] = (sint32)nine_y >> 7;
    for (i = 0; i < 8; ++i)
    {
        if (hd_active())
        {
            static const float fractions[] = {0.125f, 0.375f, 0.5f, 0.75f, 1.125f, 1.5f, 2.0f, 2.25f};
            hd_sun_origin(&sun->dir, sx, sy, fractions[i]);
            glow_draw_proj_ring(sx, sy, ring_radii[i], ring_color, edge_color);
            continue;
        }
        glow_draw_proj_ring((sint32)((uint32)sx + (uint32)offset_x[i]), (sint32)((uint32)sy + (uint32)offset_y[i]), ring_radii[i], ring_color, edge_color);
    }
}

static void light_draw_amber_sun(SCENE_SUN *sun)
{
    sint32 scr, proj, flags, radius, quarter, eighth, half, sx, sy, brightness = 255;
    sint32 attenuation, eighth_dx, eighth_dy;
    uint32 blocked_samples, scaled_brightness;
    uint32 dx, dy, parity;
    FUNCTION_MARKER(0x8008D410, "GAME.OVL");
    radius = sun->radius;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    quarter = radius >> 2;
    eighth = radius >> 3;
    if (light_project_sun(sun, &scr, &proj, &flags) != 0)
    {
        half = radius >> 1;
        sx = (sint16)(uint32)scr;
        sy = (sint16)((uint32)scr >> 16);
        if ((sint32)((uint32)sun->radius) < 80)
        {
            glow_draw_proj(sx, sy, half, 0xFFFFFF, 0);
            glow_draw_proj(sx, sy, (sint32)((uint32)half + (uint32)eighth), 0xFFFFFF, 0);
            glow_draw_proj(sx, sy, (sint32)((uint32)half + (uint32)quarter), 0xA0FF, 0);
        }
        blocked_samples = light_sample_sun(sun, quarter, eighth);
        brightness = 255 - blocked_samples * 15;
        sx = (sint16)(uint32)scr;
        sun->scr_x = sx;
        parity = frame_number & 1;
        sy = (sint16)((uint32)scr >> 16);
        sun->scr_y = sy;
        if (blocked_samples == 16)
            return;
        if (sun->radius < 80)
        {
            glow_draw_proj_ring(sx, sy, (sint32)(radius + parity), brightness + ((uint32)brightness << 8), 0);
            glow_draw_proj_ring(sx, sy, (sint32)((uint32)radius + (uint32)(radius >> 1) + parity), brightness, 0);
        }
    }
    if ((uint32)light_project_sun(sun, &scr, &proj, &flags) < 64)
        return;
    sx = (sint16)(uint32)scr;
    sy = (sint16)((uint32)scr >> 16);
    dx = (256 - (uint32)sx) << 8;
    dy = (120 - (uint32)sy) << 8;
    eighth_dx = (sint32)dx >> 3;
    eighth_dy = (sint32)dy >> 3;
    attenuation = 255 - (SquareRoot0((sint32)((uint32)eighth_dx * (uint32)eighth_dx + (uint32)eighth_dy * (uint32)eighth_dy)) >> 6);
    brightness = (sint32)((uint32)brightness * (uint32)attenuation) >> 8;
    if (brightness < 0)
        brightness = 0;
    if (brightness >= 256)
        brightness = 255;
    scaled_brightness = (uint32)brightness << 4;
    light_draw_flare_rings(sun, sx, sy, dx, dy, eighth_dx, eighth_dy, (scaled_brightness >> 8) + (scaled_brightness & 0xFF00) + ((uint32)brightness << 12 & 0xFF0000), scaled_brightness >> 8);
}

static void light_draw_r_sun(SCENE_SUN *sun)
{
    sint32 scr, proj, flags, radius, quarter, eighth, half, sx, sy, brightness = 255;
    sint32 attenuation, eighth_dx, eighth_dy;
    uint32 blocked_samples, scaled_gb, scaled_brightness;
    uint32 dx, dy, parity;
    FUNCTION_MARKER(0x8008D9B8, "GAME.OVL");
    radius = sun->radius;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    quarter = radius >> 2;
    eighth = radius >> 3;
    if (light_project_sun(sun, &scr, &proj, &flags) != 0)
    {
        half = radius >> 1;
        sx = (sint16)(uint32)scr;
        sy = (sint16)((uint32)scr >> 16);
        if ((sint32)((uint32)sun->radius) < 80)
        {
            glow_draw_proj(sx, sy, half, 0xFFFFFF, 0);
            glow_draw_proj(sx, sy, (sint32)((uint32)half + (uint32)eighth), 0xFFFFFF, 0);
            glow_draw_proj(sx, sy, (sint32)((uint32)half + (uint32)quarter), 0xFF, 0);
        }
        blocked_samples = light_sample_sun(sun, quarter, eighth);
        brightness = 255 - blocked_samples * 15;
        sx = (sint16)(uint32)scr;
        sun->scr_x = sx;
        parity = frame_number & 1;
        sy = (sint16)((uint32)scr >> 16);
        sun->scr_y = sy;
        if (blocked_samples == 16)
            return;
        if (sun->radius < 80)
        {
            glow_draw_proj_ring(sx, sy, (sint32)(radius + parity), brightness, 0);
            glow_draw_proj_ring(sx, sy, (sint32)((uint32)radius + (uint32)(radius >> 1) + parity), brightness, 0);
        }
    }
    if ((uint32)light_project_sun(sun, &scr, &proj, &flags) < 64)
        return;
    sx = (sint16)(uint32)scr;
    sy = (sint16)((uint32)scr >> 16);
    dx = (256 - (uint32)sx) << 8;
    dy = (120 - (uint32)sy) << 8;
    eighth_dx = (sint32)dx >> 3;
    eighth_dy = (sint32)dy >> 3;
    attenuation = 255 - (SquareRoot0((sint32)((uint32)eighth_dx * (uint32)eighth_dx + (uint32)eighth_dy * (uint32)eighth_dy)) >> 6);
    brightness = (sint32)((uint32)brightness * (uint32)attenuation) >> 8;
    if (brightness < 0)
        brightness = 0;
    if (brightness >= 256)
        brightness = 255;
    scaled_brightness = (uint32)brightness << 4;
    scaled_gb = (uint32)brightness * 5;
    light_draw_flare_rings(sun, sx, sy, dx, dy, eighth_dx, eighth_dy, (scaled_brightness >> 8) + (scaled_gb & 0xFF00) + (scaled_gb << 8 & 0xFF0000), scaled_brightness >> 8);
}

static void light_draw_violet_sun(SCENE_SUN *sun)
{
    sint32 scr, proj, flags, radius, quarter, eighth, half, sx, sy, brightness = 255;
    sint32 attenuation, eighth_dx, eighth_dy;
    uint32 blocked_samples, scaled_brightness;
    uint32 dx, dy, parity;
    FUNCTION_MARKER(0x8008DF64, "GAME.OVL");
    radius = sun->radius;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    quarter = radius >> 2;
    eighth = radius >> 3;
    if (light_project_sun(sun, &scr, &proj, &flags) != 0)
    {
        half = radius >> 1;
        sx = (sint16)(uint32)scr;
        sy = (sint16)((uint32)scr >> 16);
        if ((sint32)((uint32)sun->radius) < 80)
        {
            glow_draw_proj(sx, sy, half, 0xFFFFFF, 0);
            glow_draw_proj(sx, sy, (sint32)((uint32)half + (uint32)eighth), 0xFFFFFF, 0);
            glow_draw_proj(sx, sy, (sint32)((uint32)half + (uint32)quarter), 0xFF00FF, 0);
        }
        blocked_samples = light_sample_sun(sun, quarter, eighth);
        brightness = 255 - blocked_samples * 15;
        sx = (sint16)(uint32)scr;
        sun->scr_x = sx;
        parity = frame_number & 1;
        sy = (sint16)((uint32)scr >> 16);
        sun->scr_y = sy;
        if (blocked_samples == 16)
            return;
        if (sun->radius < 80)
        {
            glow_draw_proj_ring(sx, sy, (sint32)(radius + parity), brightness, 0);
            glow_draw_proj_ring(sx, sy, (sint32)((uint32)radius + (uint32)(radius >> 1) + parity), brightness + ((uint32)brightness << 16), 0);
        }
    }
    if ((uint32)light_project_sun(sun, &scr, &proj, &flags) < 64)
        return;
    sx = (sint16)(uint32)scr;
    sy = (sint16)((uint32)scr >> 16);
    dx = (256 - (uint32)sx) << 8;
    dy = (120 - (uint32)sy) << 8;
    eighth_dx = (sint32)dx >> 3;
    eighth_dy = (sint32)dy >> 3;
    attenuation = 255 - (SquareRoot0((sint32)((uint32)eighth_dx * (uint32)eighth_dx + (uint32)eighth_dy * (uint32)eighth_dy)) >> 6);
    brightness = (sint32)((uint32)brightness * (uint32)attenuation) >> 8;
    if (brightness < 0)
        brightness = 0;
    if (brightness >= 256)
        brightness = 255;
    scaled_brightness = (uint32)brightness << 4;
    light_draw_flare_rings(sun, sx, sy, dx, dy, eighth_dx, eighth_dy, (scaled_brightness >> 8) + ((scaled_brightness >> 8) << 8) + ((scaled_brightness >> 8) << 16), (scaled_brightness >> 8) + ((scaled_brightness >> 8) << 16));
}

void light_draw_sun(SCENE_SUN *sun)
{
    FUNCTION_MARKER(0x8008E510, "GAME.OVL");
    if (sun->mode == 2)
        light_draw_r_sun(sun);
    else if (sun->mode == 3)
        light_draw_violet_sun(sun);
    else
        light_draw_amber_sun(sun);
    hd_clear_origin();
    hd_finish_sun();
}

enum
{
    ATTACHED_LIGHT_CAPACITY = 64
};

typedef struct ATTACHED_LIGHT
{
    VECTOR offset;
    GAME_OBJECT *owner;
    uint32 phase, period, color;
    struct ATTACHED_LIGHT *next;
} ATTACHED_LIGHT;

static ATTACHED_LIGHT attached_lights[ATTACHED_LIGHT_CAPACITY];
static uint32 attached_light_count;

static ATTACHED_LIGHT *light_append(GAME_OBJECT *object, uint32 color, uint32 period, uint32 phase)
{
    ATTACHED_LIGHT **tail;
    ATTACHED_LIGHT *light;
    if (attached_light_count >= ATTACHED_LIGHT_CAPACITY)
    {
#ifndef NDEBUG
        printf("run out of lights!\n");
#endif
        return NULL;
    }
    tail = &object->lights;
    while (*tail)
    {
        tail = &(*tail)->next;
    }
    light = &attached_lights[attached_light_count++];
    light->owner = object;
    light->phase = phase;
    light->period = period;
    light->color = color;
    light->next = NULL;
    *tail = light;
    return light;
}

void light_reset_pool(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x8008CCA4, "GAME.OVL");
    attached_light_count = 0;
    for (slot = 0; slot < ATTACHED_LIGHT_CAPACITY; ++slot)
    {
        attached_lights[slot].owner = 0;
        attached_lights[slot].next = NULL;
    }
}

void light_attach_vertex(GAME_OBJECT *object, uint32 vertex_idx, uint32 color, uint32 period, uint32 phase)
{
    const MODEL_GEOMETRY *geometry;
    ATTACHED_LIGHT *light;
    const SVECTOR *vertex_pos;
    uint32 scale_shift;
    sint32 x, y, z;
    FUNCTION_MARKER(0x8008CCEC, "GAME.OVL");
    light = light_append(object, color, period, phase);
    if (!light)
        return;
    geometry = object->mesh;
    if (!geometry || vertex_idx >= geometry->vertex_count)
        abort();
    vertex_pos = &geometry->vertices[vertex_idx];
    scale_shift = object->render.scale_shift;
    x = vertex_pos->vx;
    y = vertex_pos->vy;
    z = vertex_pos->vz;
    if ((sint32)scale_shift > 0)
    {
        scale_shift &= 31;
        light->offset.vx = (uint32)x << scale_shift;
        light->offset.vy = (uint32)y << scale_shift;
        light->offset.vz = (uint32)z << scale_shift;
    }
    else
    {
        scale_shift = (0 - scale_shift) & 31;
        light->offset.vx = x >> scale_shift;
        light->offset.vy = y >> scale_shift;
        light->offset.vz = z >> scale_shift;
    }
}

void light_attach_pos(GAME_OBJECT *object, const VECTOR *pos, uint32 color, uint32 period, uint32 phase)
{
    VECTOR relative;
    ATTACHED_LIGHT *light;
    FUNCTION_MARKER(0x8008CF24, "GAME.OVL");
    light = light_append(object, color, period, phase);
    if (!light)
        return;
    relative.vx = pos->vx - object->motion.coords[0];
    relative.vy = pos->vy - object->motion.coords[1];
    relative.vz = pos->vz - object->motion.coords[2];
    matrix_apply_transposed(&object->rot, &relative, &light->offset);
}

void light_draw_attached(void)
{
    VECTOR relative_pos;
    SVECTOR point;
    sint32 scr, proj, flags, depth;
    ATTACHED_LIGHT *light;
    OBJECT_MOTION *camera;
    GAME_OBJECT *owner;
    uint32 slot, shift;
    uint32 next_phase, intensity, color, scaled_depth, size, scr_x, scr_y, draw_depth;
    FUNCTION_MARKER(0x8008D0CC, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    for (slot = 0; slot < ATTACHED_LIGHT_CAPACITY; ++slot)
    {
        light = &attached_lights[slot];
        owner = light->owner;
        if (owner == NULL)
            continue;
        if (owner->lights != light)
            continue;
        SetTransMatrix(&camera_state.render);
        do
        {
            ApplyMatrixLV(&owner->rot, &light->offset, &relative_pos);
            camera = camera_state.active;
            relative_pos.vx = relative_pos.vx + owner->motion.coords[0] - camera->coords[0];
            relative_pos.vy = relative_pos.vy + owner->motion.coords[1] - camera->coords[1];
            relative_pos.vz = relative_pos.vz + owner->motion.coords[2] - camera->coords[2];
            shift = 2;
            for (;;)
            {
                if ((sint32)((sint32)(uint32)relative_pos.vx < 0 ? 0u - relative_pos.vx : (uint32)relative_pos.vx) < 0x3FAD && (sint32)((sint32)(uint32)relative_pos.vy < 0 ? 0u - relative_pos.vy : (uint32)relative_pos.vy) < 0x3FAD && (sint32)((sint32)(uint32)relative_pos.vz < 0 ? 0u - relative_pos.vz : (uint32)relative_pos.vz) < 0x3FAD)
                    break;
                ++shift;
                relative_pos.vx >>= 1;
                relative_pos.vy >>= 1;
                relative_pos.vz >>= 1;
            }
            point.vx = (sint16)relative_pos.vx;
            point.vy = (sint16)relative_pos.vy;
            point.vz = (sint16)relative_pos.vz;
            SetRotMatrix(&camera_state.render);
            depth = RotTransPers(&point, &scr, &proj, &flags);
            intensity = 255 - ((light->period - light->phase) << 4);
            if (depth != 0 && (sint32)intensity > 0)
            {
                color = (((light->color & 255) * intensity) >> 8) + ((((light->color >> 8 & 255) * intensity) >> 8) << 8) + ((((light->color >> 16 & 255) * intensity) >> 8) << 16);
                scaled_depth = (uint32)depth << (shift - 2 & 31);
                if (scaled_depth >= 0x7D01)
                    size = 40;
                else
                {
                    if (scaled_depth == 0)
                        xport_mips_break(7);
                    size = 64000 / scaled_depth;
                }
                if ((sint32)size < 40)
                    size = 40;
                if ((sint32)size >= 225)
                    size = 224;
                scr_x = (sint32)(sint16)(scr & 65535u);
                scr_y = (sint32)(sint16)((uint32)scr >> 16);
                draw_depth = (depth - 16u) << (shift & 31);
                if (hd_active())
                {
                    float z = (float)depth * (float)(1u << (shift & 31));
                    draw_depth = (uint32)hd_flash_depth(z, 128.0f + z * (float)size / (float)(video_view.proj > 0 ? video_view.proj : 1));
                }
                if ((sint32)size >= 41)
                    render_ellipse_fan(scr_x, scr_y, size >> 3, color, draw_depth);
                glow_draw_rays(scr_x, scr_y, size << 1, draw_depth, color);
            }
            next_phase = light->phase - 1;
            light->phase = next_phase;
            if ((sint32)next_phase < 0)
            {
                light->phase = light->period;
            }
            light = light->next;
        } while (light != NULL);
    }
}
