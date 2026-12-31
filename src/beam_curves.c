#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static uint32 beam_sample_axis(const VECTOR *control_points, const VECTOR *camera_pos, uint32 axis, const uint32 weights[3])
{
    const sint32 *camera_axes[3] = {&camera_pos->vx, &camera_pos->vy, &camera_pos->vz};
    uint32 camera_coord = *camera_axes[axis];
    uint32 start_coord, control_offset0, control_offset1, end_offset;
    uint32 axis_pc = 0x800D0390 + axis * 0x54, sample_coord;
    const sint32 *control_axes[4][3] = {
        {&control_points[0].vx, &control_points[0].vy, &control_points[0].vz},
        {&control_points[1].vx, &control_points[1].vy, &control_points[1].vz},
        {&control_points[2].vx, &control_points[2].vy, &control_points[2].vz},
        {&control_points[3].vx, &control_points[3].vy, &control_points[3].vz},
    };
    start_coord = *control_axes[0][axis];
    control_offset0 = *control_axes[1][axis];
    control_offset1 = *control_axes[2][axis];
    end_offset = *control_axes[3][axis];
    control_offset0 = math_subtract_checked(control_offset0, start_coord, axis_pc);
    control_offset1 = math_subtract_checked(control_offset1, start_coord, axis_pc + 4);
    end_offset = math_subtract_checked(end_offset, start_coord, axis_pc + 8);
    control_offset0 *= weights[0];
    control_offset1 *= weights[1];
    end_offset *= weights[2];
    start_coord = math_subtract_checked(start_coord, camera_coord, axis_pc + 0x24);
    control_offset0 = (sint32)control_offset0 >> 8;
    control_offset1 = (sint32)control_offset1 >> 8;
    end_offset = (sint32)end_offset >> 8;
    sample_coord = math_add_checked(start_coord, control_offset0, axis_pc + 0x34);
    sample_coord = math_add_checked(sample_coord, control_offset1, axis_pc + 0x38);
    return math_add_checked(sample_coord, end_offset, axis_pc + 0x3C);
}

static void beam_emit_line(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color, uint32 depth, uint32 link_pc, uint32 advance_pc)
{
    LINE_G2 *line;
    uint32 packet_offset = render_state.list->used;
    uint32 *ot_entry;
    line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
    line->p[0].rgbc.rgbc = color;
    line->p[1].rgbc.rgbc = color;
    setLineG2(line);
    line->p[0].rgbc.code |= 2;
    line->p[0].xy.x = (sint16)x0;
    line->p[0].xy.y = (sint16)y0;
    line->p[1].xy.x = (sint16)x1;
    line->p[1].xy.y = (sint16)y1;
    if ((sint32)depth >= 0x4000)
    {
        if ((sint32)math_subtract_checked(depth, 0x3FFFFE, link_pc + 0x1C) > 0)
            depth = 0x3FFFFE;
        ot_entry = hd_active() ? NULL : render_bucket((depth >> 11) + 0x140);
    }
    else
    {
        if ((sint32)depth < 0)
            depth = 0;
        ot_entry = hd_active() ? NULL : render_bucket((depth >> 6) + 0x40);
    }
    render_enqueue(ot_entry, line, LAYER_EFFECT);
    packet_offset = render_state.list->used;
    render_state.list->used = math_add_checked(packet_offset, 20, advance_pc);
}

static void beam_draw_curve(const VECTOR *control_points, const VECTOR *camera_pos)
{
    uint32 weights[3], relative_coords[3], sample_idx, axis, stroke_pass, color_phase, color, depth;
    uint32 x0, y0, x1, y1;
    sint32 range_sum, scr_xy, gte_flags;
    SVECTOR sample_pos;
    for (sample_idx = 0; sample_idx < 16; ++sample_idx)
    {
        weights[0] = curve_tables.weights[sample_idx][1];
        weights[1] = curve_tables.weights[sample_idx][2];
        weights[2] = curve_tables.weights[sample_idx][3];
        for (axis = 0; axis < 3; ++axis)
        {
            relative_coords[axis] = beam_sample_axis(control_points, camera_pos, axis, weights);
        }
        range_sum = 0;
        relative_coords[0] = (sint32)relative_coords[0] >> 4;
        range_sum += (((sint32)relative_coords[0] >> 15) + 1) >> 1;
        relative_coords[1] = (sint32)relative_coords[1] >> 4;
        range_sum += (((sint32)relative_coords[1] >> 15) + 1) >> 1;
        relative_coords[2] = (sint32)relative_coords[2] >> 4;
        range_sum += (((sint32)relative_coords[2] >> 15) + 1) >> 1;
        if (range_sum != 0)
            return;
        sample_pos.vx = (sint16)relative_coords[0];
        sample_pos.vy = (sint16)relative_coords[1];
        sample_pos.vz = (sint16)relative_coords[2];
        depth = gte_project_full_depth(&sample_pos, &scr_xy, &gte_flags);
        curve_tables.status[sample_idx] = gte_flags;
        proj_workspace.depth[sample_idx] = depth << 4;
        geometry_workspace.scr[sample_idx] = scr_xy;
    }
    for (stroke_pass = 0; stroke_pass < 2; ++stroke_pass)
    {
        color_phase = game_flight.targeting.link_phase;
        for (sample_idx = 0; sample_idx < 15; ++sample_idx)
        {
            x0 = geometry_workspace.points[sample_idx].x;
            y0 = geometry_workspace.points[sample_idx].y;
            x1 = geometry_workspace.points[sample_idx + 1].x;
            y1 = geometry_workspace.points[sample_idx + 1].y;
            if (curve_tables.status[sample_idx] >> 16 != 0)
                continue;
            depth = proj_workspace.depth[sample_idx];
            depth = math_add_checked(depth, (uint32)-16, stroke_pass == 0 ? 0x800D0580 : 0x800D0704);
            if ((sint32)depth <= 0)
                continue;
            color = curve_tables.colors[stroke_pass][color_phase];
            color_phase = math_add_checked(color_phase, 1, stroke_pass == 0 ? 0x800D0598 : 0x800D071C) & 15;
            if (stroke_pass == 0)
            {
                beam_emit_line(x0, y0, x1, y1, color, depth, 0x800D05DC, 0x800D0688);
            }
            else
            {
                --x0;
                --x1;
                beam_emit_line(x0, y0, x1, y1, color, depth, 0x800D0768, 0x800D0814);
                x0 += 2;
                x1 += 2;
                beam_emit_line(x0, y0, x1, y1, color, depth, 0x800D0864, 0x800D0910);
                --x0;
                --x1;
                --y0;
                --y1;
                beam_emit_line(x0, y0, x1, y1, color, depth, 0x800D0968, 0x800D0A14);
                y0 += 2;
                y1 += 2;
                beam_emit_line(x0, y0, x1, y1, color, depth, 0x800D0A64, 0x800D0B10);
            }
        }
    }
}

void beam_draw_tractor_curve(const VECTOR *control_points, OBJECT_MOTION *camera)
{
    beam_draw_curve(control_points, &camera->pos);
}
