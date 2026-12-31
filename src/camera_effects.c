#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void streak_link(void *packet, uint32 depth, uint32 pc)
{
    uint32 *ot_entry;
    if ((sint32)depth >= 0x4000)
    {
        if ((sint32)math_subtract_checked(depth, 0x3FFFFE, pc + 0x1C) > 0)
            depth = 0x3FFFFE;
        ot_entry = hd_active() ? NULL : render_bucket((depth >> 11) + 0x140);
    }
    else
    {
        if ((sint32)depth < 0)
            depth = 0;
        ot_entry = hd_active() ? NULL : render_bucket((depth >> 6) + 0x40);
    }
    render_effect(ot_entry, packet, (sint32)depth);
}

static void streak_emit_quad(POLY_G4 *poly, uint32 packet_offset, uint32 color, uint32 depth, uint32 advance_pc, uint32 link_pc)
{
    poly->p[0].rgbc.rgbc = color;
    poly->p[1].rgbc.rgbc = color;
    poly->p[2].rgbc.rgbc = 0;
    poly->p[3].rgbc.rgbc = 0;
    setPolyG4(poly);
    poly->p[0].rgbc.code |= 2;
    render_state.list->used = math_add_checked(packet_offset, 36, advance_pc);
    streak_link(poly, depth, link_pc);
}

static void streak_emit_triangle(POLY_G3 *poly, uint32 packet_offset, uint32 color, uint32 depth, uint32 advance_pc, uint32 link_pc)
{
    poly->p[0].rgbc.rgbc = color;
    poly->p[1].rgbc.rgbc = 0;
    poly->p[2].rgbc.rgbc = 0;
    setPolyG3(poly);
    poly->p[0].rgbc.code |= 2;
    render_state.list->used = math_add_checked(packet_offset, 28, advance_pc);
    streak_link(poly, depth, link_pc);
}

static void streak_update_and_draw(EFFECT *effect, OBJECT_MOTION *camera)
{
    const STREAK_COLOR *color;
    POLY_G3 *poly0;
    POLY_G4 *poly1;
    LINE_F2 *line;
    uint32 remaining, inner_color, outer_color, coords[6], camera_pos[3], delta[3];
    uint32 abs_coord, mag, shift, scr0, scr1, tmp_scr, tmp_depth;
    uint32 depth0, depth1, width0, width1, dx, dy, abs_dx, abs_dy, minor_delta, major_delta, len;
    uint32 width_shift, width_x, half_width_x, width_y, half_width_y;
    uint32 end_width_x, end_half_x, end_width_y, end_half_y, x0, y0, x1, y1, packet_offset, scaled_len, edge_coord, component;
    uint32 vel[3], pos[3], pending_count;
    static const uint32 relative_pc[3] = {0x800CC458, 0x800CC45C, 0x800CC460};
    static const uint32 endpoint_pc[3] = {0x800CC470, 0x800CC474, 0x800CC478};
    static const uint32 negate_pc[6] = {0x800CC490, 0x800CC49C, 0x800CC4AC, 0x800CC4BC, 0x800CC4CC, 0x800CC4DC};
    SVECTOR point;
    sint32 scr, flags;
    FUNCTION_MARKER(0x800CC3BC, "GAME.OVL");
    while (effect != NULL)
    {
        if (effect->category == 0)
            goto update_streak;
        remaining = (uint16)effect->lifetime;
        color = effect->pal;
        if (remaining < 16)
            color += 16 - remaining;
        inner_color = color->inner;
        outer_color = color->outer;
        effect->visible = (uint16)0;
        for (component = 0; component < 3; ++component)
        {
            camera_pos[component] = camera->coords[component];
        }
        for (component = 0; component < 3; ++component)
        {
            coords[component] = (component == 0 ? effect->pos.vx : component == 1 ? effect->pos.vy : effect->pos.vz);
        }
        for (component = 0; component < 3; ++component)
        {
            coords[component] = math_subtract_checked(coords[component], camera_pos[component], relative_pc[component]);
        }
        for (component = 0; component < 3; ++component)
        {
            delta[component] = effect->streak.coords[component];
        }
        for (component = 0; component < 3; ++component)
        {
            coords[component + 3] = math_add_checked(delta[component], coords[component], endpoint_pc[component]);
        }
        mag = 0;
        for (component = 0; component < 6; ++component)
        {
            abs_coord = coords[component];
            if ((sint32)abs_coord <= 0)
                abs_coord = math_subtract_checked(0, abs_coord, negate_pc[component]);
            mag |= abs_coord;
        }
        mag >>= 14;
        shift = 0;
        while (mag != 0)
        {
            mag >>= 1;
            ++shift;
        }
        if (shift != 0)
            for (component = 0; component < 6; ++component)
            {
                coords[component] = math_shift_right_signed(coords[component], shift);
            }
        if ((sint32)math_subtract_checked(shift, effect->maximum_shift, 0x800CC520) > 0)
            goto update_streak;
        // collision consumes the original visibility bit independently of the HD draw
        if (hd_active())
            hd_shot(effect, inner_color, outer_color, shift);
        point.vx = (sint16)coords[0];
        point.vy = (sint16)coords[1];
        point.vz = (sint16)coords[2];
        depth0 = gte_project_full_depth(&point, &scr, &flags);
        if (flags & 0x80460000)
            goto update_streak;
        depth0 <<= shift & 31;
        if ((sint32)math_subtract_checked(25, depth0, 0x800CC578) > 0)
            goto update_streak;
        scr0 = scr;
        point.vx = (sint16)coords[3];
        point.vy = (sint16)coords[4];
        point.vz = (sint16)coords[5];
        depth1 = gte_project_full_depth(&point, &scr, &flags);
        if (flags & 0x80460000)
            goto update_streak;
        depth1 <<= shift & 31;
        if ((sint32)math_subtract_checked(25, depth1, 0x800CC5CC) > 0)
            goto update_streak;
        scr1 = scr;
        depth0 >>= 2;
        depth1 >>= 2;
        effect->visible = (uint16)1;
        if (hd_active())
        {
            gameplay_scratch = shift;
            goto update_streak;
        }
        if ((sint32)math_subtract_checked((uint32)(sint16)scr0, (uint32)(sint16)scr1, 0x800CC5FC) >= 0)
        {
            tmp_scr = scr0;
            scr0 = scr1;
            scr1 = tmp_scr;
            tmp_depth = depth0;
            depth0 = depth1;
            depth1 = tmp_depth;
        }
        width0 = 32000 / depth0;
        x0 = (uint32)(sint16)scr0;
        x1 = (uint32)(sint16)scr1;
        dx = math_subtract_checked(x0, x1, 0x800CC640);
        if ((sint32)width0 <= 0)
            width0 = 1;
        width1 = 32000 / depth1;
        y0 = math_shift_right_signed(scr0, 16);
        y1 = math_shift_right_signed(scr1, 16);
        dy = math_subtract_checked(y0, y1, 0x800CC664);
        if ((sint32)width1 <= 0)
            width1 = 1;
        depth0 <<= 2;
        depth1 <<= 2;
        abs_dx = (sint32)dx < 0 ? 0 - dx : dx;
        abs_dy = (sint32)dy < 0 ? 0 - dy : dy;
        minor_delta = abs_dx <= abs_dy ? abs_dx : abs_dy;
        major_delta = abs_dx <= abs_dy ? abs_dy : abs_dx;
        scaled_len = math_add_checked(minor_delta, minor_delta << 2, 0x800CC6D0);
        scaled_len = math_add_checked(scaled_len, major_delta << 4, 0x800CC6D8);
        len = scaled_len >> 4;
        if ((sint32)len <= 0)
            len = 1;
        gameplay_scratch = shift;
        dx = (sint32)(dx << 3) / (sint32)len;
        dy = (sint32)(dy << 3) / (sint32)len;
        width_shift = effect->scale;
        width_x = math_shift_right_signed(dx * width0, width_shift);
        half_width_x = math_shift_right_signed(width_x, 1);
        width_y = math_shift_right_signed(dy * width0, width_shift);
        half_width_y = math_shift_right_signed(width_y, 1);
        end_width_x = math_shift_right_signed(dx * width1, width_shift);
        end_half_x = math_shift_right_signed(end_width_x, 1);
        end_width_y = math_shift_right_signed(dy * width1, width_shift);
        end_half_y = math_shift_right_signed(end_width_y, 1);
        packet_offset = render_state.list->used;
        poly1 = render_packet_at(render_state.list, packet_offset, sizeof(*poly1));
        poly1->p[0].xy.xy = scr0;
        poly1->p[1].xy.xy = scr1;
        poly1->p[2].xy.x = (sint16)math_subtract_checked(x0, width_y, 0x800CC770);
        poly1->p[2].xy.y = (sint16)math_add_checked(y0, half_width_x, 0x800CC784);
        poly1->p[3].xy.x = (sint16)math_subtract_checked(x1, end_width_y, 0x800CC798);
        poly1->p[3].xy.y = (sint16)math_add_checked(y1, end_half_x, 0x800CC7AC);
        streak_emit_quad(poly1, packet_offset, outer_color, depth0, 0x800CC7F0, 0x800CC808);
        packet_offset = render_state.list->used;
        poly1 = render_packet_at(render_state.list, packet_offset, sizeof(*poly1));
        poly1->p[0].xy.xy = scr0;
        poly1->p[1].xy.xy = scr1;
        poly1->p[2].xy.x = (sint16)math_add_checked(x0, width_y, 0x800CC8C8);
        poly1->p[2].xy.y = (sint16)math_subtract_checked(y0, half_width_x, 0x800CC8DC);
        poly1->p[3].xy.x = (sint16)math_add_checked(x1, end_width_y, 0x800CC8F0);
        poly1->p[3].xy.y = (sint16)math_subtract_checked(y1, end_half_x, 0x800CC904);
        streak_emit_quad(poly1, packet_offset, outer_color, depth0, 0x800CC948, 0x800CC960);
        packet_offset = render_state.list->used;
        poly0 = render_packet_at(render_state.list, packet_offset, sizeof(*poly0));
        poly0->p[0].xy.xy = scr0;
        poly0->p[1].xy.x = (sint16)math_add_checked(x0, width_y, 0x800CCA1C);
        poly0->p[1].xy.y = (sint16)math_subtract_checked(y0, half_width_x, 0x800CCA30);
        poly0->p[2].xy.x = (sint16)math_add_checked(x0, width_x, 0x800CCA44);
        poly0->p[2].xy.y = (sint16)math_add_checked(y0, half_width_y, 0x800CCA58);
        streak_emit_triangle(poly0, packet_offset, outer_color, depth0, 0x800CCA98, 0x800CCAB0);
        packet_offset = render_state.list->used;
        poly0 = render_packet_at(render_state.list, packet_offset, sizeof(*poly0));
        poly0->p[0].xy.xy = scr0;
        poly0->p[1].xy.x = (sint16)math_subtract_checked(x0, width_y, 0x800CCB6C);
        poly0->p[1].xy.y = (sint16)math_add_checked(y0, half_width_x, 0x800CCB80);
        poly0->p[2].xy.x = (sint16)math_add_checked(x0, width_x, 0x800CCB94);
        poly0->p[2].xy.y = (sint16)math_add_checked(y0, half_width_y, 0x800CCBA8);
        streak_emit_triangle(poly0, packet_offset, outer_color, depth0, 0x800CCBE8, 0x800CCC00);
        packet_offset = render_state.list->used;
        poly0 = render_packet_at(render_state.list, packet_offset, sizeof(*poly0));
        poly0->p[0].xy.xy = scr1;
        poly0->p[1].xy.x = (sint16)math_add_checked(x1, end_width_y, 0x800CCCBC);
        poly0->p[1].xy.y = (sint16)math_subtract_checked(y1, end_half_x, 0x800CCCD0);
        poly0->p[2].xy.x = (sint16)math_subtract_checked(x1, end_width_x, 0x800CCCE4);
        poly0->p[2].xy.y = (sint16)math_subtract_checked(y1, end_half_y, 0x800CCCF8);
        streak_emit_triangle(poly0, packet_offset, outer_color, depth0, 0x800CCD38, 0x800CCD50);
        packet_offset = render_state.list->used;
        poly0 = render_packet_at(render_state.list, packet_offset, sizeof(*poly0));
        poly0->p[0].xy.xy = scr1;
        poly0->p[1].xy.x = (sint16)math_subtract_checked(x1, end_width_y, 0x800CCE0C);
        poly0->p[1].xy.y = (sint16)math_add_checked(y1, end_half_x, 0x800CCE20);
        poly0->p[2].xy.x = (sint16)math_subtract_checked(x1, end_width_x, 0x800CCE34);
        poly0->p[2].xy.y = (sint16)math_subtract_checked(y1, end_half_y, 0x800CCE48);
        streak_emit_triangle(poly0, packet_offset, outer_color, depth0, 0x800CCE88, 0x800CCEA0);
        if ((sint32)math_add_checked(gameplay_scratch, (uint32)-3, 0x800CCF50) > 0)
            goto update_streak;
        width0 = math_add_checked(width0, (uint32)-4, 0x800CCF5C);
        if ((sint32)width0 < 0)
        {
            packet_offset = render_state.list->used;
            line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
            line->rgbc.rgbc = inner_color;
            setLineF2(line);
            line->p[0].xy = scr0;
            line->p[1].xy = scr1;
            render_state.list->used = math_add_checked(packet_offset, 16, 0x800CD290);
            streak_link(line, depth0, 0x800CD2A8);
        }
        else
        {
            half_width_x = math_shift_right_signed(width_x, 2);
            width_x = math_shift_right_signed(width_y, 2);
            width_y = math_shift_right_signed(half_width_x, 1);
            half_width_y = math_shift_right_signed(width_x, 1);
            end_half_x = math_shift_right_signed(end_width_x, 2);
            end_width_x = math_shift_right_signed(end_width_y, 2);
            end_width_y = math_shift_right_signed(end_half_x, 1);
            end_half_y = math_shift_right_signed(end_width_x, 1);
            packet_offset = render_state.list->used;
            poly1 = render_packet_at(render_state.list, packet_offset, sizeof(*poly1));
            edge_coord = math_subtract_checked(x0, width_x, 0x800CCF98);
            poly1->p[2].xy.x = (sint16)math_subtract_checked(edge_coord, half_width_x, 0x800CCF9C);
            edge_coord = math_add_checked(y0, width_y, 0x800CCFB0);
            poly1->p[2].xy.y = (sint16)math_subtract_checked(edge_coord, half_width_y, 0x800CCFB4);
            edge_coord = math_subtract_checked(x1, end_width_x, 0x800CCFC8);
            poly1->p[3].xy.x = (sint16)math_add_checked(edge_coord, end_half_x, 0x800CCFCC);
            edge_coord = math_add_checked(y1, end_width_y, 0x800CCFE0);
            poly1->p[3].xy.y = (sint16)math_add_checked(edge_coord, end_half_y, 0x800CCFE4);
            poly1->p[0].xy.xy = scr0;
            poly1->p[1].xy.xy = scr1;
            streak_emit_quad(poly1, packet_offset, inner_color, depth0, 0x800CD030, 0x800CD048);
            packet_offset = render_state.list->used;
            poly1 = render_packet_at(render_state.list, packet_offset, sizeof(*poly1));
            poly1->p[0].xy.xy = scr0;
            poly1->p[1].xy.xy = scr1;
            edge_coord = math_add_checked(x0, width_x, 0x800CD108);
            poly1->p[2].xy.x = (sint16)math_subtract_checked(edge_coord, half_width_x, 0x800CD10C);
            edge_coord = math_subtract_checked(y0, width_y, 0x800CD120);
            poly1->p[2].xy.y = (sint16)math_subtract_checked(edge_coord, half_width_y, 0x800CD124);
            edge_coord = math_add_checked(x1, end_width_x, 0x800CD138);
            poly1->p[3].xy.x = (sint16)math_add_checked(edge_coord, end_half_x, 0x800CD13C);
            edge_coord = math_subtract_checked(y1, end_width_y, 0x800CD150);
            poly1->p[3].xy.y = (sint16)math_add_checked(edge_coord, end_half_y, 0x800CD154);
            streak_emit_quad(poly1, packet_offset, inner_color, depth0, 0x800CD198, 0x800CD1B0);
        }
    update_streak:
        remaining = (uint16)effect->lifetime;
        remaining = math_add_checked(remaining, (uint32)-1, 0x800CD354);
        effect->lifetime = effect->lifetime & 0xFFFF0000 | (uint16)remaining;
        if ((sint32)remaining <= 0 && effect->category != 0)
        {
            effect->category = (uint16)0;
            pending_count = effect_pool.pending_count;
            XASSERT(pending_count < EFFECT_CAPACITY);
            effect_pool.pending[pending_count] = effect;
            effect_pool.pending_count = pending_count + 1;
        }
        for (component = 0; component < 3; ++component)
        {
            vel[component] = (component == 0 ? effect->vel.vx : component == 1 ? effect->vel.vy : effect->vel.vz);
        }
        for (component = 0; component < 3; ++component)
        {
            pos[component] = (component == 0 ? effect->pos.vx : component == 1 ? effect->pos.vy : effect->pos.vz);
        }
        effect->pos.vx = math_add_checked(pos[0], vel[0], 0x800CD3C4);
        effect->pos.vy = math_add_checked(pos[1], vel[1], 0x800CD3CC);
        effect->pos.vz = math_add_checked(pos[2], vel[2], 0x800CD3D4);
        effect = effect->next_of_type;
    }
}

void camera_draw_effect_streaks(EFFECT *effect)
{
    FUNCTION_MARKER(0x800B0928, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    streak_update_and_draw(effect, camera_state.active);
}

static void camera_update_streaks(OBJECT_MOTION *camera)
{
    uint32 streak_idx, shift, x, y, z;
    uint32 vx, vy, vz;
    FUNCTION_MARKER(0x800CBD88, "GAME.OVL");
    vx = camera->vel.x >> 8;
    vy = camera->vel.y >> 8;
    vz = camera->vel.z >> 8;
    for (streak_idx = 0; streak_idx < STREAK_COUNT; ++streak_idx)
    {
        CAMERA_STREAK *point = &sky_mesh.streaks[streak_idx];
        shift = point->speed_shift & 31;
        x = point->pos.vx;
        y = point->pos.vy;
        z = point->pos.vz;
        x -= vx << shift;
        y -= vy << shift;
        z -= vz << shift;
        if ((sint32)(x - 16384) > 0)
            x -= 32768;
        else if ((sint32)(x + 16384) <= 0)
            x += 32768;
        if ((sint32)(y - 16384) > 0)
            y -= 32768;
        else if ((sint32)(y + 16384) <= 0)
            y += 32768;
        if ((sint32)(z - 16384) > 0)
            z -= 32768;
        else if ((sint32)(z + 16384) <= 0)
            z += 32768;
        point->pos.vx = (sint16)x;
        point->pos.vy = (sint16)y;
        point->pos.vz = (sint16)z;
    }
}

static void camera_hd_star_bin(uint32 bin, sint32 original, uint8 *seen)
{
    // wider views can see additional bins without advancing the simulation seed
    uint32 seed = random_streams.shared_seed;
    for (uint32 pass = 0; pass < 3; ++pass)
    {
        const SKY_STAR *point = sky_mesh.star_heads[pass][bin];
        if (!point)
            break;
        uint32 color = pass == 0 ? 0x808080 : pass == 1 ? 0x202020 : 0x404040;
        for (uint32 n = 0; point; point = point->next, ++n)
        {
            SVECTOR p = point->pos;
            if (pass == 1)
                p.vx = (sint16)-p.vx;
            if (pass == 2)
                p.vy = (sint16)-p.vy;
            seed = (sint32)seed >> 1 ^ seed << 3;
            uint8 *mask = seen + (point - sky_mesh.stars);
            if (*mask & (1u << pass))
                continue;
            *mask |= (uint8)(1u << pass);
            hd_star(&p, color >> ((seed & 127) == 0), !pass && !(n & 15));
        }
    }
    if (original)
        random_streams.shared_seed = seed;
}

static void camera_draw_star_bins(uint32 bin_count, uint32 *result)
{
    static const uint32 advance_pc[5] = {0x800CF1B0, 0x800CF268, 0x800CF2C0, 0x800CF324, 0x800CF384};
    uint8 seen[STAR_COUNT] = {0};
    static const uint32 halo_offset[4] = {0xFFFFFFFF, 1, 0x10000, 0xFFFF0000};
    const SKY_STAR *point;
    TILE_1 *tile;
    SVECTOR vertex;
    sint32 scr;
    sint64 checked;
    uint32 bin = 0, depth, color, halo_color = 0;
    uint32 *ot_entry;
    uint32 star_number, tile_count, tile_idx, packet_offset, next_offset, mirror_pass, tile_xy, base_color;
    FUNCTION_MARKER(0x800CF05C, "GAME.OVL");
    ot_entry = hd_active() ? NULL : render_state.ot_base + 4417;
    do
    {
        point = sky_mesh.star_heads[0][bin];
        if (!point)
            goto next_overlay_bin;
        vertex = point->pos;
        // preserve the original bin test for shared random consumption
        depth = gte_project_full_depth(&vertex, NULL, NULL) - 0xB00u;
        if (hd_active())
        {
            camera_hd_star_bin(bin, (sint32)depth > 0, seen);
            goto next_overlay_bin;
        }
        if ((sint32)depth <= 0)
            goto next_overlay_bin;
        star_number = 32;
        do
        {
            random_streams.shared_seed = (sint32)random_streams.shared_seed >> 1 ^ random_streams.shared_seed << 3;
            color = 0x808080u >> ((random_streams.shared_seed & 127) == 0 ? 1 : 0u);
            vertex = point->pos;
            gte_project_full_depth(&vertex, &scr, NULL);
            packet_offset = render_state.list->used;
            tile_count = (star_number & 15) == 0 ? 5 : 1;
            for (tile_idx = 0; tile_idx < tile_count; ++tile_idx)
            {
                if (tile_idx == 1)
                {
                    checked = (sint64)(sint32)star_number + (sint32)(star_number << 8);
                    if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                        xport_mips_overflow_exception(0x800CF20C);
                    checked = (sint64)(sint32)((uint32)checked) + (sint32)(star_number << 9);
                    if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                        xport_mips_overflow_exception(0x800CF214);
                    halo_color = (uint32)checked;
                }
                tile_xy = scr;
                if (tile_idx != 0)
                {
                    tile_xy += halo_offset[tile_idx - 1];
                }
                tile = render_packet_at(render_state.list, packet_offset, sizeof(*tile));
                tile->rgbc.rgbc = tile_idx == 0 ? color : halo_color;
                setTile1(tile);
                tile->rgbc.code |= 2;
                tile->p[0].xy = tile_xy;
                if (tile_idx == 0)
                {
                    checked = (sint64)(sint32)packet_offset + 12;
                    if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                        xport_mips_overflow_exception(advance_pc[tile_idx]);
                    next_offset = (uint32)checked;
                }
                render_enqueue(ot_entry, tile, LAYER_BACKGROUND);
                if (tile_idx != 0)
                {
                    checked = (sint64)(sint32)packet_offset + 12;
                    if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                        xport_mips_overflow_exception(advance_pc[tile_idx]);
                    next_offset = (uint32)checked;
                }
                packet_offset = next_offset;
            }
            render_state.list->used = packet_offset;
            checked = (sint64)(sint32)star_number + 1;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800CF390);
            star_number = (uint32)checked;
            point = point->next;
        } while (point);
        for (mirror_pass = 1; mirror_pass < 3; ++mirror_pass)
        {
            point = sky_mesh.star_heads[mirror_pass][bin];
            if (!point)
                break;
            base_color = mirror_pass == 1 ? 0x202020 : 0x404040;
            do
            {
                random_streams.shared_seed = (sint32)random_streams.shared_seed >> 1 ^ random_streams.shared_seed << 3;
                color = base_color >> ((random_streams.shared_seed & 127) == 0 ? 1 : 0u);
                vertex = point->pos;
                if (mirror_pass == 1)
                    vertex.vx = (sint16)(0u - vertex.vx);
                else
                    vertex.vy = (sint16)(0u - vertex.vy);
                gte_project_full_depth(&vertex, &scr, NULL);
                packet_offset = render_state.list->used;
                tile = render_packet_at(render_state.list, packet_offset, sizeof(*tile));
                tile->rgbc.rgbc = color;
                setTile1(tile);
                tile->rgbc.code |= 2;
                tile->p[0].xy = scr;
                render_enqueue(ot_entry, tile, LAYER_BACKGROUND);
                checked = (sint64)(sint32)render_state.list->used + 12;
                if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                    xport_mips_overflow_exception(mirror_pass == 1 ? 0x800CF4B0 : 0x800CF5D8);
                render_state.list->used = (uint32)checked;
                point = point->next;
            } while (point);
        }
    next_overlay_bin:
        checked = (sint64)(sint32)bin + 1;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800CF600);
        bin = (uint32)checked;
        checked = (sint64)(sint32)bin - (sint32)bin_count;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800CF604);
    } while (checked < 0);
    hd_clear_origin();
    *result = 0;
}

static void camera_draw_stars(void)
{
    uint32 result;
    FUNCTION_MARKER(0x8008CC7C, "GAME.OVL");
    result = 0;
    camera_draw_star_bins(STAR_BINS, &result);
}

static void camera_draw_depth_streaks(OBJECT_MOTION *camera, sint32 intensity)
{
    SVECTOR vertex;
    sint32 scr0, scr1, flags;
    sint64 checked;
    uint32 vel[3], streak_idx, packet_offset, depth, color, ot_idx;
    LINE_G2 *line;
    FUNCTION_MARKER(0x800CBEE0, "GAME.OVL");
    packet_offset = render_state.list->used;
    vel[0] = camera->vel.x;
    vel[1] = camera->vel.y;
    vel[2] = camera->vel.z;
    vel[0] = (sint32)vel[0] >> 6;
    vel[1] = (sint32)vel[1] >> 6;
    vel[2] = (sint32)vel[2] >> 6;
    for (streak_idx = 0; streak_idx < STREAK_COUNT; ++streak_idx)
    {
        vertex = sky_mesh.streaks[streak_idx].pos;
        float points[8] = {0};
        if (hd_active())
        {
            depth = (uint32)hd_project_point(&vertex, points);
            flags = 0;
            scr0 = (sint32)((uint16)(sint32)points[0] | ((uint32)(sint32)points[1] << 16));
        }
        else
            depth = gte_project_full_depth(&vertex, &scr0, &flags);
        if ((flags & 0x80460000) != 0 || (sint32)depth <= 0)
            continue;
        vertex = sky_mesh.streaks[streak_idx].pos;
        vertex.vx = (sint16)(vertex.vx + vel[0]);
        vertex.vy = (sint16)(vertex.vy + vel[1]);
        vertex.vz = (sint16)(vertex.vz + vel[2]);
        if (hd_active())
        {
            if (!hd_project_point(&vertex, points + 2))
                continue;
            scr1 = (sint32)((uint16)(sint32)points[2] | ((uint32)(sint32)points[3] << 16));
        }
        else
            gte_project_full_depth(&vertex, &scr1, NULL);
        color = (sint32)((185 - (depth >> 7) & 255) * intensity) >> 8;
        color |= color << 8;
        color |= color << 8;
        checked = (sint64)(sint32)color + 0x52000000;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800CC058);
        color = (uint32)checked;
        line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
        setlen(line, 4);
        line->p[0].rgbc.rgbc = color;
        line->p[0].xy.xy = scr0;
        line->p[1].rgbc.rgbc = 0;
        line->p[1].xy.xy = scr1;
        if ((sint32)depth < 0x4000)
        {
            ot_idx = (depth >> 6) + 64;
        }
        else
        {
            ot_idx = (depth >> 11) + 320;
        }
        render_enqueue(hd_active() ? NULL : render_bucket(ot_idx), line, LAYER_BACKGROUND);
        if (hd_active())
            hd_screen_points(LAYER_BACKGROUND, points);
        packet_offset += (uint32)sizeof(*line);
    }
    render_state.list->used = packet_offset;
}

static void camera_draw_reverse_streaks(OBJECT_MOTION *camera, sint32 intensity)
{
    SVECTOR vertex;
    sint32 scr0, scr1, flags;
    sint64 checked;
    uint32 vel[3], axis, streak_idx, packet_offset, depth, brightness, color;
    uint32 *ot;
    LINE_G2 *line;
    FUNCTION_MARKER(0x800CC168, "GAME.OVL");
    packet_offset = render_state.list->used;
    ot = hd_active() ? NULL : render_state.ot_base;
    for (axis = 0; axis < 3; ++axis)
    {
        vel[axis] = camera->vel.coords[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        if (vel[axis] == 0x80000000)
            xport_mips_overflow_exception(0x800CC1F4 + axis * 4);
        vel[axis] = 0 - vel[axis];
    }
    vel[0] = (sint32)vel[0] >> 7;
    vel[1] = (sint32)vel[1] >> 7;
    vel[2] = (sint32)vel[2] >> 7;
    for (streak_idx = 0; streak_idx < STREAK_COUNT; ++streak_idx)
    {
        vertex = sky_mesh.streaks[streak_idx].pos;
        float points[8] = {0};
        if (hd_active())
        {
            depth = (uint32)hd_project_point(&vertex, points);
            flags = 0;
            scr0 = (sint32)((uint16)(sint32)points[0] | ((uint32)(sint32)points[1] << 16));
        }
        else
            depth = gte_project_full_depth(&vertex, &scr0, &flags);
        if ((flags & 0x80460000) != 0 || (sint32)depth <= 0)
            continue;
        vertex = sky_mesh.streaks[streak_idx].pos;
        vertex.vx = (sint16)(vertex.vx + vel[0]);
        vertex.vy = (sint16)(vertex.vy + vel[1]);
        vertex.vz = (sint16)(vertex.vz + vel[2]);
        if (hd_active())
        {
            if (!hd_project_point(&vertex, points + 2))
                continue;
            scr1 = (sint32)((uint16)(sint32)points[2] | ((uint32)(sint32)points[3] << 16));
        }
        else
            gte_project_full_depth(&vertex, &scr1, NULL);
        brightness = 185 - (depth >> 7);
        if ((sint32)brightness > 255)
            brightness = 255;
        if ((sint32)brightness < 0)
            brightness = 0;
        color = (sint32)((brightness & 255) * intensity) >> 8;
        color |= color << 8;
        color |= color << 8;
        checked = (sint64)(sint32)color + 0x52000000;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800CC30C);
        color = (uint32)checked;
        line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
        setlen(line, 4);
        line->p[0].rgbc.rgbc = color;
        line->p[0].xy.xy = scr0;
        line->p[1].rgbc.rgbc = 0;
        line->p[1].xy.xy = scr1;
        render_enqueue(hd_active() ? NULL : (ot + 4000), line, LAYER_BACKGROUND);
        if (hd_active())
            hd_screen_points(LAYER_BACKGROUND, points);
        packet_offset += (uint32)sizeof(*line);
    }
    render_state.list->used = packet_offset;
}

void camera_draw_particle_layers(void)
{
    OBJECT_MOTION *camera;
    uint32 delta;
    sint32 speed, intensity;
    FUNCTION_MARKER(0x8008C6D0, "GAME.OVL");
    if (mission_state.paused == 0)
    {
        camera_update_streaks(camera_state.active);
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = camera_state.active;
    speed = vector_len_approx(camera->vel.x >> 8, camera->vel.y >> 8, camera->vel.z >> 8);
    if (speed == 0)
        speed = 1;
    if (speed < 1280)
    {
        delta = 1280u - speed;
        intensity = (uint32)(((sint32)(((sint64)(sint32)delta * 0x66666667) >> 32)) >> 1) - (uint32)((sint32)delta >> 31);
        camera_draw_depth_streaks(camera_state.active, intensity);
        camera_draw_reverse_streaks(camera_state.active, intensity);
    }
    camera_draw_stars();
}

static void starfield_insert(uint32 x, uint32 y, uint32 z, uint32 elevation, uint32 azimuth)
{
    uint32 band, column;
    SKY_STAR *star, *head, *tail;
    uint32 seed_x, seed_y, seed_z, jitter_x, jitter_y;
    FUNCTION_MARKER(0x8008C808, "GAME.OVL");
    elevation = elevation + 0x400 & 0x7FF;
    band = elevation >> 8;
    column = (azimuth & 0xFFF) >> 8;
    star = &sky_mesh.stars[sky_mesh.star_count];
    star->pos.vx = (sint16)x;
    star->pos.vy = (sint16)y;
    star->pos.vz = (sint16)z;
    star->next = NULL;
    head = sky_mesh.star_heads[0][band * 16 + column];
    if (!head)
    {
        sky_mesh.star_heads[0][band * 16 + column] = star;
        column = ((0 - azimuth) & 0xFFF) >> 8;
        sky_mesh.star_heads[1][band * 16 + column] = star;
        band = (0x800 - elevation & 0x7FF) >> 8;
        column = (azimuth & 0xFFF) >> 8;
        sky_mesh.star_heads[2][band * 16 + column] = star;
    }
    else
    {
        jitter_x = (uint16)star->pos.vx;
        jitter_y = (uint16)star->pos.vy;
        seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        jitter_x = jitter_x - 0x200 + (seed_x & 0x3FF);
        seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
        jitter_y = jitter_y - 0x200 + (seed_y & 0x3FF);
        star->pos.vy = (sint16)jitter_y;
        seed_z = (sint32)seed_y >> 1 ^ seed_y << 3;
        star->pos.vx = (sint16)jitter_x;
        z = (uint16)star->pos.vz;
        z = z - 0x200 + (seed_z & 0x3FF);
        star->pos.vz = (sint16)z;
        tail = head;
        random_streams.scene_seed = seed_x;
        random_streams.scene_seed = seed_y;
        random_streams.scene_seed = seed_z;
        while (tail->next)
        {
            tail = tail->next;
        }
        tail->next = star;
    }
    ++sky_mesh.star_count;
}

static void starfield_init_sphere(void)
{
    MATRIX matrix = {0};
    SVECTOR angles = {0}, point = {0};
    VECTOR t = {0};
    uint32 bin_count, star_idx, seed_y, seed_x, elevation_seed;
    sint32 x, y, planar_len, azimuth, elevation, flags;
    FUNCTION_MARKER(0x8008CB0C, "GAME.OVL");
    SetTransMatrix(&matrix);
    // only the primary bins are cleared between generations
    for (bin_count = STAR_BINS; bin_count > 0; --bin_count)
    {
        sky_mesh.star_heads[0][bin_count - 1] = NULL;
    }
    sky_mesh.star_count = 0;
    for (star_idx = 0; star_idx < STAR_COUNT; ++star_idx)
    {
        seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        x = (sint32)(seed_x & 0xFFF) - 0x800;
        elevation_seed = (sint32)seed_x >> 1 ^ seed_x << 3;
        seed_y = (sint32)elevation_seed >> 1 ^ elevation_seed << 3;
        y = (sint32)(seed_y & 0xFFF) - 0x800;
        random_streams.scene_seed = seed_y;
        planar_len = SquareRoot0((sint32)((uint32)x * (uint32)x + (uint32)y * (uint32)y));
        azimuth = ratan2(x, y);
        elevation = ratan2(planar_len, (sint32)(elevation_seed & 0xFFF) - 0x800);
        angles.vx = 0;
        angles.vy = (sint16)azimuth;
        angles.vz = 0;
        RotMatrixYXZ(&angles, &matrix);
        SetRotMatrix(&matrix);
        point.vx = 0;
        point.vy = (sint16)rcos(elevation);
        point.vz = (sint16)rsin(elevation);
        RotTrans(&point, &t, &flags);
        starfield_insert(t.vx, t.vy, t.vz, elevation, azimuth);
    }
}

void starfield_init(void)
{
    uint32 streak_idx, coord, speed_exponent, brightness, seed;
    FUNCTION_MARKER(0x8008C5CC, "GAME.OVL");
    starfield_init_sphere();
    for (streak_idx = 0; streak_idx < STREAK_COUNT; ++streak_idx)
    {
        coord = random_between(-0x4000, 0x4000);
        sky_mesh.streaks[streak_idx].pos.vx = (sint16)coord;
        coord = random_between(-0x4000, 0x4000);
        sky_mesh.streaks[streak_idx].pos.vy = (sint16)coord;
        coord = random_between(-0x4000, 0x4000);
        sky_mesh.streaks[streak_idx].pos.vz = (sint16)coord;
        speed_exponent = random_between(0, 2);
        seed = random_streams.scene_seed;
        sky_mesh.streaks[streak_idx].speed_shift = (uint16)speed_exponent;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        brightness = random_between(0x50, 0xFF);
        sky_mesh.streaks[streak_idx].color = 0x68000000 + (brightness << 16) + (brightness << 8) + brightness;
    }
}

static uint32 impact_step_seed(uint32 seed)
{
    return math_shift_right_signed(seed, 1) ^ seed << 3;
}

static void impact_emit_spark(const VECTOR *dir, const uint32 jitter[3], uint32 scale)
{
    const uint32 *camera_coords;
    uint32 dx, dy, dz;
    dx = (sint32)(sint16)math_shift_right_signed(jitter[0] * scale, 3);
    dy = (sint32)(sint16)math_shift_right_signed(jitter[1] * scale, 3);
    dz = (sint32)(sint16)math_shift_right_signed(jitter[2] * scale, 3);
    camera_coords = (camera_state.active)->coords;

    game_emit_radial_effect((sint32)(dir->vx + camera_coords[0] + dx), (sint32)(dir->vy + camera_coords[1] + dy), (sint32)(dir->vz + camera_coords[2] + dz), 100, 0x202020);
}

static void impact_project_ring_point(uint32 angle, uint32 radius, sint32 *dst)
{
    SVECTOR point;
    uint32 s, c;
    sint32 scr, proj, flags;
    s = rsin((sint32)angle);
    point.vy = 0;
    point.vx = (sint16)math_shift_right_signed(radius * s, 12);
    c = rcos((sint32)angle);
    point.vz = (sint16)math_shift_right_signed(radius * c, 12);
    RotTransPers(&point, &scr, &proj, &flags);
    *dst = scr;
}

void camera_draw_impact(const WORLD_VECTOR *impact_pos, uint32 effect_ticks)
{
    const uint32 *camera_coords;
    uint32 x, y, z, fade_numerator, corner_xy, seed, fade;
    uint32 spark_jitter[3], spark_idx, seg, axis, radius, inner_radius, ring_jitter, angle, brightness, color;
    uint32 next_seg, band, packet_offset, next_color;
    uint32 *ot_entry;
    const XY *ring;
    sint64 reciprocal_product;
    VECTOR dir;
    SVECTOR angles;
    FUNCTION_MARKER(0x800C8C2C, "GAME.OVL");
    camera_coords = (camera_state.active)->coords;
    x = impact_pos->x - camera_coords[0];
    y = impact_pos->y - camera_coords[1];
    z = impact_pos->z - camera_coords[2];
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) < 0x4000 && (sint32)((sint32)y < 0 ? 0 - y : y) < 0x4000 && (sint32)((sint32)z < 0 ? 0 - z : z) < 0x4000)
            break;
        x = math_shift_right_signed(x, 1);
        y = math_shift_right_signed(y, 1);
        z = math_shift_right_signed(z, 1);
    }
    dir.vx = x;
    dir.vy = y;
    dir.vz = z;
    vector_normalize(&dir, &dir);
    if ((sint32)effect_ticks < 40)
    {
        game_set_scr_tint(scr_flash.r + 40, scr_flash.g + 40, scr_flash.b + 40);
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera_coords = (camera_state.active)->coords;

    game_emit_radial_effect((sint32)(dir.vx + camera_coords[0]), (sint32)(dir.vy + camera_coords[1]), (sint32)(dir.vz + camera_coords[2]), 600, 0x808080);
    camera_coords = (camera_state.active)->coords;

    game_emit_radial_effect((sint32)(dir.vx + camera_coords[0]), (sint32)(dir.vy + camera_coords[1]), (sint32)(dir.vz + camera_coords[2]), 800, 0x403030);
    fade_numerator = (20000 - (effect_ticks << 5)) * 255;
    reciprocal_product = (sint64)(sint32)fade_numerator * 0x68DB8BAD;
    fade = ((sint32)(reciprocal_product >> 32) >> 13) - math_shift_right_signed(fade_numerator, 31);
    seed = 0x12345678;
    for (spark_idx = 0; spark_idx < 80; ++spark_idx)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            seed = impact_step_seed(seed);
            spark_jitter[axis] = (sint32)(sint16)((seed & 0x1FF) - 255);
        }
        impact_emit_spark(&dir, spark_jitter, effect_ticks);
        impact_emit_spark(&dir, spark_jitter, effect_ticks - 8);
    }
    radius = effect_ticks << 5;
    inner_radius = radius - 4000;
    dir.vx = math_shift_right_signed((uint32)dir.vx * 20000, 12);
    dir.vy = math_shift_right_signed((uint32)dir.vy * 20000, 12);
    dir.vz = math_shift_right_signed((uint32)dir.vz * 20000, 12);
    if ((sint32)inner_radius < 0)
        inner_radius = 0;
    angles.vx = 333;
    angles.vy = 333;
    angles.vz = 333;
    MATRIX ring_matrix = {0};
    RotMatrix(&angles, &ring_matrix);
    MulMatrix0(&camera_state.view, &ring_matrix, &ring_matrix);
    dir.vx = math_shift_right_signed(dir.vx, 1);
    dir.vz = math_shift_right_signed(dir.vz, 1);
    dir.vy = math_shift_right_signed(dir.vy, 1);
    ApplyMatrixLV(&camera_state.view, &dir, &dir);
    camera_state.render.t[0] = dir.vx;
    camera_state.render.t[1] = dir.vy;
    camera_state.render.t[2] = dir.vz;
    SetRotMatrix(&ring_matrix);
    SetTransMatrix(&camera_state.render);
    HD_POINT points[192];
    for (seg = 0; seg < 64; ++seg)
    {
        seed = impact_step_seed(seed);
        ring_jitter = math_shift_right_signed((seed & 255) * radius, 12);
        angle = seg << 6;
        impact_project_ring_point(angle, radius + ring_jitter, &geometry_workspace.scr[seg]);
        impact_project_ring_point(angle, inner_radius + ring_jitter, &geometry_workspace.scr[seg + 64]);
        impact_project_ring_point(angle, radius + 256 + ring_jitter, &geometry_workspace.scr[seg + 128]);
        if (hd_active())
        {
            float a = (float)seg * 0.098174770424681f;
            float x = sinf(a), z = cosf(a), j = (float)(seed & 255) * (float)radius / 4096.0f;
            float r = (float)radius + j, t = (float)inner_radius + j;
            points[seg] = hd_project_xyz(x * r, 0, z * r);
            points[seg + 64] = hd_project_xyz(x * t, 0, z * t);
            points[seg + 128] = hd_project_xyz(x * (r + 256), 0, z * (r + 256));
        }
        seed = impact_step_seed(seed);
        brightness = math_shift_right_signed(((seed & 31) + 224) * fade, 8);
        color = brightness + (brightness << 8) + (brightness << 16);
        proj_workspace.color[seg] = color;
    }
    ot_entry = hd_active() ? NULL : render_state.active->ot + 4416;
    for (seg = 0; seg < 64; ++seg)
    {
        next_seg = seg + 1 & 63;
        for (band = 0; band < 2; ++band)
        {
            packet_offset = render_state.list->used;
            POLY_G4 *poly = render_packet_at(render_state.list, packet_offset, sizeof(POLY_G4));
            color = proj_workspace.color[seg];
            render_state.list->used = packet_offset + sizeof(POLY_G4);
            poly->p[0].rgbc.rgbc = color;
            next_color = proj_workspace.color[next_seg];
            poly->p[2].rgbc.rgbc = 0;
            poly->p[3].rgbc.rgbc = 0;
            poly->p[1].rgbc.rgbc = next_color;
            setPolyG4(poly);
            corner_xy = geometry_workspace.points[seg].xy;
            poly->p[0].xy.xy = corner_xy;
            corner_xy = geometry_workspace.points[next_seg].xy;
            poly->p[1].xy.xy = corner_xy;
            ring = &geometry_workspace.points[band == 0 ? 64 : 128];
            corner_xy = ring[seg].xy;
            poly->p[2].xy.xy = corner_xy;
            corner_xy = ring[next_seg].xy;
            poly->p[3].xy.xy = corner_xy;
            setSemiTrans(poly, 1);
            render_enqueue(ot_entry, poly, LAYER_BACKGROUND);
            if (hd_active())
            {
                uint32 offset = band ? 128 : 64;
                hd_polygon(LAYER_BACKGROUND, points[seg], points[next_seg], points[seg + offset], points[next_seg + offset]);
            }
        }
    }
}
