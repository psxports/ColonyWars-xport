#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void front_rect_mode(uint32 bucket, sint16 blend)
{
    uint16 page = GetTPage(0, blend, 0, 0);
    DR_MODE *mode = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*mode));
    SetDrawMode(mode, 0, 0, page, NULL);
    AddPrim(front_bucket(bucket), mode);
    front_render.active->list.used += (uint32)sizeof(*mode);
}

static TILE *front_make_tile(sint16 x, sint16 y, sint16 width, sint16 height, uint32 color)
{
    TILE *tile = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*tile));
    setTile(tile);
    tile->rgbc.r = (uint8)color;
    tile->rgbc.g = (uint8)(color >> 8);
    tile->rgbc.b = (uint8)(color >> 16);
    tile->p[0].x = x;
    tile->p[0].y = y;
    tile->w = width;
    tile->h = height;
    return tile;
}

void front_draw_blended_rect(const PSX_RECT *rect, uint32 color, uint32 blend, uint32 bucket)
{
    TILE *tile;
    FUNCTION_MARKER(0x800A998C, "FRONT.OVL");
    tile = front_make_tile(rect->x, rect->y, rect->w, rect->h, color);
    if ((sint16)blend < 4)
        tile->rgbc.code |= 2;
    else
        blend = 0;
    AddPrim(front_bucket(bucket), tile);
    front_render.active->list.used += (uint32)sizeof(*tile);
    front_rect_mode(bucket, (sint16)blend);
}

void front_draw_diagnostic_footer(void)
{
    TILE *tile;
    FUNCTION_MARKER(0x800A9AC4, "FRONT.OVL");
    tile = front_make_tile(0, 400, 640, 80, 100);
    AddPrim(front_render.active->ot + front_render.last_bucket, tile);
    front_render.active->list.used += (uint32)sizeof(*tile);
    front_rect_mode(front_render.last_bucket, 0);
}

static void front_fill_frame_strip(POLY_FT4 *poly, const ATLAS_ENTRY *atlas, sint32 depth, sint16 left, sint16 right, sint16 y, uint32 color)
{
    uint32 texel_shift = 2u - depth & 31;
    poly->p[0].xy.x = left;
    poly->p[0].xy.y = y;
    poly->p[1].xy.x = right;
    poly->p[1].xy.y = y;
    poly->p[2].xy.x = left;
    poly->p[2].xy.y = (sint16)((uint16)y + (uint16)atlas->height);
    poly->p[3].xy.x = right;
    poly->p[3].xy.y = poly->p[2].xy.y;
    poly->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << texel_shift);
    poly->p[0].uv.v = (uint8)atlas->y;
    poly->p[1].uv.u = (uint8)(poly->p[0].uv.u + 1);
    if (!poly->p[1].uv.u)
        poly->p[1].uv.u = 255;
    poly->p[1].uv.v = poly->p[0].uv.v;
    poly->p[2].uv.u = poly->p[0].uv.u;
    poly->p[2].uv.v = (uint8)(poly->p[0].uv.v + (uint8)atlas->height);
    poly->p[3].uv.u = poly->p[1].uv.u;
    poly->p[3].uv.v = poly->p[2].uv.v;
    poly->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
    poly->p[1].attr = GetTPage(depth, 1, atlas->x, atlas->y);
    poly->rgbc.r = (uint8)color;
    poly->rgbc.g = (uint8)(color >> 8);
    poly->rgbc.b = (uint8)(color >> 16);
}

void front_draw_volume_bar(uint32 tex, const PSX_RECT *rect, uint32 color, sint32 progress)
{
    uint32 remaining_width;
    uint32 filled;
    uint32 x;
    uint32 y;
    uint32 left_width;
    uint32 right_width = 0;
    uint32 middle_width = 0;
    uint32 section_width;
    uint32 section;
    uint32 fill_variant;
    const ATLAS_ENTRY *atlas;
    uint32 draw_width;
    uint32 texel_shift;
    uint32 u_offset;
    sint32 depth;
    FUNCTION_MARKER(0x800B1C10, "FRONT.OVL");
    remaining_width = rect->w;
    x = rect->x;
    y = rect->y;
    filled = (sint32)(progress * (remaining_width - 4)) / 1000;
    if ((sint32)filled > 0)
        filled += 2;
    if ((sint32)filled >= (sint32)(remaining_width - 2))
        filled = remaining_width;
    atlas = &tex_atlas[tex];
    depth = atlas->depth;
    texel_shift = 2u - depth & 31;
    left_width = (uint32)atlas->width << texel_shift;
    for (section = 0; section < 3; ++section)
    {
        if (section == 1)
        {
            remaining_width -= left_width;
            filled -= left_width;
            right_width = (uint32)tex_atlas[tex + 2].width << texel_shift;
            middle_width = remaining_width - right_width;
        }
        else if (section == 2)
        {
            filled -= middle_width;
        }
        section_width = section == 0 ? left_width : section == 1 ? middle_width : right_width;
        for (fill_variant = 0; fill_variant < 2; ++fill_variant)
        {
            if (fill_variant == 0 ? (sint32)filled <= 0 : (sint32)filled >= (sint32)section_width)
                continue;
            atlas = &tex_atlas[tex + section + fill_variant * 3];
            if (section != 1)
            {
                SPRT *spr = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*spr));
                DR_MODE *mode;
                uint16 page;
                setSprt(spr);
                spr->p[0].xy.x = (sint16)x;
                spr->p[0].xy.y = (sint16)y;
                u_offset = fill_variant == 0 || section == 2 && (sint32)filled <= 0 ? 0 : filled;
                spr->p[0].uv.u = (uint8)((((uint16)atlas->x & 63u) << texel_shift) + u_offset);
                spr->p[0].uv.v = (uint8)atlas->y;
                if (fill_variant == 0)
                    draw_width = (sint32)filled < (sint32)section_width ? filled : (uint32)atlas->width << texel_shift;
                else if (section == 0)
                    draw_width = section_width - filled;
                else
                    draw_width = (sint32)filled > 0 ? section_width - filled : section_width;
                spr->w = (sint16)draw_width;
                spr->h = atlas->height;
                spr->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
                spr->rgbc.r = (uint8)color;
                spr->rgbc.g = (uint8)(color >> 8);
                spr->rgbc.b = (uint8)(color >> 16);
                if (section != 2 || fill_variant == 0)
                    x += spr->w;
                AddPrim(front_render.active->ot, spr);
                page = GetTPage(depth, 1, atlas->x, atlas->y);
                mode = render_packet_at(&front_render.active->list, front_render.active->list.used + (uint32)sizeof(*spr), sizeof(*mode));
                SetDrawMode(mode, 0, 1, page, NULL);
                AddPrim(front_render.active->ot, mode);
                front_render.active->list.used += (uint32)(sizeof(*spr) + sizeof(*mode));
            }
            else
            {
                POLY_FT4 *poly = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*poly));
                setPolyFT4(poly);
                if (fill_variant == 0)
                    draw_width = (sint32)filled < (sint32)section_width ? filled : section_width;
                else
                    draw_width = (sint32)filled > 0 ? section_width - filled : section_width;
                front_fill_frame_strip(poly, atlas, depth, (sint16)x, (sint16)(x + draw_width), (sint16)y, color);
                x += poly->p[1].xy.x - poly->p[0].xy.x;
                AddPrim(front_render.active->ot, poly);
                front_render.active->list.used += (uint32)sizeof(*poly);
            }
        }
    }
}

static void front_draw_frame_end(uint32 tex, const PSX_RECT *rect, uint32 color, sint32 right_end)
{
    uint32 packet_offset = front_render.active->list.used;
    SPRT *spr = render_packet_at(&front_render.active->list, packet_offset, sizeof(*spr));
    POLY_FT4 *poly = render_packet_at(&front_render.active->list, packet_offset + (uint32)sizeof(SPRT), sizeof(*poly));
    const ATLAS_ENTRY *edge = &tex_atlas[tex + (right_end ? 2 : 0)];
    uint32 texel_shift = 2 - edge->depth & 31;
    sint16 left = rect->x;
    sint16 right = (sint16)(left + rect->w);
    DR_MODE *mode;
    uint16 page;

    setSprt(spr);
    setPolyFT4(poly);
    spr->w = (sint16)((uint32)edge->width << texel_shift);
    spr->h = edge->height;
    spr->p[0].xy.x = right_end ? (sint16)(right - spr->w) : left;
    spr->p[0].xy.y = rect->y;
    spr->p[0].uv.u = (uint8)(((uint16)edge->x & 63u) << texel_shift);
    spr->p[0].uv.v = (uint8)edge->y;
    spr->p[0].attr = GetClut(edge->clut_x, edge->clut_y);
    if (right_end)
        right = spr->p[0].xy.x;
    else
        left = (sint16)(left + spr->w);
    front_fill_frame_strip(poly, &tex_atlas[tex + 1], edge->depth, left, right, rect->y, color);
    spr->rgbc.r = (uint8)color;
    spr->rgbc.g = (uint8)(color >> 8);
    spr->rgbc.b = (uint8)(color >> 16);
    front_render.active->list.used = packet_offset + (uint32)(sizeof(SPRT) + sizeof(POLY_FT4));
    AddPrim(front_render.active->ot, spr);
    mode = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*mode));
    page = GetTPage(edge->depth, 1, edge->x, edge->y);
    SetDrawMode(mode, 0, 1, page, NULL);
    AddPrim(front_render.active->ot, mode);
    front_render.active->list.used += (uint32)sizeof(*mode);
    AddPrim(front_render.active->ot, poly);
}

void front_draw_left_frame(uint32 tex, const PSX_RECT *rect, uint32 color)
{
    FUNCTION_MARKER(0x800B1694, "FRONT.OVL");
    front_draw_frame_end(tex, rect, color, 0);
}

void front_draw_right_frame(uint32 tex, const PSX_RECT *rect, uint32 color)
{
    FUNCTION_MARKER(0x800B195C, "FRONT.OVL");
    front_draw_frame_end(tex, rect, color, 1);
}

void front_draw_middle_frame(uint32 tex, const PSX_RECT *rect, uint32 color)
{
    POLY_FT4 *poly;
    const ATLAS_ENTRY *atlas;
    FUNCTION_MARKER(0x800B14F8, "FRONT.OVL");
    poly = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*poly));
    setPolyFT4(poly);
    atlas = &tex_atlas[tex + 1];
    front_fill_frame_strip(poly, atlas, atlas->depth, rect->x, (sint16)(rect->x + rect->w), rect->y, color);
    front_render.active->list.used += (uint32)sizeof(*poly);
    AddPrim(front_render.active->ot, poly);
}

void front_draw_embossed_line(const sint16 *points, uint32 color, uint32 bucket)
{
    uint32 pass_idx, vertex, packet_offset;
    sint32 dx, dy;
    FUNCTION_MARKER(0x800AE600, "FRONT.OVL");
    dx = points[1] == points[3] ? 0 : 1;
    dy = points[1] == points[3] ? 1 : 0;
    packet_offset = front_render.active->list.used;
    for (pass_idx = 0; pass_idx < 3; ++pass_idx)
    {
        LINE_F2 *line = render_packet_at(&front_render.active->list, packet_offset, sizeof(*line));
        sint32 offset = pass_idx == 0 ? 0 : pass_idx == 1 ? -1 : 1;
        uint32 shade_shift = pass_idx == 0 ? 0 : 1;
        setLineF2(line);
        line->rgbc.r = (uint8)color >> shade_shift;
        line->rgbc.g = (uint8)(color >> 8) >> shade_shift;
        line->rgbc.b = (uint8)(color >> 16) >> shade_shift;
        for (vertex = 0; vertex < 2; ++vertex)
        {
            line->p[vertex].x = (sint16)(points[vertex * 2] + dx * offset);
            line->p[vertex].y = (sint16)(points[vertex * 2 + 1] + dy * offset);
        }
        AddPrim(front_bucket(bucket), line);
        packet_offset += (uint32)sizeof(*line);
    }
    front_render.active->list.used = packet_offset;
}

void front_draw_gradient_embossed_line(const sint16 *points, uint32 start_color, uint32 end_color, uint32 bucket)
{
    uint32 pass_idx, vertex, packet_offset;
    sint32 dx, dy;
    FUNCTION_MARKER(0x800AE824, "FRONT.OVL");
    dx = points[1] == points[3] ? 0 : 1;
    dy = points[1] == points[3] ? 1 : 0;
    packet_offset = front_render.active->list.used;
    for (pass_idx = 0; pass_idx < 3; ++pass_idx)
    {
        LINE_G2 *line = render_packet_at(&front_render.active->list, packet_offset, sizeof(*line));
        sint32 offset = pass_idx == 0 ? 0 : pass_idx == 1 ? -1 : 1;
        uint32 shade_shift = pass_idx == 0 ? 0 : 1;
        setLineG2(line);
        for (vertex = 0; vertex < 2; ++vertex)
        {
            uint32 color = vertex ? end_color : start_color;
            line->p[vertex].rgbc.r = (uint8)color >> shade_shift;
            line->p[vertex].rgbc.g = (uint8)(color >> 8) >> shade_shift;
            line->p[vertex].rgbc.b = (uint8)(color >> 16) >> shade_shift;
            line->p[vertex].xy.x = (sint16)(points[vertex * 2] + dx * offset);
            line->p[vertex].xy.y = (sint16)(points[vertex * 2 + 1] + dy * offset);
        }
        line->p[0].rgbc.code |= 2;
        AddPrim(front_bucket(bucket), line);
        packet_offset += (uint32)sizeof(*line);
    }
    front_render.active->list.used = packet_offset;
}

void front_draw_briefing_view(void)
{
    GAME_OBJECT *preview_model;
    FRONT_TEXT_LAYOUT layout;
    sint16 points[4];
    uint32 scroll, row, line_count, active_row, show_cursor;
    const char *text;
    TILE *tile;
    uint32 character_phase, next_packet, bar_width, model_idx;
    uint32 yaw, pitch, roll;
    uint32 *captured_ot;
    FRONT_MODEL_BOUNDS *bounds;
    uint32 chapter, mission, clip_height, center_x, center_y, description_y;
    FUNCTION_MARKER(0x800AD0C8, "FRONT.OVL");
    scroll = 0;
    if (stream_control.state == STREAM_FADE_IN || (sint16)audio_settings.voice == 0)
        front_briefing.page.started = 1;
    front_font.bank = 0xFD;
    chapter = (sint32)(sint16)campaign_progress.cur.chapter;
    front_briefing.page.frame += 1;
    if (chapter != 0)
    {
        mission = (sint32)(sint16)campaign_progress.cur.mission;
        text = briefing_mission(chapter, mission)->title;
        front_draw_colored_text(text, 46, 64, 0x808080);
    }
    front_reset_text_emphasis();
    row = 1;
    layout.color = 0x505060;
    layout.y = front_briefing.page.y;
    line_count = front_briefing.page.count;
    while ((sint32)row < (sint32)line_count)
    {
        active_row = front_briefing.page.row;
        if ((sint32)active_row < (sint32)row)
            break;
        const BRIEFING_LINE *line = &front_briefing.page.lines[row];
        text = line->text;
        layout.x = 46;
        show_cursor = 0;
        if (layout.y - 100 < 80)
        {
            layout.extra_width = line->extra;
            layout.spaces = line->spaces;
            layout.char_limit = 38;
            if (row == active_row)
            {
                layout.char_limit = front_briefing.page.characters;
                if ((sint32)front_draw_emphasized_text(text, &layout) > 0)
                {
                    front_briefing.page.characters = 0;
                    front_briefing.page.row += 1;
                }
                show_cursor = front_briefing.page.frame & 2;
            }
            else
            {
                front_draw_emphasized_text(text, &layout);
            }
            if ((sint32)layout.y >= 161)
                scroll = 1;
        }
        else if ((sint32)layout.y < 100 && (sint32)(layout.y + 20) > 100)
        {
            layout.extra_width = line->extra;
            layout.spaces = line->spaces;
            layout.char_limit = 38;
            front_draw_emphasized_text_clip_top(text, &layout, (sint32)(100 - layout.y));
        }
        else if (layout.y - 180 < 20)
        {
            layout.extra_width = line->extra;
            scroll = 1;
            layout.spaces = line->spaces;
            active_row = front_briefing.page.row;
            layout.char_limit = 38;
            clip_height = 200 - layout.y;
            if (row == active_row)
            {
                layout.char_limit = front_briefing.page.characters;
                if ((sint32)front_draw_emphasized_text_clip_bottom(text, &layout, (sint32)clip_height) > 0)
                {
                    front_briefing.page.characters = 0;
                    front_briefing.page.row += 1;
                }
                show_cursor = front_briefing.page.frame & 2;
            }
            else
            {
                front_draw_emphasized_text_clip_bottom(text, &layout, (sint32)clip_height);
            }
        }
        else
        {
            front_scan_text_emphasis(text);
        }
        if (show_cursor != 0)
        {
            tile = front_make_tile((sint16)layout.x, (sint16)layout.y, 10, 20, 0xFFFFFF);
            AddPrim(front_render.active->ot + 1, tile);
            front_render.active->list.used += (uint32)sizeof(*tile);
        }
        ++row;
        layout.y += 20;
    }
    if (front_briefing.page.started == 1)
    {
        character_phase = front_briefing.page.character_phase;
        character_phase += front_briefing.page.character_rate;
        front_briefing.page.character_phase = character_phase;
        if ((sint32)character_phase >= 256)
        {
            character_phase -= 256;
            front_briefing.page.character_phase = character_phase;
            front_briefing.page.characters += 1;
        }
    }
    if (scroll != 0 && GetODE() != 0)
    {
        front_briefing.page.y -= 2;
    }
    video_view.geom_x = 320;
    video_view.geom_y = 240;
    SetGeomOffset(320, 240);
    SetGeomScreen((sint32)front_proj_distance);
    captured_ot = front_render.active->ot;
    preview_model = front_preview.slots[0].object;
    yaw = preview_model->motion.angles[OBJECT_YAW];
    preview_model->motion.angles[OBJECT_YAW] = yaw + 2;
    pitch = preview_model->motion.angles[OBJECT_PITCH];
    preview_model->motion.angles[OBJECT_PITCH] = pitch + 2;
    roll = preview_model->motion.angles[OBJECT_ROLL];
    preview_model->motion.angles[OBJECT_ROLL] = roll + 1;
    render_state.ot_base = captured_ot;
    render_state.ot_count = FRONT_BUCKETS;
    render_state.list = &front_render.active->list;
    matrix_set_identity(&preview_model->rot);
    bounds = &front_preview.bounds[0];
    preview_model->rot.m[0][0] = (sint16)((uint32)((sint32)((uint32)(sint32)preview_model->rot.m[0][0]) >> ((0u - bounds->scale_shift) & 31)));
    preview_model->rot.m[1][1] = (sint16)((uint32)((sint32)((uint32)(sint32)preview_model->rot.m[1][1]) >> ((0u - bounds->scale_shift) & 31)));
    preview_model->rot.m[2][2] = (sint16)((uint32)((sint32)((uint32)(sint32)preview_model->rot.m[2][2]) >> ((0u - bounds->scale_shift) & 31)));
    front_apply_object_rot(preview_model);
    preview_model->rot.t[0] = preview_model->motion.coords[0];
    bounds = &front_preview.bounds[0];
    preview_model->rot.t[1] = preview_model->motion.coords[1];
    preview_model->rot.t[2] = ((uint32)(((sint16)(uint32)((uint16)bounds->radius)) >> 1));
    SetRotMatrix(&preview_model->rot);
    SetTransMatrix(&preview_model->rot);
    mesh_draw_state.depth_shift = 0;
    mesh_render_wire(&front_preview.preview_mesh, 0x82008);
    center_x = video_view.center_x;
    center_y = video_view.center_y;
    video_view.geom_x = center_x;
    video_view.geom_y = center_y;
    SetGeomOffset((sint32)center_x, (sint32)center_y);
    SetGeomScreen(video_view.proj);
    front_draw_viewer_controls();
    bar_width = (sint32)(sint16)(front_briefing.page.progress >> 16);
    tile = front_make_tile(100, 370, (sint16)bar_width, 20, 0x606030);
    if (front_briefing.page.started != 0)
    {
        if ((sint32)bar_width >= 400)
        {
            tile->w = 400;
        }
        else
        {
            front_briefing.page.progress += front_briefing.page.progress_rate;
        }
    }
    tile->rgbc.code |= 2;
    next_packet = front_render.active->list.used + (uint32)sizeof(*tile);
    AddPrim(front_render.active->ot + 1, tile);
    points[0] = 96;
    points[1] = 365;
    points[2] = 504;
    points[3] = 365;
    front_render.active->list.used = next_packet;
    front_draw_embossed_line(points, 0xC0C060, 1);
    points[1] = 395;
    points[3] = 395;
    front_draw_embossed_line(points, 0xC0C060, 1);
    points[0] = 95;
    points[2] = 95;
    points[1] = 365;
    front_draw_embossed_line(points, 0xC0C060, 1);
    points[0] = 505;
    points[2] = 505;
    points[1] = 365;
    points[3] = 395;
    front_draw_embossed_line(points, 0xC0C060, 1);
    model_idx = front_briefing.model_idx;
    front_font.bank = 0x53;
    text = briefing_models[model_idx].description[2];
    description_y = 350;
    if (*text)
    {
        front_draw_colored_text(text, 95, 350, 0x404040);
        description_y = 335;
    }
    text = briefing_models[front_briefing.model_idx].description[1];
    if (*text)
    {
        front_draw_colored_text(text, 95, description_y, 0x404040);
        description_y -= 15;
    }
    text = briefing_models[front_briefing.model_idx].description[0];
    front_draw_colored_text(text, 95, description_y, 0x404040);
}

void front_draw_distance_scales(void)
{
    char label[104];
    uint32 slot;
    uint32 scale_gap;
    uint32 step_mag;
    uint32 tick_spacing;
    uint32 distance_step;
    uint32 tick_idx;
    uint32 tick_offset;
    uint32 distance;
    LINE_F2 *line;
    uint32 x;
    uint32 y;
    uint32 label_width;
    uint32 tick_height;
    uint32 r;
    uint32 g;
    uint32 b;
    FUNCTION_MARKER(0x800937D8, "FRONT.OVL");
    front_font.bank = 0;
    for (slot = 0; slot < 2; ++slot)
    {
        FRONT_PREVIEW_SLOT *preview = &front_preview.slots[slot];
        if (preview->model_idx == 0xFFFFFFFE)
            continue;
        scale_gap = preview->target_scale - preview->scale;
        if ((sint32)scale_gap < 0)
            scale_gap = 0 - scale_gap;
        step_mag = preview->scale_step;
        if ((sint32)step_mag < 0)
            step_mag = 0 - step_mag;
        if ((sint32)scale_gap < (sint32)step_mag)
            preview->scale = preview->target_scale;
        else
            preview->scale += preview->scale_step;
        tick_spacing = preview->scale;
        distance_step = 2;
        while ((sint32)tick_spacing < 0x6276)
        {
            tick_spacing *= 5;
            distance_step *= 5;
        }
        tick_idx = 0;
        tick_offset = 0;
        distance = 0;
        do
        {
            line = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*line));
            setLineF2(line);
            if (!((sint32)tick_idx % 5))
            {
                r = distance_step == 50 || distance_step == 10 ? 80 : 0;
                g = distance_step == 50 ? 0 : 80;
                b = 0;
                tick_height = 8;
            }
            else
            {
                r = distance_step == 50 ? 80 : 0;
                g = 80;
                b = distance_step == 50 || distance_step == 10 ? 0 : 80;
                tick_height = 5;
            }
            line->rgbc.r = (uint8)r;
            line->rgbc.g = (uint8)g;
            line->rgbc.b = (uint8)b;
            x = preview->scale_x + ((sint32)tick_offset >> 12);
            y = preview->scale_y;
            line->p[0].x = (sint16)x;
            line->p[0].y = (sint16)y;
            line->p[1].x = (sint16)x;
            line->p[1].y = (sint16)(y + tick_height);
            AddPrim(front_render.active->ot, line);
            front_render.active->list.used += (uint32)sizeof(*line);
            if (!((sint32)tick_idx % 5))
            {
                sprintf(label, "%d", (sint32)distance);
                label_width = (uint32)strlen(label) * 5;
                front_draw_colored_text(label, x - ((sint32)(label_width + (label_width >> 31)) >> 1), preview->scale_y + tick_height + 5, 0x8000);
            }
            ++tick_idx;
            tick_offset += tick_spacing;
            distance += distance_step;
        } while ((sint32)tick_offset <= 0x9FFFF);
    }
}

static void front_draw_viewer_tile(uint32 x, uint32 y, uint32 width, uint32 height, uint32 color)
{
    TILE *tile = front_make_tile((sint16)x, (sint16)y, (sint16)width, (sint16)height, color);
    tile->rgbc.code |= 2;
    AddPrim(front_render.active->ot + (front_render.last_bucket - 1), tile);
    front_render.active->list.used += (uint32)sizeof(*tile);
}

void front_draw_viewer_backgrounds(void)
{
    uint32 slot;
    uint32 width;
    uint32 height;
    DR_MODE *mode;
    uint32 x;
    uint32 top;
    uint16 page;
    FUNCTION_MARKER(0x80093B24, "FRONT.OVL");
    for (slot = 0; slot < 2; ++slot)
    {
        FRONT_PREVIEW_SLOT *preview = &front_preview.slots[slot];
        if (preview->model_idx == 0xFFFFFFFE)
            continue;
        if ((sint32)preview->height < 160)
        {
            preview->b = 255;
            preview->g = 255;
            preview->r = 255;
        }
        else
        {
            preview->r = (uint8)((uint32)preview->r > 16 ? (uint32)preview->r - 16 : 0);
            preview->g = (uint8)((uint32)preview->g > 16 ? (uint32)preview->g - 16 : 0);
            preview->b = (uint8)((uint32)preview->b > 48 ? (uint32)preview->b - 14 : 0);
        }
        width = front_preview.slots[0].width;
        x = preview->scr_x - (sint32)width / 2;
        height = preview->height;
        top = preview->scr_y - ((sint32)height >> 1);
        if (preview->r)
        {
            uint32 color = preview->r | (uint32)preview->g << 8 | (uint32)preview->b << 16;
            uint32 edge_height = (sint32)height < 8 ? height : 8;
            uint32 bottom = (sint32)height < 8 ? preview->scr_y : preview->scr_y + ((sint32)height >> 1) - 8;
            front_draw_viewer_tile(x, top, width, edge_height, color);
            front_draw_viewer_tile(x, bottom, width, edge_height, color);
        }
        front_draw_viewer_tile(x, top, width, height, 0x301010);
    }
    page = GetTPage(0, 0, 0, 0);
    mode = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*mode));
    SetDrawMode(mode, 0, 0, page, NULL);
    AddPrim(front_render.active->ot + (front_render.last_bucket - 1), mode);
    front_render.active->list.used += (uint32)sizeof(*mode);
}

typedef struct FRONT_NODE_STYLE
{
    uint32 color;
    sint32 semi;
    uint32 button_bank;
} FRONT_NODE_STYLE;

static sint32 front_node_style(const FRONT_LINK *node, FRONT_NODE_STYLE *style)
{
    sint32 action = (sint16)node->action;
    uint32 action_state = 0;
    if (action > 0)
    {
        XASSERT(action >= 31 && action <= 45);
        action_state = front_menu.action_state[action - 31];
    }
    if (action_state == 2)
        return 0;
    if (action_state == 1)
    {
        style->color = 0x141414;
        style->semi = 0;
        style->button_bank = 3;
    }
    else if (action == (sint16)front_flow.sel_action)
    {
        style->color = node->highlight_color;
        style->semi = node->highlight_blend == 1;
        style->button_bank = 0;
    }
    else
    {
        style->color = node->base_color.word;
        style->semi = node->blend == 1;
        style->button_bank = action == -1 ? 0 : 3;
    }
    return 1;
}

static void front_fill_menu_spr(SPRT *spr, const ATLAS_ENTRY *atlas, sint32 depth, uint32 color, sint32 semi)
{
    uint32 texel_shift = 2u - depth & 31;
    setSprt(spr);
    spr->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << texel_shift);
    spr->p[0].uv.v = (uint8)atlas->y;
    spr->w = (sint16)((uint32)atlas->width << texel_shift);
    spr->h = atlas->height;
    spr->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
    spr->rgbc.r = (uint8)color;
    spr->rgbc.g = (uint8)(color >> 8);
    spr->rgbc.b = (uint8)(color >> 16);
    if (semi)
        spr->rgbc.code |= 2;
}

static void front_set_spr_mode(uint32 bucket, const ATLAS_ENTRY *atlas, sint32 depth)
{
    uint16 page = GetTPage(depth, 1, atlas->x, atlas->y);
    DR_MODE *mode = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*mode));
    SetDrawMode(mode, 0, 1, page, NULL);
    AddPrim(front_bucket(bucket), mode);
    front_render.active->list.used += (uint32)sizeof(*mode);
}

void front_draw_centered_spr(uint32 tex, uint32 x, uint32 y, uint32 color)
{
    FUNCTION_MARKER(0x800B2458, "FRONT.OVL");
    const ATLAS_ENTRY *atlas = &tex_atlas[tex];
    SPRT *spr = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*spr));
    front_fill_menu_spr(spr, atlas, atlas->depth, color, 0);
    spr->p[0].xy.x = (sint16)(x - (sint16)spr->w / 2);
    spr->p[0].xy.y = (sint16)(y - (sint16)spr->h / 2);
    AddPrim(front_bucket(0), spr);
    front_render.active->list.used += (uint32)sizeof(*spr);
    front_set_spr_mode(0, atlas, atlas->depth);
}

void front_draw_rect_node(FRONT_LINK *node)
{
    FUNCTION_MARKER(0x8008CFB4, "FRONT.OVL");
    FRONT_NODE_STYLE style;
    TILE *tile;
    if (!front_node_style(node, &style))
        return;
    tile = front_make_tile((sint16)(node->owner_pane->x + node->x), (sint16)(node->owner_pane->y + node->y), (sint16)node->content.rect.width, (sint16)node->content.rect.height, style.color);
    if (style.semi)
        tile->rgbc.code |= 2;
    AddPrim(front_bucket(1), tile);
    front_render.active->list.used += (uint32)sizeof(*tile);
}

void front_draw_spr_node(FRONT_LINK *node)
{
    FUNCTION_MARKER(0x8008CD3C, "FRONT.OVL");
    FRONT_NODE_STYLE style;
    const ATLAS_ENTRY *atlas;
    SPRT *spr;
    if (!front_node_style(node, &style))
        return;
    atlas = &tex_atlas[(uint32)(sint16)node->content.spr_tex];
    spr = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*spr));
    front_fill_menu_spr(spr, atlas, atlas->depth, style.color, style.semi);
    spr->p[0].xy.x = (sint16)(node->owner_pane->x + node->x);
    spr->p[0].xy.y = (sint16)(node->owner_pane->y + node->y);
    AddPrim(front_bucket(1), spr);
    front_render.active->list.used += (uint32)sizeof(*spr);
    front_set_spr_mode(1, atlas, atlas->depth);
}

static void front_draw_menu_frame(const ATLAS_ENTRY *atlas, sint16 x, sint16 y, sint16 width, uint32 color, sint32 semi, uint32 bucket)
{
    SPRT *left, *right;
    POLY_FT4 *poly;
    uint32 packet_offset;
    packet_offset = front_render.active->list.used;
    left = render_packet_at(&front_render.active->list, packet_offset, sizeof(*left));
    right = render_packet_at(&front_render.active->list, packet_offset + (uint32)sizeof(*left), sizeof(*right));
    poly = render_packet_at(&front_render.active->list, packet_offset + (uint32)(2 * sizeof(SPRT)), sizeof(*poly));
    front_fill_menu_spr(left, atlas, atlas->depth, color, semi);
    front_fill_menu_spr(right, atlas + 2, atlas->depth, color, semi);
    left->p[0].xy.x = x;
    left->p[0].xy.y = y;
    right->p[0].xy.x = (sint16)(left->p[0].xy.x + width - right->w);
    right->p[0].xy.y = left->p[0].xy.y;
    setPolyFT4(poly);
    if (semi)
        poly->rgbc.code |= 2;
    front_fill_frame_strip(poly, atlas + 1, atlas->depth, (sint16)(left->p[0].xy.x + left->w), right->p[0].xy.x, left->p[0].xy.y, color);
    front_render.active->list.used = packet_offset + (uint32)(2 * sizeof(SPRT) + sizeof(*poly));
    AddPrim(front_bucket(bucket), left);
    front_set_spr_mode(bucket, atlas, atlas->depth);
    AddPrim(front_bucket(bucket), right);
    front_set_spr_mode(bucket, atlas + 2, atlas->depth);
    AddPrim(front_bucket(bucket), poly);
}

void front_draw_button_node(FRONT_LINK *node)
{
    FUNCTION_MARKER(0x8008C6F4, "FRONT.OVL");
    FRONT_NODE_STYLE style;
    const ATLAS_ENTRY *atlas;
    if (!front_node_style(node, &style))
        return;
    atlas = tex_atlas + style.button_bank + (uint32)(sint16)node->content.button.tex;
    front_draw_menu_frame(atlas, (sint16)(node->owner_pane->x + node->x), (sint16)(node->owner_pane->y + node->y), (sint16)node->content.button.width, style.color, style.semi, 1);
}

void front_draw_text_entry_frame(uint32 tex, const PSX_RECT *rect, uint32 color)
{
    FUNCTION_MARKER(0x800A63C0, "FRONT.OVL");
    front_draw_menu_frame(&tex_atlas[tex], rect->x, rect->y, rect->w, color, 0, 0);
}

void front_draw_control_seg(uint32 x, uint32 y, uint32 angle, uint32 trail)
{
    const ATLAS_ENTRY *atlas = &tex_atlas[479];
    POLY_FT4 *poly;
    uint32 width, height, depth, texel_shift, c, s;
    uint32 px[4], py[4], corner, ty, tx;
    FUNCTION_MARKER(0x800ADEC8, "FRONT.OVL");
    poly = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*poly));
    width = atlas->advance;
    height = atlas->height;
    depth = atlas->depth;
    px[0] = 0;
    px[1] = 0 - width;
    px[2] = 0;
    px[3] = 0 - width;
    py[0] = 0xFFFFFFE0;
    py[1] = 0xFFFFFFE0;
    py[2] = height - 32;
    py[3] = height - 32;
    texel_shift = 2 - depth & 31;
    setPolyFT4(poly);
    poly->rgbc.r = trail ? 8 : 24;
    poly->rgbc.g = trail ? 16 : 48;
    poly->rgbc.b = trail ? 16 : 48;
    c = rcos((sint32)angle);
    s = rsin((sint32)angle);
    for (corner = 0; corner < 4; ++corner)
    {
        ty = py[corner] * c + px[corner] * s;
        tx = px[corner] * c - py[corner] * s;
        poly->p[corner].xy.x = (sint16)(x - ((sint32)ty >> 12));
        poly->p[corner].xy.y = (sint16)(y + ((sint32)tx >> 12));
    }
    poly->p[1].attr = GetTPage((sint32)depth, 1, atlas->x, atlas->y);
    poly->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
    poly->rgbc.code |= 2;
    poly->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << texel_shift);
    poly->p[0].uv.v = (uint8)atlas->y;
    poly->p[1].uv.u = (uint8)(poly->p[0].uv.u + ((uint32)atlas->width << texel_shift) - 1u);
    poly->p[1].uv.v = poly->p[0].uv.v;
    poly->p[2].uv.u = poly->p[0].uv.u;
    poly->p[2].uv.v = (uint8)(poly->p[0].uv.v + (uint8)atlas->height - 1);
    poly->p[3].uv.u = poly->p[1].uv.u;
    poly->p[3].uv.v = poly->p[2].uv.v;
    AddPrim(front_bucket(1), poly);
    front_render.active->list.used += (uint32)sizeof(*poly);
}

static void front_draw_ship_arrow(uint32 x, uint32 y, uint32 active, uint32 *arrow_phase, uint32 reverse)
{
    const ATLAS_ENTRY *atlas = &tex_atlas[482];
    sint32 advance = atlas->advance;
    uint32 phase = *arrow_phase + active;
    sint32 period = (sint16)(advance / 3);
    uint32 width, texel_shift, strip;
    uint8 r, cyan;
    if (!period || phase == 0x80000000 && period == -1)
        abort();
    phase = (sint32)phase % period;
    width = advance >> 2;
    *arrow_phase = phase;
    texel_shift = 2 - atlas->depth & 31;
    r = active == 1 ? 64 : 32;
    cyan = active == 1 ? 128 : 64;
    for (strip = 0; strip < 3; ++strip)
    {
        uint32 left = strip == 0 ? x : strip == 1 ? x + width + width : x + width;
        uint32 span = width - (strip == 1);
        uint32 u = (((uint16)atlas->x & 63u) << texel_shift) + phase;
        uint32 vertex;
        XY xy[4];
        UV uv[4];
        uint16 page, clut;
        if (!reverse && strip == 1 || reverse && strip == 0)
            u += width + width - period;
        else if (strip == 2)
            u += width - (reverse ? 1 : 0);
        for (vertex = 0; vertex < 4; ++vertex)
        {
            uint32 right = vertex & 1;
            uint32 bottom = vertex >> 1;
            xy[vertex].x = (sint16)(left + (right ? span : 0));
            xy[vertex].y = (sint16)(y + (bottom ? (uint16)atlas->height - 1u : 0));
            uv[vertex].u = (uint8)(u + ((right != reverse) ? span + (reverse && strip == 2) : 0));
            uv[vertex].v = (uint8)((uint8)atlas->y + (bottom ? (uint8)atlas->height - 1u : 0));
        }
        page = GetTPage(atlas->depth, 1, atlas->x, atlas->y);
        clut = GetClut(atlas->clut_x, atlas->clut_y);
        if (strip < 2)
        {
            POLY_GT4 *poly = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*poly));
            setPolyGT4(poly);
            for (vertex = 0; vertex < 4; ++vertex)
            {
                uint32 lit = (vertex & 1) != strip;
                poly->p[vertex].rgbc.r = lit ? r : 0;
                poly->p[vertex].rgbc.g = lit ? cyan : 0;
                poly->p[vertex].rgbc.b = lit ? cyan : 0;
                poly->p[vertex].xy = xy[vertex];
                poly->p[vertex].uv = uv[vertex];
            }
            poly->p[0].rgbc.code |= 2;
            poly->p[0].attr = clut;
            poly->p[1].attr = page;
            AddPrim(front_bucket(0), poly);
            front_render.active->list.used += (uint32)sizeof(*poly);
        }
        else
        {
            POLY_FT4 *poly = render_packet_at(&front_render.active->list, front_render.active->list.used, sizeof(*poly));
            setPolyFT4(poly);
            poly->rgbc.r = r;
            poly->rgbc.g = cyan;
            poly->rgbc.b = cyan;
            poly->rgbc.code |= 2;
            for (vertex = 0; vertex < 4; ++vertex)
            {
                poly->p[vertex].xy = xy[vertex];
                poly->p[vertex].uv = uv[vertex];
            }
            poly->p[0].attr = clut;
            poly->p[1].attr = page;
            AddPrim(front_bucket(0), poly);
            front_render.active->list.used += (uint32)sizeof(*poly);
        }
    }
}

void front_draw_prev_ship_arrow(uint32 x, uint32 y, uint32 active)
{
    FUNCTION_MARKER(0x80095D90, "FRONT.OVL");
    front_draw_ship_arrow(x, y, active, &front_preview.prev_arrow_phase, 0);
}

void front_draw_next_ship_arrow(uint32 x, uint32 y, uint32 active)
{
    FUNCTION_MARKER(0x800962AC, "FRONT.OVL");
    front_draw_ship_arrow(x, y, active, &front_preview.next_arrow_phase, 1);
}

uint32 front_configure_background_light(uint32 light_idx, uint32 x, uint32 y, uint32 color, uint32 falloff)
{
    BACKGROUND_LIGHT *light;
    uint32 channel_idx;
    FUNCTION_MARKER(0x8009A458, "FRONT.OVL");
    if (light_idx >= BACKGROUND_LIGHTS)
        abort();
    light = &front_render.background.lights[light_idx];
    light->x = (sint16)x;
    light->y = (sint16)y;
    light->falloff = (sint16)falloff;
    for (channel_idx = 0; channel_idx < 3; ++channel_idx)
    {
        uint8 level = (uint8)(color >> (channel_idx * 8));
        light->target[channel_idx] = level;
        light->step[channel_idx] = (uint8)(((uint64)level * 0x4EC4EC4F) >> 34);
    }
    return light->step[2];
}

void front_configure_background(uint32 columns, uint32 rows)
{
    FRONT_BACKGROUND *background = &front_render.background;
    uint32 slot;
    FUNCTION_MARKER(0x8009A550, "FRONT.OVL");
    if (columns != BACKGROUND_COLUMNS || rows != BACKGROUND_ROWS)
        abort();
    if (!gpu_register_packet_range(background->quads, sizeof(background->quads)))
        abort();
    background->bank = 0;
    // retain the original vertex-count reservations for both quad lists
    background->quad_reservations[0] = heap_alloc_back(BACKGROUND_VERTICES * sizeof(POLY_GT4));
    background->quad_reservations[1] = heap_alloc_back(BACKGROUND_VERTICES * sizeof(POLY_GT4));
    background->point_reservation = heap_alloc_back(sizeof(background->points));
    background->color_reservation = heap_alloc_back(sizeof(background->colors));
    front_configure_background_light(0, 320, 240, 0, 9);
    front_configure_background_light(1, 40, 40, 0x105010, 9);
    front_configure_background_light(2, 600, 440, 0x501010, 9);
    for (slot = 0; slot < BACKGROUND_LIGHTS; ++slot)
    {
        BACKGROUND_LIGHT *light = &background->lights[slot];
        memcpy(light->cur, light->target, sizeof(light->cur));
    }
}

void front_close_background(void)
{
    FRONT_BACKGROUND *background = &front_render.background;
    FUNCTION_MARKER(0x8009A844, "FRONT.OVL");
    heap_free(background->quad_reservations[background->bank]);
    heap_free(background->quad_reservations[background->bank ^ 1]);
    heap_free(background->point_reservation);
    heap_free(background->color_reservation);
}

static void front_shade_background(FRONT_BACKGROUND *background, uint32 vertex_idx, uint32 y_offset)
{
    const XY *point = &background->points[vertex_idx];
    RGBC *color = &background->colors[vertex_idx];
    uint8 channels[3] = {8, 20, 16};
    uint32 x = point->x;
    uint32 y = point->y + y_offset;
    uint32 slot, component;
    for (slot = 0; slot < BACKGROUND_LIGHTS; ++slot)
    {
        const BACKGROUND_LIGHT *light = &background->lights[slot];
        uint32 dx, dy, intensity;
        if (light->falloff == -1)
            continue;
        dx = x - light->x;
        dy = y - light->y;
        intensity = 176 - (uint32)((sint32)(dx * dx + dy * dy) >> ((uint32)light->falloff & 31));
        if ((sint32)intensity < 0)
            intensity = 0;
        for (component = 0; component < 3; ++component)
        {
            uint32 scaled_channel = intensity * light->cur[component];
            channels[component] = (uint8)(channels[component] + (uint32)((sint32)scaled_channel >> 8));
        }
    }
    color->r = channels[0];
    color->g = channels[1];
    color->b = channels[2];
}

static void front_background_quad(POLY_GT4 *poly, const FRONT_BACKGROUND *background, uint32 top_left_idx, uint32 y_offset, const ATLAS_ENTRY *atlas, uint16 page)
{
    const uint32 stride = BACKGROUND_COLUMNS + 1;
    uint32 texel_shift = 2 - atlas->depth & 31;
    uint32 u0 = ((uint16)atlas->x & 63u) << texel_shift;
    uint32 v0 = (uint8)atlas->y;
    uint32 u1 = u0 + ((uint32)atlas->width << texel_shift) - 1;
    uint32 v1 = v0 + atlas->height;
    uint32 vertex;
    for (vertex = 0; vertex < 4; ++vertex)
    {
        uint32 point_idx = top_left_idx + (vertex >> 1) * stride + (vertex & 1);
        const RGBC *color = &background->colors[point_idx];
        poly->p[vertex].rgbc.r = color->r;
        poly->p[vertex].rgbc.g = color->g;
        poly->p[vertex].rgbc.b = color->b;
        poly->p[vertex].xy.x = background->points[point_idx].x;
        poly->p[vertex].xy.y = (sint16)((uint32)background->points[point_idx].y + y_offset);
        poly->p[vertex].uv.u = (uint8)((vertex & 1) ? u1 : u0);
        poly->p[vertex].uv.v = (uint8)(vertex >= 2 ? v1 : v0);
    }
    poly->p[1].attr = page;
}

void front_init_background(void)
{
    FRONT_BACKGROUND *background = &front_render.background;
    const ATLAS_ENTRY *atlas;
    uint32 grid_height, row_height, y_offset, row, column;
    FUNCTION_MARKER(0x8009A89C, "FRONT.OVL");
    grid_height = video_standard ? 480 : 448;
    row_height = grid_height / BACKGROUND_ROWS;
    y_offset = row_height - (sint32)background->phase % (sint32)row_height;
    atlas = &tex_atlas[(background->phase & 15) + 449];
    for (row = 0; row <= BACKGROUND_ROWS; ++row)
    {
        for (column = 0; column <= BACKGROUND_COLUMNS; ++column)
        {
            uint32 vertex_idx = row * (BACKGROUND_COLUMNS + 1) + column;
            background->points[vertex_idx].x = (sint16)(column * 640 / BACKGROUND_COLUMNS);
            background->points[vertex_idx].y = (sint16)(row * grid_height / BACKGROUND_ROWS + 2);
            front_shade_background(background, vertex_idx, 0);
        }
    }
    for (row = 0; row < BACKGROUND_ROWS; ++row)
    {
        for (column = 0; column < BACKGROUND_COLUMNS; ++column)
        {
            uint32 vertex_idx = row * (BACKGROUND_COLUMNS + 1) + column;
            uint32 cell = row * BACKGROUND_COLUMNS + column;
            POLY_GT4 *poly0 = &background->quads[background->bank][cell];
            POLY_GT4 *poly1 = &background->quads[background->bank ^ 1][cell];
            uint16 page;
            setPolyGT4(poly0);
            setPolyGT4(poly1);
            poly0->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
            poly1->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
            page = GetTPage(atlas->depth, 1, atlas->x, atlas->y);
            front_background_quad(poly0, background, vertex_idx, y_offset, atlas, page);
            front_background_quad(poly1, background, vertex_idx, y_offset, atlas, page);
        }
    }
}

void front_draw_background(void)
{
    FRONT_BACKGROUND *background = &front_render.background;
    const ATLAS_ENTRY *atlas;
    sint32 row_height;
    uint32 y_offset, vertex_idx, row, column;
    FUNCTION_MARKER(0x8009AF20, "FRONT.OVL");
    row_height = background->points[BACKGROUND_COLUMNS + 1].y - background->points[0].y;
    if (!row_height || row_height == -1 && background->phase == 0x80000000)
        abort();
    y_offset = row_height - (sint32)background->phase % row_height;
    atlas = &tex_atlas[(background->phase & 15) + 449];
    for (vertex_idx = 0; vertex_idx < BACKGROUND_VERTICES; ++vertex_idx)
    {
        front_shade_background(background, vertex_idx, y_offset);
    }
    for (row = 0; row < BACKGROUND_ROWS; ++row)
    {
        for (column = 0; column < BACKGROUND_COLUMNS; ++column)
        {
            POLY_GT4 *poly = &background->quads[background->bank][(row * BACKGROUND_COLUMNS + column)];
            uint16 page = GetTPage(atlas->depth, 1, atlas->x, atlas->y);
            front_background_quad(poly, background, row * (BACKGROUND_COLUMNS + 1) + column, y_offset, atlas, page);
            AddPrim(front_render.active->ot + front_render.last_bucket, poly);
        }
    }
    background->bank ^= 1;
    ++background->phase;
}
