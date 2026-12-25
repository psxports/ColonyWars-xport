#include "game_functions.h"
#include <stdlib.h>

enum { RADAR_SCALE_SHIFT = 16 };

static uint32 radar_scale;
static SVECTOR hud_model_angles;

void flight_hud_reset(void)
{
    radar_scale = 256;
    hud_model_angles.vx = 0;
    hud_model_angles.vy = 0;
    hud_model_angles.vz = 0;
}

static SVECTOR game_radar_vertex(const sint16 coordinates[3])
{
    SVECTOR vertex = {coordinates[0], coordinates[1], coordinates[2], 0};
    return vertex;
}

static void game_radar_translate_geometry(SVECTOR vertices[8])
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

static void game_radar_transform_geometry(uint32 first_player, MATRIX *rotation_matrix, SVECTOR vertices[8])
{
    uint32 index, player;
    for (index = 0; index < 8; ++index) {
        player = index == 0 ? first_player : r_u32(0x80040FDC);
        ApplyMatrixSV((MATRIX *)psx_addr(player + 0x11C, 20), &vertices[index], &vertices[index]);
    }
    game_radar_translate_geometry(vertices);
    SetRotMatrix(rotation_matrix);
}

static void game_radar_finish_line(LINE_F2 *line)
{
    uint32 packet, ordering;
    setLineF2(line);
    packet = r_u32(0x80040690);
    SetSemiTrans(psx_addr(packet, 16), 1);
    ordering = r_u32(0x8004608C);
    packet = r_u32(0x80040690);
    AddPrim(psx_addr(ordering + 0x70, 4), psx_addr(packet, 16));
}

static uint32 game_radar_advance_line(uint32 color, uint32 write_color)
{
    uint32 previous = r_u32(0x80040690);
    w_u32(0x80040690, previous + 16);
    if (write_color != 0)
        w_u32(previous + 20, color);
    return previous;
}

static void game_radar_draw_line(uint32 packet, XY first, XY second, sint32 x0, sint32 y0, sint32 x1, sint32 y1)
{
    LINE_F2 *line = psx_addr(packet, sizeof(*line));
    uint32 value;
    value = (uint16)first.x;
    line->p[0].x = (sint16)(value + (uint32)x0);
    value = (uint16)first.y;
    line->p[0].y = (sint16)(value + (uint32)y0);
    value = (uint16)second.x;
    line->p[1].x = (sint16)(value + (uint32)x1);
    value = (uint16)second.y;
    line->p[1].y = (sint16)(value + (uint32)y1);
    game_radar_finish_line(line);
}

static uint32 game_radar_draw_diamond(XY screen, uint32 color)
{
    uint32 packet, previous, line;
    static const sint16 offsets[4][4] = {
        {0, 2, 2, 0}, {0, -2, 2, 0}, {0, 2, -2, 0}, {0, -2, -2, 0}
    };
    packet = r_u32(0x80040690);
    w_u32(packet + 4, color);
    for (line = 0; line < 4; ++line) {
        if (line != 0) {
            previous = game_radar_advance_line(color, 1);
            packet = previous + 16;
        }
        game_radar_draw_line(packet, screen, screen, offsets[line][0], offsets[line][1], offsets[line][2], offsets[line][3]);
    }
    return game_radar_advance_line(0, 0);
}

static void game_radar_draw_plus(XY screen, uint32 previous, uint32 color)
{
    w_u32(previous + 20, color);
    game_radar_draw_line(previous + 16, screen, screen, 0, 1, 0, -1);
    previous = game_radar_advance_line(color, 1);
    game_radar_draw_line(previous + 16, screen, screen, -1, 0, 1, 0);
    game_radar_advance_line(0, 0);
}

static uint32 game_radar_project_marker(uint32 distance, MATRIX *rotation_matrix, VECTOR *position, XY *screen)
{
    uint32 scale, shift, distance_product, x, y, z, x_product, y_product, z_product;
    uint32 scaled_distance, value, player, visible;
    SVECTOR marker = {0};
    sint32 projection, flags, packed;
    scale = radar_scale;
    distance_product = distance * scale;
    x = (uint32)position->vx;
    x_product = (x << 8) * scale;
    y = (uint32)position->vy;
    y_product = (y << 8) * scale;
    z = (uint32)position->vz;
    z_product = (z << 8) * scale;
    shift = RADAR_SCALE_SHIFT & 31;
    scaled_distance = (uint32)((sint32)distance_product >> shift);
    marker.vx = (sint16)((uint32)((sint32)x_product >> shift));
    marker.vy = (sint16)((uint32)((sint32)y_product >> shift));
    marker.vz = (sint16)((uint32)((sint32)z_product >> shift));
    if ((sint32)scaled_distance > 500) {
        value = (sint32)x < 0 ? 0u - x : x;
        if ((sint32)value > 16000)
            goto halve_marker;
        value = (sint32)y < 0 ? 0u - y : y;
        if ((sint32)value > 16000)
            goto halve_marker;
        value = (sint32)z < 0 ? 0u - z : z;
        if ((sint32)value <= 16000)
            goto normalize_marker;
halve_marker:
        x = (uint32)position->vx;
        y = (uint32)position->vy;
        z = (uint32)position->vz;
        x = (uint32)((sint32)x >> 1);
        y = (uint32)((sint32)y >> 1);
        z = (uint32)((sint32)z >> 1);
        position->vx = (sint32)x;
        value = (sint32)x < 0 ? 0u - x : x;
        position->vy = (sint32)y;
        position->vz = (sint32)z;
        if ((sint32)value > 16000)
            goto halve_marker;
        value = (sint32)y < 0 ? 0u - y : y;
        if ((sint32)value > 16000)
            goto halve_marker;
        value = (sint32)z < 0 ? 0u - z : z;
        if ((sint32)value > 16000)
            goto halve_marker;
normalize_marker:
        vector_normalize(position, position);
        x = (uint32)position->vx;
        x_product = x * 125;
        y = (uint32)position->vy;
        marker.vx = (sint16)(x_product >> 10);
        y_product = y * 125;
        z = (uint32)position->vz;
        marker.vy = (sint16)(y_product >> 10);
        marker.vz = (sint16)((z * 125) >> 10);
    }
    player = r_u32(0x80040FDC);
    ApplyMatrixSV((MATRIX *)psx_addr(player + 0x11C, 20), &marker, &marker);
    z = (uint32)(sint32)marker.vz;
    x = (uint16)marker.vx;
    y = (uint16)marker.vy;
    visible = (~z) >> 31;
    marker.vx = (sint16)x;
    marker.vy = (sint16)(y + 600);
    marker.vz = (sint16)(z + 2800);
    SetRotMatrix(rotation_matrix);
    RotTransPers(&marker, &packed, &projection, &flags);
    screen->xy = (uint32)packed;
    return visible;
}

void game_draw_radar(uint32 alternate_origin, MATRIX *rotation_matrix, MATRIX *transform)
{
    VECTOR position;
    static const uint32 identifiers[3] = {3, 1, 6};
    uint32 timing, x, y, z, value, second, plane, vertex, axis;
    uint32 player, shift, scale, extent, negative, index, packet, previous;
    uint32 nearest, group, object, distance, visible, flags, color, plus_color, block;
    sint32 projection, projected_flags;
    static const sint16 planes[3][8][3] = {
        {{-500,0,-500},{0,0,-500},{500,0,-500},{-500,0,0},{500,0,0},{-500,0,500},{0,0,500},{500,0,500}},
        {{0,-500,-500},{0,0,-500},{0,500,-500},{0,-500,0},{0,500,0},{0,-500,500},{0,0,500},{0,500,500}},
        {{-500,-500,0},{0,-500,0},{500,-500,0},{-500,0,0},{500,0,0},{-500,500,0},{0,500,0},{500,500,0}}
    };
    static const sint16 cube[8][3] = {
        {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1},
        {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1}
    };
    XY screens[8], screen;
    SVECTOR vertices[8], center = {0};
    sint16 coordinates[3];
    sint32 packed;
    static const uint32 edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{4,0},{5,1},{6,2},{7,3}
    };
    FUNCTION_MARKER(0x800B6454, "GAME.OVL");
    if (alternate_origin != 0) {
        timing = video_standard;
        y = (uint32)video_view.center_y;
        video_view.geom_x = (sint32)(78);
        x = 78;
        if (timing == 0)
            y += 5;
    } else {
        timing = video_standard;
        if (timing != 0) {
            x = (uint32)video_view.center_x;
            y = (uint32)video_view.center_y;
        } else {
            y = (uint32)video_view.center_y;
            x = (uint32)video_view.center_x;
            y += 16;
        }
        video_view.geom_x = (sint32)(x);
    }
    video_view.geom_y = (sint32)(y);
    system_set_projection_offset((sint32)x, (sint32)y);
    SetTransMatrix(transform);
    for (plane = 0; plane < 3; ++plane) {
        player = r_u32(0x80040FDC);
        for (vertex = 0; vertex < 8; ++vertex) {
            vertices[vertex] = game_radar_vertex(planes[plane][vertex]);
        }
        if (plane == 0) {
            center.vx = 0;
            center.vy = 600;
            center.vz = 2800;
        }
        game_radar_transform_geometry(player, rotation_matrix, vertices);
        game_draw_mesh_effect_quad(&vertices[0], &vertices[1], &vertices[3], &center, 26, 0x600040, 1);
        game_draw_mesh_effect_quad(&vertices[1], &vertices[2], &center, &vertices[4], 27, 0x600040, 1);
        game_draw_mesh_effect_quad(&vertices[3], &center, &vertices[5], &vertices[6], 28, 0x600040, 1);
        game_draw_mesh_effect_quad(&center, &vertices[4], &vertices[6], &vertices[7], 29, 0x600040, 1);
    }
    for (shift = 6; shift < 12; shift += 2) {
        scale = radar_scale;
        value = (500u << shift) * scale;
        second = RADAR_SCALE_SHIFT;
        extent = (uint32)((sint32)value >> (second & 31));
        negative = 0u - extent;
        if ((sint32)extent >= 500)
            continue;
        player = r_u32(0x80040FDC);
        for (vertex = 0; vertex < 8; ++vertex) {
            for (axis = 0; axis < 3; ++axis)
            {
                coordinates[axis] = (sint16)(cube[vertex][axis] < 0 ? negative : extent);
            }
            vertices[vertex] = game_radar_vertex(coordinates);
        }
        game_radar_transform_geometry(player, rotation_matrix, vertices);
        for (vertex = 0; vertex < 8; ++vertex)
        {
            RotTransPers(&vertices[vertex], &packed, &projection, &projected_flags);
            screens[vertex].xy = (uint32)packed;
        }
        packet = r_u32(0x80040690);
        w_u32(packet + 4, 0x2020);
        for (index = 0; index < 12; ++index) {
            if (index != 0) {
                previous = game_radar_advance_line(0x2020, 1);
                packet = previous + 16;
            }
            game_radar_draw_line(packet, screens[edges[index][0]], screens[edges[index][1]], 0, 0, 0, 0);
        }
        game_radar_advance_line(0, 0);
    }
    nearest = 0x7FFFFFFF;
    w_u32(0x800F3DE8, 0);
    for (group = 0; group < 3; ++group) {
        object = object_lookup(identifiers[group]);
        while (object != 0) {
            flags = r_u32(object + 0x114);
            if ((flags & 0x8080) != 0)
                goto next_radar_object;
            player = r_u32(0x80040FDC);
            x = r_u32(object + 8);
            value = r_u32(player + 8);
            x = (uint32)((sint32)(x - value) >> 8);
            position.vx = (sint32)x;
            y = r_u32(object + 12);
            value = r_u32(player + 12);
            y = (uint32)((sint32)(y - value) >> 8);
            position.vy = (sint32)y;
            z = r_u32(object + 16);
            value = r_u32(player + 16);
            z = (uint32)((sint32)(z - value) >> 8);
            position.vz = (sint32)z;
            distance = (uint32)vector_length_approx((sint32)x, (sint32)y, (sint32)z) << 8;
            if ((sint32)distance < (sint32)nearest && group == 0) {
                nearest = distance;
                w_u32(0x800F3DE8, object);
            }
            visible = game_radar_project_marker(distance, rotation_matrix, &position, &screen);
            player = r_u32(0x80040FDC);
            if (object == player) {
                previous = game_radar_draw_diamond(screen, 0x2020);
                game_radar_draw_plus(screen, previous, 0x4040);
            } else {
                if (group == 0) {
                    flags = r_u32(object + 0x114);
                    if ((flags & 0x20000000) == 0) {
                        value = frame_number;
                        if ((value & 3) >= 3)
                            goto next_radar_object;
                        color = (flags & 0x800000) != 0 ? 0x7F7F7F : 0x7F2000;
                        plus_color = color << 1;
                    } else {
                        color = 0x808080;
                        plus_color = 0xFF60;
                    }
                } else {
                    color = group == 1 ? 0x8020 : 0x808080;
                    plus_color = 0xFF60;
                }
                previous = game_radar_draw_diamond(screen, color);
                if (visible != 0)
                    game_radar_draw_plus(screen, previous, plus_color);
            }
next_radar_object:
            object = r_u32(object + 0x1DC);
        }
    }
    for (index = 0; index < 2; ++index) {
        block = 0x8010ACD0 + index * 0x5C48;
        if (r_u32(block) == 0)
            continue;
        player = r_u32(0x80040FDC);
        x = r_u32(block + 0x38);
        value = r_u32(player + 8);
        x = (uint32)((sint32)(x - value) >> 8);
        position.vx = (sint32)x;
        y = r_u32(block + 0x3C);
        value = r_u32(player + 12);
        y = (uint32)((sint32)(y - value) >> 8);
        position.vy = (sint32)y;
        value = r_u32(player + 16);
        z = r_u32(block + 0x40);
        z = (uint32)((sint32)(z - value) >> 8);
        position.vz = (sint32)z;
        distance = SquareRoot0((sint32)(x * x + y * y + z * z)) << 8;
        visible = game_radar_project_marker(distance, rotation_matrix, &position, &screen);
        previous = game_radar_draw_diamond(screen, 128);
        if (visible != 0)
            game_radar_draw_plus(screen, previous, 255);
    }
    if (((sint32)nearest >> 6) < 500)
        value = 1024;
    else if (((sint32)nearest >> 8) < 500)
        value = 256;
    else if (((sint32)nearest >> 10) < 500)
        value = 64;
    else
        value = 16;
    second = radar_scale;
    if ((sint32)second < (sint32)value) {
        radar_scale = second + 16;
        second = radar_scale;
    }
    if ((sint32)value < (sint32)second)
        radar_scale = second - 16;
    x = (uint32)video_view.center_x;
    y = (uint32)video_view.center_y;
    video_view.geom_x = (sint32)(x);
    video_view.geom_y = (sint32)(y);
    system_set_projection_offset((sint32)x, (sint32)y);
}

sint32 game_project_camera_point_native(const VECTOR *point, XY *screen, sint32 *depth)
{
    sint32 numerator, divisor, quotient;
    uint32 value;
    FUNCTION_MARKER(0x800C81C0, "GAME.OVL");
    numerator = (sint32)((uint32)point->vx * 200u);
    divisor = point->vz;
    if (divisor == 0 || (numerator == (sint32)0x80000000u && divisor == -1))
        abort();
    quotient = numerator / divisor;
    value = (uint32)video_view.center_x + (uint32)quotient;
    screen->x = (sint16)value;
    numerator = (sint32)((uint32)point->vy * 200u);
    divisor = point->vz;
    if (divisor == 0 || (numerator == (sint32)0x80000000u && divisor == -1))
        abort();
    quotient = numerator / divisor;
    value = (uint32)video_view.center_y + (uint32)quotient;
    screen->y = (sint16)value;
    value = (uint32)point->vz;
    *depth = (sint32)value;
    return (sint32)value;
}

static const char *game_hud_text(uint32 address)
{
    uint32 length = 0;
    while (r_u8(address + length) != 0)
    {
        ++length;
    }
    return (const char *)psx_addr(address, (size_t)length + 1);
}

static void game_hud_finish_line(uint32 packet)
{
    uint32 ordering;
    setLineF2((LINE_F2 *)psx_addr(packet, 16));
    packet = r_u32(0x80040690);
    SetSemiTrans(psx_addr(packet, 16), 1);
    ordering = r_u32(0x8004608C);
    packet = r_u32(0x80040690);
    AddPrim(psx_addr(ordering + 0x70, 4), psx_addr(packet, 4));
}

static void game_hud_draw_direction(uint32 x, uint32 y, uint32 angle, uint32 color)
{
    uint32 mode, packet, value, outer, side;
    mode = video_standard;
    packet = r_u32(0x80040690);
    w_u32(packet + 4, color);
    for (side = 0; side < 2; ++side) {
        outer = side == 0 ? angle - 256 : angle + 256;
        value = (uint32)rcos((sint32)outer) * 30;
        packet = r_u32(0x80040690);
        w_u16(packet + 8, x + (uint32)((sint32)value >> 12));
        value = (uint32)rsin((sint32)outer) * (mode != 0 ? 36 : 30);
        packet = r_u32(0x80040690);
        w_u16(packet + 10, y + (uint32)((sint32)value >> 13));
        value = (uint32)rcos((sint32)angle) * 40;
        packet = r_u32(0x80040690);
        w_u16(packet + 12, x + (uint32)((sint32)value >> 12));
        value = (uint32)rsin((sint32)angle) * (mode != 0 ? 47 : 40);
        packet = r_u32(0x80040690);
        w_u16(packet + 14, y + (uint32)((sint32)value >> 13));
        game_hud_finish_line(packet);
        packet = r_u32(0x80040690);
        w_u32(0x80040690, packet + 16);
        if (side == 0)
            w_u32(packet + 20, color);
    }
}

static void game_hud_draw_gauge_quad(uint32 angle, uint32 next, uint32 outer, uint32 current_color, uint32 previous_color)
{
    uint32 packet, mode, outer_y, inner_y, vertex, value, center, ordering, phase, radius;
    packet = r_u32(0x80040690);
    w_u32(0x80040690, packet + 36);
    w_u32(packet + 20, current_color << 8);
    w_u32(packet + 4, 0);
    w_u32(packet + 12, 0);
    w_u32(packet + 28, previous_color << 8);
    SetPolyG4((POLY_G4 *)psx_addr(packet, 36));
    SetSemiTrans(psx_addr(packet, 36), 1);
    mode = video_standard;
    outer_y = mode != 0 ? (outer == 50 ? 57 : 39) : outer;
    inner_y = mode != 0 ? 46 : 40;
    for (vertex = 0; vertex < 4; ++vertex) {
        phase = (vertex & 1) != 0 ? next : angle;
        radius = vertex < 2 ? outer : 40;
        value = (uint32)rcos((sint32)phase) * radius;
        center = (uint32)video_view.center_x;
        w_u16(packet + 8 + vertex * 8, center + (uint32)((sint32)value >> 12));
        radius = vertex < 2 ? outer_y : inner_y;
        value = (uint32)rsin((sint32)phase) * radius;
        center = (uint32)video_view.center_y;
        w_u16(packet + 10 + vertex * 8, center + (uint32)((sint32)value >> 13));
    }
    ordering = r_u32(0x8004608C);
    AddPrim(psx_addr(ordering + 0x70, 4), psx_addr(packet, 4));
}

static void game_hud_update_weapon_fade(uint32 bank, uint32 selected_slot, uint32 locked_states)
{
    uint32 state, value, next, slot;
    state = r_u32(bank);
    if (state == 0) {
        value = r_u32(bank + 8);
        if ((sint32)value > 0) {
            next = value - 20;
            w_u32(bank + 8, next);
            if ((sint32)next < 0)
                w_u32(bank + 8, 0);
            return;
        }
    }
    state = r_u32(bank);
    if (state == 1) {
        value = r_u32(bank + 8);
        if ((sint32)value < 255)
            goto increase_fade;
        state = r_u32(bank);
    }
    if (state == 3) {
        value = r_u32(bank + 8);
        if ((sint32)value < 255) {
            next = value + 20;
            w_u32(bank + 8, next);
            if ((sint32)next >= 256)
                w_u32(bank + 8, 255);
            w_u32(bank + 4, 64);
            return;
        }
        if (value == 255) {
            next = r_u32(bank + 4) - 1;
            w_u32(bank + 4, next);
            if ((sint32)next <= 0)
                w_u32(bank, 0);
            return;
        }
    }
    state = r_u32(bank);
    if (state == 2) {
        value = r_u32(bank + 8);
        if ((sint32)value < 255)
            goto increase_fade;
        value = r_u32(bank + 12);
        if ((sint32)value < 255) {
            next = value + 20;
            w_u32(bank + 12, next);
            if ((sint32)next < 255)
                return;
        }
        slot = r_u32(selected_slot);
        w_u32(bank, 3);
        w_u32(bank + 12, 0);
        w_u32(bank + 4, 64);
        w_u32(bank + 16, slot);
        return;
    }
    if (locked_states == 0 || (state != 4 && state != 6 && state != 5))
        return;
    value = r_u32(bank + 8);
increase_fade:
    next = value + 20;
    w_u32(bank + 8, next);
    if ((sint32)next >= 256)
        w_u32(bank + 8, 255);
}

static void game_hud_transform_scratch(MATRIX *matrix, VECTOR *position)
{
    VECTOR result;
    ApplyMatrixLV(matrix, position, &result);
    position->vx = result.vx;
    position->vy = result.vy;
    position->vz = result.vz;
}

static void game_hud_scale_first_row(MATRIX *matrix)
{
    sint32 x, y, z;
    x = matrix->m[0][0] * 8;
    y = matrix->m[0][1] * 8;
    z = matrix->m[0][2] * 8;
    matrix->m[0][0] = (sint16)(x / 5);
    matrix->m[0][1] = (sint16)(y / 5);
    matrix->m[0][2] = (sint16)(z / 5);
}

static void game_hud_prepare_weapon_icon(MATRIX *rotation, uint32 x, uint32 negative)
{
    uint32 y, z, clock, angle;
    MATRIX transform = {0}, icon = {0};
    SVECTOR angles = {0};
    VECTOR position;
    position.vx = (sint32)x;
    position.vy = 850;
    position.vz = 1800;
    game_hud_transform_scratch(rotation, &position);
    angles.vx = 0;
    x = (uint32)position.vx;
    y = (uint32)position.vy;
    z = (uint32)position.vz;
    clock = frame_number;
    transform.t[0] = (sint32)x;
    angle = negative != 0 ? 0u - clock : clock;
    transform.t[1] = (sint32)y;
    transform.t[2] = (sint32)z;
    angles.vy = (sint16)(angle << 6);
    angles.vz = (sint16)(clock << 3);
    RotMatrix(&angles, &icon);
    MulMatrix0(&icon, rotation, &icon);
    game_hud_scale_first_row(&icon);
    SetRotMatrix(&icon);
    SetTransMatrix(&transform);
}

static uint32 game_hud_meter_index(uint32 value)
{
    sint32 index = (sint32)(value * 14) >> 8;
    if (index >= 15)
        index = 14;
    if (index < 0)
        index = 0;
    return (uint32)index;
}

void game_draw_flight_hud(MATRIX *cockpit_rotation, const MATRIX *cockpit_transform, MATRIX *view_rotation)
{
    uint32 saved_x = (uint32)video_view.geom_x;
    uint32 saved_y, x, y, z, a, b, c, player, camera, target, angle = 0, indicator;
    uint32 packet, ordering, value, index, color, previous, next, alternate = 0;
    uint32 mode, model_left, model_right, weapon_color, binding, data, tex, capacity;
    uint32 phase, text;
    sint32 projection, flags, fraction, row_x, row_y, row_z;
    VECTOR point, position;
    SVECTOR sight;
    sint16 components[3];
    XY screen;
    sint32 packed;
    MATRIX transform = {0}, icon = {0};
    SVECTOR angles = {0};
    FUNCTION_MARKER(0x800B8E4C, "GAME.OVL");
    saved_y = (uint32)video_view.geom_y;
    system_read_counter_one();
    if (frame_number == 2) {
        sound_play_sample_pitch(15, 110);
        sound_play_sample_pitch(15, 110);
        sound_play_sample_pitch(15, 110);
        sound_play_sample_pitch(15, 110);
    }
    if ((sint32)camera_state.mode < 4) {
        x = (uint32)video_view.center_x;
        y = (uint32)video_view.center_y;
    } else {
        camera_state.render.t[0] = 0;
        camera_state.render.t[1] = 0;
        camera_state.render.t[2] = 0;
        SetRotMatrix(&camera_state.render);
        SetTransMatrix(&camera_state.render);
        player = r_u32(0x80040FDC);
        camera = r_u32(0x80040C94);
        for (index = 0; index < 3; ++index) {
            a = r_u16(player + 0x128 + index * 2);
            b = r_u32(player + 8 + index * 4);
            c = r_u32(camera + 8 + index * 4);
            components[index] = (sint16)(b + (a << 2) - c);
        }
        sight = game_radar_vertex(components);
        RotTransPers(&sight, &packed, &projection, &flags);
        screen.xy = (uint32)packed;
        x = (uint32)screen.x;
        y = (uint32)screen.y;
    }
    target = r_u32(0x800F3DE8);
    if (target != 0) {
        camera = r_u32(0x80040C94);
        a = r_u32(target + 8); b = r_u32(camera + 8); point.vx = (sint32)(a - b);
        a = r_u32(target + 12); b = r_u32(camera + 12); point.vy = (sint32)(a - b);
        a = r_u32(target + 16); b = r_u32(camera + 16); point.vz = (sint32)(a - b);
        ApplyMatrixLV(&camera_state.render, &point, &point);
        a = (uint32)point.vx;
        b = (uint32)point.vy;
        indicator = 1;
        if (point.vz > 0) {
            game_project_camera_point_native(&point, &screen, &projection);
            c = (uint16)screen.x - x;
            value = (uint16)screen.y - y;
            c = (uint32)(sint32)(sint16)c;
            value = (uint32)(sint32)(sint16)value;
            projection = SquareRoot0((sint32)(c * c + value * value));
            if (projection < 40)
                indicator = 0;
        }
        if (indicator != 0) {
            angle = (uint32)ratan2((sint32)a, (sint32)b);
            game_hud_draw_direction(x, y, angle, 0xFF0000);
        }
        for (index = 0; index < 16; ++index) {
            mode = video_standard;
            packet = r_u32(0x80040690);
            w_u32(packet + 4, 0xFF0000);
            phase = angle + index * 256;
            value = (uint32)rcos((sint32)phase) * 25;
            packet = r_u32(0x80040690);
            w_u16(packet + 8, x + (uint32)((sint32)value >> 12));
            value = (uint32)rsin((sint32)phase) * (mode != 0 ? 30 : 25);
            packet = r_u32(0x80040690);
            w_u16(packet + 10, y + (uint32)((sint32)value >> 13));
            SetTile1((TILE_1 *)psx_addr(packet, 12));
            packet = r_u32(0x80040690);
            SetSemiTrans(psx_addr(packet, 12), 1);
            ordering = r_u32(0x8004608C);
            packet = r_u32(0x80040690);
            AddPrim(psx_addr(ordering + 0x70, 4), psx_addr(packet, 4));
            packet = r_u32(0x80040690);
            w_u32(0x80040690, packet + 12);
        }
    }
    target = r_u32(0x800EF4E0);
    if (target != 0 && r_u32(0x800EF4BC) == 5) {
        a = (uint32)r_s16(target + 0x108);
        b = (uint32)r_s16(target + 0x10A);
        angle = (uint32)ratan2((sint32)(a - x), (sint32)(b - y));
        game_hud_draw_direction(x, y, angle, 255);
    }
    if ((sint32)camera_state.mode < 4) {
        value = r_u32(0x800EC8A0);
        if ((sint32)value > 0) {
            a = r_u32(0x800EC89C);
            fraction = checked_signed_quotient(value << 12, a);
            value = 1;
            if (fraction >= 4096) {
                fraction = 4096;
                value = (frame_number & 3) < 2 ? 255 : 0;
            }
            if ((sint32)value > 0) {
                if (fraction == 0)
                    fraction = 1;
                color = fraction >= 4096 ? 0x5050 : 0;
                if (fraction > 0) {
                    angle = 0;
                    next = 128;
                    do {
                        previous = color;
                        color = fraction >= 4096 ? 0x5050 : (uint32)checked_signed_quotient(angle << 7, (uint32)fraction);
                        game_hud_draw_gauge_quad(angle, next, 50, color, previous);
                        game_hud_draw_gauge_quad(angle, next, 35, color, previous);
                        next += 256;
                        angle += 256;
                    } while ((sint32)angle < fraction);
                }
            }
        }
    }
    position.vx = 0;
    position.vy = 300;
    position.vz = 0;
    game_hud_transform_scratch(view_rotation, &position);
    x = (uint32)position.vx; y = (uint32)position.vy; z = (uint32)position.vz;
    value = r_u32(0x8001020C);
    transform.t[0] = (sint32)x;
    transform.t[1] = (sint32)y;
    transform.t[2] = (sint32)z;
    if (value != 0)
        goto restore_projection;
    system_read_counter_one();
    target = r_u32(0x800EF4E0);
    w_u32(0x800EF4E8, target);
    if ((sint32)camera_state.mode < 4 && r_u32(0x800ECE70) != 0)
        value = 56;
    else {
        alternate = 1;
        game_flight.view_thrust = (sint32)(0);
        value = 200;
    }
    w_u32(0x80031120, value);
    value = r_u32(0x800EF4A4);
    w_u32(0x800EF4A4, value + 1);
    SetRotMatrix(view_rotation);
    SetTransMatrix(&transform);
    game_draw_target_lock_reticle();
    if ((sint32)camera_state.mode < 4)
        game_draw_horizontal_reticle(r_u32(0x80040690));
    game_draw_radar(alternate, view_rotation, &transform);
    SetRotMatrix(view_rotation);
    SetTransMatrix(&transform);
    game_hud_update_weapon_fade(0x800EF4A8, 0x800EC874, 0);
    game_hud_update_weapon_fade(0x800EF4BC, 0x800EC878, 1);
    RotMatrix(&hud_model_angles, &transform);
    row_x = transform.m[0][0] * 8;
    row_y = transform.m[0][1] * 8;
    value = (uint16)hud_model_angles.vx;
    hud_model_angles.vx = (sint16)(value + 10);
    a = (uint16)hud_model_angles.vy;
    row_z = transform.m[0][2] * 8;
    b = (uint16)hud_model_angles.vz;
    hud_model_angles.vy = (sint16)(a + 20);
    mode = video_standard;
    hud_model_angles.vz = (sint16)(b + 30);
    transform.m[0][0] = (sint16)(row_x / 5);
    transform.m[0][1] = (sint16)(row_y / 5);
    transform.m[0][2] = (sint16)(row_z / 5);
    if (mode != 0) {
        a = (uint32)transform.m[1][0];
        value = video_pal_scale_numerator;
        a *= value;
        b = (uint32)transform.m[1][1] * value;
        c = (uint32)transform.m[1][2] * value;
        transform.m[1][0] = (sint16)((sint32)a / 240);
        transform.m[1][1] = (sint16)((sint32)b / 240);
        transform.m[1][2] = (sint16)((sint32)c / 240);
    }
    transform.t[0] = 0;
    transform.t[1] = 0;
    transform.t[2] = 40000;
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    a = r_u32(0x800EC874); b = r_u32(0x800EC878);
    model_left = r_u32(0x80119C54 + a * 52) - 1;
    model_right = r_u32(0x80119C54 + b * 52) - 1;
    value = r_u32(0x800EF4BC);
    if (value == 4 || value == 6)
        weapon_color = r_u32(0x800EF4C4);
    else if (value == 5) {
        if ((frame_number & 1) != 0)
            weapon_color = r_u32(0x800EF4C4);
        else {
            value = r_u32(0x800EF4C4);
            weapon_color = value + (value << 8);
        }
    } else {
        value = r_u32(0x800EF4C4);
        weapon_color = (uint32)((sint32)value >> 1) << 8;
    }
    if ((alternate & 255) != 0) {
        mode = video_standard;
        y = mode != 0 ? (uint32)-58 : (uint32)-32;
        x = (uint32)video_view.center_x;
        video_view.geom_y = (sint32)(y); video_view.geom_x = (sint32)(x);
        system_set_projection_offset((sint32)x, (sint32)y);
    } else if (video_standard != 0) {
        y = (uint32)video_view.center_y;
        x = (uint32)video_view.center_x;
        y -= 20;
        video_view.geom_x = (sint32)(x); video_view.geom_y = (sint32)(y);
        system_set_projection_offset((sint32)x, (sint32)y);
    }
    value = r_u32(0x800EF4B0);
    draw_color.red = 128; draw_color.green = 128; draw_color.blue = 128;
    game_font.bank = 242;
    if ((sint32)value > 0 && r_u32(0x80127038) != 0) {
        game_hud_prepare_weapon_icon(view_rotation, (uint32)-900, 1);
        value = r_u32(0x800EF4B0);
        a = r_u32(0x8010AC90 + model_left * 4);
        mesh_render_adaptive_alternate(a, (uint32)((sint32)value >> 1) << 8);
        mode = video_standard;
        game_font.x = 32;
        game_font.y = alternate != 0 ? 64 : 220;
        if (mode != 0)
            game_font.y = alternate != 0 ? 68 : 233;
        text = r_u32(0x800F2514 + model_left * 4);
        font_draw_current(game_hud_text(text));
    }
    if (r_s32(0x800EF4C4) > 0 && r_u32(0x80127038) != 0) {
        game_hud_prepare_weapon_icon(view_rotation, 900, 0);
        a = r_u32(0x8010AC90 + model_right * 4);
        mesh_render_adaptive_alternate(a, weapon_color);
        text = 0x800F2514 + model_right * 4;
        value = r_u32(text);
        value = text_measure_width(value);
        game_font.x = 480 - value;
        mode = video_standard;
        game_font.y = alternate != 0 ? 64 : 220;
        if (mode != 0)
            game_font.y = alternate != 0 ? 68 : 233;
        value = r_u32(text);
        font_draw_current(game_hud_text(value));
    }
    player = r_u32(0x80040FDC);
    a = r_u32(player + 0x14); b = r_u32(player + 0x18); c = r_u32(player + 0x1C);
    value = vector_length_approx((sint32)a >> 8, (sint32)b >> 8, (sint32)c >> 8);
    index = game_hud_meter_index((uint32)((sint32)value >> 1));
    binding = r_u32(0x80123F48);
    tex = r_u16(0x800F33B8 + index * 2);
    player = r_u32(0x80040FDC);
    data = r_u32(binding + 16);
    w_u16(data + 0x11E8, tex);
    value = r_u32(player + 0x234);
    if ((sint32)value > 0) {
        data = r_u32(binding + 16);
        w_u32(data + 0xEE8, 0xFFFF8080);
        value *= 330;
        data = r_u32(binding + 16);
        tex = r_u16(0x80108984);
    } else {
        value = r_u32(player + 0x238);
        data = r_u32(binding + 16);
        w_u32(data + 0xEE8, 0xFF8080FF);
        value *= 330;
        data = r_u32(binding + 16);
        tex = r_u16(0x80108986);
    }
    index = game_hud_meter_index((uint32)((sint32)value >> 8));
    w_u16(data + 0x1008, tex);
    binding = r_u32(0x80123F48);
    data = r_u32(binding + 16);
    tex = r_u16(0x800F33B8 + index * 2);
    w_u16(data + 0xEDC, tex);
    target = r_u32(0x800EF4E8);
    if (target != 0) {
        value = r_u32(target + 0x234);
        if ((sint32)value > 0) {
            a = r_u32(target + 4);
            binding = r_u32(0x800F3D9C);
            capacity = r_u32(0x800536A4 + a * 60);
            data = r_u32(binding + 16);
            w_u32(data + 0xEE8, 0xFFFF8080);
            data = r_u32(binding + 16);
            tex = r_u16(0x80108984);
        } else {
            a = r_u32(target + 4);
            value = r_u32(target + 0x238);
            binding = r_u32(0x800F3D9C);
            capacity = r_u32(0x800536A8 + a * 60);
            data = r_u32(binding + 16);
            w_u32(data + 0xEE8, 0xFF8080FF);
            data = r_u32(binding + 16);
            tex = r_u16(0x80108986);
        }
        fraction = checked_signed_quotient(value << 8, capacity);
        w_u16(data + 0x1008, tex);
        index = game_hud_meter_index((uint32)fraction);
        binding = r_u32(0x800F3D9C);
        tex = r_u16(0x800F33B8 + index * 2);
        target = r_u32(0x800EF4E8);
        data = r_u32(binding + 16);
        w_u16(data + 0xEDC, tex);
        a = r_u32(target + 4);
        value = r_u32(target + 0x244);
        capacity = r_u32(0x800536AC + a * 60);
        fraction = checked_signed_quotient(value << 8, capacity);
        index = game_hud_meter_index((uint32)fraction);
        data = r_u32(binding + 16);
        tex = r_u16(0x800F33B8 + index * 2);
        w_u16(data + 0x11E8, tex);
    } else {
        binding = r_u32(0x800F3D9C);
        tex = r_u16(0x800F33B8);
        data = r_u32(binding + 16);
        w_u16(data + 0xEDC, tex);
        data = r_u32(binding + 16);
        tex = r_u16(0x800F33B8);
        w_u16(data + 0x11E8, tex);
    }
    index = 0;
    if (r_u32(0x80127038) != 0) {
        a = r_u32(0x800EC874);
        value = r_u32(0x80119C4C + a * 52);
        capacity = r_u32(0x80119C44 + a * 52);
        index = (uint32)checked_signed_quotient(value * 6, capacity);
        if ((sint32)index >= 7)
            index = 6;
    }
    binding = r_u32(0x80123F48);
    data = r_u32(binding + 16);
    tex = r_u16(0x80108968 + index * 2);
    w_u16(data + 0xFCC, tex);
    index = 0;
    if (r_u32(0x80127040) != 0) {
        a = r_u32(0x800EC878);
        index = r_u32(0x80119C58 + a * 52);
        if ((sint32)index >= 7)
            index = 6;
    }
    binding = r_u32(0x800F3D9C);
    data = r_u32(binding + 16);
    tex = r_u16(0x80108968 + index * 2);
    w_u16(data + 0xFCC, tex);
    position.vx = -2500;
    position.vy = 650;
    position.vz = 2500;
    game_hud_transform_scratch(view_rotation, &position);
    x = (uint32)position.vx; y = (uint32)position.vy;
    value = frame_number;
    z = (uint32)position.vz;
    phase = value << 5;
    transform.t[0] = (sint32)x;
    transform.t[1] = (sint32)y;
    transform.t[2] = (sint32)z;
    if ((sint32)phase < 1024) {
        angles.vx = (sint16)(894 - phase);
        angles.vy = (sint16)(phase - 1024);
    } else {
        angles.vx = -130;
        angles.vy = 0;
    }
    angles.vz = 0;
    RotMatrix(&angles, &icon);
    MulMatrix0(&icon, view_rotation, &icon);
    SetRotMatrix(&icon);
    SetTransMatrix(&transform);
    a = r_u32(0x800EC890);
    XASSERT(a < MODEL_CAPACITY);
    mesh_render_fixed_alternate(model_table.records[a].mesh);
    if ((sint32)phase >= 1025)
        phase = 1024;
    value = (1024 - phase) * 3;
    position.vx = (sint32)((uint32)((sint32)value >> 1) + 2500);
    position.vy = 650;
    position.vz = 2500;
    game_hud_transform_scratch(view_rotation, &position);
    x = (uint32)position.vx; y = (uint32)position.vy; z = (uint32)position.vz;
    transform.t[0] = (sint32)x;
    transform.t[1] = (sint32)y;
    transform.t[2] = (sint32)z;
    if ((sint32)phase < 1024) {
        angles.vx = (sint16)(894 - phase);
        value = 0u - ((phase - 1024) * 10);
        angles.vy = (sint16)((uint32)((sint32)value >> 3));
    } else {
        angles.vx = -130;
        angles.vy = 0;
    }
    angles.vz = 0;
    RotMatrix(&angles, &icon);
    MulMatrix0(&icon, view_rotation, &icon);
    SetRotMatrix(&icon);
    SetTransMatrix(&transform);
    a = r_u32(0x800EC894);
    XASSERT(a < MODEL_CAPACITY);
    mesh_render_fixed_alternate(model_table.records[a].mesh);
    x = (uint32)video_view.center_x; y = (uint32)video_view.center_y;
    video_view.geom_x = (sint32)(x); video_view.geom_y = (sint32)(y);
    system_set_projection_offset((sint32)x, (sint32)y);
    if ((alternate & 255) == 0) {
        position.vx = 0;
        position.vy = -1000;
        position.vz = 13000;
        game_hud_transform_scratch(cockpit_rotation, &position);
        x = (uint32)position.vx; a = (uint32)cockpit_transform->t[0];
        transform.t[0] = (sint32)(x + a);
        y = (uint32)position.vy; b = (uint32)cockpit_transform->t[1];
        transform.t[1] = (sint32)(y + b);
        z = (uint32)position.vz; c = (uint32)cockpit_transform->t[2];
        transform.t[2] = (sint32)(z + c);
        SetRotMatrix(cockpit_rotation);
        SetTransMatrix(&transform);
        a = r_u32(0x800EC898);
        XASSERT(a < MODEL_CAPACITY);
        mesh_render_fixed_alternate(model_table.records[a].mesh);
    }
    x = (uint32)video_view.center_x; y = (uint32)video_view.center_y;
    video_view.geom_x = (sint32)(x); video_view.geom_y = (sint32)(y);
    system_set_projection_offset((sint32)x, (sint32)y);
restore_projection:
    video_view.geom_x = (sint32)(saved_x); video_view.geom_y = (sint32)(saved_y);
    system_set_projection_offset((sint32)saved_x, (sint32)saved_y);
}
