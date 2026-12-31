#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static uint32 render_init_view(uint32 width, uint32 height, uint32 distance);
static sint32 system_set_video_mode(sint32 mode);
static void render_init_buffers(void);

RENDER_STATE render_state;
FRONT_RENDER front_render;

static uint32 render_words[2][RENDER_LIST_BYTES / sizeof(uint32)];
static uint32 front_words[2][FRONT_LIST_ENTRIES * sizeof(POLY_GT4) / sizeof(uint32)];

static void render_open_list(PACKET_LIST *list, uint32 *words, uint32 capacity)
{
    if (!gpu_register_packet_range(words, capacity))
        abort();
    list->words = words;
    list->capacity = capacity;
    list->used = 0;
}

void *render_packet_at(PACKET_LIST *list, uint32 offset, uint32 size)
{
    if (!list || !list->words || offset & 3 || offset > list->capacity || size > list->capacity - offset)
        abort();
    return list->words + offset / sizeof(uint32);
}

const uint32 video_pal_scale_numerator = 310;
uint32 video_tex_blend = 1;
static uint32 video_skip_submission;
uint32 video_standard = VIDEO_NTSC;

typedef char loading_star_layout_check[sizeof(LOADING_STAR) == 8 && offsetof(LOADING_STAR, y) == 2 && offsetof(LOADING_STAR, z) == 4 && sizeof(PROJECTION_WORKSPACE) == 2048 ? 1 : -1];

typedef char subdivision_layout_check[offsetof(MESH_SUBDIVISION, scr) == 200 && offsetof(MESH_SUBDIVISION, depth) == 300 && offsetof(MESH_SUBDIVISION, uv) == 400 && sizeof(UV) == 2 ? 1 : -1];

typedef char adaptive_depth_offset_check[offsetof(GEOMETRY_WORKSPACE, scratch.adaptive.depth) == 680 ? 1 : -1];
typedef char raw_depth_offset_check[offsetof(GEOMETRY_WORKSPACE, scratch.compact.depth) == 672 ? 1 : -1];

GEOMETRY_WORKSPACE geometry_workspace;
PROJECTION_WORKSPACE proj_workspace;
PROJECTION_FLAGS proj_flags;
CURVE_TABLES curve_tables;
PROJECTION_WORKSPACE *sky_proj;
VIDEO_ORIGIN video_origin;
VIDEO_ORIGIN video_saved_origin[2];

const VIDEO_VIEW video_default_view = {160, 120, 0, 240, 0, 360, 0, 240, 160, 75, 0, 0, 50, 524288};
VIDEO_VIEW video_view;
sint16 render_s_table[4096];

sint32 video_init_front(void)
{
    DISPENV disp;
    FUNCTION_MARKER(0x8001EDC0, "SLUS_005.43");
    frame_advance(1);
    SetDispMask(0);
    ResetGraph(0);
    if (video_standard)
        system_set_video_mode(1);
    SetDefDispEnv(&disp, 0, 0, 640, 480);
    disp.pad0 = (uint8)video_standard;
    disp.isinter = 1;
    disp.isrgb24 = 0;
    frame_advance(1);
    PutDispEnv(&disp);
    return frame_advance(30);
}

uint32 render_set_width(uint32 width)
{
    uint32 loading_active;
    uint32 standard;
    FUNCTION_MARKER(0x80022B18, "SLUS_005.43");
    loading_active = scene_loading.active;
    if (loading_active)
        return loading_active;
    standard = video_standard;
    video_view.width = width;
    video_view.height = (standard ? 180 : 150);
    width = video_view.width;
    return render_init_view(width, video_view.height, 200);
}

static uint32 render_init_view(uint32 width, uint32 height, uint32 distance)
{
    uint32 loading_active;
    uint32 angle;
    sint32 center_x;
    sint32 center_y;
    FUNCTION_MARKER(0x800224BC, "SLUS_005.43");
    loading_active = scene_loading.active;
    if (loading_active)
        return loading_active;
    video_view.center_x = ((uint32)((sint32)width / 2));
    video_view.center_y = ((uint32)((sint32)height / 2));
    video_view.width = width;
    video_view.height = height;
    video_view.proj = distance;
    video_view.half_proj = ((uint32)((sint32)distance / 2));
    video_view.clip_left = 0;
    video_view.clip_top = 0;
    video_view.clip_right = width;
    video_view.clip_bottom = height;
    render_init_buffers();
    for (angle = 0; angle < 4096; ++angle)
    {
        render_s_table[angle] = (sint16)rsin((sint32)angle);
    }
    light_set_angles(0, 0, 0, 0, 0, 0);
    light_set_angles(1, 0, 0, 0, 0, 0);
    light_set_angles(2, 0, 0, 0, 0, 0);
    center_x = video_view.center_x;
    center_y = video_view.center_y;
    video_view.geom_x = ((uint32)center_x);
    video_view.geom_y = ((uint32)center_y);
    SetGeomOffset(center_x, center_y);
    SetGeomScreen(video_view.proj);
    return 8;
}

void system_set_proj_offset(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x80063BE0, "SLUS_005.43");
    SetGeomOffset(x, y);
}

void system_set_proj_distance(sint32 distance)
{
    FUNCTION_MARKER(0x80063C00, "SLUS_005.43");
    SetGeomScreen(distance);
}

static sint32 system_set_video_mode(sint32 mode)
{
    FUNCTION_MARKER(0x80073374, "SLUS_005.43");
    return SetVideoMode(mode);
}

uint32 render_set_full_height(uint32 width)
{
    uint32 loading_active;
    uint32 standard;
    FUNCTION_MARKER(0x80022AB8, "SLUS_005.43");
    loading_active = scene_loading.active;
    FUNCTION_MARKER(0x80022AC0, "SLUS_005.43");
    if (loading_active)
        return loading_active;
    standard = video_standard;
    video_view.width = width;
    video_view.height = (standard ? 256 : 240);
    width = video_view.width;
    return render_init_view(width, video_view.height, 200);
}

uint32 render_set_reduced_height(uint32 width)
{
    uint32 loading_active;
    uint32 standard;
    FUNCTION_MARKER(0x80022B78, "SLUS_005.43");
    loading_active = scene_loading.active;
    FUNCTION_MARKER(0x80022B80, "SLUS_005.43");
    if (loading_active)
        return loading_active;
    standard = video_standard;
    video_view.width = width;
    video_view.height = (standard ? 180 : 160);
    width = video_view.width;
    return render_init_view(width, video_view.height, 200);
}

void render_set_near_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8002C6C4, "SLUS_005.43");
    video_view.near_depth = depth;
}

void render_set_far_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8002C6D4, "SLUS_005.43");
    video_view.far_depth = depth;
}

void front_apply_disp_origin(void)
{
    DISPENV disp;
    uint32 x;
    uint32 y;
    FUNCTION_MARKER(0x800A6E94, "FRONT.OVL");
    gpu_get_display_env(&disp);
    x = video_origin.x;
    y = video_origin.y;
    disp.screen.x = (sint16)x;
    disp.screen.y = (sint16)y;
    front_render.disp.screen.x = (sint16)x;
    front_render.disp.screen.y = (sint16)y;
    PutDispEnv(&disp);
}

static void front_prepare_disp_switch(uint32 src, uint32 dst, DISPENV *saved)
{
    DISPENV cur;
    PSX_RECT rect;
    uint32 x, y, saved_x, saved_y, swap_idx;

    x = video_origin.x;
    y = video_origin.y;
    saved_x = video_saved_origin[dst].x;
    saved_y = video_saved_origin[dst].y;
    video_saved_origin[src].x = x;
    video_saved_origin[src].y = y;
    video_origin.x = saved_x;
    video_origin.y = saved_y;
    if (!gpu_get_display_env(&cur))
        abort();
    frame_advance(1);
    SetDispMask(0);
    for (swap_idx = 0; swap_idx < 3; ++swap_idx)
    {
        PutDrawEnv(&front_render.draw);
        front_swap_render_buffers();
        DrawSync(0);
        frame_advance(1);
    }
    *saved = cur;
    cur.screen.h = 240;
    PutDispEnv(&cur);
    frame_advance(1);
    rect.x = 0;
    rect.y = 0;
    rect.w = 640;
    rect.h = 512;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    frame_advance(1);
}

void front_select_pal_disp(void)
{
    DISPENV saved;
    PSX_RECT rect;
    uint32 x;
    uint32 y;
    uint32 frame_tick;
    uint32 prev_seconds;
    uint32 mode;
    FRONT_LINK *pane;
    uint32 wait_idx;
    sint32 elapsed_fields;
    sint32 field_rate;
    sint32 elapsed_seconds;
    sint32 pane_y;
    FUNCTION_MARKER(0x800A6F04, "FRONT.OVL");
    if (video_standard != 0)
        return;
    front_prepare_disp_switch(VIDEO_NTSC, VIDEO_PAL, &saved);
    rect.x = 0;
    rect.y = 511;
    rect.w = 640;
    rect.h = 2;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    frame_advance(1);
    frame_advance(1);
    frame_tick = (uint32)xport_frame();
    elapsed_fields = frame_tick - front_timing.origin_counter;
    field_rate = (sint16)front_timing.field_rate;
    if (field_rate == 0 || elapsed_fields == (sint32)0x80000000 && field_rate == -1)
        abort();
    elapsed_seconds = elapsed_fields / field_rate;
    prev_seconds = front_timing.elapsed_seconds;
    front_timing.frame_counter = frame_tick;
    front_timing.origin_counter = frame_tick;
    front_timing.field_rate = (uint16)50;
    video_standard = VIDEO_PAL;
    front_timing.elapsed_seconds = prev_seconds + elapsed_seconds;
    system_set_video_mode(1);
    frame_advance(1);
    x = video_origin.x;
    y = video_origin.y;
    mode = video_standard;
    saved.screen.h = 256;
    saved.disp.h = 512;
    saved.screen.x = (sint16)x;
    saved.screen.y = (sint16)y;
    saved.pad0 = (uint8)mode;
    PutDispEnv(&saved);
    front_render.disp = saved;
    pane = front_links.draw_panes;
    for (wait_idx = 0; wait_idx < 30; ++wait_idx)
    {
        frame_advance(1);
    }
    front_init_background();
    while (pane != 0)
    {
        pane_y = (sint16)pane->y;
        if (pane_y > 400)
            pane->y = (uint16)(pane_y + 32u);
        pane = pane->next_pane;
    }
    SetDispMask(1);
}

void front_select_ntsc_disp(void)
{
    DISPENV saved;
    uint32 y;
    uint32 frame_tick;
    uint32 prev_seconds;
    uint32 mode;
    FRONT_LINK *pane;
    uint32 wait_idx;
    sint32 elapsed_fields;
    sint32 field_rate;
    sint32 elapsed_seconds;
    sint32 pane_y;
    FUNCTION_MARKER(0x800A729C, "FRONT.OVL");
    if (video_standard == 0)
        return;
    front_prepare_disp_switch(VIDEO_PAL, VIDEO_NTSC, &saved);
    frame_advance(1);
    frame_tick = (uint32)xport_frame();
    elapsed_fields = frame_tick - front_timing.origin_counter;
    field_rate = (sint16)front_timing.field_rate;
    if (field_rate == 0 || elapsed_fields == (sint32)0x80000000 && field_rate == -1)
        abort();
    elapsed_seconds = elapsed_fields / field_rate;
    prev_seconds = front_timing.elapsed_seconds;
    front_timing.frame_counter = frame_tick;
    front_timing.origin_counter = frame_tick;
    video_standard = VIDEO_NTSC;
    front_timing.field_rate = (uint16)60;
    front_timing.elapsed_seconds = prev_seconds + elapsed_seconds;
    system_set_video_mode(0);
    frame_advance(1);
    y = video_origin.y;
    mode = video_standard;
    saved.screen.x = (sint16)((uint32)video_origin.x);
    saved.screen.y = (sint16)y;
    saved.pad0 = (uint8)mode;
    PutDispEnv(&saved);
    front_render.disp = saved;
    for (wait_idx = 0; wait_idx < 30; ++wait_idx)
    {
        frame_advance(1);
    }
    front_init_background();
    pane = front_links.draw_panes;
    while (pane != 0)
    {
        pane_y = (sint16)pane->y;
        if (pane_y > 400)
            pane->y = (uint16)(pane_y - 32u);
        pane = pane->next_pane;
    }
    SetDispMask(1);
}

void render_enqueue(uint32 *entry, void *packet, RENDER_LAYER layer)
{
    if (hd_active())
        hd_enqueue(packet, layer, 0);
    else
        AddPrim(entry, packet);
}

void render_effect(uint32 *entry, void *packet, sint32 depth)
{
    if (hd_active())
        hd_enqueue(packet, LAYER_EFFECT, depth);
    else
        AddPrim(entry, packet);
}

void front_enqueue(uint32 plane, void *packet)
{
    if (!hd_active())
    {
        uint32 *entry = front_bucket(plane);
        AddPrim(entry, packet);
        return;
    }
    RENDER_LAYER layer = plane == 0 ? LAYER_TEXT : plane == 1 ? LAYER_INTERFACE : plane == front_render.last_bucket ? LAYER_SKY : plane + 1 == front_render.last_bucket ? LAYER_BACKGROUND : LAYER_EFFECT;
    hd_enqueue(packet, layer, 0);
}

uint32 *render_bucket(uint32 idx)
{
    XASSERT(idx < render_state.ot_count);
    if (idx >= render_state.ot_count)
        abort();
    return render_state.ot_base + idx;
}

uint32 *front_bucket(uint32 idx)
{
    XASSERT(idx < FRONT_BUCKETS);
    if (idx >= FRONT_BUCKETS)
        abort();
    return front_render.active->ot + idx;
}

void render_begin_buffer(uint32 entries)
{
    RENDER_BUFFER *buffer = render_state.active == &render_state.buffers[0] ? &render_state.buffers[1] : &render_state.buffers[0];
    if (entries == 0 || entries > RENDER_BUCKETS)
        abort();
    render_state.active = buffer;
    if (!hd_selected())
    {
        if (!gpu_register_packet_range(buffer->ot, sizeof(buffer->ot)))
            abort();
        ClearOTagR(buffer->ot, (sint32)entries);
    }
    render_state.last_bucket = entries - 1;
    render_state.line_depth = -1;
    render_state.ot_base = hd_selected() ? NULL : buffer->ot + 1;
    render_state.ot_count = RENDER_BUCKETS - 1;
    render_state.list = &buffer->list;
    buffer->list.used = 0;
}

static void render_init_buffers(void)
{
    RENDER_BUFFER *buffer0 = &render_state.buffers[0];
    RENDER_BUFFER *buffer1 = &render_state.buffers[1];
    uint32 pal_mode;
    uint32 ox, oy, disp_height;
    uint32 centered_y;
    sint32 height;
    FUNCTION_MARKER(0x8002261C, "SLUS_005.43");
    if (scene_loading.active)
        return;
    ResetGraph(1);
    pal_mode = video_standard;
    video_skip_submission = 1;
    SetVideoMode(pal_mode != 0);
    height = video_view.height;
    if (height >= 480)
    {
        SetDefDrawEnv(&buffer0->draw, 0, 0, (sint32)video_view.width, height);
        SetDefDrawEnv(&buffer1->draw, 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        SetDefDispEnv(&buffer0->disp, 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        SetDefDispEnv(&buffer1->disp, 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        buffer0->disp.isinter = 1;
        buffer1->disp.isinter = 1;
    }
    else
    {
        SetDefDrawEnv(&buffer0->draw, 0, 0, (sint32)video_view.width, height);
        SetDefDrawEnv(&buffer1->draw, 0, 256, (sint32)video_view.width, (sint32)video_view.height);
        SetDefDispEnv(&buffer0->disp, 0, 256, (sint32)video_view.width, (sint32)video_view.height);
        SetDefDispEnv(&buffer1->disp, 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        buffer0->disp.isinter = 0;
        buffer1->disp.isinter = 0;
    }
    height = video_view.height;
    if (height < 240)
    {
        pal_mode = video_standard;
        ox = (uint16)video_origin.x;
        buffer1->disp.screen.x = (sint16)ox;
        buffer0->disp.screen.x = (sint16)ox;
        centered_y = video_origin.y;
        buffer1->disp.screen.h = (sint16)height;
        buffer0->disp.screen.h = (sint16)height;
        centered_y += (uint32)((sint32)((pal_mode ? 256 : 240u) - height) >> 1);
        buffer1->disp.screen.y = (sint16)centered_y;
        buffer0->disp.screen.y = (sint16)centered_y;
    }
    else
    {
        ox = (uint16)video_origin.x;
        buffer1->disp.screen.x = (sint16)ox;
        buffer0->disp.screen.x = (sint16)ox;
        oy = (uint16)video_origin.y;
        buffer1->disp.screen.h = (sint16)height;
        buffer0->disp.screen.h = (sint16)height;
        buffer1->disp.screen.y = (sint16)oy;
        buffer0->disp.screen.y = (sint16)oy;
    }
    if (video_standard)
    {
        disp_height = (uint16)video_view.height;
        buffer1->disp.disp.h = (sint16)disp_height;
        buffer0->disp.disp.h = (sint16)disp_height;
    }
    // the original stores the video standard in the first padding byte
    buffer0->disp.pad0 = (uint8)video_standard;
    buffer1->disp.pad0 = (uint8)video_standard;
    buffer0->disp.isrgb24 = 0;
    buffer1->disp.isrgb24 = 0;
    buffer0->draw.isbg = 1;
    buffer0->draw.r0 = 0;
    buffer0->draw.g0 = 0;
    buffer0->draw.b0 = 0;
    buffer1->draw.isbg = 1;
    buffer1->draw.r0 = 0;
    buffer1->draw.g0 = 0;
    buffer1->draw.b0 = 0;
    render_state.active = buffer0;
}

void render_set_clear_color(uint32 r, uint32 g, uint32 b)
{
    uint32 buffer_idx;
    FUNCTION_MARKER(0x80022A3C, "SLUS_005.43");
    if (scene_loading.active)
        return;
    for (buffer_idx = 0; buffer_idx < 2; ++buffer_idx)
    {
        DRAWENV *draw = &render_state.buffers[buffer_idx].draw;
        draw->r0 = (uint8)r;
        draw->g0 = (uint8)g;
        draw->b0 = (uint8)b;
    }
}

void render_alloc_buffers(void)
{
    uint32 buffer_idx;
    FUNCTION_MARKER(0x80021CF4, "SLUS_005.43");
    render_state.reservation = heap_alloc_back(sizeof(render_words));
    for (buffer_idx = 0; buffer_idx < 2; ++buffer_idx)
    {
        render_open_list(&render_state.buffers[buffer_idx].list, render_words[buffer_idx], sizeof(render_words[buffer_idx]));
        render_words[buffer_idx][0x18FFC / sizeof(uint32)] = 0x12345678;
    }
}

void render_free_buffers(void)
{
    FUNCTION_MARKER(0x80021D80, "SLUS_005.43");
    heap_free(render_state.reservation);
    render_state.reservation = 0;
    render_state.buffers[0].list = (PACKET_LIST){0};
    render_state.buffers[1].list = (PACKET_LIST){0};
    render_state.list = NULL;
}

void render_check_lists(void)
{
    FUNCTION_MARKER(0x80021DAC, "SLUS_005.43");
    if (render_words[0][0x18FFC / sizeof(uint32)] != 0x12345678)
        diagnostic_report(330, 0x80011BE0, (intptr)0x80011BF8);
    if (render_words[1][0x18FFC / sizeof(uint32)] != 0x12345678)
        diagnostic_report(330, 0x80011BFC, (intptr)0x80011BF8);
}

void render_select_buffer(uint32 entries)
{
    FUNCTION_MARKER(0x80021AE8, "SLUS_005.43");
    render_begin_buffer(entries);
}

void render_swap_buffers(void)
{
    FUNCTION_MARKER(0x800127C0, "SLUS_005.43");
    scene_loading.buffer_phase ^= 1;
    render_begin_buffer(RENDER_BUCKETS);
}

uint32 render_submit_frame(void)
{
    DR_MODE *draw_mode;
    uint32 skip, next_frame;
    uint32 *ot;
    uint32 packet_offset;
    uint32 last_bucket;
    uint16 tpage;
    FUNCTION_MARKER(0x80021BBC, "SLUS_005.43");
    skip = video_skip_submission;
    FUNCTION_MARKER(0x80021BC4, "SLUS_005.43");
    if (skip)
    {
        // never publish a partial scene without the matching screen primitives
        if (hd_active())
            hd_cancel_step();
        video_skip_submission = 0;
        return skip;
    }
    render_check_lists();
    sound_tick();
    DrawSync(0);
    PutDrawEnv(&render_state.active->draw);
    PutDispEnv(&render_state.active->disp);
    packet_offset = render_state.list->used;
    tpage = GetTPage(0, 1, 0, 0);
    draw_mode = render_packet_at(render_state.list, packet_offset, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 1, 1, tpage, NULL);
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(hd_active() ? NULL : ot + 4430, draw_mode, LAYER_SKY);
    last_bucket = render_state.last_bucket;
    ot = hd_active() ? NULL : render_state.active->ot;
    render_state.list->used = packet_offset + 12;
    if (hd_active())
        hd_submit_screen(&render_state.active->draw);
    else
        DrawOTag(ot + last_bucket);
    next_frame = frame_number + 1;
    frame_number = next_frame;
    return next_frame;
}

static sint32 front_allocate_render_buffer(FRONT_BUFFER *buffer, uint32 capacity)
{
    uint32 buffer_idx = buffer == &front_render.buffers[0] ? 0 : 1;
    FUNCTION_MARKER(0x8009BA74, "FRONT.OVL");
    if (capacity != FRONT_LIST_ENTRIES)
        abort();
    buffer->reservation = heap_alloc_back(sizeof(front_words[buffer_idx]));
    render_open_list(&buffer->list, front_words[buffer_idx], sizeof(front_words[buffer_idx]));
    return buffer->reservation != 0;
}

static void front_free_render_buffer(FRONT_BUFFER *buffer)
{
    FUNCTION_MARKER(0x8009BBA4, "FRONT.OVL");
    heap_free(buffer->reservation);
    buffer->reservation = 0;
    if (render_state.list == &buffer->list)
        render_state.list = NULL;
    buffer->list = (PACKET_LIST){0};
}

static void front_clear_og(uint32 *table, uint32 entries)
{
    if (!gpu_register_packet_range(table, sizeof(front_render.active->ot)))
        abort();
    ClearOTagR(table, (sint32)entries);
}

void front_swap_render_buffers(void)
{
    FRONT_BUFFER *prev;
    FUNCTION_MARKER(0x8009B9EC, "FRONT.OVL");
    if (hd_active())
    {
        hd_submit_screen(&front_render.draw);
        hd_end_step();
    }
    else
        DrawOTag(front_render.active->ot + front_render.last_bucket);
    prev = front_render.active;
    front_render.active = front_render.spare;
    front_render.last_bucket = front_render.next_last_bucket;
    front_render.spare = prev;
    front_render.active->list.used = 0;
    frame_select_renderer();
    if (hd_selected())
        hd_begin_menu();
    else
        front_clear_og(front_render.active->ot, front_render.last_bucket + 1);
}

void front_set_ot_size(uint32 entries)
{
    FUNCTION_MARKER(0x8009BA60, "FRONT.OVL");
    if (entries == 0 || entries > FRONT_BUCKETS)
        abort();
    front_render.next_last_bucket = entries - 1;
}

void front_init_render_buffers(uint32 entries, uint32 capacity)
{
    uint32 bucket_count;
    uint32 *spare_ot;
    FUNCTION_MARKER(0x8009BAB8, "FRONT.OVL");
    if (entries == 0 || entries > FRONT_BUCKETS)
        abort();
    front_render.last_bucket = entries - 1;
    front_render.next_last_bucket = entries - 1;
    if (!front_allocate_render_buffer(&front_render.buffers[0], capacity))
        diagnostic_report(501, 0x80086AD0, 0);
    if (!front_allocate_render_buffer(&front_render.buffers[1], capacity))
        diagnostic_report(501, 0x80086AD0, 0);
    bucket_count = front_render.last_bucket;
    front_render.active = &front_render.buffers[0];
    front_render.spare = &front_render.buffers[1];
    frame_select_renderer();
    if (hd_selected())
        hd_begin_menu();
    else
    {
        ++bucket_count;
        front_clear_og(front_render.active->ot, bucket_count);
        spare_ot = front_render.spare->ot;
        front_clear_og(spare_ot, bucket_count);
    }
    front_swap_render_buffers();
    front_swap_render_buffers();
}

void front_close_render_buffers(void)
{
    FUNCTION_MARKER(0x8009BBD8, "FRONT.OVL");
    front_render.last_bucket = 0;
    front_free_render_buffer(&front_render.buffers[0]);
    front_free_render_buffer(&front_render.buffers[1]);
}

typedef struct TEXTURE_REGIONS
{
    sint16 height[32][64];
    sint16 clut_x[32];
    uint32 initialized;
} TEXTURE_REGIONS;

static TEXTURE_REGIONS tex_regions;

static sint32 tex_reserve_page(uint32 page)
{
    uint32 word_x;
    FUNCTION_MARKER(0x80030BF4, "SLUS_005.43");
    for (word_x = 0; word_x < 64; ++word_x)
    {
        tex_regions.height[page][word_x] = 255;
    }
    return 0;
}

static sint32 tex_set_heights(uint32 word_x, sint32 end_x, uint32 height, uint32 page)
{
    FUNCTION_MARKER(0x80030C28, "SLUS_005.43");
    if ((sint32)word_x >= end_x)
        return (sint32)(word_x << 6);
    do
    {
        tex_regions.height[page][word_x] = (sint16)height;
        ++word_x;
    } while ((sint32)word_x < end_x);
    return 0;
}

static sint32 tex_max_height(uint32 start_x, sint32 width, uint32 page)
{
    uint32 word_offset;
    sint32 max_height = 0;
    sint32 cur_height;
    FUNCTION_MARKER(0x80030A30, "SLUS_005.43");
    for (word_offset = 0; (sint32)word_offset < width; ++word_offset)
    {
        cur_height = tex_regions.height[page][start_x + word_offset];
        if (max_height < cur_height)
            max_height = cur_height;
    }
    return max_height;
}

static sint32 tex_find_span(sint32 count, sint32 height, sint32 page)
{
    uint32 word_x = 0;
    uint32 word_offset;
    sint32 ceiling = page < 16 ? 256 : 242;
    sint32 last_x = 64 - (uint32)count;
    sint32 used_height;
    sint32 blocked;
    FUNCTION_MARKER(0x80030968, "SLUS_005.43");
    if (last_x < 0)
        return -1;
    for (;;)
    {
        used_height = tex_regions.height[page][word_x];
        if (ceiling - used_height >= height)
        {
            blocked = 0;
            word_offset = 0;
            while ((sint32)word_offset < count)
            {
                used_height = tex_regions.height[page][word_x + word_offset];
                ++word_offset;
                if (ceiling - used_height < height)
                {
                    blocked = 1;
                    break;
                }
            }
            if (!blocked)
                return (sint32)word_x;
        }
        ++word_x;
        if (last_x < (sint32)word_x)
            return -1;
    }
}

static sint32 tex_page_empty(uint32 page)
{
    uint32 word_x;
    FUNCTION_MARKER(0x80030754, "SLUS_005.43");
    for (word_x = 0; word_x < 64; ++word_x)
    {
        if (tex_regions.height[page][word_x])
            return 0;
    }
    return 1;
}

static uint32 tex_alloc_region(sint32 width, sint32 height)
{
    uint32 page;
    sint32 word_x;
    sint32 y;
    sint32 i;
    FUNCTION_MARKER(0x80030794, "SLUS_005.43");
    if (width <= 0 || width > 64)
        return 0xFFFFFFFF;
    if (width < 64)
    {
        for (page = 0; page < 32; ++page)
        {
            word_x = tex_find_span(width, height, (sint32)page);
            if (word_x != -1)
            {
                y = tex_max_height(word_x, width, page);
                tex_set_heights(word_x, (sint32)((uint32)word_x + (uint32)width), y + (uint32)height, page);
                return word_x + ((page & 15) << 6) | (y + ((page >> 4) << 8)) << 16;
            }
        }
        return 0xFFFFFFFF;
    }
    for (page = 0; page < 15; ++page)
    {
        if (tex_page_empty(page) && tex_page_empty(page + 1))
        {
            tex_set_heights(0, width, tex_max_height(0, width, page) + (uint32)height, page);
            return (page & 15) << 6 | (page / 16) << 16;
        }
    }
    page = 16;
    for (;;)
    {
        if (tex_page_empty(page) && tex_page_empty(page + 1))
            break;
        if (++page >= 31)
            return 0xFFFFFFFF;
    }
    for (i = 0; i < (sint32)((uint32)width + 63) >> 6; ++i)
    {
        tex_reserve_page(page + i);
    }
    return (page & 15) << 6 | (page / 16) << 24;
}

sint32 tex_reset_regions(void)
{
    sint32 page;
    uint32 mission_id;
    FUNCTION_MARKER(0x80030A94, "SLUS_005.43");
    tex_regions.initialized = 1;
    memset(tex_regions.height, 0, sizeof(tex_regions.height));
    for (page = 31; page >= 0; --page)
    {
        tex_regions.clut_x[page] = 512;
    }
    for (page = 0; page < 8; ++page)
    {
        tex_reserve_page(page);
        tex_reserve_page(page + 16);
    }
    tex_reserve_page(21);
    tex_reserve_page(22);
    tex_reserve_page(23);
    tex_reserve_page(24);
    tex_reserve_page(25);
    tex_reserve_page(26);
    if ((sint16)campaign_progress.cur.chapter == 2)
        return tex_reserve_page(27);
    mission_id = campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16;
    switch (mission_id)
    {
        case 0x10003:
        case 0x20003:
        case 0x40006:
        case 0x30007:
        case 0x10009:
        case 0x50009:
        case 0x4000B:
        case 0x1000D:
        case 0x20011:
            return tex_reserve_page(27);
        default:
            return 0x20011;
    }
}

void front_reset_tex_regions(void)
{
    tex_regions.initialized = 1;
    memset(tex_regions.height, 0, sizeof(tex_regions.height));
    for (uint32 clut_row = 27; clut_row < 32; ++clut_row)
    {
        tex_regions.clut_x[clut_row] = 640;
    }
    for (uint32 page = 0; page < 10; ++page)
    {
        tex_reserve_page(page);
        tex_reserve_page(page + 16);
    }
    for (uint32 page = 21; page < 28; ++page)
    {
        tex_reserve_page(page);
    }
}

uint32 tex_place(TEX_INFO *tex, uint32 placement)
{
    uint32 img_x;
    uint32 vram_xy;
    sint32 clut_row;
    sint32 clut_x;
    FUNCTION_MARKER(0x80030610, "SLUS_005.43");
    FUNCTION_MARKER(0x80030618, "SLUS_005.43");
    if (!tex_regions.initialized)
        tex_reset_regions();
    if (placement == 0 || placement == 2)
    {
        for (clut_row = 31; clut_row >= 0; --clut_row)
        {
            clut_x = tex_regions.clut_x[clut_row];
            if (clut_x + (uint16)tex->clut.w < 1024)
            {
                tex->clut.x = (sint16)clut_x;
                tex->clut.y = (sint16)(clut_row + 480);
                tex_regions.clut_x[clut_row] = (sint16)(clut_x + (uint16)tex->clut.w);
                break;
            }
        }
        if (clut_row == -1)
            diagnostic_report(3, 0x80011F08, 0x80011F28);
    }
    img_x = 0;
    if (placement - 1 < 2)
    {
        vram_xy = tex_alloc_region((uint16)tex->img_rect.w, (uint16)tex->img_rect.h);
        if (vram_xy == 0xFFFFFFFF)
            diagnostic_report(4, 0x80011F2C, 0x80011F28);
        img_x = vram_xy & 0xFFFF;
        tex->img_rect.x = (sint16)img_x;
        tex->img_rect.y = (sint16)((sint32)vram_xy >> 16);
    }
    return img_x;
}

sint32 render_reset(void)
{
    FUNCTION_MARKER(0x8001F970, "SLUS_005.43");
    return ResetGraph(3);
}

uint32 *render_ot_entry(sint32 depth)
{
    uint32 *ot_entry;
    if (depth < 0x4000)
    {
        if (depth < 0)
            depth = 0;
        ot_entry = render_bucket(((uint32)depth >> 6) + 64);
    }
    else
        ot_entry = render_bucket((((uint32)depth & 0x3FFFFE) >> 11) + 320);
    return ot_entry;
}

uint32 render_insert_prim(sint32 depth, void *packet)
{
    uint32 *ot_entry;
    FUNCTION_MARKER(0x8002F0BC, "SLUS_005.43");
    if (hd_active())
    {
        render_effect(NULL, packet, depth);
        return 0;
    }
    ot_entry = render_ot_entry(depth);
    AddPrim(ot_entry, packet);
    return *ot_entry;
}

void scene_status_disabled(void)
{
    FUNCTION_MARKER(0x8001231C, "SLUS_005.43");
    /* Original entry jumps over the entire drawing block */
}

void gte_save_data(uint32 registers[32])
{
    uint32 reg_idx;
    FUNCTION_MARKER(0x8001DF64, "SLUS_005.43");
    for (reg_idx = 0; reg_idx < 32; ++reg_idx)
    {
        registers[reg_idx] = xport_gte_read_data(reg_idx);
    }
}

void gte_restore_data(const uint32 registers[32])
{
    uint32 reg_idx;
    FUNCTION_MARKER(0x8001E048, "SLUS_005.43");
    for (reg_idx = 0; reg_idx < 32; ++reg_idx)
    {
        xport_gte_write_data(reg_idx, registers[reg_idx]);
    }
}

void render_init_lights(void)
{
    MATRIX light_matrix = {0};
    FUNCTION_MARKER(0x8001206C, "SLUS_005.43");
    light_matrix.m[0][0] = ONE;
    light_matrix.m[1][0] = 0;
    light_matrix.m[2][0] = 0;
    light_matrix.m[0][1] = 0;
    light_matrix.m[1][1] = ONE;
    light_matrix.m[2][1] = 0;
    light_matrix.m[0][2] = 0;
    light_matrix.m[1][2] = 0;
    light_matrix.m[2][2] = ONE;
    SetLightMatrix(&light_matrix);
    render_set_clear_color(0, 0, 0);
    SetBackColor(48, 48, 48);
    light_set_color(0, 192, 64, 0);
    light_set_dir(0, ONE, 0, 0);
    light_set_color(1, 192, 64, 0);
    light_set_dir(1, 0, ONE, 0);
    light_set_color(2, 192, 64, 0);
    light_set_dir(2, 0, 0, ONE);
}

void render_present_frame(void)
{
    uint32 *ot;
    DR_MODE *mode;
    TILE *tile;
    uint32 fade_color;
    uint16 tpage;
    FUNCTION_MARKER(0x800128B0, "SLUS_005.43");
    PutDrawEnv(&render_state.active->draw);
    // show the completed loading page even when the previous page was rendered in HD
    RENDER_BUFFER *shown = render_state.active;
    if (!hd_selected() && scene_loading.active)
        shown = &render_state.buffers[render_state.active == &render_state.buffers[0] ? 1 : 0];
    PutDispEnv(&shown->disp);
    // loading primes both display buffers before the first scene capture
    if (hd_selected() && !hd_active())
        return;
    mode = render_packet_at(render_state.list, render_state.list->used, sizeof(*mode));
    tpage = GetTPage(0, 3, 0, 0);
    SetDrawMode(mode, 1, 1, tpage, 0);
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(hd_active() ? NULL : ot + 4428, mode, LAYER_SKY);
    render_state.list->used += (uint32)sizeof(*mode);
    if ((sint32)scene_loading.fade > 0)
    {
        tile = render_packet_at(render_state.list, render_state.list->used, sizeof(*tile));
        render_state.list->used += 64;
        fade_color = (scene_loading.fade << 8) + scene_loading.fade;
        fade_color += scene_loading.fade << 16;
        tile->rgbc.rgbc = fade_color;
        tile->p[0].x = 0;
        tile->p[0].y = 0;
        tile->w = 320;
        tile->h = video_standard ? 256 : 240;
        SetTile(tile);
        ot = hd_active() ? NULL : render_state.active->ot;
        render_enqueue(ot, tile, LAYER_TEXT);
        SetSemiTrans(tile, 1);
        mode = render_packet_at(render_state.list, render_state.list->used, sizeof(*mode));
        tpage = GetTPage(0, 2, 0, 0);
        SetDrawMode(mode, 1, 1, tpage, 0);
        ot = hd_active() ? NULL : render_state.active->ot;
        render_enqueue(ot, mode, LAYER_TEXT);
        render_state.list->used += (uint32)sizeof(*mode);
        scene_loading.fade += 5;
        if ((sint32)scene_loading.fade >= 256)
        {
            scene_loading.updates = 3000;
            scene_loading.fade = 255;
        }
    }
    ot = hd_active() ? NULL : render_state.active->ot;
    if (hd_active())
    {
        hd_submit_screen(&render_state.active->draw);
        hd_end_step();
    }
    else
        DrawOTag((ot + render_state.last_bucket));
}

void render_set_fog_far(sint32 distance, sint32 proj)
{
    FUNCTION_MARKER(0x80023268, "SLUS_005.43");
    SetFogFar(distance, proj);
}

void scene_clear_transition(void)
{
    DISPENV prev_disp;
    DISPENV disp;
    DRAWENV prev_draw;
    DRAWENV draw;
    PSX_RECT clear_rect;
    sint32 height;
    FUNCTION_MARKER(0x8001FAD4, "SLUS_005.43");
    gpu_get_display_env(&prev_disp);
    GetDrawEnv(&prev_draw);
    height = video_standard ? 256 : 240;
    SetDefDispEnv(&disp, 0, 0, 320, height);
    SetDefDrawEnv(&draw, 0, 0, 320, height);
    disp.pad0 = (uint8)video_standard;
    disp.isinter = 0;
    disp.screen.x = (sint16)(uint16)video_origin.x;
    disp.screen.y = (sint16)(uint16)video_origin.y;
    draw.isbg = 1;
    draw.dfe = 0;
    draw.dtd = 0;
    draw.r0 = 0;
    draw.g0 = 0;
    draw.b0 = 0;
    DrawSync(0);
    frame_advance(1);
    SetDispMask(0);
    PutDispEnv(&disp);
    PutDrawEnv(&draw);
    clear_rect.x = 0;
    clear_rect.y = 0;
    clear_rect.w = prev_disp.disp.w;
    clear_rect.h = disp.disp.h;
    ClearImage(&clear_rect, 0, 0, 0);
    DrawSync(0);
    clear_rect.y = 256;
    ClearImage(&clear_rect, 0, 0, 0);
    DrawSync(0);
    disc_draw_notice();
    DrawSync(0);
    frame_advance(1);
    SetDispMask(1);
}
