#include <math.h>
#include <stdlib.h>

#include "game_functions.h"
#include "hd.h"

static uint32 hud_draw_horizontal_reticle(uint32 packet_offset);

static uint32 hud_draw_lock_reticle(void);

enum
{
    RADAR_SCALE_SHIFT = 16
};

static uint32 radar_scale;
static SVECTOR hud_model_angles;

void flight_hud_reset(void)
{
    radar_scale = 256;
    hud_model_angles.vx = 0;
    hud_model_angles.vy = 0;
    hud_model_angles.vz = 0;
}

static SVECTOR hud_vertex(const sint16 coords[3])
{
    SVECTOR vertex = {coords[0], coords[1], coords[2], 0};
    return vertex;
}

static void radar_translate_geometry(SVECTOR vertices[8])
{
    uint32 x, y, z, next_x, next_y;
    x = (uint16)vertices[0].vx;
    y = (uint16)vertices[0].vy;
    next_x = (uint16)vertices[1].vx;
    vertices[0].vy = (sint16)(y + 600);
    z = (uint16)vertices[0].vz;
    vertices[0].vx = (sint16)x;
    next_y = (uint16)vertices[1].vy;
    vertices[1].vx = (sint16)next_x;
    x = (uint16)vertices[2].vx;
    vertices[0].vz = (sint16)(z + 2800);
    z = (uint16)vertices[1].vz;
    vertices[1].vy = (sint16)(next_y + 600);
    y = (uint16)vertices[2].vy;
    vertices[2].vx = (sint16)x;
    next_x = (uint16)vertices[3].vx;
    vertices[1].vz = (sint16)(z + 2800);
    z = (uint16)vertices[2].vz;
    vertices[2].vy = (sint16)(y + 600);
    next_y = (uint16)vertices[3].vy;
    vertices[3].vx = (sint16)next_x;
    vertices[2].vz = (sint16)(z + 2800);
    z = (uint16)vertices[3].vz;
    vertices[3].vy = (sint16)(next_y + 600);
    x = (uint16)vertices[4].vx;
    y = (uint16)vertices[4].vy;
    vertices[3].vz = (sint16)(z + 2800);
    vertices[4].vx = (sint16)x;
    z = (uint16)vertices[4].vz;
    next_x = (uint16)vertices[5].vx;
    vertices[4].vy = (sint16)(y + 600);
    next_y = (uint16)vertices[5].vy;
    vertices[4].vz = (sint16)(z + 2800);
    vertices[5].vx = (sint16)next_x;
    vertices[5].vy = (sint16)(next_y + 600);
    z = (uint16)vertices[5].vz;
    x = (uint16)vertices[6].vx;
    y = (uint16)vertices[6].vy;
    vertices[5].vz = (sint16)(z + 2800);
    vertices[6].vx = (sint16)x;
    z = (uint16)vertices[6].vz;
    vertices[6].vy = (sint16)(y + 600);
    next_x = (uint16)vertices[7].vx;
    vertices[6].vz = (sint16)(z + 2800);
    next_y = (uint16)vertices[7].vy;
    vertices[7].vx = (sint16)next_x;
    z = (uint16)vertices[7].vz;
    vertices[7].vy = (sint16)(next_y + 600);
    vertices[7].vz = (sint16)(z + 2800);
}

static void radar_transform_geometry(GAME_OBJECT *initial_player, MATRIX *view_matrix, SVECTOR vertices[8])
{
    GAME_OBJECT *player;
    uint32 vertex_idx;
    for (vertex_idx = 0; vertex_idx < 8; ++vertex_idx)
    {
        player = vertex_idx == 0 ? initial_player : object_pool.player;
        ApplyMatrixSV(&player->rot, &vertices[vertex_idx], &vertices[vertex_idx]);
    }
    radar_translate_geometry(vertices);
    SetRotMatrix(view_matrix);
}

static void hud_finish_line(LINE_F2 *line)
{
    setLineF2(line);
    SetSemiTrans(line, 1);
    render_enqueue(hd_active() ? NULL : render_state.active->ot, line, LAYER_TEXT);
}

static LINE_F2 *hud_advance_line(uint32 color, uint32 write_color)
{
    LINE_F2 *line;
    render_state.list->used += (uint32)sizeof(*line);
    if (!write_color)
        return NULL;
    line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
    line->rgbc.rgbc = color;
    return line;
}

static void radar_draw_line(LINE_F2 *line, const float *v0, const float *v1, sint32 x0, sint32 y0, sint32 x1, sint32 y1)
{
    float points[8] = {v0[0] + x0, v0[1] + y0, v1[0] + x1, v1[1] + y1};
    for (uint32 i = 0; i < 2; ++i)
    {
        line->p[i].x = (sint16)points[i * 2];
        line->p[i].y = (sint16)points[i * 2 + 1];
    }
    hud_finish_line(line);
    if (hd_active())
        hd_screen_points(LAYER_TEXT, points);
}

static void radar_draw_diamond(const float *scr, uint32 color)
{
    LINE_F2 *line;
    uint32 line_idx;
    static const sint16 offsets[4][4] = {
        {0, 2,  2,  0},
        {0, -2, 2,  0},
        {0, 2,  -2, 0},
        {0, -2, -2, 0},
    };
    line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
    line->rgbc.rgbc = color;
    for (line_idx = 0; line_idx < 4; ++line_idx)
    {
        if (line_idx != 0)
        {
            line = hud_advance_line(color, 1);
        }
        radar_draw_line(line, scr, scr, offsets[line_idx][0], offsets[line_idx][1], offsets[line_idx][2], offsets[line_idx][3]);
    }
    hud_advance_line(0, 0);
}

static void radar_draw_plus(const float *scr, uint32 color)
{
    LINE_F2 *line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
    line->rgbc.rgbc = color;
    radar_draw_line(line, scr, scr, 0, 1, 0, -1);
    line = hud_advance_line(color, 1);
    radar_draw_line(line, scr, scr, -1, 0, 1, 0);
    hud_advance_line(0, 0);
}

static uint32 radar_project_marker(uint32 distance, MATRIX *view_matrix, VECTOR *relative, const uint32 *position, float *scr)
{
    uint32 scale, shift, x, y, z;
    uint32 in_front;
    SVECTOR marker = {0};
    sint32 proj, flags, packed_xy;
    if (hd_active())
    {
        const uint32 *origin = object_pool.player->motion.coords;
        float px = (float)(sint32)(position[0] - origin[0]), py = (float)(sint32)(position[1] - origin[1]), pz = (float)(sint32)(position[2] - origin[2]);
        float factor = (float)radar_scale / (float)(1u << RADAR_SCALE_SHIFT);
        float length = sqrtf(px * px + py * py + pz * pz);
        if (length * factor > 500.0f)
            factor = 500.0f / length;
        return hd_radar_point(px * factor, py * factor, pz * factor, scr);
    }
    scale = radar_scale;
    x = relative->vx;
    y = relative->vy;
    z = relative->vz;
    shift = RADAR_SCALE_SHIFT & 31;
    marker.vx = (sint16)((uint32)((sint32)((x << 8) * scale) >> shift));
    marker.vy = (sint16)((uint32)((sint32)((y << 8) * scale) >> shift));
    marker.vz = (sint16)((uint32)((sint32)((z << 8) * scale) >> shift));
    if ((sint32)((uint32)((sint32)(distance * scale) >> shift)) > 500)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) > 16000)
            goto halve_marker;
        if ((sint32)((sint32)y < 0 ? 0 - y : y) > 16000)
            goto halve_marker;
        if ((sint32)((sint32)z < 0 ? 0 - z : z) <= 16000)
            goto normalize_marker;
    halve_marker:
        x = relative->vx;
        y = relative->vy;
        z = relative->vz;
        x = (sint32)x >> 1;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
        relative->vx = x;
        relative->vy = y;
        relative->vz = z;
        if ((sint32)((sint32)x < 0 ? 0 - x : x) > 16000)
            goto halve_marker;
        if ((sint32)((sint32)y < 0 ? 0 - y : y) > 16000)
            goto halve_marker;
        if ((sint32)((sint32)z < 0 ? 0 - z : z) > 16000)
            goto halve_marker;
    normalize_marker:
        vector_normalize(relative, relative);
        marker.vx = (sint16)((((uint32)relative->vx) * 125) >> 10);
        marker.vy = (sint16)((((uint32)relative->vy) * 125) >> 10);
        marker.vz = (sint16)((((uint32)relative->vz) * 125) >> 10);
    }
    ApplyMatrixSV(&object_pool.player->rot, &marker, &marker);
    z = marker.vz;
    y = (uint16)marker.vy;
    in_front = ~z >> 31;
    marker.vx = (sint16)(uint32)((uint16)marker.vx);
    marker.vy = (sint16)(y + 600);
    marker.vz = (sint16)(z + 2800);
    SetRotMatrix(view_matrix);
    RotTransPers(&marker, &packed_xy, &proj, &flags);
    scr[0] = (float)(sint16)packed_xy;
    scr[1] = (float)(sint16)(packed_xy >> 16);
    return in_front;
}

static void radar_draw(uint32 alternate_origin, MATRIX *view_matrix, MATRIX *translation_matrix)
{
    VECTOR relative;
    static const uint32 categories[3] = {3, 1, 6};
    uint32 standard, ox, dx, restore_x, oy, dy, restore_y, dz, target_scale, plane, vertex, axis;
    GAME_OBJECT *player;
    uint32 shift, extent, edge, slot;
    LINE_F2 *line;
    GAME_OBJECT *object;
    uint32 nearest_distance, category_idx, distance, in_front, color, plus_color;
    sint32 proj, radar_flags;
    static const sint16 planes[3][8][3] = {
        {{-500, 0, -500}, {0, 0, -500}, {500, 0, -500}, {-500, 0, 0}, {500, 0, 0}, {-500, 0, 500}, {0, 0, 500}, {500, 0, 500}},
        {{0, -500, -500}, {0, 0, -500}, {0, 500, -500}, {0, -500, 0}, {0, 500, 0}, {0, -500, 500}, {0, 0, 500}, {0, 500, 500}},
        {{-500, -500, 0}, {0, -500, 0}, {500, -500, 0}, {-500, 0, 0}, {500, 0, 0}, {-500, 500, 0}, {0, 500, 0}, {500, 500, 0}},
    };
    static const sint16 cube[8][3] = {
        {-1, -1, 1 },
        {1,  -1, 1 },
        {1,  1,  1 },
        {-1, 1,  1 },
        {-1, -1, -1},
        {1,  -1, -1},
        {1,  1,  -1},
        {-1, 1,  -1},
    };
    float corners[8][2], scr[2];
    SVECTOR vertices[8], center = {0};
    sint16 coords[3];
    sint32 packed_xy;
    static const uint32 edges[12][2] = {
        {0, 1},
        {1, 2},
        {2, 3},
        {3, 0},
        {4, 5},
        {5, 6},
        {6, 7},
        {7, 4},
        {4, 0},
        {5, 1},
        {6, 2},
        {7, 3},
    };
    FUNCTION_MARKER(0x800B6454, "GAME.OVL");
    if (alternate_origin != 0)
    {
        standard = video_standard;
        oy = video_view.center_y;
        video_view.geom_x = 78;
        ox = 78;
        if (standard == 0)
            oy += 5;
    }
    else
    {
        if (video_standard != 0)
        {
            ox = video_view.center_x;
            oy = video_view.center_y;
        }
        else
        {
            oy = video_view.center_y;
            ox = video_view.center_x;
            oy += 16;
        }
        video_view.geom_x = ox;
    }
    video_view.geom_y = oy;
    system_set_proj_offset((sint32)ox, (sint32)oy);
    SetTransMatrix(translation_matrix);
    if (hd_active())
        hd_radar();
    else
        for (plane = 0; plane < 3; ++plane)
        {
            player = object_pool.player;
            for (vertex = 0; vertex < 8; ++vertex)
            {
                vertices[vertex] = hud_vertex(planes[plane][vertex]);
            }
            if (plane == 0)
            {
                center.vx = 0;
                center.vy = 600;
                center.vz = 2800;
            }
            radar_transform_geometry(player, view_matrix, vertices);
            mesh_effect_draw_quad(&vertices[0], &vertices[1], &vertices[3], &center, 26, 0x600040, 1);
            mesh_effect_draw_quad(&vertices[1], &vertices[2], &center, &vertices[4], 27, 0x600040, 1);
            mesh_effect_draw_quad(&vertices[3], &center, &vertices[5], &vertices[6], 28, 0x600040, 1);
            mesh_effect_draw_quad(&center, &vertices[4], &vertices[6], &vertices[7], 29, 0x600040, 1);
        }
    for (shift = 6; shift < 12; shift += 2)
    {
        extent = (sint32)((500u << shift) * radar_scale) >> ((uint32)RADAR_SCALE_SHIFT & 31);
        if ((sint32)extent >= 500)
            continue;
        if (hd_active())
        {
            float size = (float)(500u << shift) * radar_scale / (float)(1u << RADAR_SCALE_SHIFT);
            for (vertex = 0; vertex < 8; ++vertex)
            {
                hd_radar_point(size * cube[vertex][0], size * cube[vertex][1], size * cube[vertex][2], corners[vertex]);
            }
        }
        else
        {
            player = object_pool.player;
            for (vertex = 0; vertex < 8; ++vertex)
            {
                for (axis = 0; axis < 3; ++axis)
                {
                    coords[axis] = (sint16)(cube[vertex][axis] < 0 ? 0 - extent : extent);
                }
                vertices[vertex] = hud_vertex(coords);
            }
            radar_transform_geometry(player, view_matrix, vertices);
            for (vertex = 0; vertex < 8; ++vertex)
            {
                RotTransPers(&vertices[vertex], &packed_xy, &proj, &radar_flags);
                corners[vertex][0] = (float)(sint16)packed_xy;
                corners[vertex][1] = (float)(sint16)(packed_xy >> 16);
            }
        }
        line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
        line->rgbc.rgbc = 0x2020;
        for (edge = 0; edge < 12; ++edge)
        {
            if (edge != 0)
            {
                line = hud_advance_line(0x2020, 1);
            }
            radar_draw_line(line, corners[edges[edge][0]], corners[edges[edge][1]], 0, 0, 0, 0);
        }
        hud_advance_line(0, 0);
    }
    nearest_distance = 0x7FFFFFFF;
    scene_state.radar_target = NULL;
    for (category_idx = 0; category_idx < 3; ++category_idx)
    {
        object = object_lookup(categories[category_idx]);
        while (object != NULL)
        {
            if ((object->flags & 0x8080) != 0)
                goto next_radar_object;
            player = object_pool.player;
            dx = object->motion.coords[0];
            dx = (sint32)(dx - player->motion.coords[0]) >> 8;
            relative.vx = dx;
            dy = object->motion.coords[1];
            dy = (sint32)(dy - player->motion.coords[1]) >> 8;
            relative.vy = dy;
            dz = object->motion.coords[2];
            dz = (sint32)(dz - player->motion.coords[2]) >> 8;
            relative.vz = dz;
            distance = (uint32)vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz) << 8;
            if ((sint32)distance < (sint32)nearest_distance && category_idx == 0)
            {
                nearest_distance = distance;
                scene_state.radar_target = object;
            }
            in_front = radar_project_marker(distance, view_matrix, &relative, object->motion.coords, scr);
            if (object == object_pool.player)
            {
                radar_draw_diamond(scr, 0x2020);
                radar_draw_plus(scr, 0x4040);
            }
            else
            {
                if (category_idx == 0)
                {
                    if ((object->flags & 0x20000000) == 0)
                    {
                        if ((frame_number & 3) >= 3)
                            goto next_radar_object;
                        color = (object->flags & 0x800000) != 0 ? 0x7F7F7F : 0x7F2000;
                        plus_color = color << 1;
                    }
                    else
                    {
                        color = 0x808080;
                        plus_color = 0xFF60;
                    }
                }
                else
                {
                    color = category_idx == 1 ? 0x8020 : 0x808080;
                    plus_color = 0xFF60;
                }
                radar_draw_diamond(scr, color);
                if (in_front != 0)
                    radar_draw_plus(scr, plus_color);
            }
        next_radar_object:
            object = object->category_next;
        }
    }
    for (slot = 0; slot < 2; ++slot)
    {
        const WARP_GRID *grid = &game_flight.warp[slot];
        if (grid->state == 0)
            continue;
        player = object_pool.player;
        dx = grid->pos.x;
        dx = (sint32)(dx - player->motion.coords[0]) >> 8;
        relative.vx = dx;
        dy = grid->pos.y;
        dy = (sint32)(dy - player->motion.coords[1]) >> 8;
        relative.vy = dy;
        dz = grid->pos.z;
        dz = (sint32)(dz - player->motion.coords[2]) >> 8;
        relative.vz = dz;
        distance = SquareRoot0((sint32)(dx * dx + dy * dy + dz * dz)) << 8;
        in_front = radar_project_marker(distance, view_matrix, &relative, grid->pos.coords, scr);
        radar_draw_diamond(scr, 128);
        if (in_front != 0)
            radar_draw_plus(scr, 255);
    }
    if ((sint32)nearest_distance >> 6 < 500)
        target_scale = 1024;
    else if ((sint32)nearest_distance >> 8 < 500)
        target_scale = 256;
    else if ((sint32)nearest_distance >> 10 < 500)
        target_scale = 64;
    else
        target_scale = 16;
    if ((sint32)radar_scale < (sint32)target_scale)
    {
        radar_scale += 16;
    }
    if ((sint32)target_scale < (sint32)radar_scale)
        radar_scale -= 16;
    restore_x = video_view.center_x;
    restore_y = video_view.center_y;
    video_view.geom_x = restore_x;
    video_view.geom_y = restore_y;
    system_set_proj_offset((sint32)restore_x, (sint32)restore_y);
}

static sint32 hud_project_camera_point(const VECTOR *point, XY *scr, sint32 *depth)
{
    sint32 numerator, divisor;
    uint32 point_z;
    FUNCTION_MARKER(0x800C81C0, "GAME.OVL");
    numerator = point->vx * 200u;
    divisor = point->vz;
    if (divisor == 0 || numerator == (sint32)0x80000000 && divisor == -1)
        abort();
    scr->x = (sint16)((uint32)video_view.center_x + (uint32)(numerator / divisor));
    numerator = point->vy * 200u;
    divisor = point->vz;
    if (divisor == 0 || numerator == (sint32)0x80000000 && divisor == -1)
        abort();
    scr->y = (sint16)((uint32)video_view.center_y + (uint32)(numerator / divisor));
    point_z = point->vz;
    *depth = point_z;
    return (sint32)point_z;
}

static const char *const weapon_labels[16] = {
    "LASER",
    "A.S. LASER",
    "EMP GUN",
    "PLASMA CANNON",
    "SCATTER GUN",
    "GRAPPLE GUN",
    "BEAM LASER",
    "MOTION MISSILE",
    "STUN MISSILE",
    "TRACKER MISSILE",
    "PLASMA TORPEDO",
    "A.S. TORPEDO",
    "BURST TORPEDO",
    "LIGHT MINE",
    "MOLE MISSILE",
    "A.S. MISSILE",
};

static void hud_draw_dir(uint32 x, uint32 y, uint32 angle, uint32 color)
{
    uint32 standard, offset, side_angle, side;
    standard = video_standard;
    for (side = 0; side < 2; ++side)
    {
        LINE_F2 *line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
        line->rgbc.rgbc = color;
        side_angle = side == 0 ? angle - 256 : angle + 256;
        offset = (uint32)rcos((sint32)side_angle) * 30;
        line->p[0].x = (sint16)(x + ((sint32)offset >> 12));
        offset = (uint32)rsin((sint32)side_angle) * (standard != 0 ? 36 : 30);
        line->p[0].y = (sint16)(y + ((sint32)offset >> 13));
        offset = (uint32)rcos((sint32)angle) * 40;
        line->p[1].x = (sint16)(x + ((sint32)offset >> 12));
        offset = (uint32)rsin((sint32)angle) * (standard != 0 ? 47 : 40);
        line->p[1].y = (sint16)(y + ((sint32)offset >> 13));
        hud_finish_line(line);
        render_state.list->used += (uint32)sizeof(*line);
    }
}

static void hud_draw_gauge_quad(uint32 angle, uint32 next_angle, uint32 outer_x, uint32 cur_color, uint32 prev_color)
{
    POLY_G4 *poly;
    uint32 packet_offset, outer_y, inner_y, vertex, offset, center, phase, radius;
    uint32 *ot;
    packet_offset = render_state.list->used;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    render_state.list->used = packet_offset + 36;
    poly->p[2].rgbc.rgbc = cur_color << 8;
    poly->p[0].rgbc.rgbc = 0;
    poly->p[1].rgbc.rgbc = 0;
    poly->p[3].rgbc.rgbc = prev_color << 8;
    SetPolyG4(poly);
    SetSemiTrans(poly, 1);
    float points[8] = {0};
    outer_y = video_standard != 0 ? (outer_x == 50 ? 57 : 39) : outer_x;
    inner_y = video_standard != 0 ? 46 : 40;
    for (vertex = 0; vertex < 4; ++vertex)
    {
        phase = (vertex & 1) != 0 ? next_angle : angle;
        radius = vertex < 2 ? outer_x : 40;
        if (hd_active())
        {
            float a = (float)(phase & 4095) * RAD12;
            points[2 * vertex] = video_view.center_x + cosf(a) * radius;
            points[2 * vertex + 1] = video_view.center_y + sinf(a) * 0.5f * (vertex < 2 ? outer_y : inner_y);
            poly->p[vertex].xy.x = (sint16)points[2 * vertex];
            poly->p[vertex].xy.y = (sint16)points[2 * vertex + 1];
            continue;
        }
        offset = rcos((sint32)phase) * radius;
        center = video_view.center_x;
        poly->p[vertex].xy.x = (sint16)(center + ((sint32)offset >> 12));
        radius = vertex < 2 ? outer_y : inner_y;
        offset = rsin((sint32)phase) * radius;
        center = video_view.center_y;
        poly->p[vertex].xy.y = (sint16)(center + ((sint32)offset >> 13));
    }
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(ot, poly, LAYER_TEXT);
    if (hd_active())
        hd_screen_points(LAYER_TEXT, points);
}

static void hud_update_weapon_fade(WEAPON_BANK *bank, uint32 locked_states)
{
    uint32 next_fade, hold_ticks, next_transition;
    if (bank->state == 0)
    {
        if ((sint32)bank->fade > 0)
        {
            next_fade = bank->fade - 20;
            bank->fade = next_fade;
            if ((sint32)next_fade < 0)
                bank->fade = 0;
            return;
        }
    }
    if (bank->state == 1)
    {
        if ((sint32)bank->fade < 255)
            goto increase_fade;
    }
    if (bank->state == 3)
    {
        if ((sint32)bank->fade < 255)
        {
            next_fade = bank->fade + 20;
            bank->fade = next_fade;
            if ((sint32)next_fade >= 256)
                bank->fade = 255;
            bank->hold = 64;
            return;
        }
        if (bank->fade == 255)
        {
            hold_ticks = bank->hold - 1;
            bank->hold = hold_ticks;
            if ((sint32)hold_ticks <= 0)
                bank->state = 0;
            return;
        }
    }
    if (bank->state == 2)
    {
        if ((sint32)bank->fade < 255)
            goto increase_fade;
        if ((sint32)bank->transition < 255)
        {
            next_transition = bank->transition + 20;
            bank->transition = next_transition;
            if ((sint32)next_transition < 255)
                return;
        }
        bank->state = 3;
        bank->transition = 0;
        bank->hold = 64;
        bank->disp_slot = bank->sel_slot;
        return;
    }
    if (locked_states == 0 || bank->state != 4 && bank->state != 6 && bank->state != 5)
        return;
increase_fade:
    next_fade = bank->fade + 20;
    bank->fade = next_fade;
    if ((sint32)next_fade >= 256)
        bank->fade = 255;
}

static void hud_transform_pos(MATRIX *matrix, VECTOR *pos)
{
    VECTOR t;
    ApplyMatrixLV(matrix, pos, &t);
    pos->vx = t.vx;
    pos->vy = t.vy;
    pos->vz = t.vz;
}

static void hud_scale_horizontal(MATRIX *matrix)
{
    matrix->m[0][0] = (sint16)(matrix->m[0][0] * 8 / 5);
    matrix->m[0][1] = (sint16)(matrix->m[0][1] * 8 / 5);
    matrix->m[0][2] = (sint16)(matrix->m[0][2] * 8 / 5);
}

static void hud_prepare_weapon_icon(MATRIX *view_matrix, uint32 x, uint32 reverse_spin)
{
    uint32 y, z, frame;
    MATRIX translation_matrix = {0}, icon_matrix = {0};
    SVECTOR angles = {0};
    VECTOR pos;
    pos.vx = x;
    pos.vy = 850;
    pos.vz = 1800;
    hud_transform_pos(view_matrix, &pos);
    angles.vx = 0;
    x = pos.vx;
    y = pos.vy;
    z = pos.vz;
    frame = frame_number;
    translation_matrix.t[0] = x;
    translation_matrix.t[1] = y;
    translation_matrix.t[2] = z;
    angles.vy = (sint16)((reverse_spin != 0 ? 0 - frame : frame) << 6);
    angles.vz = (sint16)(frame << 3);
    RotMatrix(&angles, &icon_matrix);
    MulMatrix0(&icon_matrix, view_matrix, &icon_matrix);
    hud_scale_horizontal(&icon_matrix);
    SetRotMatrix(&icon_matrix);
    SetTransMatrix(&translation_matrix);
}

static uint32 hud_meter_idx(uint32 level)
{
    sint32 idx = (sint32)(level * 14) >> 8;
    if (idx >= 15)
        idx = 14;
    if (idx < 0)
        idx = 0;
    return idx;
}

static VECTORF hud_view_point(const GAME_OBJECT *obj, float forward)
{
    const uint32 *p = obj->motion.coords, *c = camera_state.active->coords;
    VECTORF v = {(float)(sint32)(p[0] - c[0]) + forward * obj->rot.m[2][0], (float)(sint32)(p[1] - c[1]) + forward * obj->rot.m[2][1], (float)(sint32)(p[2] - c[2]) + forward * obj->rot.m[2][2]};
    MATRIXF view = {0};
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            view.m[i][j] = (float)camera_state.render.m[i][j] / 4096.0f;
        }
    }
    VECTORF q;
    ApplyMatrixf(&view, &v, &q);
    return q;
}

static void hud_direction_float(float x, float y, float a, uint32 color)
{
    for (uint32 side = 0; side < 2; ++side)
    {
        float b = a + (side ? 256.0f : -256.0f) * RAD12;
        float points[8] = {x + 30 * cosf(b), y + (video_standard ? 18 : 15) * sinf(b), x + 40 * cosf(a), y + (video_standard ? 23.5f : 20) * sinf(a)};
        LINE_F2 *line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
        line->rgbc.rgbc = color;
        for (uint32 i = 0; i < 2; ++i)
        {
            line->p[i].x = (sint16)points[i * 2];
            line->p[i].y = (sint16)points[i * 2 + 1];
        }
        hud_finish_line(line);
        hd_screen_points(LAYER_TEXT, points);
        render_state.list->used += sizeof(*line);
    }
}

static void hud_aim_float(void)
{
    float x = (float)video_view.center_x, y = (float)video_view.center_y;
    if ((sint32)camera_state.mode >= 4)
    {
        VECTORF q = hud_view_point(object_pool.player, 4);
        if (q.vz <= 1)
            return;
        x += q.vx * video_view.proj / q.vz;
        y += q.vy * video_view.proj / q.vz;
    }
    if (scene_state.radar_target)
    {
        VECTORF q = hud_view_point(scene_state.radar_target, 0);
        float dx = (video_view.center_x - x) * q.vz + 200 * q.vx;
        float dy = (video_view.center_y - y) * q.vz + 200 * q.vy;
        float angle = 0;
        if (q.vz <= 0 || dx * dx + dy * dy >= 1600 * q.vz * q.vz)
        {
            angle = atan2f(q.vx, q.vy);
            hud_direction_float(x, y, angle, 0xff0000);
        }
        for (uint32 i = 0; i < 16; ++i)
        {
            float a = angle + i * (256.0f * RAD12);
            float px = x + 25 * cosf(a), py = y + (video_standard ? 15.0f : 12.5f) * sinf(a);
            float points[8] = {px, py, px + 1, py, px, py + 1, px + 1, py + 1};
            TILE_1 *tile = render_packet_at(render_state.list, render_state.list->used, sizeof(*tile));
            tile->rgbc.rgbc = 0xff0000;
            tile->p[0].x = (sint16)px;
            tile->p[0].y = (sint16)py;
            SetTile1(tile);
            SetSemiTrans(tile, 1);
            render_enqueue(NULL, tile, LAYER_TEXT);
            hd_screen_points(LAYER_TEXT, points);
            render_state.list->used += sizeof(*tile);
        }
    }
    if (game_flight.targeting.sel && player_weapons.secondary.state == 5)
    {
        VECTORF q = hud_view_point(game_flight.targeting.sel, 0);
        float dx = (video_view.center_x - x) * q.vz + video_view.proj * q.vx;
        float dy = (video_view.center_y - y) * q.vz + video_view.proj * q.vy;
        hud_direction_float(x, y, atan2f(dx, dy), 255);
    }
}

static void hud_draw_aim(void)
{
    TILE_1 *tile;
    const uint32 *camera_coords;
    OBJECT_MOTION *camera;
    GAME_OBJECT *player, *target;
    uint32 sight_x, sight_y, forward, player_coord, camera_coord, axis;
    uint32 tx, ty, delta_x, delta_y, angle = 0, show_dir;
    uint32 dot, dot_angle, dot_offset, standard;
    uint32 charge_ticks, show_charge, gauge_color, prev_color, next_angle;
    uint32 *ot;
    sint32 proj, flags, target_depth, charge_fraction;
    VECTOR target_pos;
    SVECTOR sight;
    sint16 components[3];
    XY scr;
    sint32 packed_xy;
    if (hd_active())
        hud_aim_float();
    else
    {
        if ((sint32)camera_state.mode < 4)
        {
            sight_x = video_view.center_x;
            sight_y = video_view.center_y;
        }
        else
        {
            camera_state.render.t[0] = 0;
            camera_state.render.t[1] = 0;
            camera_state.render.t[2] = 0;
            SetRotMatrix(&camera_state.render);
            SetTransMatrix(&camera_state.render);
            player = object_pool.player;
            camera = camera_state.active;
            for (axis = 0; axis < 3; ++axis)
            {
                forward = (uint16)player->rot.m[2][axis];
                player_coord = player->motion.coords[axis];
                camera_coord = camera->coords[axis];
                components[axis] = (sint16)(player_coord + (forward << 2) - camera_coord);
            }
            sight = hud_vertex(components);
            RotTransPers(&sight, &packed_xy, &proj, &flags);
            scr.xy = packed_xy;
            sight_x = scr.x;
            sight_y = scr.y;
        }
        if (scene_state.radar_target != NULL)
        {
            camera_coords = (camera_state.active)->coords;
            target_pos.vx = scene_state.radar_target->motion.coords[0] - camera_coords[0];
            target_pos.vy = scene_state.radar_target->motion.coords[1] - camera_coords[1];
            target_pos.vz = scene_state.radar_target->motion.coords[2] - camera_coords[2];
            ApplyMatrixLV(&camera_state.render, &target_pos, &target_pos);
            tx = target_pos.vx;
            ty = target_pos.vy;
            show_dir = 1;
            if (target_pos.vz > 0)
            {
                hud_project_camera_point(&target_pos, &scr, &target_depth);
                delta_x = (uint16)scr.x - sight_x;
                delta_y = (uint16)scr.y - sight_y;
                delta_x = (sint32)(sint16)delta_x;
                delta_y = (sint32)(sint16)delta_y;
                if ((sint32)SquareRoot0((sint32)(delta_x * delta_x + delta_y * delta_y)) < 40)
                    show_dir = 0;
            }
            if (show_dir != 0)
            {
                angle = ratan2((sint32)tx, (sint32)ty);
                hud_draw_dir(sight_x, sight_y, angle, 0xFF0000);
            }
            for (dot = 0; dot < 16; ++dot)
            {
                standard = video_standard;
                tile = render_packet_at(render_state.list, render_state.list->used, sizeof(*tile));
                tile->rgbc.rgbc = 0xFF0000;
                dot_angle = angle + dot * 256;
                dot_offset = (uint32)rcos((sint32)dot_angle) * 25;
                tile->p[0].x = (sint16)(sight_x + ((sint32)dot_offset >> 12));
                dot_offset = (uint32)rsin((sint32)dot_angle) * (standard != 0 ? 30 : 25);
                tile->p[0].y = (sint16)(sight_y + ((sint32)dot_offset >> 13));
                SetTile1(tile);
                SetSemiTrans(tile, 1);
                ot = hd_active() ? NULL : render_state.active->ot;
                render_enqueue(ot, tile, LAYER_TEXT);
                render_state.list->used += (uint32)sizeof(*tile);
            }
        }
        target = game_flight.targeting.sel;
        if (target != NULL && player_weapons.secondary.state == 5)
        {
            angle = ratan2((sint32)(((uint32)target->scr_x) - sight_x), (sint32)(((uint32)target->scr_y) - sight_y));
            hud_draw_dir(sight_x, sight_y, angle, 255);
        }
    }
    if ((sint32)camera_state.mode < 4)
    {
        charge_ticks = player_weapons.charge_frames;
        if ((sint32)charge_ticks > 0)
        {
            charge_fraction = math_divide_checked(charge_ticks << 12, player_weapons.charge_limit);
            show_charge = 1;
            if (charge_fraction >= 4096)
            {
                charge_fraction = 4096;
                show_charge = (frame_number & 3) < 2 ? 255 : 0;
            }
            if ((sint32)show_charge > 0)
            {
                if (charge_fraction == 0)
                    charge_fraction = 1;
                gauge_color = charge_fraction >= 4096 ? 0x5050 : 0;
                if (charge_fraction > 0)
                {
                    angle = 0;
                    next_angle = 128;
                    do
                    {
                        prev_color = gauge_color;
                        gauge_color = charge_fraction >= 4096 ? 0x5050 : (uint32)math_divide_checked(angle << 7, charge_fraction);
                        hud_draw_gauge_quad(angle, next_angle, 50, gauge_color, prev_color);
                        hud_draw_gauge_quad(angle, next_angle, 35, gauge_color, prev_color);
                        next_angle += 256;
                        angle += 256;
                    } while ((sint32)angle < charge_fraction);
                }
            }
        }
    }
}

static void hud_set_model_matrix(MATRIX *matrix)
{
    sint32 row_x, row_y, row_z;
    uint32 prev_roll, standard, scaled_y, pal_scale;
    RotMatrix(&hud_model_angles, matrix);
    row_x = matrix->m[0][0] * 8;
    row_y = matrix->m[0][1] * 8;
    hud_model_angles.vx = (sint16)((uint32)((uint16)hud_model_angles.vx) + 10);
    row_z = matrix->m[0][2] * 8;
    prev_roll = (uint16)hud_model_angles.vz;
    hud_model_angles.vy = (sint16)((uint32)((uint16)hud_model_angles.vy) + 20);
    standard = video_standard;
    hud_model_angles.vz = (sint16)(prev_roll + 30);
    matrix->m[0][0] = (sint16)(row_x / 5);
    matrix->m[0][1] = (sint16)(row_y / 5);
    matrix->m[0][2] = (sint16)(row_z / 5);
    if (standard != 0)
    {
        scaled_y = matrix->m[1][0];
        pal_scale = video_pal_scale_numerator;
        scaled_y *= pal_scale;
        matrix->m[1][0] = (sint16)((sint32)scaled_y / 240);
        matrix->m[1][1] = (sint16)((sint32)((uint32)matrix->m[1][1] * pal_scale) / 240);
        matrix->m[1][2] = (sint16)((sint32)((uint32)matrix->m[1][2] * pal_scale) / 240);
    }
    matrix->t[0] = 0;
    matrix->t[1] = 0;
    matrix->t[2] = 40000;
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
}

static void hud_draw_weapon_icons(HUD_MODELS *hud, MATRIX *view_matrix, uint32 alternate_layout)
{
    uint32 primary_icon, secondary_icon, secondary_color;
    uint32 ox, oy, primary_fade, standard, label_width;
    primary_icon = player_weapons.slots[player_weapons.primary.sel_slot].type - 1;
    secondary_icon = player_weapons.slots[player_weapons.secondary.sel_slot].type - 1;
    if (player_weapons.secondary.state == 4 || player_weapons.secondary.state == 6)
        secondary_color = player_weapons.secondary.fade;
    else if (player_weapons.secondary.state == 5)
    {
        if ((frame_number & 1) != 0)
            secondary_color = player_weapons.secondary.fade;
        else
        {
            secondary_color = player_weapons.secondary.fade + (player_weapons.secondary.fade << 8);
        }
    }
    else
    {
        secondary_color = (uint32)((sint32)player_weapons.secondary.fade >> 1) << 8;
    }
    if ((alternate_layout & 255) != 0)
    {
        oy = video_standard != 0 ? (uint32)-58 : (uint32)-32;
        ox = video_view.center_x;
        video_view.geom_y = oy;
        video_view.geom_x = ox;
        system_set_proj_offset((sint32)ox, (sint32)oy);
    }
    else if (video_standard != 0)
    {
        oy = video_view.center_y;
        ox = video_view.center_x;
        oy -= 20;
        video_view.geom_x = ox;
        video_view.geom_y = oy;
        system_set_proj_offset((sint32)ox, (sint32)oy);
    }
    primary_fade = player_weapons.primary.fade;
    draw_color.r = 128;
    draw_color.g = 128;
    draw_color.b = 128;
    game_font.bank = 242;
    if ((sint32)primary_fade > 0 && player_weapons.primary.count != 0)
    {
        hud_prepare_weapon_icon(view_matrix, (uint32)-900, 1);
        primary_fade = player_weapons.primary.fade;
        XASSERT(primary_icon < 16 && hud->weapon_icons[primary_icon]);
        if (hd_active())
            hd_instrument(hud->weapon_icons[primary_icon], HD_PRIMARY, (uint32)((sint32)primary_fade >> 1) << 8);
        else
            mesh_render_wire_overlay(hud->weapon_icons[primary_icon], (uint32)((sint32)primary_fade >> 1) << 8);
        standard = video_standard;
        game_font.x = 32;
        game_font.y = alternate_layout != 0 ? 64 : 220;
        if (standard != 0)
            game_font.y = alternate_layout != 0 ? 68 : 233;
        font_draw_cur(weapon_labels[primary_icon]);
    }
    if ((sint32)player_weapons.secondary.fade > 0 && player_weapons.primary.count != 0)
    {
        hud_prepare_weapon_icon(view_matrix, 900, 0);
        XASSERT(secondary_icon < 16 && hud->weapon_icons[secondary_icon]);
        if (hd_active())
            hd_instrument(hud->weapon_icons[secondary_icon], HD_SECONDARY, secondary_color);
        else
            mesh_render_wire_overlay(hud->weapon_icons[secondary_icon], secondary_color);
        label_width = text_measure_width(weapon_labels[secondary_icon]);
        game_font.x = 480 - label_width;
        standard = video_standard;
        game_font.y = alternate_layout != 0 ? 64 : 220;
        if (standard != 0)
            game_font.y = alternate_layout != 0 ? 68 : 233;
        font_draw_cur(weapon_labels[secondary_icon]);
    }
}

static void hud_update_meters(HUD_MODELS *hud)
{
    GAME_OBJECT *player, *target;
    uint32 speed, player_health, target_health, capacity;
    uint32 primary_slot, meter_idx, heat_idx, ammo_idx;
    sint32 health_fraction, sensor_fraction;
    uint16 clut;
    player = object_pool.player;

    speed = vector_len_approx(player->motion.vel.x >> 8, player->motion.vel.y >> 8, player->motion.vel.z >> 8);
    meter_idx = hud_meter_idx((uint32)((sint32)speed >> 1));
    clut = hud->meter_clut[meter_idx];
    player = object_pool.player;
    hud->player_panel->faces[76].clut = clut;
    player_health = player->shield;
    if ((sint32)player_health > 0)
    {
        hud->player_panel->faces[63].color = 0xFFFF8080;
        player_health *= 330;
        clut = hud->weapon_clut[14];
    }
    else
    {
        player_health = player->hull;
        hud->player_panel->faces[63].color = 0xFF8080FF;
        player_health *= 330;
        clut = hud->weapon_clut[15];
    }
    meter_idx = hud_meter_idx((uint32)((sint32)player_health >> 8));
    hud->player_panel->faces[68].clut = clut;
    clut = hud->meter_clut[meter_idx];
    hud->player_panel->faces[63].clut = clut;
    target = game_flight.targeting.hud_snapshot;
    if (target != NULL)
    {
        target_health = target->shield;
        if ((sint32)target_health > 0)
        {
            capacity = script_ships[target->identifier].shield;
            hud->target_panel->faces[63].color = 0xFFFF8080;
            clut = hud->weapon_clut[14];
        }
        else
        {
            target_health = target->hull;
            capacity = script_ships[target->identifier].hull;
            hud->target_panel->faces[63].color = 0xFF8080FF;
            clut = hud->weapon_clut[15];
        }
        health_fraction = math_divide_checked(target_health << 8, capacity);
        hud->target_panel->faces[68].clut = clut;
        meter_idx = hud_meter_idx(health_fraction);
        clut = hud->meter_clut[meter_idx];
        target = game_flight.targeting.hud_snapshot;
        hud->target_panel->faces[63].clut = clut;
        sensor_fraction = math_divide_checked(target->sensor << 8, script_ships[target->identifier].sensor);
        meter_idx = hud_meter_idx(sensor_fraction);
        clut = hud->meter_clut[meter_idx];
        hud->target_panel->faces[76].clut = clut;
    }
    else
    {
        clut = hud->meter_clut[0];
        hud->target_panel->faces[63].clut = clut;
        clut = hud->meter_clut[0];
        hud->target_panel->faces[76].clut = clut;
    }
    heat_idx = 0;
    if (player_weapons.primary.count != 0)
    {
        primary_slot = player_weapons.primary.sel_slot;
        heat_idx = math_divide_checked(player_weapons.slots[primary_slot].heat * 6, player_weapons.slots[primary_slot].heat_limit);
        if ((sint32)heat_idx >= 7)
            heat_idx = 6;
    }
    XASSERT(heat_idx <= 6);
    clut = hud->weapon_clut[heat_idx];
    hud->player_panel->faces[67].clut = clut;
    ammo_idx = 0;
    if (player_weapons.secondary.count != 0)
    {
        ammo_idx = player_weapons.slots[player_weapons.secondary.sel_slot].ammunition;
        if ((sint32)ammo_idx >= 7)
            ammo_idx = 6;
    }
    XASSERT(ammo_idx <= 6);
    clut = hud->weapon_clut[ammo_idx];
    hud->target_panel->faces[67].clut = clut;
}

void hud_draw_flight(MATRIX *cockpit_matrix, const MATRIX *camera_matrix, MATRIX *view_matrix)
{
    uint32 saved_x = video_view.geom_x;
    GAME_OBJECT *target;
    uint32 saved_y, restore_x, restore_y, hud_y, hud_z, panel_y, panel_z;
    uint32 is_paused, baseline, panel_phase, alternate_layout = 0;
    HUD_MODELS *hud = &game_model_load.hud;
    VECTOR pos;
    MATRIX matrix = {0}, panel_matrix = {0};
    SVECTOR angles = {0};
    FUNCTION_MARKER(0x800B8E4C, "GAME.OVL");
    saved_y = video_view.geom_y;
    if (frame_number == 2)
    {
        sound_play_sample_pitch(15, 110);
        sound_play_sample_pitch(15, 110);
        sound_play_sample_pitch(15, 110);
        sound_play_sample_pitch(15, 110);
    }
    hud_draw_aim();
    pos.vx = 0;
    pos.vy = 300;
    pos.vz = 0;
    hud_transform_pos(view_matrix, &pos);
    hud_y = pos.vy;
    hud_z = pos.vz;
    is_paused = mission_state.paused;
    matrix.t[0] = ((uint32)pos.vx);
    matrix.t[1] = hud_y;
    matrix.t[2] = hud_z;
    if (is_paused != 0)
        goto restore_proj;
    target = game_flight.targeting.sel;
    game_flight.targeting.hud_snapshot = target;
    if ((sint32)camera_state.mode < 4 && game_flight.cockpit_enabled != 0)
        baseline = 56;
    else
    {
        alternate_layout = 1;
        game_flight.view_thrust = 0;
        baseline = 200;
    }
    message_baseline = baseline;
    game_flight.targeting.hud_frames += 1;
    SetRotMatrix(view_matrix);
    SetTransMatrix(&matrix);
    if (hd_active() && target)
        hd_target_origin(target, (sint16)target->scr_x, (sint16)target->scr_y);
    hud_draw_lock_reticle();
    hd_clear_origin();
    if ((sint32)camera_state.mode < 4)
        hud_draw_horizontal_reticle(render_state.list->used);
    radar_draw(alternate_layout, view_matrix, &matrix);
    SetRotMatrix(view_matrix);
    SetTransMatrix(&matrix);
    hud_update_weapon_fade(&player_weapons.primary, 0);
    hud_update_weapon_fade(&player_weapons.secondary, 1);
    hud_set_model_matrix(&matrix);

    hud_draw_weapon_icons(hud, view_matrix, alternate_layout);
    hud_update_meters(hud);
    pos.vx = -2500;
    pos.vy = 650;
    pos.vz = 2500;
    hud_transform_pos(view_matrix, &pos);
    panel_y = pos.vy;
    panel_z = pos.vz;
    panel_phase = frame_number << 5;
    matrix.t[0] = ((uint32)pos.vx);
    matrix.t[1] = panel_y;
    matrix.t[2] = panel_z;
    if ((sint32)panel_phase < 1024)
    {
        angles.vx = (sint16)(894 - panel_phase);
        angles.vy = (sint16)(panel_phase - 1024);
    }
    else
    {
        angles.vx = -130;
        angles.vy = 0;
    }
    angles.vz = 0;
    RotMatrix(&angles, &panel_matrix);
    MulMatrix0(&panel_matrix, view_matrix, &panel_matrix);
    SetRotMatrix(&panel_matrix);
    SetTransMatrix(&matrix);
    if (hd_active())
        hd_instrument(hud->player_panel, HD_PLAYER_PANEL, 0);
    else
        mesh_render_overlay(hud->player_panel);
    if ((sint32)panel_phase >= 1025)
        panel_phase = 1024;
    pos.vx = (uint32)((sint32)((1024 - panel_phase) * 3) >> 1) + 2500;
    pos.vy = 650;
    pos.vz = 2500;
    hud_transform_pos(view_matrix, &pos);
    panel_y = pos.vy;
    panel_z = pos.vz;
    matrix.t[0] = ((uint32)pos.vx);
    matrix.t[1] = panel_y;
    matrix.t[2] = panel_z;
    if ((sint32)panel_phase < 1024)
    {
        angles.vx = (sint16)(894 - panel_phase);
        angles.vy = (sint16)((uint32)((sint32)(0 - (panel_phase - 1024) * 10) >> 3));
    }
    else
    {
        angles.vx = -130;
        angles.vy = 0;
    }
    angles.vz = 0;
    RotMatrix(&angles, &panel_matrix);
    MulMatrix0(&panel_matrix, view_matrix, &panel_matrix);
    SetRotMatrix(&panel_matrix);
    SetTransMatrix(&matrix);
    if (hd_active())
        hd_instrument(hud->target_panel, HD_TARGET_PANEL, 0);
    else
        mesh_render_overlay(hud->target_panel);
    restore_x = video_view.center_x;
    restore_y = video_view.center_y;
    video_view.geom_x = restore_x;
    video_view.geom_y = restore_y;
    system_set_proj_offset((sint32)restore_x, (sint32)restore_y);
    if ((alternate_layout & 255) == 0)
    {
        pos.vx = 0;
        pos.vy = -1000;
        pos.vz = 13000;
        hud_transform_pos(cockpit_matrix, &pos);

        matrix.t[0] = ((uint32)pos.vx) + ((uint32)camera_matrix->t[0]);

        matrix.t[1] = ((uint32)pos.vy) + ((uint32)camera_matrix->t[1]);

        matrix.t[2] = ((uint32)pos.vz) + ((uint32)camera_matrix->t[2]);
        SetRotMatrix(cockpit_matrix);
        SetTransMatrix(&matrix);
        if (hd_active())
            hd_instrument(hud->cockpit, HD_COCKPIT, 0);
        else
            mesh_render_overlay(hud->cockpit);
    }
    restore_x = video_view.center_x;
    restore_y = video_view.center_y;
    video_view.geom_x = restore_x;
    video_view.geom_y = restore_y;
    system_set_proj_offset((sint32)restore_x, (sint32)restore_y);
restore_proj:
    video_view.geom_x = saved_x;
    video_view.geom_y = saved_y;
    system_set_proj_offset((sint32)saved_x, (sint32)saved_y);
}

void hud_draw_and_select_target(GAME_OBJECT *object)
{
    OBJECT_MOTION *camera;
    uint32 weapon_slot, x, y, z, standard;
    sint32 packed_xy, proj, flags, depth, depth_limit, scr_x, scr_y;
    SVECTOR vertex;
    FUNCTION_MARKER(0x800A5E84, "GAME.OVL");
    if ((sint32)object_draw_visible(object) > 0)
        goto clear_target;
    if (player_weapons.slots[player_weapons.secondary.disp_slot].targeting != 3)
        return;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = camera_state.active;
    x = object->motion.coords[0];
    x -= camera->coords[0];
    if ((sint32)((sint32)x < 0 ? 0u - x : x) >> 2 >= 32000)
        goto clear_target;
    y = object->motion.coords[1];
    y -= camera->coords[1];
    if ((sint32)((sint32)y < 0 ? 0u - y : y) >> 2 >= 32000)
        goto clear_target;
    z = object->motion.coords[2];
    z -= camera->coords[2];
    if ((sint32)((sint32)z < 0 ? 0u - z : z) >> 2 >= 32000)
        goto clear_target;
    vertex.vx = (sint16)((sint32)x >> 2);
    y = object->motion.coords[1];
    y -= camera->coords[1];
    vertex.vy = (sint16)((sint32)y >> 2);
    z = object->motion.coords[2];
    z -= camera->coords[2];
    vertex.vz = (sint16)((sint32)z >> 2);
    depth = RotTransPers(&vertex, &packed_xy, &proj, &flags);
    object->scr_x = (sint16)(uint16)packed_xy;
    scr_y = (sint16)((uint32)packed_xy >> 16);
    weapon_slot = player_weapons.secondary.disp_slot;
    object->scr_depth = (uint32)depth;
    object->scr_y = (sint16)(uint16)scr_y;
    depth_limit = 32000;
    if (player_weapons.slots[weapon_slot].type == 6)
    {
        standard = video_standard;
        game_font.x = 64;
        game_font.y = 64;
        if (standard != 0)
            game_font.y = 68;
        depth_limit = 4000;
    }
    if (depth < 201 || depth >= depth_limit)
        goto clear_target;
    scr_x = (sint16)(uint16)packed_xy;
    if (scr_x <= 0 || scr_x >= (sint32)video_view.width)
        goto clear_target;
    if (scr_y <= 0 || scr_y >= (sint32)video_view.height)
        goto clear_target;
    if (game_flight.targeting.sel == NULL)
        game_flight.targeting.sel = object;
    return;
clear_target:
    if (game_flight.targeting.sel == object)
        game_flight.targeting.sel = NULL;
}

static void reticle_draw_elliptic_line(LINE_F2 *line, uint32 angle0, uint32 angle1, uint32 radius_mode, uint32 outer_x, uint32 outer_y, uint32 dynamic_phase)
{
    uint32 coord, angle, trig_factor, radius, offset, center;
    float points[8] = {0};
    angle = dynamic_phase != 0 ? game_flight.targeting.reticle_angle + angle0 : angle0;
    for (coord = 0; coord < 4; ++coord)
    {
        float radians = (float)(angle & 4095) * RAD12;
        trig_factor = hd_active() ? 0 : ((coord & 1) == 0 ? rcos((sint32)angle) : rsin((sint32)angle));
        if (radius_mode == 1 || radius_mode == 2 && coord >= 2)
        {
            radius = (coord & 1) == 0 ? outer_x : outer_y;
        }
        else
        {
            radius = game_flight.targeting.lock_radius;
            if ((coord & 1) != 0)
                radius = (sint32)radius >> 1;
        }
        offset = radius * trig_factor;
        if (dynamic_phase != 0 && coord < 3)
            angle = game_flight.targeting.reticle_angle + angle0;
        else if (dynamic_phase == 0)
            angle = coord == 0 ? angle0 : angle1;
        center = (coord & 1) == 0 ? game_flight.targeting.center_x : game_flight.targeting.center_y;
        if (hd_active())
        {
            points[coord] = (float)(sint32)center + ((coord & 1) ? sinf(radians) : cosf(radians)) * (float)(sint32)radius;
            if (coord & 1)
                line->p[coord / 2].y = (sint16)points[coord];
            else
                line->p[coord / 2].x = (sint16)points[coord];
        }
        else if ((coord & 1) == 0)
            line->p[coord / 2].x = (sint16)(center + ((sint32)offset >> 12));
        else
            line->p[coord / 2].y = (sint16)(center + ((sint32)offset >> 12));
    }
    hud_finish_line(line);
    if (hd_active())
        hd_screen_points(LAYER_TEXT, points);
}

static uint32 hud_draw_lock_reticle(void)
{
    uint32 weapon_slot = player_weapons.secondary.disp_slot;
    GAME_OBJECT *target;
    uint32 state, next_angle, radius, outer_x, outer_y;
    uint32 delta, limit, step, quarter, offset, angle0, angle1;
    LINE_F2 *line;
    uint32 x, y, color, line_idx, standard;
    static const sint16 blink_lines[12][4] = {
        {-32, -12, -24, -16},
        {-32, -12, -8,  -4 },
        {-8,  -4,  -24, -16},
        {32,  -12, 24,  -16},
        {32,  -12, 8,   -4 },
        {8,   -4,  24,  -16},
        {32,  12,  24,  16 },
        {8,   4,   24,  16 },
        {32,  12,  8,   4  },
        {-32, 12,  -24, 16 },
        {-8,  4,   -24, 16 },
        {-32, 12,  -8,  4  },
    };
    static const sint16 target_lines[4][4] = {
        {-28, -4, -8, -14},
        {28,  -4, 8,  -14},
        {-28, 4,  -8, 14 },
        {28,  4,  8,  14 },
    };
    FUNCTION_MARKER(0x800B43E0, "GAME.OVL");
    if (player_weapons.slots[weapon_slot].type == 15)
        return 15;
    target = game_flight.targeting.sel;
    if (target != NULL)
    {
        state = player_weapons.secondary.state;
        if (state == 4)
            goto acquiring_lock;
        if (state == 5 || state == 6)
        {
            if (state != 5 || (frame_number & 1) == 0)
                goto target_marker;
            x = target->scr_x;
            line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
            y = target->scr_y;
            line->p[0].x = (sint16)(x - 32);
            game_flight.targeting.center_x = x;
            game_flight.targeting.center_y = y;
            line->rgbc.rgbc = 255;
            line->p[0].y = (sint16)(y - 12);
            line->p[1].x = (sint16)(x - 24);
            line->p[1].y = (sint16)(y - 16);
            hud_finish_line(line);
            for (line_idx = 1; line_idx < 12; ++line_idx)
            {
                line = hud_advance_line(255, 1);
                x = game_flight.targeting.center_x;
                y = game_flight.targeting.center_y;
                line->p[0].x = (sint16)(x + blink_lines[line_idx][0]);
                line->p[0].y = (sint16)(y + blink_lines[line_idx][1]);
                line->p[1].x = (sint16)(x + blink_lines[line_idx][2]);
                line->p[1].y = (sint16)(y + blink_lines[line_idx][3]);
                hud_finish_line(line);
            }
            hud_advance_line(0, 0);
            goto target_marker;
        }
    }
    state = player_weapons.secondary.state;
    game_flight.targeting.lock_radius = 512;
    if (state == 5)
    {
        player_weapons.secondary.state = ((uint32)(sint32)player_weapons.slots[player_weapons.secondary.sel_slot].lock_mode) == 1 ? 4 : 6;
    }
    goto target_marker;
acquiring_lock:;
    y = target->scr_y;
    radius = game_flight.targeting.lock_radius;
    game_flight.targeting.center_x = target->scr_x;
    game_flight.targeting.center_y = y;
    if ((sint32)radius >= 33)
    {
        radius -= (uint32)((sint32)radius >> 2);
        game_flight.targeting.lock_radius = radius;
        if ((sint32)radius < 33)
            game_flight.targeting.lock_radius = 32;
    }
    radius = game_flight.targeting.lock_radius;
    if (radius == 32)
    {
        delta = game_flight.targeting.center_x - video_view.center_x;
        limit = video_view.width;
        if ((sint32)delta < 0)
            delta = 0 - delta;
        if ((sint32)delta < (sint32)limit >> 4)
        {
            delta = game_flight.targeting.center_y - video_view.center_y;
            limit = video_view.height;
            if ((sint32)delta < 0)
                delta = 0 - delta;
            if ((sint32)delta < (sint32)limit >> 4)
            {
                if (game_flight.targeting.sel->scr_depth < 10000)
                {
                    if (player_weapons.secondary.state != 5)
                        sound_play_sample(17);
                    player_weapons.secondary.state = 5;
                }
            }
        }
        radius = game_flight.targeting.lock_radius;
    }
    outer_x = radius + ((sint32)radius >> 1);
    outer_y = (sint32)outer_x >> 1;
    for (step = 256; step < 1024; step += 256)
    {
        for (quarter = 0; quarter < 4; ++quarter)
        {
            angle0 = game_flight.targeting.reticle_angle + step + (quarter == 3 ? 0xC0A : quarter * 1024);
            angle1 = angle0 + 256;
            if (quarter == 0)
            {
                line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
                line->rgbc.rgbc = 255;
            }
            else
            {
                line = hud_advance_line(255, 1);
            }
            reticle_draw_elliptic_line(line, angle0, angle1, 0, outer_x, outer_y, 0);
            line = hud_advance_line(255, 1);
            reticle_draw_elliptic_line(line, angle0, angle1, 1, outer_x, outer_y, 0);
        }
        hud_advance_line(0, 0);
    }
    line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
    line->rgbc.rgbc = 255;
    for (quarter = 0; quarter < 4; ++quarter)
    {
        offset = quarter == 3 ? 0xC0A : quarter * 1024;
        if (quarter != 0)
            line = hud_advance_line(255, 1);
        reticle_draw_elliptic_line(line, offset, offset, 2, outer_x, outer_y, 1);
    }
    hud_advance_line(0, 0);
target_marker:
    target = game_flight.targeting.sel;
    if (target != NULL)
    {
        draw_color.r = 128;
        draw_color.g = 128;
        draw_color.b = 128;
        game_font.bank = 242;
        color = target->kind == 1 ? 0xFF00 : 0xFF4000;
        x = target->scr_x;
        line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
        y = target->scr_y;
        line->p[0].x = (sint16)(x - 28);
        game_flight.targeting.center_x = x;
        game_flight.targeting.center_y = y;
        line->rgbc.rgbc = color;
        line->p[0].y = (sint16)(y - 4);
        line->p[1].x = (sint16)(x - 8);
        line->p[1].y = (sint16)(y - 14);
        hud_finish_line(line);
        for (line_idx = 1; line_idx < 4; ++line_idx)
        {
            line = hud_advance_line(color, 1);
            x = game_flight.targeting.center_x;
            y = game_flight.targeting.center_y;
            line->p[0].x = (sint16)(x + target_lines[line_idx][0]);
            line->p[0].y = (sint16)(y + target_lines[line_idx][1]);
            line->p[1].x = (sint16)(x + target_lines[line_idx][2]);
            line->p[1].y = (sint16)(y + target_lines[line_idx][3]);
            hud_finish_line(line);
        }
        x = game_flight.targeting.center_x;
        render_state.list->used += (uint32)sizeof(*line);
        y = game_flight.targeting.center_y;
        game_font.x = x + 18;
        standard = video_standard;
        y += 8;
        game_font.y = y;
        if (standard != 0)
            game_font.y = y + ((sint32)y >> 4);
        target = game_flight.targeting.sel;
        font_draw_cur(mission_state.tracked[((uint32)(sint32)target->name_slot)].name);
    }
    next_angle = game_flight.targeting.reticle_angle + 64;
    game_flight.targeting.reticle_angle = next_angle;
    return next_angle;
}

static uint32 hud_draw_horizontal_reticle(uint32 packet_offset)
{
    LINE_F2 *line;
    uint32 side;
    FUNCTION_MARKER(0x800B5C74, "GAME.OVL");
    for (side = 0; side < 2; ++side)
    {
        uint32 x = video_view.center_x;
        sint32 y = video_view.center_y;
        uint32 dir = side ? 1 : 0 - 1u;
        line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
        line->rgbc.rgbc = 0x8040;
        line->p[0].x = (sint16)(x + dir * 8);
        line->p[0].y = (sint16)y;
        line->p[1].x = (sint16)(x + dir * 16);
        line->p[1].y = (sint16)y;
        setLineF2(line);
        line->rgbc.code |= 2;
        render_enqueue(hd_active() ? NULL : render_state.active->ot, line, LAYER_TEXT);
        packet_offset += (uint32)sizeof(*line);
        render_state.list->used = packet_offset;
    }
    return packet_offset;
}
