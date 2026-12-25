#include "game_functions.h"
#include "psx_gpu.h"
#include "psx_stream.h"

#include <string.h>

void scene_clear_transition(void)
{
    DISPENV previous_display;
    DISPENV display;
    DRAWENV previous_draw;
    DRAWENV draw;
    PSX_RECT clear;
    sint32 height;
    FUNCTION_MARKER(0x8001FAD4, "SLUS_005.43");
    gpu_get_display_env(&previous_display);
    GetDrawEnv(&previous_draw);
    height = video_standard ? 256 : 240;
    SetDefDispEnv(&display, 0, 0, 320, height);
    SetDefDrawEnv(&draw, 0, 0, 320, height);
    display.pad0 = (uint8)video_standard;
    display.isinter = 0;
    display.screen.x = (sint16)(uint16)video_origin.x;
    display.screen.y = (sint16)(uint16)video_origin.y;
    draw.isbg = 1;
    draw.dfe = 0;
    draw.dtd = 0;
    draw.r0 = 0;
    draw.g0 = 0;
    draw.b0 = 0;
    DrawSync(0);
    VSync(0);
    SetDispMask(0);
    PutDispEnv(&display);
    PutDrawEnv(&draw);
    clear.x = 0;
    clear.y = 0;
    clear.w = previous_display.disp.w;
    clear.h = display.disp.h;
    ClearImage(&clear, 0, 0, 0);
    DrawSync(0);
    clear.y = 256;
    ClearImage(&clear, 0, 0, 0);
    DrawSync(0);
    disc_draw_notice(0x800328AC);
    DrawSync(0);
    VSync(0);
    SetDispMask(1);
}

void system_card_start(void)
{
    FUNCTION_MARKER(0x8005B560, "SLUS_005.43");
    /* Memory card disabled pending xport_save/load */
}







uint32 texture_place_info(TEX_INFO *info, uint32 mode)
{
    uint32 reset;
    uint32 cursor;
    uint32 result;
    uint32 packed;
    sint32 row;
    sint32 x;
    sint32 y;
    FUNCTION_MARKER(0x80030610, "SLUS_005.43");
    reset = r_u32(0x80031454);
    FUNCTION_MARKER(0x80030618, "SLUS_005.43");
    if (reset)
        tex_reset_regions();
    if (mode == 0 || mode == 2)
    {
        cursor = 0x8004294E;
        for (row = 31; row >= 0; --row, cursor -= 2)
        {
            x = r_s16(cursor);
            if (x + (uint16)info->clut.w < 1024)
            {
                info->clut.x = (sint16)x;
                info->clut.y = (sint16)(row + 480);
                w_u16(cursor, (uint16)(r_u16(cursor) + (uint16)info->clut.w));
                break;
            }
        }
        if (row == -1)
            diagnostic_report(3, 0x80011F08, 0x80011F28);
    }
    result = mode - 1 < 2;
    if (result)
    {
        packed = tex_alloc_region((uint16)info->pixel.w, (uint16)info->pixel.h);
        w_u32(0x80031458, packed);
        if (packed == 0xFFFFFFFF)
            diagnostic_report(4, 0x80011F2C, 0x80011F28);
        packed = r_u32(0x80031458);
        y = (sint32)packed >> 16;
        result = packed & 0xFFFF;
        w_u32(0x8003145C, (uint32)y);
        w_u32(0x80031458, result);
        info->pixel.x = (sint16)result;
        info->pixel.y = (sint16)y;
    }
    return result;
}

uint32 system_get_odd_field(void)
{
    FUNCTION_MARKER(0x8006B8EC, "SLUS_005.43");
    FUNCTION_MARKER(0x8006B8F4, "SLUS_005.43");
    return (uint32)GetODE();
}

uint32 render_ellipse_fan(uint32 x, uint32 y, uint32 radius, uint32 color, uint32 depth)
{
    uint32 angle = 0;
    uint32 first_x;
    uint32 first_y;
    uint32 second_x;
    uint32 second_y;
    uint32 packet;
    uint32 base;
    uint32 slot;
    uint32 bucket_depth;
    uint32 tag;
    uint32 previous;
    uint32 result;
    sint32 sine;
    sint32 cosine;
    FUNCTION_MARKER(0x8001EAAC, "SLUS_005.43");
    FUNCTION_MARKER(0x8001EAB0, "SLUS_005.43");
    do
    {
        sine = r_s16(0x8003DC68 + (angle & 0xFFF) * 2);
        cosine = r_s16(0x8003DC68 + ((angle + 1024) & 0xFFF) * 2);
        first_x = x + (uint32)((sint32)((uint32)sine * radius) >> 12);
        first_y = y + (uint32)((sint32)((uint32)cosine * radius) >> 13);
        angle += 256;
        sine = r_s16(0x8003DC68 + (angle & 0xFFF) * 2);
        cosine = r_s16(0x8003DC68 + ((angle + 1024) & 0xFFF) * 2);
        second_x = x + (uint32)((sint32)((uint32)sine * radius) >> 12);
        second_y = y + (uint32)((sint32)((uint32)cosine * radius) >> 13);
        packet = r_u32(0x80040690);
        w_u32(packet + 4, color);
        w_u32(packet + 12, 0);
        w_u32(packet + 20, 0);
        w_u8(packet + 7, 0x32);
        w_u8(packet + 3, 6);
        w_u16(packet + 8, (uint16)x);
        w_u16(packet + 10, (uint16)y);
        w_u16(packet + 16, (uint16)first_x);
        w_u16(packet + 18, (uint16)first_y);
        w_u16(packet + 24, (uint16)second_x);
        w_u16(packet + 26, (uint16)second_y);
        base = r_u32(0x800421AC);
        bucket_depth = depth;
        if ((sint32)bucket_depth < 0x4000)
        {
            if ((sint32)bucket_depth < 0)
                bucket_depth = 0;
            slot = base + ((bucket_depth >> 6) + 64) * 4;
        }
        else
        {
            if ((sint32)(bucket_depth - 0x3FFFFE) > 0)
                bucket_depth = 0x3FFFFE;
            slot = base + ((bucket_depth >> 11) + 320) * 4;
        }
        tag = r_u32(packet);
        previous = r_u32(slot);
        w_u32(packet, (tag & 0xFF000000) | (previous & 0xFFFFFF));
        previous = r_u32(slot);
        result = (previous & 0xFF000000) | (packet & 0xFFFFFF);
        w_u32(slot, result);
        w_u32(0x80040690, r_u32(0x80040690) + 28);
    } while ((sint32)(angle - 4096) < 0);
    return result;
}







uint32 object_extract_angles(uint32 destination, uint32 object)
{
    uint32 reference;
    uint32 pitch_offset;
    uint32 result;
    uint32 square;
    sint32 component;
    sint32 root;
    sint32 last;
    FUNCTION_MARKER(0x8002CFC4, "SLUS_005.43");
    reference = r_u32(0x80040FDC);
    FUNCTION_MARKER(0x8002CFCC, "SLUS_005.43");
    if (object == reference)
    {
        result = (uint32)ratan2(r_s16(object + 296), r_s16(object + 300));
        pitch_offset = 298;
    }
    else
    {
        result = (uint32)ratan2(r_s16(object + 288), r_s16(object + 300));
        pitch_offset = 294;
    }
    w_u32(destination + 32, result);
    w_u32(destination + 44, result);
    component = r_s16(object + pitch_offset);
    square = (uint32)component * (uint32)component;
    root = (sint32)(0xFFE001 - square);
    if (root < 0)
        root = 0;
    root = SquareRoot0(root);
    component = r_s16(object + pitch_offset);
    result = (uint32)ratan2((sint32)(0 - (uint32)component), root);
    w_u32(destination + 36, result);
    w_u32(destination + 48, result);
    last = r_s16(object + (object == reference ? 286 : 290));
    result = (uint32)ratan2(last, r_s16(object + 292));
    w_u32(destination + 40, result);
    w_u32(destination + 52, result);
    return result;
}

uint32 render_submit_frame(void)
{
    uint32 result;
    uint32 owner;
    uint32 packet;
    uint32 slot;
    uint16 page;
    FUNCTION_MARKER(0x80021BBC, "SLUS_005.43");
    result = video_skip_submission;
    FUNCTION_MARKER(0x80021BC4, "SLUS_005.43");
    if (result)
    {
        video_skip_submission = 0;
        return result;
    }
    render_check_lists();
    sound_tick();
    frame_vsync_sample = (uint32)VSync(1);
    DrawSync(0);
    VSync(2);
    owner = r_u32(0x8004608C);
    PutDrawEnv((DRAWENV *)psx_addr(owner, sizeof(DRAWENV)));
    owner = r_u32(0x8004608C);
    PutDispEnv((DISPENV *)psx_addr(owner + 92, sizeof(DISPENV)));
    packet = r_u32(0x80040690);
    page = GetTPage(0, 1, 0, 0);
    SetDrawMode((DR_MODE *)psx_addr(packet, sizeof(DR_MODE)), 1, 1, page, NULL);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 0x45A8, 4), psx_addr(packet, 4));
    slot = r_u32(0x80034D78);
    owner = r_u32(0x8004608C);
    w_u32(0x80040690, packet + 12);
    DrawOTag((uint32 *)psx_addr(owner + (slot << 2) + 112, 4));
    result = (uint32)VSync(1);
    w_u32(0x8004EAF0, result);
    DrawSyncCallback(render_draw_complete);
    result = frame_number + 1;
    frame_number = (uint32)(result);
    return result;
}





uint32 object_draw_visible(uint32 object)
{
    VECTOR relative, projected;
    MATRIX model_rotation = {0}, scaled_rotation = {0}, object_light = {0};
    uint32 rotation_shift;
    uint32 flags;
    uint32 camera;
    uint32 index;
    uint32 model;
    uint32 value;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 absolute_x;
    uint32 absolute_y;
    uint32 absolute_z;
    uint32 distance;
    uint32 radius;
    uint32 step;
    uint32 count;
    uint32 axis;
    uint32 callback;
    sint32 scale;
    sint32 initial_scale;
    sint32 shift;
    FUNCTION_MARKER(0x8002D2BC, "SLUS_005.43");
    flags = r_u32(object + 112);
    w_u8(object + 629, 0);
    rotation_shift = 0;
    if (flags & 0x40)
        return 10;
    value = r_u32(object + 164);
    flags = r_u32(object + 112);
    w_u32(object + 128, 0xFFFFD8F0);
    mesh_draw_state.depth_mode = value;
    mesh_draw_state.primitive_flags = flags & 4 ? 0x01000000 : 0;
    if (mesh_draw_state.next_semitransparency)
        mesh_draw_state.primitive_flags = mesh_draw_state.primitive_flags | 0x02000000;
    flags = r_u32(object + 112);
    camera = r_u32(0x80040C94);
    x = r_u32(object + 8);
    value = r_u32(camera + 8);
    mesh_draw_state.cull_backfaces = flags & 2;
    flags = r_u32(object + 112);
    x -= value;
    relative.vx = (sint32)x;
    y = r_u32(object + 12);
    value = r_u32(camera + 12);
    absolute_x = (sint32)x < 0 ? 0 - x : x;
    mesh_draw_state.next_semitransparency = (flags >> 12) & 2;
    y -= value;
    relative.vy = (sint32)y;
    z = r_u32(object + 16);
    value = r_u32(camera + 16);
    absolute_y = (sint32)y < 0 ? 0 - y : y;
    z -= value;
    absolute_z = (sint32)z < 0 ? 0 - z : z;
    relative.vz = (sint32)z;
    distance = (sint32)absolute_x < (sint32)absolute_y ? absolute_y : absolute_x;
    if ((sint32)distance < (sint32)absolute_z)
        distance = absolute_z;
    flags = r_u32(object + 276);
    if (flags & 0x20)
    {
        index = r_u32(object + 116);
        XASSERT(index < MODEL_CAPACITY);
        value = model_table.records[index].imported;
        index = r_u32(object + 116);
        w_u32(object + 104, value);
        XASSERT(index < MODEL_CAPACITY);
        value = model_table.records[index].mesh;
        w_u32(object + 100, value);
    }
    else if (r_u32(object + 108))
    {
        if (!object_select_model(object, (sint32)distance))
            return 11;
    }
    else
    {
        w_u32(object + 104, (flags & 0x10) != 0);
        if (r_s32(object + 216) < (sint32)distance)
            return 11;
    }
    initial_scale = r_s32(object + 132);
    if (initial_scale > 0)
    {
        x = (uint32)relative.vx;
        value = r_u32(object + 132);
        relative.vx = ((sint32)x >> (value & 31));
        y = (uint32)relative.vy;
        value = r_u32(object + 132);
        relative.vy = ((sint32)y >> (value & 31));
        z = (uint32)relative.vz;
        value = r_u32(object + 132);
        mesh_draw_state.depth_shift = (uint32)initial_scale;
        relative.vz = ((sint32)z >> (value & 31));
    }
    else
        mesh_draw_state.depth_shift = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        value = (uint32)(axis == 0 ? relative.vx : axis == 1 ? relative.vy : relative.vz);
        if ((sint32)value < 0)
            value = 0 - value;
        if ((sint32)value >= 0x4001)
            break;
    }
    if (axis != 3)
    {
        for (;;)
        {
            count = mesh_draw_state.depth_shift + 1;
            x = (uint32)(relative.vx >> 1);
            relative.vx = (sint32)x;
            absolute_x = (sint32)x < 0 ? 0 - x : x;
            mesh_draw_state.depth_shift = count;
            count = rotation_shift;
            z = (uint32)relative.vz;
            rotation_shift = count + 1;
            y = (uint32)relative.vy;
            z = (uint32)((sint32)z >> 1);
            relative.vz = (sint32)z;
            y = (uint32)((sint32)y >> 1);
            relative.vy = (sint32)y;
            if ((sint32)absolute_x >= 0x4001)
                continue;
            absolute_y = (sint32)y < 0 ? 0 - y : y;
            if ((sint32)absolute_y >= 0x4001)
                continue;
            absolute_z = (sint32)z < 0 ? 0 - z : z;
            if ((sint32)absolute_z < 0x4001)
                break;
        }
    }
    ApplyMatrixLV(&camera_state.view,
        &relative,
        &projected);
    x = (uint32)projected.vx;
    value = mesh_draw_state.depth_shift;
    w_u32(object + 120, x << (value & 31));
    y = (uint32)projected.vy;
    w_u32(object + 124, y << (value & 31));
    z = (uint32)projected.vz;
    scale = r_s32(object + 132);
    w_u32(object + 128, z << (value & 31));
    if (scale >= 0)
    {
        index = r_u32(object + 116);
        XASSERT(index < MODEL_CAPACITY);
        radius = model_table.records[index].radius << ((uint32)scale & 31);
    }
    else
    {
        value = 0 - (uint32)scale;
        count = rotation_shift;
        index = r_u32(object + 116);
        rotation_shift = count + value;
        XASSERT(index < MODEL_CAPACITY);
        radius = (uint32)((sint32)model_table.records[index].radius >> (value & 31));
    }
    scale = r_s32(object + 132);
    if (scale > 0)
    {
        flags = r_u32(object + 112);
        radius = (uint32)((sint32)radius >> 12);
        if (flags == 10 && r_u32(object + 176))
            radius = (radius << 1) + (uint32)((sint32)radius >> 1);
        x = r_u32(object + 120);
        absolute_x = (sint32)x < 0 ? 0 - x : x;
        y = r_u32(object + 124);
        z = r_u32(object + 128);
        absolute_y = (sint32)y < 0 ? 0 - y : y;
        if ((sint32)z < 0)
            z = 0 - (uint32)((sint32)(0 - z) >> 12);
        else
            z = (uint32)((sint32)z >> 12);
        if ((sint32)z < (sint32)(0 - radius))
            return 11;
        if ((sint32)(radius * 8192 + z * 7094) < (sint32)absolute_x)
            return 11;
        if ((sint32)(radius * 5793 + z * 4096) < (sint32)absolute_y)
            return 11;
    }
    else
    {
        x = r_u32(object + 120);
        y = r_u32(object + 124);
        z = r_u32(object + 128);
        absolute_x = (sint32)x < 0 ? 0 - x : x;
        absolute_y = (sint32)y < 0 ? 0 - y : y;
        if ((sint32)z < (sint32)(0 - radius))
            return 11;
        if ((sint32)(radius * 8192 + z * 7094) < (sint32)(absolute_x << 12))
            return 11;
        if ((sint32)(radius * 5793 + z * 4096) < (sint32)(absolute_y << 12))
            return 11;
    }
    if (r_u32(object + 112) & 8)
    {
        matrix_copy_rotation_to_native(&model_rotation, object + 284);
        matrix_shift(&model_rotation, &scaled_rotation, rotation_shift);
        MulMatrix0(&camera_state.view,
            &scaled_rotation,
            &geometry_workspace.object_rotation);
        MulMatrix0(&lighting.directions,
            (MATRIX *)psx_addr(object + 284, sizeof(MATRIX)),
            &object_light);
        SetRotMatrix(&geometry_workspace.object_rotation);
        SetLightMatrix(&object_light);
    }
    else
    {
        SetRotMatrix(&camera_state.render);
        SetLightMatrix(&lighting.matrix);
    }
    x = (uint32)projected.vx;
    y = (uint32)projected.vy;
    z = (uint32)projected.vz;
    camera_state.render.t[0] = (sint32)x;
    camera_state.render.t[1] = (sint32)y;
    camera_state.render.t[2] = (sint32)z;
    SetTransMatrix(&camera_state.render);
    index = r_u32(object + 116);
    w_u8(object + 629, 1);
    XASSERT(index < MODEL_CAPACITY);
    model = model_table.records[index].imported;
    w_u32(0x80052E60, object);
    w_u32(object + 104, model);
    if (model)
    {
        index = r_u32(object + 116);
        scale = r_s32(object + 132);
        XASSERT(index < MODEL_CAPACITY);
        radius = model_table.records[index].radius;
        step = 4096;
        if (scale > 0)
        {
            radius <<= (uint32)scale & 31;
            step <<= (uint32)scale & 31;
        }
        else
        {
            shift = (sint32)(0 - (uint32)scale);
            radius = (uint32)((sint32)radius >> ((uint32)shift & 31));
            step = (uint32)((sint32)step >> ((uint32)shift & 31));
        }
        value = r_u32(object + 128) - radius;
        if ((sint32)value < (sint32)step)
            mesh_render_fixed(r_u32(object + 100));
        else
            mesh_render_adaptive_single(r_u32(object + 100));
    }
    else
    {
        callback = r_u32(object + 56);
        psx_dispatch_guest_call(callback, 1, object, 0, 0);
    }
    w_u32(0x80052E60, 0);
    return 0;
}

void object_draw_primitives(uint32 object)
{
    uint32 color;
    uint32 flags;
    uint32 mesh;
    FUNCTION_MARKER(0x8002B8FC, "SLUS_005.43");
    if (r_u32(object + 104))
        return;
    color = r_u32(object + 212);
    flags = mesh_draw_state.primitive_flags;
    mesh = r_u32(object + 100);
    mesh_draw_state.shade_flags = color | flags;
    render_emit_mesh_primitives(mesh);
}

sint32 system_set_graph_reverse(sint32 reverse)
{
    FUNCTION_MARKER(0x8006A804, "SLUS_005.43");
    FUNCTION_MARKER(0x8006A80C, "SLUS_005.43");
    return SetGraphReverse(reverse);
}

sint32 system_set_graph_queue(sint32 enabled)
{
    FUNCTION_MARKER(0x8006A97C, "SLUS_005.43");
    FUNCTION_MARKER(0x8006A984, "SLUS_005.43");
    return SetGraphQue(enabled);
}

uint32 system_stop_callbacks(void)
{
    PsxCallbackDriver *previous;
    FUNCTION_MARKER(0x80072988, "SLUS_005.43");
    FUNCTION_MARKER(0x80072990, "SLUS_005.43");
    previous = stopIntr();
    return previous ? 0x800733B4 : 0;
}

intptr system_vsync_callbacks(sint32 index, PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x80072958, "SLUS_005.43");
    FUNCTION_MARKER(0x80072960, "SLUS_005.43");
    return (intptr)setIntrVSync((uint32)index, callback);
}

uint32 system_restart_callbacks(void)
{
    PsxCallbackDriver *changed;
    FUNCTION_MARKER(0x800729B8, "SLUS_005.43");
    FUNCTION_MARKER(0x800729C0, "SLUS_005.43");
    changed = restartIntr();
    return changed ? 0x800733B4 : 0;
}

sint32 system_cd_read_break(void)
{
    FUNCTION_MARKER(0x8005EE74, "SLUS_005.43");
    FUNCTION_MARKER(0x8005EE84, "SLUS_005.43");
    return CdControl(CdlPause, NULL, NULL);
}

uint32 system_pad_disable(void)
{
    FUNCTION_MARKER(0x8005A6BC, "SLUS_005.43");
    return xport_guest_call0(r_u32(0x8005A990));
}

sint32 system_stream_back_location(CdlLOC *location)
{
    FUNCTION_MARKER(0x8005F4B8, "SLUS_005.43");
    FUNCTION_MARKER(0x8005F4C0, "SLUS_005.43");
    return StGetBackloc(location);
}

void system_stream_set_mask(uint32 mask, uint32 start, uint32 end)
{
    FUNCTION_MARKER(0x8005F758, "SLUS_005.43");
    StSetMask(mask, start, end);
}

uint32 game_entry(void)
{
    FUNCTION_MARKER(0x8001F490, "SLUS_005.43");
    /* The native CRT owns compiler initialization */
    /* Native C uses the host call stack */
    game_init_services();
    return game_main_loop();
}

uint32 game_main_loop(void)
{
    uint32 allocation;
    uint32 quit;
    sint16 mode;
    uint16 saved_first;
    uint16 saved_second;
    sint16 saved_camera;
    uint16 saved_option;
    FUNCTION_MARKER(0x8001EE8C, "SLUS_005.43");
    pad_init_config();
    if (r_s16(0x8003115C) == 2)
    {
        allocation = overlay_load("FRONT", 0);
        video_init_front();
    }
    resource_init_index();
    sound_init_level(0, 255);
    system_enter_critical();
    pad_initialize();
    system_exit_critical();
    font_init();
    game_init_options();
    for (;;)
    {
        quit = r_u32(0x80031160);
        if (quit)
            return quit;
        CdDataCallback(0);
        CdReadyCallback(0);
        if (!video_standard)
            CdSyncCallback(0);
        mode = r_s16(0x8003115C);
        switch (mode)
        {
        case 1:
            render_alloc_buffers();
            allocation = overlay_load_resource("GAME", 1);
            w_u16(0x8003115C, overlay_run(game_run_scene, allocation));
            render_free_buffers();
            break;
        case 2:
            demo_input.mode = 0;
            w_u16(0x8003115C, overlay_run(front_run, allocation));
            break;
        case 3:
            demo_input.mode = 0;
            allocation = overlay_load_resource("FRONT", 0);
            w_u16(0x8003115C, overlay_run(front_run, allocation));
            break;
        case 5:
            render_alloc_buffers();
            allocation = overlay_load_resource("GAME", 1);
            demo_input.mode = 1;
            saved_first = campaign_progress.current.chapter;
            saved_second = campaign_progress.current.mission;
            saved_camera = (sint16)camera_state.mode;
            w_u16(0x8003115C, overlay_run(game_run_scene, allocation));
            camera_state.mode = (uint32)(sint32)saved_camera;
            campaign_progress.result = (uint16)(7);
            campaign_progress.current.chapter = (uint16)(saved_first);
            campaign_progress.current.mission = (uint16)(saved_second);
            render_free_buffers();
            break;
        case 6:
            saved_option = display_options.view_mode;
            render_alloc_buffers();
            allocation = overlay_load_resource("GAME", 1);
            demo_input.mode = 2;
            saved_first = campaign_progress.current.chapter;
            saved_second = campaign_progress.current.mission;
            saved_camera = (sint16)camera_state.mode;
            w_u16(0x8003115C, overlay_run(game_run_scene, allocation));
            camera_state.mode = (uint32)(sint32)saved_camera;
            campaign_progress.result = (uint16)(7);
            campaign_progress.current.chapter = (uint16)(saved_first);
            campaign_progress.current.mission = (uint16)(saved_second);
            render_free_buffers();
            display_options.view_mode = saved_option;
            break;
        case 7:
            render_alloc_buffers();
            allocation = overlay_load_resource("GAME", 1);
            saved_first = campaign_progress.current.chapter;
            saved_second = campaign_progress.current.mission;
            campaign_progress.current.chapter = (uint16)(1);
            campaign_progress.current.mission = (uint16)(5);
            w_u32(0x80031134, 1);
            w_u16(0x8003115C, overlay_run(game_run_scene, allocation));
            campaign_progress.result = (uint16)(7);
            campaign_progress.current.chapter = (uint16)(saved_first);
            campaign_progress.current.mission = (uint16)(saved_second);
            render_free_buffers();
            w_u32(0x80031134, 0);
            break;
        default:
            break;
        }
        disc_wait_valid();
        scene_clear_transition();
    }
}

sint32 disc_file_open(char *name)
{
    uint32 occupied;
    uint32 slot;
    uint32 entry;
    uint32 sector;
    uint32 opened;
    FUNCTION_MARKER(0x80020A1C, "SLUS_005.43");
    FUNCTION_MARKER(0x80020A24, "SLUS_005.43");
    occupied = r_u32(0x80040698);
    slot = 0;
    if (occupied)
    {
        slot = 1;
        while (slot != 16)
        {
            occupied = r_u32(0x80040698 + slot * 16);
            if (!occupied)
                break;
            ++slot;
        }
        if (slot == 16)
            return -1;
    }
    path_uppercase_ascii(name);
    entry = 0x80040698 + slot * 16;
    if (!disc_find_file(name, (uint32 *)psx_addr(entry + 4, 8)))
        return -1;
    sector = r_u32(entry + 4);
    opened = r_u32(0x80031174);
    w_u32(entry, slot + 1);
    w_u32(entry + 12, sector);
    w_u32(0x80031174, opened + 1);
    return (sint32)(slot + 1);
}





uint32 system_spu_read_blocks(void *destination, uint32 address_units, uint32 blocks)
{
    FUNCTION_MARKER(0x8006FA5C, "SLUS_005.43");
    FUNCTION_MARKER(0x8006FA64, "SLUS_005.43");
    return spu_read_blocks(destination, (uint16)address_units, (uint16)blocks);
}

void card_initialize(uint32 mode)
{
    FUNCTION_MARKER(0x8005B50C, "SLUS_005.43");
    /* Memory card disabled pending xport_save/load */
}

void card_stop(void)
{
    FUNCTION_MARKER(0x8005B598, "SLUS_005.43");
    /* Memory card disabled pending xport_save/load */
}

void system_card_restore_patch(void)
{
    FUNCTION_MARKER(0x8005B798, "SLUS_005.43");
    /* Memory card disabled pending xport_save/load */
}

sint32 scene_clear_slot_flags(void)
{
    sint32 offset;
    FUNCTION_MARKER(0x80015630, "SLUS_005.43");
    for (offset = 0x64C; offset >= 0; offset -= 0x34)
        w_u16(0x800521A8 + offset, 0);
    w_u32(0x8003114C, 0);
    return offset;
}

sint32 vector_average_s16(uint32 destination, uint32 first, uint32 second)
{
    sint32 value;
    FUNCTION_MARKER(0x800161C8, "SLUS_005.43");
    value = r_s16(first);
    value += r_s16(second);
    value >>= 1;
    w_u16(destination, value);
    value = r_s16(first + 2);
    value += r_s16(second + 2);
    value >>= 1;
    w_u16(destination + 2, value);
    value = r_s16(first + 4);
    value += r_s16(second + 4);
    value >>= 1;
    w_u16(destination + 4, value);
    return value;
}

sint32 vector_average_u8_pair(uint32 destination, uint32 first, uint32 second)
{
    sint32 value;
    FUNCTION_MARKER(0x80016214, "SLUS_005.43");
    value = r_u8(first);
    value += r_u8(second);
    value >>= 1;
    w_u8(destination, value);
    value = r_u8(first + 1);
    value += r_u8(second + 1);
    value >>= 1;
    w_u8(destination + 1, value);
    return value;
}

uint32 disc_get_toc(void)
{
    FUNCTION_MARKER(0x8001FD4C, "SLUS_005.43");
    return 0x800422B0;
}

uint32 disc_file_size_handle(uint32 handle)
{
    uint32 offset;
    FUNCTION_MARKER(0x8001FD5C, "SLUS_005.43");
    offset = (handle - 1) << 4;
    if (r_u32(0x80040698 + offset) != handle)
        return 0xFFFFFFFF;
    return r_u32(0x800406A0 + offset);
}

uint32 disc_file_start_sector(uint32 handle)
{
    uint32 offset;
    FUNCTION_MARKER(0x8001FD98, "SLUS_005.43");
    offset = (handle - 1) << 4;
    if (r_u32(0x80040698 + offset) != handle)
        return 0xFFFFFFFF;
    return r_u32(0x8004069C + offset);
}

sint32 disc_name_matches(uint32 name, uint32 candidate)
{
    uint32 first;
    uint32 second;
    FUNCTION_MARKER(0x80020228, "SLUS_005.43");
    do
    {
        second = r_u8(candidate++);
        first = r_u8(name++);
    } while (first == second);
    first = r_u8(name - 1);
    if (first != ';')
        return 0;
    return r_u8(candidate - 1) == 0;
}

uint32 disc_file_close(uint32 handle)
{
    uint32 slot;
    uint32 result;
    FUNCTION_MARKER(0x80020C74, "SLUS_005.43");
    slot = 0x80040698 + ((handle - 1) << 4);
    result = r_u32(slot);
    if (result)
    {
        result = r_u32(0x80031174);
        w_u32(slot, 0);
        --result;
        w_u32(0x80031174, result);
    }
    return result;
}
