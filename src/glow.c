#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

void glow_draw_rays(uint32 x, uint32 y, uint32 size, uint32 depth, uint32 color)
{
    LINE_G2 *line;
    uint32 long_step, medium_step, short_step, ray, packet_offset, outer_x, outer_y;
    FUNCTION_MARKER(0x800BC378, "GAME.OVL");
    if ((sint32)size < 2)
        size = 2;
    long_step = (sint32)size >> 3;
    medium_step = (sint32)size >> 4;
    short_step = (sint32)size >> 5;
    for (ray = 0; ray < 4; ++ray)
    {
        if (ray == 0)
        {
            outer_x = x + long_step;
            outer_y = y - medium_step;
        }
        else if (ray == 1)
        {
            outer_x = x - long_step;
            outer_y = y + medium_step;
        }
        else if (ray == 2)
        {
            outer_x = x - medium_step;
            outer_y = y - short_step;
        }
        else
        {
            outer_x = x + medium_step;
            outer_y = y + short_step;
        }
        packet_offset = render_state.list->used;
        line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
        render_state.list->used = packet_offset + 20;
        line->p[0].rgbc.rgbc = 0;
        line->p[0].xy.x = (sint16)(uint16)outer_x;
        line->p[0].xy.y = (sint16)(uint16)outer_y;
        line->p[1].xy.x = (sint16)(uint16)x;
        line->p[1].xy.y = (sint16)(uint16)y;
        line->p[1].rgbc.rgbc = color;
        setLineG2(line);
        SetSemiTrans(line, 1);
        render_insert_prim((sint32)depth, line);
    }
}

void glow_draw_radial(const VECTOR *pos, uint32 radius, uint32 color, uint32 perspective)
{
    POLY_G3 *poly;
    const uint32 *camera_coords;
    SVECTOR point;
    sint32 scr, proj, flags;
    uint32 x, y, z, shift = 0;
    uint32 depth, divisor, packet_offset, phase = 0, sector, angle, radial_offset, center_x, center_y;
    FUNCTION_MARKER(0x800849F4, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera_coords = (camera_state.active)->coords;
    x = pos->vx - camera_coords[0];
    y = pos->vy - camera_coords[1];
    z = pos->vz - camera_coords[2];
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) < 0x4000 && (sint32)((sint32)y < 0 ? 0 - y : y) < 0x4000 && (sint32)((sint32)z < 0 ? 0 - z : z) < 0x4000)
            break;
        ++shift;
        x = (sint32)x >> 1;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
    }
    point.vx = (sint16)x;
    point.vy = (sint16)y;
    point.vz = (sint16)z;
    depth = (uint32)RotTransPers(&point, &scr, &proj, &flags) << ((uint32)(sint32)(sint16)shift + 2 & 31);
    if ((sint32)depth < 26 || (flags & 0xFFFF0000) != 0)
        return;
    if ((uint16)perspective != 0)
    {
        divisor = (sint32)depth >> 4;
        if (divisor == 0)
            xport_mips_break(7);
        if (divisor == 0xFFFFFFFF && radius == 0x80000000)
            xport_mips_break(0x5D);
        radius = (uint32)((sint64)(sint32)radius / (sint32)divisor);
    }
    center_x = (uint16)scr;
    center_y = (uint16)((uint32)scr >> 16);
    for (sector = 0; sector < 12; ++sector)
    {
        packet_offset = render_state.list->used;
        poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        render_state.list->used = packet_offset + 28;
        poly->p[0].rgbc.rgbc = color;
        poly->p[1].rgbc.rgbc = 0;
        poly->p[2].rgbc.rgbc = 0;
        setPolyG3(poly);
        angle = (sint32)(sint16)phase;
        poly->p[0].xy.x = (sint16)center_x;
        poly->p[0].xy.y = (sint16)center_y;
        radial_offset = radius * rcos((sint32)angle);
        poly->p[1].xy.x = (sint16)(center_x + ((sint32)radial_offset >> 12));
        radial_offset = radius * rsin((sint32)angle);
        angle += 0x155;
        poly->p[1].xy.y = (sint16)(center_y + ((sint32)radial_offset >> 13));
        radial_offset = radius * rcos((sint32)angle);
        poly->p[2].xy.x = (sint16)(center_x + ((sint32)radial_offset >> 12));
        radial_offset = radius * rsin((sint32)angle);
        phase += 0x155;
        poly->p[0].rgbc.code |= 2;
        poly->p[2].xy.y = (sint16)(center_y + ((sint32)radial_offset >> 13));
        render_insert_prim((sint32)depth, poly);
    }
}

static void glow_hd_disc(sint32 x, sint32 y, float radius, uint32 center, uint32 edge, RENDER_LAYER layer)
{
    for (uint32 i = 0; i < 16; ++i)
    {
        POLY_G3 *poly = render_packet_at(render_state.list, render_state.list->used, sizeof(*poly));
        float points[8] = {(float)x, (float)y};
        for (uint32 j = 1; j <= 2; ++j)
        {
            float a = (float)(i + j - 1) * (256.0f * RAD12);
            points[j * 2] = x + sinf(a) * radius;
            points[j * 2 + 1] = y + cosf(a) * radius * 0.5f;
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            poly->p[j].rgbc.rgbc = j ? edge : center;
            poly->p[j].xy.x = (sint16)points[j * 2];
            poly->p[j].xy.y = (sint16)points[j * 2 + 1];
        }
        setPolyG3(poly);
        SetSemiTrans(poly, 1);
        render_enqueue(NULL, poly, layer);
        hd_screen_points(layer, points);
        render_state.list->used += sizeof(*poly);
    }
}

void glow_draw_proj_ring(sint32 x, sint32 y, sint32 radius, uint32 center_color, uint32 edge_color)
{
    if (hd_active())
    {
        glow_hd_disc(x, y, (float)radius, center_color, edge_color, LAYER_EFFECT);
        return;
    }
    POLY_G3 *poly;
    uint32 angle, outer_radius, s, c, cur_x, cur_y, next_x, next_y;
    uint32 packet_offset;
    FUNCTION_MARKER(0x800CE3D4, "GAME.OVL");
    outer_radius = math_add_checked(radius >> 2, radius, 0x800CE424);
    angle = 0;
    do
    {
        s = render_s_table[angle & 0xFFF];
        c = render_s_table[angle + 0x400 & 0xFFF];
        cur_x = math_add_checked((uint32)((sint32)(s * radius) >> 12), x, 0x800CE470);
        cur_y = math_add_checked((uint32)((sint32)(c * radius) >> 13), y, 0x800CE480);
        math_add_checked((uint32)((sint32)(s * outer_radius) >> 12), x, 0x800CE490);
        math_add_checked((uint32)((sint32)(c * outer_radius) >> 13), y, 0x800CE4A0);
        angle += 0x100;
        s = render_s_table[angle & 0xFFF];
        c = render_s_table[angle + 0x400 & 0xFFF];
        next_x = math_add_checked((uint32)((sint32)(s * radius) >> 12), x, 0x800CE4F0);
        next_y = math_add_checked((uint32)((sint32)(c * radius) >> 13), y, 0x800CE500);
        math_add_checked((uint32)((sint32)(s * outer_radius) >> 12), x, 0x800CE510);
        math_add_checked((uint32)((sint32)(c * outer_radius) >> 13), y, 0x800CE520);
        packet_offset = render_state.list->used;
        poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        poly->p[0].rgbc.rgbc = center_color;
        poly->p[1].rgbc.rgbc = edge_color;
        poly->p[2].rgbc.rgbc = edge_color;
        setPolyG3(poly);
        poly->p[0].rgbc.code |= 2;
        poly->p[0].xy.x = (sint16)x;
        poly->p[0].xy.y = (sint16)y;
        poly->p[1].xy.x = (sint16)cur_x;
        poly->p[1].xy.y = (sint16)cur_y;
        poly->p[2].xy.x = (sint16)next_x;
        poly->p[2].xy.y = (sint16)next_y;
        render_enqueue(hd_active() ? NULL : render_state.ot_base, poly, LAYER_EFFECT);
        packet_offset = render_state.list->used;
        packet_offset = math_add_checked(packet_offset, 0x1C, 0x800CE5BC);
        render_state.list->used = packet_offset;
    } while (angle < 0x1000);
}

void glow_draw_star(const uint32 pos[3], uint32 color, uint32 size)
{
    FUNCTION_MARKER(0x8008E590, "GAME.OVL");
    POLY_G3 *poly;
    SVECTOR vertex;
    sint32 scr, proj, flags, scaled_radius;
    OBJECT_MOTION *camera;
    uint32 x, y, z, scaled_size, size_shifts, coord_shifts, angle, depth;
    uint32 numerator, large_radius, small_radius, packet_offset, side_angle, radial_offset;
    uint32 sx, sy, ray, side, dim_color;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = camera_state.active;
    x = pos[0] - camera->coords[0];
    y = pos[1] - camera->coords[1];
    angle = frame_number << 5;
    z = pos[2] - camera->coords[2];
    scaled_size = size;
    size_shifts = 0;
    while ((sint32)scaled_size > 64000)
    {
        scaled_size = (sint32)scaled_size >> 1;
        x = (sint32)x >> 1;
        z = (sint32)z >> 1;
        y = (sint32)y >> 1;
        ++size_shifts;
    }
    coord_shifts = 0;
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) <= 16380 && (sint32)((sint32)y < 0 ? 0 - y : y) <= 16380 && (sint32)((sint32)z < 0 ? 0 - z : z) <= 16380)
            break;
        x = (sint32)x >> 1;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
        ++coord_shifts;
    }
    vertex.vx = (sint16)x;
    vertex.vy = (sint16)y;
    vertex.vz = (sint16)z;
    vertex.pad = 0;
    depth = RotTransPers(&vertex, &scr, &proj, &flags);
    depth <<= (uint32)(sint32)(sint16)coord_shifts + 2 & 31;
    if ((sint32)depth < 32)
        return;
    numerator = (((scaled_size << 5) - scaled_size) << 2) + scaled_size;
    numerator <<= 9;
    scaled_radius = (sint32)numerator / (sint32)depth;
    depth += (uint32)(sint32)(sint16)size_shifts;
    large_radius = scaled_radius >> 8;
    small_radius = scaled_radius >> 11;
    sx = (uint16)scr;
    sy = (uint16)((uint32)scr >> 16);
    for (ray = 0; ray < 4; ++ray)
    {
        for (side = 0; side < 2; ++side)
        {
            packet_offset = render_state.list->used;
            poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
            render_state.list->used = packet_offset + 0x1C;
            poly->p[0].rgbc.rgbc = color;
            poly->p[1].rgbc.rgbc = 0;
            poly->p[2].rgbc.rgbc = 0;
            setPolyG3(poly);
            SetSemiTrans(poly, 1);
            poly->p[0].xy.x = (sint16)sx;
            poly->p[0].xy.y = (sint16)sy;
            radial_offset = large_radius * rsin(angle);
            poly->p[1].xy.x = (sint16)(sx + ((sint32)radial_offset >> 12));
            radial_offset = large_radius * rcos(angle);
            side_angle = side == 0 ? angle - 0x400 : angle + 0x400;
            poly->p[1].xy.y = (sint16)(sy + ((sint32)radial_offset >> 13));
            radial_offset = small_radius * rsin(side_angle);
            poly->p[2].xy.x = (sint16)(sx + ((sint32)radial_offset >> 12));
            radial_offset = small_radius * rcos(side_angle);
            poly->p[2].xy.y = (sint16)(sy + ((sint32)radial_offset >> 13));
            if (side != 0)
                angle = side_angle;
            render_insert_prim((sint32)depth, poly);
        }
    }
    dim_color = ((uint32)((sint32)color >> 2) & 0x3F) + ((uint32)((sint32)color >> 2) & 0x3F00);
    dim_color += ((uint32)((sint32)color >> 18) & 0x3F) << 16;
    game_emit_radial_effect(pos[0], pos[1], pos[2], (uint32)((sint32)size >> 1), dim_color);
    game_emit_radial_effect(pos[0], pos[1], pos[2], (uint32)((sint32)size >> 3), color);
}

void glow_draw_proj(sint32 x, sint32 y, sint32 radius, uint32 center_color, uint32 edge_color)
{
    if (hd_active())
    {
        glow_hd_disc(x, y, (float)radius, center_color, edge_color, LAYER_BACKGROUND);
        return;
    }
    POLY_G3 *poly;
    uint32 angle, c, cur_x, cur_y, next_x, next_y, packet_offset;
    FUNCTION_MARKER(0x800CE604, "GAME.OVL");
    math_add_checked(radius >> 1, radius, 0x800CE654);
    angle = 0;
    do
    {
        c = render_s_table[angle + 1024 & 0xFFF];
        cur_x = math_add_checked((uint32)((sint32)(((uint32)(sint32)render_s_table[angle & 0xFFF]) * (uint32)radius) >> 12), x, 0x800CE6A0);
        cur_y = math_add_checked((uint32)((sint32)(c * radius) >> 13), y, 0x800CE6B0);
        angle += 256;
        c = render_s_table[angle + 1024 & 0xFFF];
        next_x = math_add_checked((uint32)((sint32)(((uint32)(sint32)render_s_table[angle & 0xFFF]) * (uint32)radius) >> 12), x, 0x800CE700);
        next_y = math_add_checked((uint32)((sint32)(c * radius) >> 13), y, 0x800CE710);
        packet_offset = render_state.list->used;
        poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        poly->p[0].rgbc.rgbc = center_color;
        poly->p[1].rgbc.rgbc = edge_color;
        poly->p[2].rgbc.rgbc = edge_color;
        setPolyG3(poly);
        poly->p[0].rgbc.code |= 2;
        poly->p[0].xy.x = (sint16)(uint32)x;
        poly->p[0].xy.y = (sint16)(uint32)y;
        poly->p[1].xy.x = (sint16)cur_x;
        poly->p[1].xy.y = (sint16)cur_y;
        poly->p[2].xy.x = (sint16)next_x;
        poly->p[2].xy.y = (sint16)next_y;
        render_enqueue(hd_active() ? NULL : render_state.ot_base + 4417, poly, LAYER_BACKGROUND);
        packet_offset = render_state.list->used;
        packet_offset = math_add_checked(packet_offset, 28, 0x800CE7B0);
        render_state.list->used = packet_offset;
    } while (angle < 4096);
}
