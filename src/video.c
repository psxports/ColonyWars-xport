#include "game_functions.h"
#include <stddef.h>

const uint32 video_pal_scale_numerator = 310;
uint32 video_texture_blend = 1;
uint32 video_skip_submission;
uint32 video_standard = VIDEO_NTSC;

typedef char loading_star_layout_check[
    sizeof(LOADING_STAR) == 8 && offsetof(LOADING_STAR, y) == 2 &&
    offsetof(LOADING_STAR, z) == 4 && sizeof(PROJECTION_WORKSPACE) == 2048 ? 1 : -1];

typedef char subdivision_layout_check[
    offsetof(MESH_SUBDIVISION, screen) == 200 && offsetof(MESH_SUBDIVISION, depth) == 300 &&
    offsetof(MESH_SUBDIVISION, uv) == 400 && sizeof(UV) == 2 ? 1 : -1];

typedef char adaptive_depth_offset_check[offsetof(GEOMETRY_WORKSPACE, scratch.adaptive.depth) == 680 ? 1 : -1];
typedef char raw_depth_offset_check[offsetof(GEOMETRY_WORKSPACE, scratch.compact.depth) == 672 ? 1 : -1];

ANIM_MOVIE anim_movie;
GEOMETRY_WORKSPACE geometry_workspace;
PROJECTION_WORKSPACE projection_workspace;
PROJECTION_FLAGS projection_flags;
PROJECTION_WORKSPACE *sky_projection;
VIDEO_ORIGIN video_origin;
VIDEO_ORIGIN video_saved_origin[2];

const VIDEO_VIEW video_default_view = {
    160, 120, 0, 240, 0, 360, 0, 240, 160, 75, 0, 0, 50, 524288
};
VIDEO_VIEW video_view;

sint32 video_init_front(void)
{
    DISPENV environment;
    FUNCTION_MARKER(0x8001EDC0, "SLUS_005.43");
    VSync(0);
    SetDispMask(0);
    ResetGraph(0);
    if (video_standard)
        system_set_video_mode(1);
    SetDefDispEnv(&environment, 0, 0, 640, 480);
    environment.pad0 = (uint8)video_standard;
    environment.isinter = 1;
    environment.isrgb24 = 0;
    VSync(0);
    PutDispEnv(&environment);
    return VSync(30);
}

uint32 render_set_width(uint32 width)
{
    uint32 active;
    uint32 standard;
    FUNCTION_MARKER(0x80022B18, "SLUS_005.43");
    active = scene_loading.active;
    if (active)
        return active;
    standard = video_standard;
    video_view.width = (uint32)(width);
    video_view.height = (uint32)(standard ? 180 : 150);
    width = video_view.width;
    standard = video_view.height;
    return render_init_view(width, standard, 200);
}

uint32 render_init_view(uint32 width, uint32 height, uint32 distance)
{
    uint32 active;
    uint32 index;
    sint32 center_x;
    sint32 center_y;
    FUNCTION_MARKER(0x800224BC, "SLUS_005.43");
    active = scene_loading.active;
    if (active)
        return active;
    video_view.center_x = (sint32)((uint32)((sint32)width / 2));
    video_view.center_y = (sint32)((uint32)((sint32)height / 2));
    video_view.width = (uint32)(width);
    video_view.height = (uint32)(height);
    video_view.projection = (sint32)(distance);
    video_view.half_projection = (sint32)((uint32)((sint32)distance / 2));
    video_view.clip_left = (sint32)(0);
    video_view.clip_top = (sint32)(0);
    video_view.clip_right = (sint32)(width);
    video_view.clip_bottom = (sint32)(height);
    render_init_buffers();
    for (index = 0; index < 4096; ++index)
        w_u16(0x8003DC68 + index * 2, (uint32)rsin((sint32)index));
    light_set_angles(0, 0, 0, 0, 0, 0);
    light_set_angles(1, 0, 0, 0, 0, 0);
    light_set_angles(2, 0, 0, 0, 0, 0);
    center_x = video_view.center_x;
    center_y = video_view.center_y;
    video_view.geom_x = (sint32)((uint32)center_x);
    video_view.geom_y = (sint32)((uint32)center_y);
    SetGeomOffset(center_x, center_y);
    SetGeomScreen(video_view.projection);
    return 8;
}

void system_set_projection_offset(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x80063BE0, "SLUS_005.43");
    SetGeomOffset(x, y);
}

void system_set_projection_distance(sint32 distance)
{
    FUNCTION_MARKER(0x80063C00, "SLUS_005.43");
    SetGeomScreen(distance);
}

sint32 system_set_video_mode(sint32 mode)
{
    FUNCTION_MARKER(0x80073374, "SLUS_005.43");
    return SetVideoMode(mode);
}

uint32 render_set_full_height(uint32 width)
{
    uint32 active;
    uint32 standard;
    uint32 height;
    FUNCTION_MARKER(0x80022AB8, "SLUS_005.43");
    active = scene_loading.active;
    FUNCTION_MARKER(0x80022AC0, "SLUS_005.43");
    if (active)
        return active;
    standard = video_standard;
    video_view.width = (uint32)(width);
    height = standard ? 256 : 240;
    video_view.height = (uint32)(height);
    width = video_view.width;
    height = video_view.height;
    return render_init_view(width, height, 200);
}

uint32 render_set_reduced_height(uint32 width)
{
    uint32 active;
    uint32 standard;
    uint32 height;
    FUNCTION_MARKER(0x80022B78, "SLUS_005.43");
    active = scene_loading.active;
    FUNCTION_MARKER(0x80022B80, "SLUS_005.43");
    if (active)
        return active;
    standard = video_standard;
    video_view.width = (uint32)(width);
    height = standard ? 180 : 160;
    video_view.height = (uint32)(height);
    width = video_view.width;
    height = video_view.height;
    return render_init_view(width, height, 200);
}

void render_set_near_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8002C6C4, "SLUS_005.43");
    video_view.near_depth = (sint32)(depth);
}

void render_set_far_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8002C6D4, "SLUS_005.43");
    video_view.far_depth = (sint32)(depth);
}

void front_apply_display_origin(void)
{
    DISPENV environment;
    uint32 x;
    uint32 y;
    FUNCTION_MARKER(0x800A6E94, "FRONT.OVL");
    gpu_get_display_env(&environment);
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    environment.screen.x = (sint16)x;
    environment.screen.y = (sint16)y;
    w_u16(0x800FB8E0u, x);
    w_u16(0x800FB8E2u, y);
    PutDispEnv(&environment);
}

void front_select_pal_display(void)
{
    DISPENV current;
    DISPENV saved;
    PSX_RECT rectangle;
    uint32 x;
    uint32 y;
    uint32 previous_x;
    uint32 previous_y;
    uint32 counter;
    uint32 total;
    uint32 mode;
    FRONT_LINK *object;
    uint32 word;
    uint32 index;
    sint32 elapsed;
    sint32 divisor;
    sint32 quotient;
    sint32 position;
    FUNCTION_MARKER(0x800A6F04, "FRONT.OVL");
    if (video_standard != 0u)
        return;
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    previous_x = (uint32)video_saved_origin[VIDEO_PAL].x;
    previous_y = (uint32)video_saved_origin[VIDEO_PAL].y;
    video_saved_origin[VIDEO_NTSC].x = (sint32)(x);
    video_saved_origin[VIDEO_NTSC].y = (sint32)(y);
    video_origin.x = (sint32)(previous_x);
    video_origin.y = (sint32)(previous_y);
    if (!gpu_get_display_env(&current))
        abort();
    VSync(0);
    SetDispMask(0);
    for (index = 0u; index < 3u; ++index) {
        PutDrawEnv((DRAWENV *)psx_addr(0x800FB878u, sizeof(DRAWENV)));
        front_swap_render_buffers();
        DrawSync(0);
        VSync(0);
    }
    saved = current;
    current.screen.h = 240;
    PutDispEnv(&current);
    VSync(0);
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 640;
    rectangle.h = 512;
    ClearImage(&rectangle, 0u, 0u, 0u);
    DrawSync(0);
    VSync(0);
    rectangle.x = 0;
    rectangle.y = 511;
    rectangle.w = 640;
    rectangle.h = 2;
    ClearImage(&rectangle, 0u, 0u, 0u);
    DrawSync(0);
    VSync(0);
    VSync(0);
    counter = (uint32)VSync(-1);
    elapsed = (sint32)(counter - front_timing.origin_counter);
    divisor = (sint16)front_timing.field_rate;
    if (divisor == 0 || (elapsed == (sint32)0x80000000u && divisor == -1))
        abort();
    quotient = elapsed / divisor;
    total = front_timing.elapsed_seconds;
    front_timing.frame_counter = (uint32)(counter);
    front_timing.origin_counter = (uint32)(counter);
    front_timing.field_rate = (uint16)(50u);
    video_standard = VIDEO_PAL;
    front_timing.elapsed_seconds = (uint32)(total + (uint32)quotient);
    system_set_video_mode(1);
    VSync(0);
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    mode = video_standard;
    saved.screen.h = 256;
    saved.disp.h = 512;
    saved.screen.x = (sint16)x;
    saved.screen.y = (sint16)y;
    saved.pad0 = (uint8)mode;
    PutDispEnv(&saved);
    for (index = 0u; index < 20u; index += 4u) {
        memcpy(&word, (const uint8 *)&saved + index, 4u);
        w_u32(0x800FB8D8u + index, word);
    }
    object = front_links.draw_panes;
    for (index = 0u; index < 30u; ++index)
        VSync(0);
    front_initialize_background();
    while (object != 0u) {
        position = (sint16)object->y;
        if (position > 400)
            object->y = (uint16)((uint32)position + 32u);
        object = object->next_pane;
    }
    SetDispMask(1);
}

void front_select_ntsc_display(void)
{
    DISPENV current;
    DISPENV saved;
    PSX_RECT rectangle;
    uint32 x;
    uint32 y;
    uint32 previous_x;
    uint32 previous_y;
    uint32 counter;
    uint32 total;
    uint32 mode;
    FRONT_LINK *object;
    uint32 word;
    uint32 index;
    sint32 elapsed;
    sint32 divisor;
    sint32 quotient;
    sint32 position;
    FUNCTION_MARKER(0x800A729C, "FRONT.OVL");
    if (video_standard == 0u)
        return;
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    previous_x = (uint32)video_saved_origin[VIDEO_NTSC].x;
    previous_y = (uint32)video_saved_origin[VIDEO_NTSC].y;
    video_saved_origin[VIDEO_PAL].x = (sint32)(x);
    video_saved_origin[VIDEO_PAL].y = (sint32)(y);
    video_origin.x = (sint32)(previous_x);
    video_origin.y = (sint32)(previous_y);
    if (!gpu_get_display_env(&current))
        abort();
    VSync(0);
    SetDispMask(0);
    for (index = 0u; index < 3u; ++index) {
        PutDrawEnv((DRAWENV *)psx_addr(0x800FB878u, sizeof(DRAWENV)));
        front_swap_render_buffers();
        DrawSync(0);
        VSync(0);
    }
    saved = current;
    current.screen.h = 240;
    PutDispEnv(&current);
    VSync(0);
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 640;
    rectangle.h = 512;
    ClearImage(&rectangle, 0u, 0u, 0u);
    DrawSync(0);
    VSync(0);
    VSync(0);
    counter = (uint32)VSync(-1);
    elapsed = (sint32)(counter - front_timing.origin_counter);
    divisor = (sint16)front_timing.field_rate;
    if (divisor == 0 || (elapsed == (sint32)0x80000000u && divisor == -1))
        abort();
    quotient = elapsed / divisor;
    total = front_timing.elapsed_seconds;
    front_timing.frame_counter = (uint32)(counter);
    front_timing.origin_counter = (uint32)(counter);
    video_standard = VIDEO_NTSC;
    front_timing.field_rate = (uint16)(60u);
    front_timing.elapsed_seconds = (uint32)(total + (uint32)quotient);
    system_set_video_mode(0);
    VSync(0);
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    mode = video_standard;
    saved.screen.x = (sint16)x;
    saved.screen.y = (sint16)y;
    saved.pad0 = (uint8)mode;
    PutDispEnv(&saved);
    for (index = 0u; index < 20u; index += 4u) {
        memcpy(&word, (const uint8 *)&saved + index, 4u);
        w_u32(0x800FB8D8u + index, word);
    }
    for (index = 0u; index < 30u; ++index)
        VSync(0);
    front_initialize_background();
    object = front_links.draw_panes;
    while (object != 0u) {
        position = (sint16)object->y;
        if (position > 400)
            object->y = (uint16)((uint32)position - 32u);
        object = object->next_pane;
    }
    SetDispMask(1);
}
