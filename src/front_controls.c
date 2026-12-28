#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

typedef struct CONTROL_AXIS_MARKER
{
    uint8 r, g, b;
    uint16 x, y;
    sint16 tex;
    uint8 flip_x, flip_y;
} CONTROL_AXIS_MARKER;

static const char front_control_label_storage[23][52] = {
    "Controller", "Analog joystick", "Analog Controller", "Namco neGcon(tm)", "Mouse controller", "No controller", "Unknown controller", "Method", "Center the controller then press ~", "Adjust the controller then press ~", "Center", "Play", "Maximum", "Current", "Calibrating left stick...", "Calibrating right stick...", "Push to top left and press any shoulder button.", "Center and press any shoulder button.", "Push to bottom right and press any shoulder button.", "Push to top left and press ~ button.", "Center and press ~ button..", "Push to bottom right and press ~ button..", "Analog calibration completed.",
};
static const char *const front_control_label_text[26] = {
    front_control_label_storage[0], front_control_label_storage[1], front_control_label_storage[2], front_control_label_storage[3], front_control_label_storage[4], front_control_label_storage[5], front_control_label_storage[6], front_control_label_storage[7], front_control_label_storage[8], front_control_label_storage[9], front_control_label_storage[9], front_control_label_storage[10], front_control_label_storage[11], front_control_label_storage[12], front_control_label_storage[13], front_control_label_storage[14], front_control_label_storage[15], front_control_label_storage[14], front_control_label_storage[15], front_control_label_storage[16], front_control_label_storage[17], front_control_label_storage[18], front_control_label_storage[19], front_control_label_storage[20], front_control_label_storage[21], front_control_label_storage[22],
};

static const char front_control_action_storage[16][19] = {
    "bank left",
    "bank right",
    "dive",
    "climb",
    "roll left",
    "roll right",
    "reverse thrust",
    "forward thrust",
    "change primary",
    "fire primary",
    "change secondary",
    "arm/fire secondary",
    "rear view",
    "afterburner",
    "change view",
    "pause",
};
static const char *const front_control_action_text[17] = {
    front_control_action_storage[0],
    front_control_action_storage[1],
    front_control_action_storage[2],
    front_control_action_storage[3],
    front_control_action_storage[4],
    front_control_action_storage[5],
    front_control_action_storage[6],
    front_control_action_storage[7],
    front_control_action_storage[8],
    front_control_action_storage[9],
    front_control_action_storage[10],
    front_control_action_storage[11],
    front_control_action_storage[12],
    front_control_action_storage[12],
    front_control_action_storage[13],
    front_control_action_storage[14],
    front_control_action_storage[15],
};

typedef struct CONTROL_MARKER_LAYOUT
{
    uint16 x, y, pair_offset;
    uint8 flip_x, flip_y;
} CONTROL_MARKER_LAYOUT;

static const CONTROL_MARKER_LAYOUT control_markers[2][6] = {
    {
     {246, 312, 78, 0, 0},
     {235, 300, 78, 1, 1},
     {235, 353, 78, 1, 0},
     {295, 353, 78, 0, 0},
     {295, 300, 78, 0, 1},
     {280, 343, 78, 1, 1},
     },
    {
     {164, 244, 253, 0, 0},
     {148, 232, 253, 1, 1},
     {148, 283, 253, 1, 0},
     {210, 283, 253, 0, 0},
     {210, 232, 253, 0, 1},
     {196, 273, 253, 1, 1},
     },
};

static const CONTROLLER_BINDINGS digital_presets[PAD_PRESET_COUNT] = {
    {{0x8000, 0x2000, 0x1000, 0x4000, 1, 2, 4, 8, 128, 64, 16, 32, 1, 2, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0x8000, 0x2000, 0x1000, 0x4000, 4, 8, 1, 2, 128, 64, 16, 32, 4, 8, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0x8000, 0x2000, 0x1000, 0x4000, 4, 1, 8, 2, 128, 64, 16, 32, 4, 1, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0x8000, 0x2000, 0x1000, 0x4000, 1, 2, 4, 8, 32, 64, 16, 128, 1, 2, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0x8000, 0x2000, 0x1000, 0x4000, 128, 32, 64, 16, 2, 8, 1, 4, 128, 64, 0}, {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0, 0, 0x1000, 0x4000, 0x8000, 0x2000, 4, 1, 128, 64, 16, 32, 8, 2, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
};

static const CONTROLLER_BINDINGS dual_analog_presets[PAD_PRESET_COUNT] = {
    {{0, 0, 0, 0, 1, 2, 4, 8, 32, 64, 16, 128, 1, 2, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 4, 8, 1, 2, 32, 64, 16, 128, 4, 8, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 4, 1, 8, 2, 32, 64, 16, 128, 4, 1, 0},    {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 0, 0, 0, 0, 2, 8, 1, 4, 0x200, 0x400, 0}, {{3, 0, 0, 0}, {4, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 1, 2, 0, 0, 0x200, 8, 0x400, 4, 1, 2, 0}, {{0, 0, 0, 0}, {4, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 0, 0, 0, 0, 2, 8, 1, 4, 0x200, 0x400, 0}, {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {4, 0, 0, 0}}, 0},
};

static const CONTROLLER_BINDINGS flight_stick_presets[PAD_PRESET_COUNT] = {
    {{0, 0, 0, 0, 0x8000, 0x2000, 2, 8, 16, 128, 32, 64, 0x5000, 0x5000, 0}, {{2, 0, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 64, 32, 16, 128, 2, 1, 8, 4, 64, 32, 0},                   {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 0x8000, 0x2000, 0x4000, 0x1000, 8, 128, 2, 64, 16, 32, 0}, {{2, 0, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 0, 0, 0, 0, 64, 128, 8, 1, 0x5000, 0x5000, 0},             {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {4, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 0, 0, 4, 1, 16, 128, 32, 64, 0x5000, 0x5000, 0},           {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {0, 0, 0, 0}}, 0},
    {{0, 0, 0, 0, 0, 0, 4, 8, 16, 128, 32, 64, 0x5000, 0x5000, 0},           {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {0, 0, 0, 0}}, 0},
};

static void front_apply_control_axis_calibration(void)
{
    uint32 dead_zone;
    uint32 pair_idx;
    const CALIBRATION_PAIR *samples;
    CONTROLLER_AXIS *axes;
    uint32 center_x;
    uint32 center_y;
    sint32 span_x;
    sint32 span_y;
    sint32 extent;
    FUNCTION_MARKER(0x800A44F0, "FRONT.OVL");
    dead_zone = pads.cur[0].type == 0x53 ? 16 : 25;
    for (pair_idx = 0; pair_idx < 2; ++pair_idx)
    {
        samples = &front_control_view.samples[pair_idx];
        if (samples->captured == 0)
            continue;
        center_x = samples->center_x;
        center_y = samples->center_y;
        extent = samples->last_x - (sint32)center_x;
        if (extent < 0)
            extent = -extent;
        span_x = (sint32)dead_zone - (sint32)center_x;
        if (span_x < 0)
            span_x = -span_x;
        if ((uint8)extent < (uint8)span_x)
            span_x = extent;
        span_y = (sint32)dead_zone - (sint32)center_y;
        extent = samples->last_y - (sint32)center_y;
        if (span_y < 0)
            span_y = -span_y;
        if (extent < 0)
            extent = -extent;
        if ((uint8)extent < (uint8)span_y)
            span_y = extent;
        XASSERT(pads.active != NULL);
        axes = &pads.active->axis[pair_idx == 0 ? 2 : 0];
        axes[0].dead_zone = (uint8)dead_zone;
        axes[0].center = (uint8)center_x;
        axes[0].limit = (uint8)span_x;
        axes[1].dead_zone = (uint8)dead_zone;
        axes[1].center = (uint8)center_y;
        axes[1].limit = (uint8)span_y;
    }
}

void front_commit_control_axis_calibration(void)
{
    FUNCTION_MARKER(0x800A52C8, "FRONT.OVL");
    front_apply_control_axis_calibration();
}

uint32 front_retain_control_viewer(void)
{
    FUNCTION_MARKER(0x800A52E8, "FRONT.OVL");
    front_control_view.retained = 1;
    return 1;
}

static void front_draw_control_axis_marker(const CONTROL_AXIS_MARKER *marker, uint32 phase)
{
    uint32 pulse;
    uint32 r;
    uint32 g;
    uint32 b;
    uint32 packet_offset;
    POLY_FT4 *poly;
    const ATLAS_ENTRY *atlas;
    uint32 texel_shift;
    uint32 width;
    uint32 height;
    uint32 left_u;
    uint32 top_v;
    uint32 right_u;
    uint32 bottom_v;
    uint32 *ot;
    sint32 depth;
    uint16 clut;
    uint16 page;
    FUNCTION_MARKER(0x800A4734, "FRONT.OVL");
    if (front_control_view.device_changed == 1)
        return;
    pulse = phase & 63;
    if (pulse > 32)
        pulse = 64 - pulse;
    r = (marker->r * pulse) >> 5;
    g = (marker->g * pulse) >> 5;
    b = (marker->b * pulse) >> 5;
    packet_offset = front_render.active->list.used;
    atlas = &tex_atlas[marker->tex];
    depth = atlas->depth;
    width = atlas->width;
    height = atlas->height - 1;
    texel_shift = 2u - depth & 31;
    width = (width << texel_shift) - 1u;
    poly = (POLY_FT4 *)render_packet_at(&front_render.active->list, packet_offset, sizeof(POLY_FT4));
    SetPolyFT4(poly);
    SetSemiTrans(poly, 1);
    poly->p[0].xy.x = (sint16)marker->x;
    poly->p[0].xy.y = (sint16)marker->y;
    poly->p[1].xy.x = (sint16)(marker->x + width);
    poly->p[1].xy.y = (sint16)marker->y;
    poly->p[2].xy.x = (sint16)marker->x;
    poly->p[2].xy.y = (sint16)(marker->y + height);
    poly->p[3].xy.x = (sint16)(marker->x + width);
    poly->p[3].xy.y = (sint16)(marker->y + height);
    poly->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << texel_shift);
    poly->p[0].uv.v = (uint8)atlas->y;
    left_u = poly->p[0].uv.u;
    top_v = poly->p[0].uv.v;
    poly->p[1].uv.u = (uint8)(left_u + width);
    left_u = poly->p[0].uv.u;
    poly->p[2].uv.v = (uint8)(top_v + height);
    top_v = poly->p[0].uv.v;
    right_u = poly->p[1].uv.u;
    bottom_v = poly->p[2].uv.v;
    poly->p[2].uv.u = (uint8)left_u;
    poly->p[1].uv.v = (uint8)top_v;
    poly->p[3].uv.u = (uint8)right_u;
    poly->p[3].uv.v = (uint8)bottom_v;
    if (marker->flip_x != 0)
    {
        uint32 u0 = poly->p[0].uv.u;
        uint32 u1 = poly->p[1].uv.u;
        uint32 u3 = poly->p[3].uv.u;
        poly->p[1].uv.u = (uint8)u0;
        uint32 u2 = poly->p[2].uv.u;
        poly->p[0].uv.u = (uint8)u1;
        poly->p[2].uv.u = (uint8)u3;
        poly->p[3].uv.u = (uint8)u2;
    }
    if (marker->flip_y != 0)
    {
        uint32 v0 = poly->p[0].uv.v;
        uint32 v2 = poly->p[2].uv.v;
        uint32 v3 = poly->p[3].uv.v;
        poly->p[2].uv.v = (uint8)v0;
        uint32 v1 = poly->p[1].uv.v;
        poly->p[0].uv.v = (uint8)v2;
        poly->p[1].uv.v = (uint8)v3;
        poly->p[3].uv.v = (uint8)v1;
    }
    clut = GetClut(atlas->clut_x, atlas->clut_y);
    poly->p[0].attr = clut;
    page = GetTPage(depth, 1, atlas->x, atlas->y);
    poly->p[1].attr = page;
    poly->rgbc.r = (uint8)r;
    poly->rgbc.g = (uint8)g;
    poly->rgbc.b = (uint8)b;
    ot = front_render.active->ot;
    front_render.active->list.used = packet_offset + 40;
    AddPrim(ot, poly);
}

static uint32 front_prepare_control_axis_marker(CONTROL_AXIS_MARKER *marker, uint32 marker_idx)
{
    const CONTROL_MARKER_LAYOUT *layout;
    uint32 step, type, layout_idx;
    FUNCTION_MARKER(0x800A49FC, "FRONT.OVL");
    step = front_control_view.calibration_step;
    type = pads.cur[0].type;
    XASSERT(type == 0x53u || type == 0x73u);
    XASSERT(step <= 2 && marker_idx < (step == 1 ? 4u : 1u));
    layout_idx = step == 0 ? 0 : step == 1 ? marker_idx + 1 : 5;
    layout = &control_markers[type == 0x53][layout_idx];
    marker->b = 128;
    marker->g = 128;
    marker->r = 0;
    marker->tex = 483;
    marker->x = layout->x;
    if (front_control_view.axis_pair == 1)
        marker->x += layout->pair_offset;
    marker->y = layout->y;
    marker->flip_x = layout->flip_x;
    marker->flip_y = layout->flip_y;
    return marker->flip_y;
}

static void front_draw_control_axis_mode(void)
{
    uint32 type;
    uint32 axis_pair;
    FUNCTION_MARKER(0x800A4B64, "FRONT.OVL");
    type = pads.cur[0].type;
    front_font.bank = 0xFD;
    if (type != 0x53 && type != 0x73)
        return;
    axis_pair = front_control_view.axis_pair;
    if (axis_pair > 1)
        return;
    front_draw_colored_text(front_control_labels[(type == 0x53 ? 0x44 : 0x3C) / 4 + axis_pair], 46, 100, 0x808080);
}

static void front_draw_centered_control_label(uint32 y, uint32 label_idx, uint32 color)
{
    uint32 label_offset;
    const char *text;
    uint32 width;
    FUNCTION_MARKER(0x800A4C6C, "FRONT.OVL");
    label_offset = ((sint16)label_idx) * 4;
    front_font.bank = 0xFD;
    text = front_control_labels[label_offset / 4];
    width = front_text_width(text);
    text = front_control_labels[label_offset / 4];
    front_draw_colored_text(text, 320u - ((sint32)(width + (width >> 31)) >> 1), (uint32)(sint32)(sint16)y, (uint32)(sint32)(sint16)color);
}

static uint32 front_control_calibration_buttons(void)
{
    FUNCTION_MARKER(0x800A4D04, "FRONT.OVL");
    if ((uint32)pads.cur[0].type == 0x73)
        return frame_buttons.pressed & 15;
    if ((uint32)pads.cur[0].type == 0x53)
        return frame_buttons.pressed & 0x40;
    return 0;
}

void front_init_control_axis_calibration(void)
{
    const CONTROLLER_BINDINGS *bindings;
    uint32 type;
    sint32 preset;
    FUNCTION_MARKER(0x800A4440, "FRONT.OVL");
    front_configure_layer(0, 0xFFFFFFFF, 0xA9);
    front_configure_layer(1, 1, 0xA8);
    bindings = pads.active;
    type = pads.cur[0].type;
    front_flow.accept_enabled = (uint16)0;
    front_control_view.device_changed = 0;
    front_control_view.calibration_step = 1;
    front_control_view.samples[0].captured = 0;
    front_control_view.samples[1].captured = 0;
    front_control_view.axis_pair = 0;
    front_control_view.calibrating = bindings;
    if (type == 0x53)
    {
        XASSERT(bindings != NULL);
        preset = (sint16)bindings->preset;
        if (preset == 0 || preset == 2)
            front_control_view.axis_pair = 1;
    }
}

void front_init_control_preset_menu(void)
{
    const CONTROLLER_BINDINGS *bindings;
    uint32 preset;
    FUNCTION_MARKER(0x800A3AE0, "FRONT.OVL");
    front_configure_layer(0, 4, 0xA9);
    front_configure_layer(1, 1, 0xA8);
    bindings = pads.active;
    front_control_view.preset_motion = 0;
    front_control_view.device_changed = 0;
    XASSERT(bindings != NULL);
    preset = bindings->preset;
    pads.disconnected = 0;
    front_control_view.preset = (uint16)preset;
}

static void front_enable_preview_draw(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800A3B44, "FRONT.OVL");
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->normalization_ticks = 0;
}

void front_create_preview_objects(void)
{
    GAME_OBJECT *preview_model;
    GAME_OBJECT *active_camera;
    uint32 forward_z;
    FUNCTION_MARKER(0x800A3B58, "FRONT.OVL");
    object_remove_all();
    object_init_pool();
    front_init_model_lighting();
    GAME_OBJECT *camera_object = front_create_model_object(1, 0, 0, 0, 0);
    matrix_set_identity(&camera_object->rot);
    object_pool.player = camera_object;
    camera_object->update = (OBJECT_CALLBACK){NULL, front_update_preview_camera, NULL};
    camera_object->motion.coords[0] = 0;
    camera_object->motion.coords[1] = 0;
    camera_object->motion.coords[2] = 0;
    camera_state.active = &camera_object->motion;
    preview_model = front_create_model_object(0, 0, 0, 0, 0);
    preview_model->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    preview_model->imported = 0;
    preview_model->draw_prims = (OBJECT_CALLBACK){front_draw_preview_model, NULL, NULL};
    matrix_set_identity(&preview_model->rot);
    active_camera = object_pool.player;
    preview_model->motion.coords[2] = 7500;
    preview_model->motion.coords[0] = 0;
    preview_model->motion.coords[1] = 0;
    preview_model->motion.angles[OBJECT_YAW] = 0;
    preview_model->motion.angles[OBJECT_PITCH] = 0x200;
    preview_model->motion.acceleration.vx = (sint32)((uint32)active_camera->rot.m[2][0] * 75) >> 12;
    preview_model->motion.acceleration.vy = (sint32)((uint32)active_camera->rot.m[2][1] * 75) >> 12;
    forward_z = active_camera->rot.m[2][2];
    preview_model->update = (OBJECT_CALLBACK){front_enable_preview_draw, NULL, NULL};
    preview_model->render.scale_shift = 0xFFFFFFFC;
    preview_model->action.preview.model_offset = 0;
    preview_model->action.preview.rot = 0;
    preview_model->action.preview.slot = 0;
    preview_model->normalization_ticks = 360;
    preview_model->motion.acceleration.vz = (sint32)(forward_z * 75) >> 12;
    front_preview.slots[0].object = preview_model;
}

uint32 front_prepare_model_bundle(const char *bundle_name)
{
    sint32 model_idx;
    uint32 first_model;
    FUNCTION_MARKER(0x800AE4E0, "FRONT.OVL");
    front_reset_tex_regions();
    front_allocate_model_tables();
    for (model_idx = FRONT_MODEL_CAPACITY - 1; model_idx >= 0; --model_idx)
    {
        model_table.recs[(uint32)model_idx].mesh = (MODEL_GEOMETRY){0};
    }
    first_model = front_load_model_bundle(bundle_name);
    front_preview.first_model = first_model;
    return first_model;
}

void front_init_control_viewer(void)
{
    uint32 type;
    FUNCTION_MARKER(0x800A3CE0, "FRONT.OVL");
    front_configure_layer(0, 0, 0xA9);
    front_configure_layer(1, 3, 0xA8);
    if (front_control_view.retained == 0)
    {
        video_view.width = 320;
        front_preview.vertical_scale = 8;
        front_prepare_model_bundle("PADS.BND");
        front_create_preview_objects();
        front_preview.slots[0].scr_y = 300;
        front_control_view.diagram_offset = 400;
        front_preview.slots[0].scr_x = 320;
        front_control_view.sel_profile = NULL;
        front_proj_distance = 1000;
    }
    type = pads.cur[0].type;
    front_control_view.retained = 0;
    front_menu.action_state[1] = (uint8)(type == 0x53 || type == 0x73 ? 0 : 1);
    front_control_labels = front_control_label_text;
    front_select_control_viewer_device();
}

void front_release_control_viewer(void)
{
    FUNCTION_MARKER(0x800A3E08, "FRONT.OVL");
    if ((uint32)front_control_view.retained == 0)
    {
        object_remove_all();
        object_init_pool();
        front_free_preview_models();
    }
}

static uint32 front_update_control_viewer_objects(void)
{
    GAME_OBJECT *object;
    uint32 update_ticks;
    uint32 rotated;
    OBJECT_CALLBACK callback;
    FUNCTION_MARKER(0x800A3E3C, "FRONT.OVL");
    object = object_pool.active_head;
    while (object != NULL)
    {
        update_ticks = object->update_ticks - 1;
        object->update_ticks = (uint8)update_ticks;
        if ((update_ticks & 255) == 0)
        {
            rotated = 0;
            callback = object->update;
            object_invoke(callback, object);
            object->update_ticks = object->update_interval;
            if ((object->render.flags & 0x100000) != 0)
            {
                if (object->motion.angles[OBJECT_YAW] != 0 || object->motion.angles[OBJECT_PITCH] != 0 || object->motion.angles[OBJECT_ROLL] != 0)
                {
                    front_apply_object_rot(object);
                    rotated = 1;
                    object->motion.angles[OBJECT_ROLL] = 0;
                    object->motion.angles[OBJECT_PITCH] = 0;
                    object->motion.angles[OBJECT_YAW] = 0;
                }
                uint32 normalization_ticks = object->normalization_ticks - 1;
                object->normalization_ticks = (uint16)normalization_ticks;
                if ((sint16)normalization_ticks <= 0 && rotated == 1)
                {
                    matrix_normalize(&object->rot, 1);
                    object->normalization_ticks = (uint16)random_between(30, 40);
                }
            }
            else if (object->motion.angles[OBJECT_YAW] != object->motion.prev_angles[OBJECT_YAW] || object->motion.angles[OBJECT_PITCH] != object->motion.prev_angles[OBJECT_PITCH] || object->motion.angles[OBJECT_ROLL] != object->motion.prev_angles[OBJECT_ROLL])
            {
                matrix_set_identity(&object->rot);
                front_apply_object_rot(object);
            }
        }
        object = object->next;
    }
    return object_flush_removed();
}

static uint32 front_update_control_viewer_anim(void)
{
    sint32 state;
    GAME_OBJECT *pad_model;
    uint32 yaw;
    uint32 row;
    uint32 column;
    sint16 *element;
    sint32 yaw_step;
    sint32 divisor;
    sint32 numerator;
    FUNCTION_MARKER(0x800A3418, "FRONT.OVL");
    state = (sint16)front_control_view.anim;
    if (state == 2)
    {
        pad_model = front_preview.slots[0].object;
        yaw = pad_model->motion.angles[OBJECT_YAW];
        yaw_step = (sint32)(0x1199 - yaw) / 10;
        pad_model->motion.angles[OBJECT_YAW] = yaw + yaw_step;
        pad_model = front_preview.slots[0].object;
        if ((sint32)pad_model->motion.angles[OBJECT_YAW] >= 4096)
            pad_model->motion.angles[OBJECT_YAW] = 4096;
        uint32 zoom_distance = front_proj_distance;
        zoom_distance += (uint32)((sint32)(0x55F - zoom_distance) / 10);
        front_proj_distance = zoom_distance;
        if ((sint32)zoom_distance >= 1250)
            front_proj_distance = 1250;
        pad_model = front_preview.slots[0].object;
        if (pad_model->motion.angles[OBJECT_YAW] == 4096 && front_proj_distance == 1250)
        {
            front_control_view.anim = 3;
            front_control_view.anim_delay = 15;
        }
    }
    else if (state == 3)
    {
        uint32 delay_ticks = front_control_view.anim_delay;
        front_control_view.anim_delay = delay_ticks - 1;
        if ((sint32)delay_ticks <= 0)
            front_control_view.anim = 4;
    }
    else if (state == 4)
    {
        uint32 zoom_distance = front_proj_distance - 16;
        front_proj_distance = zoom_distance;
        if ((sint32)zoom_distance < 1001)
        {
            front_proj_distance = 1000;
            front_control_view.anim = 5;
        }
    }
    else if (state == 5)
    {
        uint32 slide_offset = front_control_view.diagram_offset - 26;
        front_control_view.diagram_offset = (uint16)slide_offset;
        if ((sint16)slide_offset <= 0)
        {
            front_control_view.diagram_offset = 0;
            front_control_view.anim = 0;
        }
    }
    front_update_control_viewer_objects();
    pad_model = front_preview.slots[0].object;
    if (pad_model->action.preview.model_offset == 0)
    {
        matrix_set_identity(&pad_model->rot);
        front_apply_object_rot(pad_model);
        divisor = front_control_view.rot_divisor;
        for (row = 0; row < 3; ++row)
        {
            for (column = 0; column < 3; ++column)
            {
                element = &pad_model->rot.m[row][column];
                numerator = (uint32)*element << 12;
                if (divisor == 0)
                    abort();
                *element = (sint16)(numerator / divisor);
            }
        }
    }
    camera_dispatch();
    camera_state.view.m[2][1] = 0;
    camera_state.view.m[2][0] = 0;
    camera_state.view.m[1][2] = 0;
    camera_state.view.m[1][0] = 0;
    camera_state.view.m[0][2] = 0;
    camera_state.view.m[0][1] = 0;
    camera_state.view.m[2][2] = 0x200;
    camera_state.view.m[1][1] = 0x200;
    camera_state.view.m[0][0] = 0x200;
    camera_state.view.t[0] = 0;
    camera_state.view.t[1] = 0;
    camera_state.view.t[2] = 0;
    return front_draw_viewer_objects();
}

void front_select_control_viewer_device(void)
{
    GAME_OBJECT *pad_model;
    CONTROLLER_BINDINGS *active;
    uint32 type;
    FUNCTION_MARKER(0x800A31A8, "FRONT.OVL");
    pad_model = front_preview.slots[0].object;
    if (pads.cur[0].status != 0)
    {
        front_control_view.device_type = 0xFFFF;
        front_control_view.anim = 1;
        front_control_view.sel_profile = NULL;
        pad_model->action.preview.model_offset = 0xFFFFFFFF;
        front_control_view.diagram_offset = 400;
        return;
    }
    active = pads.active;
    if (front_control_view.sel_profile == active)
        return;
    front_control_view.sel_profile = active;
    type = pads.cur[0].type;
    front_control_view.anim = 2;
    front_proj_distance = 250;
    front_control_view.diagram_offset = 400;
    front_control_view.device_type = (uint16)type;
    if (active != NULL)
        front_control_view.preset = active->preset;
    pad_model->motion.angles[OBJECT_YAW] = 0;
    type = pads.cur[0].type;
    if (type == 0x41)
    {
        pad_model->action.preview.model_offset = 1;
        pad_model->motion.angles[OBJECT_PITCH] = 0x500;
        pad_model->motion.coords[2] = 0x1E37;
        pad_model->motion.coords[1] = 0;
        front_control_view.presets = digital_presets;
        front_control_diagram = front_control_diagrams[0];
    }
    else if (type == 0x53)
    {
        pad_model->action.preview.model_offset = 0;
        pad_model->motion.angles[OBJECT_PITCH] = 0x200;
        pad_model->motion.coords[2] = 0x2AF8;
        pad_model->motion.coords[1] = 20;
        front_control_view.presets = flight_stick_presets;
        front_control_diagram = front_control_diagrams[2];
    }
    else if (type == 0x73)
    {
        pad_model->action.preview.model_offset = 2;
        pad_model->motion.angles[OBJECT_PITCH] = 0x500;
        pad_model->motion.coords[2] = 0x1E37;
        pad_model->motion.coords[1] = 0;
        front_control_view.presets = dual_analog_presets;
        front_control_diagram = front_control_diagrams[1];
    }
    else
    {
        front_control_view.presets = NULL;
        front_control_diagram = NULL;
        pad_model->action.preview.model_offset = 0xFFFFFFFF;
    }
}

static void front_assign_control_button_labels(FRONT_CONTROL_GUIDE *diagram, uint32 buttons, uint32 action)
{
    FRONT_CONTROL_GUIDE *guide = diagram;
    uint32 guide_idx = 0;
    const char *label;
    FUNCTION_MARKER(0x800A3FAC, "FRONT.OVL");
    buttons &= 0xFFFF;
    if (buttons == 0)
        return;
    label = front_control_action_text[(sint16)action];
    do
    {
        if ((buttons & 1) != 0)
        {
            if (guide_idx < 8 && (uint32)((uint16)(action - 12) < 2) != 0)
            {
                guide += 16;
                guide_idx += 16;
            }
            guide->label = label;
        }
        buttons = (buttons & 0xFFFF) >> 1;
        ++guide;
        ++guide_idx;
    } while (buttons != 0);
}

static void front_assign_control_axis_labels(FRONT_CONTROL_GUIDE *diagram, uint32 axis_dir, uint32 guide_idx)
{
    uint32 label_idx;
    FRONT_CONTROL_GUIDE *guide;
    FUNCTION_MARKER(0x800A4030, "FRONT.OVL");
    switch (axis_dir)
    {
        case 1u:
            label_idx = 2;
            break;
        case 2u:
            label_idx = 0;
            break;
        case 3u:
            label_idx = 4;
            break;
        case 4u:
            guide = diagram + guide_idx;
            guide->label = front_control_action_text[7];
            guide[1].label = front_control_action_text[6];
            return;
        default:
            return;
    }
    guide = diagram + guide_idx;
    guide->label = front_control_action_text[label_idx];
    guide[1].label = front_control_action_text[label_idx + 1];
}

static void front_prepare_control_diagram(FRONT_CONTROL_GUIDE *diagram, const CONTROLLER_BINDINGS *bindings)
{
    sint32 guide_idx;
    uint32 axis_dir;
    FUNCTION_MARKER(0x800A4120, "FRONT.OVL");
    for (guide_idx = 31; guide_idx >= 0; --guide_idx)
    {
        diagram[guide_idx].label = NULL;
    }
    for (sint32 action_idx = 0; action_idx < 15; ++action_idx)
    {
        front_assign_control_button_labels(diagram, bindings->mask[action_idx], action_idx);
    }
    front_assign_control_button_labels(diagram, 0x100, 15);
    front_assign_control_button_labels(diagram, 0x800, 16);
    for (sint32 axis_idx = 0; axis_idx < 4; ++axis_idx)
    {
        axis_dir = bindings->axis[axis_idx].dir;
        if (axis_dir != 0)
            front_assign_control_axis_labels(diagram, axis_dir, 24 + axis_idx * 2u);
    }
}

static void front_draw_control_diagram(FRONT_CONTROL_GUIDE *diagram, const CONTROLLER_BINDINGS *bindings)
{
    sint16 points[6];
    sint32 guide_idx;
    FRONT_CONTROL_GUIDE *guide;
    const char *text;
    uint32 alignment;
    uint32 width;
    uint32 half_width;
    uint32 x = 0;
    uint32 y = 0;
    uint32 slide_offset;
    FUNCTION_MARKER(0x800A2B0C, "FRONT.OVL");
    front_prepare_control_diagram(diagram, bindings);
    for (guide_idx = 31; guide_idx >= 0; --guide_idx)
    {
        guide = diagram + guide_idx;
        text = guide->label;
        if (text == 0)
            continue;
        alignment = guide->alignment;
        if (alignment == 0)
        {
            x = guide->points[4];
            y = guide->points[5] - 5;
        }
        else if (alignment == 1)
        {
            width = front_text_width(text);
            x = guide->points[4] - width;
            y = guide->points[5] - 5;
        }
        else if (alignment < 6)
        {
            width = front_text_width(text);
            half_width = (sint32)(width + (width >> 31)) >> 1;
            if (alignment == 5)
            {
                x = 320 - half_width;
                y = 171;
            }
            else
            {
                x = guide->points[4] - half_width;
                y = guide->points[5];
                if (alignment == 2)
                    y -= 5;
                else if (alignment == 3)
                    y += 5;
                else
                    y -= 10;
            }
        }
        points[1] = (sint16)(uint32)(uint16)guide->points[1];
        points[3] = (sint16)(uint32)(uint16)guide->points[3];
        points[5] = (sint16)(uint32)(uint16)guide->points[5];
        if (guide->points[0] >= 320)
        {
            slide_offset = (uint32)(sint16)front_control_view.diagram_offset;
            points[0] = (sint16)(guide->points[0] + slide_offset);
            points[2] = (sint16)((uint32)(uint16)guide->points[2] + slide_offset);
            x += slide_offset;
            points[4] = (sint16)((uint32)(uint16)guide->points[4] + slide_offset);
        }
        else
        {
            slide_offset = (uint32)(sint16)front_control_view.diagram_offset;
            points[0] = (sint16)(guide->points[0] - slide_offset);
            points[2] = (sint16)((uint32)(uint16)guide->points[2] - slide_offset);
            x -= slide_offset;
            points[4] = (sint16)((uint32)(uint16)guide->points[4] - slide_offset);
        }
        front_draw_embossed_line(points + 2, 0xFF8080, 1);
        front_draw_embossed_line(points, 0xFF8080, 1);
        front_draw_colored_text(guide->label, x, y, 0x808080);
    }
}

void front_apply_control_preset(void)
{
    const CONTROLLER_BINDINGS *presets;
    const CONTROLLER_BINDINGS *preset;
    CONTROLLER_BINDINGS *bindings;
    uint32 axis_idx;
    FUNCTION_MARKER(0x800A2E28, "FRONT.OVL");
    bindings = pads.active;
    if (bindings != front_control_view.sel_profile)
        return;
    if (pads.cur[0].status != 0)
        return;
    if ((uint32)pads.cur[0].type == 0x41)
        presets = digital_presets;
    else if ((uint32)pads.cur[0].type == 0x53)
        presets = flight_stick_presets;
    else if ((uint32)pads.cur[0].type == 0x73)
        presets = dual_analog_presets;
    else
        return;
    XASSERT(bindings != NULL && front_control_view.preset < PAD_PRESET_COUNT);
    bindings->preset = front_control_view.preset;
    preset = &presets[bindings->preset];
    memcpy(bindings->mask, preset->mask, sizeof(bindings->mask));
    for (axis_idx = 0; axis_idx < PAD_AXIS_COUNT; ++axis_idx)
    {
        bindings->axis[axis_idx].dir = preset->axis[axis_idx].dir;
    }
}

void front_update_control_axis_calibration(void)
{
    GAME_OBJECT *pad_model;
    char text[40];
    CONTROL_AXIS_MARKER marker;
    uint32 label_offset;
    const CONTROLLER_BINDINGS *prev_bindings, *bindings;
    const char *label;
    uint32 marker_idx, axis_pair, x, y;
    FUNCTION_MARKER(0x800A4D4C, "FRONT.OVL");
    front_control_view.marker_ticks = (uint16)(front_control_view.marker_ticks + 1);
    if ((uint32)front_control_view.device_changed == 0)
    {
        prev_bindings = front_control_view.calibrating;
        bindings = pads.active;
        if (prev_bindings != bindings || pads.cur[0].status != 0)
        {
            front_control_view.device_changed = 1;
            front_control_view.calibrating = bindings;
            front_flow.forced_back = 1;
        }
    }
    if ((uint32)pads.cur[0].status == 0 || (uint32)pads.cur[0].status == 0xFF)
    {
        if ((uint32)pads.cur[0].status == 0xFF)
        {
            label_offset = 0x14;
        }
        else
        {
            switch ((uint32)pads.cur[0].type)
            {
                case 0x41:
                    label_offset = 0;
                    break;
                case 0x53:
                    label_offset = 4;
                    break;
                case 0x73:
                    label_offset = 8;
                    break;
                case 0x23:
                    label_offset = 12;
                    break;
                case 0x12:
                    label_offset = 16;
                    break;
                default:
                    label_offset = 24;
                    break;
            }
        }
        label = front_control_labels[label_offset / 4];
        strcpy(text, label);
    }
    front_font.bank = 0xFD;
    front_draw_colored_text(text, 46, 64, 0x808080);
    if (front_control_view.device_changed == 0)
    {
        switch ((uint32)front_control_view.calibration_step)
        {
            case 0:
                front_draw_control_axis_mode();
                front_prepare_control_axis_marker(&marker, 0);
                front_draw_control_axis_marker(&marker, front_control_view.marker_ticks);
                front_draw_centered_control_label(154, ((uint32)pads.cur[0].type == 0x73 ? 19 : 22), (uint32)(sint32)(sint16)0x8080);
                if (front_control_calibration_buttons() != 0)
                {
                    axis_pair = front_control_view.axis_pair;
                    if (axis_pair == 0)
                    {
                        x = pads.cur[0].axis[2];
                        y = pads.cur[0].axis[3];
                        front_control_view.samples[0].first_x = (uint8)x;
                        front_control_view.samples[0].first_y = (uint8)y;
                    }
                    if (axis_pair == 1)
                    {
                        x = pads.cur[0].axis[0];
                        y = pads.cur[0].axis[1];
                        front_control_view.samples[1].first_x = (uint8)x;
                        front_control_view.samples[1].first_y = (uint8)y;
                    }
                    front_control_view.calibration_step = 2;
                    sound_play_sample_pitch(11, 128);
                    sound_play_sample_pitch(11, 128);
                }
                break;
            case 1:
                front_draw_control_axis_mode();
                for (marker_idx = 0; marker_idx < 4; ++marker_idx)
                {
                    front_prepare_control_axis_marker(&marker, marker_idx & 255);
                    front_draw_control_axis_marker(&marker, front_control_view.marker_ticks);
                }
                front_draw_centered_control_label(154, ((uint32)pads.cur[0].type == 0x73 ? 20 : 23), (uint32)(sint32)(sint16)0x8080);
                if (front_control_calibration_buttons() != 0)
                {
                    axis_pair = front_control_view.axis_pair;
                    if (axis_pair == 0)
                    {
                        x = pads.cur[0].axis[2];
                        y = pads.cur[0].axis[3];
                        front_control_view.samples[0].center_x = (uint8)x;
                        front_control_view.samples[0].center_y = (uint8)y;
                    }
                    if (axis_pair == 1)
                    {
                        x = pads.cur[0].axis[0];
                        y = pads.cur[0].axis[1];
                        front_control_view.samples[1].center_x = (uint8)x;
                        front_control_view.samples[1].center_y = (uint8)y;
                    }
                    front_control_view.calibration_step = 0;
                    sound_play_sample_pitch(11, 128);
                    sound_play_sample_pitch(11, 128);
                }
                break;
            case 2:
                front_draw_control_axis_mode();
                front_prepare_control_axis_marker(&marker, 0);
                front_draw_control_axis_marker(&marker, front_control_view.marker_ticks);
                front_draw_centered_control_label(154, ((uint32)pads.cur[0].type == 0x73 ? 21 : 24), (uint32)(sint32)(sint16)0x8080);
                if (front_control_calibration_buttons() != 0)
                {
                    axis_pair = front_control_view.axis_pair;
                    if (axis_pair == 0)
                    {
                        x = pads.cur[0].axis[2];
                        y = pads.cur[0].axis[3];
                        front_control_view.samples[0].captured = 1;
                        front_control_view.samples[0].last_x = (uint8)x;
                        front_control_view.samples[0].last_y = (uint8)y;
                    }
                    if (axis_pair == 1)
                    {
                        x = pads.cur[0].axis[0];
                        y = pads.cur[0].axis[1];
                        front_control_view.samples[1].captured = 1;
                        front_control_view.samples[1].last_x = (uint8)x;
                        front_control_view.samples[1].last_y = (uint8)y;
                    }
                    sound_play_sample_pitch(11, 128);
                    sound_play_sample_pitch(11, 128);
                    bindings = pads.active;
                    if ((sint16)bindings->preset < 3 || front_control_view.axis_pair == 1)
                    {
                        front_control_view.calibration_step = 3;
                    }
                    else
                    {
                        front_control_view.calibration_step = 1;
                        front_control_view.axis_pair = 1;
                    }
                }
                break;
            case 3:
                label = front_control_labels[25];
                front_draw_colored_text(label, 46, 100, 0x808080);
                front_configure_layer(0, 4, 0xA9);
                front_flow.accept_enabled = (uint16)1;
                break;
        }
    }
    pad_model = front_preview.slots[0].object;
    if ((sint32)pad_model->action.preview.model_offset >= 0)
        front_update_control_viewer_anim();
}

void front_update_control_preset_menu(void)
{
    GAME_OBJECT *pad_model;
    char text[40];
    uint32 next_preset, status, label_offset;
    const char *const *labels;
    const char *label;
    FRONT_CONTROL_GUIDE *diagram;
    sint32 preset;
    FUNCTION_MARKER(0x800A3738, "FRONT.OVL");
    if (front_control_view.device_changed == 0 && pads.disconnected != 0)
    {
        front_control_view.device_changed = 1;
        pads.disconnected = 0;
        front_flow.forced_back = 1;
    }
    uint32 pressed_buttons = frame_buttons.pressed;
    front_font.bank = 0x53;
    if ((pressed_buttons & 0x8000) != 0)
    {
        sound_play_sample_pitch(10, 128);
        sound_play_sample_pitch(10, 128);
        next_preset = front_control_view.preset - 1;
        front_control_view.preset = (uint16)next_preset;
        if ((sint16)next_preset < 0)
            front_control_view.preset = 5;
        front_control_view.preset_motion = 0xFFE2;
    }
    if ((frame_buttons.pressed & 0x2000) != 0)
    {
        sound_play_sample_pitch(10, 128);
        sound_play_sample_pitch(10, 128);
        next_preset = front_control_view.preset + 1;
        front_control_view.preset = (uint16)next_preset;
        if ((sint16)next_preset >= 6)
            front_control_view.preset = 0;
        front_control_view.preset_motion = 30;
    }
    status = pads.cur[0].status;
    front_font.bank = 0x53;
    if (status == 0xFF)
    {
        label = front_control_labels[5];
        strcpy(text, label);
        pad_model = front_preview.slots[0].object;
        pad_model->action.preview.model_offset = 0xFFFFFFFF;
    }
    else if (status == 0)
    {
        preset = (sint16)front_control_view.preset;
        diagram = front_control_diagram;
        XASSERT(front_control_view.presets != NULL && (uint32)preset < PAD_PRESET_COUNT);
        front_draw_control_diagram(diagram, &front_control_view.presets[preset]);
        switch ((uint32)pads.cur[0].type)
        {
            case 0x41:
                label_offset = 0;
                break;
            case 0x53:
                label_offset = 4;
                break;
            case 0x73:
                label_offset = 8;
                break;
            case 0x23:
                label_offset = 12;
                break;
            case 0x12:
                label_offset = 16;
                break;
            default:
                label_offset = 24;
                break;
        }
        labels = front_control_labels;
        if ((uint32)pads.cur[0].type == 0x41 || (uint32)pads.cur[0].type == 0x53 || (uint32)pads.cur[0].type == 0x73)
        {
            preset = (sint16)front_control_view.preset;
            label = labels[label_offset / 4];
            sprintf(text, "%s %d", label, preset + 1);
        }
        else
        {
            label = labels[label_offset / 4];
            strcpy(text, label);
        }
    }
    front_font.bank = 0xFD;
    front_draw_colored_text(text, 46, 64, 0x808080);
    pad_model = front_preview.slots[0].object;
    front_font.bank = 0x53;
    if ((sint32)pad_model->action.preview.model_offset >= 0 && (sint16)front_control_view.anim != 1)
        front_update_control_viewer_anim();
    if ((sint16)front_control_view.preset_motion < 0)
    {
        front_draw_prev_ship_arrow(254, 130, 1);
        front_control_view.preset_motion = (uint16)(front_control_view.preset_motion + 1);
    }
    else
    {
        front_draw_prev_ship_arrow(254, 130, 0);
    }
    if ((sint16)front_control_view.preset_motion > 0)
    {
        front_draw_next_ship_arrow(322, 130, 1);
        front_control_view.preset_motion = (uint16)(front_control_view.preset_motion - 1);
    }
    else
    {
        front_draw_next_ship_arrow(322, 130, 0);
    }
}

void front_update_control_viewer_menu(void)
{
    GAME_OBJECT *pad_model;
    char text[40];
    uint32 label_offset;
    const char *label;
    FRONT_CONTROL_GUIDE *diagram;
    FUNCTION_MARKER(0x800A4224, "FRONT.OVL");
    front_font.bank = 0x53;
    if ((uint32)pads.cur[0].status == 0xFF)
    {
        front_menu.action_state[1] = (uint8)1;
    }
    else
    {
        front_menu.action_state[1] = (uint8)((uint32)pads.cur[0].type == 0x53 || (uint32)pads.cur[0].type == 0x73 ? 0 : 1);
    }
    diagram = front_control_diagram;
    if ((uint32)pads.cur[0].status == 0xFF)
    {
        label = front_control_labels[5];
        strcpy(text, label);
    }
    else if ((uint32)pads.cur[0].status == 0 && diagram != 0)
    {
        front_draw_control_diagram(diagram, pads.active);
        switch ((uint32)pads.cur[0].type)
        {
            case 0x41:
                label_offset = 0;
                break;
            case 0x53:
                label_offset = 4;
                break;
            case 0x73:
                label_offset = 8;
                break;
            case 0x23:
                label_offset = 12;
                break;
            case 0x12:
                label_offset = 16;
                break;
            default:
                label_offset = 24;
                break;
        }
        label = front_control_labels[label_offset / 4];
        strcpy(text, label);
    }
    front_font.bank = 0xFD;
    front_draw_colored_text(text, 46, 64, 0x808080);
    pad_model = front_preview.slots[0].object;
    front_font.bank = 0x53;
    if ((sint32)pad_model->action.preview.model_offset >= 0 && (sint16)front_control_view.anim != 1)
        front_update_control_viewer_anim();
}
